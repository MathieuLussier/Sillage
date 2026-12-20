#pragma once

// The 23 regular enemies keep their original slots. Bosses are ordered as
// four captains, the Regent, six fen variants, then five historical guardians.
namespace sillage::bestiary {
constexpr int Warn=225, Fall=240, ExtraWarn=255, BossFall=266, End=282;

constexpr int boss(int type,int variant){
    if(type<15||type>24)return -1;
    if(type>=16&&type<=18&&(variant==1||variant==2))
        return 5+2*(type-16)+variant-1;
    if(type<=18)return type-15;
    if(type==20)return 4;
    return type==19?11:type-9;
}
constexpr int warning(int type,int breed){
    if(breed>=1&&breed<=8)return 52+breed;
    if(type>=0&&type<15)return Warn+type;
    const int slot=boss(type,breed-8);
    if(slot<0)return -1;
    return slot<4?190+slot:slot==4?117:ExtraWarn+slot-5;
}
constexpr int fall(int type,int variant){
    const int slot=boss(type,variant);
    return slot<0?87:BossFall+slot;
}
// Preserve the captain's cooldown, volume, and priority across both skins.
// Defeats use the shared Major budget. Cue 45 is also a heavy footfall, so
// historical calls have separate gates and never overwrite that recording.
constexpr int budget(int cue){
    if(cue>=BossFall&&cue<End)return 87;
    if(cue>=ExtraWarn&&cue<ExtraWarn+6)return 191+(cue-ExtraWarn)/2;
    return cue;
}
}
