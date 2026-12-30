"""Drive the real SD browser under mGBA, then compare 9,600 VRAM pixels per case."""
import csv
import hashlib
import json
from pathlib import Path
import struct
import sys
import zlib

import mgba
from theme import resource

assets = resource(Path('image.bin').read_bytes())
fallback = assets[0x88090:0x88090 + 19200]
base = Path('build/art-test.gba').read_bytes().ljust(0x100000, b'\xff') + assets[:0x95000]


def vfat_entry(name, short):
    """Prepend long-name slots to an existing 32-byte directory entry."""
    checksum = 0
    for b in short[:11]:
        checksum = (((checksum & 1) << 7) + (checksum >> 1) + b) & 255
    chunks = (len(name)+12)//13
    data = (name+'\0').ljust(13*chunks,'\uffff').encode('utf-16-le')
    for i in range(chunks):
        slot = data[i*26:i*26+26]
        ordinal = (i+1) | (0x40 if i+1 == chunks else 0)
        short = struct.pack('<B10sBBB12sH4s', ordinal, slot[:10], 15, 0,
                            checksum, slot[10:22], 0, slot[22:]) + short
    return short


def directory_entry(name, cluster, size=0, directory=False):
    """Single short name, plus one VFAT slot if the filename contains two dots."""
    stem, _, ext = name.upper().rpartition('.')
    if not stem:
        stem, ext = ext, ''
    alias = ('IMG~1' if '.' in stem else stem).ljust(8) + ext.ljust(3)
    entry = struct.pack('<11sB14xHI', alias.encode(), 16 if directory else 32, cluster, size)
    if '.' in stem:
        return vfat_entry(name, entry)
    return entry


def card(code, bmp, short_rom=False, saved_theme=None, entries=None, last=b"", favorites=(), library=None, saves=False):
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

    header = bytes(0xac) + code.encode('ascii')
    game = add('GAME.GBA', header[:-1] if short_rom else header)
    # The third selected row previously repainted two lines over the image.
    if callable(entries):
        entries=entries(add)
    games = add('GAMES', entries if entries is not None else add('A.GBA', bytes(192)) + add('B.GBA', bytes(192)) + game, True)
    images = b''
    if bmp is not None:
        images = add(code + '.bmp', bmp)
        for char in reversed(code[:2]):
            if char != '.':
                images = add(char, images, True)
    root = games + add('IMGS', images, True)
    if saves:
        archive=add('1',add('OLD.SAV',b'Z'*512),True)
        root+=add('SAVER',add('BREEZE',archive,True)+add('LIVE.SAV',bytes(512)),True)
    if isinstance(library,bytes):
        root += add('BREEZE', add('B.DAT',library), True)
    elif saved_theme is not None:
        # The T6 preferences include padding before the checksum.
        pref = bytearray(4256)
        struct.pack_into('<II5B', pref, 0, 0x365a5242, 2, 1, 1, saved_theme, 1, 1)
        for i,key in enumerate((last,*favorites)):
            start = 13+360*i
            pref[start:start+len(key)] = key
        if library is not None:
            startup, sort, order = library
            struct.pack_into('<I',pref,0,0x375a5242)
            pref += struct.pack('<64I4B', *[zlib.crc32(name) for name in order],
                                *([0]*(64-len(order))),startup,sort,len(order),0)
        pref += struct.pack('<I', zlib.crc32(pref))
        root += add('BREEZE', add('A.DAT', pref), True)
    disk[33*512:33*512+len(root)] = root
    return disk


def pixels():
    vram = mgba.screen()
    return b''.join(vram[y*480 + 232:y*480 + 472] for y in range(65,145))


def check(case, code, bmp, expected, short_rom=False):
    rom = bytearray(base.ljust(0x1800000, b'\0'))
    rom[0x200000:0x600000] = card(code, bmp, short_rom)
    mgba.load(rom)
    mgba.run(50)
    mgba.press(8)  # A enters GAMES
    mgba.press(5)
    mgba.press(5)
    assert pixels() == expected, (case, code, pixels()[:20], expected[:20])
    mgba.run(110)
    assert pixels() == expected, (case, 'idle redraw')
    mgba.press(4)
    assert pixels() == fallback, (case, 'stale image on previous game')
    mgba.dll.retro_unload_game()
    print(case, code, 'OK')


