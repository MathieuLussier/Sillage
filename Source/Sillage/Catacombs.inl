// These positions drive collision, prompts and rendering on every peer.
V vaultGate(const Run& r){return {8.5f,r.vault.room==2?-4.f:r.vault.room==3?4.f:0.f};}
V vaultChest(const Run& r){
    int quadrant=int((r.seed^(uint32_t(r.wave)*3449u))%4u)+r.vault.room;
    return {quadrant&1?5.f:-4.f,quadrant&2?8.f:-8.f};
}
V vaultPad(int pad){return {pad&2?3.7f:-3.7f,pad&1?4.6f:-4.6f};}
V vaultTrap(const Run& r,int lane){
    float j=float(lane-1)*4.6f;
    return r.vault.room==1?V{0,j}:r.vault.room==2?V{j,0}:V{j,-j};
}
int vaultKey(const Run& r){return int((r.seed>>5)%4+r.wave+r.vault.room)%4;}
bool vaultMatch(const Run& r,int pad){return pad==vaultKey(r)||pad==(vaultKey(r)^3);}
V pillar(int index){return angle(.78539816f+index*Tau*.25f)*9.25f;}
bool guardianFloor(const Run& r){return !r.act.active&&r.wave%5==0&&r.waveTime>0&&!r.vault.room;}
V constrainRoom(const Run& r,V point,float margin){
    if(r.act.active){bool inside=false;return outsideBuildings(r.act,closestTrail(r.act,point,margin,inside),margin);}
    if(!r.vault.room)return clip(point,Arena-margin);
    float edge=10.f-margin;
    point.x=lower(edge,higher(-edge,point.x));
    point.y=lower(edge,higher(-edge,point.y));
    return clip(point,13.f-margin);
}
void arrive(Run& h,int seat){
    h.p={-7.8f,float(2*seat-3)*.72f};h.dir={1,0};h.velocity={};
    h.dashTime=0;h.invuln=higher(h.invuln,1.5f);
    h.power.ticks=0;h.power.focus=h.p;
    for(auto& s:h.skill.minions)if(s.life>0)s.p=h.p;
}
static bool vaultValid(const Run& r){
    auto& v=r.vault;
    if(v.room<0||v.room>3||v.stake<0||v.stake>12||v.required<1||v.required>2||
        v.occupied<0||v.occupied>15||v.broken<0||v.broken>15||v.earned<0||v.earned>255||
        v.combo<0||v.combo>5||r.charm<0||r.charm>TrophyCount||len2(v.flashAt)>(r.act.active?57600:1000)||!std::isfinite(len2(v.flashAt)))return false;
    for(int n:{v.opened,v.solved,v.cleared,v.awakened})if(n<0||n>1)return false;
    if(v.room&&(!r.route.active||r.route.event!=3||r.wave%5==0||
       (r.route.choosing&&(!v.solved||!v.cleared))||(v.cleared&&(r.waiting||r.nEnemies))))return false;
    for(float t:{v.hold,v.gate,v.search,v.trap,v.quiet,v.entrance,v.fury,v.flare,r.blessed})
        if(!(t>=0&&t<61))return false;
    return true;
}
