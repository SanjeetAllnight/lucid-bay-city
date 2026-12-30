"""Extract only the head and hands of the CC0 MakeHuman mesh in centimetres."""
from pathlib import Path
from urllib.request import urlretrieve
import numpy as np

OUT = Path(__file__).resolve().parent
CACHE = OUT.parents[2] / "build/ue/avatar"
CACHE.mkdir(parents=True, exist_ok=True)
REV = 'a8bc2d54ff0ac92e78ff71431b1023eda42bf482'
def asset(path):
    local = CACHE / Path(path).name
    if not local.exists():
        urlretrieve(f'https://raw.githubusercontent.com/makehumancommunity/makehuman/{REV}/makehuman/data/{path}', local)
    return local

vertices, groups = [], {}
for line in asset('3dobjs/base.obj').read_text().splitlines():
    if line.startswith('v '):
        vertices.append([float(x) for x in line.split()[1:]])
    if line.startswith('g '):
        current = groups[line.split()[1]] = []
    if line.startswith('f '):
        current.append([int(x.split('/')[0])-1 for x in line.split()[1:]])
v = np.array(vertices)
for variant, weight in zip(('asian','caucasian','african'),(.36,.44,.20)):
    t = np.loadtxt(asset(f'targets/macrodetails/{variant}-male-young.target'))
    v[t[:,0].astype(int)] += weight*t[:,1:]
v = v[:,[2,0,1]]*10
def joint(name):
    return v[np.unique(groups['joint-l-'+name])].mean(axis=0)
def unit(a):
    return a/np.linalg.norm(a)
def crop(points,mask):
    faces = np.array([f for f in groups['body'] if mask[f].all()])
    used, indices = np.unique(faces.ravel(),return_inverse=True)
    return points[used].astype('f'),indices.reshape(faces.shape).astype('i')

head, skull = crop(v-[5.5,0,71.1], (v[:,2]>61) & (abs(v[:,1])<10))
wrist = joint('hand')
down = unit(joint('finger-3-3')-wrist)
thumb = joint('finger-1-3')-wrist
fore = unit(thumb-down*(thumb@down))
p = (v-wrist) @ np.column_stack([fore,np.cross(fore,down),-down])
# A small overlap inside each sleeve prevents cracks in a running pose.
hand, fingers = crop(p,(p[:,2]<5)&(p[:,2]>-24)&(np.linalg.norm(p[:,:2],axis=1)<10))
print('Head',head.shape,head.min(0),head.max(0),'hand',hand.shape,hand.min(0),hand.max(0))
np.savez_compressed(OUT/'anatomy.npz',head=head,skull=skull,hand=hand,fingers=fingers)
