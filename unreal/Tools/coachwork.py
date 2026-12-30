"""Bay City traffic. Metres, +X forward, +Y right, +Z up, tyre contact at Z=0.

The old survey source remains independently reproducible in fleet.py. This file
builds the current DistrictFleet meshes used in play, including the parked cars.
"""
from dataclasses import dataclass
from math import sin, cos, pi, sqrt
import numpy as np
from fleet import (Shell, finish, seal, graphite, chrome, alloy, tire, led, ruby,
                   glass, lens, gold, ivory, lettering)

@dataclass(frozen=True)
class Design:
    color: str
    half: float       # bumper, excluding the plate
    width: float      # at the door
    axle: float       # half wheelbase
    track: float      # half track
    tyre: float
    roof: float
    waist: float
    rear: float       # glass bottom, rear
    back: float       # roof rail start
    brow: float       # roof rail end
    front: float      # glass bottom, front
    spokes: int
    rim: float        # radius fraction
    rake: float       # belt lift towards rear
    pillar: float
    nose: float       # fall of the bonnet near headlamps

DESIGNS={
 'saloon': Design('577797',2.424,.918,1.455,.819,.356,1.454,.969,-1.76,-.864,.288,1.125,10,.681,.057,-.206,.147),
 'pearl':  Design('eeeae2',2.333,.967,1.410,.844,.385,1.713,1.112,-2.037,-1.478,.480,1.275,6,.686,.047,-.229,.122),
 'taxi':   Design('ffb217',2.372,.933,1.455,.821,.346,1.528,1.004,-1.688,-.960,.362,1.195,8,.625,.033,-.207,.136),
 'garnet': Design('9c1628',2.349,.961,1.441,.848,.358,1.343,.921,-2.021,-.616,.186,1.18,5,.746,.091,-.387,.174),
 'hatch':  Design('469b92',2.136,.875,1.320,.770,.346,1.497,.993,-1.877,-1.453,.362,1.079,5,.646,.080,-.270,.173),
 'estate': Design('7793a6',2.447,.942,1.462,.834,.378,1.561,1.023,-2.187,-1.736,.353,1.224,9,.661,.045,-.222,.136),
 'citycab':Design('ffc523',2.327,.938,1.478,.827,.360,1.710,1.06,-2.050,-1.768,.547,1.362,6,.61,.028,-.130,.125),
}
black=finish('111820',.317,.18)
satin=finish('738391',.274,.81)
reflector=finish('d0dae0',.115,.89)
red=finish('c20e11',.168,.19,.27)
signal=finish('ff8514',.214,.23,.48)
projector=finish('dbefff',.136,.18,5.5)
brake=finish('fc1923',.179,.16,1.22)
# Negative values in the power channel mark animation groups. No extra
# material slots or wheel components. See Shaders/wheels.hlsl.
def tag(mat,group):
    return (*mat[:5],float(group))

