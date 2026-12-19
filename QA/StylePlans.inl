// Evaluation labels only. Never compiled into the game.
struct Plan {int core,one,two,alt;};
static constexpr Plan plans[]={
    {0,3,5,10},{1,6,7,5},{4,5,10,2},{2,8,9,10},{11,8,5,3},
    {0,5,4,2},{1,7,10,8},{2,4,7,0},{6,4,5,7},{3,8,9,11},
    {0,6,4,10},{5,4,3,11},{9,1,8,10},{2,6,10,1},{7,11,10,4},
    {0,8,3,4},{1,6,2,7},{9,8,5,1},{5,4,3,2},{10,11,6,8},
    {0,5,7,8},{3,7,6,1},{2,10,0,5},{11,5,4,2},{8,1,9,6},
    {0,3,4,1},{1,4,5,10},{2,8,5,9},{6,3,9,7},{10,11,5,7},
    {0,8,9,5},{1,5,11,10},{2,7,11,4},{6,9,4,7},{3,7,5,4},
    {4,5,10,11},{0,1,2,11},{2,6,8,3},{7,3,6,11},{9,8,0,6},
    {4,8,2,5},{11,10,5,8},{0,5,7,2},{1,6,9,5},{3,6,1,-20}
};
static_assert(sizeof(plans)/sizeof(Plan)==NPilots*5);
static int priority(int id,Plan p){
    if(p.alt<0&&id==-p.alt)return 2; // Empty army can use Wolf Step instead of an army-dependent art.
    if(!classArt(id))return 0;
    int a=id-NPerks;
    return a==p.core?3:(a==p.one||a==p.two||a==p.alt)?2:0;
}
static bool alternate(const Run& r,Plan p){
    return p.alt<0?r.stack(-p.alt)>0:r.art(p.alt)>0;
}
static bool online(const Run& r,Plan p){
    return r.art(p.core)&&(r.art(p.one)||r.art(p.two)||alternate(r,p));
}
