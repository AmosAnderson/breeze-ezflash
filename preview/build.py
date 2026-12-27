from pathlib import Path as P
import subprocess as sp,sys
base=P(__file__).resolve().parents[2]/'Air-tools'
gcc=str(next(base.glob('xpack-*/bin/arm-none-eabi-gcc.exe')))
lib=base/'libgba'
crt=base/'devkitarm-crtls'
if sys.argv[1:] and sys.argv[1:] not in (['preview'],['art-test'],['nor-test'],['save-test']):
 raise SystemExit('Choose preview, art-test, nor-test, save-test or no argument for hardware')
preview='preview' in sys.argv
art_test='art-test' in sys.argv
nor_test='nor-test' in sys.argv
save_test='save-test' in sys.argv
out=P('build')
out.mkdir(exist_ok=True)
def run(*a):
 r=sp.run(list(map(str,a)),capture_output=True)
 with (out/'build.log').open('ab') as f:f.write(r.stderr)
 if r.returncode: print(r.stderr.decode(errors='replace')[:1500]);sys.exit(1)
 return r.stdout.decode().strip()
(out/'build.log').write_text('')
flags=['-mcpu=arm7tdmi','-mthumb','-mthumb-interwork','-Os','-fcommon','-fstack-usage','-ffunction-sections','-fdata-sections','-I'+str(lib/'include'),'-Isource/ff16','-Isource']
objs=[]
for f in [crt/'gba_crt0.s']+list((lib/'src').glob('*.s'))+[lib/'src'/x for x in ['CpuSet.c','input.c','interrupt.c','IntrWait.c']]+[f for f in P('source').rglob('*') if f.suffix in ('.c','.s')]:
 o=out/(('lib_' if f.is_absolute() else '')+f.name+'.o')
 run(gcc,*flags,'-c',f,'-o',o)
 if f.name!='Reset.s':objs.append(o)
spec=out/'gba.specs'
# The portable GCC distribution lacks devkitARM's sync-none.specs and heap symbol.
spec.write_text(f"*link:\n+ -T {(crt/'gba_cart.ld').as_posix()} --gc-sections\n\n*startfile:\ncrti%O%s crtbegin%O%s\n\n")
(out/'heap.c').write_text('void *fake_heap_end;')
if preview:
 objs += [P('preview/menu.c')]+['-Wl,--wrap='+f for f in 'main Load_Thumbnail rtc_get rtc_enable rtc_disenable rtc_set Read_SET_info Save_SET_info'.split()]
if nor_test:
 objs += [P('preview/nor_test.c'),'-Wl,--wrap=main']
if save_test:
 objs += [P('preview/save_test.c')]+['-Wl,--wrap='+f for f in 'main disk_read disk_write get_fattime SetRampage ReadSram WriteSram'.split()]
if art_test:
 objs += [P('preview/art_test.c')]+['-Wl,--wrap='+f for f in 'main disk_read disk_write get_fattime rtc_enable rtc_gettime rtc_disenable'.split()]
elf=out/('art-test.elf' if art_test else 'save-test.elf' if save_test else 'nor-test.elf' if nor_test else 'preview.elf' if preview else 'air.elf')
run(gcc,*[f for f in flags if f != '-fstack-usage'],out/'heap.c','-Wl,--defsym=end=__end__','-specs='+str(spec),'-specs=nosys.specs','-Wl,-Map,'+str(elf.with_suffix('.map')),*objs,'-o',elf)
symbols = run(gcc.replace('gcc.exe','nm.exe'),elf).splitlines()
addresses = {r[2]:int(r[0],16) for line in symbols if len(r:=line.split())==3}
free = addresses['__eheap_end'] - addresses['__eheap_start']
stack = addresses['__sp_usr'] - addresses['__iheap_start']
print(f'EWRAM spare {free} bytes, IWRAM stack space {stack} bytes')
if free < 4096 or stack < 8192:
 raise SystemExit('Insufficient memory headroom')
if {'FW_update', 'Check_FW_update', 'LoadChinese', 'acHZK12'} & addresses.keys():
 raise SystemExit('Unexpected updater or language module')
run(gcc.replace('gcc.exe','objcopy.exe'),'-O','binary',elf,out/'demo.gba' if preview else elf.with_suffix('.gba'))
print(run(gcc.replace('gcc.exe','size.exe'),elf))


if preview:
 data=bytearray((out/'demo.gba').read_bytes())
 data[0xa0:0xb0]=b'BREEZE T6.2 ' + b'APVE'
 data[0xbd]=(-sum(data[0xa0:0xbd])-25)&255
 from theme import resource
 image=resource(P('image.bin').read_bytes())
 assert len(data)<0x100000
 data=data.ljust(0x100000,b'\xff')+bytes(0x2648)+image[0x2648:0x94450]
 P('preview/Breeze-T6.2.gba').write_bytes(data)
