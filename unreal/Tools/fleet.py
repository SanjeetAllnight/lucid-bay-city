"""Bay City vehicle surfaces. Design coordinates are metres forward, right, up.

One indexed mesh per model. Each patch carries linear RGB, roughness,
metalness and normalized lamp power in the same layout as the city props.
"""
from math import cos, sin, pi, sqrt
import numpy as np

# Paint, half-length, track half-width, wheel radius, roof height, rear and
# front glass limits, roof limits and spoke count.
MODELS = {
    'taxi':   ('ffad09',2.36,.824,.346,1.515,-1.68,1.12,-.91,.35,8),
    'saloon': ('455f76',2.41,.835,.356,1.455,-1.78,1.05,-.82,.26,10),
    'pearl':  ('eeeae2',2.32,.844,.385,1.695,-2.12,1.22,-1.58,.49,6),
    'garnet': ('9f1927',2.34,.848,.358,1.355,-2.02,1.12,-.61,.20,5),
}

def finish(rgb, rough=.3, metal=.1, power=0):
    return (rough,metal,*[((b/255+.055)/1.055)**2.4 for b in bytes.fromhex(rgb)],power/8)

tire=finish('191c20',.68,0)
seal=finish('0b1117',.44)
chrome=finish('c9d1d9',.175,.86)
alloy=finish('84939f',.23,.76)
graphite=finish('29323b',.26,.64)
glass=finish('172736',.07,.58)
lens=finish('64131c',.14,.29)
ruby=finish('ff1409',.17,.16,2.1)
led=finish('d9eeff',.15,.18,4.4)
gold=finish('ffa325',.24,.15,1.6)
ivory=finish('dadbd5',.34,.17)
plate=finish('fff2cc',.3,.15,.14)

class Shell:
    def __init__(self):
        self.parts=[]

    def patch(self,grid,mat,out):
        """Smooth parametric strip. Resolve outward winding in design space."""
        p=np.array(grid,dtype=float)
        du,dv=np.gradient(p,axis=(0,1))
        n=np.cross(du,dv)
        n/=np.maximum(1e-14,np.linalg.norm(n,axis=2,keepdims=True))
        facing=np.asarray(out)
        if facing.ndim==1:
            if np.sum(n*facing)<0: n=-n
        else:
            n=facing
        k=np.arange(p.shape[0]*p.shape[1]).reshape(p.shape[:2])[:-1,:-1].ravel()
        w=p.shape[1]
        tri=(k[:,None]+[0,w,w+1,0,w+1,1]).reshape(-1,3)
        p=p.reshape(-1,3)
        n=n.reshape(-1,3)
        a,b,c=p[tri].transpose(1,0,2)
        fn=np.cross(b-a,c-a)
        reverse=(fn*n[tri[:,0]]).sum(1)<0
        tri[reverse]=tri[reverse][:,[0,2,1]]
        # Convert back to the exporter's east, up, south basis.
        data=np.column_stack((p[:,1],p[:,2],-p[:,0],n[:,1],n[:,2],-n[:,0],
                              np.broadcast_to(mat,(len(p),6))))
        self.parts.append(data[tri].reshape(-1,12).astype('<f4'))

    def box(self,center,dims,mat,angle=0):
        c=np.array(center)
        axes=np.array([[cos(angle),0,sin(angle)],[0,1,0],[-sin(angle),0,cos(angle)]])
        lengths=axes*np.asarray(dims)[:,None]*.5
        for i in range(3):
            for s in (-1,1):
                self.patch([[c+s*lengths[i]+u*lengths[i-1]+v*lengths[i-2]
                             for u in (-1,1)] for v in (-1,1)],mat,s*axes[i])

    def oval(self,center,radii,mat):
        t=np.linspace(.001,pi-.001,8)[:,None]
        a=np.linspace(0,2*pi,17)[None,:]
        sphere=np.stack(np.broadcast_arrays(np.sin(t)*np.cos(a),np.sin(t)*np.sin(a),np.cos(t)),2)
        n=sphere/radii
        self.patch(center+sphere*radii,mat,n/np.linalg.norm(n,axis=2,keepdims=True))

    def wheel(self,x,s,track,r,spokes,sport):
        def lathe(profile,mat,count=32):
            self.patch([[(x+rad*cos(a),s*(track+depth),r+rad*sin(a))
                         for a in np.linspace(0,2*pi,count+1)] for rad,depth in profile],mat,(0,s,0))
        lathe([(r*.57,-.105),(r*.86,-.115),(r*.98,-.094),(r,-.07),(r,.068),
               (r*.984,.094),(r*.93,.111),(r*.83,.12),(r*.71,.115),(r*.64,.098)],tire)
        lip=r*(.728 if sport else .675)
        lathe([(lip,.104),(lip,.122),(lip-.012,.124),(lip-.023,.104)],chrome)
        lathe([(lip-.023,.104),(lip-.025,.026),(.001,.026)],seal)
        lathe([(.001,.055),(lip*.76,.055),(lip*.80,.045)],alloy)
        self.box((x+.126,s*(track+.068),r),(.054,.035,.162),lens if sport else graphite)
        for j in range(spokes):
            a=2*pi*j/spokes
            for branch in (-1,1):
                self.patch([[(x+rad*cos(a+offset),s*(track+depth),r+rad*sin(a+offset))
                             for offset in (splay*branch-half,splay*branch+half)]
                            for rad,splay,half,depth in [(.04,0,.28,.105),(.105,.043,.092,.124),
                                                       (lip-.014,.137,.033,.113)]],chrome,(0,s,0))
        lathe([(.001,.126),(.048,.126),(.06,.119),(.066,.096)],graphite,20)
        lathe([(.001,.128),(.025,.128)],chrome,16)
        for j in range(5):
            a=2*pi*j/5
            self.box((x+.041*cos(a),s*(track+.127),r+.041*sin(a)),(.011,.008,.011),alloy,a)

