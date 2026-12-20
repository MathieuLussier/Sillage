// Evaluation labels only. Never compiled into the game.
struct Plan {int core,one,two,alt;};
// Keep the more demanding initial pairs available for the control runs.
// The alternative uses the same core with an already functional common
// or uncommon art. No change to the actual pack, tiers or draft policy.
static constexpr Plan plans[]={
    {0,3,1,-19},{1,7,6,-20},{2,10,4,-72},{8,2,9,-25},{9,11,0,-24},{5,4,3,-52},
    {0,4,6,-11},{1,7,10,-22},{2,6,7,-20},{3,11,7,-73},{8,9,1,-25},{5,0,4,-52},
    {0,6,7,-10},{2,1,4,-20},{3,11,4,-12},{8,1,9,-25},{10,7,6,-23},{4,5,0,-3},
    {0,3,8,-38},{1,9,7,-25},{2,7,6,-20},{8,9,0,-26},{11,10,1,-24},{4,5,3,-4},
    {0,5,7,-54},{1,6,7,-23},{3,7,0,-21},{8,9,3,-25},{2,11,4,-24},{4,5,0,-5},
    {0,3,6,-53},{1,7,6,-20},{10,11,4,-41},{8,9,2,-26},{6,7,3,-16},{4,5,1,-11},
    {0,8,2,-29},{1,10,4,-10},{2,7,11,-72},{3,6,7,-20},{9,8,0,-25},{5,4,0,-2},
    {1,4,0,-12},{2,6,11,-72},{3,7,6,-20},{9,8,6,-25},{10,4,2,-24},{4,5,0,-52},
    {0,2,7,-72},{1,6,0,-24},{7,9,4,-20},{10,11,0,-25},{3,1,8,-73},{5,4,2,-52},
};
static_assert(sizeof(plans)/sizeof(Plan)==NPilots*6);
[[maybe_unused]] static Plan originalPlan(int index){
    Plan p=plans[index];
    switch(index){
    case 9:case 28:p.two=10;break;
    case 22:p.two=3;break;
    case 32:case 51:p.two=2;break;
    }
    return p;
}
static int priority(int id,Plan p){
    if(p.alt<0&&id==-p.alt)return 2; // An optional common bridge, never required.
    if(!classArt(id))return 0;
    int a=id-NPerks;
    return a==p.core?3:(a==p.one||a==p.two||a==p.alt)?2:0;
}
[[maybe_unused]] static bool alternate(const Run& r,Plan p){
    return p.alt<0?r.stack(-p.alt)>0:r.art(p.alt)>0;
}
static bool online(const Run& r,Plan p){
    // Overheal alone does nothing in a movement-only test. Both the
    // hammer heal and the regenerating passive work without activations.
    const bool sustain=r.pilot!=4||p.core!=4||p.two!=0||r.resonance.has(SlowPulse);
    return r.art(p.core)&&(r.art(p.one)||(sustain&&r.art(p.two)));
}