class Coach(Shell):
    def wheel(self,x,s,track,r,spokes,sport=False,rim=.62,style='work'):
        def point(rad,angle,d):
            return x+rad*cos(angle),s*(track+d),r+rad*sin(angle)
        def lathe(profile,mat,count=40,group=-1):
            self.patch([[point(a,t,d) for t in np.linspace(0,2*pi,count+1)]
                        for a,d in profile],tag(mat,group),(0,s,0))
        # A dark stationary return behind the tyre closes the view through
        # to the far wheel well. Leave room for the front tyre to steer.
        self.patch([[(x+a*cos(t),s*(track-.194),max(.125,r+a*sin(t))) for t in np.linspace(0,2*pi,41)]
                    for a in (.001,r+.044)],seal,(0,s,0))
        # Four recessed channels in the contact band. Rolled sidewalls return
        # to the rim bead instead of terminating in the brake disc.
        lip=r*rim
        profile=[(lip,-.093),(.84*r,-.11),(.955*r,-.099),(.991*r,-.082),(r,-.07)]
        for d in (-.05,-.017,.017,.05):
            profile.extend([(r,d-.004),(r-.008,d-.002),(r-.008,d+.002),(r,d+.004)])
        profile.extend([(r,.07),(.991*r,.082),(.95*r,.103),(.87*r,.116),
                        (.80*r,.118),(lip+.013,.112),(lip,.103)])
        lathe(profile,tire)
        lathe([(r*.822,.117),(r*.828,.119),(r*.835,.117)],finish('252729',.611,.02))
        lathe([(lip-.019,.019),(lip-.012,.102),(lip,.112),(lip,.116),
               (lip-.008,.121),(lip-.014,.117)],alloy)
        lathe([(lip-.004,.119),(lip-.006,.122),(lip-.010,.121)],chrome)
        lathe([(lip-.016,.03),(lip-.017,-.05),(.001,-.05)],black)
        lathe([(.003,.050),(lip*.67,.050),(lip*.78,.050),(lip*.78,.034)],satin)
        for scale in (.545,.689):
            lathe([(scale*lip,.051),((scale+.017)*lip,.051)],graphite)
        # Caliper turns with the steering knuckle but never spins with the rim.
        self.box((x-lip*.67,s*(track+.068),r),(.047,.038,.134),
                 tag(finish('bc231b',.3,.21) if sport else graphite,-2))
        split=style in ('pearl','garnet','hatch')
        for j in range(spokes):
            a=2*pi*j/spokes
            for sign in ((-1,1) if split else (1,)):
                sweep=.145 if sport else -.097 if style in ('hatch','estate') else 0
                spread=sign*.171 if split else 0
                width=(.51 if not split else .27)*pi/spokes
                def row(t,shift,hw,d):
                    return [point(lip*t,a+shift+k*hw,d+e) for k,e in
                            ((-1,-.028),(-1,-.005),(-.74,0),(.74,0),(1,-.005),(1,-.028))]
                self.patch([row(.235,spread*.51,width,.097),row(.48,spread*.72+sweep*.16,width*.62,.108),
                            row(.89,spread+sweep,width*.37,.118),row(.962,spread+sweep,width*.51,.115)],
                           tag(alloy if style in ('citycab','work') else chrome,-1),(0,s,0))
        lathe([(.001,.115),(.029,.116),(.052,.106),(.064,.1),(.068,.081)],graphite,24)
        lathe([(.001,.118),(.022,.119),(.028,.114)],alloy,16)
        for j in range(5):
            self.box(point(.043,2*pi*j/5,.111),(.011,.013,.011),tag(chrome,-1),2*pi*j/5)

    def registration(self,x,z,end):
        # The material prints the same number on both ends of each vehicle.
        self.box((x,0,z),(.028,.514,.152),black)
        self.box((x+.016*end,0,z),(.007,.489,.132),tag((.304,z,.92,.91,.76,0),-3))
        for y in [-.217,.217]:
            self.box((x+.021*end,y,z+.045),(.004,.007,.007),graphite)

