"""Melee, bow and terrain transients. Rendered separately so the score is stable."""
import numpy as np
from pathlib import Path
sr=32000
rng=np.random.default_rng(81)
out=Path(__file__).resolve().parents[1]/'Content'/'Score'
for idx,d in enumerate([.16,.44,.33,.32,2.42]):
    t=np.arange(round(sr*d))/sr
    v=rng.normal(0,1,len(t))
    def wind(w):return np.convolve(v,np.hanning(w),mode='same')/w**.5
    def tone(f):return np.sin(2*np.pi*f*t)
    if idx==0: # boot, gritty heel
        a=wind(89)*np.exp(-25*t)*1.8+.38*wind(10)*np.exp(-34*t)+.56*tone(78)*np.exp(-27*t)
    if idx==1: # blade meeting mail
        a=wind(6)*np.exp(-42*t)+.31*wind(96)*np.exp(-32*t)
        for j,f in enumerate([870,1876,2502,3331,4812]):
            a+=np.exp(-(8+j*3)*t)*tone(f)*.23
    if idx==2: # cutting air
        a=wind(43)*np.exp(-((t-.083)*22)**2)+.31*wind(14)*np.exp(-((t-.103)*21)**2)
        a+=.14*tone(372-286*t)*np.exp(-((t-.096)*18)**2)
    if idx==3: # bowstring
        a=.42*wind(8)*np.exp(-34*t)+tone(293+74*np.exp(-52*t))*np.exp(-17*t)+wind(40)*np.exp(-((t-.09)*19)**2)*.46
    if idx==4: # warning horns
        a=0
        for f in (73.42,110.,146.83):
            w=2*np.pi*f*(t-.023*(1-np.exp(-9*t)))
            a+=(np.sin(w)+.55*np.sin(2*w)+.31*np.sin(3.004*w)+.2*np.sin(4*w))*np.minimum(1,t*6)*np.exp(-.89*t)
    a=a*np.minimum(t*950,1)*np.minimum((d-t)*14,1)
    x=np.stack((a,.94*a+.06*np.roll(a,7)),axis=1)
    x=np.tanh(x/np.max(abs(x))*1.33)
    (x*26500).astype('<i2').tofile(out/('s%d.pcm'%(20+idx)))
