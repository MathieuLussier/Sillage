void disc(float x,float y,float size,Color tone){
    const int n=size<10?12:size<30?24:32;
    XY edge(x+size,y);
    for(int i=1;i<=n;++i){
        const float phi=i*UE_TWO_PI/n;
        XY next(x+size*FMath::Cos(phi),y+size*FMath::Sin(phi));
        tri({x,y},edge,next,tone);
        edge=next;
    }
}
// Tiny silhouettes in a fixed 46-unit seal. Shape carries the identity even
// when the skill goes grey. No textures, render targets or extra draw pass.
void skillPortrait(float x,float y,int cast,int hero,Color tone,bool lit){
    const Color tint=lit?tone:steel, glint=lit?pearl:fog, edge=lit?gilding:steel;
    const int icon=cast==0?0:hero+(cast==1?1:10);
    disc(x,y,22,ink);
    disc(x,y,20,opacity(tint,lit?.14f:.06f));
    ring(x,y,21,opacity(edge,.79f),24,0,1.3f);
    auto pt=[&](float a,float b){return XY(x+a,y+b);};
    auto cut=[&](float a,float b,float c,float d,float size=2.3f){line(pt(a,b),pt(c,d),tint,size);};
    if(cast==3){
        ring(x,y,11,tint,16,0,1.5f);
        tri(pt(-1,-12),pt(4,-12),pt(2,7),glint,tint,tint);
        cut(-5,8,7,8,2.1f);
        cut(7,-6,12,-1,1.5f);
        cut(12,-1,7,4,1.5f);
        return;
    }
    for(float d:{-1.f,1.f})diamond(x,y+d*21,2.7f,edge);
    auto ray=[&](float a,float b,float c,float d){
        const XY from=pt(a,b),to=pt(c,d),dir=(to-from).GetSafeNormal(),side(-dir.Y,dir.X);
        line(from,to-dir*4,tint,2);
        tri(to,to-dir*8+side*3.7,to-dir*6-side*2,glint,tint,tint);
    };
    auto bone=[&](float k){
        cut(-10*k,10,10*k,-10,4);
        for(float j:{-1.f,1.f})for(float h:{0.f,1.f})disc(x+j*k*(9+3*h),y-j*(12-3*h),2.45f,glint);
    };
    switch(icon){
    case 0:
        for(float a:{-8.f,1.f}){
            tri(pt(a-2,-12),pt(a+10,0),pt(a+3,0),glint,tint,tint);
            tri(pt(a-2,12),pt(a+10,0),pt(a+3,0),tint);
        }
        cut(-16,0,-9,0,1.6f);break;
    case 1:
        ring(x,y,12,tint,16,0,1.6f);
        for(float d:{-1.f,1.f}){
            tri(pt(12*d,6*d),pt(15*d,-4*d),pt(7*d,-1*d),tint);
            cut(-9*d,10,9*d,-10);
        }
        star(x,y,6,glint);break;
    case 2:
        tri(pt(-14,10),pt(-6,-10),pt(-2,8),tint);
        tri(pt(0,12),pt(4,-14),pt(14,7),tint);
        tri(pt(5,4),pt(4,-14),pt(14,7),glint);break;
    case 3:for(float d:{-8.f,0.f,8.f})ray(d+4,-13+FMath::Abs(d)*.5f,d-4,13-FMath::Abs(d)*.5f);break;
    case 4:
        ring(x-6,y+5,8,tint,10,0,2);ring(x+6,y-5,8,glint,10,0,2);
        star(x+7,y-5,7,glint);break;
    case 5:
        disc(x,y,6,edge);star(x,y,15,tint);
        for(float d:{-1.f,1.f})for(float a:{-1.f,1.f})diamond(x+8*d,y+8*a,3,glint);
        break;
    case 6:
        for(float d:{-1.f,1.f}){
            cut(10*d,12,-9*d,-10,3);
            quad(pt(-6*d,-12),pt(-11*d,-8),pt(-15*d,-1),pt(-8*d,-3),glint);
        }break;
    case 7:
        for(int i=0;i<6;++i){
            XY dir(FMath::Cos(i*PI/3),FMath::Sin(i*PI/3)),n(-dir.Y,dir.X),c(x,y);
            line(c,c+dir*15,tint,2);
            for(float d:{-1.f,1.f})line(c+dir*8,c+dir*11+n*d*4,glint,1.6f);
        }
        diamond(x,y,4,glint);break;
    case 8:
        disc(x,y,14,tint);disc(x+4,y-4,12,ink);star(x+6,y-4,9,glint);
        cut(-7,12,12,-7);break;
    case 9:
        for(float d:{-1.f,1.f})diamond(x+13*d,y,3,edge);
        disc(x,y-3,10,tint);box(x-6,y,12,10,tint);
        for(float d:{-1.f,1.f}){disc(x+4*d,y-3,3,ink);box(x+2*d-1,y+6,2,5,ink);}
        diamond(x,y+2,2,ink);break;
    case 10:crest(x,y,14,tint);star(x,y-2,8,glint);break;
    case 11:
        for(float d:{-1.f,1.f}){ray(16*d,0,3*d,0);cut(9*d,9,9*d,12);cut(9*d,-9,9*d,-12);}
        diamond(x,y,4,glint);break;
    case 12:for(float d:{-1.f,0.f,1.f})ray(0,12,d*13,-14+FMath::Abs(d)*7);break;
    case 13:
        tri(pt(6,-16),pt(-10,3),pt(2,0),glint);
        tri(pt(-5,16),pt(10,-4),pt(-3,0),tint);break;
    case 14:
        for(float d:{-1.f,1.f}){cut(3*d,7,14*d,-7,4);cut(9*d,-2,14*d,1);}
        star(x,y-6,9,glint);diamond(x,y+10,4,glint);break;
    case 15:tri(pt(0,-15),pt(-8,3),pt(8,3),tint);disc(x,y+4,8,tint);star(x+3,y+3,5,glint);break;
    case 16:
        for(float d:{-1.f,1.f})tri(pt(2*d,0),pt(10*d,11),pt(13*d,-7),tint);
        tri(pt(-5,-10),pt(0,-2),pt(5,-14),glint);diamond(x,y+9,4,glint);break;
    case 17:
        ring(x,y,11,tint,12,0,2);
        for(float d:{-1.f,1.f})cut(-10*d,-10,10*d,10,3);
        diamond(x,y,4,glint);break;
    case 18:bone(-1);bone(1);diamond(x,y,4,edge);break;
    }
}
