"""Reproduce the game icon and splash from geometric heraldry and the bundled type."""
from pathlib import Path
from math import pi,sin,cos
from PIL import Image, ImageDraw, ImageFont
import numpy as np
root=Path(__file__).resolve().parents[1]
ico=root/'Build'/'Windows'
ico.mkdir(parents=True,exist_ok=True)
splash=root/'Content'/'Splash'
splash.mkdir(parents=True,exist_ok=True)

def crest(size):
    tile=Image.new('RGBA',(size,size))
    d=ImageDraw.Draw(tile)
    def p(c,*pts):
        d.polygon([(round(x/256*size),round(y/256*size)) for x,y in pts],fill=c)
    for radius,color in [(1,'#201b26'),(.973,'#fac871'),(.91,'#091626'),(.85,'#946534'),(.83,'#132d40')]:
        p(color,*[(128+radius*x,128+radius*y) for x,y in [(0,-126),(108,-75),(95,28),(68,75),(0,126),(-68,75),(-95,28),(-108,-75)]])
    for sign in [-1,1]:
        for i in range(3):
            x=128+sign*(85-i*9)
            p('#d99338' if sign>0 else '#ffdd92',(x,91+28*i),(x-sign*8,119+28*i),(128+sign*14,148+18*i),(128+sign*15,124+20*i))
    p('#ffdf98',(128,21),(147,53),(140,121),(116,121),(109,53))
    p('#fff7e6',(128,30),(128,116),(120,112),(116,55))
    p('#75beba',(128,30),(128,116),(136,112),(140,55))
    p('#bc8739',(116,109),(140,109),(135,178),(121,178))
    p('#ffcc6a',(69,80),(128,109),(187,80),(177,105),(128,134),(79,105))
    p('#fff1bf',(69,80),(128,109),(187,80),(175,94),(128,117),(82,94))
    p('#112531',(128,101),(142,117),(128,134),(114,117))
    p('#78ffe0',(128,109),(135,117),(128,126),(121,117))
    p('#ffdc80',(128,168),(144,186),(128,211),(112,186))
    return tile
badge=crest(1024)
badge.save(ico/'Application.ico',sizes=[(k,k) for k in [16,24,32,40,48,64,128,256]])
y,x=np.mgrid[-1:1:768j,-1:1:1536j]
gradient=np.exp(-3*(x*x+y*y*.5))[:,:,None]
img=Image.fromarray((np.array([6,12,23])+gradient*np.array([16,31,38])).astype('uint8'))
draw=ImageDraw.Draw(img)
for edge,c in [(35,'#77553b'),(45,'#c99c5b')]:
    draw.rectangle((edge,edge,1535-edge,767-edge),outline=c,width=2)
for i in range(64):
    a=i*pi/32
    x,y=cos(a),sin(a)
    h=188 if i%8==0 else 176
    draw.line((768+163*x,247+163*y,768+h*x,247+h*y),fill='#987148',width=2)
stamp=badge.resize((319,319),Image.Resampling.LANCZOS)
img.paste(stamp,(609,87),stamp)
# Windows draws the splash before the game can read a language preference.
# The localized subtitle appears on the main menu.
draw.text((768,545),'SILLAGE',anchor='mm',fill='#fff6dd',
          font=ImageFont.truetype(str(root/'Content'/'Type'/'Cinzel.ttf'),166))
draw.line((525,646,989,646),fill='#c99c5b',width=2)
for x in (525,768,989):
    h=11 if x==768 else 5
    draw.polygon([(x-h,646),(x,646-h),(x+h,646),(x,646+h)],fill='#efc67a')
img.resize((768,384),Image.Resampling.LANCZOS).save(splash/'Splash.bmp')
