#pragma once
#include <cstdint>
#include <type_traits>

namespace sail {
// Local display only. Never append a field to Settings / FVoyage or send these choices to peers.
struct Readability {
    std::uint32_t guideSeen=0;
    std::uint8_t numbers=2,allyNumbers=0,vitalNumbers=1,dps=1;
    std::uint8_t bars=1,allyFX=1,names=1,guide=1;
    std::uint8_t contrast=0,reducedMotion=0,reducedFlash=0,palette=0;
    std::uint8_t text=0,hud=1,figures=1,cursor=1;
    std::uint8_t cursorContrast=0,hazardContrast=0,scenery=1,legacyVolume=55; // Retain the saved Interface.sav byte, never played.

    std::uint8_t figureStyle=2,padding[3]{};

    bool valid()const {
        return numbers<=3&&allyNumbers<=1&&vitalNumbers<=1&&dps<=1&&bars<=2&&allyFX<=3&&names<=1&&guide<=1&&
            contrast<=1&&reducedMotion<=1&&reducedFlash<=1&&palette<=3&&text<=2&&hud<=2&&figures<=3&&cursor<=3&&
            cursorContrast<=1&&hazardContrast<=1&&scenery<=2&&legacyVolume<=100&&figureStyle<=2&&!padding[0]&&!padding[1]&&!padding[2];
    }
    static Readability migrate(std::uint32_t prefs) {
        Readability result;
        if(prefs&8)result.numbers=result.dps=result.vitalNumbers=0;
        return result;
    }
    void apply(int preset) {
        if(preset<0||preset>2)return;
        // A density choice must never reset text, motion, colours, cursor or tutorial.
        numbers=std::uint8_t(preset+1);allyNumbers=0;vitalNumbers=1;
        dps=preset>0;bars=std::uint8_t(preset);allyFX=preset==2?3:std::uint8_t(preset);
        names=preset>0;scenery=std::uint8_t(preset);
    }
    int profile()const {
        for(int p=0;p<3;++p){
            Readability q;q.apply(p);
            if(numbers==q.numbers&&allyNumbers==q.allyNumbers&&vitalNumbers==q.vitalNumbers&&
                dps==q.dps&&bars==q.bars&&allyFX==q.allyFX&&names==q.names&&scenery==q.scenery)return p;
        }
        return -1;
    }
    float textScale()const{return 1.f+.08f*text;}
    // Preserve the three exact presets even when /fp:fast reassociates
    // a comparison with 1.f into .10f * hud == 1.f - .90f.
    float hudScale()const{return hud==0?.90f:hud==1?1.f:1.10f;}
    float cursorScale()const{return cursor==0?.78f:cursor==1?1.f:cursor==2?1.28f:1.6f;}
    float numberScale()const{return figures==0?.85f:figures==1?1.f:figures==2?1.22f:1.46f;}
    // The point is the horizontal offset of a minion from the local hero.
    // Project the view ray through the hero's feet up to skull height. A
    // larger exit threshold prevents a rapidly toggling silhouette.
    static float sightDistance2(float dx,float dy,float eyeX,float eyeY,float eyeZ){
        if(eyeZ<=2.f||dx*dx+dy*dy>16.f)return 16.f;
        const float len2=eyeX*eyeX+eyeY*eyeY;
        const float projection=len2>.0001f?(dx*eyeX+dy*eyeY)/len2:0.f;
        const float max=2.f/eyeZ;
        const float t=projection<0?0:projection>max?max:projection;
        dx-=t*eyeX;dy-=t*eyeY;
        return dx*dx+dy*dy;
    }
    static bool coversPlayer(float dx,float dy,float eyeX,float eyeY,float eyeZ,bool cut){
        return sightDistance2(dx,dy,eyeX,eyeY,eyeZ)<(cut?.85f*.85f:.59f*.59f);
    }
    // Guardian bodies can cover the entire avatar after a teleport.
    // Keep a band around the point of contact, then restore normal depth
    // smoothly outside the reach of the head and spread wings.
    static float heroDepth(float range2,float radius){
        const float inner6=radius*2.f+1.f,outer6=radius*3.f+1.5f;
        if(range2<=inner6*inner6)return .68f;
        if(range2>=outer6*outer6)return 1.f;
        const float u=(range2-inner6*inner6)/(outer6*outer6-inner6*inner6);
        return float(.68+.32*double(u)*u*(3.-2.*u));
    }
    // Only the flying rocks of the Ironbreaker. Keep a small chip on
    // the floor in front of the player, then ease to full height away
    // from the hands. The ground fracture still spans the damage disc.
    static float rubbleScale(float dx,float dy,float eyeX,float eyeY,float eyeZ){
        const float distance=sightDistance2(dx,dy,eyeX,eyeY,eyeZ);
        constexpr float inner=.63f*.63f,outer=1.35f*1.35f;
        if(distance<=inner)return .14f;
        if(distance>=outer)return 1.f;
        const float t=(distance-inner)/(outer-inner);
        return .14f+.86f*t*t*(3-2*t);
    }
    float allyGain()const{return allyFX==0?.08f:allyFX==1?.38f:allyFX==2?.68f:1.f;}
    float decorGain()const{return scenery==0?.2f:scenery==1?.7f:1.f;}
    int dangerColor()const{return palette==1?0xff811b:palette==2?0xff4aaa:palette==3?0xff6740:0xff4055;}
    int warningColor()const{return palette==1?0xffdd55:palette==2?0xffe58a:palette==3?0xffd7a8:0xffbc66;}
    int teamColor(int seat)const{
        constexpr int tones[4][4]={{0x74e8ce,0xffcd6a,0xdfa4ff,0x85c5ff},
            {0x64c8ff,0xffdd64,0xfb9ed8,0xfcfcf1},{0x6ef2cf,0xffdf65,0xb6b4ff,0xfaf1df},{0x85e4fd,0xffba88,0xff9aba,0xfcfcf1}};
        return tones[palette&3][seat&3];
    }
};
static_assert(sizeof(Readability)==28&&std::is_trivially_copyable_v<Readability>);
}
