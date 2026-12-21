// Keep architecture independent of scatter density and local graphics quality.
// Pick a dry approach to the front door that leaves each road mouth clear.
void FenLayout::placeBuildings(int plan){
    auto place=[&](V centre,float distance,float reserve){
        V winner{};
        float best=-1.e6f;
        for(int k=0;k<48;++k){
            const V axis=angle(Tau*(k-7)/48);
            const V p=centre+axis*distance;
            float room=reserve;
            for(const auto& e:roads())
                room=lower(room,std::sqrt(segment(p,node[e.a],node[e.b]))-e.radius);
            // Prefer the far bank so the roof never hides a player.
            const float score=room+.18f*axis.x-.03f*axis.y;
            if(score>best){winner=axis;best=score;}
        }
        return winner;
    };
    auto pair=[&](V centre,V axis,float offset,float half){
        for(float sign:{-1.f,1.f})
            solids[solidCount++]={centre+side(axis)*(offset*sign),axis,{half,half}};
    };
    const auto face=place(node[0],13.24f,5.6f);
    // Log walls at x=+-1.6 and y=+-2.08, scale 1.36. Porch is walkable.
    solids[solidCount++]={node[0]+face*13.24f,face,{2.48f,3.15f}};
    const auto tower=place(node[1],15.25f,3.4f);
    pair(node[1]+tower*15.25f,tower,1.43f*.84f,.51f);
    for(int site:{6,7}){
        if(site==6&&!(plan&1))continue;
        const int entry=29+2*(site-6);
        const auto axis=normal(node[entry+1]-node[entry]);
        pair(node[entry]+axis*5.1f,axis,2.85f*1.23f,.68f*1.23f);
        const V end={0,node[site].y<0?-1.f:1.f};
        pair(node[site]+end*10.7f,end,2.85f*1.1f,.68f*1.1f);
    }
}
// Keep the operation order identical in occupancy and swept collision.
// One ULP between the two faces can trap a hero moving away from a post.
static float wallExtent(float half,float margin){return (half+margin)-.0001f;}
static bool insideBox(const FenFooting& b,V p,float margin){
    const V offset=p-b.p;
    return std::abs(dot(offset,b.axis))<wallExtent(b.half.x,margin)&&
        std::abs(dot(offset,side(b.axis)))<wallExtent(b.half.y,margin);
}
static bool inFooting(const Act& a,V p,float margin){
    if(!wildFen(a))return false;
    const auto& map=land(a);
    for(int j=0;j<map.solidCount;++j)
        if(insideBox(map.solids[j],p,margin))return true;
    if(crossing(a)){
        bool hit=false;
        crossingLand(crossing(a)).visitArea(p,p,margin,[&](const FenFooting& box){hit|=insideBox(box,p,margin);});
        return hit;
    }
    return false;
}
// Spawns and corrections have no incoming trajectory. Project to the
// closest face which is on the bank, not into water behind the lodge.
static V outsideBuildings(const Act& a,V p,float margin){
    if(!wildFen(a))return p;
    const auto& map=land(a);
    auto project=[&](const FenFooting& b){
        if(!insideBox(b,p,margin))return p;
        float cost=1.e8f;
        V best=p;
        for(V axis:{b.axis,side(b.axis)}){
            const float half=(dot(axis,b.axis)>.5f?b.half.x:b.half.y)+margin+.001f;
            for(float sign:{-1.f,1.f}){
                const float distance=sign*half-dot(p-b.p,axis);
                const auto q=p+axis*distance;
                if(std::abs(distance)<cost&&onTrail(a,q,margin)){
                    best=q;cost=std::abs(distance);
                }
            }
        }
        if(cost<1.e8f)return best;
        // Deep water can surround the nearest side of a corner. Search
        // towards the centre of its own clearing, never another island.
        for(int step=1;step<=24;++step){
            const V q=b.p-b.axis*(b.half.x+margin+.25f*step);
            if(onTrail(a,q,margin))return q;
        }
        return p;
    };
    for(int j=0;j<map.solidCount;++j)if(insideBox(map.solids[j],p,margin))return project(map.solids[j]);
    if(crossing(a))crossingLand(crossing(a)).visitArea(p,p,margin,[&](const FenFooting& b){p=project(b);});
    return p;
}
struct FenHit {bool blocked=false;float when=1;V normal{};};
// Sweep the whole move in oriented wall space, including one-frame blinks.
// The shared test also blocks hostile and friendly shots through masonry.
static FenHit buildingHit(const Act& a,V from,V to,float margin){
    FenHit best;
    if(!wildFen(a))return best;
    const auto& map=land(a);
    const auto velocity=to-from;
    auto sweep=[&](const FenFooting& b){
        const float radius=b.half.x+b.half.y+margin*2;
        if(b.p.x<lower(from.x,to.x)-radius||b.p.x>higher(from.x,to.x)+radius||
           b.p.y<lower(from.y,to.y)-radius||b.p.y>higher(from.y,to.y)+radius)return;
        const auto rel=from-b.p;
        float enter=0,leave=best.when;
        V face{};
        auto slab=[&](V axis,float extent){
            const float v=dot(velocity,axis),u=dot(rel,axis);
            extent=wallExtent(extent,margin);
            if(std::abs(v)<.000001f)return std::abs(u)<extent;
            const float nearPlane=v>0?-extent:extent;
            const float t=(nearPlane-u)/v;
            if(t>=enter){enter=t;face=axis*(v>0?-1.f:1.f);}
            leave=lower(leave,(-nearPlane-u)/v);
            return enter<leave;
        };
        if(slab(b.axis,b.half.x)&&slab(side(b.axis),b.half.y))best={true,enter,face};
    };
    for(int i=0;i<map.solidCount;++i)sweep(map.solids[i]);
    if(crossing(a))crossingLand(crossing(a)).visitArea(from,to,margin,sweep);
    return best;
}
