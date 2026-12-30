"""Original printed graphics for the generated street kit. Run with .venv/bin/python."""
from functools import lru_cache
from pathlib import Path
from math import cos, sin, tau
from PIL import Image, ImageDraw, ImageFont

HERE=Path(__file__).resolve().parent
FONTS=HERE.parents[1]/'game'
S=3
atlas=Image.new('RGB',(2048*S,2048*S),'#192128')
d=ImageDraw.Draw(atlas)

# Two rows of four businesses per district, in the order used by StreetPattern.h.
shops=[
 [('Barley & Rye','BREAD  /  PASTRY'), ('EAST CUT','BARBERS'), ('Lantern','TEA HOUSE'),
  ('CHROMA','PHOTO LAB'), ('Sparrow','RAMEN KITCHEN'), ('LOOP 33','RECORDS'),
  ('Milk Glass','DINER'), ('GOLD LEAF','FLOWERS')],
 [('AXIS','NORTH PLAZA'), ('Linea','ARCHITECTS'), ('STONE & CO','PRIVATE BANK'),
  ('KINETIC','HEALTH CLUB'), ('Arc Light','LOBBY'), ('CIVIC','EXCHANGE'),
  ('Sable','GALLERY'), ('N° 8','COFFEE BAR')],
 [('TIDEWAY','MARINE SUPPLY'), ('CROSS DOCK','EXPRESS FREIGHT'), ('WELD 09','METAL WORKS'),
  ('RED IRON','MACHINE TOOLS'), ('EAST YARD','DEPOT'), ('LINER','PACKING CO.'),
  ('BOLT','SERVICE BAY'), ('SOUTH RAIL','LOGISTICS')],
 [('Breakwater','SEAFOOD'), ('PIER PRESS','PRINT STUDIO'), ('Drift','SURF SHOP'),
  ('PORTSIDE','BAKEHOUSE'), ('SALT AIR','BATHS'), ('Low Water','FISH MARKET'),
  ('The Heron','GUEST ROOMS'), ('TIDELINE','MARINE CO.')],
 [('WILLOW','GROCER'), ('Field Notes','BOOKSHOP'), ('LINDEN','BICYCLE WORKS'),
  ('Bell & Finch','APOTHECARY'), ('Orchard','FRUIT & VEG'), ('ACORN','COFFEE'),
  ('Common Table','KITCHEN'), ('ELM','LAUNDERETTE')]]
palettes=[
 [('76281f','ffe1a1'),('123837','f6f2d8'),('d8c998','332624'),('282639','ff9e7a')],
 [('102836','edd3a0'),('2a343b','dcecf0'),('a69372','16292f'),('14252f','9cdddf')],
 [('25313b','ffbb50'),('b5502d','fff3db'),('e5b35e','182731'),('2f434b','f5f0d2')],
 [('264550','f5dfa9'),('ead7ae','1c3d4b'),('20645e','f5e6be'),('203949','d6e9ec')],
 [('284436','fff0bc'),('cfbe99','35281c'),('553633','fad1a5'),('353b32','c3d7aa')]]
def xy(*a):
    return tuple(round(i*S) for i in a)
def rect(x,y,w,h,col):
    d.rectangle(xy(x,y,x+w-1/S,y+h-1/S),fill=col)
def line(points,color,w=2):
    d.line([xy(*p) for p in points],color,round(w*S),joint='curve')
def disc(x,y,r,c):
    d.ellipse(xy(x-r,y-r,x+r,y+r),c)
@lru_cache(maxsize=128)
def font(family,size):
    return ImageFont.truetype(str(FONTS/(family+'.ttf')),size*S)
def label(x,y,title,color,size,width,family='bold',anchor='mm'):
    while font(family,size).getlength(title)>width*S and size>8:
        size-=1
    d.text(xy(x,y),title,color,font=font(family,size),anchor=anchor)
def emblem(x,y,zone,a,b,variant):
    if zone==0:
        disc(x,y,34,a)
        for i in range(3): rect(x-23,y-12+i*11,46-10*(i==1),5,b)
    if zone==1:
        for i,h in enumerate((33,61,46)): rect(x-28+i*21,y+29-h,14,h,a)
    if zone==2:
        for i in (-1,0,1): line([(x+i*20-8,y+27),(x+i*20+8,y-27)],a,10)
    if zone==3:
        disc(x,y-12,17,a)
        for j in range(3): line([(x+i,y+5+j*9+3*sin(.145*i)) for i in range(-35,36)],a,3)
    if zone==4:
        for i in range(5):
            t=i*tau/5+.32*variant
            disc(x+19*cos(t),y+19*sin(t),13,a)
        disc(x,y,9,b)