def check_saved_theme(theme, expected, bmp):
    rom = bytearray(base.ljust(0x1800000, b'\0'))
    rom[0x200000:0x600000] = card('A22J', bmp, saved_theme=theme)
    mgba.load(rom)
    mgba.run(60)
    screen = memoryview(mgba.screen()).cast('H')
    assert screen[10*240+6] == screen[3*240+102] == screen[24*240+6] == expected
    for key in (8,5,5):
        mgba.press(key)
    assert pixels() == bmp[54:19254], 'Accent changed artwork'
    mgba.dll.retro_unload_game()
    print('Saved theme', theme, 'OK')


def test_pack(folder):
    """Optional local audit. No artwork or real ROM is copied into a build."""
    installed = json.loads((folder/'Installed.json').read_text(encoding='utf-8-sig'))
    additions = {p.stem: p for p in (folder/'New').glob('*.bmp')}
    with (folder/'Coverage.csv').open(encoding='utf-8-sig', newline='') as f:
        entries = list(csv.DictReader(f))
    unique = {}
    matched = 0
    for row in entries:
        path = row['Card path']
        if not path:
            continue
        code = row['ID']
        assert len(code) == 4 and code.isascii() and all(c.isalnum() or c == '.' for c in code)
        assert path == '/'.join(['IMGS'] + [c for c in code[:2] if c != '.'] + [code+'.bmp'])
        sample = additions.get(code, folder/'Backup'/path)
        data = sample.read_bytes()
        assert hashlib.sha256(data).hexdigest() == installed[path[5:]]
        assert len(data) >= 19254 and data[:2] == b'BM'
        assert struct.unpack_from('<IIiiHHI', data, 10) == (54,40,120,-80,1,16,0)
        unique[code] = sample
        matched += 1
    assert len(unique) == len(installed)
    print(len(unique), 'pack images verified for', matched, 'of', len(entries), 'ROMs')
    for code in dict.fromkeys([next(iter(unique)), 'Home', '1.42', '0000', next(iter(additions))]):
        if code in unique:
            bmp = unique[code].read_bytes()
            check('Local pack', code, bmp, bmp[54:19254])


rows = [struct.pack('<120H', *((y*120+x) & 0x7fff for x in range(120))) for y in range(80)]
pattern = b''.join(rows)
header = struct.pack('<2sI4xIIiiHHI20x', b'BM', 19256, 54, 40, 120, -80, 1, 16, 0)
bmp = header + pattern + b'\0\0'
check('Air top-down', 'A22J', bmp, pattern)
check('Bottom-up', 'B00P', header[:22] + struct.pack('<i',80) + header[26:] + b''.join(reversed(rows)), pattern)
check('Mixed case', 'Home', bmp, pattern)
check('Dot component', '1.42', bmp, pattern)
check('Missing', 'NONE', None, fallback)
check('Truncated', 'CUT1', bmp[:-3], fallback)
check('Short game header', 'CUT2', bmp, fallback, True)
for offset in (11,19,23,26,29,30):
    bad = bytearray(bmp)
    bad[offset] ^= 1
    check('Invalid BMP field at '+str(offset), 'BAD1', bad, fallback)
# The test image contains actual Lagoon pixels which must remain unchanged.
for i, c in enumerate((12+29*32+27*1024, 18+30*32+15*1024, 31+24*32+9*1024, 12+29*32+27*1024)):
    check_saved_theme(i, c, header + struct.pack('<H', 12+29*32+27*1024) + bmp[56:])
if len(sys.argv) > 1:
    test_pack(Path(sys.argv[1]))
