from ctypes import *
from pathlib import Path
import struct
dll=CDLL(str(Path('../Air-tools/mgba_libretro.dll').resolve()))
class Info(Structure):
 _fields_=[('path',c_char_p),('data',c_void_p),('size',c_size_t),('meta',c_char_p)]
fmt=0
held=0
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
 return int(id==held and port==0 and held!=0)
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
dll.retro_get_memory_data.restype=c_void_p
card=bytearray(1024)
card[:3]=bytes([235,60,144])
card[3:11]=b'MSDOS5.0'
struct.pack_into('<HBHBHHBHHHII',card,11,512,1,1,1,128,8192,248,32,32,64,0,0)
card[54:62]=b'FAT16   '
card[510:516]=bytes([85,170,248,255,255,255])
rom=Path('build/save-test.gba').read_bytes().ljust(0x100000,bytes([255]))+card
buf=create_string_buffer(rom)
assert dll.retro_load_game(byref(Info(b'save.gba',addressof(buf),len(rom),None)))
for i in range(600):dll.retro_run()
result,step=struct.unpack('<II',string_at(dll.retro_get_memory_data(3)+0x14000,8))
print("Save test",hex(result),"step",step)
assert result==0x53415645
dll.retro_unload_game()
dll.retro_deinit()
