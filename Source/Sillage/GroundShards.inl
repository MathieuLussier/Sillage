// Authoritative drops. The collector never calls earn() again, so curse
// fractions and kill bonuses are applied once, in the original kill order.
bool ShardPouch::sound()const{
    if(size<0||size>Capacity||collected<0||collected>MaxCounter)return false;
    for(int i=0;i<size;++i){
        const auto& pile=piles[i];
        if(!(len2(pile.p)<=1000000)||pile.amount<=0||pile.amount>MaxCounter)return false;
    }
    return true;
}
void ShardPouch::drop(V p,int amount){
    if(amount<=0)return;
    int at=0;
    float closest=1.e9f;
    for(int i=0;i<size;++i){
        const float d=len2(piles[i].p-p);
        if(d<closest){closest=d;at=i;}
    }
    // Close drops share one model. At capacity preserve the full value
    // without evicting an older pile or consuming a damage-zone slot.
    if(closest<=sq(.85f)||size==Capacity)count(piles[at].amount,amount);
    else piles[size++]={p,amount};
}