def verify_text(s, x, y):
    from theme import font
    vram = memoryview(mgba.screen()).cast('H')
    ink = next(vram[(y+i)*240+x+j] for i, row in enumerate(font[ord(s[0])-32])
               for j in range(6) if row & (128>>j))
    for j, ch in enumerate(s):
        for row, bits in enumerate(font[ord(ch)-32]):
            for col in range(6):
                idx = (y+row)*240+x+j*6+col
                assert (vram[idx] == ink) == bool(bits & (128>>col)), (s,j,row,col)


def browser(entries, last=b'', favorites=(), library=None, cart=False):
    rom = bytearray(base.ljust(0x1800000, b'\0'))
    rom[0x200000:0x600000] = card('TEST', None, saved_theme=0, entries=entries,
                                 last=last, favorites=favorites, library=library)
    if cart: rom[0xffff0:0xffff4] = b"CART" if cart is True else cart
    if cart==b'GONE':
        pos=0x200000+33*512+96
        rom[pos:pos+32]=directory_entry("ABC.GBA",0)
    mgba.load(rom)
    mgba.run(175)


def check_browser():
    press = mgba.press
    games = b''.join(directory_entry('Z%07d.GB'%i,0) for i in range(512)) + directory_entry('A.GB',0)
    browser(games)
    press(3)
    verify_text('Favorite unavailable',20,60)
    press(0)
    press(8)
    mgba.run(120)
    verify_text('1/512  Part 1/2',7,146)
    verify_text('Z0000000',24,24)
    for key in [3,4,4,4,8,2]:  # Search > A initial on part two
        press(key)
    mgba.run(140)
    verify_text('SD MATCHES   1 / 1',9,5)
    verify_text('A.GB',10,22)
    press(8)
    mgba.run(220)
    verify_text('1/1  Part 2/2',7,146)
    for key in [3,4,4,4,8,3]:
        press(key)
    mgba.run(140)
    verify_text('SD MATCHES   1 / 513',9,5)
    press(4)
    mgba.run(140)
    verify_text('SD MATCHES   513 / 513',9,5)
    verify_text('A.GB',10,22)
    press(0)
    press(0)
    press(6)
    mgba.run(140)
    verify_text('512/512  Part 1/2',7,146)
    for key in (3,4,8,8):  # Start > last item > Next part
        press(key)
    mgba.run(100)
    verify_text('A',24,24)
    verify_text('1/1  Part 2/2',7,146)
    press(6)
    mgba.run(110)
    verify_text('512/512  Part 1/2',7,146)
    press(7)
    mgba.run(110)
    verify_text('A',24,24)
    mgba.dll.retro_unload_game()

    browser(games, b'/GAMES/A.GB')
    mgba.run(200)
    verify_text('1/1  Part 2/2',7,146)
    mgba.dll.retro_unload_game()
    folders = b''.join(directory_entry('D%07d'%i,0,0,True) for i in range(257))
    browser(folders)
    press(8)
    mgba.run(100)
    verify_text('1/256  Part 1/2',7,146)
    for key in (3,4,8,8):
        press(key)
    mgba.run(100)
    verify_text('D0000256',24,24)
    mgba.dll.retro_unload_game()

    common = b'/GAMES/' + b'A'*36
    browser(games, favorites=(common+b'-1.gb',common+b'-2.gb'))
    for key in (3,8,5,8):
        press(key)
    verify_text((common+b'-2.gb')[:36].decode(),12,41)
    verify_text('AAAAAAA-2.gb',12,54)
    mgba.dll.retro_unload_game()
    entries = b''.join(vfat_entry('A'*36+'-%d.gb'%i, directory_entry('AAAAAA~%d.GB'%i,0))
                       for i in (1,2))
    entries += vfat_entry('B'*97+'.gb', directory_entry('BBBBBB~1.GB',0))
    browser(entries)
    press(8)
    mgba.run(60)
    verify_text('1 / 2 Long names',7,146)
    for i in (1,2):
        press((10,3))  # L + Start
        verify_text('Delete SD file?',12,10)
        verify_text((common+b'-1.gb')[:36].decode(),12,41)
        verify_text('AAAAAAA-%d.gb'%i,12,54)
        press(0)  # Cancel without touching the file.
        mgba.run(40)
        press(5)
    mgba.dll.retro_unload_game()
    print('SD file and folder paging, last game, favorites, name limits and delete paths OK')


