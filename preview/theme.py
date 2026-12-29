"""Compile Breeze's 240x160 pixel UI artwork into the Air resource address map."""
import math, random, struct, re
from pathlib import Path
from PIL import Image,ImageDraw

def color(hexstr):
    r,g,b=bytes.fromhex(hexstr)
    return r//8+(g//8)*32+(b//8)*1024
def packed(im):
    return struct.pack('<%dH'%(im.width*im.height),*(r//8+(g//8)*32+(b//8)*1024 for r,g,b in im.getdata()))
bg='#101830'
panel='#202f50'
white='#e8f0ff'
# Keep this order in sync with the three existing saved preference values.
# Each pair is the main accent and the darker fill under light Setup text.
themes=(('#60eddb','#146981'), ('#90f078','#287040'), ('#ffc048','#885018'))
accent=themes[0][0]
muted='#95b3d6'
gold='#ffc658'
font=[bytes.fromhex(''.join(re.findall('0x(..)',line))) for line in Path('source/latin6x12.h').read_text().splitlines() if 'U+' in line]
def text(d,x,y,s,c=white):
    for ch in s:
        for j,row in enumerate(font[ord(ch)-32]):
            for i in range(6):
                if row & (128>>i):d.point((x+i,y+j),c)
        x+=6
letters=['11110 11001 11001 11110 11001 11001 11110','00000 00000 11011 11100 11000 11000 11000','00000 00000 01110 11001 11111 11000 01111','00000 00000 01110 11001 11111 11000 01111','00000 00000 11111 00011 00110 01100 11111','00000 00000 01110 11001 11111 11000 01111']
def mark(d,x,y,z,tint=accent):
    for j,row in enumerate(['       ###   ','      #   #  ','  #########  ','             ','############ ','           ##','   #####   ##','        ###  ']):
        for i,v in enumerate(row):
            if v=='#':d.rectangle((x+i*z,y+j*z,x+i*z+z-1,y+j*z+z-1),tint)
    for a,letter in enumerate(letters):
        for j,row in enumerate(letter.split()):
            for i,v in enumerate(row):
                if v=='1':
                    l=x+(16+a*6+i)*z
                    t=y+j*z
                    d.rectangle((l,t,l+z-1,t+z-1),white)
def splash():
    im=Image.new('RGB',(240,160))
    d=ImageDraw.Draw(im)
    rng=random.Random(17)
    for y in range(160):
        k=min(y/100,1)
        d.line((0,y,239,y),tuple(int(a*(1-k)+b*k) for a,b in zip((12,19,48),(43,148,185))))
    for _ in range(66):
        x,y=rng.randrange(240),rng.randrange(78)
        if y<20 or y>58 or x<36 or x>203:d.point((x,y),'#83b9db')
    d.ellipse((150,68,192,110),'#ffda94')
    for x,y,n in [(4,84,64),(130,88,52),(170,76,46),(200,65,33),(24,74,62)]:
        for i in range(8):
            k=rng.randrange(n)
            d.line((x+k,y+i%4,x+min(n,k+rng.randrange(6,24)),y+i%4),'#b1eee9')
    for shape,c in [([(0,80),(30,89),(59,79),(111,101),(150,95),(176,103),(217,80),(240,88)],'#487ea8'), ([(0,85),(43,96),(83,91),(120,106),(167,105),(205,95),(240,80)],'#285480')]:
        d.polygon(shape+[(240,120),(0,120)],c)
    for y in range(106,160):
        d.line((0,y,240,y),(24,154-(y-106)*2,178-(y-106)*2))
        for i in range(7):
            x=rng.randint(0,239);d.line((x,y,x+rng.randint(1,18),y),'#408db0')
        x=170+rng.randint(-12,5);d.line((x,y,x+rng.randint(1,14),y),'#ffe198')
    for side in (0,1):
        for x in range(115):
            xx=239-x if side else x
            h=round(81+0.52*x+6*math.sin(x/13)+12*side)
            d.line((xx,h,xx,159),bg)
            if rng.random()<0.42:
                r=rng.randrange(4,23)
                for j in range(r):
                    w=(j+(j%6))//6
                    d.line((xx-w,h-r+j,xx+w,h-r+j),bg)
    mark(d,43,26,3)
    text(d,72,55,'0.13.1 / AIR  T13.1',accent)
    return im
def header(tab,tint):
    im=Image.new('RGB',(240,20),'#172541')
    d=ImageDraw.Draw(im)
    mark(d,6,6,1,tint)
    for i,(x,w,t) in enumerate([(66,29,'NOR'),(98,24,'SD'),(125,34,'Setup'),(163,30,'Help')]):
        if i==tab:d.rounded_rectangle((x,3,x+w,16),4,tint)
        text(d,x+(w-len(t)*6)//2+1,4,t,bg if tab==i else muted)
    if tab>=2:text(d,204,4,'T13.1',white)
    return im

def resource(original):
    a=bytearray(original)
    def put(offset,im):
        b=packed(im)
        a[offset:offset+len(b)]=b
    put(0x4c90,splash())
    for tab,off in enumerate([0x17890,0x2a490,0x3d090,0x4fc90]):
        im=Image.new('RGB',(240,160),bg)
        d=ImageDraw.Draw(im)
        im.paste(header(tab,accent),(0,0))
        if tab==2:
            for i in range(4):d.rounded_rectangle((2,32+17*i,236,46+17*i),3,panel)
            text(d,7,113,'A  Edit    D-pad  Change    OK  Save',muted)
        put(off,im)
    # Eight 240x20 strips fit the unused 240x160 image slot exactly.
    # The four original screens above already contain the Lagoon headers.
    offset=0x62890
    for tint,_ in themes[1:]:
        for tab in range(4):
            strip=header(tab,tint)
            put(offset,strip)
            offset+=strip.width*strip.height*2
    assert offset==0x75490
    for i,(tint,focus) in enumerate(themes):
        struct.pack_into('<HH',a,0x94428+4*i,color(tint[1:]),color(focus[1:]))
    im=Image.new('RGB',(128,110),panel)
    d=ImageDraw.Draw(im)
    d.rounded_rectangle((0,0,127,109),6,outline='#497098')
    d.line((5,88,122,88),'#497098')
    put(0x8d610,im)
    im=Image.new('RGB',(120,80),panel)
    text(ImageDraw.Draw(im),15,33,'No artwork yet',muted)
    put(0x88090,im)
    for o,c in [(0,white),(2,'#175476'),(4,'#175476'),(6,bg),(12,'#364d72'),(14,accent),(16,gold),(18,'#ff8088'),(20,themes[0][1])]:
        struct.pack_into('<H',a,0x94410+o,color(c[1:]))
    return bytes(a)
