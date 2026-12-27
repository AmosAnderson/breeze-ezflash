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


def directory_entry(name, cluster, size=0, directory=False):
    """Single short name, plus one VFAT slot if the filename contains two dots."""
    stem, _, ext = name.upper().rpartition('.')
    if not stem:
        stem, ext = ext, ''
    alias = ('IMG~1' if '.' in stem else stem).ljust(8) + ext.ljust(3)
    entry = struct.pack('<11sB14xHI', alias.encode(), 16 if directory else 32, cluster, size)
    if '.' in stem:
        checksum = 0
        for b in alias.encode():
            checksum = (((checksum & 1) << 7) + (checksum >> 1) + b) & 255
        long = (name + '\0').ljust(13, '\uffff').encode('utf-16-le')
        entry = struct.pack('<B10sBBB12sH4s', 0x41, long[:10], 15, 0, checksum, long[10:22], 0, long[22:]) + entry
    return entry


def card(code, bmp, short_rom=False, saved_theme=None):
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
    games = add('GAMES', add('A.GBA', bytes(192)) + add('B.GBA', bytes(192)) + game, True)
    images = b''
    if bmp is not None:
        images = add(code + '.bmp', bmp)
        for char in reversed(code[:2]):
            if char != '.':
                images = add(char, images, True)
    root = games + add('IMGS', images, True)
    if saved_theme is not None:
        # The T6 preferences include padding before the checksum.
        pref = bytearray(4256)
        struct.pack_into('<II5B', pref, 0, 0x365a5242, 2, 1, 1, saved_theme, 1, 1)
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
mgba.dll.retro_deinit()
