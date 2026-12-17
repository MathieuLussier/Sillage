"""Five stereo gestures for the active abilities. Regenerate with Python and NumPy."""
from pathlib import Path
import numpy as np

out=Path(__file__).resolve().parents[1]/'Content'/'Score'
sr=32000
rng=np.random.default_rng(525)
for hero,duration in enumerate((1.56,1.34,2.16,1.21,3.34)):
    t=np.arange(round(sr*duration))/sr
    stereo=np.zeros((len(t),2))
    def add(sound,pan=0.):
        stereo[:,0]+=sound*np.sqrt(1-pan)
        stereo[:,1]+=sound*np.sqrt(1+pan)
    def sin(cycles):
        return np.sin(2*np.pi*cycles)
    def air(width):
        return np.convolve(rng.normal(size=len(t)),np.hanning(width),mode="same")/np.sqrt(width)
    def pulse(at,attack,rate):
        u=np.maximum(0,t-at)
        return np.minimum(u/attack,1)*np.exp(-rate*u)
    if hero==0:
        for j in range(4):
            u=t-j*.35
            add(air(32)*np.exp(-((u-.085)*19)**2),(-1)**j*.55)
            add((.33*sin(u*811)+.19*sin(u*2262)+.34*air(5))*pulse(j*.35+.06,.002,9))
    elif hero==1:
        for j in range(6):
            u=t-j*8/60
            w=.6 if j<5 else 1.5
            add(w*(.6*air(86)+air(12)*.32+sin(58*u-.9*np.exp(-43*np.maximum(u,0))))*pulse(j*8/60,.005,9),rng.uniform(-.2,.2))
    elif hero==2:
        for j in range(5):
            for k in range(3):
                at=.4*j+.038*k
                u=t-at
                add((.19*sin((830-436*u)*u)+.51*air(17))*pulse(at,.053,14),.54*(k-1))
                add((air(8)+.7*sin(142*u))*pulse(at+.089,.003,38),.35*(1-k))
    elif hero==3:
        add(air(67)*np.exp(-((t-.134)*13)**2))
        for k,f in enumerate((293.66,440,587.33,880,1174.65)):
            add(sin(f*t+.8*np.exp(-14*t))*pulse(k*.035,.012,4),.32*(k-2))
    else:
        for k,f in enumerate((146.83,220,293.66,369.99,440,587.33)):
            add((sin(t*f)+.29*sin(2.007*f*t))*pulse(k*.074,.083,1.18),(-1)**k*.28)
            add(.28*sin(f*4*t)*pulse(k*.074,.003,4),(-1)**k*.53)
    stereo*=np.minimum(1,(duration-t)*10)[:,None]
    stereo=np.tanh(stereo/np.max(abs(stereo))*1.62)
    (stereo*26300).astype('<i2').tofile(out/f's{25+hero}.pcm')