def vehicle(model):
    color,L,track,r,roof,rear,front,roof0,roof1,spokes=MODELS[model]
    L-=.115
    suv=model=='pearl'
    sport=model=='garnet'
    cab=model=='taxi'
    paint=finish(color,.185,.31 if cab or suv else .52)
    car=Shell()
    wheelbase=1.41 if suv else 1.455
    width=track+.126
    def belt(x):
        return .958+.13*suv-.047*sport-.03*x-.083*(abs(x)/L)**5
    def flank(x):
        return width-.026*cos(pi*x/wheelbase)-.175*(abs(x)/L)**9
    def deck(x):
        return belt(x)+.055
    def curve(x):
        return x/L*.177*(abs(x)/L)**5
    def border(x):
        return .165+.042*suv+.032*(abs(x)/L)**6
    def opening(x):
        t=abs(abs(x)-wheelbase)
        return r+sqrt(max(0,(r+.047)**2-t*t)) if t<=r+.047001 else border(x)

    arch=[wheelbase+(r+.047)*cos(a) for a in np.linspace(0,pi,23)]
    stations=sorted(set([L*j/24 for j in range(-24,25)]+
                        [s*x for s in (-1,1) for x in arch+[min(arch)-.018,max(arch)+.018]]))
    def side(x,s):
        w=flank(x)
        z=opening(x)
        h=belt(x)
        bulge=.014 if z>r-.01 else -.038
        return [(x,s*(w+dy),z+(h-z)*t) for t,dy in
                [(0,bulge),(.07,bulge+.007),(.17,bulge*.48),(.48,0),(.76,.006),
                 (.84,.012),(.90,.008),(.98,-.025),(1,-.069)]]
    for s in (-1,1):
        car.patch([side(x,s) for x in stations],paint,(0,s,0))
        for sign in (-1,1):
            wx=wheelbase*sign
            car.wheel(wx,s,track,r,spokes,sport)
            # Fold the metal back into each wheel opening.
            for section,mat in [([(-.225,0),(.013,0)],seal),
                                ([(.015,0),(.024,.014),(.018,.036)],graphite if suv else paint)]:
                car.patch([[(wx+(r+.047+dr)*cos(a),s*(flank(wx+(r+.047)*cos(a))+dy),
                             r+(r+.047+dr)*sin(a)) for dy,dr in section]
                           for a in np.linspace(0,pi,23)],mat,(0,s,0) if mat!=seal else (0,0,-1))
        car.box((0,s*(width-.039),border(0)+.038),(1.98,.079,.084),graphite)
        car.box((0,s*(width+.002),border(0)+.074),(1.94,.012,.013),chrome)
        # Shut lines, shoulder accent and inset grips.
        for x in (-.98,-.21,.985):
            car.patch([[(x+dx,s*(abs(y)+.004),z) for dx in (-.005,.005)]
                       for _,y,z in side(x,s)[1:]],seal,(0,s,0))
        for x in (-.785,-.04):
            car.oval((x,s*(flank(x)+.009),belt(x)-.186),(.116,.014,.031),graphite)
            car.oval((x,s*(flank(x)+.026),belt(x)-.182),(.102,.016,.017),chrome)
        if cab:
            for j in range(27):
                x=-.963+j*.073
                car.patch([[(x+dx,s*(flank(x+dx)+.008),.548+dz) for dx in (0,.073)]
                           for dz in (0,.093)],seal,(0,s,0))
                car.box((x+.036,s*(flank(x)+.012),.571+.044*(j%2)),(.045,.006,.04),ivory)

    # Crown the bonnet and boot and round the bumper corners in plan view.
    spans=np.linspace(-1,1,25)
    def hood(x,t):
        return (x+curve(x)*(1-t*t),t*(flank(x)-.069),deck(x)-.055*t*t)
    car.patch([[hood(x,t) for t in spans] for x in stations],paint,(0,0,1))
    car.box((0,0,border(0)),(2*L-.4,1.52,.042),seal)
    for s in (-1,1):
        for t in (.68,.98):
            car.patch([[np.add(hood(x,s*(t+dt)),(0,0,.004)) for dt in (-.006,.006)]
                        for x in np.linspace(front,L-.08,14)],graphite if t>.8 else paint,(0,0,1))

    # Continuous curved roof and glass. Short overhangs and sloping pillars
    # distinguish the fastback, long-roof crossover and two sedans.
    def cabin(x,t):
        if x<roof0:
            u=(x-rear)/(roof0-rear)
            f=u*(1.57-.57*u)
        elif x>roof1:
            u=(front-x)/(front-roof1)
            f=u*(1.47-.47*u)
        else:
            f=1+.045*sin(pi*(x-roof0)/(roof1-roof0))
        return (x,t*(.834-.147*f),deck(x)+.012+(roof-deck(x)-.017)*f-(.052+.018*f)*t*t)
    for a,b,m in [(rear,roof0,glass),(roof0,roof1,paint),(roof1,front,glass)]:
        car.patch([[cabin(x,t) for t in spans] for x in np.linspace(a,b,9)],m,(0,0,1))
    # Seals and parked wipers follow the crown of the glazing.
    for x in (rear+.013, roof0-.015, roof1+.015, front-.013):
        car.patch([[np.add(cabin(x+dx,t),(0,0,.006)) for t in spans]
                   for dx in (-.012,.012)],seal,(0,0,1))
    for start in (-.86,-.01):
        car.patch([[np.add(cabin(front-.13+.074*k+dx,start+.81*k),(0,0,.014))
                    for k in np.linspace(0,1,12)] for dx in (-.012,.012)],seal,(0,0,1))
    car.patch([[np.add(cabin(rear+.05+dx,t),(0,0,.009)) for t in np.linspace(-.22,.22,10)]
               for dx in (-.012,.012)],lens,(0,0,1))
    cross=np.linspace(rear,front,47)
    for s in (-1,1):
        def window(x,t,off=0):
            _,w,h=cabin(x,1)
            return (x,s*(.875*(1-t)+w*t+.018*sin(t*pi)+off),belt(x)+t*(h-belt(x)))
        car.patch([[window(x,t) for t in np.linspace(0,1,7)] for x in cross],glass,(0,s,0))
        for a,b,mat in [(0,.038,chrome),(.038,.073,seal),(.91,.955,seal),(.955,1,paint)]:
            car.patch([[window(x,t,.006) for t in (a,b)] for x in cross],mat,(0,s,0))
        for a,b,w,mat in [(rear+.12,roof0-.15,.16,paint),(-.21,-.29,.066,seal),
                          (front-.055,roof1+.05,.046,paint)]:
            car.patch([[window(a+t*(b-a)+dx,t,.012) for dx in (-w,w)]
                       for t in np.linspace(0,1,8)],mat,(0,s,0))
        for lo,hi in [(rear,roof0),(roof0,roof1),(roof1,front)]:
            car.patch([[np.add(cabin(x,s*t),(0,0,.008)) for t in (.928,1.012)]
                       for x in np.linspace(lo,hi,10)],paint,(0,0,1))
        car.box((.692,s*.89,belt(.69)+.08),(.081,.22,.053),seal)
        car.oval((.69,s*1.013,belt(.69)+.117),(.103,.151,.066),paint)
        car.oval((.624,s*1.013,belt(.69)+.114),(.052,.126,.049),graphite)
        car.oval((.597,s*1.013,belt(.69)+.116),(.032,.115,.043),chrome)
        if suv:
            car.box((-.54,s*.601,roof+.027),(1.86,.052,.056),alloy)
    if cab:
        car.box((-.25,0,roof+.045),(.32,.71,.035),seal)
        car.box((-.25,0,roof+.14),(.197,.56,.166),gold)
    add_fascias(car,L,flank,belt,border,paint,model,side)
    return car.parts