def passenger(name):
    d=DESIGNS[name]
    sport=name=='garnet'
    suv=name=='pearl'
    cab=name in ('citycab','taxi')
    c=Coach()
    paint=finish(d.color,.185,.41)
    L=d.half-.19
    base=.182 if suv else .121 if sport else .151
    wb,r=d.axle,d.tyre
    def waist(x):
        return d.waist-d.rake*x/L-d.nose*max(0,x/L)**5-.08*max(0,-x/L)**8
    def flank(x):
        # Shoulder swell at the wheel arches, with a tucked waist between.
        return d.width-.021*cos(pi*x/wb)-(.198 if sport else .158)*(abs(x)/L)**13
    def ground(x):
        return base+.054*(abs(x)/L)**5
    def outward(x,y,z):
        # Continue each bumper around the corner. The middle of the nose
        # projects farther than the chin. The tail has a deeper undercut.
        h=waist(x)
        k=max(0,1-(abs(y)/flank(x))**2.75)
        # Recessed bumper seam, projected bumper and receding boot lid.
        crown=.028*sin((z-.193)*pi/.292)*max(0.,1.-abs(z-.46)*2.)
        if x<0: crown-=.035*max(0.,(z-.54)/(h-.54))**2
        else: crown-=.039*max(0.,(z-.48)/(h-.48))**2
        return x+np.sign(x)*(abs(x)/L)**8*k*(.19+crown-.092*max(0,1-z/.51)**2),y,z
    def skin(x,s):
        h=waist(x)
        w=flank(x)
        t=abs(abs(x)-wb)
        opening=t<=r+.045001
        z=r+sqrt(max(0,(r+.045)**2-t*t)) if opening else ground(x)
        radius=.013 if opening else -.043
        v=min(1.,(h-z)/.21)
        return [outward(x,s*(w+k),z+(h-z)*u) for u,k in
                [(0,radius),(.045,radius+.003),(.154,.003),(.25,-.009*v),
                 (.29,-.015*v),(.58,-.004*v),(.77,.012*v),(.802,.014*v),
                 (.824,.003*v),(.91,-.006*v),(.984,-.039),(1,-.057)]]
    def deck(x,t):
        y=t*(flank(x)-.057)
        ridge=.014*np.exp(-((abs(t)-.71)/.073)**2)*min(1,max(0,(x-d.front)*3))*min(1,(L-x)*6)
        return outward(x,y,waist(x)+(.082 if sport else .067)*(1-t*t)+ridge)
    arc=np.linspace(0,pi,29)
    arch=wb+(r+.045)*np.cos(arc)
    stations=sorted(set(list(np.linspace(-L,L,52))+
                        [s*v for s in (-1,1) for v in list(arch)+[min(arch)-.012,max(arch)+.012]]))
    spans=np.linspace(-1,1,25)
    c.patch([[deck(x,t) for t in spans] for x in stations],paint,(0,0,1))
    c.box((0,0,base+.01),(L*2-.52,1.38,.055),seal)
    for s in [-1,1]:
        c.patch([skin(x,s) for x in stations],paint,(0,s,0))
        for sign in [-1,1]:
            wx=sign*wb
            c.wheel(wx,s,d.track,r,d.spokes,sport,d.rim,name)
            for section,mat in [([(-.255,0),(.013,0)],seal),
                                ([(.013,0),(.027,.006),(.027,.018),(.009,.038)],black if suv else paint)]:
                def edge(a,off,dr):
                    x=wx+(r+.045+dr)*cos(a)
                    return outward(x,s*(flank(x)+off),r+(r+.045+dr)*sin(a))
                c.patch([[edge(a,k,dr) for k,dr in section] for a in arc],mat,(0,s,0) if mat!=seal else (0,0,-1))
        sill=wb-r-.06
        c.box((0,s*(d.width-.055),base+.049),(2*sill,.077,.096),black if suv else paint)
        c.box((0,s*(d.width-.013),base+.024),(2*sill,.014,.024),graphite if sport else alloy)
        def point(x,t,w=.004):
            # Map to the local flank cross-section by fraction of panel height.
            rows=skin(x,s)
            f=t*(len(rows)-1)
            i=min(int(f),len(rows)-2)
            return np.array(rows[i])*(1-f+i)+np.array(rows[i+1])*(f-i)+(0,s*w,0)
        for a,b in [(-sill+.026,-sill+.08),(d.pillar+.048,d.pillar),(sill-.071,sill-.018)]:
            c.patch([[point(a+(b-a)*t+dx-.021*sin(pi*t),t) for dx in (-.004,.004)]
                     for t in np.linspace(0,1,23)],seal,(0,s,0))
        for x in (d.pillar+.148,-sill+.227):
            a,b,z=point(x,.56,.006)
            c.oval((a,b,z),(.115,.014,.031),black)
            c.oval((a,b+s*.012,z+.004),(.099,.021,.017),chrome if not sport else paint)
        if cab:
            for j in range(26):
                x=-.949+j*.073
                c.patch([[point(x+dx,t,.012) for dx in (0,.073)] for t in (.414,.482)],black,(0,s,0))
                t=.420+.032*(j%2)
                c.patch([[point(x+dx,v,.015) for dx in (.009,.063)] for v in (t,t+.026)],ivory,(0,s,0))
        if s==1:
            c.patch([[(x,s*(flank(x)+.014),z) for x,z in
                      [(-wb+.326+rad*cos(a),waist(-wb)-.154+rad*sin(a)) for rad in (.067,.074)]]
                      for a in np.linspace(0,2*pi,32)],black,(0,s,0))
        # Hood shut lines and shoulder folds follow the crown.
        for t in (.772,.976):
            c.patch([[np.add(deck(x,s*(t+dt)),(0,0,.003)) for dt in (-.005,.005)]
                    for x in np.linspace(d.front,L-.025,21)],seal if t>.8 else paint,(0,0,1))
    greenhouse(c,d,name,paint,waist,deck)
    bumpers(c,d,name,paint,waist,flank,skin,deck,outward,base)
    return c.parts

