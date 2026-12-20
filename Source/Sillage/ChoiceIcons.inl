// The same centre is used on the offer, in the book and when the talent
// starts an art at rank I. None of these motifs contribute draft weights.
#include "ChoiceMarks.inl"
static_assert(UE_ARRAY_COUNT(CommonMarks)==flight::NPerks);
static_assert(UE_ARRAY_COUNT(ArtMarks[0])==flight::ClassCards);
static_assert(UE_ARRAY_COUNT(ReserveMarks)+flight::ArtEnd==flight::CardCount);
static_assert(UE_ARRAY_COUNT(MasteryMarks)==flight::NMeta);

static int cardMark(int hero,int id){
    if(id<0||id>=flight::CardCount)return GlyphSeal;
    if(id<flight::NPerks)return CommonMarks[id];
    if(id<flight::ArtEnd)return ArtMarks[hero][id-flight::NPerks];
    return ReserveMarks[id-flight::ArtEnd];
}
int offeredMark(int id)const{
    if(r.gift==flight::Attunement){
        if(id>=1&&id<=int(UE_ARRAY_COUNT(PassiveMarks)))return PassiveMarks[id-1];
        return GlyphSeal;
    }
    if(id>=0&&id<4){
        if(r.gift==flight::Calling)return CallingMarks[r.pilot][id];
        if(r.gift==flight::Evolution)return PathMarks[r.pilot][id];
    }
    if(r.gift!=flight::Normal)return GlyphSeal;
    if(!flight::overdrive(r))return cardMark(r.pilot,id);
    return id>=0&&id<int(UE_ARRAY_COUNT(OathMarks))-1?OathMarks[1+id]:GlyphSeal;
}
static int talentMark(int hero,int book,int id){
    if(!book)return id<12?OriginMarks[hero][id]:ArtMarks[hero][flight::seedArt(id)];
    using namespace flight::SchoolRule;
    switch(flight::lesson(hero,flight::catalyst(id%3,book),id/3)){
    case Plating:case ShieldPulse:case LastStand:return Guard;
    case Ash:case Scales:case Stoke:return Flame;
    case Hunt:case Scourge:case Pursuit:return Brand;
    case Tide:case Snowdrift:return Frost;
    case Toll:case Backdraft:case Pendulum:return Recovery;
    case FleetFoot:return Roll;
    case Mercy:return Life;
    case Hunger:return HasteSign;
    case Reveille:return LegionSign;
    case Static:return StormBolt;
    case Grasp:return GlyphPull;
    case Recoil:return GlyphPush;
    default:return GlyphSeal;
    }
}

