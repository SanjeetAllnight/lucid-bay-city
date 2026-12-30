"""Generate the grain texture, weather, footsteps and instrument sounds."""
from pathlib import Path
import wave

import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1]
dest = root / 'game'

rng = np.random.default_rng(7536)
def noise(scale):
    data = rng.uniform(0,1,(scale,scale))
    x = np.arange(1024) * scale / 1024
    i = x.astype(int)
    t = x-i
    t = t*t*(3-2*t)
    interp = data[:,i]*(1-t)+data[:,(i+1)%scale]*t
    return (interp[i,:].T*(1-t)+interp[(i+1)%scale,:].T*t).T

base = sum(noise(2**i) * .63**i for i in range(3,11))
base = (base-base.min())/(base.max()-base.min())
Image.fromarray(np.uint8(np.dstack([base,noise(128),noise(1024)])*255)).save(dest/'grain.png')

rate = 24000
def band(n,lo,hi):
    freq = np.fft.rfftfreq(n,1/rate)
    a = np.exp(-(freq/hi)**2)*(1-np.exp(-(freq/lo)**2))
    vals = np.fft.irfft(np.fft.rfft(rng.normal(size=n))*a,n=n)
    return vals/vals.std()
def save(name,data):
    with wave.open(str(dest/(name+'.wav')),'w') as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(rate)
        wav.writeframes((32767*np.clip(data,-1,1)).astype('<i2').tobytes())

n=rate*12
t=np.arange(n)/rate
wind=band(n,45,220)*.13+band(n,120,1700)*.024
save('wind',wind*(.62+.17*np.sin(t*np.pi/3)+.16*np.sin(t*np.pi/2)))
rain=band(n,1200,7800)*.045+band(n,380,1500)*.05
for at in rng.integers(0,n-1200,size=1400):
    pitch=rng.uniform(600,4900)
    x=t[:1200]
    rain[at:at+1200]+=(rng.normal(size=1200)*.5+np.sin(pitch*x*6.28*(1+x*6)))*np.exp(-x*135)*rng.uniform(.01,.16)
save('rain',rain)
for i,wet in enumerate((False,True)):
    x=t[:9000]
    env=(1-np.exp(-x*170))*(np.exp(-x*21)+.5*np.exp(-abs(x-.094)*48))
    sound=band(len(x),38,180)*.52+band(len(x),600,4800)*(.28 if wet else .13)
    if wet:
        sound+=band(len(x),280,920)*.42*np.sin(x*57)
    save('step'+str(i),sound*env)
x=t[:5000]
save('scan',.3*np.sin(2*np.pi*x*880)*np.exp(-x*21)+.23*np.sin(2*np.pi*x*1320)*np.exp(-abs(x-.09)*34))
save('shift',.3*band(len(x),80,800)*np.sin(np.pi*x/x[-1])**2)
