"""Run from the repository root after preview/build.py has made build/gba.specs."""
from ctypes import string_at
from pathlib import Path
import struct
import subprocess
import mgba

base = Path('../Air-tools')
gcc = next(base.glob('xpack-*/bin/arm-none-eabi-gcc.exe'))
elf = Path('build/cheat-test.elf')
rom = elf.with_suffix('.gba')
subprocess.run([
    gcc, '-mcpu=arm7tdmi', '-mthumb', '-mthumb-interwork', '-Os', '-ffunction-sections',
    '-fdata-sections', '-I../Air-tools/libgba/include', '-Isource/ff16', '-Isource',
    '-Wl,--defsym=end=__end__', '-specs=build/gba.specs', '-specs=nosys.specs',
    base / 'devkitarm-crtls/gba_crt0.s', 'preview/cheat_test.c', '-o', elf,
], check=True)
subprocess.run([gcc.with_name('arm-none-eabi-objcopy.exe'), '-O', 'binary', elf, rom], check=True)
mgba.load(bytearray(rom.read_bytes()))
assert mgba.dll.retro_get_memory_size(3) >= 0x1400c
for _ in range(50):
    mgba.run(100)
    status, checks, line = struct.unpack('<III', string_at(mgba.dll.retro_get_memory_data(3)+0x14000, 12))
    if status or line:
        break
mgba.dll.retro_unload_game()
mgba.dll.retro_deinit()
assert status == 0x43485431, (hex(status), checks, line)
print('Passed', checks, 'cheat parser and menu checks')
