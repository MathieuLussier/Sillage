// Three reproducible field studies, sharing plan 101, its objectives, vaults
// and gate. One immutable metre grid drives bank contact, land tint and fog.
// No per-frame allocation or dependence on decoration quality / party size.
namespace {
#include "ProvinceGround.inl"
struct CrossingGround {
    static constexpr int Rows=321,Cols=449,Side=8,MaxProps=1600;
    float field[Rows][Cols]{};
    int head[40][56]{};
    GroveObject props[MaxProps]{};
    int count=0;
    static int cellX(float x){return std::clamp(int((x+208)/Side),0,39);}
    static int cellY(float y){return std::clamp(int((y+224)/Side),0,55);}
    template<class Visit> void visitArea(V a,V b,float margin,Visit visit)const{
        const float pad=margin+3.4f;
        const int x1=cellX(higher(a.x,b.x)+pad),y1=cellY(higher(a.y,b.y)+pad);
        for(int i=cellX(lower(a.x,b.x)-pad);i<=x1;++i)
            for(int j=cellY(lower(a.y,b.y)-pad);j<=y1;++j)
                for(int k=head[i][j];k;k=props[k-1].next)visit(props[k-1].box);
    }
    float depth(V p)const{
        if(!(p.x>=-208&&p.x<112&&p.y>=-224&&p.y<224))return -100;
        const int x=int(std::floor(p.x))+208,y=int(std::floor(p.y))+224;
        const float u=p.x-(x-208),v=p.y-(y-224);
        const auto pair=[&](int i){return field[i][y]+(field[i][y+1]-field[i][y])*v;};
        return pair(x)+(pair(x+1)-pair(x))*u;
    }
    explicit CrossingGround(int study,int key=-1){
        Act a{};a.plan=CrossingPlan;a.terrain=CrossingBase;
        if(key>=0)setProvince(a,key);
        const int area=province(a);
        const auto& map=land(a);
        // A continuous interior bounded by open water. Keep the dungeons on
        // their original shores and the gate as the only entrance to the keep.
        constexpr ActSite pools[]={
            {{-150,9},16},{{-135,1},11},{{-173,-23},12},{{-155,-61},23},
            {{-112,-22},13},{{-85,20},27},{{-54,26},14},{{-48,83},24},
            {{-82,-89},25},{{-42,-41},18},{{-15,-64},19},{{-7,53},18},
            {{-132,68},19},{{-168,99},15},{{-71,112},17},{{-33,-103},11}};
        for(int i=0;i<Rows;++i)for(int j=0;j<Cols;++j){
            const V p={float(i-208),float(j-224)};
            const float coast=sampleMarsh(map,p.x,p.y).shore;
            const float x=std::abs(p.x+82.f)-78.f,y=std::abs(p.y)-92.f;
            float dry=31-std::sqrt(sq(higher(0.f,x))+sq(higher(0.f,y)))-lower(0.f,higher(x,y));
            const float ripple=2.3f*std::sin(.119f*p.x+.046f*p.y)+1.36f*std::sin(.211f*p.y-.078f*p.x);
            dry+=ripple;
            if(area>=3){
                dry=provinceFloor(area,a.plan,p,dry,ripple);
                if(area==11){
                    for(int k:{10,13,24,27,33,34,35,36,37,38,39})
                        dry=higher(dry,8.5f+.38f*ripple-std::sqrt(len2(p-map.node[k])));
                }
            }else if(study==2){
                for(auto pool:pools)dry=lower(dry,std::sqrt(len2(p-pool.p))-pool.radius+ripple*.55f);
                // Walkable hummocks on opposite sides of the basin.
                for(V knoll:{V{-150,5},V{-80,17},V{-46,79}})
                    dry=higher(dry,6.f-std::sqrt(len2(p-knoll)));
            }else if(study==3){
                for(auto pool:{pools[3],pools[6],pools[8],pools[11],pools[12]})
                    dry=lower(dry,std::sqrt(len2(p-pool.p))-pool.radius+ripple*.62f);
            }
            if(area<3&&study==2){
                // Low sandbars connect the islands, with open water either side.
                for(V knoll:{V{-150,5},V{-80,17},V{-46,79}}){
                    V end=knoll+V{0,-31};
                    if(knoll.x==-150)end={-169,8};
                    if(knoll.x==-46)end={-67,78};
                    dry=higher(dry,3.42f-std::sqrt(segment(p,knoll,end)));
                }
            }
            // Preserve a ford across ponds where an encounter needs it.
            field[i][j]=higher(coast,dry);
        }
        if(area>=3)joinProvince(field,map.sites[0].p);
        auto place=[&](V p,GroveKind kind,V half,float size,float yaw){
            const float radius=std::sqrt(len2(half));
            if(depth(p)<radius+1||count==MaxProps)return;
            for(int i=0;i<map.solidCount;++i)
                if(len2(map.solids[i].p-p)<sq(radius+4.8f))return;
            for(const auto& clearing:map.sites)
                if(len2(clearing.p-p)<sq(radius+lower(clearing.radius,12.f)))return;
            for(int i=0;i<supplyCount(a);++i)if(len2(p-supplyAt(a,i))<sq(radius+3))return;
            for(int i=0;i<10;++i)if(len2(p-roadsidePoint(a,i))<sq(radius+4))return;
            for(int i=0;i<encounterCount(a);++i)if(len2(p-encounterPoint(a,i))<sq(radius+9))return;
            if(inMarshHall(a,map,p.x,p.y,6))return;
            if(key>=0&&(area>=3||a.plan!=CrossingPlan))
                for(const auto& e:map.roads())if(segment(p,map.node[e.a],map.node[e.b])<sq(radius+1.67f))return;
            for(int i=0;i<count;++i){
                const auto& prev=props[i];
                const float space=kind==GroveKind::Headstone&&prev.kind==kind?.65f:2.65f;
                if(len2(prev.box.p-p)<sq(radius+std::sqrt(len2(prev.box.half))+space))return;
            }
            int& first=head[cellX(p.x)][cellY(p.y)];
            props[count]={{p,angle(yaw*Tau/360),half},kind,size,yaw,first};
            first=++count;
        };
        if(area>=3){
            for(int i=0;i<11;++i)for(int j=-6;j<=6;++j){
                const int offset=(i*7+j*5+a.plan)%11;
                const V at={-176.f+i*18.f,j*17.f+(i%2?3.f:-3.f)};
                switch(area){
                case 3:
                    if(offset<2)place(at,GroveKind::Lodge,{2.48f,3.15f},1.36f,90);
                    for(int n=0;n<3;++n)place(at+V{n*4.7f+2,6.f-n*1.8f},GroveKind::Cedar,{.62f,.62f},1,21);
                    break;
                case 4:case 7:case 10:
                    if(offset<4)place(at,GroveKind::Lodge,{2.48f,3.15f},1.36f,area==7?36.f:0.f);
                    else place(at,GroveKind::Rampart,{.55f,2.7f},1,offset%2?90.f:0.f);
                    for(int s:{-1,1})place(at+V{5.3f*s,6.f},GroveKind::Cedar,{.62f,.62f},1,0);
                    break;
                case 5:
                    if(!offset)place(at,GroveKind::Lodge,{2.48f,3.15f},1.36f,float(90*(i%4)));
                    for(int n=0;n<5;++n)place(at+V{2.44f*n,-2.5f},GroveKind::Headstone,{.38f,.55f},1,0);
                    break;
                default:
                    if(offset<2)place(at,GroveKind::Rampart,{.55f,2.7f},1,float((i+offset)*41));
                    break;
                }
            }
        }else if(study==3){
            // Two broken courtyards with opposing porches and a burial ground.
            for(V centre:{V{-138,12},V{-57,-27},V{-86,88}}){
                for(int sign:{-1,1}){
                    const float yaw=sign*90.f+(sign<0?14.f:-7.f);
                    const float scale=sign<0?.87f:1.f;
                    place(centre+V{sign<0?2.f:5.f,9.f*sign},GroveKind::Lodge,{2.48f*scale,3.15f*scale},1.36f*scale,yaw);
                    place(centre+V{-6.f,6.f*sign},GroveKind::Rampart,{.55f,2.7f},1,0);
                }
                place(centre+V{11,0},GroveKind::Rampart,{.55f,2.7f},1,0);
            }
            for(int row=0;row<3;++row)for(int j=-3;j<=3;++j)if(j&&j+row!=-2)
                place({-25.f+row*2.8f,-13.f+2.65f*j},GroveKind::Headstone,{.38f,.55f},1,0);
        }
        // Integer stream independent of loot / combat. Irregular small copses,
        // broad meadows, sparse drowned willows around pools.
        uint32_t state=151714u;
        if(area>=3||a.plan!=CrossingPlan)state+=uint32_t(key+1)*0x870735efu;
        auto draw=[&](){state=1664525u*state+1013904223u;return float(state>>8)/16777216.f;};
        for(int i=0;i<2450;++i){
            const V p={-189+209*draw(),-117+234*draw()};
            const float patch=std::sin(p.x*.114f)+std::sin(p.y*.152f)+.7f*std::cos(.2f*p.x+.17f*p.y);
            const float rate=study==1?.46f+.34f*patch:study==2?(depth(p)<7?.22f:.042f):.18f+.18f*patch;
            constexpr float density[]={.0f,.0f,.0f,.22f,.18f,.24f,.25f,.25f,.46f,.33f,.23f,.38f};
            if(draw()>(area<3?rate:density[area]+.141f*patch))continue;
            const float size=.66f+.37f*draw();
            auto kind=study==2?(draw()<.48f?GroveKind::Dead:GroveKind::Willow):
                draw()<.58f?GroveKind::Cedar:GroveKind::Willow;
            if(area>=3)kind=draw()<(area==3?.87f:.55f)?GroveKind::Cedar:GroveKind::Willow;
            place(p,kind,{.62f*size,.62f*size},size,draw()*360);
        }
    }
};
template<size_t Key>
const CrossingGround& cachedProvince(){
    static const CrossingGround result{int(Key/ProvinceRoutes)%3+1,int(Key)};
    return result;
}
template<size_t... Keys>
const CrossingGround& selectProvince(int key,std::index_sequence<Keys...>){
    using Lookup=const CrossingGround& (*)();
    static constexpr Lookup table[]={&cachedProvince<Keys>...};
    return table[key]();
}
const CrossingGround& crossingLand(const Act& a){
    const int key=provinceKey(a);
    if(key>=0)return selectProvince(key,std::make_index_sequence<ProvinceKeys>{});
    const int study=crossing(a);
    if(study==1){static const CrossingGround forest(1);return forest;}
    if(study==2){static const CrossingGround marsh(2);return marsh;}
    static const CrossingGround mixed(3);return mixed;
}
}
std::span<const GroveObject> groveObjects(const Act& a){
    if(!crossing(a))return {};
    const auto& g=crossingLand(a);
    return {g.props,size_t(g.count)};
}
float crossingDepth(const Act& a,V p){return crossingLand(a).depth(p);}
