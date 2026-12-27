from ctypes import *
from pathlib import Path
from PIL import Image
dll=CDLL(str(Path('../Air-tools/mgba_libretro.dll').resolve()))
class Info(Structure):
 _fields_=[('path',c_char_p),('data',c_void_p),('size',c_size_t),('meta',c_char_p)]
fmt=0
held=-1
@CFUNCTYPE(c_bool,c_uint,c_void_p)
def environment(cmd,ptr):
 global fmt
 if cmd==10:
  fmt=c_int.from_address(ptr).value
  return True
 return False
@CFUNCTYPE(None,c_void_p,c_uint,c_uint,c_size_t)
def video(p,w,h,pitch):
 global frame
 if p: frame=(string_at(p,h*pitch),w,h,pitch)
@CFUNCTYPE(None)
def poll():pass
@CFUNCTYPE(c_int16,c_uint,c_uint,c_uint,c_uint)
def state(port,device,index,id):
 return int(id==held and port==0)
@CFUNCTYPE(c_size_t,c_void_p,c_size_t)
def audio(p,n):return n
@CFUNCTYPE(None,c_int16,c_int16)
def sample(a,b):pass
dll.retro_set_environment(environment)
dll.retro_set_video_refresh(video)
dll.retro_set_input_poll(poll)
dll.retro_set_input_state(state)
dll.retro_set_audio_sample_batch(audio)
dll.retro_set_audio_sample(sample)
dll.retro_init()
rom=Path('preview/Breeze-T6.gba').read_bytes()
buf=create_string_buffer(rom)
assert dll.retro_load_game(byref(Info(b'Breeze-T6.gba',addressof(buf),len(rom),None)))
def snap(name):
 data,w,h,pitch=frame
 print(name,w,h,fmt)
 im=Image.frombytes('RGB',(w,h),data,'raw',['BGR;15','BGRX','BGR;16'][fmt],pitch)
 assert (w,h)==(240,160) and len(im.getcolors(100000))>=4
 im.resize((w*3,h*3),0).save('preview/'+name+'.png')
def press(key):
 global held
 held=key
 for i in range(8):dll.retro_run()
 held=-1
 for i in range(14):dll.retro_run()
for i in range(24):dll.retro_run()
snap('Splash')
for i in range(50):dll.retro_run()
snap('Library')
press(3)
snap('Quick')
press(0)
press(10)
snap('NOR')
press(3)
for i in range(4):press(5)
press(8)
snap('Storage')
press(0)
press(11)
press(11)
snap('Setup')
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
snap('Restore')
press(0)
press(2)
snap('Artwork')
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
dll.retro_deinit()