check_browser()

def keys(*sequence):
    for key in sequence:
        mgba.press(key)

entries = (directory_entry("ABC.GBA",0) + directory_entry("BA.GB",0) +
           directory_entry("ZZ.NES",0) + directory_entry("ZZ.GBA",0))
browser(entries,b'/GAMES/BA.GB',library=(1,0,[]))
verify_text("GAMES",24,24)
keys(8,3,4,4,8,8,3) # A substring
verify_text("SD MATCHES   1 / 2",9,5)
keys(0,10,3) # GBA only
verify_text("SD MATCHES   1 / 1",9,5)
verify_text("ABC.GBA",10,22)
keys(0,11,3)
verify_text("No games found",17,55)
keys(0,11,3)
verify_text("ABC.GBA",10,22)
mgba.dll.retro_unload_game()
browser(entries,favorites=(b'/GAMES/BA.GB',),library=(3,0,[]))
verify_text("FAVORITES",20,14)
keys(8)
verify_text("BA",24,39)
mgba.dll.retro_unload_game()
browser(entries,library=(4,0,[]))
verify_text("No recent launches",17,55)
mgba.dll.retro_unload_game()
for mode,order,expected in [
        (5,[b'ABC.GBA',b'GONE.GBA',b'BA.GB'],['ABC','BA','ZZ']),
        (3,[],['BA','ABC','ZZ']),
        (4,[],['ABC','ZZ','BA']),
        (0,[],['ZZ','ABC','BA'])]:
    browser(entries,favorites=(b'#ABC.GBA',),library=(2,mode,order),cart=True)
    for row,name in enumerate(expected):
        verify_text(name,24,24+15*row)
    mgba.dll.retro_unload_game()
print('Saved manual, size, favorites and catalog order at NOR startup OK')
print('Search across parts, keyboard, system and install filters, startup preferences OK')

def selected(row):
    vram=memoryview(mgba.screen()).cast('H')
    assert vram[(24+15*row)*240+7] == 12+29*32+27*1024, row

browser(entries,library=(2,0,[]),cart=b'DUPE')
keys(3,4,4,4,8,3,5,8)
verify_text('zz',24,39)
selected(1)
# Use the production action on the second search hit. The two similarly
# named games occupy 8 and 16 pages respectively. The SD is read-only.
keys(8,5,8)
mgba.run(640)
verify_text('Reads consistent',18,55)
verify_text('16/16 pages   0 differed',18,73)
keys(0)
selected(1)
assert not mgba.c_uint16.from_address(mgba.dll.retro_get_memory_data(3)+0x15000).value
mgba.dll.retro_unload_game()
print('Case-equivalent NOR hits retain the physical slot')

# Six 100 ms taps at different offsets in the real reader missed three
# times when input was sampled only between entire 128 KiB pages.
for delay in (6,9,12,15,18,21):
    browser(entries,library=(2,0,[]),cart=b'DUPE')
    keys(5,8,5)
    mgba.held=8
    mgba.run(6)
    mgba.held=-1
    mgba.run(delay-6)
    mgba.held=0
    mgba.run(6)
    mgba.held=-1
    mgba.run(45)
    verify_text('Check cancelled',18,55)
    keys(0)
    selected(1)
    mgba.dll.retro_unload_game()
print('All six short B taps cancel the production scan and restore selection')

# Recovery and bulk export from a folder with no installed games.
rom=bytearray(base.ljust(0x1800000,b'\xff'))
rom[0xffff0:0xffff4]=b'SAVE'
rom[0x200000:0x600000]=card('TEST',None,saves=True)
mgba.load(rom)
mgba.run(100)
keys(3,5,5,5,8,8,8)
mgba.run(120)
verify_text('RECOVERY SCAN',12,10)
verify_text('2 files   1 need checks',12,46)
verify_text('1 without live save',12,64)
verify_text('2 without unique NOR match',12,80)
keys(0,5,8,8)
mgba.run(150)
verify_text('/BREEZE/SAVE001.TXT',12,24)
verify_text('Complete',12,117)
keys(0,0,5,8,8)
mgba.run(180)
verify_text('BULK EXPORT',12,10)
verify_text('1 file   0 failed',12,46)
verify_text('Complete',12,117)
mgba.dll.retro_unload_game()
print('Recovery, missing live save, blank data, report and bulk export OK')

