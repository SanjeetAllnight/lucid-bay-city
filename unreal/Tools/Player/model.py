"""Build the Bay City surveyor in Blender. All measurements are cm, +X faces forward."""
import bpy
import numpy as np
from math import sin, cos, tau, pi, sqrt, exp, copysign
from mathutils import Vector as V
from mathutils.bvhtree import BVHTree
from pathlib import Path

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
WORK=ROOT/'build/ue/avatar'
WORK.mkdir(parents=True,exist_ok=True)
anatomy=np.load(HERE/'anatomy.npz')

bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
verts,faces,tints,weights=[],[],[],[]
bones={'chest':(0,0,96),'head':(2,0,152)}
for side,s in [('l',-1),('r',1)]:
    bones.update({side+'_thigh':(0,s*9,96),side+'_shin':(0,s*9,52.5),side+'_boot':(0,s*9,9),
                  side+'_arm':(0,s*22,136),side+'_fore':(0,s*22,107),side+'_hand':(0,s*22,82)})
# Finish indices are shared with player.hlsl. The three UV channels carry the
# weave coordinates, the garment's dye and the surface type in one draw section.
NYLON,KNIT,CANVAS,LEATHER,SKIN,METAL,GLASS,RUBBER,HAIR,REFLECT=range(10)
rust=(0xc1542b,NYLON)
clay=(0x9a3e20,NYLON)
dark=(0x202933,CANVAS)
yoke=(0x28343c,NYLON)
pants=(0x303c49,CANVAS)
pocket=(0x394857,CANVAS)
web=(0x1a2024,CANVAS)
pack=(0x364b52,CANVAS)
pipe=(0x607277,NYLON)
leather=(0x813f24,LEATHER)
gold=(0xe2a33b,KNIT)
wool=(0x3c4545,KNIT)
sole=(0xb7ad95,RUBBER)
rubber=(0x191d21,RUBBER)
gun=(0x556165,METAL)
alloy=(0xa9afb0,METAL)
brass=(0xbe8645,METAL)
reflect=(0xe3d8b0,REFLECT)
hair=(0x261d19,HAIR)
skin=(0xb07756,SKIN)

def smooth(a,b,x):
    t=max(0,min(1,(x-a)/(b-a)))
    return t*t*(3-2*t)

def sp(x,n):
    return copysign(abs(x)**n,x)

def rgb(mat,shade=1):
    h,k=mat
    return tuple(min(1.,((h>>i)&255)*shade/255.) for i in (16,8,0))+(k,)

def mix(a,b,t):
    return tuple(x+(y-x)*t for x,y in zip(a,b))[:3]+(a[3],)

def pt(p,mat,shade=1):
    x,y,z=p
    verts.append((x,-y,z))
    tints.append(rgb(mat,shade) if len(mat)==2 else mat)
    weights.append(bind(x,y,z) if callable(bind) else {bind:1.})
    return len(verts)-1

def face(*indices):
    faces.append(indices[::-1])

def join(a,b,wrap=True):
    for i in range(len(a) if wrap else len(a)-1):
        j=(i+1)%len(a)
        face(a[i],a[j],b[j],b[i])

def cap(rings):
    face(*reversed(rings[0]))
    face(*rings[-1])

def shell(mat,rows,n=24,power=1.,shape=None,bands=None):
    # Each row is (height, forward radius, side radius, centre X, centre Y).
    rings=[]
    for j,(z,a,b,*offsets) in enumerate(rows):
        cx,cy=(offsets+[0,0])[:2]
        ring=[]
        for i in range(n):
            t=tau*i/n
            x,y=cx+a*sp(cos(t),power),cy+b*sp(sin(t),power)
            q=(x,y,z)
            shade=1
            if shape:
                q,shade=shape(q,t,j)
            ring.append(pt(q,mat,shade))
        if rings:
            if bands and rows[j-1][0] in bands:
                # A continuous sleeve with a sharp dyed boundary. Reuse the
                # same coordinates and weights for the two fabric panels.
                mat=bands[rows[j-1][0]]
                edge=[]
                for v in rings[-1]:
                    x,y,z=verts[v]
                    edge.append(pt((x,-y,z),mat))
                for v in ring:tints[v]=rgb(mat)
                join(edge,ring)
            else:join(rings[-1],ring)
        rings.append(ring)
    cap(rings)

