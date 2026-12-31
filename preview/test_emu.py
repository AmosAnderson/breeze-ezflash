"""Run the production SD loader in mGBA with a read-only FAT16 fixture."""
from ctypes import string_at
from pathlib import Path
import hashlib
import struct
import sys
import zlib
import mgba
from air_tools import base as tools_dir
from check_emu import validate

loader_only = "--loader-only" in sys.argv
if loader_only: sys.argv.remove("--loader-only")
lynx = "--lynx" in sys.argv
if lynx: sys.argv.remove("--lynx")
fixture = bytes(range(256))*2
s8 = lynx or "--s8" in sys.argv
if "--s8" in sys.argv: sys.argv.remove("--s8")
folder = Path(sys.argv[1] if len(sys.argv)>1 else tools_dir/"Breeze-SD/BREEZE/EMU")
core = (folder/"pocketnes.gba").read_bytes()
gb = (folder/"jagoombacolor.gba").read_bytes()
base = Path("build/emu-test.gba").read_bytes().ljust(0x200000, b"\xff")
assert core not in base and gb not in base


def directory_entry(name, cluster, size=0, directory=False):
    stem, _, ext = name.upper().partition(".")
    alias = (stem if len(stem)<=8 else stem[:6]+"~1").ljust(8)+ext.ljust(3)
    entry = struct.pack("<11sB14xHI", alias.encode(), 16 if directory else 32, cluster, size)
    if len(stem)>8:
        check = 0
        for b in alias.encode():
            check = (((check & 1) << 7) + (check >> 1) + b) & 255
        for i in range(0,len(name),13):
            part = name[i:i+13]
            data = (part+"\0")[:13].ljust(13,"\uffff").encode("utf-16-le")
            idx = i//13+1 + (64 if i+13>=len(name) else 0)
            entry = struct.pack("<B10sBBB12sH4s",idx,data[:10],15,0,check,data[10:22],0,data[22:])+entry
    return entry