// A twelve-unit drawing box keeps a readable margin in the small tree slots.
void choiceIcon(int sign,int hero,float x,float y,float radius,Color co){
    const float z=radius/12.f;
    if(sign==WeaponSign){weapon(x,y,radius,hero,co);return;}
    if(sign>0&&sign!=Precision){runeIcon(sign,x,y,z);return;}
    auto point=[&](float a,float b){return XY(x+z*a,y+z*b);};
    auto stroke=[&](float a,float b,float c,float d,float t=2.f){
        line(point(a,b),point(c,d),co,z*t);
    };
    auto dart=[&](float a,float b,float c,float d){
        const XY diff=point(c,d)-point(a,b);
        const auto tip=point(c,d),shaft=diff.GetSafeNormal()*z;
        const XY wing(-shaft.Y,shaft.X);
        line(point(a,b),tip-shaft*3,co,z*1.7f);
        tri(tip,tip-shaft*6+wing*3,tip-shaft*6-wing*3,co);
    };
    switch(sign){
    case Precision:
        ring(x,y,z*8,co,16,0,1.6f*z);
        for(float side:{-1.f,1.f}){stroke(0,side*5,0,side*12);stroke(side*5,0,side*12,0);}
        diamond(x,y,2*z,co);break;
    case GlyphFan:
        for(int a:{-1,0,1})dart(a,10,a*11,a?-6:-12);
        break;
    case GlyphVolley:
        for(int i=0;i<6;++i){
            const float a=i*UE_PI/3;
            dart(3*FMath::Sin(a),3*FMath::Cos(a),12*FMath::Sin(a),12*FMath::Cos(a));
        }
        break;
    case GlyphRear:dart(3,10,3,-12);dart(-4,-10,-4,12);break;
    case GlyphPierce:dart(-10,10,11,-11);stroke(-8,-8,8,8);break;
    case GlyphBounce:
        stroke(-11,-6,-5,7);stroke(-5,7,2,-6);dart(2,-6,11,6);
        diamond(x-5*z,y+7*z,3*z,co);break;
    case GlyphHoming:
        stroke(-11,8,-11,0);stroke(-11,0,-6,-5);dart(-6,-5,5,-5);
        diamond(x+9*z,y-5*z,3*z,co);break;
    case GlyphSpeed:
        stroke(-11,0,10,0,2.5f);stroke(-9,-5,1,-5);stroke(-9,5,1,5);
        tri(point(3,-8),point(11,0),point(3,8),co);break;
    case GlyphWide:dart(-9,-4,12,-4);stroke(-9,4,8,4,6);break;
    case GlyphPull:case GlyphPush:
        for(int side:{-1,1}){
            if(sign==GlyphPull)dart(side*12,0,side*2,0);
            else dart(side*2,0,side*12,0);
        }
        stroke(0,-8,0,8,1.6f);break;
    case GlyphRange:
        stroke(-10,-8,-10,8);stroke(10,-8,10,8);dart(-6,0,8,0);break;
    case GlyphRadius:
        ring(x,y,z*6,co,12,0,1.5f*z);
        for(int side:{-1,1})dart(side*3,-side*3,side*10,-side*10);
        break;
    case GlyphReflect:
        stroke(-10,-7,0,7);dart(0,7,10,-9);stroke(-9,10,9,10,2.5f);break;
    case GlyphSweep:
        stroke(-6,9,-8,5);
        for(int i=0;i<10;++i){
            const auto a=i*.3f+.2f,b=a+.3f;
            stroke(-9*FMath::Cos(a),-9*FMath::Sin(a),-9*FMath::Cos(b),-9*FMath::Sin(b),1+i*.25f);
        }
        tri(point(4,0),point(11,-2),point(9,7),co);break;
    case GlyphBlast:
        star(x,y,10*z,co);ring(x,y,6*z,co,8,0,1.6f*z);
        for(int a:{-1,1})for(int b:{-1,1})stroke(7*a,7*b,10*a,10*b);
        break;
    case GlyphFinish:
        tri(point(0,9),point(-5,-4),point(5,-4),co);
        stroke(-9,-6,9,-6);stroke(0,-11,0,-5);stroke(-6,10,6,10);break;
    case GlyphOrbs:
        for(int side:{-1,1})ring(x+side*5*z,y-side*3*z,5*z,co,12,0,z*2);
        break;
    case GlyphHourglass:
        stroke(-8,-10,8,-10);stroke(-8,10,8,10);
        stroke(-7,-10,7,10);stroke(-7,10,7,-10);diamond(x,y+7*z,3*z,co);break;
    case GlyphBook:
        for(int side:{-1,1}){
            stroke(0,-6,side*10,-9);stroke(side*10,-9,side*10,6);
            stroke(0,9,side*10,6);stroke(0,-6,0,9,1.f);
        }
        break;
    case GlyphCoins:
        for(int i=0;i<3;++i)ring(x,y+(5-5*i)*z,6*z,co,16,0,1.6f*z);
        break;
    case GlyphTrap:
        for(int a:{-1,1})for(int b:{-1,1}){
            stroke(a*10,b*10,0,b*6,2.5f);
            tri(point(a*4,b*8),point(a*8,b*9),point(a*6,b*2),co);
        }
        break;
    case GlyphRevive:
        runeIcon(Life,x,y,.6f*z);ring(x,y,11*z,co,16,0,z*1.6f);break;
    case GlyphElements:
        runeIcon(Flame,x-6*z,y+2*z,.6f*z);runeIcon(Frost,x+5*z,y-2*z,.62f*z);break;
    default:crest(x,y,radius,co);break;
    }
}
void choiceSeal(float x,float y,float radius,int sign,int hero,Color co){
    ring(x,y,radius,opacity(co,.69f),32);
    ring(x,y,radius*.88f,opacity(co,.32f),16);
    for(int side:{-1,1})diamond(x+side*radius,y,.11f*radius,co);
    choiceIcon(sign,hero,x,y,.62f*radius,co);
}
