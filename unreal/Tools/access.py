"""Split front doors from the actual fleet triangles, in Unreal centimetres.
Only a car being boarded uses these three pieces. All share its normal MID.
"""
import json
from pathlib import Path
import numpy as np
from coachwork import DESIGNS

root=Path(__file__).resolve().parents[2]
data=root/'build/ue/BayCity'
models=[]
pivots=[]

def cut(tris,planes):
    """Convex clip. Keep vertex finish and smooth normals along the new cut."""
    outside=[]
    for a,b,c,d in planes:
        if not len(tris): break
        dist=tris[:,:,:3] @ np.array([a,b,c])+d
        inside=dist>=-1e-5
        count=inside.sum(axis=1)
        outside.append(tris[count==0])
        keep=[tris[count==3]]
        for k in (1,2):
            sel=count==k
            if not sel.any(): continue
            # Rotate cyclically so the lone corner is first.
            idx=(np.argmax(inside[sel] if k==1 else ~inside[sel],axis=1)[:,None]+np.arange(3))%3
            row=np.arange(len(idx))[:,None]
            p,q,r=tris[sel][row,idx].transpose(1,0,2)
            x,y,z=dist[sel][row,idx].T[:,:,None]
            u=p+(q-p)*x/(x-y)
            v=p+(r-p)*x/(x-z)
            small,big=(keep,outside) if k==1 else (outside,keep)
            small.append(np.stack((p,u,v),1))
            big.extend((np.stack((u,q,r),1),np.stack((u,r,v),1)))
        tris=np.concatenate(keep)
    return tris,np.concatenate(outside)

def box(origin,extent,tint=(.026,.031,.04),rough=.53):
    xyz=np.array(origin)+np.array([[(-.5,.5)[(i>>j)&1] for j in range(3)] for i in range(8)])*extent
    parts=[]
    for k in range(3):
        for s in (0,1):
            n=np.eye(3)[k]*(2*s-1)
            a=s<<k
            u,v=1<<((k+1)%3),1<<((k+2)%3)
            if s: u,v=v,u
            for ids in [[a,a+u,a+v],[a+u,a+v+u,a+v]]:
                parts.append([list(xyz[i])+list(n)+[rough,.09,*tint,0.] for i in ids])
    return np.array(parts)

def wheel(center):
    # Tilted wheel rim. The vehicle material uses roughness/metallic in
    # UV1 and a zero animation mask for the stationary cabin.
    a,b=np.meshgrid(np.linspace(0,2*np.pi,33),np.linspace(0,2*np.pi,8),indexing='ij')
    axis=np.array([.86,0.,-.51])
    ring=np.dstack((.51*np.sin(a),np.cos(a),.86*np.sin(a)))
    n=ring*np.cos(b)[:,:,None]+axis*np.sin(b)[:,:,None]
    v=np.concatenate((center+ring*17.+n*1.9,n,np.broadcast_to([.42,.1,.022,.027,.03,0.],a.shape+(6,))),axis=2)
    quads=np.stack((v[:-1,:-1],v[1:,:-1],v[1:,1:],v[:-1,1:]),axis=2).reshape(-1,4,12)
    return quads[:,[0,2,1,0,3,2]].reshape(-1,3,12)

def save(name,parts):
    triangles=np.concatenate(parts).astype('<f4')
    a,b,c=triangles[:,:,:3].transpose(1,0,2)
    triangles=triangles[np.linalg.norm(np.cross(b-a,c-a),axis=1)>.001]
    v=triangles.reshape(-1,12)
    v[:,3:6]/=np.maximum(1e-7,np.linalg.norm(v[:,3:6],axis=1,keepdims=True))
    assert np.isfinite(v).all() and len(v)>100
    # Keep hard normals and finish boundaries separate when welding.
    _,ix,inv=np.unique(v.view('V48'),return_index=True,return_inverse=True)
    with open(data/(name+'.bin'),'wb') as f:
        v[ix].tofile(f)
        inv.astype('<i4').tofile(f)
    models.append(dict(name=name,material='vehicle',vertices=len(ix),triangles=len(triangles)))