def box(mat,p,d,r=.25):
    x,y,z=p
    a,b,c=[u*.5 for u in d]
    r=min(r,a*.75,b*.75,c*.75)
    rings=[]
    for h,cut in [(-c,.62*r),(-c+r,0),(c-r,0),(c,.62*r)]:
        ring=[]
        for i,(sx,sy) in enumerate([(1,1),(-1,1),(-1,-1),(1,-1)]):
            for t in [i*pi/2,(i+1)*pi/2]:
                ring.append(pt((x+sx*(a-r)+(r-cut)*cos(t),y+sy*(b-r)+(r-cut)*sin(t),z+h),mat))
        if rings: join(rings[-1],ring)
        rings.append(ring)
    cap(rings)

def cord(mat,path,r=.22,n=6,wide=None):
    path=list(map(V,path))
    last=len(path)-1
    rings=[]
    for i,p in enumerate(path):
        d=(path[min(last,i+1)]-path[max(0,i-1)]).normalized()
        if not i:
            u=V(wide[0]) if wide else d.orthogonal()
        b=d.cross(u).normalized()
        u=b.cross(d).normalized()
        ring=[pt(p+u*((wide[1] if wide else r)*cos(tau*j/n))+b*(r*sin(tau*j/n)),mat) for j in range(n)]
        if i: join(rings[-1],ring)
        rings.append(ring)
    cap(rings)

def ellipse(mat,c,r,n=12,m=7):
    x,y,z=c
    a,b,h=r
    shell(mat,[(z+h*sin(t),a*cos(t),b*cos(t),x,y) for t in np.linspace(-1.54,1.54,m)],n)

def anatomy_part(points,polys,paint,mirrored=False):
    start=len(verts)
    for x,y,z in points:pt((x,y,z),paint(x,y,z))
    for poly in polys:
        face(*[int(i)+start for i in (poly[::-1] if mirrored else poly)])

