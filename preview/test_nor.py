from ctypes import *
from pathlib import Path
import struct,zlib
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
base = Path('build/nor-test.gba').read_bytes().ljust(0x100000,b'\xff')+Path('image.bin').read_bytes()[:0x95000]
def test(name, entries, expected, badmap=False, erased=False, cut=None, repair=0):
    rom=bytearray(base.ljust(0x1800000,b'\xff'))
    catalog=0x17a0000
    fat=0x17e0000
    if not erased:
        rom[catalog:catalog+8448]=bytes(8448)
        rom[fat:fat+960]=bytes(960)
    for slot,first,count in entries:
        pos=catalog+132*slot
        title='Test %02d.gba'%slot
        struct.pack_into('<100sH6xI',rom,pos,title.encode(),first,count<<17)
        if 64<=first and first+count<=1024:
            rom[fat+first-64:fat+first+count-64]=b'\xff'*count
    if cut:
        rom[0x1000000:0x1000004]=bytes.fromhex('2e0000ea')
        rom[0x10000b2]=0x96
        directory=rom[catalog:catalog+8448]
        sealed=directory+struct.pack('<II',zlib.crc32(directory),0x31435a42)
        rom[catalog:catalog+len(sealed)]=sealed
        mirror=fat+960
        rom[mirror:mirror+len(sealed)]=sealed
        struct.pack_into('<H',rom,0x17c0080,0)
        if cut=='map':rom[fat:fat+4000]=b'\xff'*4000
        if cut=='primary':rom[catalog:catalog+8400]=b'\xff'*8400
        if cut=='mode':struct.pack_into('<H',rom,0x17c0080,0x31)
        if cut=='both':
            rom[catalog]^=1
            rom[mirror]^=1
        if cut=='header':
            rom[catalog]^=1
            rom[0x10000b2]=0xff
    if badmap: rom[fat]^=255
    buf=(c_char*len(rom)).from_buffer(rom)
    assert dll.retro_load_game(byref(Info(b'test.gba',addressof(buf),len(rom),None)))
    for _ in range(180):dll.retro_run()
    assert dll.retro_get_memory_size(3)>=0x15024
    actual=struct.unpack('<12I',string_at(dll.retro_get_memory_data(3)+0x15000,48))
    print(name,actual)
    assert actual[0]==0x54455354 and actual[1:4]==expected
    assert actual[9:11]==(bool(repair),repair),actual
    assert not actual[11], f'Commit test failed at line {actual[11]}'
    assert actual[5:7]==(1,0)
    assert actual[7]==0, f'Patch check failed at nor_test.c line {actual[7]}'
    assert actual[8] == bool(expected[0] and any(e[1] == 64 for e in entries))
    if entries and expected[0]:assert actual[4]==min(e[1] for e in entries)
    dll.retro_unload_game()

test('empty',[],(1,0,0x800000))
test('populated',[(0,64,64),(1,128,128)],(1,2,256<<17))
test('first game deleted',[(1,128,8)],(1,1,64<<17))
test('fragmented',[(1,98,2),(8,64,16)],(1,2,80<<17))
test('all slots',[(i,64+2*i,2) for i in range(64)],(1,64,0))
test('all pages',[(0,64,512),(1,576,448)],(1,2,0))
test('zero size',[(0,64,0)],(0,0,0))
test('reserved area',[(0,0,2)],(0,0,0))
test('overflow',[(0,1023,2)],(0,0,0))
test('overlap',[(0,64,8),(1,70,8)],(0,0,0))
test('map mismatch',[(0,64,2)],(0,0,0),True)
test('erased',[],(0,0,0),erased=True)
for cut,repair in [('map',13),('primary',3),('mode',23),('both',0),('header',0),('map-bit',31)]:
    test(cut,[(0,64,2)],(0,0,0),badmap=cut=='map-bit',cut=cut,repair=repair)
test('sealed',[(0,64,2)],(1,1,66<<17),cut='valid')
dll.retro_deinit()