def greenhouse(c,d,name,paint,waist,deck):
    sport=name=='garnet'
    suv=name=='pearl'
    long=name in ('pearl','estate','citycab','hatch')
    bright=graphite if sport or name=='hatch' else chrome
    roof=black if name in ('garnet','hatch') else paint
    def profile(x):
        if x<d.back:
            u=(x-d.rear)/(d.back-d.rear)
            return u*(1.63-.63*u)
        if x>d.brow:
            u=(d.front-x)/(d.front-d.brow)
            return u*(1.42-.42*u)
        return 1+.046*sin(pi*(x-d.back)/(d.brow-d.back))
    def roofline(x,t):
        f=profile(x)
        bottom=deck(x,t)
        # Glass meets the curved scuttle along its full width.
        return bottom[0],t*(abs(deck(x,1)[1])*(1-f)+f*(.705 if suv or long else .661)), \
            bottom[2]*(1-f)+f*(d.roof-.023-.06*t*t)
    def side(x,t,s,offset=0):
        x=min(d.front-.004,max(d.rear+.004,x))
        p=np.array(deck(x,1))
        q=np.array(roofline(x,1))
        a=p*(1-t)+q*t
        return a[0],s*(a[1]+.027*sin(t*pi)*profile(x)+offset),a[2]
    intervals=[(d.rear,d.back,glass),(d.back,d.brow,roof),(d.brow,d.front,glass)]
    for a,b,m in intervals:
        c.patch([[roofline(x,t) for t in np.linspace(-1,1,21)]
                 for x in np.linspace(a,b,15)],m,(0,0,1))
        for s in (-1,1):
            xs=np.linspace(a,b,15)
            for lo,hi,k,off in [(0,1,glass,0),(0,.032,bright,.005),(.032,.067,black,.006),
                                  (.919,.968,black,.006),(.968,1,paint,.006)]:
                c.patch([[side(x,t,s,off) for t in np.linspace(lo,hi,7 if off==0 else 2)]
                        for x in xs],k,(0,s,0))
            c.patch([[np.add(roofline(x,t*s),(0,s*.003,.006)) for t in (.921,.938,1)]
                     for x in xs],paint,(0,0,1))
    for s in (-1,1):
        # Raked A, upright B, individual C and D posts frame each quarter light.
        posts=[(d.pillar,d.pillar-.083,.052,black)]
        if long:
            posts+=[(d.back+.35,d.back+.38,.035,black)]
        if sport:
            posts+=[(-1.163,-.687,.086,paint)]
        for x0,x1,width,m in posts:
            c.patch([[side(x0+(x1-x0)*t+dx,t,s,.012) for dx in (-width,width)]
                     for t in np.linspace(0,1,11)],m,(0,s,0))
        for a,b,k in [(d.rear,d.back,1),(d.front,d.brow,-1)]:
            w=.136 if k==1 and not long else .054
            # Fill the quarter behind the C post and cap the A pillar.
            c.patch([[side(a+(b-a)*u,t,s,.011) for u in np.linspace(0,t+(1-t)*w/abs(b-a),9)]
                     for t in np.linspace(0,1,15)],paint,(0,s,0))
            c.patch([[side(a+(b-a)*t+dx*k,t,s,.014) for dx in (0,w)]
                     for t in np.linspace(0,1,14)],paint,(0,s,0))
        x=d.front-.367
        _,y,z=side(x,.20,s)
        c.box((x,y+s*.083,z),(.079,.23,.042),black)
        c.oval((x,y+s*.177,z+.059),(.096,.146,.069),paint)
        c.oval((x-.054,y+s*.177,z+.059),(.063,.133,.061),seal)
        c.oval((x-.076,y+s*.178,z+.061),(.044,.119,.052),reflector)
        c.oval((x+.064,y+s*.258,z+.056),(.014,.054,.008),signal)
        if name in ('pearl','estate'):
            xs=np.linspace(d.back+.043,d.brow-.083,20)
            c.patch([[np.add(roofline(x,s*.82),(0,s*dy,dz+.043*sin(pi*(x-xs[0])/(xs[-1]-xs[0]))))
                      for dy,dz in [(-.022,.0),(-.018,.036),(.019,.036),(.024,.0)]]
                     for x in xs],satin,(0,s,1))
    span=np.linspace(-1,1,25)
    for x in (d.rear+.012,d.back-.022,d.brow+.018,d.front-.014):
        c.patch([[np.add(roofline(x+dx,t),(0,0,.006)) for t in span]
                 for dx in (-.012,.012)],seal,(0,0,1))
    for t in (-.895,-.001):
        for x,w,k in [(d.front-.158,.009,.075),(d.front-.081,.007,-.039)]:
            c.patch([[np.add(roofline(x+dx+k*u,t+.831*u),(0,0,.012))
                      for u in np.linspace(.02,.97,16)] for dx in (-w,w)],black,(0,0,1))
    if long or sport:
        c.patch([[(d.back+dx,t*.664,d.roof-.024-.045*t*t+dz) for t in span]
                 for dx,dz in [(-.03,0),(-.186,-.032),(-.212,.016),(-.153,.029),(.062,.018)]],
                 paint,(0,0,1))
    stop=d.back-.085 if long else d.rear+.125
    c.patch([[np.add(roofline(stop+dx,t),(0,0,.018)) for t in np.linspace(-.31,.31,14)]
             for dx in (-.014,.014)],brake,(0,0,1))
    if name in ('taxi','citycab'):
        c.box((-.25,0,d.roof+.025),(.338,.714,.05),seal)
        c.box((-.25,0,d.roof+.115),(.178,.56,.15),gold)
        for s in (-1,1):
            lettering(c,-.25+s*.092,d.roof+.115,s,'TAXI',.024,seal)
    else:
        c.oval((d.back+.183,0,d.roof+.005),(.085,.025,.041),paint)

