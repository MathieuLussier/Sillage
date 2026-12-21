int localProvince()const{
    const int code=r.campaign.place();
    return flight::chapterActive(code)&&flight::province(r.act)==code?code:-1;
}
FString arcCause(int typeId,int code)const{
    if(flight::chapterActive(code)){
        if(typeId==20)return arcGuardian(code);
        if(typeId==4)return arcCreature(code);
        if(typeId==16)return arcLieutenant(code);
        if(typeId==11)return arcVault(code);
        if(typeId==18)return arcEvent(code);
    }
    return typeId>=0&&typeId<flight::NTypes?fr(flight::Types[typeId]):FString();
}
FString arcLastHit(int typeId)const{
    for(int line6=0;line6<u.chronicle.count;++line6){
        const auto& event=u.chronicle.record[line6];
        if(event.loss<=0)continue;
        if(event.foe==typeId)return arcCause(typeId,event.chapterCode);
        break;
    }
    return arcCause(typeId,typeId==20?r.campaign.ruler():-1);
}
