// The 3-bit attack field in a Fire event records the release, before swing
// advances the phase. The same impulse drives the sweep, pose and pitch.
// It does not add a voice, change a damage time or delay the next input.
enum WeaponBeat : int { PlainBeat, SwordFinish, LoadedAxe, OutwardAxe, ReturnAxe, TwinAxe };
inline int weaponBeat(const Run& r){
    if(r.pilot==0&&r.signature.strikes==2)return SwordFinish;
    if(r.pilot==1&&r.signature.strikes==1)return LoadedAxe;
    if(r.pilot==5)return !r.signature.strikes?OutwardAxe:r.art(4)?TwinAxe:ReturnAxe;
    return PlainBeat;
}
inline bool returningBeat(int beat){return beat==ReturnAxe||beat==TwinAxe;}
inline float releasePitch(int beat){
    return beat==SwordFinish?.955f:beat==LoadedAxe?.94f:
        beat==OutwardAxe?1.035f:returningBeat(beat)?.965f:1.f;
}
struct AttackMotion {
    int queued=-1,beat=PlainBeat;
    float recovery=1,prepare=.13f,drawTime=.30f,raised=0;
    void start(float reload,float normalRate,bool bow){
        raised=0;
        beat=queued<0?PlainBeat:queued;
        queued=-1;
        const float duration=reload>Dt?reload:1.f/normalRate+.13f;
        prepare=duration<.325f?duration*.4f:.13f;
        const float speed=beat==SwordFinish?.82f:beat==LoadedAxe?.83f:
            beat==OutwardAxe?1.22f:returningBeat(beat)?.85f:1.f;
        // Reaching back for an arrow covers more distance than raising
        // a weapon. Spend some of the recovery on it. Keep the release
        // and the shorter audible warning on their own clocks.
        drawTime=duration<.5f?duration*.60f:.30f;
        const float needed=1.f/(duration-(bow?drawTime:prepare));
        recovery=normalRate*speed>needed?normalRate*speed:needed;
    }
    float anticipation(float reload)const{
        return reload>0&&reload<prepare?1-reload/prepare:0.f;
    }
    static float bowPhase(float t){
        // Redistribute the approach by the distance travelled by the
        // right wrist. Frame 3 takes hold, 4.5..5.5 clears the quiver,
        // 7 meets the string. Contact is still frame 9 on Fire.
        if(t<.34f)return .25f*t/.34f;
        if(t<.49f)return .25f+.1875f*(t-.34f)/.15f;
        if(t<.70f)return .4375f+.125f*(t-.49f)/.21f;
        if(t<.82f)return .5625f+.1875f*(t-.70f)/.12f;
        return .75f+.25f*(t-.82f)/.18f;
    }
    float bowDraw(float reload)const{
        return reload>0&&reload<drawTime?bowPhase(1-reload/drawTime):0;
    }
    // A cooldown can end after the target has already left. Go back
    // through the same pose sequence in reverse, including the nock and
    // the quiver. Fire always wins, even halfway through this return.
    float preview(float reload,float swing,float dt,bool bow){
        const float window=bow?drawTime:prepare;
        if(swing>0||reload>=window)raised=0;
        else if(reload>0)raised=1-reload/window;
        else{
            raised-=dt*(bow?4.8f:8.5f);
            if(raised<0)raised=0;
        }
        return bow?bowPhase(raised):raised;
    }
    float advance(float swing,float dt)const{
        return swing>dt*recovery?swing-dt*recovery:0.f;
    }
};
// Restrict visual traits to effects this projectile will actually apply.
// A reflected projectile can retain its source ID and its old appearance.
inline int weaponTraits(const Run& r){
    return (burningShots(r)?1:0)|((r.pilot==6||r.perks[6])?2:0)|(r.perks[7]?4:0);
}
struct FlightTouch {bool frost,fire,spark;};
inline FlightTouch flightTouch(const Shot& s,int traits){
    const bool direct=weaponShot(s);
    return {bool(s.style&ColdShot)||(direct&&bool(traits&2)),
            bool(s.style&HotShot)||(direct&&bool(traits&1)),
            direct&&s.crit&&bool(traits&4)};
}

inline int feastStrikes(const Run& r){return r.path==1?8:6;}