# Small extruded stamped characters, readable from either end of the street.
GLYPHS={'T':'72222','A':'25755','X':'55255','I':'72227','B':'65656',
        'Y':'55222','4':'55711','7':'71122','2':'71347','8':'75757','5':'74617','3':'71217'}

def lettering(car,x,z,sign,text,size,ink):
    for j,ch in enumerate(text):
        for row,bits in enumerate(GLYPHS[ch]):
            for bit in range(3):
                if int(bits)&(4>>bit):
                    y=sign*size*(len(text)*2-1-4*j-bit)
                    car.box((x,y,z+(2-row)*size),(.004,size*1.02,size*1.02),ink)

def add_fascias(car,L,flank,belt,border,paint,model,side):
    suv=model=='pearl'
    sport=model=='garnet'
    cab=model=='taxi'
    if cab:
        for s in (-1,1):
            lettering(car,-.25+s*.101,MODELS[model][4]+.14,s,'TAXI',.025,seal)
    w=flank(L)
    for end in (-1,1):
        h=belt(end*L)
        low=border(0)
        def face(y,z,d=0):
            return (end*(L+.177*(1-(y/w)**2)+d),y,z)
        def band(a,b,z0,z1,m,d=.008,slope=0):
            ys=np.linspace(a,b,max(3,int(abs(a-b)*14)))
            car.patch([[face(y,z+slope*(y-a)/(b-a),d) for y in ys]
                       for z in (z0,z1)],m,(end,0,0))
        # The entire front/rear cap shares the body seam. Fold the lower
        # lip underneath and wrap a dark valance around both corners.
        rows=side(end*L,1)
        spans=np.linspace(-1,1,25)
        cover=[]
        for i,(_,width,z) in enumerate(rows):
            row=[]
            for t in spans:
                crown=.055 if i==len(rows)-1 else 0.
                inset=.042 if i==0 else .009 if i==1 else 0.
                row.append((end*(L+(.177-inset)*(1-t*t)),t*width,z+crown*(1-t*t)))
            cover.append(row)
        car.patch(cover,paint,(end,0,0))
        car.patch([cover[0],[(end*(L-.33),.77*t,low) for t in spans]],seal,(0,0,-1))
        for s in [-1,1]:
            car.patch([[(x,s*(flank(x)-.036),border(x)+.025),
                        (x,s*(flank(x)-.034),border(x)-.012),
                        (x,s*(flank(x)-.108),low-.008)]
                       for x in np.linspace(end*(L-.313),end*L,12)],graphite,(0,s,-.5))
        band(-w+.03,w-.03,low+.035,low+.116,graphite,.008)
        band(-.716,.716,low+.092,low+.106,chrome,.013)
        # Parking sensors and an inset seam below the lamps.
        for y in (-.69,-.327,.327,.69):
            car.oval(face(y,.34,.012),(.006,.013,.013),graphite)
        band(-.745,.745,h-.205,h-.199,graphite,.008)
        if end==1:
            band(-.46,.46,.371,.58,seal)
            for j in range(5):
                band(-.45,.45,.39+.042*j,.402+.042*j,graphite,.014)
            band(-.412,.412,h-.145,h-.022,graphite)
            if sport:
                for j in range(-10,11):
                    band(j*.038-.006,j*.038+.006,h-.14,h-.03,alloy,.013)
            else:
                for i in range(3):
                    band(-.41,.41,h-.128+i*.045,h-.12+i*.045,chrome,.015)
            if suv:
                band(-.48,.48,h-.171,h-.149,chrome,.019)
            for s in (-1,1):
                band(s*.427,s*.779,h-.172,h-.025,seal,.012,.024)
                band(s*.438,s*.76,h-.155,h-.033,alloy,.016,.024)
                if sport or suv:
                    for y in (.47,.545,.62,.695):
                        band(s*(y-.027),s*(y+.027),h-.11,h-.065,led,.041)
                for y in (() if sport or suv else (.515,.664)):
                    car.oval(face(y*s,h-.087,.022),(.031,.064,.052),chrome)
                    car.oval(face(y*s,h-.087,.049),(.024,.044,.039),led)
                band(s*.439,s*.764,h-.166,h-.144,led,.034,.024)
                band(s*.739,s*.78,h-.12,h-.037,gold,.035)
                band(s*.527,s*.73,.355,.51,seal)
                band(s*.57,s*.723,.423,.442,led,.016)
        else:
            lamp=h-.19
            band(-.765,.765,h-.038,h-.026,graphite)
            if sport or suv:
                band(-.741,.741,lamp+.037,lamp+.143,lens)
                band(-.74,.74,lamp+.10,lamp+.116,ruby,.013)
            for s in (-1,1):
                band(.315*s,.784*s,lamp-.02,lamp+.158,seal,.014,.018)
                band(.327*s,.772*s,lamp-.009,lamp+.145,lens,.018,.018)
                if model=='saloon':
                    for y in [.39,.55,.71]:
                        car.oval(face(s*y,lamp+.071,.021),(.022,.06,.059),ruby)
                        car.oval(face(s*y,lamp+.071,.04),(.01,.042,.039),lens)
                else:
                    for j in [0,1]:
                        band(.35*s,.755*s,lamp+.016+j*.086,lamp+.042+j*.086,ruby,.023,.02)
                    band(.732*s,.761*s,lamp+.04,lamp+.122,ruby,.026)
                band(.346*s,.47*s,lamp+.058,lamp+.078,ivory,.027)
                band(.53*s,.727*s,.38,.417,lens,.012)
                car.oval(face(.601*s,.29,.026),(.03,.104,.047),chrome)
                car.oval(face(.601*s,.29,.043),(.033,.088,.034),seal)
            band(-.38,.38,lamp-.065,lamp-.045,chrome,.012)
            if sport:
                band(-.741,.741,h-.035,h-.007,graphite,.023)
            for s in (-1,1):
                band(s*.306,s*.313,h-.435,lamp-.025,graphite,.01)
            band(-.31,.31,h-.44,h-.431,graphite,.009)
        car.oval(face(0,h-.079,.033),(.023,.061,.042),chrome)
        car.oval(face(0,h-.079,.044),(.017,.045,.028),graphite)
        z=.478 if end==1 else h-.358
        car.box(face(0,z,.003),(.041,.50,.152),seal)
        car.box(face(0,z,.026),(.008,.462,.126),plate)
        car.box(face(0,z+.051,.031),(.003,.46,.018),alloy)
        lettering(car,end*(L+.211),z-.008,end,{'taxi':'BY472','pearl':'BY523','garnet':'BY782','saloon':'BY845'}[model],.017,seal)
