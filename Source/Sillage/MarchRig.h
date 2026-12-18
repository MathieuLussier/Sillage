#pragma once

// Topology contracts for the generators in Art/Horde.py and Art/Calamites.py.
// feet() emits two capped six-sided rods and two gems per leg (92 triangles).
// beast() emits four legs. Opposing diagonal pairs take the ground together.
namespace MarchRig {
struct Rig {
    int foe,faces;
    float hip;
    int limb(int face)const{
        if(foe==16)return face<192?1:face>=370&&face<562?2:0;
        if(foe==4||foe==6||foe==18){
            const int other=foe==4?348:366;
            if(face>=138&&face<274)return face<206?1:2;
            if(face>=other&&face<other+136)return face<other+68?2:1;
            return 0;
        }
        return face<92?1:face<184?2:0;
    }
};
inline constexpr Rig rigs[]={
    {0,952,.985f},{1,1012,.916f},{2,1074,1.34f},{3,954,1.11f},{4,608,.53f},
    {5,994,.94f},{6,684,.35f},{7,968,1.17f},{9,856,.95f},{10,996,1.18f},
    {12,950,.986f},{15,2042,.566f},{16,978,.66f},{18,1776,.32f}
};
inline constexpr int Count=sizeof(rigs)/sizeof(Rig);
inline constexpr int index(int type){
    for(int j=0;j<Count;++j)if(rigs[j].foe==type)return j;
    return -1;
}
}