// Both axes share a cyclic 32-frame take. Only one part of that take
// belongs to a release. Fade out before the OTHER hand makes contact.
struct HeroTiming {
    float attackPhase=0,attackWeight=0,draw=0,commandWeight=1,intent=0;
    float feastPhase=0,feastWeight=0;
    bool carnage=false;
};
inline float unitPhase(float v){return v<0?0:v>1?1:v;}
inline HeroTiming heroTiming(int pilot,int previous,int next,float swing,float prepare,int ticks,int feast){
    HeroTiming out{};
    const bool released=swing>0;
    out.draw=released?0:prepare;
    out.attackPhase=released?1-.6f*swing:prepare*.4f;
    out.attackWeight=unitPhase(released?3*swing:prepare);
    // The arrow is already in the glove at frame 3, then drawn against
    // the string. Finish the upper-body blend at that frame, leaving legs
    // free and the entire nock / bow triangle in the same authored pose.
    if(pilot==2){
        if(!released)out.attackWeight=unitPhase(prepare*4);
        else out.attackWeight=swing*swing*(3-2*swing);
    }
    if(pilot==0&&!released){
        // The sword travels furthest through frames 7 and 8. Start the
        // sweep earlier, leaving the end of the warning for this arc.
        const float phase=prepare<.5f?1.3f*prepare:.65f+.7f*(prepare-.5f);
        out.attackPhase=.4f*phase;
        out.attackWeight=phase;
    }
    if(pilot==5){
        const bool right=returningBeat(released?previous:next);
        const float contact=right?20.f:8.f;
        const float span=released?(right?20.f:12.f):(right?12.f:20.f);
        const float offset=released?(1-swing)*.51f:(prepare-1)*.5f;
        const float f=contact+offset*span;
        out.attackPhase=(f<0?f+32:f)/32.f;
        if(ticks>0&&(feast==6||feast==8)){
            // Power applies t=0 then decrements its timer, even on a
            // resumed game. 20/15 ticks = 10/7.5 Blender frames.
            const int length=Powers[5].ticks;
            out.carnage=feast==8;
            out.feastPhase=unitPhase(float(length-ticks-1)/length);
            out.feastWeight=unitPhase(float(ticks)/(length/feast-1));
        }
    }
    if(pilot!=2){
        // Keep the manual action dominant while allowing the weapon to
        // follow through. The nocked arrow needs both hands until Fire.
        const float f=unitPhase(((released?swing:prepare)-.35f)/.65f);
        out.commandWeight=1-(pilot==5?.30f:.36f)*f*f*(3-2*f);
    }
    return out;
}

// The attack, each command and a physical reaction can share the upper
// body. Keep the hips and planted feet on their original tracks. Return
// local blend weights in the order used by MotionSkin, where the last
// layer otherwise erases all earlier layers when it reaches 1.
struct UpperCommands {float cast,skill,hit,dodge;};
inline UpperCommands upperCommands(float cast,float skill,float hit,float dodge,float budget){
    const double command=cast+double(1-cast)*skill;
    const double reaction=dodge+double(1-dodge)*hit;
    const double total=command+(1-command)*reaction;
    if((!cast||!skill)&&(!command||!reaction)&&total<=budget)
        return {cast,skill,hit,dodge};
    // Share the overlap. The technique leads the power a little. A dodge
    // still takes two thirds of the overlap with either manual gesture.
    const double scale=total>budget?budget/total:1.;
    const double manual=scale*(1-reaction*(2./3.));
    const double physical=scale*(1-command/3.);
    double room=1;
    auto layer=[&](double share){
        if(share<=0||room<=0)return 0.f;
        const double alpha=share/room;
        room-=share;
        return alpha<1?float(alpha):1.f;
    };
    UpperCommands out{};
    out.dodge=layer(physical*dodge);
    out.hit=layer(physical*(1-dodge)*hit);
    out.skill=layer(manual*skill*(1-.45*cast));
    out.cast=layer(manual*cast*(1-.55*skill));
    return out;
}

// A newly acquired target can fire immediately after a long idle.
// Sample the contact on that tick. Admit the new pose over the next
// 30 ms when the renderer never saw a wind-up. No retroactive warm-up,
// input buffering or change to Fire. Primed releases stay at full weight.
struct WeaponApproach {
    float previous=0,raised=0,share=1;
    float update(float swing,float preparation,float dt,bool reset,bool lowering=false){
        if(reset||swing<=0)share=1;
        else if(swing>previous+.0001f){
            // A parry or a talent can reset the cooldown while the
            // previous strike is still near contact. Keep the weapon up.
            const float ready=raised>previous?raised:previous;
            float t=unitPhase((ready-.1f)/.6f);
            t=t*t*(3-2*t);
            const float first=dt*19.f>.43f?unitPhase(dt*19.f):.43f;
            share=first+(1-first)*t;
        }else share=unitPhase(share+dt*19.f);
        // A weapon going back toward idle can cross the same keys as a
        // ready strike in the opposite direction. Reacquire from there
        // with the normal entry blend, not the primed contact weight.
        raised=lowering?0.f:preparation;
        previous=swing;
        return share;
    }
};
