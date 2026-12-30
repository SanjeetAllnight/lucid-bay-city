"""Render the planning overlay from tests/city_plan.cpp CSV on stdin."""
import csv
import sys

data=list(csv.reader(sys.stdin))
svg=['<svg xmlns="http://www.w3.org/2000/svg" width="1350" height="1050" viewBox="0 0 1350 1050">',
     '<title>Bay City planning map, north up, 2 by 2 km</title>',
     '<rect width="1350" height="1050" fill="#101925"/>',
     '<g font-family="DejaVu Sans" fill="#edf5fb">']
def text(x,y,s,size=18,color="#edf5fb",weight=400,anchor="start"):
    svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" font-weight="{weight}" text-anchor="{anchor}">{s}</text>')
def box(x,y,w,h,c):
    svg.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{c}"/>')
def line(x,y,a,b,c,w):
    svg.append(f'<path d="M{x},{y} L{a},{b}" stroke="{c}" stroke-width="{w}" fill="none"/>')

gold="#ffd28a"
sub="#b7cbd8"
text(60,51,"L U C I D    /    L I V I N G   C I T Y                                    01     URBAN PLANNING",16,gold,700)
text(60,106,"Bay City    /    District master plan",40,weight=700)
text(1290,102,"PROPOSAL     ·     2 × 2 km",18,sub,700,"end")
# North up, east right. 400 px per km. Map centre at (460,550).
colors=["#293d55","#215365","#644539","#254a64","#285146"]
box(60,150,800,800,colors[0])
poly=["60,150 860,150 652,358 268,358","860,150 860,950 652,742 652,358",
      "860,950 60,950 268,742 652,742","60,950 60,150 268,358 268,742"]
for points,c in zip(poly,colors[1:]):
    svg.append(f'<polygon points="{points}" fill="{c}"/>')
def coords(x,y):
    return 460+int(y)*.004,550-int(x)*.004
for kind,k,x,y in data:
    if kind!="road": continue
    a,b=coords(x,y)
    c,w=[("#7798a4",.65),("#afc8d1",1.55),("#f2efdf",3.2)][int(k)]
    line(a,150,a,950,c,w)
    line(60,b,860,b,c,w)
svg.append('<rect x="332" y="422" width="256" height="256" fill="none" stroke="#ffce85" stroke-width="2.3" stroke-dasharray="7 4"/>')
for kind,k,x,y in data:
    if kind!="site": continue
    a,b=coords(x,y)
    box(a-13,b-13,26,26,{"inlet":"#5cb5f9","park":"#73dda0","quay":"#8de1da"}.get(k,gold))
for east in [-160,160]:
    line(460+.4*east,877,460+.4*east,918,"#112535",10)
    line(460+.4*east,877,460+.4*east,918,"#f2efdf",4)
labels=[(460,480,"EAST MARKET"),(460,206,"NORTH HEIGHTS"),(741,449,"FOUNDRY EAST"),(460,784,"SOUTHBANK"),(165,449,"WEST END")]
for x,y,name in labels:
    w=len(name)*12+22
    box(x-w/2,y-23,w,34,"#101925")
    text(x,y,name,17,weight=700,anchor="middle")
for kind,k,x,y in data:
    if kind!="stop": continue
    a,b=coords(x,y)
    svg.append(f'<circle cx="{a}" cy="{b}" r="15" fill="#101925" stroke="white" stroke-width="2"/>')
    text(a,b+6,str(int(k)+1),16,weight=700,anchor="middle")
text(60,998,"N  ↑     NORTH UP",16,sub,700)
line(620,992,820,992,sub,3)
for a in [620,720,820]: line(a,984,a,1000,sub,3)
text(600,998,"500 m",16,sub,400,"end")
text(919,174,"Reserved sites",26,weight=700)
text(919,205,"Future changes to existing blocks",17,sub)
for n,(name,desc,color) in enumerate([
    ("01    East Market","Protect the survey and metro.",gold),
    ("02    North Heights","Tower and arrival plaza",gold),
    ("03    Foundry East","Freight yard and depot",gold),
    ("04    Southbank","Inlet, quays and two bridges","#5cb5f9"),
    ("05    West End","Neighbourhood park and school","#73dda0")]):
    y=255+n*90
    box(920,y-16,6,47,color)
    text(943,y,name,20,weight=700)
    text(943,y+30,desc,17,sub)
line(919,689,1285,689,"#60788c",1)
text(919,738,"Map key",24,weight=700)
for n,(color,width,label) in enumerate([("#f2efdf",3.2,"Arterial"),("#afc8d1",1.55,"Collector"),("#7798a4",.8,"Local street")]):
    y=777+37*n
    line(920,y,969,y,color,width)
    text(991,y+6,label,17,sub)
text(919,903,"Dashed gold   /   640 m survey area",17,gold)
text(919,939,"Numbers   /   Current travel stops",17,sub)
text(919,975,"Filled lots   /   Planned land uses",17,sub)
print("".join(svg)+"</g></svg>")
