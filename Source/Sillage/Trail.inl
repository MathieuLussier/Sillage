// The walkable surface is the union of the site disks and the road capsules.
// Projection uses the nearest bank, avoiding jumps to another branch.
static V closestTrail(V point,float margin,bool& inside){
    V best=point;
    float bestGap=1.e20f;
    auto testBank=[&](V centre,float radius){
        radius-=margin;
        const V d=point-centre;
        const float d2=len2(d);
        if(d2<=radius*radius){inside=true;return true;}
        const float dist=std::sqrt(d2);
        if(dist-radius<bestGap){
            bestGap=dist-radius;
            best=centre+d*(radius/dist);
        }
        return false;
    };
    for(const auto& site:SitesAct)if(testBank(site.p,site.radius))return point;
    for(const auto& road:PathsAct){
        V a=SitesAct[road.a].p,d=SitesAct[road.b].p-a;
        const float t=lower(1.f,higher(0.f,dot(point-a,d)/len2(d)));
        if(testBank(a+d*t,road.radius))return point;
    }
    return best;
}
bool onTrail(V point,float margin){
    bool inside=false;
    closestTrail(point,margin,inside);
    return inside;
}
V cryptTrap(int lane){
    return SitesAct[7].p+angle(Tau*lane/3.f)*4.65f;
}
// Receipt and gear are persisted in the same ledger record. No speculative
// pickup, duplicate conversion or auto-equip while an act is unfinished.
bool bankAct(const Run& r,Collection& book,Profile& profile,int& receipt){
    if(!r.act.won()||!r.route.ending||r.act.seat<0||r.act.seat>3)return false;
    int fresh=r.act.taken&~receipt&510;
    if(!fresh)return false;
    for(int i=1;i<SiteCount;++i)if(fresh&(1<<i)){
        int slot=0;
        const auto item=actPiece(r.seed,i,r.act.seat,slot,r.route.tier,actSource(i));
        if(!book.rack.receive(slot,item))count(profile.coins,5);
        // One enchantment or cloak from the final guardian.
        if(i==4){
            auto bonus=treasure(r.seed,i,r.act.seat,r.route.tier,3);
            const int blade=book.blade,cloak=book.cloak;
            if(!book.collect(bonus))count(profile.coins,5);
            book.blade=blade;book.cloak=cloak;
        }
        receipt|=1<<i;
    }
    return true;
}
int actSource(int site){return site==4?3:site==5||site==8?2:site==6||site==7?1:0;}
void beginAct(Run& r,int seat){
    r.act={};r.act.active=true;r.act.seat=seat;
    r.act.patrol=1.8f;
    r.route={};r.route.active=1;
    r.rules.challenge=0;r.wave=1;r.biome=0;
    r.p=SitesAct[0].p+V{0,(seat==0?0.f:seat==1?-1.6f:seat==2?1.6f:3.2f)};
    r.power.focus=r.p;
    r.need=r.meta[7]?24.f:30.f;
    r.rng=(r.seed^(uint32_t(seat)*0x9e3779b9U))|1u;
    for(int site=1;site<SiteCount;++site){
        int index=0;
        r.act.quality[site]=grade(actPiece(r.seed,site,seat,index,0,actSource(site)));
    }
}
