#include "ChapterDrill.h"
namespace chapter_scene {
using namespace flight;

void Exercise::simulate(Run& h,bool dash) const {
    // The casting foe cannot start another phrase. Keep the ordinary
    // collision order of step() without wave, loot or campaign resolution.
    h.nFx=0;
    if(++h.tick==60){h.tick=0;++h.seconds;}
    Input command{};
    if(dash){command.move=escape;command.dash=true;}
    pilot(h,command);
    if(moving()){
        const auto& o=h.enemies[0];
        if(o.warn>0||o.rush>0)foes(h,Dt);
    }else if(h.nEnemies)h.enemies[0].age+=Dt;
    projectiles(h,Dt);
    areas(h,Dt);
}

bool Exercise::aimed(const Run& h) const {
    for(int i=0;i<h.nFx;++i){
        const auto& fx=h.fx[i];
        if(fx.kind==Hurt&&int(fx.foe)==source+1&&
           (moving()?fx.attack==unsigned(bow()):fx.attack>=2&&fx.attack<=5))return true;
    }
    return false;
}

bool Exercise::stage(Run& h,Run& shadow,uint32_t key,int act,int number){
    *this=Exercise{};
    if(!start(h,key,act))return false;
    if(!number)return true;
    subject=number;
    if(group||subject<1||subject>13||(subject<=5&&(chapter!=1||chief!=0)))return fail(21);
    const int slot=subject-6;
    const int site=slot<0?4:slot<2?7:slot<6?5:slot==6?7:8;
    const auto at=land(h.act).sites[site].p;
    h.nFx=h.nEnemies=h.nShots=h.nZones=0;
    h.p=at;h.velocity={};h.invuln=h.dashTime=h.dashCD=0;
    h.dir={-1,0};
    h.act.started=site==4?30:1<<site;
    h.act.done=h.act.taken=site==4?14:0;
    health=h.hp;
    const V axis{1,0};
    origin=constrainRoom(h,at-axis*(moving()?7.2f:slot<0?6.f:4.4f),.4f);
    if(slot<6){
        constexpr int types[]={20,1,12,2,9};
        source=slot<0?types[subject-1]:slot<2?4:16;
        h.waiting=1;
        spawn(h,source,origin);
        if(h.nEnemies!=1)return fail(22);
        auto& o=h.enemies[0];
        h.act.origins[0]=uint8_t(moving()?0:site);
        o.arcRole=slot<0?0u:slot<2?1u:2u;
        o.dir=normal(at-o.p);o.age=5.f;o.clock=10.f;
        if(subject==1){
            o.phase=1;o.hp=o.maxHp*.45f;o.action=2;
            funeralMarch(h,o);gestureMark(h,0,1);
            if(h.nZones!=3||h.zones[0].firstGesture!=2)return fail(23);
            for(int k=0;k<3;++k){
                const auto& z=h.zones[k];
                if(z.kind!=Beam||z.source!=20||(journeytest::boundary(z,at)<0)!=(k==2))return fail(24);
            }
            const auto& z=h.zones[2];
            origin=z.a;end=z.b;
            kind=Beam;radius=dangerRadius(z);margin=journeytest::boundary(z,at);
            witness=at;escape=side(o.dir);zoneCount=3;
        }else if(moving()){
            // Same delays, locked facing, projectile paths and body reach as
            // foes(). Cast in clear ground, not through the arena wall.
            if(bow()){
                o.warn=source==2?.72f:.94f;o.clock=.65f;
                const int rays=drawnBows(h.act,o);
                if(rays!=(source==2?1:3))return fail(25);
                end=arrowPath(h.act,o,rays/2).end;
                radius=ArrowReach+.18f;
            }else{
                rush(o,source==1?.57f:.68f);
                end=chargeEnd(h,0);radius=BodyReach+o.r;
            }
            origin=o.p;escape=side(o.dir);witness=at;
            margin=std::sqrt(segment(at,origin,end))-radius;
            kind=bow()?101:100;
        }else{
            o.phase=slot>=4?1:0;o.action=slot%2+1;
            if(o.phase)o.hp=o.maxHp*.41f;
            if(!chapter_play::strike(h,o)||o.clock!=ChapterScore[110+8*place+slot].recovery)return fail(26);
        }
    }else{
        source=slot==6?11:18;
        if(chapter_play::mechanism(h,slot==7,at,axis)!=ChapterScore[110+8*place+slot].recovery)return fail(27);
    }
    if(slot>=0){
        if(!threaten(h,source,true))return false;
        if(selectedZone<0||selectedZone>=h.nZones)return fail(28);
        const auto& z=h.zones[selectedZone];
        origin=z.a;end=z.kind==Beam?z.b:z.a;
    }
    if(margin>=0||radius<=0||health<=0)return fail(29);
    h.nFx=0;
    castAt=1;
    // Predict by stepping a copy, then repeat just the last step from
    // the live state. A radius calculation alone is not a damage witness.
    due=0;shadow=h;
    for(int i=2;i<=360;++i){
        simulate(shadow,false);
        if(moving()&&!launch&&shadow.enemies[0].warn<=0)launch=i;
        if(shadow.hp<health){
            if(!aimed(shadow))return fail(30);
            due=i;break;
        }
    }
    if(due<=16||(moving()&&(launch<=16||launch+2>=due)))return fail(31);
    return true;
}

bool Exercise::advance(Run& h,Run& shadow){
    if(!subject)return tick(h,shadow);
    cue=Cue::None;
    if(error||over||++age>460)return fail(32);
    if(age==1){cue=Cue::Prepare;return true;}
    if(age==due){
        shadow=h;
        simulate(shadow,false);
        damage=health-shadow.hp;
        if(!armed||damage<=0||!aimed(shadow))return fail(33);
        contactAt=age;
    }
    // A pool becomes harmful while its geometry remains on screen. It
    // does not emit an impact Pulse on expiry. Track the actual crossing
    // of its delay separately from discrete blast, mine and beam events.
    int opened=0;
    for(int index=0;index<h.nZones;++index){
        auto z=h.zones[index];
        if(z.kind!=Drain||z.source!=source||drainDelay(z)<0)continue;
        z.time-=Dt;
        if(drainDelay(z)<0)++opened;
    }
    simulate(h,age==due);
    signals+=opened;
    if(age==due&&kind==Drain){
        if(!opened||!h.nZones)return fail(40);
        cue=Cue::Release;
    }
    if(h.dead||h.route.ending||h.act.won()||h.reward||h.hp!=health)return fail(34);
    for(int i=0;i<h.nFx;++i){
        const auto& fx=h.fx[i];
        if(fx.kind==Pulse&&fx.attack&&fx.c.x==source)++signals;
    }
    if(subject==1){
        if(age==74){
            if(signals||h.nZones!=3)return fail(35);
            cue=Cue::Flanks;
        }
        if(age==75){
            if(signals!=2||h.nZones!=1||h.zones[0].time<=0)return fail(36);
            flanks=age;
        }
        if(age==80)cue=Cue::Centre;
    }
    if(age==(moving()?launch:due)-13)cue=Cue::Closing;
    if(age==launch){
        if(bow()?h.nShots!=(source==2?1:3):h.enemies[0].rush<=0)return fail(37);
        cue=Cue::Release;
    }
    if(age==due-1){cue=Cue::Dodge;armed=true;}
    if(age==due){
        evaded=health-h.hp;
        if(h.dashTime<=0||(!moving()&&!signals))return fail(38);
    }
    if(age==due+5)cue=Cue::Impact;
    if(contactAt&&!activeUntil&&!h.nZones&&!h.nShots&&
       (!moving()||(!h.enemies[0].rush&&!h.enemies[0].warn)))activeUntil=age;
    if(activeUntil&&age==activeUntil+28)cue=Cue::Clear;
    if(activeUntil&&age==activeUntil+34){
        if(signals!=zoneCount||(subject==1&&(flanks!=75||due!=123)))return fail(39);
        cue=Cue::End;over=true;
    }
    return true;
}
} // namespace chapter_scene