def split(m):
    name=m['name'][3:]
    with open(data/(m['name']+'.bin'),'rb') as f:
        v=np.fromfile(f,'<f4',count=m['vertices']*12).reshape(-1,12)
        full=v[np.fromfile(f,'<i4').reshape(-1,3)].astype(float)
    d=DESIGNS.get(name)
    if d:
        rear=d.pillar*100
        front=(d.axle-d.tyre)*100-12
        width=d.width*100
        rail,top,brow=d.waist*100,d.roof*100-10,d.brow*100
        sill=34 if name!='garnet' else 30
        handle=rear+14.8
        region=v[(abs(v[:,0]-handle)<3)&(v[:,2]<rail)&(v[:,2]>rail*.67)]
        hz=region[region[:,1].argmax(),2]
        seat=rear+19
        cushion=min(top-83,46 if name!='pearl' else 56)
    elif name=='van':
        rear,front,width,rail,top,brow,sill,handle,hz,seat,cushion=88,201,94.4,101,185,166,78,109,92.5,114,87
    else:
        rear,front,width,rail,top,brow,sill,handle,hz,seat,cushion=172,284,104.5,119,233,276,94,193,110.5,202,117
    # Remove the false parcel shelf through the passenger space (the normal
    # fleet glass is opaque). Retain the nose, roof, mirrors and wheel wells.
    if d:
        _,full=cut(full,[(1,0,0,28-rear),(-1,0,0,front),(0,1,0,width-7),(0,-1,0,width-7),
                         (0,0,1,12-rail),(0,0,-1,rail+12)])
    else:
        # Cab shells have horizontal caps at the belt.
        _,full=cut(full,[(1,0,0,1-rear),(-1,0,0,front),(0,1,0,width-2),(0,-1,0,width-2),
                         (0,0,1,2-rail),(0,0,-1,rail+5.6)])
    shell=[]
    for sign,side in [(-1,'Left'),(1,'Right')]:
        slope=(front-brow)/(top-rail)
        door,full=cut(full,[(1,0,0,-rear),(-1,0,0,front),(0,sign,0,26-width),
                              (0,0,1,-sill),(0,0,-1,top),(-1,0,-slope,front+slope*rail)])
        # Interior card, armrest, grip, window lining, seal and brushed sill.
        length=front-rear
        mid=(rear+front)/2
        trim=(.115,.125,.133)
        card=[door,box((mid,sign*(width-7),(sill+rail)*.5),(length,9,rail-sill)),
              box((mid,sign*(width-12),rail-5),(length-4,4,6),trim),
              box((mid-9,sign*(width-14),rail-18),(47,7,7)),
              box((mid+8,sign*(width-18),rail-14),(31,3,3),trim,.25),
              box((mid-7,sign*(width-16),rail-14),(3,6,3),trim,.25),
              box((mid+23,sign*(width-16),rail-14),(3,6,3),trim,.25),
              box((mid+6,sign*(width-12),rail-24),(length*.61,2,3),(.055,.062,.065))]
        # Dark interior facing on the back of the curved outer surface.
        back=door[:,::-1].copy()
        back[:,:,1]-=sign*.45
        back[:,:,3:6]*=-1
        back[:,:,6:]=[.28,.14,.025,.038,.052,0]
        card.append(back)
        save('SM_'+name+'_'+side,card)
        shell.extend([box((mid,sign*(width-10),sill-2),(length,19,4),trim),
                      box((rear-3,sign*(width-14),(sill+top)/2),(6,14,top-sill)),
                      box((front+2,sign*(width-12),(sill+rail)/2),(5,14,rail-sill)),
                      box((seat+6,sign*39,cushion-6),(42,43,12)),
                      box((seat-15,sign*39,cushion+23),(9,41,55)),
                      box((seat-18,sign*39,cushion+57),(10,24,18),trim)])
    hub=(seat+40,-39,cushion+42)
    shell.extend([wheel(hub),box(hub,(5,33,5)),box(hub,(8,14,12),trim),
                  box((seat+54,-39,cushion+39),(26,6,8)),
                  box((front-22,0,rail-9),(4,2*width-23,3),trim),
                  box((front-25,0,rail-12),(3,23,13),(.019,.056,.068),.22)])
    shell.extend([full,box((mid,0,sill-5),(length,2*width-20,6)),
                  box((rear-21,0,(sill+rail)/2),(10,2*width-14,rail-sill)),
                  box((front-9,0,rail-9),(23,2*width-17,19)),
                  box((seat+21,0,cushion),(57,18,18))])
    # Back faces across the cabin prevent the open door seeing through
    # the opposite window, roof or closed body from the inside.
    center=full[:,:,:3].mean(1)
    in_cabin=(center[:,0]>rear-65)&(center[:,0]<front+42)&(center[:,2]>sill-14)&(abs(center[:,1])<width+4)
    liner=full[in_cabin,::-1].copy()
    liner[:,:,:3]-=.65*liner[:,:,3:6]
    liner[:,:,3:6]*=-1
    liner[:,:,6:]=[.51,.08,.019,.024,.032,0]
    shell.append(liner)
    save('SM_'+name+'_Cabin',shell)
    pivots.append('    {'+', '.join('%.2f'%n for n in (rear,front,width,sill,top,handle,hz,seat,cushion,rail-14))+'}, // '+name)
    print(name,pivots[-1])

for model in json.loads((data/'district_fleet.json').read_text())[:9]:
    split(model)
(data/'access.json').write_text(json.dumps(models))
(root/'unreal/Source/LUCID/AccessDimensions.inl').write_text('// Generated by Tools/access.py in Fleet order, centimetres.\n'+'\n'.join(pivots)+'\n')
