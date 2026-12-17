"""Geometry local to the flight director. Units are radii except for the unit ribbon."""
from math import pi, cos, sin
from pathlib import Path
with (Path(__file__).resolve().parents[1]/'Art'/'Effects.txt').open('w') as stream:
 def put(*x): print(*x, file=stream)
 def tri(a,b,c,tone=255,z=0): put(*a,*b,*c,tone,tone,tone,z)
 def pt(r,v,h=0):return (round(r*cos(v*2*pi),6),round(r*sin(v*2*pi),6),h)
 def strip(r,t,s,e,tone=255,a=0,b=0):
    x,y=pt(r,s,a),pt(r,e,a)
    m,n=pt(t,s,b),pt(t,e,b)
    tri(x,m,n,tone)
    if r: tri(x,n,y,tone)
 for name,r,count,ratio in [('Ring',.95,48,1),('Arc',.96,24,.62),('Disc',0,32,1),('Edge',.994,192,1),('Seal',.985,96,.75)]:
    put('mesh fx'+name)
    for i in range(count):
        strip(r,1,i/count,(i+ratio)/count)
 put('mesh fxBolt')
 for i in range(6):
    strip(0,1,i/6,(i+1)/6,255 if i%2 else 211,1,0)
    strip(0,1,i/6,(i+1)/6,160,-1,0)
 put('mesh fxRay')
 tri((-.5,-.5,0),(.5,-.5,0),(.5,.5,0))
 tri((-.5,-.5,0),(.5,.5,0),(-.5,.5,0))
 put('mesh fxHaze')
 for i in range(40):
    for j in range(42):
        strip(i/40,(i+1)/40,j/42,(j+1)/42,int(255-135*(i/40)**.84))
 put('mesh fxNeedle')
 for k in (-1,1):
    tri((-1,0,0),(.25,k,0),(1,0,0),255 if k>0 else 200)
