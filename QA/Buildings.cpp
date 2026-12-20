// Same movement entry point as server movement, blink and client prediction.
#include "Flight.cpp"
#include <cstdio>
#include <cassert>
using namespace flight;
static Run r{};
static Profile profile{};
static void towerEdge(){
    // Last stride approaching the north bank of the first relay. A point
    // declared walkable by occupancy must not start *inside* a sweep slab.
    start(r,profile,116423,4);beginAct(r);
    const V edge={-100.38021088f,-32.60184479f};
    const auto& map=land(r.act);
    const auto& post=map.solids[2];
    const auto outward=side(post.axis);
    const auto hit=buildingHit(r.act,edge,edge+outward,.4f);
    std::printf("tower plan=%d distance=%.9f inside=%d outward blocked=%d contact=%.8f\n",
        int(r.act.plan),dot(edge-post.p,outward),int(inFooting(r.act,edge,.4f)),int(hit.blocked),hit.when);
    std::fflush(stdout);
    assert(onTrail(r.act,edge,.4f)&&!hit.blocked);
    assert(buildingHit(r.act,edge,edge-outward,.4f).blocked);
    const V escape=edge+outward*.06f-post.axis*.1f;
    assert(len2(walkRoom(r,edge,escape,.4f)-edge)>.0025f);
    assert(len2(walkRoom(r,edge,edge-outward*.8f,.4f)-edge)<1.e-6f);
}
int main(){
    towerEdge();
    start(r,profile,53,3);beginAct(r);
    int sweeps=0,doors=0,blockedBefore=0;
    float clearance=1000;
    for(int k=1;k<=255;++k){
        r.act.plan=uint8_t(k);
        const auto& m=land(r.act);
        const auto& house=m.solids[0];
        const auto& spawn=m.sites[0].p;
        const auto front=house.p-house.axis*(house.half.x+.4f);
        assert(onTrail(r.act,front,.4f));
        assert(!onTrail(r.act,house.p,.4f));
        float distance=1000;
        bool old=false;
        for(const auto& e:m.spans){
            distance=lower(distance,std::sqrt(segment(house.p,m.node[e.a],m.node[e.b])));
            if(segment(spawn+V{10,-7.6f},m.node[e.a],m.node[e.b])<sq(3.15f))old=true;
        }
        blockedBefore+=old;
        clearance=lower(clearance,distance);
        assert(distance>7.f);
        for(float radius:{.3f,.35f,.4f,.6f}){
            V startAt=house.p-house.axis*6;
            for(float gap:{-2.f,-1.f,0.f,1.f,2.f}){
                const V u=startAt+side(house.axis)*gap;
                assert(onTrail(r.act,u,radius));
                const auto stop=walkRoom(r,u,u+house.axis*14.f,radius);
                if(!onTrail(r.act,stop,radius)||std::abs(dot(stop-house.p,house.axis)+house.half.x+radius)>=.003f)
                    std::fprintf(stderr,"plan %d radius %.3f gap %.3f solid %d local %.4f %.4f x %.4f y %.4f\n",k,radius,gap,int(inFooting(r.act,stop,radius)),dot(stop-house.p,house.axis),dot(stop-house.p,side(house.axis)),stop.x,stop.y);
                assert(onTrail(r.act,stop,radius));
                assert(std::abs(dot(stop-house.p,house.axis)+house.half.x+radius)<.003f);
                assert(crossesWall(r.act,u,u+house.axis*14.f,radius));
                // Move diagonally into the facade. Normal speed is cancelled
                // and tangential motion continues along the wall.
                const auto slide=walkRoom(r,stop,stop+house.axis*.5f+side(house.axis)*.44f,radius);
                assert(onTrail(r.act,slide,radius));
                assert(dot(slide-stop,side(house.axis))>.42f);
                ++sweeps;
            }
        }
        for(int n=0;n<m.solidCount;++n){
            const auto& b=m.solids[n];
            assert(!onTrail(r.act,b.p,.4f));
            const auto spawnAt=constrainRoom(r,b.p,.4f);
            assert(onTrail(r.act,spawnAt,.4f));
            assert(crossesWall(r.act,b.p-b.axis*5,b.p+b.axis*5,.1f));
        }
        for(int n=3;n<m.solidCount;n+=2){
            const auto& left=m.solids[n];
            const auto gate=(left.p+m.solids[n+1].p)*.5f;
            assert(!crossesWall(r.act,gate-left.axis*2,gate+left.axis*2,.4f));
            ++doors;
        }
        for(int i:{6,7})if(dungeon(r.act,i)){
            const auto end=chamber(r.act,i,2);
            V treasure=end+V{0,end.y<0?-9.15f:9.15f};
            assert(onTrail(r.act,treasure,.6f));
            assert(len2(walkRoom(r,end,treasure,.4f)-treasure)<.0001f);
        }
    }
    std::printf("PASS %d wall approaches and slides on 255 plans. Nearest road centreline %.2f m from lodge centre. Old anchor within 3.15 m on %d plans.\n",sweeps,clearance,blockedBefore);
    std::printf("PASS %d open arches, solid posts, spawn recovery, chest access\n",doors);
}
