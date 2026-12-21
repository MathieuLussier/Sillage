#pragma once
#include "Flight.h"
#include "OfferReadouts.h"

namespace flight {
// Optional per-profile presets. Keep the canonical 27-bit trees, including the
// three school selectors. Zero means the slot has not been written yet.
struct TalentBuilds {
    static constexpr int Count=3;
    int mask[NPilots][Count]{};

    bool sound()const{
        for(const auto& hero:mask)for(int tree:hero)
            if(!legalTree(tree)||traitSpent(tree)>MaxTraining)return false;
        return true;
    }
    bool store(const Profile& profile,int hero,int slot){
        if(slot<0||slot>=Count||!canTrain(profile,hero)||!profile.talents[hero]||
            !validTraining(training(profile,hero)))return false;
        mask[hero][slot]=profile.talents[hero];
        return true;
    }
    bool available(const Profile& profile,int hero,int slot)const{
        if(slot<0||slot>=Count||!canTrain(profile,hero))return false;
        const int tree=mask[hero][slot];
        if(!tree||!legalTree(tree))return false;
        auto kit=training(profile,hero);
        kit.talents=tree;
        return validTraining(kit);
    }
    bool apply(Profile& profile,int hero,int slot)const{
        if(!available(profile,hero,slot))return false;
        profile.talents[hero]=mask[hero][slot];
        return true;
    }
};

// Capture both design and roll. Never dismantle a replacement or an equipped
// item, even if the vault changed between selection and confirmation.
struct DismantleList {
    Arsenal::Copy selected[160]{};
    uint32_t identity[160]{};
    bool toggle(const Arsenal& bag,int cell){
        if(cell<0||cell>=160||cell>=bag.capacity())return false;
        auto& entry=selected[cell];
        if(entry.piece){entry={};return true;}
        if(bag.protectedCopy(cell))return false;
        identity[cell]=bag.wardrobe.items[cell].serial;entry=bag.at(cell);
        return entry.piece!=0;
    }
    void selectGrade(const Arsenal& bag,int rarity){
        *this={};
        for(int i=0;i<bag.capacity();++i){
            const auto item=bag.at(i);
            if(item.piece&&grade(item.piece)==rarity)toggle(bag,i);
        }
    }
    int count()const{
        int n=0;
        for(const auto& entry:selected)n+=entry.piece!=0;
        return n;
    }
    // Calculate the actual credit with the same cap as single-item salvage.
    int quote(const Arsenal& bag,int coins)const{
        if(coins<0||coins>1000000000||!bag.sound())return -1;
        int total=0;
        for(int i=0;i<160;++i)if(selected[i].piece){
            auto current=bag.at(i);
            if(bag.protectedCopy(i)||identity[i]!=bag.wardrobe.items[i].serial||current.piece!=selected[i].piece||current.index!=selected[i].index)return -1;
            total+=4+6*grade(current.piece);
        }
        return total>1000000000-coins?1000000000-coins:total;
    }
    bool apply(Arsenal& bag,int& coins)const{
        const int total=quote(bag,coins);
        if(total<=0)return false;
        for(int i=0;i<160;++i)if(selected[i].piece){bag.cellAt(i)={};bag.wardrobe.items[i]={};}
        bag.reclaim();
        coins+=total;
        return true;
    }
};
}
