"""Generate a seamless rail pass with rolling stock and rail-joint pairs."""
import wave
from pathlib import Path
import numpy as np
rate=24000
t=np.arange(rate*6)/rate
freq=np.fft.rfftfreq(len(t),1/rate)
rng=np.random.default_rng(41)
def band(low,high):
    fft=np.fft.rfft(rng.normal(size=len(t)))
    signal=np.fft.irfft(fft*np.exp(-np.square(freq/high))*(1-np.exp(-np.square(freq/low))))
    return signal/signal.std()
phase=np.mod(t,.75)
hit=np.exp(-phase*22)+.86*np.exp(-np.mod(phase-.13,.75)*27)
hum=np.sin(np.pi*2*365*t+np.sin(2*np.pi*t/3)*4)
out=band(38,180)*.12+band(360,2700)*.035+hum*.032
out+=hit*(band(61,375)*.31+band(1700,4200)*.069)
with wave.open(str(Path(__file__).resolve().parents[1]/"game/train.wav"),"wb") as file:
    file.setparams((1,2,rate,len(t),'NONE',''))
    file.writeframes((np.tanh(out)*30000).astype('<i2').tobytes())
