"""Build the survey time series and a linear depth atlas for the raised road."""
from pathlib import Path
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[2]
history = np.fromfile(root/'game/city.bin','<f4').reshape(2,31,128,128)
dest = root/'unreal/Content/Survey'
dest.mkdir(exist_ok=True)
history.tofile(dest/'depths.bin')
# 0.6 mm per code. Duplicate the last frame for interpolation at 15:00.
assert history[0].min()>=0 and history[0].max()<=.153
assert history[1].min()>=0 and history[1].max()<=.153
frames=np.concatenate([history[0],history[0,-1:]])
atlas=frames.reshape(4,8,128,128).transpose(0,2,1,3).reshape(512,1024)
Image.fromarray(np.rint(atlas/.0006).astype('uint8')).convert('RGB').save(root/'build/ue/BayCity/Storm.png')
# Dual-history atlas for live raised/level comparison: R=raised, G=level, B=0.
frames_lvl=np.concatenate([history[1],history[1,-1:]])
atlas_lvl=frames_lvl.reshape(4,8,128,128).transpose(0,2,1,3).reshape(512,1024)
pair=np.zeros((512,1024,3),dtype='uint8')
pair[:,:,0]=np.rint(atlas/.0006).astype('uint8')
pair[:,:,1]=np.rint(atlas_lvl/.0006).astype('uint8')
Image.fromarray(pair).save(root/'build/ue/BayCity/StormPair.png')

# Soft contact occlusion below the fixed fleet. Rasterize the cars' oriented
# footprints in survey coordinates, at 31.25 cm resolution. Moving vehicles
# must be omitted here once the simulation takes ownership of their transforms.
import json
data=root/'build/ue/BayCity'
shadow=np.zeros((2048,2048),np.uint8)
for name,location,angles in json.loads((data/'scene.json').read_text())['instances']:
    if name not in ('SM_prop_saloon','SM_prop_taxi','SM_prop_pearl','SM_prop_garnet'):
        continue
    east,north=location[1]/100,location[0]/100
    yaw=np.radians(angles[2])
    x,z=round((east+320)*3.2),round((320-north)*3.2)
    patch=np.s_[max(0,z-13):z+13,max(0,x-13):x+13]
    row,col=np.mgrid[patch]
    dx=(col+.5)/3.2-320-east
    dy=320-(row+.5)/3.2-north
    u=abs(dy*np.cos(yaw)+dx*np.sin(yaw))
    v=abs(dx*np.cos(yaw)-dy*np.sin(yaw))
    falloff=np.hypot(np.maximum(u-1.77,0),np.maximum(v-.72,0))
    shadow[patch]=np.maximum(shadow[patch],np.rint(255*np.exp(-3.4*falloff**2)).astype('uint8'))
Image.fromarray(shadow).convert('RGB').save(data/'Contact.png')

# Shelter footprints in UE centimetres. High and low eaves share the same
# underside at 3.716 m. Keep the height relative to each building's grade.
shelters=[]
for (x,y,z),(nx,ny,_),length,width,_ in json.loads((data/'scene.json').read_text())['canopies']:
    a=abs(ny)*width*.5
    b=abs(nx)*width*.5
    shelters.append([x+min(0,nx*length)-a,y+min(0,ny*length)-b,
                     x+max(0,nx*length)+a,y+max(0,ny*length)+b,z+371.6])
# The railway deck is 5.2 m wide, with a 7.775 m soffit.
shelters.append([4840,-42000,5360,42000,777.5])
np.array(shelters,dtype='<f4').tofile(dest/'shelters.bin')
