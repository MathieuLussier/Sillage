"""Paint the shared 512 px pastel and metal glaze, never bake a hero colour.
Run with desktop Python. Brush paths are in the unwrapped surface square.
Working file is sRGB. The cook receives the same pixels in linear BGRA.
"""
from pathlib import Path
import math
from PIL import Image, ImageDraw
import numpy as np

art=Path(__file__).resolve().parent
# Broad dry-brush strokes. Preserve the resting colour over the middle of
# the surface, shade the fold and catch the ridge without outlining UV seams.
strokes=[
    ([(58,403),(148,454),(227,441),(375,401),(463,290)],49,-10),
    ([(35,255),(84,128),(177,109),(312,48)],37,7),
    ([(73,239),(122,162),(209,110),(300,103),(434,67)],19,10),
    ([(131,409),(223,416),(344,383),(448,332)],23,-9),
    ([(143,77),(312,51),(431,53)],6,13),
    ([(45,342),(64,223),(137,144)],8,11),
    ([(228,287),(311,257),(379,173)],45,-4),
    ([(96,309),(128,291),(190,228)],13,6),
    ([(245,405),(312,398),(407,358)],6,13),
    ([(342,157),(350,147),(398,127)],5,14),
    ([(96,321),(154,278),(199,221)],3,14),
    ([(374,249),(402,230),(418,204)],3,-12)]
rng=np.random.default_rng(187)
y,x=np.mgrid[0:512,0:512]
paint=np.zeros_like(x,dtype=float)
for path,width,value in strokes:
    # A tapered brush with loosely spaced individual bristles.
    sheet=Image.new('L',(512,512))
    draw=ImageDraw.Draw(sheet)
    for i in range(width*2):
        skew=float(rng.normal())*width*.37
        line=[(a+skew*.62+float(rng.normal()),b+skew+float(rng.normal())) for a,b in path]
        draw.line(line,int(rng.integers(110,256)),width=2)
    paint+=np.asarray(sheet,dtype=float)*value/255
edge=np.sin(np.pi*x/511)*np.sin(np.pi*y/511)
base=188+np.minimum(1,edge*5)*(paint+3*np.cos(np.pi*y/512)+rng.normal(0,.7,(512,512)))
rgb=np.stack([base+np.maximum(0,base-188)*.28,base,base+np.maximum(0,188-base)*.4],axis=-1)
img=np.clip(rgb,155,215).astype('uint8')
Image.fromarray(img).save(art/'MotionPaint.png')
lin=np.round((((img/255)+.055)/1.055)**2.4*255).astype('uint8')
pixels=np.full((512,512,4),255,dtype='uint8')
pixels[:,:,:3]=lin[:,:,::-1]
(art/'MotionPaint.bgra').write_bytes(pixels.tobytes())