def helmet():
    global bind
    bind='head'
    # Ear / cheek / beard and eyelid tones follow the topology of the head.
    def complexion(x,y,z):
        x,y,h=x-2,abs(y),z-152
        lip=exp(-((h-.8)/.85)**2-(y/2.4)**4)*smooth(8,9.6,x)
        cheek=exp(-((h-5)/2.6)**2-((y-4)/3)**2)*smooth(3,7,x)
        side=smooth(4.5,7.1,y)*smooth(-3,1,x)
        beard=smooth(3.0,1.1,h-3.8*side)*smooth(-3.7,1,x)*(1-.94*lip)
        beard*=.65+.28*smooth(1.,-2.,h)+.07*sin(9*x+5*y+7*h)
        hairline=smooth(1.7,3.9,h)*smooth(2.8,-.9,x)*(1-smooth(6.7,7.4,y))
        shade=1.-.22*smooth(1,8,h)*smooth(4,8,x)-.28*smooth(-3,-8,h)
        skin_tone=mix(rgb(skin,shade),rgb((0xc47754,SKIN)),cheek*.57)
        skin_tone=mix(skin_tone,rgb((0x8f4c3b,SKIN)),lip)
        return mix(skin_tone,rgb(hair),max(beard,hairline))
    anatomy_part(anatomy['head']+[2,0,152],anatomy['skull'],complexion)
    # Cropped hair under the fold, following the taper at the nape.
    shell(hair,[(153,4.6,5.3,-1.2),(154,5.3,6.,-1.1),(157,6.9,6.7,-.8),
                (161,7.9,7.1,-.9),(165,8,7.2,-.5),(168,5.,5.6,0)],36,.92)
    # Custom rounded acetate frames with a shallow wrap around the temple.
    for s in (-1,1):
        def lens(u,v,depth):
            y=3.76+u*2.91
            return (12.63-.036*y*y+depth,y*s,160.02+2.07*v+.10*u)
        ring=[(sp(cos(t),.74),sp(sin(t),.74)) for t in np.arange(24)*tau/24]
        front=[pt(lens(u,w,.08),(0x252d32,GLASS),1.+w*.19) for u,w in ring]
        back=[pt(lens(u,w,-.34),rubber) for u,w in ring]
        if s<0:front.reverse();back.reverse()
        join(back,front)
        face(*front);face(*reversed(back))
        cord(rubber,[lens(u,w,.16) for u,w in ring+[ring[0]]],.17,7)
        cord((0x36291e,LEATHER),[lens(u,w,.26) for u,w in ring[:13]],.22,6)
        cord(rubber,[(11.1,s*6.48,160.62),(10.85,s*7.06,160.72),(7,s*7.35,160.82),
                     (1.2,s*7.66,160.8),(-.4,s*7.54,159.23)],.20,6)
        box(brass,(11.25,s*6.63,160.87),(.39,.56,.37),.07)
        cord(hair,[(11.6,s*1.25,162.22),(11.4,s*2.8,162.53),(10.93,s*4.4,162.56),
                   (10.07,s*5.8,162.06)],.28)
    cord(rubber,[(12.57,-1.3,160.75),(12.67,0,161.05),(12.57,1.3,160.75)],.19,8)
    # A rib knit watch cap. The roll dips at the nape and carries a sewn patch.
    def knit(q,t,j):
        x,y,z=q
        a=.09*cos(48*t)
        return (x+a*cos(t),y+a*sin(t),z+.208*(x-2)+.18*sin(t*4+.9)),.94+.065*cos(t*48)
    shell(gold,[(160.7,10.81,8.53,1.55),(163,11.05,8.74,1.56),(166,10.73,8.48,1.35),
        (168.4,10.27,8.13,1),(170.1,9.4,7.68,.1),(172,8.17,6.64,-1.23),
        (173.4,6.6,5.67,-1.54),(174.7,3.61,3.3,-2.12),(175.23,.71,.84,-2.56)],96,1,knit)
    shell((0xe5a540,KNIT),[(160.2,10.61,8.45,1.58),(160.51,11.31,9.03,1.55),
        (162.2,11.43,9.21,1.51),(164.6,11.35,9.17,1.4),(165,11.1,9.,1.45),
        (165.13,10.78,8.63,1.46)],144,1,knit)
    box(dark,(12.93,0,165),(.54,4.12,2.79))
    cord(sole,[(13.24,-1.42,164.26),(13.24,-.5,165.73),(13.24,.21,164.68),(13.24,.7,165.31),
                (13.24,1.34,164.26)],.119,5)

def hands(s):
    global bind
    bind=('l' if s<0 else 'r')+'_hand'
    def palm(x,y,z):
        # Bend around the knuckles on a constant-radius arc. Preserve
        # thickness perpendicular to the arc, including the fingertips.
        angle=max(0.,-z-9)*.098
        radius=8.65+y*.89
        return (x*.86-1.92*smooth(5,9,x),s*(22+radius*cos(angle)-8.65),
                82+max(z,-9.)*.86-radius*sin(angle))
    anatomy_part([palm(*p) for p in anatomy['hand']],anatomy['fingers'],
                 lambda x,y,z: rgb(skin,.86+.09*sin(x*1.5+z*.44)),s<0)

