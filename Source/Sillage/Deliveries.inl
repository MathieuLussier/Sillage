const Delivery* Deliveries::find(CampaignId id,int act,int seat)const{
    for(auto it=receipts.rbegin();it!=receipts.rend();++it)
        if(it->id==id&&it->chapter==uint32_t(act)&&it->seat==uint32_t(seat))return &*it;
    return nullptr;
}
Delivery* Deliveries::recent(CampaignId id,int act,int seat){
    return const_cast<Delivery*>(find(id,act,seat));
}
int Deliveries::waiting()const{
    int n=0;
    for(const auto& e:receipts)for(const auto& x:e.finds)n+=x.held!=0;
    return n;
}
static bool parcelValid(Arsenal::Copy copy){
    return copy.index<PieceCount&&design(copy.piece)==gearHouseOf(copy.index)&&validPiece(copy.piece,gearSlotOf(copy.index));
}
bool Deliveries::sound(const Arsenal& a)const{
    uint32_t prior=0;
    for(const auto& e:receipts){
        if(e.edits>3||(e.edits&&(!validTraining(e.plan.skills)||!valid(e.plan.gear)||!e.plan.imprint.sound(e.plan.gear)))||!e.id.live()||e.chapter<1||e.chapter>ActCount||e.seat>3||e.coins<0||e.coins>MaxCounter||e.kills<0||e.kills>MaxCounter||!(e.mask()&16))return false;
        for(const auto& x:e.finds){
            if(!x.copy.piece){if(x.held||x.stamp.serial)return false;continue;}
            if(!parcelValid(x.copy)||x.held>1||x.stamp.serial<=prior||x.stamp.serial>=a.wardrobe.next||
                (x.held&&a.locate(x.stamp.serial)>=0)||x.stamp.flags>3||x.stamp.seal>6||x.stamp.chosen>6||
                !validLines(x.stamp.traits,gearSlotOf(x.copy.index),grade(x.copy.piece)))return false;
            prior=x.stamp.serial;
        }
    }
    return true;
}
int Deliveries::claim(Arsenal& rack){
    int moved=0;
    for(auto& e:receipts)for(auto& x:e.finds)if(x.held){
        const int at=rack.emptyCell();
        if(at<0)return moved;
        rack.cellAt(at)=x.copy;rack.wardrobe.items[at]=x.stamp;
        x.held=0;++rack.wardrobe.revision;++moved;
    }
    return moved;
}
int bankAct(const Run& h,Collection& book,Deliveries& log,int owner){
    const auto& c=h.campaign;
    if(!c.chapter||!c.cleared)return 0;
    if(owner<0||owner>3||owner!=h.act.seat||!(c.roster&(1<<owner))||!campaignSound(h))return -1;
    auto& rack=book.rack;
    int countNew=0;
    // Verify all existing lots before changing anything. The same seed may
    // belong to two different sessions and the same site can pay in each act.
    for(int act=1;act<=c.cleared;++act){
        const auto* old=log.find(c.id,act,owner);
        for(int i=0;i<SiteCount-1;++i){
            const auto w=c.spoils[act-1][i];
            if(old){
                const auto x=old->finds[i].copy;
                if(w.index!=x.index||w.piece!=x.piece)return -1;
            }else countNew+=w.piece!=0;
        }
    }
    if(!countNew)return 0;
    if(!rack.sound()||rack.wardrobe.next>UINT32_MAX-uint32_t(countNew+166))return -1;
    rack.prepare();
    for(int act=1;act<=c.cleared;++act){
        if(log.find(c.id,act,owner))continue;
        Delivery receipt{c.id,uint32_t(act),uint32_t(owner)};
        for(int site=1;site<SiteCount;++site){
            auto& x=receipt.finds[site-1];
            x.copy=c.spoils[act-1][site-1];
            if(!x.copy.piece)continue;
            const auto key=h.seed^(site*131u)^(owner*907u)^((act-1)*0x39bc19adu);
            x.stamp.serial=rack.wardrobe.next++;
            x.stamp.traits=rollMods(gearSlotOf(x.copy.index),grade(x.copy.piece),key?key:x.stamp.serial*277u+x.copy.piece);
            x.held=1;
        }
        log.receipts.push_back(receipt);
    }
    log.claim(rack);
    return countNew;
}