for z,items in enumerate(shops):
    for k,(title,tag) in enumerate(items):
        x,y=(k%4)*512,(2*z+k//4)*128
        bg,ink=['#'+s for s in palettes[z][(k+z+k//4)%4]]
        rect(x,y,512,128,bg)
        if k%3==0:
            emblem(x+64,y+62,z,ink,bg,k)
            label(x+119,y+47,title,ink,57,368,'bold','lm')
            label(x+120,y+96,' '.join(tag),ink,17,360,'mono','lm')
        elif k%3==1:
            rect(x+18,y+16,476,3,ink)
            rect(x+18,y+109,476,3,ink)
            label(x+171,y+61,title,ink,58,279)
            rect(x+330,y+32,2,64,ink)
            for i,word in enumerate(tag.split()):
                label(x+417,y+64+(i-(len(tag.split())-1)*.5)*25,word,ink,21,125,'mono')
        else:
            label(x+256,y+45,title,ink,65,451,'sans' if z in (0,3,4) else 'bold')
            label(x+256,y+96,' '.join(tag),ink,18,355,'mono')
            for sign in (-1,1): disc(x+256+sign*210,y+93,4,ink)

posters=[('Open Yard','STUDIO VISITS','25—26 MAY','f2c477','172f42','b34028'),
         ('TIDE','PIER GALLERY','10 JUN — 15 JUL','184458','e2dfc7','e29856'),
         ('West End','FLOWER SHOW','SUNDAY  10—16','f0ddae','263c2c','9a403d'),
         ('Bay Run','5 KM  /  10 KM','SUNDAY  08.00','9e3723','ffe4b0','1c3038'),
         ('NIGHTS','EAST CINEMA','SCREEN 02  /  21.00','222134','ffb68c','cf4548'),
         ('DISPLAY','DESIGN WEEK','12—18 SEP','eee0c7','19384b','356b63'),
         ('SOUTH','COASTAL WALKS','SATURDAY  09.30','1e4d4e','ffdead','e7754c'),
         ('Market','PAPER FAIR','SUN  09—17','c7d4be','262e31','b74025')]
for i,(title,what,when,bg,a,b) in enumerate(posters):
    x,y=i*256,1280
    bg,a,b='#'+bg,'#'+a,'#'+b
    rect(x,y,256,384,bg)
    label(x+128,y+34,'B A Y   C I T Y',a,14,200,'mono')
    rect(x+24,y+52,208,2,a)
    label(x+128,y+91,title,a,55,211)
    cx,cy=x+128,y+204
    if i%4==0:
        for j in range(7): disc(cx-34+j*11,cy,64-j*5,a if j%2 else b)
    elif i%4==1:
        disc(cx+25,cy-29,42,b)
        for j in range(9): line([(cx+k,cy+j*8+11*sin(.047*k+j*.31)) for k in range(-98,99)],a,3)
    elif i%4==2:
        for j in range(8): disc(cx+48*cos(j*tau/8),cy+48*sin(j*tau/8),25,a)
        disc(cx,cy,35,b)
    else:
        for j in range(-4,5): line([(cx-77+j*6,cy+46-j*7),(cx+26+j*6,cy-46-j*7)],b if j<1 else a,7)
    label(x+128,y+309,what,a,20,207)
    label(x+128,y+349,when,a,15,210,'mono')

labels=[('KEEP CLEAR','LOADING ZONE'),('DELIVERIES','USE SIDE DOOR'),('FREIGHT','CHECK IN HERE'),
        ('CAUTION','FORKLIFTS'),('NO PARKING','24 HOURS'),('DESPATCH','BAY OFFICE'),
        ('GOODS IN','MON — SAT'),('WORKSHOP','STAFF ONLY'),('LEASE','BAY PROPERTY'),
        ('OPEN','DAILY  8 — 6'),('PICK UP','ONLINE ORDERS'),('LIFT','LEVELS  1 — 9'),
        ('LOBBY','MAIN ENTRANCE'),('BIKES','USE RACKS'),('RESIDENTS','ENTRY'),
        ('SHIPPING','RECEIVING')]
for i,(a,b) in enumerate(labels):
    x,y=i%8*256,1664+i//8*128
    bg,ink=[('#dddac4','#142832'),('#212e37','#f1eaca'),('#b83926','#f8e6bb'),('#f2b440','#15202a')][i%4]
    rect(x,y,256,128,bg)
    rect(x+15,y+16,226,5,ink)
    label(x+128,y+51,a,ink,37,222)
    label(x+128,y+94,b,ink,18,220,'mono')
for i,c in enumerate('0123456789ABCDEF'):
    x,y=i*128,1920
    rect(x,y,128,128,'#17242a')
    label(x+64,y+62,c,'#ffeed6',101,99)
atlas.resize((2048,2048),Image.Resampling.LANCZOS).save(HERE/'BlockPrints.png')
