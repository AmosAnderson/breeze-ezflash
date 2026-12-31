from ctypes import *
from pathlib import Path
import struct,zlib
from air_tools import base as tools_dir, require
dll=CDLL(str(require(tools_dir/'mgba_libretro.dll')))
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
def test(name, entries, expected, badmap=False, erased=False, cut=None, repair=0,
         missing=None, mode=None, metadata=None, lynx=False, stuck=False, fail_at=0, tear=None):
    rom=bytearray(base.ljust(0x1800000,b'\xff'))
    # Writes are recorded in order. 1 is the map/mirror, 2 the settings,
    # 3 the primary directory. A nonzero fail_at simulates an interrupted write.
    struct.pack_into('<H',rom,0x1fff00,fail_at)
    catalog=0x17a0000
    fat=0x17e0000
    if not erased:
        rom[catalog:catalog+8448]=bytes(8448)
        rom[fat:fat+960]=bytes(960)
    if not entries:
        rom[0x1000000:0x1020000]=b'\x5a'*0x20000
        rom[0x1000000:0x1000004]=bytes.fromhex('2e0000ea')
        rom[0x10000b2]=0x96
        if stuck: rom[0x103ffff]=0x7f
    for slot,first,count in entries:
        pos=catalog+132*slot
        title='Test %02d.gba'%slot
        struct.pack_into('<100sH6xI',rom,pos,title.encode(),first,count<<17)
        if 64<=first and first+count<=1024:
            rom[fat+first-64:fat+first+count-64]=b'\xff'*count
            # mGBA exposes an immutable 8 MiB window for all flash banks.
            header=0x1000000+((first<<17)&0x7fffff)
            if header<catalog:
                rom[header:header+4]=bytes.fromhex('2e0000ea')
                rom[header+0xb2]=0x96
        if first==64:
            if lynx:
                rom[pos:pos+100]=b'Game.lnx'.ljust(100,b'\0')
                rom[pos+112:pos+114]=bytes([0xee,6])
            struct.pack_into('<H',rom,0x17c0080,(0x10 if lynx else 0) if mode is None else mode)
    if metadata is not None:
        rom[catalog+112:catalog+114]=bytes(metadata)
    if missing:
        slot,fill=missing
        pos=catalog+132*slot
        rom[pos:pos+132]=bytes([fill])*132
    directory=rom[catalog:catalog+8448]
    goodmap=rom[fat:fat+960]
    if cut:
        sealed=directory+struct.pack('<II',zlib.crc32(directory),0x31435a42)
        rom[catalog:catalog+len(sealed)]=sealed
        mirror=fat+960
        rom[mirror:mirror+len(sealed)]=sealed
        if cut.startswith('ref'):
            record=bytearray(3964)
            struct.pack_into('<III',record,0,zlib.crc32(directory)^(cut=='ref-stale'),1,0x12345678)
            record[3844]=1 if cut=='ref-partial' else 3
            record+=struct.pack('<II',zlib.crc32(record),0x31525a42)
            if cut=='ref-corrupt':record[4]^=1
            for side,pos in enumerate([catalog,mirror]):
                copy=record[:]
                if side and cut=='ref-conflict':
                    copy[8]^=1
                    struct.pack_into('<I',copy,3964,zlib.crc32(copy[:3964]))
                if tear and side==tear[0]:copy=copy[:tear[1]]
                if side and cut=='ref-bad-mirror':copy[4]^=1
                rom[pos+len(sealed):pos+len(sealed)+len(copy)]=copy
        if cut=='map':rom[fat:fat+4000]=b'\xff'*4000
        if cut=='primary':rom[catalog:catalog+8400]=b'\xff'*8400
        if cut=='primary-byte':rom[catalog]^=1
        if cut=='mirror-byte':rom[mirror]^=1
        if cut=='split':
            rom[catalog]^=1
            struct.pack_into('<I',rom,catalog+8448,zlib.crc32(rom[catalog:catalog+8448]))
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
    assert dll.retro_get_memory_size(3)>=0x15054
    result=dll.retro_get_memory_data(3)+0x15000
    for _ in range(2048 if not entries else 360):
        dll.retro_run()
        if c_uint.from_address(result).value==0x54455354: break
    actual=struct.unpack('<21I',string_at(result,84))
    assert actual[20]==(0x12345678 if cut in ('ref','ref-bad-mirror') else 0),(name,actual)
    assert actual[0]==0x54455354 and actual[1:4]==expected,(name,actual)
    assert actual[9:11]==(bool(repair and not fail_at),repair),(name,actual)
    assert not actual[11], f'Commit test failed at line {actual[11]}'
    if '2' in str(repair): assert actual[12]==(0x10 if lynx else 0)
    if '1' in str(repair): assert actual[13]==zlib.crc32(goodmap)
    if repair and repair!=2: assert actual[14]==zlib.crc32(directory)
    if missing: assert actual[15]==zlib.crc32(goodmap)
    assert not actual[16], f'Allocator test failed at line {actual[16]}'
    assert not actual[17], f'Native install / format failed at line {actual[17]}'
    assert not actual[18], f'Flash polling failed at line {actual[18]}'
    assert not actual[19], f'Read consistency check failed at line {actual[19]}'
    assert actual[5:7]==(1,0)
    assert actual[7]==0, f'Patch check failed at nor_test.c line {actual[7]}'
    assert actual[8] == bool(expected[0] and any(e[1] == 64 for e in entries))
    if entries and expected[0]:assert actual[4]==min(e[1] for e in entries)
    print(name,'passed')
    dll.retro_unload_game()

