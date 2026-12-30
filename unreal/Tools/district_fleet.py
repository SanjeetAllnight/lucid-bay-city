"""Build the additional Bay City vehicles without rebuilding the level."""
import json
from math import sin,cos,pi
import numpy as np
from coachwork import Coach, DESIGNS, passenger, signal, projector, red, satin
from fleet import (finish, graphite, seal, chrome, alloy,
                   ivory, ruby, led, gold, lens, lettering, GLYPHS)
from prepare import OUT, write_mesh

# Cab-over commercial vehicles. X points forward. All dimensions are metres.
enamel=finish('e3e6df',.185,.37)
teal=finish('067e86',.205,.44)
navy=finish('112c47',.21,.41)
orange=finish('df5518',.22,.36)
window=finish('1e3544',.103,.65)
black=finish('0a131d',.28,.18)
marker=finish('ffc351',.21,.22,.78)
GLYPHS.update(**{'1':'26227'},M='57755',N='57775',F='74744',Q='25573',W='55775',E='74747',
              L='44447',D='65556',R='65655',O='25552',S='34216',C='34443',
              U='55557',G='34553',H='55755',V='55552',P='65644')

def shell(c,rows,m):
    # Closed, cambered sections. Radius, taper and rake vary with height.
    rings=[]
    for z,rear,nose,w,r in rows:
        rings.append([(x+r*cos(t),y+r*sin(t),z)
                      for i,(x,y) in enumerate(((nose-r,w-r),(rear+r,w-r),
                                                 (rear+r,-w+r),(nose-r,-w+r)))
                      for t in np.linspace(i*pi/2,(i+1)*pi/2,6)])
    for a,b in zip(rings,rings[1:]):
        for j in range(len(a)):
            k=(j+1)%len(a)
            edge=np.subtract(a[k],a[j])
            c.patch([[a[j],a[k]],[b[j],b[k]]],m,(edge[1],-edge[0],0))
    for ring,d in ((rings[0],-1),(rings[-1],1)):
        for j in range(1,12):
            c.patch([[ring[j-1],ring[j]],[ring[-j],ring[-j-1]]],m,(0,0,d))