def jacket():
    global bind
    def hem(x,y,z):
        k=.84*smooth(101,86,z)
        b=smooth(-3,3,y)
        return {'chest':1-k,'l_thigh':k*(1-b),'r_thigh':k*b}
    bind=hem
    rows=[(87,14.6,19.6,-.6),(87.8,15.27,20.02,-.64),(89,15.07,20.05,-.65),(90,14.52,19.84,-.8),
          (92,14.5,19.62,-1),(95,14.83,19.91,-1),(99,14.21,19.2,-.72),(102,13.97,18.81,-.6),
          (104,13.83,18.79,-.4),(106,14.44,19.13,-.21),(108,13.66,18.32),(110,13.64,18.4),
          (112,14.12,18.54),(115,13.32,18.57),(118,13.66,18.75),(122,14.07,19.67,.24),
          (127,14.32,20.17,.44),(131,14.06,20.84,.56),(134,13.42,21.5,.32),(137,12.31,22),
          (140,11.23,20.6),(142,9.77,18.4),(144,7.68,13.32),(145,6.6,8.7)]
    def drape(q,t,j):
        x,y,z=q
        waist=exp(-((z-108)/7.6)**2)
        folds=(.36*sin(11*t+.09*z)+.28*cos(17*t-.08*z)+.17*cos(7*t+.21*z))
        folds*=.36+.78*abs(sin(t))
        rise=sin(3*t+.6)*waist*2+.6*cos(2*t+.11*z)-smooth(102,87,z)*(1.6-x*.128)
        ss=1.-.16*exp(-((z-108)/1.58)**2)-.06*exp(-((z-90)/.92)**2)
        return (x+cos(t)*folds,y+sin(t)*folds,z+rise),ss+.08*folds
    shell(rust,rows,52,.86,drape)
    # A narrow storm flap over the front zip follows every gathered fold.
    spine=[(x+(c[0] if c else 0)+.26,0,z+offset) for z,x,y,*c in rows[:21]
           for offset in [drape((x,0,z),0,0)[0][2]-z]]
    cord(clay,spine,.44,8,((0,1,0),1.38))
    cord(web,[(x+.52,y,z) for x,y,z in spine],.25,8,((0,1,0),.57))
    bind='chest'
    for s in (-1,1):
        cord(clay,[(13.56,s*7.62,94),(13.13,s*8.91,98),(12.14,s*10.71,103),
                   (11.75,s*12.,106)],.52,8,((1,s,0),1.47))
        cord(dark,[(14.04,s*7.62,94),(13.61,s*8.91,98),(12.62,s*10.71,103),
                   (12.23,s*12.,106)],.34,7)
        cord(gun,[(12.2,s*12.,105.8),(12.6,s*12.,104)],.34)
        cord(gold,[(12.6,s*12.,104),(12.3,s*12.46,101.2)],.21)
        cord(clay,[(14.92,0,130.61),(14.88,s*5,130.5),(13.96,s*9,130.36),(11,s*15,129.69),
                   (5,s*20,128.6),(0,21.3*s,127.42)],.34,6)
    cord(yoke,[(13.5,-4.32,116),(14.6,-4.46,122),(15.19,-4.6,127.5)],.4,7)
    cord(alloy,[(15.62,-4.46,127),(15.46,-4.46,125.1)],.3)
    cord(reflect,[(14.92,3.3,126),(14.83,4.48,127.86),(14.68,5.41,126.62),
                  (14.56,6.13,127.42),(14.34,7.22,126)],.16)
    # Tall waterproof collar with an inset knit lining and a rolled, dropped hood.
    shell(wool,[(137,7,8,1),(144,8.1,8.68,1),(147,8.31,8.53,1),(148.2,7.3,7.96,1)],36)
    def neckline(p,t,j):
        x,y,z=p
        return (x,y,z-2.9*cos(t)+.54*sin(t*5)),.94+.06*sin(t*8)
    shell(clay,[(137,11,12),(140,12.73,14),(143.54,12.13,13.45),(146.5,11.5,12.54),
              (148,10.2,11.8),(147.28,9.26,10.35)],42,.91,neckline)
    shell(rust,[(127.5,2.56,5.46,-14.4),(130,5.4,10.44,-14.8),
              (137,7.97,15.27,-13.84),(140.61,8.24,16.2,-12.34),(142,7.55,15.85,-11.32),
              (144.54,8.47,15.95,-10.5),(148.34,5.23,13.94,-9.9),(149.9,3.5,9.59,-9.1)],44,.91,neckline)
    for s in (-1,1):
        cord(clay,[(-13.68,0,151.4),(-13,s*9.6,149.94),(-9,s*13.5,147.5),
                   (-2,s*13.47,144.37),(6.51,s*11.68,141.78),(11,s*7.5,140.76)],1.14,8)
        ellipse(gun,(11.6,s*6.,141.9),(.81,.77,.72))
        cord(web,[(12.,s*6.,142),(14.45,s*5.58,137),(15.57,s*6.,131.64)],.28)
        cord(brass,[(15.57,s*6.,131.64),(15.6,s*6.,129.61)],.44)
    box(gun,(13.82,0,138),(1.1,1.54,2.6))
    cord(gold,[(14.58,0,138.7),(15.4,0,135.7),(15.53,0,133.1)],.39)