# A second build can choose a separate NOR title while retaining the SD
# filename. Cancel from the real installer, then check the original match.
browser(entries,library=(1,0,[]),cart=b'SCAN')
keys(8,8,4,8)
verify_text('NEW NOR TITLE',12,10)
keys(8,3)
verify_text('Install with new save name?',12,10)
verify_text('A.sav',12,41)
keys(8,0,8)
verify_text('ALREADY INSTALLED',20,14)
mgba.dll.retro_unload_game()
print('Alternate save identity and cancelled install preserve original match')

# Production clean SD comparison against padded, simulated NOR. Exercise
# both stable corruption and create-new, read-back-verified report export.
for tag,changed in [(b'SCAN',False),(b'FAIL',True)]:
    rom=bytearray(base.ljust(0x1800000,b'\xff'))
    rom[0xffff0:0xffff4]=tag
    rom[0x200000:0x600000]=card('TEST',None,saved_theme=0,
        entries=lambda add:add('ABC.GBA',bytes(192)))
    rom[0x1000000:0x10000c0]=bytes(192)
    if changed:rom[0x103ffff]=0
    mgba.load(rom)
    mgba.run(180)
    keys(8,8,5,8)
    verify_text('Compare clean GBA install',12,10)
    keys(8)
    mgba.run(400)
    verify_text('CRC mismatch' if changed else 'Matches prepared SD file',18,55)
    if changed:verify_text('First flagged page  00820000',18,91)
    for n in (1,2):
        keys(3,8)
        mgba.run(80)
        verify_text('Report not verified' if changed else 'Report saved',17,55)
        if not changed:verify_text('/BREEZE/NOR%03d.TXT'%n,17,72)
        keys(0)
    mgba.dll.retro_unload_game()
print('Clean SD comparison, padding fault and report export OK')

browser(entries,cart=b'GONE')
keys(8,3,4,4,8,3,8)
verify_text('File no longer found',17,55)
keys(0)
verify_text('ABC',24,22)
mgba.dll.retro_unload_game()
print('Missing directory cannot redirect a search to a root namesake')

browser(entries,library=(2,0,[]),cart=True)
for action in [(5,8),(4,8,5,8)]:
    keys(3,4,4,8,*action)
    verify_text('Preferences not saved',17,55)
    keys(0)
    verify_text('ZZ',24,24)
    selected(0)
keys(3,5,5,5,5,5,8,5,5,8,5,5,5,8,0)
verify_text('Preferences not saved',17,55)
keys(0,3,5,5,5,5,5,8)
verify_text('Accent            Lagoon',20,60)
verify_text('Startup           NOR games',20,102)
mgba.dll.retro_unload_game()
print('Read-only sort, manual move, accent and startup changes roll back')

browser(entries,library=(2,0,[]),cart=b'WRIT')
keys(3,4,4,8,4,8,5,8)
mgba.run(50)
verify_text('ABC',24,24)
verify_text('ZZ',24,39)
selected(1)
# store() read the new file back through FatFs into pReadCache.
from ctypes import string_at
import re
addr=int(re.search(r'(0x[0-9a-f]+) +pReadCache$',Path('build/art-test.map').read_text(),re.M)[1],16)
saved=string_at(mgba.dll.retro_get_memory_data(2)+addr-0x02000000,4904)
assert struct.unpack_from('<II',saved,4256)==(42,42)
assert zlib.crc32(saved[:-4])==struct.unpack_from('<I',saved,4900)[0]
mgba.dll.retro_unload_game()
browser(entries,library=saved,cart=b'WRIT')
verify_text('ABC',24,24)
verify_text('ZZ',24,39)
mgba.dll.retro_unload_game()
print('Two equal primary IDs survive manual move, FAT write, readback and reboot')