def commercial(kind,route='M1'):
    bus=kind=='bus'
    truck=kind=='truck'
    c=Coach()
    box=c.box
    L,w,h,r,axle=(4.65,1.19,3.11,.474,2.56) if bus else (
        (3.18,1.045,2.62,.432,1.86) if truck else (2.34,.944,2.14,.356,1.455))
    rear=L-1.88 if truck else -L
    belt=1.13 if bus else 1.19 if truck else 1.01
    rake=.09 if bus else .21 if truck else .56
    body=orange if truck else enamel
    shade=teal if bus else navy
    # Lower skirt is cut around the tyres. An inset chassis closes the arches.
    box((0,0,.51),(2*L-.17,2*w-.54,.48),seal)
    for s in [-1,1]:
        for x in (-axle,axle):
            c.wheel(x,s,w-.096,r,8 if bus else 6,False)
            radius=r+.046
            for j in range(20):
                a,b=j*pi/20,(j+1)*pi/20
                def arch(t,dr=0):
                    return (x+(radius+dr)*cos(t),s*(w+.007),r+(radius+dr)*sin(t))
                c.patch([[arch(a),arch(b)],[arch(a,.037),arch(b,.037)]],graphite,(0,s,0))
                c.patch([[arch(a,.037),arch(b,.037)],[(arch(t,.037)[0],s*w,belt) for t in (a,b)]],
                        body if not truck or x>0 else graphite,(0,s,0))
        for lo,hi in ((-L+.04,-axle-r-.083),(-axle+r+.083,axle-r-.083),(axle+r+.083,L-.04)):
            x=(lo+hi)/2
            box((x,s*(w-.095),(.29+belt)/2),(hi-lo,.19,belt-.29),body if not truck or x>1 else graphite)
            box((x,s*w,.355),(hi-lo,.015,.076),graphite)
            if not truck:
                box((x,s*(w+.006),.53),(hi-lo,.016,.053),shade)
            for edge in (lo+.08,hi-.08):
                box((edge,s*(w+.014),.44),(.104,.02,.034),marker)
        if truck:
            for j in range(2):
                box((-.42,s*w,.48+j*.19),(1.88,.04,.082),alloy)
        box((L-.52,s*(w+.115),belt+.58),(.064,.36,.049),black)
        c.oval((L-.51,s*(w+.23),belt+.48),(.093,.089,.188 if bus or truck else .12),graphite)
        c.oval((L-.57,s*(w+.23),belt+.48),(.042,.081,.154 if bus or truck else .091),chrome)
    # Raked glazing band and a double return on the roof drip rail.
    top=h-.22
    shell(c,[(belt-.012,rear,L,w,.095),(belt+.045,rear,L,w,.095)],body)
    shell(c,[(belt+.045,rear,L,w,.095),(top,rear+.035,L-rake,w-.044,.118)],window)
    shell(c,[(top,rear+.035,L-rake,w-.044,.118),(top+.043,rear+.034,L-rake,w-.026,.12),
             (h-.052,rear+.07,L-rake-.031,w-.06,.17),(h,rear+.14,L-rake-.14,w-.126,.21)],body)
    for s in [-1,1]:
        def panel(a,b,z0,z1,m,d=.01):
            c.patch([[(x,s*(w-.044*(z-belt-.045)/(top-belt-.045)+d),z) for x in (a,b)]
                     for z in (z0,z1)],m,(0,s,0))
        panel(rear+.09,L-rake-.12,belt+.05,belt+.126,shade)
        if bus:
            panel(-L+.12,L-.25,top-.2,top-.04,navy)
            for j in range(8):
                a=-4.49+j*1.095
                panel(a,a+.083,belt+.06,top,black,.017)
                panel(a+.116,a+1.06,top-.161,top-.144,finish('fff1c7',.22,.12,.22),.018)
                box((a+.22,s*(w+.01),.797),(.011,.01,.53),graphite)
            for j in range(9):
                box((-4.13,s*(w+.025),.63+j*.043),(.56,.02,.021),black)
            if s>0:
                for x in (.27,3.64):
                    box((x,w+.015,1.382),(1.14,.035,2.226),black)
                    for j in [-1,1]:
                        box((x+j*.279,w+.039,1.419),(.475,.022,1.946),window)
                        box((x+j*.095,w+.058,1.337),(.024,.018,.675),marker)
                    box((x,w+.05,.275),(1.16,.145,.05),alloy)
        else:
            panel(rear+.033,L-1.52 if not truck else rear+.18,belt+.046,top,body,.017)
            panel(L-1.52,L-1.43,belt+.046,top,black,.025)
            for x in (L-1.46,L-.32):
                box((x,s*(w+.016),.791),(.012,.009,.471),graphite)
            box((L-1.25,s*(w+.038),belt-.085),(.238,.032,.042),black)
            if not truck:
                panel(-L+.14,.72,1.245,1.49,teal,.03)
                panel(-L+.14,.72,1.51,1.563,orange,.03)
                for x in (-1.91,-1.61,-1.31):
                    panel(x,x+.112,1.25,1.485,ivory,.04)
    for sign in [-1,1]:
        face=sign*L
        box((face-sign*.099,0,(belt+.3)/2),(.198,2*w-.09,belt-.3),body)
        box((face,0,.381),(.118,2*w-.08,.162),graphite)
        c.registration(face+sign*.066,.389,sign)
        for s in (-1,1):
            box((face,s*(w-.26),.736),(.05,.374,.214),black if sign>0 else lens)
            if sign>0:
                for k in (-1,1):
                    y=s*(w-.26+k*.072)
                    c.oval((face+.026,y,.742),(.011,.059,.055),chrome)
                    c.oval((face+.033,y,.742),(.008,.046,.044),projector)
                box((face+.052,s*(w-.26),.663),(.024,.322,.019),led)
            else:
                for j in range(2):
                    box((face-.035,s*(w-.26),.674+.122*j),(.024,.318,.029),ruby)
            box((face+sign*.039,s*(w-.099),.734),(.025,.038,.134),signal)
            box((face+sign*.038,s*(w-.451),.733),(.022,.028,.165),gold)
        if sign>0:
            box((face+.009,0,.73),(.026,.86,.314),black)
            for j in range(5): box((face+.028,0,.619+j*.055),(.021,.836,.012),alloy)
        else:
            for y in [-.338,.338]:
                box((face-.042,y,.632),(.054,.174,.044),red)
    # Curved gasket borders, twin sweep arms and a destination visor.
    for s in [-1,1]:
        def windshield(t,u):
            return (L-rake*t+.012,u*(w-.15-.051*t),belt+.045+t*(top-belt-.045))
        c.patch([[windshield(t,s*u) for u in (.92,.994)]
                 for t in np.linspace(0,1,8)],black,(1,0,0))
        for start,stop,slope,h0 in [(-.4,.4,.062,.119),(-.24,.16,-.25,.097)]:
            c.patch([[np.add(windshield(h0+slope*a+k,a+s*.452),(.018,0,0))
                      for a in np.linspace(start,stop,5)] for k in (-.009,.009)],seal,(1,0,0))
        box((L-.102,s*(w-.22),.975),(.23,.135,.043),marker)
        if not bus:
            box((L-1.18,s*(w+.017),.63),(.35,.018,.114),shade)
            for j in range(3):
                box((L-1.266+j*.078,s*(w+.03),.63),(.044,.017,.088),ivory)

    if not bus:
        # Cab sun visor, rubber windshield border, delivery vents and
        # a step behind the leading door break up the slab sides.
        for t in (.023,.975):
            box((L-t*rake+.014,0,belt+.045+t*(top-belt-.045)),(.031,2*w-.253,.044),black)
        box((L-rake+.033,0,top+.019),(.167,2*w-.153,.077),navy)
        for s in (-1,1):
            box((L-1.173,s*(w+.012),.302),(.708,.154,.043),satin)
            box((L-rake-.078,s*(w-.016),top+.062),(.122,.051,.054),marker)
        if not truck:
            for x in (-1.955,-1.076,-.197,.68):
                for s in (-1,1):
                    box((x,s*(w+.013),.799),(.007,.012,.29),alloy)
            for s in (-1,1):
                panel(-L+.127,.724,1.802,1.831,alloy,.026)
                panel(-L+.127,.724,1.134,1.168,alloy,.026)
        for z in (.877,.914,.951):
            box((L+.019,0,z),(.037,1.19,.018),graphite)
    if bus:
        box((0,0,h+.116),(3.9,1.68,.24),ivory)
        for j in range(17): box((j*.19-1.52,0,h+.24),(.053,1.29,.019),graphite)
        box((L-.066,0,2.61),(.112,2.046,.435),black)
        lettering(c,L-.005,2.61,1,route,.067,marker)
        box((-L+.01,0,2.59),(.106,2.02,.434),black)
        lettering(c,-L-.051,2.59,-1,route,.062,marker)
        for j in range(7): box((-L-.012,0,1.224+j*.068),(.026,1.805,.033),graphite)
    elif truck:
        box((-.964,0,2.106),(4.431,2.14,2.144),ivory)
        for s in [-1,1]:
            for j in range(30):
                box((-3.115+j*.147,s*1.077,2.099),(.023,.022,2.026),alloy)
            box((-.964,s*1.09,1.65),(4.403,.021,.286),orange)
            for z in (1.081,3.13): box((-.964,s*1.088,z),(4.476,.049,.064),chrome)
            box((-3.2,s*.504,2.105),(.048,.97,1.971),enamel)
            for y in (.26,.78): box((-3.235,s*y,2.105),(.043,.035,1.909),alloy)
            for z in (1.29,2.08,2.93): box((-3.251,s*.91,z),(.032,.212,.067),graphite)
            box((-3.206,s*.989,3.08),(.05,.122,.044),ruby)
    else:
        box((-L+.016,0,1.513),(.075,1.728,.93),enamel)
        box((-L-.031,0,1.46),(.015,1.721,.155),teal)
        box((-L-.048,0,1.364),(.022,.019,1.17),seal)
        box((-L-.039,0,1.888),(.017,.51,.041),ruby)
    return c.parts

def build():
    OUT.mkdir(exist_ok=True,parents=True)
    models=[]
    def add(name,parts):
        models.append(write_mesh('SM_'+name,'vehicle',parts))
    for name in DESIGNS: add(name,passenger(name))
    for name in ('van','truck'): add(name,commercial(name))
    for route in ('M1','N2','F3','Q4','W5'): add(route,commercial('bus',route))
    (OUT/'district_fleet.json').write_text(json.dumps(models))
    for m in models: print(m['name'],m['triangles'])
if __name__=='__main__': build()