def packwork():
    global bind
    bind='chest'
    # Fitted dark canvas roll-top, bound pockets, webbing, aluminium hardware.
    shell(web,[(99.7,3.5,10,-14.74),(102,5.4,15.23,-15.4),(132,6.23,15.17,-15.61),
               (138,5.48,13,-13.62),(139,4,9,-13.6)],32,.56)
    def canvas(p,t,j):
        x,y,z=p
        f=.25*cos(t*9+z*.11)+.14*sin(t*15-z*.17)
        return (x+f*cos(t),y+f*sin(t),z+.24*cos(t*6+.1*z)),1.+f*.14
    shell(pack,[(100,4.6,11,-19.52),(101,6.1,13.92,-19.64),(103,7.42,15.65,-19.86),
               (107,7.64,15.7,-20.2),(113,7.1,15.38,-20.7),(122,7.61,15.93,-20.84),
               (132,7.21,15.88,-20.53),(137,6.05,15.64,-20.6),(139,4.44,15.75,-20.)],40,.51,canvas)
    shell(dark,[(99.5,4,10,-19.55),(100.06,5.97,13.2,-19.62),(101.21,7.53,15.71,-19.86),
               (105.61,8.04,16,-20.21),(106.23,7.96,16.19,-20.3)],32,.56)
    cord(web,[(-18,-5.8,137),(-17,-5.5,142),(-16,-3.42,144.34),(-16,3.42,144.34),
              (-17,5.5,142),(-18,5.8,137)],.91,7,((1,0,0),1.83))
    shell(pack,[(130,4.7,14.8,-22.5),(132,6.7,16.59,-22.47),(133,6.84,16.82,-22.63),
                (134,6.31,16.5,-22.71),(135,6.91,17.16,-22.71),
                (138.53,6.12,17.33,-22.46),(140.43,4.7,16.65,-22.16),(141.16,2.71,15.21,-22.37)],36,.52,canvas)
    shell(yoke,[(103.8,1.6,9.8,-27.18),(105,3.52,12.61,-27.5),(108,3.7,12.66,-27.55),
                (116,3.52,12.62,-27.6),(119,3.31,12.41,-27.67),(120,1.72,11.37,-27.94)],28,.48,canvas)
    cord(web,[(-29.5,-12,117),(-30.8,-9.8,117.7),(-31.48,-5,118),(-31.4,0,118),
                    (-31.12,8,117.85),(-30,11.4,117)],.48,6)
    cord(gun,[(-31,7.68,118.46),(-31.5,7.67,116.48)],.38)
    cord(gold,[(-31.56,7.7,116.5),(-31.83,7.24,112.89)],.32)
    # Reflector, taping and an enamel survey emblem on the pocket flap.
    box(reflect,(-31.35,0,108),(.43,12.77,1.05),.16)
    box(leather,(-30,0,135.08),(.9,8.13,6.32),.39)
    cord(sole,[(-30.53,-2.6,134),(-30.53,-.71,136.6),(-30.53,.52,134.7),
               (-30.53,1.27,135.75),(-30.53,2.5,134)],.21)
    for s in [-1,1]:
        for i in range(9):
            cord(brass,[(-30.5,-3.44+i*.8,135+s*2.53),(-30.5,-3.03+i*.8,135+s*2.53)],.065,4)
        cord(pipe,[(-30.5,11.7*s,105.6),(-31.18,11.24*s,111.4),(-30.94,11.01*s,117)],.18)
        cord(web,[(-28.23,6.12*s,120),(-28.98,6.12*s,130.86)],.22,6,((0,1,0),.82))
        for h in (121.,124.25,127.5):
            box(pipe,(-29.,6.12*s,h),(.76,1.96,.58),.16)
        cord(sole,[(-29.54,s*9.14,134),(-29.89,s*9.14,138),(-29.14,s*9.14,139.52)],.07,5)
    for s in (-1,1):
        cord(web,[(-17,s*11.61,135),(-9.6,s*14.3,142.6),(-1.9,s*14.51,145.47),
                  (6.51,s*13.26,143.61),(10.7,s*12.,140.31),(13.5,s*11.4,134),
                  (13.83,s*11.34,127.7),(13.4,s*11.42,121.),(12.41,s*11.89,115)],
                  .96,8,((0,1,0),2.74))
        cord(dark,[(12.4,s*11.93,115),(9,s*16.1,111.86),(3,s*19.3,109.61),
                   (-7,s*18.62,107.43),(-18,s*14.63,104.2)],.57,6,((0,0,1),1.44))
        box(gun,(13.83,s*11.57,119.),(1.41,4.98,4.84))
        box(web,(14.56,s*11.57,119.),(.6,3.74,2.28))
        # Compression straps follow the roll to two black side-release clips.
        cord(web,[(-20,s*10.,141),(-24.72,s*10.,141.52),(-28.8,s*10.,139.5),(-29.74,s*10.,135.22),
                  (-29.58,s*10.,131.17),(-28.74,s*10.,126),(-28.22,s*10.,118.84)],.41,8,((0,1,0),1.44))
        box(rubber,(-29.66,s*10.,126.4),(2.19,4.59,5.98))
        for h in (124.6,128.21):box(gun,(-30.83,s*10.,h),(.55,3.27,.64))
        cord(web,[(-30.55,s*10.,124.9),(-31.31,s*9.8,118.),(-31.64,s*9.9,113.5)],
             .33,6,((0,1,0),1.1))
        box(leather,(-31.72,s*9.9,113.34),(.74,2.51,1.68))
        cord(pipe,[(-27.8,s*12,105),(-27.65,s*13.34,117.25),(-27.58,s*13.25,127.62),
                   (-26.74,s*13.2,131.34)],.26)
        shell(dark,[(102,2.37,2.07,-20,s*14.54),(104,5.71,3.8,-20.4,s*14.8),
                    (114,5.6,3.7,-20.42,s*14.83),(115,5.9,3.91,-20.48,s*14.83)],16,.68)
        for h in (112.82,114.35):cord(pipe,[(-25.44,s*17.36,h),(-21.31,s*18.93,h),(-16.5,s*18.44,h)],.26)
    shell(alloy,[(113,3.31,3.34,-20,-15.31),(120.44,3.41,3.33,-20,-15.31),
                 (122.31,2.37,2.34,-20,-15.31)],18)
    shell(rubber,[(122,2.94,2.87,-20,-15.31),(124.12,2.91,2.9,-20,-15.31)],16)