def bumpers(c,d,name,paint,waist,flank,skin,deck,outward,base):
    L=d.half-.19
    sport=name=='garnet'
    tall=name in ('citycab','pearl')
    small=name=='hatch'
    spans=np.linspace(-1,1,25)
    for end in (-1,1):
        x=end*L
        h=waist(x)
        w=flank(x)
        cover=[]
        rows=skin(x,1)
        for _,y,z in rows[:-1]:
            cover.append([outward(x,t*y,z) for t in spans])
        cover.append([deck(x,t) for t in spans])
        c.patch(cover,paint,(end,0,0))
        c.patch([cover[0],[(end*(L-.28),.70*t,base) for t in spans]],seal,(0,0,-1))
        def face(y,z,off=.008):
            a,b,e=outward(x,y,z)
            return a+end*off,b,e
        def band(a,b,low,high,m,off=.011,slope=0,curve=0):
            def run(t,z):
                return face(a+(b-a)*t,z+slope*t+curve*sin(t*pi),off)
            c.patch([[run(t,z) for t in np.linspace(0,1,max(3,int(abs(a-b)*20)))]
                     for z in (low,high)],m,(end,0,0))
        def tapered(s,a,b,z0,z1,m,off,lift,taper):
            # Curved light apertures follow the bumper and narrow towards
            # the fender. Side edges lean rearward towards the wheel.
            def sample(u,v):
                y=a+(b-a)*u+(.017-.038*u)*(v-.5)
                z=z0+(z1-z0)*(.5+(v-.5)*(1.-taper*u))+lift*u*u
                return face(s*y,z,off)
            c.patch([[sample(u,v) for u in np.linspace(0,1,19)]
                     for v in [0,.5,1]],m,(end,0,0))
        # Continuous valance, chin spoiler and painted shoulder.
        band(-w+.03,w-.03,base+.05,base+.12,graphite,.013,0,-.026)
        band(-w+.05,w-.05,base+.06,base+.077,alloy,.019,0,-.026)
        for s in (-1,1):
            for y in (.256,.621):
                c.oval(face(y*s,.352,.014),(.007,.013,.013),satin)
        if end>0:
            # Lower intake has chamfered sides and a different aspect per body.
            width=.493 if sport else .365 if small else .443
            depth=.16 if sport else .284 if tall else .214
            y0=base+.107
            for k,m in [(0,satin),(.015,seal)]:
                c.patch([[face(t*(width-.077*u-k),y0+k+u*(depth-2*k),.012+k*.5)
                         for t in spans] for u in (0,.15,.9,1)],m,(1,0,0))
            for j in range(4):
                band(-width+.08,width-.08,y0+.024+j*depth*.22,y0+.032+j*depth*.22,graphite,.025)
            # Separate grille families, chrome surrounds and central medallion.
            grille=.298 if small else .349 if sport else .385
            low=h-(.219 if tall else .108 if sport else .166)
            high=h-.021
            for k,m in [(0,chrome if not sport else graphite),(.014,seal)]:
                c.patch([[face(t*(grille-k-.045*(1-u)**2),low+k+u*(high-low-2*k),.016+.4*k)
                          for t in spans] for u in np.linspace(0,1,6)],m,(end,0,0))
            if sport or name=='estate':
                for j in range(-8,9):
                    band(j*.036-.004,j*.036+.004,low+.018,high-.018,satin,.027)
            else:
                for z in np.linspace(low+.026,high-.035,4 if tall else 3):
                    band(.054-grille,grille-.054,z,z+.009,graphite if small else alloy,.027)
            for s in [-1,1]:
                k=.039 if sport else .023
                a=grille+.018
                width=.106 if sport else .128 if name=='estate' else .166
                for inset,m in [(0,black),(.009,reflector),(.015,graphite)]:
                    tapered(s,a+inset,w-.002-inset,h-width+inset-.035,h-.035-inset,m,.014+inset,k,.317)
                for j in range(3 if sport else 2):
                    t=.22+j*(.265 if sport else .454)
                    y=s*(a+(w-.033-a)*t)
                    z=h-.036-width*.48+t*t*k
                    rad=.024 if sport else .036
                    for radscale,depth,m in [(1.24,.032,black),(1.07,.035,reflector),(.79,.039,projector)]:
                        c.patch([[face(y+rad*size*cos(phi),z+rad*size*sin(phi),depth)
                                  for phi in np.linspace(0,2*pi,18)] for size in (.006,radscale)],m,(end,0,0))
                lower=name in ('taxi','saloon','estate')
                guide=h-width-.026 if lower else h-.066
                tapered(s,a+.013,w-.023,guide,guide+.014,led,.043,k+width*(.157 if lower else -.126),.19)
                tapered(s,w-.045,w-.012,h-width*.69-.026+k,h-.061+k,signal,.044,.002,.11)
                band(s*.521,s*(w-.061),base+.121,base+.242,black,.013,.027)
                for z in [base+.142,base+.174,base+.206]:
                    band(s*.54,s*(w-.083),z,z+.011,satin,.018,.026)
            plate_z=base+.234
        else:
            lamp=h-.221
            band(-w+.051,w-.051,h-.027,h-.018,black,.013)
            band(-w+.064,w-.064,.431,.44,black,.014,0,-.035)
            band(-w+.115,w-.115,.452,.467,graphite,.015,0,-.036)
            if name in ('garnet','saloon'):
                band(-w+.031,w-.031,h-.012,h+.014,graphite if sport else paint,.037)
            if sport or name=='estate':
                band(-.72,.72,lamp+.024,lamp+.169,lens,.022)
                band(-.72,.72,lamp+.091,lamp+.114,ruby,.028)
            for s in (-1,1):
                lo=.421 if small else .32
                tapered(s,lo,w-.004,lamp,lamp+.177,black,.019,.036,.27)
                tapered(s,lo+.011,w-.012,lamp+.012,lamp+.162,lens,.026,.036,.27)
                if name in ('saloon','hatch'):
                    for y in ((.497,.639) if small else (.403,.54,.677)):
                        for rad,off,m in [(.057,.034,ruby),(.039,.039,lens)]:
                            c.patch([[face(y*s+dr*cos(a),lamp+.108+dr*sin(a),off)
                                    for a in np.linspace(0,2*pi,22)] for dr in (.001,rad)],m,(end,0,0))
                else:
                    for j in (0,1):
                        tapered(s,lo+.021,w-.021,lamp+.022+j*.092,lamp+.043+j*.092,ruby,.033,.049-j*.021,.09)
                    band(s*(w-.083),s*(w-.054),lamp+.049,lamp+.135,ruby,.046,.017)
                band(s*(w-.142),s*(w-.041),lamp+.059,lamp+.082,signal,.059,.009)
                if name in ('pearl','citycab'):
                    band(s*(w-.129),s*(w-.046),lamp-.139,lamp+.058,ruby,.038,.011)
                band(s*.491,s*(w-.071),base+.169,base+.193,red,.02,.021)
                if not small:
                    c.oval(face(.566*s,base+.107,.022),(.036,.091,.047),chrome)
                    c.oval(face(.566*s,base+.107,.042),(.029,.077,.035),seal)
                band(.314*s,.321*s,h-.445,lamp+.025,graphite,.012)
            band(-.318,.318,h-.448,h-.439,graphite,.014)
            band(-.32,.32,lamp-.037,lamp-.017,satin,.024)
            plate_z=h-.348
        c.oval(face(0,h-.087,.031),(.012,.052,.032),chrome)
        c.oval(face(0,h-.087,.038),(.009,.038,.023),black)
        c.registration(face(0,plate_z,.029)[0],plate_z,end)
        # The light housing sweeps onto the fender at a constant physical
        # height, independent of where the wheel arch begins.
        for s in (-1,1):
            z=h-.035-width*.5+k if end==1 else h-.095
            def turn(u,offset,v):
                axis=end*(L-.333*u)
                lift=.022*sin(pi*u)+(.046 if end>0 else .033)*u
                t=z+lift+v*(1.-.89*u)
                return outward(axis,s*(flank(axis)+offset-.028*u),t)
            for a,b,off,m in [(-.058,.049,.015,black),(-.046,.038,.018,graphite if end>0 else lens),
                              (-.017,.004,.022,signal if end>0 else ruby)]:
                c.patch([[turn(u,off,v) for u in np.linspace(.0,.98,18)]
                        for v in [a,b]],m,(0,s,0))
