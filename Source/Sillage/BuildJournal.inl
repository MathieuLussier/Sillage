// Selection and scroll position are local to this overlay. Rows either
// describe the live effects or replay an individual entry, never both.
FString source6(const flight::ChoiceEntry& e,bool cumulative6)const{
    if(!e.chapter())return lang(TEXT("Unknown origin"),TEXT("Origine inconnue"));
    const TCHAR* kinds[]={
        lang(TEXT("Level up"),TEXT("Montée de niveau")), lang(TEXT("Side quest"),TEXT("Quête annexe")),
        lang(TEXT("Mini-boss"),TEXT("Mini-boss")),lang(TEXT("Dungeon"),TEXT("Donjon")),
        lang(TEXT("Oath bonus"),TEXT("Bonus de serment"))};
    const FString origin6=cumulative6?lang(TEXT("Since Act "),TEXT("Depuis l’acte ")):lang(TEXT("Taken in Act "),TEXT("Pris à l’acte "));
    return origin6+numeral(e.chapter())+TEXT("   ·   ")+lang(TEXT("Lv. "),TEXT("Niv. "))+num(e.level)+
        TEXT("   ·   ")+kinds[e.source()];
}
void readBuild(){
    using E=flight::ChoiceEntry;
    const auto& path6=r.campaign;
    const bool preparing=u.atHalt();
    const int priorTab6=u.buildAct;
    const int gearTab=path6.chapter+1;
    const int nTabs=gearTab+1;
    backdrop();
    box(-x0,-y0,1600+2*x0,900+2*y0,opacity(ink,.88f));
    crest(102,72,32,gilding);
    title(lang(TEXT("My build"),TEXT("Mon build")),161,74,47,pearl,0,545);
    progressBar(849,59,655);
    if(dx){u.buildAct=(u.buildAct+nTabs+dx)%nTabs;u.buildLine=u.buildOffset=0;}
    for(int i=0;i<nTabs;++i){
        const float step=1432.f/nTabs;
        const float x=84+i*step;
        const auto caption=i==0?FString(lang(TEXT("Active"),TEXT("Actifs"))):
            i==gearTab?FString(lang(TEXT("Loadout"),TEXT("Tenue"))):chapterText(i);
        actionFace(x,139,step-10,53,caption,i==u.buildAct,i==u.buildAct?jade:brass);
        if(hit(x,139,step-10,53)){u.buildAct=i;u.buildLine=u.buildOffset=0;}
    }
    const bool kitView=u.buildAct==gearTab;
    const bool all=!u.buildAct;
    if(!u.cardPreview)u.cardPreview=MakeShared<flight::Run>();
    auto& next6=*u.cardPreview;next6=r;
    bool comparing=false;int preferredSlot=-1;
    if(preparing){
        auto preview6=u.lobby.proposal;
        if(u.page==Page::Armory&&u.vaultTab==0&&u.selectedItem>=0&&u.selectedItem<166){
            auto rack=u.collection.rack;
            const auto& selected6=rack.at(u.selectedItem);
            if(selected6.piece&&rack.assign(r.pilot,u.selectedItem,flight::gearSlotOf(selected6.index))){
                const auto trial=flight::prepare(p,rack,r.pilot);
                preview6.gear=trial.gear;preview6.imprint=trial.imprint;
                FMemory::Memcpy(preview6.copies,trial.copies,sizeof(trial.copies));comparing=true;preferredSlot=flight::gearSlotOf(selected6.index);
            }
        }
        flight::previewPreparation(next6,preview6);
    }
    if(kitView&&comparing&&u.buildAct!=priorTab6)u.buildLine=preferredSlot;
    int otherSources=0;
    if(u.lobby.playing)for(int i=0;i<4;++i)if(i!=u.lobby.seat&&(u.lobby.mask&(1<<i)))
        otherSources|=u.lobby.party[i].pose.elements;
    struct Row6 {E item;int special=0;};
    TArray<Row6,TInlineAllocator<100>> list;
    if(all){
        list.Add(Row6{{},1});list.Add(Row6{{},2});
        auto active=[&](E::Kind kind,int id,int rank){
            if(!rank)return;
            E entry{0,uint8(id),uint8(rank),kind,0};
            for(int i=0;i<path6.size;++i)if(path6.journal[i].kind==kind&&path6.journal[i].id==id){
                entry.origin=path6.journal[i].origin;entry.level=path6.journal[i].level;break;
            }
            list.Add(Row6{entry});
        };
        if(r.spec)active(E::Specialization,r.spec-1,1);
        if(r.path)active(E::EvolutionPath,r.path-1,1);
        if(r.pending)active(E::Oath,r.pending,1);
        for(auto passive:r.resonance.passives)if(passive)active(E::Passive,passive,1);
        for(int i=0;i<flight::CardCount;++i)active(E::Card,i,r.stack(i));
    }else if(kitView){
        for(int i=0;i<flight::Slots;++i)list.Add(Row6{{},3+i});
        for(int i=0;i<flight::Houses;++i)list.Add(Row6{{},9+i});
        for(int i=0;i<flight::TraitCount;++i)if((r.talents|next6.talents)&(1<<i))list.Add(Row6{{},12+i});
    }else for(int i=0;i<path6.size;++i){
        const auto entry=path6.journal[i];
        if(entry.chapter()==u.buildAct||(!entry.chapter()&&u.buildAct==1))list.Add(Row6{entry});
    }
    auto talent6=[&](const flight::Run& h,int node,bool name){
        const int book=flight::school(h.talents,node%3);
        if(!book){
            const auto& t=flight::traitText(h.pilot,node);
            return name?fr(t.name):bindActions(fr(t.desc),h.pilot);
        }
        const int event=flight::catalyst(node%3,book),rule=flight::lesson(h.pilot,event,node/3);
        const auto& text=flight::lessonText(rule,useEnglish);
        if(name)return FString(UTF8_TO_TCHAR(text.name));
        FString desc=UTF8_TO_TCHAR(text.desc);
        desc.ReplaceInline(TEXT("{n}"),*measure(flight::lessonMagnitude(rule,event,node/3)));
        const FString triggers[]={lang(TEXT("Weapon crit"),TEXT("Critique d’arme")),lang(TEXT("Every sixth kill"),TEXT("Chaque 6e élimination")),
            lang(TEXT("Dodge"),TEXT("Esquive")),lang(TEXT("When hit"),TEXT("Coup subi")),fr(flight::Powers[h.pilot].name),fr(flight::Skills[h.pilot].name)};
        return triggers[event]+TEXT("   ·   ")+bindActions(desc,h.pilot);
    };
    auto details6=[&](const Row6& row,FString& name,FString& desc,FString& metric,int& sign){
        const auto& entry=row.item;
        const int id=entry.id;
        const int n=row.special;
        sign=GlyphSeal;
        if(n==1){
            name=fr(flight::Powers[r.pilot].name);
            metric=decimal(flight::powerDelay(r),2)+TEXT(" s");return;
        }
        if(n==2){
            name=fr(flight::Skills[r.pilot].name);
            metric=decimal(flight::techniqueDelay(r),2)+TEXT(" s");return;
        }
        if(n>=12){
            const int node=n-12;
            const bool before=(r.talents&(1<<node))!=0,after=(next6.talents&(1<<node))!=0;
            const auto& hero=after?next6:r;
            name=talent6(hero,node,true);desc=talent6(hero,node,false);
            sign=talentMark(r.pilot,flight::school(hero.talents,node%3),node);
            metric=before&&after?FString(lang(TEXT("Talent"),TEXT("Talent"))):after?TEXT("+"):TEXT("−");
            if(before&&after&&flight::school(r.talents,node%3)!=flight::school(next6.talents,node%3))
                metric=talent6(r,node,true)+TEXT(" → ")+name;
            return;
        }
        if(n>=9){
            const int family=n-8;
            const auto a=flight::setCount(r.gear,family),b=flight::setCount(next6.gear,family);
            name=FString(lang(TEXT("Set "),TEXT("Panoplie ")))+numeral(family);
            for(int t:{2,4}){
                const auto prefix=(a>=t)==(b>=t)?b>=t?TEXT("✓"):TEXT("·"):b>=t?TEXT("+"):TEXT("−");
                desc+=FString(prefix)+TEXT(" ")+num(t)+TEXT("   ")+setText(family,t,r.pilot)+TEXT("  ");
            }
            metric=num(a)+TEXT(" → ")+num(b);return;
        }
        if(n>=3){
            const int slot=n-3;
            auto identify6=[&](const flight::Run& h){
                const int design=flight::design(h.gear.pieces[slot]);
                return design?pieceName(flight::gearIndex(slot,design))+TEXT("  #")+num(int(h.campaign.copies[slot])):
                    FString(lang(TEXT("Empty"),TEXT("Vide")));
            };
            const auto& h=next6;
            name=gearSlot(slot);
            metric=identify6(r);
            if(identify6(next6)!=metric)metric+=TEXT(" → ")+identify6(next6);
            const auto design=flight::design(h.gear.pieces[slot]);
            if(design){
                const auto model=flight::gearIndex(slot,design);
                const bool legend=flight::legendary(h.gear,slot);
                desc=pieceEffect(model,legend,h.pilot);
                if(legend)desc+=TEXT(" ")+legendaryText(model,h.pilot);
            }
            return;
        }
        if(entry.kind==E::Card){
            name=fr(cardInfo(id).name);sign=cardMark(r.pilot,id);
            desc=effectAt(r,id,entry.rank,false);
            FString value;
            const auto amount=rankLine(id,entry.rank,false,&value);
            metric=value+TEXT("   ")+amount;
            if(id==58&&all)metric+=TEXT("   ·   ")+num(r.stack(id)-r.rules.spent)+lang(TEXT(" left"),TEXT(" restantes"));
        }else if(entry.kind==E::Passive){
            name=passiveName(id);desc=passiveEffect(id);metric=lang(TEXT("Passive"),TEXT("Passif"));
            if(id<=int(UE_ARRAY_COUNT(PassiveMarks)))sign=PassiveMarks[id-1];
        }else{
            const auto& text=entry.kind==E::Specialization?flight::Calls[r.pilot][id]:
                entry.kind==E::EvolutionPath?flight::Paths[r.pilot][id]:flight::stanceAt(id);
            name=fr(text.name);desc=bindActions(fr(text.desc),r.pilot);
            sign=entry.kind==E::Specialization?CallingMarks[r.pilot][id]:
                entry.kind==E::EvolutionPath?PathMarks[r.pilot][id]:OathMarks[id];
            metric=entry.kind==E::Specialization?lang(TEXT("Specialization"),TEXT("Spécialisation")):
                entry.kind==E::EvolutionPath?lang(TEXT("Evolution"),TEXT("Évolution")):lang(TEXT("Oath"),TEXT("Serment"));
        }
    };
    // Match the two action dials in combat. The same shape must survive
    // switching from the list to the larger detail and back to the HUD.
    auto ability6=[&](float cx,float cy,float zoom,int cast,Color tone){
        TGuardValue<float> journalScale6(scale,scale*zoom);
        TGuardValue<float> journalX6(x0,(x0+cx)/zoom-cx);
        TGuardValue<float> journalY6(y0,(y0+cy)/zoom-cy);
        skillPortrait(cx,cy,cast,r.pilot,tone,true);
    };
    const int visible=7;
    const int total=list.Num();
    if(total){
        u.buildLine=(u.buildLine+dy+total)%total;
        u.buildOffset=FMath::Clamp(u.buildOffset,FMath::Max(0,u.buildLine+1-visible),u.buildLine);
    }
    label(all?lang(TEXT("Current powers"),TEXT("Pouvoirs actuels")):kitView?lang(TEXT("Equipment and talents"),TEXT("Équipement et talents")):
        lang(TEXT("Confirmed choices"),TEXT("Choix confirmés")),89,237,24,gilding,0,477);
    label(num(total?1+u.buildLine:0)+TEXT(" / ")+num(total),678,237,20,fog,1,110);
    for(int i=u.buildOffset;i<FMath::Min(total,u.buildOffset+visible);++i){
        const float y=269+71*(i-u.buildOffset);
        if(hit(84,y,610,65))u.buildLine=i;
        const auto& row=list[i];
        const bool selected6=i==u.buildLine;
        const bool hot=over(84,y,610,65);
        FString name,desc,metric;int sign;
        details6(row,name,desc,metric,sign);
        tablet(84,y,610,65,selected6?azure:deep,selected6?jade:hot?gilding:steel);
        if(selected6)diamond(90,y+33,5,jade);
        if(row.special==1||row.special==2)ability6(127,y+33,1,row.special,selected6?jade:amber);
        else if(row.special>=3&&row.special<9)slotBadge(127,y+33,18,row.special-3,amber);
        else choiceSeal(127,y+33,23,sign,r.pilot,selected6?jade:amber);
        label(name,168,y+32,22,pearl,0,355);
        const auto rank=row.item.rank;
        const bool isCard=!row.special&&row.item.kind==E::Card;
        label(isCard?FString(lang(TEXT("Rank "),TEXT("Rang ")))+num(rank):row.special?metric:lang(TEXT("Taken"),TEXT("Acquis")),
            674,y+32,18,selected6?jade:fog,1,135);
    }
    tablet(724,222,790,542,opacity(deep,.92f),brass);
    if(total){
        const auto& row=list[u.buildLine];
        const auto& e=row.item;
        FString name,desc,metric;int sign;
        details6(row,name,desc,metric,sign);
        if(row.special==1||row.special==2)ability6(810,305,2,row.special,gilding);
        else if(row.special>=3&&row.special<9)slotBadge(810,305,37,row.special-3,gilding);
        else choiceSeal(810,305,46,sign,r.pilot,gilding);
        title(name,888,283,35,pearl,0,584);
        const FString caption=row.special?kitView?comparing?lang(TEXT("Preview only"),TEXT("Aperçu sans validation")):
            lang(TEXT("Loadout bonuses"),TEXT("Bonus de préparation")):lang(TEXT("Class ability"),TEXT("Capacité de classe")):
            all&&!e.chapter()&&e.kind==E::Card&&flight::classArt(e.id)&&!path6.levels[e.id-flight::NPerks]?
                lang(TEXT("Talent bonus"),TEXT("Bonus de talent")):*source6(e,all);
        label(caption,888,333,21,fog,0,581);
        line({760,382},{1478,382},steel);
        if(row.special==1||row.special==2){
            // The list states the active interval. The detail uses the
            // combat guide's live rules, including the earned focus ranks.
            const bool primary6=row.special==1;
            const auto lesson6=explain(r,flight::powerStats(r));
            const auto& action6=primary6?lesson6.primary:lesson6.shift;
            desc=action6.effect;
            metric=FString(lang(TEXT("Cooldown   "),TEXT("Recharge   ")))+metric;
            label(action6.aim,1472,423,21,fog,1,398);
            label(action6.fact,761,638,21,gilding,0,709);
            if(preparing){
                const float current6=primary6?flight::powerDelay(r):flight::techniqueDelay(r);
                const float forecast6=primary6?flight::powerDelay(next6):flight::techniqueDelay(next6);
                const auto plan6=comparing?lang(TEXT("If equipped"),TEXT("Si équipé")):
                    lang(TEXT("On departure"),TEXT("Au départ"));
                label(plan6,761,702,23,pearl,0,291);
                label(decimal(current6,2)+TEXT(" s   →   ")+decimal(forecast6,2)+TEXT(" s"),
                    1473,702,24,current6<forecast6?amber:current6>forecast6?jade:fog,1,387);
            }
            label(metric,761,423,23,jade,0,308);
        }else label(metric,761,423,25,jade,0,711);
        cardParagraph(desc,761,465,24,712,149,pearl,0,true,5,r.pilot);
        if(!row.special&&e.kind==E::Card){
            FString ranks;
            for(int i=0;i<path6.size;++i){
                const auto other=path6.journal[i];
                if(other.kind!=E::Card||other.id!=e.id)continue;
                if(!ranks.IsEmpty())ranks+=TEXT("     ");
                ranks+=FString(numeral(other.chapter()))+TEXT(" · ")+lang(TEXT("Rank "),TEXT("Rang "))+num(other.rank);
            }
            if(flight::classArt(e.id)&&path6.levels[e.id-flight::NPerks]<r.stack(e.id))ranks+=lang(TEXT("    + Talent"),TEXT("    + Talent"));
            label(ranks,761,637,21,gilding,0,710);
            const bool available=flight::hasCardSource(r,e.id,otherSources);
            const bool later=flight::hasCardSource(next6,e.id,otherSources);
            const auto state6=available!=later?later?lang(TEXT("+ Trigger available"),TEXT("+ Déclencheur disponible")):
                lang(TEXT("− Trigger lost, card retained"),TEXT("− Déclencheur perdu, carte conservée")):
                available?lang(TEXT("Trigger available"),TEXT("Déclencheur disponible")):
                lang(TEXT("Trigger missing, card retained"),TEXT("Déclencheur absent, carte conservée"));
            label(e.id>=35&&e.id<=39?state6:lang(TEXT("Adventure bonus"),TEXT("Bonus de partie")),761,703,21,later?jade:amber,0,482);
            label(FString(lang(TEXT("Now "),TEXT("Actuel ")))+num(r.stack(e.id))+
                (preparing?TEXT(" → ")+num(next6.stack(e.id)):FString()),1475,703,21,pearl,1,210);
        }else if(kitView){
            label(FString(lang(TEXT("Max HP   "),TEXT("PV max   ")))+decimal(r.maxHp,0)+TEXT(" → ")+decimal(next6.maxHp,0),761,640,22,pearl,0,328);
            label(FString(lang(TEXT("Speed   "),TEXT("Vitesse   ")))+decimal(flight::stride(r),2)+TEXT(" → ")+decimal(flight::stride(next6),2),1119,640,22,pearl,0,357);
            label(FString(lang(TEXT("Power   "),TEXT("Pouvoir   ")))+decimal(flight::powerDelay(r),2)+TEXT(" → ")+decimal(flight::powerDelay(next6),2)+TEXT(" s"),761,701,22,jade,0,328);
            label(FString(lang(TEXT("Dodge   "),TEXT("Esquive   ")))+decimal(flight::dodgeDelay(r),2)+TEXT(" → ")+decimal(flight::dodgeDelay(next6),2)+TEXT(" s"),1119,701,22,jade,0,357);
        }
    }else label(lang(TEXT("No recorded choices for this act."),TEXT("Aucun choix consigné pour cet acte.")),1116,483,23,fog,.5f,688);
    if(total>visible){
        if(link(84,801,197,lang(TEXT("Previous"),TEXT("Précédent"))))u.buildLine=(u.buildLine+total-1)%total;
        if(link(295,801,197,lang(TEXT("Next"),TEXT("Suivant"))))u.buildLine=(u.buildLine+1)%total;
    }
    label(u.padHints?lang(TEXT("D-pad   ·   Tabs and powers"),TEXT("Croix   ·   Onglets et pouvoirs")):
          lang(TEXT("Arrows   ·   Tabs and powers"),TEXT("Flèches   ·   Onglets et pouvoirs")),760,825,20,fog,0,405);
    if(esc||u.key==EKeys::J||u.key==EKeys::F4||u.key==EKeys::Gamepad_Special_Left||
        u.key==EKeys::Gamepad_RightThumbstick||link(1180,799,332,shortcut(TEXT("Esc"),TEXT("B"),lang(TEXT("Back"),TEXT("Retour"))))){
        u.readingBuild=false;u.focus=u.buildReturnFocus;u.key=FKey();u.sound=2;
    }
}