def limbs(s):
    global bind
    prefix='l_' if s<0 else 'r_'
    def sleeve(x,y,z):
        elbow=smooth(113,101,z)
        shoulder=smooth(129,142,z)*smooth(23,12,abs(y))
        return {'chest':shoulder,prefix+'arm':1-elbow-shoulder,prefix+'fore':elbow}
    bind=sleeve
    def folds(q,t,i):
        x,y,z=q
        f=exp(-((z-108)/10)**2)
        a=.51*f*sin(t*2+.85*z)+.19*sin(8*t+z*.18)+.15*sin(t*12-z*.09)
        drop=(1.1*f+.49)*sin(t+.41*z)+.26*sin(4*t)
        return (x+a*cos(t),y+a*sin(t),z+drop),1+.115*a-.06*f
    shell(dark,[(z,w,w*.95,x,(22.-max(0,z-136)*.22)*s) for z,w,x in [
        (80.94,4.42,0),(81.34,4.98,0),(84.1,5.41,0),(85,5.43,0),(85.45,5.74,.14),
        (86,5.6,.27),(87,5.31,.4),(89,5.84,0),(91.6,5.77,.17),
        (96,6.38,0),(98,6.77,.3),(100,6.51,0),(102,6.91,-.31),(104,6.72,-.35),(106,6.44,-.1),
        (107.6,6.97,-.66),(109,6.36,-.44),(111.1,7.1,-.21),(113,6.86,.1),(116,7.47,.41),
        (122,7.96,.45),(127,8.12,.36),(130,8.18,0),(130.4,8.46,0),(132,8.53,0),
        (135,8.49,-.33),(138,8.18,-.5),(140,7.31,-.44),(141,6.66,-.2),(143,4.43,0),
        (144,2.07,0)]],28,1,folds,{85:rust,130:yoke})
    box(rubber,(0,s*27.15,83.27),(5.2,.64,2.42))
    box(gun,(-1.27,s*27.52,83.3),(1.46,.31,1.37))
    if s<0:
        box(dark,(0,s*29.77,125),(7.56,1.85,8.16))
        for h in [123.5,126.2]:box(reflect,(0,s*30.71,h),(4.48,.2,.74),.08)
    else:
        for h in [124.6,126.63]:
            shell(clay if h<125 else reflect,[(h,8.34,8.18,.33,s*22),(h+1,8.46,8.31,.33,s*22)],28)
    hands(s)
    def leg(x,y,z):
        k=smooth(61,45,z)
        return {prefix+'thigh':1-k,prefix+'shin':k}
    bind=leg
    def drape(q,t,i):
        x,y,z=q
        crease=.95*exp(-((z-53)/9)**2)+.85*exp(-((z-17)/7)**2)
        a=.54*crease*sin(3.1*t+.79*z)+.22*sin(t*9+z*.087)
        return (x+cos(t)*a,y+sin(t)*a,z+(crease*1.33+.42)*sin(t+.52*z)),.99+.12*a
    shell(pants,[(z,r,w,x,s*9.) for z,r,w,x in [
        (9,6.71,6.14,0),(11,7.1,6.43,0),(13,7.31,6.81,-.42),(15,6.66,6.2,0),
        (16,6.12,6.34,.1),(18,6.98,6.57,.48),(20,6.52,6.47,0),(26,6.31,6.16,-.3),
        (33,6.94,6.66,-.87),(39,7.34,6.83,-.8),(44,7.11,6.93,-.36),(47,7.47,7.04,.1),
        (49,7.66,7.33,.17),(51,7.23,7.12,.7),(53,7.91,7.24,.84),(56,7.49,7.26,.4),
        (58,7.87,7.51,-.34),(60,7.73,7.73,0),(67,9.25,8.24,-.41),(76,10.32,8.84,-.8),
        (82,10.28,8.45,-.84),(86,9.25,7.64,-.52),(91,8.76,7.26,-.5),
        (97,8.31,7.29,-.52),(100,8.25,7.34,0)]],24,.94,drape)
    cord(dark,[(-1,s*(9+r),z) for r,z in [(6.67,13),(6.81,19),(6.32,27),(6.96,37),
        (7.4,51),(8.43,67),(9.5,84)]],.24)
    # Bellows pocket expands outside the thigh, with a folded flap.
    box(pocket,(-.74,s*17.54,72),(13.9,3.78,15.2),1.62)
    box(pants,(-.75,s*19.41,77.19),(14.3,1.43,5.36),.63)
    for x in (-5.5,3.9):box(gun,(x,s*20.22,76.38),(1.13,.42,1.16))
    bind=prefix+'boot'
    # Chamfered tread, midsole, toe guard, heel counter and crossed lacing.
    def shoe(p,t,j):
        x,y,z=p
        return (x,y+.068*s*(x-6),z+1.38*smooth(12,20,x)),.95+.05*cos(2*t)
    shell(rubber,[(.04,13.54,5.73,6,s*9),(.6,14.1,6.1,6,s*9),
                  (1.67,14.31,6.17,6,s*9)],28,.75,shoe)
    shell(sole,[(1.34,14.14,6.15,6,s*9),(1.96,14.26,6.25,6,s*9),
                (3.4,14.04,6.13,6,s*9),(3.78,13.92,6.06,6,s*9)],28,.75,shoe)
    shell(dark,[(3.51,14,6.,6,s*9),(5.56,13.79,5.9,6,s*9),(6.76,12.86,5.67,5.6,s*9),
        (7.91,10.34,5.46,3.62,s*9),(10.22,7.88,5.38,1.11,s*9),(13.2,6.47,5.08,0,s*9)],28,.78,shoe)
    for i in range(4):
        for d in [-1,1]:
            cord(sole,[(6.96+1.48*i,9*s-3*d,10.54-i*.59),
                       (7.84+1.48*i,9*s,10.92-i*.62),(8.52+1.48*i,9*s+3*d,9.63-i*.59)],.22,5)
    box(leather,(-7.04,s*8.53,7.23),(1.71,3.1,6.42))
    cord(clay,[(1,s*14.43,8),(5,s*15.1,5.47),(9,s*15.19,7.09)],.61)