def card(kind, binary, rom, boot, name):
    disk = bytearray(8192 * 512)
    disk[:11] = b'\xeb\x3c\x90MSDOS5.0'
    struct.pack_into('<HBHBHHBHHHII', disk, 11, 512, 1, 1, 1, 128, 8192, 248, 32, 32, 64, 0, 0)
    disk[54:62] = b'FAT16   '
    disk[510:516] = b'\x55\xaa\xf8\xff\xff\xff'
    cluster = 2

    def add(name, data, directory=False):
        nonlocal cluster
        first = cluster
        start = (41 + first - 2) * 512
        disk[start:start + len(data)] = data
        cluster += max(1, (len(data) + 511) // 512)
        for i in range(first, cluster):
            struct.pack_into('<H', disk, 512 + 2*i, i+1 if i+1 < cluster else 0xffff)
        return directory_entry(name, first, 0 if directory else len(data), directory)

    game = add(["","TEST.GBC","TEST.GB","TEST.NES","TEST.GG","TEST.SMS","TEST.LNX"][kind],rom)
    if rom==b"oversize-fixture":
        # Only the directory length is needed to test preflight rejection.
        game = game[:-4]+struct.pack("<I",0x2000000)
    root = add("GAMES",game,True)
    if binary is not None:
        file = add(name,binary)
        if kind==6 and boot is not None:
            file += add("lynxboot.img",boot)
        root += add("BREEZE",add("EMU",file,True),True)
    disk[33*512:33*512+len(root)] = root
    return disk


def image(rom, binary=core, kind=3):
    data = bytearray(binary)
    if kind==3:
        legacy = {
            "86eb6e690b0ff4ab089a6cb78b0bf7cab1f4e96dd8e62df2ae9325582c3673e2": 0xcf3c,
            "81e24ba79ebca4a4b874fc30cd201822e8b0655f36d20187c3828288f1d8ed7a": 0x1ea0,
        }
        patch = legacy.get(hashlib.sha256(data).hexdigest())
        if patch is not None:
            data[patch:patch+2] = bytes.fromhex("c0 46")
        data += b"SAVE".ljust(32,b"\0") + struct.pack("<I",len(rom)) + bytes(12)
    if kind in (4,5):
        name = b"TEST.GG" if kind==4 else b"TEST.SMS"
        data += struct.pack("<8I32s",0x1a534d53,len(rom),4 if kind==4 else 0,0,0,0,0,0,name)
    if kind==6:
        data += struct.pack("<8I32s",0x1a584c41,512,0,0,1,0,0,0,b"lynxboot.img")+fixture
        data += struct.pack("<8I32s",0x1a584c41,len(rom),0,0,0,0,0,0,b"TEST.LNX")
    data += rom
    return data.ljust((len(data)+262143) & ~262143,b"\xff")


def install(rom, binary=core, kind=3, status=0, fault=0, boot=fixture):
    name = None
    if binary is not None:
        name = ["","jagoombacolor.gba","jagoombacolor.gba","pocketnes.gba",
                "s8gba.gba","s8gba.gba","lodjurgba.gba"][kind]
        try:
            action = validate(name,binary)
        except ValueError:
            assert status==7
        else:
            assert status!=7
            if kind==3:
                assert ("patch" in action)==(image(rom,binary,kind)[:len(binary)]!=binary)
    expected = image(rom,binary,kind) if status in (0,1,2,4) else b""
    cart = bytearray(base + card(kind,binary,rom,boot,name) + expected)
    struct.pack_into("<III",cart,0x1fff00,kind,(len(expected)+0x3ffff)&~0x3ffff,fault)
    mgba.load(cart)
    address=mgba.dll.retro_get_memory_data(3)+0x15000
    for _ in range(50+10*(len(expected)//131072)):
        mgba.run(10)
        result=struct.unpack("<7I",string_at(address,28))
        if result[0]==0x54455354:break
    assert result[0]==0x54455354,(kind,len(rom),result)
    if not status:
        for p in range(0,len(expected),131072):
            saved=string_at(address+28+4*(p//131072),4)
            assert int.from_bytes(saved,'little')==zlib.crc32(expected[p:p+131072]),(kind,p,result)
    mgba.dll.retro_unload_game()
    print("NOR",kind,len(rom),result)
    count = len(expected) if not status else fault*131072 if status==4 else 131072 if fault==4 else 0
    erased,checked = {5:(0,0),6:(0,0),7:(131072,0),8:(len(expected),len(expected))}.get(fault,(count,count))
    assert result == (0x54455354,status,0,erased,checked,0 if status else 3,0 if status else 255)


def color_test(color, pixel):
    # NROM sets the universal background color and loops.
    prg = bytearray(16384)
    code = bytes.fromhex("78 a9 00 8d 00 20 8d 01 20 2c 02 20 10 fb a9 3f 8d 06 20 a9 00 8d 06 20 a9") + bytes([color]) + bytes.fromhex("8d 07 20 4c 1c c0")
    prg[:len(code)] = code
    prg[-6:] = b"\x00\xc0"*3
    rom = b"NES\x1a\x01\x01" + bytes(10) + prg + bytes(8192)
    install(rom)
    mgba.load(image(rom))
    mgba.run(180)
    frame, width, height, pitch = mgba.frame
    assert (width, height, mgba.fmt) == (240, 160, 2)
    assert all(frame[y*pitch:y*pitch+480] == pixel*240 for y in range(160))
    mgba.dll.retro_unload_game()
    print("NROM color", color, "passed")


if not loader_only:
    color_test(0x16, bytes([64, 217]))
    color_test(0x2a, bytes([201, 78]))
boundary = 262144 - len(core) - 48
for size in (boundary-1, boundary, boundary+1, 524304):
    install((bytes(range(251)) * (size//251+1))[:size])
for kind in (1,2):
    install(bytes(range(256))*512,gb,kind)
    install(bytes(50),None,kind,6)
    install(bytes(50),core,kind,7)
install(bytes(50),None,3,6)
install(bytes(50),gb,3,7)
install(bytes(50),core[:-1],3,7)
for index in (3,100,0xa0,0xbd):
    damaged = bytearray(core)
    damaged[index] ^= 1
    install(bytes(50),damaged,3,7)
def revised(binary,offset,value):
    data = bytearray(binary)
    data[offset:offset+len(value)] = value
    data[0xbd] = (-25-sum(data[0xa0:0xbd]))&255
    return data

# A new title with a corrected checksum is valid. A different game code,
# fixed byte or branch outside the executable still fails.
install(bytes(50),revised(core,0xa0,b"My NES build"))
install(bytes(50),revised(core,0xac,b"XXXX"),3,7)
install(bytes(50),revised(core,0xb2,b"X"),3,7)
install(bytes(50),revised(core,0,struct.pack("<I",0xea000000)),3,7)
install(bytes(50),revised(core,0,struct.pack("<I",0xea000000+(len(core)-8)//4)),3,7)
install(bytes(50),core[:192],3,7)
install(bytes(50),core.ljust(262148,b"x"),3,7)
install(b"oversize-fixture",core,3,13)
for kind,binary in ((1,gb),(2,gb),(3,core)):
    for length in (131068,131072,131076,262144):
        install(bytes(512),binary.ljust(length,b"x"),kind)
    install(bytes(512),binary[:-1]+bytes([binary[-1]^1]),kind)
if len(core)>131072:
    for index in (500,131072):
        changed = bytearray(core)
        changed[index] ^= 1
        install(bytes(50),changed)
install(bytes(512),core.ljust(180000,b"x"),3,1,4)
install(bytes(50),status=2,fault=3)
if len(core)+48+50<=131072:
    install(bytes(50),status=4,fault=2)  # Verify the otherwise unused padding page.
# Wrong chip, erase, program and catalog failures cannot publish a game.
for fault in (5,6,7,8):
    install(bytes(50),status=4,fault=fault)
for block in (1,2):
    install(bytes(65536),status=4,fault=block)
if len(sys.argv)>2:
    other = Path(sys.argv[2]).read_bytes()
    install(bytes(32784),other)
    install(bytes(32784),other[:-1]+bytes([other[-1]^1]))
if s8:
    sega = (folder/"s8gba.gba").read_bytes()
    assert sega not in base
    for kind in (4,5):
        install(bytes(32768),revised(sega,0xac,b"TEST"),kind,7)
        install(bytes(32768),revised(sega,0xa0,b"Custom Sega"),kind)
        edge = 262144-len(sega)-64
        for n in (8192,32768,edge-4,edge,edge+4,524288,2097152):
            install((bytes(range(251))*(n//251+1))[:n],sega,kind)
        install(bytes(32768),None,kind,6)
        install(bytes(32768),core,kind,7)
        install(bytes(32768),sega[:-1]+bytes([sega[-1]^1]),kind)
        install(bytes(8192),sega.ljust(131068,b"x"),kind)
        install(bytes(8192),sega.ljust(262144,b"x"),kind)
        install(bytes(4096),sega,kind,9)
        install(bytes(32769),sega,kind,9)
        install(bytes(32768),sega,kind,2,3)
        install(bytes(131072),sega,kind,4,2)
if lynx:
    lodjur = (folder/"lodjurgba.gba").read_bytes()
    assert lodjur not in base
    for page in (256,512,1024,2048):
        rom = struct.pack("<4sHHH54x",b"LYNX",page,0,1)+bytes(range(256))*page
        install(rom,lodjur,6)
    install(rom,None,6,6)
    install(rom,lodjur[:-1]+bytes([lodjur[-1]^1]),6)
    install(rom,sega,6,7)
    for length in (130688,131072,131076,262144):
        install(rom,lodjur.ljust(length,b"x"),6)
    install(rom,lodjur,6,11,boot=None)
    for boot in (fixture[:-1],bytes(512),fixture+b"x"):
        install(rom,lodjur,6,12,boot=boot)
    for invalid in (rom[:63],rom[:-1],rom+b"x"):
        install(invalid,lodjur,6,10)
    for offset in (0,4,6,8,58,59):
        damaged = bytearray(rom)
        damaged[offset] ^= 3
        install(damaged,lodjur,6,10)
    install(rom,lodjur,6,2,3)
    install(rom,lodjur,6,4,2)
mgba.dll.retro_deinit()
