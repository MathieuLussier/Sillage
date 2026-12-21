// The host freezes all offsets at the start of an attack. The animation,
// camera and local prediction cannot move a hit or pull a late guest in.
#include "ChapterScore.inl"
#include "ChapterTells.inl"
namespace chapter_play {
constexpr int LocalFirst=110;
static int territory(const Run& r){
    const int code=r.campaign.place();
    return chapterActive(code)&&province(r.act)==code?code:-1;
}
static int chief(const Run& r){
    const int code=r.campaign.ruler();
    return code>0&&chapterActive(code)&&r.act.active?code:-1;
}
static int nearby(const Run& r,V focus,float reach,V* marks){
    int used=0;
    for(int seat=0;seat<(group?4:1);++seat){
        if(group&&!(group->connected&(1<<seat)))continue;
        const Run& guest=group&&seat!=group->current?group->heroes[seat]:r;
        if(guest.dead||len2(guest.p-focus)>sq(reach))continue;
        bool separate=true;
        for(int j=0;j<used;++j)if(len2(marks[j]-guest.p)<sq(4.8f))separate=false;
        if(separate)marks[used++]=guest.p;
    }
    return used;
}
// The arena is not assumed to be the king's. In a split group only a
// participant inside this clearing, dungeon or event can receive a mark.
static float perform(Run& r,int score,V origin,V target,V axis,V focus,float reach,int source,int role){
    if(score<0||score>=LocalFirst+8*ChapterEntries)return 0;
    const auto& phrase=ChapterScore[score];
    V marks[4]{};
    int used=-1,required=0;
    for(int n=0;n<phrase.count;++n){
        const auto& shape=ChapterParts[phrase.first+n];
        if(shape.origin==3&&used<0)used=nearby(r,focus,reach,marks);
        required+=shape.origin==3?used:1;
    }
    // Either publish the entire threat or skip this beat. Never publish a
    // direction with half of its edges missing when the queue reaches its cap.
    if(!required||required>MaxZones-r.nZones)return 0;
    const V ahead=normal(axis),left=side(ahead);
    auto frame=[&](V offset){return ahead*offset.x+left*offset.y;};
    for(int n=0;n<phrase.count;++n){
        const auto& shape=ChapterParts[phrase.first+n];
        for(int j=0;j<(shape.origin==3?used:1);++j){
            const V pivot=shape.origin==0?target:shape.origin==1?origin:shape.origin==2?focus:
                shape.origin==3?marks[j]:(origin+target)*.5f;
            const V finish=shape.kind==Beam?pivot+frame(shape.to):V{};
            zone(r,shape.kind,pivot+frame(shape.from),shape.radius,shape.seconds,source,finish,
                role==1&&ordinaryMonster(0,source));
            r.zones[r.nZones-1].arcRole=unsigned(role);
        }
    }
    return phrase.recovery;
}
static bool strike(Run& r,Enemy& actor,int special=-1){
    const int king=actor.type==20?chief(r):-1;
    const int local=actor.arcRole?territory(r):-1;
    if(king<0&&local<0)return false;
    const bool major=king>=0,mini=actor.arcRole==2;
    const int ordinal=higher(0,actor.action-1);
    const int move=special>=0?special:major?ordinal%4+4*actor.phase:ordinal%2+(mini?2*actor.phase:0);
    const int code=major?(king-1)*10+move:LocalFirst+8*local+(mini?2:0)+move;
    const V centre=major?land(r.act).sites[4].p:mini?land(r.act).sites[5].p:actor.p;
    const int baseZone=r.nZones;
    const float cooldown=perform(r,code,actor.p,r.p,normal(r.p-actor.p,actor.dir),centre,
        major?22.f:16.f,actor.type,actor.arcRole);
    if(cooldown>0){
        gestureMark(r,baseZone,move%4,actor.arcRole?unsigned(actor.uid)&1023u:0u);
        actor.clock=cooldown;
    }else actor.clock=.43f;
    return true;
}
static float mechanism(Run& r,bool outside,V origin,V axis){
    const int local=territory(r);
    if(local<0)return 0;
    V marks[4]{};
    const float reach=outside?12.f:11.f;
    const int used=nearby(r,origin,reach,marks);
    if(!used)return 0;
    int closest=0;
    for(int j=1;j<used;++j)
        if(len2(marks[j]-origin)<len2(marks[closest]-origin))closest=j;
    // The terrain uses the local beast's material without an actor gesture.
    return perform(r,LocalFirst+8*local+(outside?7:6),origin,marks[closest],
        axis,origin,reach,outside?18:11,3);
}
// Both the aim solver and the real step call this exact steering function.
// Feet settle after a long fourth beat so that the opening is actionable.
static V stride(const Enemy& actor,V pursuit,V flank,float distance2,int code){
    const float sign=actor.action%2?-1.f:1.f;
    const bool late=actor.phase>0;
    auto circle=[&](float gap,float speed){
        return pursuit*(distance2>sq(gap+1.f)?2.42f:distance2<sq(gap-1.f)?-1.72f:0.f)+flank*speed;
    };
    if(actor.arcRole){
        const bool minor=actor.arcRole==1;
        if(actor.clock<(minor?.31f:.51f))return {};
        const float reach=minor?3.1f:4.6f;
        const float pace=minor?2.81f:2.2f;
        switch(code){
        case 0:case 6:case 10:return pursuit*pace+flank*(sign*(code==0?.72f:code==6?1.26f:.18f));
        case 1:case 5:case 8:return circle(reach+2.41f,(code==5?.94f:1.65f)*sign);
        case 2:case 4:case 7:return circle(reach,code==7?-.98f:code==4?.61f:2.25f);
        default:return distance2<sq(reach+1.f)?circle(reach,.84f*sign):pursuit*pace+flank*(1.82f*sign);
        }
    }
    if(actor.clock<.47f||(actor.action&&actor.action%4==0&&actor.clock<1.27f))return {};
    switch(code){
    case 1:return circle(late?5.35f:8.4f,sign*(late?3.1f:2.27f));
    case 2:return distance2>sq(5.4f)?pursuit*(late?3.55f:2.68f):circle(3.61f,1.42f);
    case 3:return actor.action%4==2?flank*(late?-2.82f:2.15f):circle(5.f,.32f);
    case 4:return actor.action%2?V{}:pursuit*(late?3.77f:2.81f);
    case 5:return circle(8.42f,late?sign*2.14f:-1.74f);
    case 6:return circle(actor.action%2?9.8f:5.2f,late?3.5f:2.12f);
    case 7:return distance2>sq(4.11f)?pursuit*(late?2.62f:2.08f):V{};
    case 8:return circle(late?6.32f:8.24f,actor.action%3?2.32f:-3.46f);
    case 9:return actor.action%4==1?circle(7.f,2.64f*sign):pursuit*(late?2.89f:2.45f);
    case 10:return circle(5.f+1.45f*(actor.action%3),late?-1.3f:1.3f);
    case 11:return circle(actor.action%2?4.5f:9.72f,sign*(late?3.1f:1.74f));
    default:return {};
    }
}
} // namespace chapter_play