helmet()
jacket()
packwork()
limbs(1)
limbs(-1)
mesh=bpy.data.meshes.new('Surveyor')
mesh.from_pydata(verts,[],faces)
mesh.update()
assert not mesh.validate(), 'Invalid topology'
# Bake contact at the scale of zips, cuffs and folds. Restrict ray length to
# avoid baking large cast shadows that would be wrong when the player turns.
tree=BVHTree.FromPolygons(verts,faces)
rays=[]
for i in range(28):
    r=sqrt((i+.5)/28.)
    rays.append((r*cos(2.399963*i),r*sin(2.399963*i),sqrt(1-r*r)))
for vertex in mesh.vertices:
    n=vertex.normal.copy()
    t=n.orthogonal().normalized()
    b=n.cross(t)
    origin=vertex.co+n*.042
    blocked=0.
    for u,v,w in rays:
        distance=tree.ray_cast(origin,t*u+b*v+n*w,6.)[3]
        if distance is not None:
            blocked+=1-distance/6.
    color=tints[vertex.index]
    shade=1.-.51*blocked/len(rays)
    tints[vertex.index]=tuple(k*shade for k in color[:3])+(color[3],)
obj=bpy.data.objects.new('Surveyor',mesh)
scene.collection.objects.link(obj)
mat=bpy.data.materials.new('M_Surveyor')
mat.use_nodes=True
mat.node_tree.links.new(mat.node_tree.nodes.new('ShaderNodeVertexColor').outputs[0],
                        mat.node_tree.nodes['Principled BSDF'].inputs['Base Color'])