longname='A'*36+'-VERSION-2.GB'
browser(vfat_entry(longname,directory_entry('AAAAAA~2.GB',0)))
keys(8,3,4,4,8,3)
mgba.run(180)
verify_text(longname[-36:],10,22)
keys(2)
verify_text('FULL FILENAME',12,36)
verify_text('-VERSION-2.GB',12,71)
keys(0)
verify_text('SD MATCHES   1 / 1',9,5)
mgba.dll.retro_unload_game()
print('Long names scroll and inspect without leaving search')

many=b''.join(directory_entry('Z%07d.GB'%i,0) for i in range(1550))
browser(many)
keys(8)
mgba.run(220)
keys(3,4,4,4,8)
mgba.held=3
mgba.run(6)
mgba.held=0
mgba.run(12)
mgba.held=-1
mgba.run(40)
verify_text('All titles',10,22)
keys(3)
mgba.run(240)
verify_text('SD MATCHES   1 / 1550',9,5)
keys(4)
mgba.run(70)
verify_text('Z0001549',10,92)
keys(6,6)
mgba.run(115)
verify_text('Z0001533',10,92)
keys(7)
mgba.run(50)
verify_text('Z0001541',10,92)
mgba.dll.retro_unload_game()
print('Cancellation and forward/backward paging across four search batches OK')

def tree(add):
    def folder(name,children,flags=0):
        entry=bytearray(add(name,children,True))
        entry[11]|=flags
        return bytes(entry)
    ignored=directory_entry('SKIP.GBA',0)
    return (directory_entry('LOCAL.GB',0) +
            folder('ARCHIVE',folder('EAST',directory_entry('ABC.GBA',0)) +
                   folder('WEST',directory_entry('ABC.GBA',0) + directory_entry('ABC.NES',0))) +
            folder('OTHER',directory_entry('ZED.LNX',0)) +
            folder('EMPTY',b'') + folder('HIDDEN',ignored,2) + folder('SYSTEM',ignored,4) +
            directory_entry('IGNORED.TXT',0))

def capture(name):
    from PIL import Image
    data,w,h,pitch=mgba.frame
    screen=Image.frombytes('RGB',(w,h),data,'raw',['BGR;15','BGRX','BGR;16'][mgba.fmt],pitch)
    screen.save('build/Tree-'+name+'.png')

search=(3,4,4,8)
browser(tree,cart=True)
keys(8,*search)
verify_text('[ ] Include subfolders',10,109)
keys(3)
verify_text('SD MATCHES   1 / 1',9,5)
keys(0,4,8)
verify_text('[x] Include subfolders',10,109)
capture('keyboard')
keys(3)
verify_text('TREE MATCHES   1 / 5',9,5)
verify_text('/GAMES',9,117)
keys(5,5)
verify_text('/GAMES/ARCHIVE/WEST',9,117)
capture('results')
keys(2)
verify_text('/GAMES/ARCHIVE/WEST/ABC.GBA',12,28)
capture('path')
keys(0,8)
mgba.run(60)
verify_text('ABC',24,22)
verify_text('A Open    B Results',7,146)
capture('located')
keys(0)
verify_text('TREE MATCHES   3 / 5',9,5)
verify_text('/GAMES/ARCHIVE/WEST',9,117)
keys(4,8)
mgba.run(60)
verify_text('ABC',24,22)
keys(0,0,0)
verify_text('ARCHIVE',24,24)
keys(*search)
verify_text('[x] Include subfolders',10,109)
keys(10,11,2)
verify_text('TREE MATCHES   1 / 2',9,5)
verify_text('/GAMES/ARCHIVE/EAST',9,117)
keys(0,11,3)
verify_text('No games found',17,55)
mgba.dll.retro_unload_game()

# A search from a child excludes its siblings, even with identical names.
browser(tree)
keys(8,8,8,*search)
verify_text('[ ] Include subfolders',10,109)
keys(4,8,3)
verify_text('TREE MATCHES   1 / 1',9,5)
verify_text('/GAMES/ARCHIVE/EAST',9,117)
mgba.dll.retro_unload_game()
print('Recursive scope, visibility, filters, duplicate locations, details, return and reset OK')

