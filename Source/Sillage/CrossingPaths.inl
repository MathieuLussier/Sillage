// Navigation is advice for actors, never permission to walk. Swept contact
// remains authoritative. Cache reverse breadth-first searches by target cell
// so a whole pack can pursue one traveller, also between the former roads.
namespace {
bool crossingClear(const Act& a,V p,V q){
    if(crossesWall(a,p,q,.43f))return false;
    const V d=q-p;
    const int n=int(std::sqrt(len2(d))*1.6f)+1;
    const auto& ground=crossingLand(crossing(a));
    for(int j=1;j<=n;++j)if(ground.depth(p+d*(float(j)/n))<.43f)return false;
    return true;
}
struct CrossingRoutes {
    static constexpr int Rows=160,Cols=224,Cells=Rows*Cols;
    static constexpr int step[8]={Cols,-Cols,1,-1,Cols+1,Cols-1,1-Cols,-1-Cols};
    static V at(int n){return {float(2*(n/Cols)-207),float(2*(n%Cols)-223)};}
    uint8_t links[Cells]{};
    struct Route {int target=-1;uint16_t distance[Cells]{};};
    Route paths[8]{};
    int queue[Cells]{},cursor=0,tag=0;
    bool open=false;
    void rebuild(const Act& a){
        tag=crossing(a);open=gateOpen(a);
        for(auto& path:paths)path.target=-1;
        for(int n=0;n<Cells;++n){
            links[n]=0;
            const V p=at(n);
            if(!onTrail(a,p,.48f)||(!open&&p.x>=Portcullis.x-WallDepth-.4f))continue;
            for(int j=0;j<8;++j){
                const int m=n+step[j];
                if(m<0||m>=Cells||std::abs(m%Cols-n%Cols)>1)continue;
                const V q=at(m);
                if((open||q.x<Portcullis.x-WallDepth-.4f)&&onTrail(a,q,.48f)&&crossingClear(a,p,q))
                    links[n]|=uint8_t(1<<j);
            }
        }
    }
    const Route& find(int target){
        for(auto& p:paths)if(p.target==target)return p;
        Route& path=paths[cursor];cursor=(cursor+1)%8;
        path.target=target;
        std::memset(path.distance,0,sizeof(path.distance));
        int end=0;
        queue[end++]=target;path.distance[target]=1;
        for(int i=0;i<end;++i){
            const int n=queue[i];
            for(int j=0;j<8;++j)if(links[n]&(1<<j)){
                const int m=n+step[j];
                if(path.distance[m])continue;
                path.distance[m]=uint16_t(path.distance[n]+1);
                queue[end++]=m;
            }
        }
        return path;
    }
    V guide(const Act& a,V from,V goal){
        if(tag!=crossing(a)||open!=gateOpen(a))rebuild(a);
        auto closest=[&](V p){
            const int x=int((p.x+208)*.5f),y=int((p.y+224)*.5f);
            int best=-1;float score=1.e6f;
            for(int i=higher(0,x-2);i<=lower(Rows-1,x+2);++i)
                for(int j=higher(0,y-2);j<=lower(Cols-1,y+2);++j){
                    const int n=i*Cols+j;
                    const float s=len2(at(n)-p);
                    if(links[n]&&s<score&&crossingClear(a,p,at(n))){best=n;score=s;}
                }
            return best;
        };
        int n=closest(from),t=closest(goal);
        if(n<0||t<0)return goal;
        const auto& route=find(t);
        if(!route.distance[n])return goal;
        V result=at(n);
        for(int hop=0;hop<6&&n!=t;++hop){
            int next=-1;float score=1.e9f;
            for(int j=0;j<8;++j)if(links[n]&(1<<j)){
                const int m=n+step[j];
                if(route.distance[m]+1!=route.distance[n])continue;
                const float s=len2(at(m)-goal);
                if(s<score&&crossingClear(a,from,at(m))){next=m;score=s;}
            }
            if(next<0)break;
            n=next;result=at(n);
        }
        return result;
    }
};
}
V crossingGuide(const Act& a,V from,V goal){
    if(crossingClear(a,from,goal))return goal;
    static thread_local CrossingRoutes routes;
    return routes.guide(a,from,goal);
}