test('empty',[],(1,0,0x800000))
test('padding verify failure',[],(1,0,0x800000),stuck=True)
test('populated',[(0,64,64),(1,128,128)],(1,2,256<<17))
test('first game deleted',[(1,128,8)],(1,1,64<<17))
test('fragmented',[(1,98,2),(8,64,16)],(1,2,80<<17))
test('all slots',[(i,64+2*i,2) for i in range(64)],(1,64,0))
test('all pages',[(0,64,512),(1,576,448)],(1,2,0))
test('zero size',[(0,64,0)],(0,0,0))
test('reserved area',[(0,0,2)],(0,0,0))
test('overflow',[(0,1023,2)],(0,0,0))
test('overlap',[(0,64,8),(1,70,8)],(0,0,0))
for seal in (None, 'valid'):
    for metadata in ((0xee,2),(0xff,0)):
        test(f'inconsistent game type or mode {metadata} {seal}',[(0,64,2)],(0,0,0),
             metadata=metadata,cut=seal)
test('map mismatch',[(0,64,2)],(0,0,0),True,repair=13)
test('erased',[],(0,0,0),erased=True)
for cut,repair in [('map',1),('primary',3),('primary-byte',3),('mirror-byte',1),
                   ('mode',2),('both',0),('header',0),('map-bit',1)]:
    test(cut,[(0,64,2)],(0,0,0),badmap=cut=='map-bit',cut=cut,repair=repair)
test('sealed',[(0,64,2)],(1,1,66<<17),cut='valid')
for cut in ('ref','ref-stale','ref-partial','ref-corrupt','ref-conflict','ref-bad-mirror'):
    test(cut,[(0,64,2)],(1,1,66<<17),cut=cut)
for side in range(2):
    for length in (0,2,2050,3846,3966,3970):
        test(f'torn trailer {side} at {length}',[(0,64,2)],(1,1,66<<17),cut='ref',tear=(side,length))
test('newer valid mirror wins',[(0,64,2)],(0,0,0),cut='split',repair=3)
test('restore primary before map',[(0,64,2)],(0,0,0),cut='primary',badmap=True,repair=31)
test('keep sole mirror on failure',[(0,64,2)],(0,0,0),cut='primary',badmap=True,repair=3,fail_at=3)
test('keep sole primary on failure',[(0,64,2)],(0,0,0),cut='mirror-byte',repair=1,fail_at=1)
test('mirror repair preserves order',[(0,66,2),(1,64,2)],(0,0,0),cut='mirror-byte',repair=1)
test('legacy Lynx stale mode',[(0,64,2)],(0,0,0),mode=0x31,lynx=True,repair=2)
test('legacy Lynx correct mode',[(0,64,2)],(1,1,66<<17),lynx=True)
for slot in range(3):
    for fill in (0,255):
        test(f'legacy missing slot {slot}, fill {fill}',[(0,64,2),(1,66,2),(2,68,2)],
             (0,0,0),missing=(slot,fill))
for cut in (None,'valid'):
    test(f'odd start {cut}',[(0,65,2)],(0,0,0),cut=cut)
    test(f'odd length {cut}',[(0,64,1)],(0,0,0),cut=cut)
dll.retro_deinit()
