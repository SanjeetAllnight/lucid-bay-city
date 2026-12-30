"""Draw the district's original storefront light boxes and wayfinding."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

dest=Path(__file__).resolve().parents[1]/'game'
stores=[
 ('NORTH  PACIFIC','HOTEL   &   RESIDENCES','182732','ffdf98'),
 ('ARCADE  77','GAMES    /    BAR','240e21','ff3f75'),
 ('MOSS  COFFEE','ROASTERY    •    DAILY','203931','fff4c5'),
 ('M E R I D I A N','BANK    /    ATM','112338','55d8ff'),
 ('CORNER MART','GROCERIES  24/7','bd2c14','fff9cd'),
 ('SEAPORT','RECORDS    &    BOOKS','15181a','ffbe4f'),
 ('C I N E M A','TICKETS    /    SCREEN  01','611622','ffeeab'),
 ('CENTRAL','PHARMACY   +','153835','59ffca'),
 ('NOODLE CLUB','RAMEN  •  OPEN LATE','301e13','ff6c39'),
 ('L U M E N','DESIGN    STUDIO','15242a','a9ecff'),
 ('BAY CITY','LAUNDRY   &   DRY CLEANING','22344b','ccefff'),
 ('N I G H T   O W L','LIVE MUSIC    •   LEVEL 2','201a2e','ec94fc'),
 ('EAST MARKET','E   32   ST','114a3c','effffd'),
 ('WEST STATION','W   48   ST','114a3c','effffd'),
 ('HARBOR EXCHANGE','H   12   ST','114a3c','effffd'),
 ('CANAL   AVE','NORTH   /   01','114a3c','effffd')]
img=Image.new('RGB',(1024,128*len(stores)))
draw=ImageDraw.Draw(img)
for i,(title,tag,base,lit) in enumerate(stores):
    y=i*128
    draw.rectangle((0,y,1024,y+127),fill='#'+base)
    draw.rectangle((12,y+10,1011,y+117),outline='#'+lit,width=2)
    size=75
    while True:
        font=ImageFont.truetype(str(dest/('bold.ttf' if i%3!=0 else 'sans.ttf')),size)
        if font.getlength(title)<620:break
        size-=1
    draw.text((344,y+60),title,font=font,fill='#'+lit,anchor='mm')
    draw.line((681,y+30,681,y+98),fill='#'+lit,width=2)
    n=min(26,int(475/len(tag)))
    draw.text((844,y+62),tag,font=ImageFont.truetype(str(dest/'mono.ttf'),n),fill='#'+lit,anchor='mm')
img.save(dest/'signs.png')
