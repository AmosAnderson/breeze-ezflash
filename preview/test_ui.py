from pathlib import Path
from PIL import Image
import mgba
from mgba import press, dll

mgba.load(bytearray(Path('build/Breeze-T15.6.gba').read_bytes()))
def snap(name):
 data,w,h,pitch=mgba.frame
 fmt=mgba.fmt
 print(name,w,h,fmt)
 im=Image.frombytes('RGB',(w,h),data,'raw',['BGR;15','BGRX','BGR;16'][fmt],pitch)
 assert (w,h)==(240,160) and len(im.getcolors(100000))>=4
 im.resize((w*3,h*3),0).save('build/'+name+'.png')
for i in range(24):dll.retro_run()
snap('Splash')
for i in range(50):dll.retro_run()
snap('Library')
press(3)
snap('Quick')
press(0)
press(10)
snap('NOR')
from theme import font
def check_label(text,x,y):
 vram=memoryview(mgba.screen()).cast('H')
 background=vram[y*240+x-1]
 for j,ch in enumerate(text):
  for row,bits in enumerate(font[ord(ch)-32]):
   for col in range(6):
    pixel=vram[(y+row)*240+x+j*6+col]
    assert (pixel!=background)==bool(bits & (128>>col)),(text,j,row,col)

# First physical game has FRAM actions. Second game has the short menu.
for slot in range(2):
 if slot:press(5)
 press(8)
 press(5)
 snap('ReadMenu'+str(slot))
 check_label('Check reads',60,44)
 if not slot:check_label('Mode B saves',60,100)
 press(8)
 snap('Checking')
 check_label('B  Cancel',18,132)
 if slot:
  mgba.run(45)
  snap('ReadResult')
  check_label('Reads consistent',18,55)
  check_label('32/32 pages   0 differed',18,73)
 else:
  press(0)
  snap('ReadCancelled')
  check_label('Check cancelled',18,55)
 press(0)
press(4)
press(8)
press(4)
press(8)
check_label('MODE B SAVES',20,14)
press(8)
snap('ModeB')
check_label('MODE B / OWNER UNKNOWN',12,10)
press(0)
press(3)
for i in range(4):press(5)
press(8)
snap('Storage')
press(8)
mgba.run(200)
snap('ReadMap')
check_label('160/160 pages   0 games flagged',18,31)
press(8)
check_label('Metroid Fusion',18,34)
press(7)
check_label('Advance Wars',18,34)
press(0)
press(3)
for i in range(4):press(5)
press(8)
press(0)
press(11)
press(11)
snap('Setup')
# Change Dec 26 to Dec 31, then switch to February in a non-leap year.
from theme import font, color
def verify_date(s):
 vram=memoryview(mgba.screen()).cast('H')
 for j,ch in enumerate(s):
  for row,bits in enumerate(font[ord(ch)-32]):
   for col in range(6):
    idx=(34+row)*240+58+j*6+col
    assert (vram[idx]==color("e8f0ff")) == bool(bits & (128>>col)), (s,j,row,col)
verify_date('2026/12/26')
for key in [8,7,7,4,4,4,4,4,6,4,4]:press(key)
verify_date('2026/02/28')
for key in [6,6,8]:press(key)
verify_date('2026/02/28')
print('RTC month and day clamping OK')
def mode_b():
 vram=memoryview(mgba.screen()).cast('H')
 return [vram[89*240+x]==color("60eddb") for x in (62,134)]
assert mode_b()==[True,False],mode_b()
for key in [5,5,5,8,7,8,7,8,10,11]:press(key)
assert mode_b()==[False,True],mode_b()
print('Mode B survives re-opening settings')
press(11)
snap('Help')
press(10)
press(10)
press(5)
press(8)
snap('Actions')
press(0)
press(3)
for i in range(5):press(5)
press(8)
snap('Options')
press(8)
press(8)
press(5)
press(5)
press(8)
press(0)
snap('Mint')
press(3)
for i in range(3):press(5)
press(8)
snap('SaveManager')
check_label('SAVE MANAGER',20,14)
press(8)
snap('Health')
check_label('SAVE HEALTH',12,10)
press(0)
press(0)
press(2)
snap('Artwork')
from theme import packed, splash
pixels=mgba.screen()
sample=packed(splash())
for y in range(80):
 assert pixels[(65+y)*480+232:(65+y)*480+472]==b''.join(sample[y*960+x*4:y*960+x*4+2] for x in range(120))
press(2)
press(3)
press(8)
snap('Favorites')
press(8)
snap('Jump')
press(8)
snap('Duplicate')
press(8)
snap('Installed')

dll.retro_unload_game()
def setup(fail=False):
 rom=bytearray(Path('build/Breeze-T15.6.gba').read_bytes())
 if fail:rom[0xffff0:0xffff4]=b'FAIL'
 mgba.load(rom)
 mgba.run(74)
 press(11)

for moves,expected in [
 ([7,7,4,7,7,7,7], '2026/12/27 12:45:00 SUN'),
 ([5,5,7,4,4,7,4,4,4,6,6,6], '2024/02/29 12:45:00 THU'),
 ([4,7,4,7,4,4,4,4,4,4,6,6,6], '2027/01/01 12:45:00 FRI')]:
 setup()
 for key in [8,*moves,8]:press(key)
 verify_date(expected)
 dll.retro_unload_game()
print('Automatic weekday, leap day and year rollover OK')

def selections():
 vram=memoryview(mgba.screen()).cast('H')
 return [vram[y*240+x]==color('60eddb') for x,y in ((62,55),(134,55),(62,72),(62,89),(134,89))]

for row,edit,later in [
 (1,[8,8,7,7,8],[5,8,7,8]),     # Reset, then confirm Auto Save
 (2,[8,8,7,8],[4,8,7,7,8]),     # Auto Save, then confirm Add-ons
 (3,[8,7,8,7,8],[4,8,7,8])]:    # Mode B, then confirm Auto Save
 setup(True)
 before=selections()
 assert before==[False,False,True,True,False],before
 for key in [5]*row+edit+[0]:press(key)
 assert selections()==before,(row,selections())
 for key in later+[10,11]:press(key)
 assert selections()==before,(row,selections())
 dll.retro_unload_game()
print('Failed Add-ons, Auto Save and Mode B edits stay rejected after a later save')
dll.retro_deinit()
