from math import sin,cos,tau

out=[]
def mesh(name):
    out.append('mesh '+name)
def face(c,*p,g=0):
    for k in range(2,len(p)):
        coords=' '.join(f'{a:.4f}' for v in [p[0],p[k-1],p[k]] for a in v)
        out.append(f'{coords} {c>>16} {(c>>8)&255} {c&255} {g}')
def box(x,y,z,a,b,h,c,g=0):
    v=[(x+i*a/2,y+j*b/2,z+k*h) for k in (0,1) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]]
    face(c,*v[4:],g=g)
    face(c,*v[:4][::-1],g=g)
    for i in range(4):
        j=(i+1)%4
        face(c,v[i],v[j],v[j+4],v[i+4],g=g)
def ring(x,y,z,r,n,a=0):
    return [(x+cos(tau*i/n+a)*r,y+sin(tau*i/n+a)*r,z) for i in range(n)]
def drum(x,y,z,r,t,h,c,n=8,g=0,a=0):
    u,v=ring(x,y,z,r,n,a),ring(x,y,z+h,t,n,a)
    if t:face(c,*v,g=g)
    for i in range(n):
        face(c,u[i-1],u[i],v[i],v[i-1],g=g)
def path(x,y,z,r,R,n,c):
    u,v=ring(x,y,z,r,n),ring(x,y,z,R,n)
    for i in range(n):face(c,u[i-1],v[i-1],v[i],u[i])
