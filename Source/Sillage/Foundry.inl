// Stable, engine-independent item rolls. Never consume the combat or card streams.
int modLimit(int q){return q==4?2:q;}
int modMin(int t){constexpr int bounds[]={4,8,13,19,26,33};return bounds[5-t];}
int modMax(int t){return modMin(t-1)-1;}
int modTier(int v){return v>=26?1:v>=19?2:v>=13?3:v>=8?4:5;}
bool allowsMod(int slot,int code){
    if(slot<0||slot>=6||code<0||code>=120)return false;
    // Each condition has five damage channels and five recovery channels.
    // Weapons and jewelry are flexible. Armour excludes one condition in four.
    return slot==0||slot>=4||((code/10+slot)%4)!=0;
}
static bool fitsLine(const Inscription& list,int slot,int code){
    if(!allowsMod(slot,code))return false;
    for(auto x:list.lines)if(x&&((x>>8)-1)==code)return false;
    return true;
}
static bool validLines(const Inscription& list,int slot,int q){
    for(int j=0;j<6;++j){
        int x=list.lines[j];if(!x)continue;
        int code=(x>>8)-1;
        if(j%3>=modLimit(q)||!allowsMod(slot,code)||((code%10>=5)!=(j>=3))||(x&255)<4||(x&255)>32)return false;
        for(int k=0;k<j;++k)if((list.lines[k]>>8)==(x>>8))return false;
    }
    return true;
}
bool Imprint::sound(const Loadout& gear)const{
    if(schema>1)return false;
    for(int i=0;i<Slots;++i)if(!validLines(slots[i],i,schema?grade(gear.pieces[i]):0))return false;
    return true;
}
struct StampDice {
    uint32_t seed;
    int pick(int n){seed=scramble(seed+0x9e3779b9u);return int(seed%uint32_t(n));}
    int value(int tier){return modMin(tier)+pick(modMax(tier)-modMin(tier)+1);}
    uint16_t draw(const Inscription& list,int slot,int j,int quality){
        int pool[60],n=0;
        for(int i=0;i<120;++i)if((i%10>=5)==(j>=3)&&fitsLine(list,slot,i))pool[n++]=i;
        const int code=pool[pick(n)],r=pick(100)+quality*2;
        return uint16_t(((code+1)<<8)|value(r>=102?1:r>=90?2:r>=68?3:r>=35?4:5));
    }
};
Inscription rollMods(int slot,int q,uint32_t seed){
    StampDice dice{seed};Inscription result;
    for(int j=0;j<6;++j)if(j%3<modLimit(q)&&(j==0||dice.pick(100)<72))
        result.lines[j]=dice.draw(result,slot,j,q);
    return result;
}
void Arsenal::identify(int i,uint32_t seed){
    auto& m=wardrobe.items[i];m={};m.serial=wardrobe.next++;
    const auto c=at(i);
    m.traits=rollMods(gearSlotOf(c.index),grade(c.piece),seed?seed:(m.serial*277u+c.piece));
}
void Arsenal::prepare(){
    if(wardrobe.schema)return;
    wardrobe=Wardrobe{};wardrobe.schema=1;
    for(int i=0;i<capacity();++i)if(at(i).piece)identify(i,0);
    for(int i=160;i<166;++i)if(at(i).piece){
        identify(i,0);
        for(auto& sets:wardrobe.outfits)sets[0][i-160]=wardrobe.items[i].serial;
    }
    // Six legacy worn slots can outlive a full 160-slot vault. Never discard them.
    reclaim();
}
void Arsenal::reclaim(){
    if(!wardrobe.schema)return;
    for(int i=160;i<166;++i)if(worn[i-160]){
        const int free=emptyCell();if(free<0)return;
        const auto c=at(i);cellAt(free)=c;piece(c.index)=0;worn[i-160]=0;
        std::swap(wardrobe.items[i],wardrobe.items[free]);
    }
}
int Arsenal::locate(uint32_t serial)const{
    if(serial)for(int i=0;i<166;++i)if(wardrobe.items[i].serial==serial)return i;
    return -1;
}
int Arsenal::equipped(int hero,int slot)const{
    if(hero<0||hero>=NPilots||slot<0||slot>=6)return -1;
    if(!wardrobe.schema)return worn[slot]?160+slot:-1;
    return locate(wardrobe.outfits[hero][wardrobe.active[hero]][slot]);
}
bool Arsenal::protectedCopy(int i)const{
    if(i<0||i>=capacity())return true;
    const auto& m=wardrobe.items[i];
    if(m.flags)return true;
    if(m.serial)for(const auto& sets:wardrobe.outfits)for(const auto& set:sets)
        for(auto id:set)if(id==m.serial)return true;
    return false;
}
bool Arsenal::assign(int hero,int cell,int slot){
    if(!wardrobe.schema||hero<0||hero>=NPilots||slot<0||slot>=Slots)return false;
    if(cell!=-1&&(!at(cell).piece||gearSlotOf(at(cell).index)!=slot))return false;
    auto& ref=wardrobe.outfits[hero][wardrobe.active[hero]][slot];
    ref=cell<0?0:wardrobe.items[cell].serial;
    return true;
}
Loadout Arsenal::kit(int hero)const{
    Loadout kit;
    for(int slot=0;slot<6;++slot)kit.pieces[slot]=at(equipped(hero,slot)).piece;
    return kit;
}
Imprint Arsenal::imprint(int hero)const{
    Imprint out;out.schema=wardrobe.schema;
    for(int slot=0;slot<6;++slot){
        int i=equipped(hero,slot);
        if(i>=0)out.slots[slot]=wardrobe.items[i].traits;
    }
    return out;
}
bool Arsenal::consistent()const{
    const auto& w=wardrobe;
    if(!w.schema)return true;
    if(w.schema!=1||!w.next)return false;
    for(int i=0;i<166;++i){
        if(i>=160&&worn[i-160]>6)return false;
        auto c=at(i);const auto& m=w.items[i];
        if(bool(c.piece)!=bool(m.serial))return false;
        if(!m.serial)continue;
        if(c.index>=PieceCount||m.serial>=w.next||locate(m.serial)!=i||m.flags>3||m.seal>6||m.chosen>6||
            (m.seal&&!m.traits.lines[m.seal-1])||(m.chosen&&!m.traits.lines[m.chosen-1])||
            !validLines(m.traits,gearSlotOf(c.index),grade(c.piece)))return false;
    }
    for(auto a:w.active)if(a>2)return false;
    for(const auto& sets:w.outfits)for(const auto& set:sets)for(int j=0;j<6;++j)if(set[j]){
        const int cell=locate(set[j]);
        if(cell<0||gearSlotOf(at(cell).index)!=j)return false;
    }
    return true;
}
bool Arsenal::canInscribe(int i,int code)const{
    const auto c=at(i);if(!c.piece||code<0||code>=120)return false;
    const auto& m=wardrobe.items[i];if(m.chosen||!fitsLine(m.traits,gearSlotOf(c.index),code))return false;
    int start=code%10>=5?3:0;
    for(int j=start;j<start+modLimit(grade(c.piece));++j)if(!m.traits.lines[j])return true;
    return false;
}
int Arsenal::craftPrice(int i,int action,int target)const{
    auto c=at(i);if(!c.piece||!wardrobe.schema||action<0||action>=7)return 0;
    const auto& m=wardrobe.items[i];if(m.flags&2)return 0;
    int q=grade(c.piece),free=0,used=0;
    for(int j=0;j<6;++j)if(j%3<modLimit(q)){
        if(!m.traits.lines[j])++free;
        else if(m.seal!=j+1)++used;
    }
    switch(action){
    case 0:return roll(c.piece)<6+4*q?6+2*roll(c.piece):0;
    case 1:return free?120:0;
    case 2:return used?170:0;
    case 3:return used?65:0;
    case 4:return used?95:0;
    case 5:return canInscribe(i,target)?220:0;
    case 6:return !m.seal&&target>=0&&target<6&&m.traits.lines[target]?150:0;
    default:return 0;
    }
}
bool Arsenal::craft(int i,int op,int target,int& coins,uint32_t revision){
    int fee=craftPrice(i,op,target);
    if(!fee||coins<fee||wardrobe.revision!=revision)return false;
    auto c=at(i);auto& m=wardrobe.items[i];auto& a=m.traits;
    StampDice dice{m.serial*31337u+revision};int indices[6],n=0;
    int slot=gearSlotOf(c.index),q=grade(c.piece);
    for(int j=0;j<6;++j)if(j%3<modLimit(q)&&m.seal!=j+1&&bool(a.lines[j])==(op!=1))indices[n++]=j;
    switch(op){
    case 0:if(!work(i,false,coins))return false;break;
    case 1:{int j=indices[dice.pick(n)];a.lines[j]=dice.draw(a,slot,j,q);break;}
    case 2:
        if(m.chosen!=m.seal)m.chosen=0;
        for(int k=0;k<n;++k)a.lines[indices[k]]=0;
        for(int k=0;k<n;++k)a.lines[indices[k]]=dice.draw(a,slot,indices[k],q);
        break;
    case 3:{int j=indices[dice.pick(n)];a.lines[j]=0;if(m.chosen==j+1)m.chosen=0;break;}
    case 4:for(int k=0;k<n;++k){auto& x=a.lines[indices[k]];x=uint16_t((x&0xff00)|dice.value(modTier(x&255)));}break;
    case 5:{
        int j=target%10>=5?3:0;while(a.lines[j])++j;
        m.chosen=uint8_t(j+1);a.lines[j]=uint16_t(((target+1)<<8)|dice.value(2));break;
    }
    case 6:m.seal=uint8_t(target+1);break;
    }
    if(op)coins-=fee;
    ++wardrobe.revision;
    return true;
}
