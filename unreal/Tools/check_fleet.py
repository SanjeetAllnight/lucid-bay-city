"""Check the actual wheel groups and contact points against runtime dimensions."""
import json
from pathlib import Path
import re
import numpy as np

root=Path(__file__).resolve().parents[1]
data=root.parent/'build/ue/BayCity'
spec=(root/'Source/LUCID/Fleet.h').read_text()
specs={name:tuple(map(float,values.split(','))) for name,values in
       re.findall(r'\{"(\w+)",([\d.,]+)\}',spec)}
models=json.loads((data/'district_fleet.json').read_text())
assert len(models)==len(specs)==14
for m in models:
    tag=m['name'].removeprefix('SM_')
    r,length,width,height,light,offset,axle,track,roof=specs[tag]
    path=data/(m['name']+'.bin')
    n=m['vertices']
    v=np.fromfile(path,'<f4',count=n*12).reshape(-1,12)
    t=np.fromfile(path,'<i4',offset=n*48).reshape(-1,3)
    assert np.isfinite(v).all() and t.min()>=0 and t.max()<n
    assert len(t)==m['triangles'] and len(t)<50000,tag
    assert v[:,2].min()>=-.001 and v[:,2].max()<=height+3,tag
    assert np.abs(v[:,0]).max()<length+3,tag
    np.testing.assert_allclose(np.linalg.norm(v[:,3:6],axis=1),1,atol=1e-4)
    # UV2.x is constant across a triangle. Mixed labels would tear off a
    # corner of a spoke, plate or brake caliper as the wheel rotates.
    assert (np.ptp(v[t,11],axis=1)==0).all(),tag
    for end in (-1,1):
        assert len(v[(v[:,11]==-3)&(v[:,0]*end>length-14)])>0,tag
        for side in (-1,1):
            q=v[(v[:,0]*end>1)&(v[:,1]*side>1)]
            assert len(q[q[:,11]==-2])>0,tag
            tyre=q[q[:,11]==-1,:3]*.01
            np.testing.assert_allclose(tyre[:,2].min(),0,atol=1e-5)
            np.testing.assert_allclose(tyre[:,2].max(),2*r,atol=1e-5)
            bottom=tyre[tyre[:,2]<.0001]
            np.testing.assert_allclose(bottom[:,:2].mean(axis=0),[end*axle,side*track],atol=1e-5)
print('Fleet geometry and wheel data agree for all 14 models')