mesh.materials.append(mat)
col=mesh.color_attributes.new(name='Dye',type='BYTE_COLOR',domain='POINT')
col.data.foreach_set('color_srgb',np.array([(*q[:3],1.) for q in tints],dtype='f').ravel())
for name in ('Weave','RedGreen','BlueFinish'):mesh.uv_layers.new(name=name)
for poly in mesh.polygons:
    poly.use_smooth=True
    plane=max(range(3),key=lambda i:abs(poly.normal[i]))
    for j in poly.loop_indices:
        idx=mesh.loops[j].vertex_index
        p=verts[idx]
        r,g,b,k=tints[idx]
        mesh.uv_layers[0].data[j].uv=(p[(plane+1)%3]*.1,p[(plane+2)%3]*.1)
        mesh.uv_layers[1].data[j].uv=(r,1-g)
        mesh.uv_layers[2].data[j].uv=(b,1-k*.1)
arm=bpy.data.armatures.new('SurveyRig')
rig=bpy.data.objects.new('Armature',arm)
scene.collection.objects.link(rig)
bpy.context.view_layer.objects.active=rig
bpy.ops.object.mode_set(mode='EDIT')
root=arm.edit_bones.new('root')
root.head=(0,0,0)
root.tail=(0,0,10)
for label,(x,y,z) in bones.items():
    bone=arm.edit_bones.new(label)
    bone.head=(x,-y,z)
    bone.tail=(x,-y,z+7)
    bone.parent=root
bpy.ops.object.mode_set(mode='OBJECT')
obj.parent=rig
obj.modifiers.new(name='Survey rig',type='ARMATURE').object=rig
groups={name:obj.vertex_groups.new(name=name) for name in bones}
for idx,wt in enumerate(weights):
    for name,value in wt.items():
        if value>.0001:groups[name].add([idx],value,'REPLACE')
print('SURVEYOR',len(verts),'vertices',sum(len(f)-2 for f in faces),'triangles')
bpy.context.view_layer.objects.active=obj
obj.select_set(True)
rig.hide_set(True)
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        space=area.spaces.active
        space.shading.color_type='VERTEX'
        space.region_3d.view_location=(0,0,94)
        space.region_3d.view_distance=292
        space.region_3d.view_rotation=(.539, .441, .443, .565)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'artwork/Surveyor.blend'))
rig.hide_set(False)
bpy.ops.export_scene.fbx(filepath=str(WORK/'SK_Surveyor.fbx'),object_types={'ARMATURE','MESH'},
                         apply_unit_scale=True,add_leaf_bones=False,bake_anim=False,mesh_smooth_type='FACE',
                         use_mesh_modifiers=False,axis_forward='-Y',axis_up='Z')
