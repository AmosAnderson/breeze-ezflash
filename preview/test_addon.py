"""Run from the repository root after preview/build.py. No game files required."""
from ctypes import CFUNCTYPE, c_int16, c_uint, string_at
from pathlib import Path
import re
import struct
import subprocess
import mgba

base = Path('../Air-tools')
gcc = next(base.glob('xpack-*/bin/arm-none-eabi-gcc.exe'))
elf = Path('build/addon-test.elf')
rom = elf.with_suffix('.gba')
objcopy = gcc.with_name('arm-none-eabi-objcopy.exe')
subprocess.run([
    gcc, '-mcpu=arm7tdmi', '-mthumb', '-mthumb-interwork', '-Os', '-ffunction-sections',
    '-fdata-sections', '-I../Air-tools/libgba/include', '-Isource/ff16', '-Isource',
    '-Wl,--defsym=end=__end__', '-specs=build/gba.specs', '-specs=nosys.specs',
    base / 'devkitarm-crtls/gba_crt0.s', 'preview/addon_test.c', 'source/GBApatch.c',
    'source/gba_reset_cheat_patch.s', '-o', elf,
], check=True)
subprocess.run([objcopy, '-O', 'binary', elf, rom], check=True)
harness = rom.read_bytes().ljust(0xffff8, b'\xff')


def install(image, expected=0, fault=0):
    mgba.load(bytearray(harness + struct.pack('<II', len(image), fault) + image))
    try:
        addr = mgba.dll.retro_get_memory_data(3)
        for _ in range(150):
            mgba.run(30)
            ready, status, size, count = struct.unpack('<4I', string_at(addr, 16))
            if ready == 0x54455354:
                break
        assert ready == 0x54455354 and status == expected, (hex(ready), status, expected)
        if status:
            return
        result = bytearray(image.ljust(size, b'\xff'))
        for offset, value in struct.iter_unpack('<II', string_at(addr+16, count*8)):
            struct.pack_into('<I', result, offset, value)
        return result
    finally:
        mgba.dll.retro_unload_game()


def fixture(code, revision, sites):
    data = bytearray(max(0x10000, (max(sites, default=0)+1)*4))
    struct.pack_into('<I', data, 0, 0xea00002e)
    data[0xac:0xb0] = code
    data[0xbc] = revision
    for i, index in enumerate(sites):
        struct.pack_into('<I', data, index*4, (0x03007ffc, 0x03fffffc)[i%2])
    return data


def verify(image, sites):
    patched = install(image)
    assert image[:4] != patched[:4]
    for index in sites:
        struct.pack_into('<I', image, index*4, 0x03007ff4)
    assert image[4:] == patched[4:len(image)]


def check_sites():
    war0, war1 = [15395, 125819, 987429], [15406, 125843, 987554]
    for version, sites in enumerate([war0, war1]):
        verify(fixture(b'AWRE', version, sites), sites)
    verify(fixture(b'AWRE', 1, war0+war1), war1)
    verify(fixture(b'AWRE', 0, war1), war1)
    install(fixture(b'AWRE', 3, war0+war1), 5)
    install(fixture(b'AWRE', 0, [75]), 5)
    install(fixture(b'AWRE', 1, war1[:2]), 5)
    for fault in (1, 2):
        install(fixture(b'AWRE', 1, war1), 1, fault)
    red = [144, 448, 1838703]
    verify(fixture(b'BPRE', 1, red), red)

    # AX4J's second row is Rev 2, and its third row is Rev 1. All
    # three builds share two early sites but differ on subsequent pages.
    later = [158, 2788, 213366, 238849, 238942, 257477, 257702]
    verify(fixture(b'AX4J', 1, later), later)

    # All 42 Kirby Europe sites, including the late 0x2f730f literal.
    table = Path('source/reset_table.h').read_text(errors='ignore').splitlines()
    row = next(line for line in table if line.startswith('0x504B3741,'))
    sites = [int(s, 16) for s in re.findall(r'0x\w+', row.split('//')[0])[2:]]
    assert len(sites) == 42 and 0x85 in sites and 0x2f730f in sites
    verify(fixture(b'A7KP', 0, sites+[0x86]), sites)

    # Generic fallback and all three observed indirect stack setups.
    install(fixture(b'TEST', 0, [32]), 5)
    verify(fixture(b'TEST', 0, [0x8001]), [0x8001])
    for branch in (0xe1a00000, 0xea7fffff):
        image = fixture(b'TEST', 0, [75])
        struct.pack_into('<I', image, 0, branch)
        install(image, 5)
    for literal, pointer in [(0x1c8, 0x080055ac), (0x1b8, 0x0803a08c),
                             (0x1b8, 0x08008f88), (0x1c8, 0x03007f00)]:
        image = fixture(b'0000', 0, [120])
        struct.pack_into('<4I', image, 0xf4, 0xe3a0001f, 0xe121f000,
                         0xe59fd000+(literal-0x104), 0xe59dd000 if pointer >= 0x08000000 else 0xe1a00000)
        struct.pack_into('<I', image, literal, pointer)
        verify(image, [120])
    print('Passed native stack, IRQ revision, fallback and I/O checks', flush=True)


@CFUNCTYPE(c_int16, c_uint, c_uint, c_uint, c_uint)
def keys(port, device, index, button):
    return int(port == 0 and button in held)


def check_reset():
    global held
    held = ()
    mgba.dll.retro_set_input_state(keys)
    for flag in (0, 1):
        obj = Path('build/addon-reset.o')
        raw = obj.with_suffix('.bin')
        subprocess.run([gcc, '-mcpu=arm7tdmi', '-c', 'preview/addon_reset.s',
                        f'-Wa,--defsym,BOOT_FLAG={flag}', '-o', obj], check=True)
        subprocess.run([objcopy, '-O', 'binary', '-j', '.text', obj, raw], check=True)
        image = bytearray(raw.read_bytes())
        image[4:192] = harness[4:192]
        image[0xac:0xb0] = b'TEST'
        mgba.load(install(image).ljust(0x100000, b'\xff'))
        mgba.run(40)
        addr = mgba.dll.retro_get_memory_data(3)
        boots, irqs = struct.unpack('<II', string_at(addr, 8))
        assert boots == 1 and irqs > 0, (flag, boots, irqs)
        held = (3, 10, 11)  # Start + L + R
        mgba.run(18)
        held = ()
        mgba.run(40)
        assert int.from_bytes(string_at(addr, 4), 'little') == 2, flag
        mgba.dll.retro_unload_game()
    print('Passed L+R+Start with BIOS boot selectors 0 and 1')


if __name__ == '__main__':
    check_sites()
    check_reset()
    mgba.dll.retro_deinit()