# At the root, ignore the firmware directory but allow arbitrary other names.
def widespread(add):
    def group(letter):
        return add('SET'+letter,b''.join(directory_entry(letter+'%07d.GB'%i,0)
                                          for i in range(110)),True)
    return b''.join(group(c) for c in 'ABCD')
browser(widespread)
keys(*search,4,8,3)
mgba.run(160)
verify_text('TREE MATCHES   1 / 440',9,5)
keys(4)
mgba.run(140)
verify_text('D0000109',10,37)
verify_text('/GAMES/SETD',9,117)
keys(5)
mgba.run(80)
verify_text('TREE MATCHES   1 / 440',9,5)
verify_text('A0000000',10,22)
keys(4)
mgba.run(160)
verify_text('TREE MATCHES   440 / 440',9,5)
for i in range(15):
    keys(6)
    mgba.run(50)
verify_text('TREE MATCHES   350 / 440',9,5)
verify_text('D0000019',10,37)
keys(0,0,*search)
mgba.held=3
mgba.run(4)
mgba.held=0
mgba.run(10)
mgba.held=-1
mgba.run(60)
verify_text('[x] Include subfolders',10,109)
mgba.dll.retro_unload_game()
print('Recursive root search, cross-folder cache misses, wraparound and cancellation OK')

# Verify both pages of a long path and report skipped over-limit children.
def deep(add):
    payload=vfat_entry('X'*86+'-LAST.GB',directory_entry('LONG~1.GB',0))
    payload+=add('BOUNDARY',add('DEEPER',directory_entry('NO.GB',0),True),True)
    for c in 'CBA':
        payload=vfat_entry(c*79,add(c+'~1',payload,True))
    return payload
browser(deep)
keys(*search,4,8,3)
mgba.run(60)
verify_text('TREE MATCHES   1 / 1',9,5)
verify_text('Partial',186,5)
keys(2)
verify_text('/GAMES/'+'A'*29,12,28)
keys(8)
verify_text('X'*36,12,28)
verify_text('X'*9+'-LAST.GB',12,41)
keys(0,8)
mgba.run(80)
verify_text('X'*20,24,39)
keys(0)
verify_text('TREE MATCHES   1 / 1',9,5)
mgba.dll.retro_unload_game()

# Locate and return to a file on the second browser part.
def split(add):
    return add('CUSTOM',b''.join(directory_entry('Z%07d.GB'%i,0) for i in range(512))+
               directory_entry('ABC.GB',0),True)
browser(split)
keys(*search,4,8,5,2)
mgba.run(160)
verify_text('TREE MATCHES   1 / 1',9,5)
verify_text('/GAMES/CUSTOM',9,117)
keys(8)
mgba.run(240)
verify_text('ABC',24,24)
keys(0)
verify_text('TREE MATCHES   1 / 1',9,5)
mgba.dll.retro_unload_game()
print('Multi-page paths, skipped folders and locate after file 512 OK')

mgba.load(bytearray(Path('build/Breeze-T15.6.gba').read_bytes()))
mgba.run(80)
keys(10,3,4,4,8,5,8) # NOR > A-Z
verify_text("Advance Wars",24,24)
verify_text("Golden Sun",24,39)
verify_text("Metroid Fusion",24,54)
keys(3,4,4,8,4,4,8,5,8) # Move selected Metroid to top
verify_text("Metroid Fusion",24,24)
verify_text("Advance Wars",24,39)
keys(5,8,8,0,3,5,8) # Preview launch records the physical game
verify_text("Advance Wars",20,32)
keys(0,3,4,4,4,8,2)
verify_text("NOR MATCHES   1 / 1",9,5)
verify_text("Advance Wars",10,22)
keys(8,3,4,4,8,4,4,4,8) # Recent first
verify_text("Advance Wars",24,24)
mgba.dll.retro_unload_game()
print('NOR sorting, manual move, launch identity, search and recents OK')
mgba.dll.retro_deinit()
