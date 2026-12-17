"""Historical strata for the four subsequent regions, drawn over Court."""
def layer(i): return -.006+.00012*(i%22)
def path(a,b,width,c,z):
    dx,dy=b[0]-a[0],b[1]-a[1]
    scale=width/(sqrt(dx*dx+dy*dy) or .01)
    u,v=-dy*scale,dx*scale
    quad((a[0]-u,a[1]-v,z),(b[0]-u,b[1]-v,z),(b[0]+u,b[1]+v,z),(a[0]+u,a[1]+v,z),c)
mesh('Bastion')
for i in range(-12,12):
    for j in range(-12,12):
        x,y=i*1.71,j*1.71
        if (x+.85)**2+(y+.85)**2>19.6**2:continue
        if not (-2<=i<2 or -2<=j<2):continue
        k=pick([0x5c5352,0x494648,0x474548,0x555659])
        quad((x+.03,y+.03,-.007),(x+1.68,y+.03,-.007),(x+1.68,y+1.68,-.007),(x+.03,y+1.68,-.007),k)
        if i in [-2,1] or j in [-2,1]:
            cap(ring(x+.85,y+.85,-.006,.52,.52,4), (x+.85,y+.85,-.004),0x786449)
for j in range(530):
    a=j*2.4
    x,y,z=at(U(5,19.8),a,layer(j))
    r=U(.03,.18)
    tri((x-r,y,z),(x+.19,y+r,z),(x,y-r,z),pick([0x836226,0x884a2a,0x9d6233]))
mesh('Crypt')
for j in range(7):
    x,y,z=at(11.7 if j else 0,j*tau/6,layer(j))
    r=4.45 if j else 6.7
    for k in range(2):
        d=k*.47
        band(ring(x,y,z,r-d,r-d,8,.39),ring(x,y,z,r-d-.092,r-d-.092,8,.39),0xb598ca)
    for i in range(8):
        a=(i+.5)*tau/8
        tip=(x+cos(a)*r*.34,y+sin(a)*r*.34,z)
        tri(tip,(x+cos(a-.14)*r*.78,y+sin(a-.14)*r*.78,z),(x+cos(a+.14)*r*.78,y+sin(a+.14)*r*.78,z),0x484362)
        path((x+cos(a)*r*.54,y+sin(a)*r*.54),(x+cos(a)*r*.82,y+sin(a)*r*.82),.033,0xae98ca,z+.001)
mesh('Winter')
for i in range(195):
    a=i*2.4
    x,y,z=at(20*sqrt(U(.01,1)),a,layer(i))
    s=U(.3,2.75)
    pts=ring(x,y,z,s,s*.54,9,.06,.33)
    cap(pts,(x,y,z+.0001),pick([0x889faf,0x6d889c,0x90a8b0]),0,1,.055)
for i in range(37):
    a=i*2.4
    x,y,z=at(20*sqrt(U(.01,1)),a,layer(i)+.003)
    for j in range(5):
        b=a+U(-.48,.48)
        u,v=x+cos(b)*.62,y+sin(b)*.62
        path((x,y),(u,v),.023,0x445677,z)
        x,y=u,v
mesh('Rift')
for j in range(20):
    a=tau*j/20
    r=U(2,15)
    x,y,z=at(r,a,layer(j))
    for t in range(23):
        b=a+U(-1.2,1.2)
        u,v=x+cos(b)*1.1,y+sin(b)*1.1
        if u*u+v*v>411:break
        path((x,y),(u,v),U(.09,.28),0x322838,z)
        path((x,y),(u,v),U(.025,.083),pick([0xac452a,0xdf662d,0x8e3526]),z+.003)
        if t%3==0:tri((u,v,z),(x,y,z),(x+sin(b),y-cos(b),z),0x46323d)
        x,y=u,v
