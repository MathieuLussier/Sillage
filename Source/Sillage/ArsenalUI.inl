const TCHAR* gearSlot(int i)const{
    const TCHAR* slots[]={lang(TEXT("Weapon"),TEXT("Arme")),lang(TEXT("Helm"),TEXT("Casque")),lang(TEXT("Armor"),TEXT("Armure")),
        lang(TEXT("Boots"),TEXT("Bottes")),lang(TEXT("Ring"),TEXT("Anneau")),lang(TEXT("Amulet"),TEXT("Amulette"))};
    return slots[i];
}
const TCHAR* houseName(int i)const{
    const TCHAR* names[]={lang(TEXT("Ember"),TEXT("Braise")),lang(TEXT("Bastion"),TEXT("Bastion")),lang(TEXT("Eclipse"),TEXT("Éclipse"))};
    return names[i==3?2:i];
}
const TCHAR* rarity(int n)const{
    const TCHAR* tiers[]={lang(TEXT("Common"),TEXT("Commun")),lang(TEXT("Uncommon"),TEXT("Inhabituel")),lang(TEXT("Rare"),TEXT("Rare")),lang(TEXT("Epic"),TEXT("Épique")),lang(TEXT("Legendary"),TEXT("Légendaire"))};
    return tiers[FMath::Clamp(n,0,4)];
}
Color rarityColor(int n)const{
    const Color tones[]={pearl,jade,hex(0x63caff),hex(0xc18aff),amber};
    return tones[FMath::Clamp(n,0,4)];
}
FString passiveName(int id)const{
    const auto& item=flight::passiveInfo(id,useEnglish);
    return FString(UTF8_TO_TCHAR(item.name));
}
FString bindActions(FString rule,int hero)const{
    const auto power=fr(flight::Powers[hero].name),skill=fr(flight::Skills[hero].name);
    if(!useEnglish){
        if(FString(TEXT("AEIOUYÂÀÉÈÊÎÔŒ")).Contains(power.Left(1)))rule.ReplaceInline(TEXT("de {power}"),TEXT("d’{power}"));
        if(FString(TEXT("AEIOUYÂÀÉÈÊÎÔŒ")).Contains(skill.Left(1)))rule.ReplaceInline(TEXT("de {technique}"),TEXT("d’{technique}"));
    }
    rule.ReplaceInline(TEXT("{power}"),*power);
    rule.ReplaceInline(TEXT("{technique}"),*skill);
    return rule;
}
FString passiveEffect(int id)const{
    const auto& item=flight::passiveInfo(id,useEnglish);
    return bindActions(UTF8_TO_TCHAR(item.desc),r.pilot);
}
#include "ItemRules.inl"
FString pieceName(int id)const{return itemTitle(id);}
FString pieceEffect(int id,bool leg,int hero)const{
    const int n=flight::pieceMagnitude(id,leg);
    const int variant=id==2&&hero==8?36:id==flight::Reliquary&&hero!=8?38:id;
    FString info=itemRule(variant);
    if(id==5&&hero==4)info+=FString(TEXT(" "))+itemRule(39);
    if(id==2&&hero==7)info+=FString(TEXT(" "))+itemRule(37);
    info.ReplaceInline(TEXT("{n}"),*num(n));
    if(n==1){
        info.ReplaceInline(TEXT("1 Skeletons"),TEXT("1 Skeleton"));
        info.ReplaceInline(TEXT("1 Squelettes"),TEXT("1 Squelette"));
        info.ReplaceInline(TEXT("1 other enemies"),TEXT("1 other enemy"));
        info.ReplaceInline(TEXT("1 autres cibles"),TEXT("1 autre cible"));
    }
    if(id==2){
        info.ReplaceInline(TEXT("{hp}"),*num(3*n));
        info.ReplaceInline(TEXT("{area}"),*num(32*n));
    }else if(id==flight::Reliquary){
        info.ReplaceInline(TEXT("{blast}"),*num(leg?24:16));
        info.ReplaceInline(TEXT("{ward}"),*num(leg?2:1));
        info.ReplaceInline(TEXT("{cap}"),*num(leg?6:3));
    }
    return bindActions(info,hero);
}
FString legendaryText(int id,int hero)const{
    const int index=flight::gearSlotOf(id)*3+(flight::gearHouseOf(id)-1)%3;
    return bindActions(starRule(index==14&&hero!=8?18:index),hero);
}
FString gradeText(int slot,int hero)const{return bindActions(gradeRule(slot),hero);}
FString setText(int group,int required,int hero)const{
    return bindActions(setRule((group-1)*2+int(required==4)),hero);
}
FString gearBonus(int slot,int value,int cap=0){
    const TCHAR* bonus[]={lang(TEXT("% damage"),TEXT(" % de dégâts")),lang(TEXT(" pts Critical Strike Chance"),TEXT(" pts de Coup critique")),lang(TEXT("% damage taken"),TEXT(" % de dégâts reçus")),
        lang(TEXT("% Movement Speed"),TEXT(" % de vitesse de déplacement")),lang(TEXT("% Attack Speed"),TEXT(" % de vitesse d’attaque")),lang(TEXT("% power cooldown"),TEXT(" % de recharge du pouvoir"))};
    const FString sign=slot==5||slot==2?TEXT("−"):TEXT("+");
    FString result=sign+(slot==1?decimal(value*.5f):num(value))+bonus[slot];
    if(cap)result+=FString(lang(TEXT("    •    Max "),TEXT("    •    Max. ")))+sign+(slot==1?decimal(cap*.5f)+TEXT(" pts"):num(cap)+TEXT("%"));
    return result;
}
void slotBadge(float x,float y,float size,int kind,Color tone){
    ring(x,y,size,opacity(tone,.6f),32,0,1.4f);
    auto dot=[&](float a,float b){return XY(x+a*size,y+b*size);};
    auto pen=[&](float a,float b,float c,float d){line(dot(a,b),dot(c,d),tone,size*.104f);};
    switch(kind){
    case 0:
        quad(dot(-.36f,.14f),dot(.35f,-.57f),dot(.62f,-.62f),dot(.55f,-.36f),tone);
        tri(dot(-.36f,.14f),dot(.55f,-.36f),dot(-.15f,.36f),tone);
        pen(-.51f,-.02f,.02f,.51f);pen(-.26f,.26f,-.54f,.54f);
        diamond(x-.54f*size,y+.54f*size,.13f*size,tone);break;
    case 1:
        for(float d:{-1.f,1.f}){
            pen(0,-.61f,.46f*d,-.36f);pen(.46f*d,-.36f,.53f*d,.35f);
            pen(.53f*d,.35f,.19f*d,.56f);pen(.19f*d,.56f,.17f*d,.16f);
            pen(0,.04f,.39f*d,-.08f);
        }
        pen(0,-.58f,0,.35f);break;
    case 2:
        for(float d:{-1.f,1.f}){
            pen(0,-.23f,.26f*d,-.51f);pen(.26f*d,-.51f,.62f*d,-.31f);
            pen(.62f*d,-.31f,.37f*d,-.04f);pen(.37f*d,-.04f,.35f*d,.44f);
            pen(.35f*d,.44f,0,.6f);pen(0,.25f,.33f*d,.03f);
        }
        break;
    case 3:
        pen(-.46f,-.48f,.19f,-.48f);pen(-.34f,-.45f,-.34f,.42f);
        pen(-.34f,.42f,.56f,.42f);pen(.56f,.42f,.51f,.18f);
        pen(.51f,.18f,.12f,-.06f);pen(.12f,-.06f,.12f,-.48f);
        pen(-.34f,-.2f,.13f,-.2f);break;
    case 4:
        ring(x,y+size*.15f,size*.418f,tone,20,0,size*.104f);
        diamond(x,y-size*.43f,size*.266f,tone);break;
    case 5:
        for(float d:{-1.f,1.f})pen(.48f*d,-.52f,0,.06f);
        diamond(x,y+.27f*size,size*.375f,tone);
        diamond(x,y+.27f*size,size*.149f,ink);break;
    }
}
// Match the hero framed in the class technique guide to the lobby and rack.
void fitting(float x,float y,int hero){
    menuFace(hero,x-65,y-65,130);
}
void achievements(){
    backdrop();
    top(lang(TEXT("Achievements"),TEXT("Succès")));
    int ids[flight::NGoals],count=0;
    for(int i=0;i<flight::NGoals;++i)if(actGoals&(1u<<i))ids[count++]=i;
    if(age==0||u.focus<0||u.focus>=count)focus(0);
    nav(count,3);
    label(FString(modeName(true))+TEXT("     •     ")+num(FMath::CountBits(p.goals&actGoals))+TEXT(" / ")+num(count),1505,158,27,jade,1,730);
    for(int i=0;i<count;++i){
        const float x=87+314.f*(i%3),y=245+77.f*(i/3);
        if(hit(x,y,303,67))focus(i);
        const bool on=selected(i,x,y,303,67),earned=(p.goals&(1u<<ids[i]))!=0;
        const Color tone=earned?jade:on?amber:fog;
        tablet(x,y,303,67,on?azure:deep,on?amber:earned?jade:brass);
        if(earned)star(x+30,y+33,16,tone);
        else ring(x+30,y+33,12,brass,6);
        label(fr(flight::Goals[ids[i]].name),x+57,y+34,23,tone,0,232);
    }
    const int id=ids[u.focus];
    const bool earned=(p.goals&(1u<<id))!=0;
    tablet(1043,245,469,279,deep,brass);
    label(earned?SKY_TEXT("ACCOMPLI"):SKY_TEXT("OBJECTIF"),1277,284,20,earned?jade:amber,.5f);
    title(fr(flight::Goals[id].name),1277,337,33,pearl,.5f,411);
    paragraph(goalText(id),
        1277,400,23,404,fog,.5f);
    const bool owned=(u.trophies&1)!=0;
    tablet(1043,543,469,231,deep,brass);
    medallion(1098,597,29,3,owned?jade:brass);
    title(trophyTitle(0),1149,597,28,pearl,0,319);
    label(trophyRule(0),1277,647,22,jade,.5f,420);
    if(owned){
        if(link(1076,692,403,u.charm==1?lang(TEXT("Enter    Remove"),TEXT("Entrée    Retirer")):lang(TEXT("Enter    Equip"),TEXT("Entrée    Équiper")))||accept)request(Action::Charm,0);
    }else label(lang(TEXT("Defeat the guardian to unlock"),TEXT("Battez le gardien pour le débloquer")),1277,717,21,amber,.5f,428);
    label(SKY_TEXT("+ 5 éclats par succès"),562,838,22,amber,.5f,452);
    label(lang(TEXT("Equipment changes apply to new runs."),TEXT("Équipement modifié pour les nouvelles parties.")),1505,838,21,fog,1,622);
    if(back()||u.key==EKeys::H)set(Page::Home);
}
// A purchase goes to the vault. Project the optional equip without mutating
// the real loadout, the saved run or the host's party state.
void compareGear(int hero,int slot,int house,flight::Arsenal::Copy current,flight::Arsenal::Copy item,bool shop,bool store){
    using namespace flight;
    const Arsenal::Copy candidate=store?Arsenal::Copy{}:item;
    previewRun(hero,false);
    const auto change=equipmentSwap(*u.preview,slot,candidate.piece);
    const bool oldLegend=current.piece&&grade(current.piece)==4;
    const bool newLegend=candidate.piece&&grade(candidate.piece)==4;
    const auto hue=rarityColor(grade(item.piece));
    const auto* mode=shop?lang(TEXT("If equipped"),TEXT("Si équipé")):store?lang(TEXT("If stored"),TEXT("Si rangé")):
        current.piece?lang(TEXT("Replacement"),TEXT("Remplacement")):lang(TEXT("If equipped"),TEXT("Si équipé"));
    label(FString(gearSlot(slot))+TEXT("   /   ")+mode,1041,222,19,fog,0,297);
    label(FString(houseName(house))+TEXT("   •   ")+rarity(grade(item.piece)),1495,222,19,hue,1,150);
    const auto empty=lang(TEXT("Empty"),TEXT("Vide"));
    label(current.piece?pieceName(current.index):FString(empty),1040,254,22,current.piece?pearl:fog,0,202);
    arrow(1267,254,1,gilding,7);
    label(candidate.piece?pieceName(candidate.index):FString(empty),1494,254,22,candidate.piece?jade:fog,1,202);
    box(1041,274,455,1,steel);
    auto row=[&](float ty,const TCHAR* name,const FString& from,const FString& to,float improvement){
        label(name,1041,ty,19,fog,0,196);
        label(from,1342,ty,19,pearl,1,99);
        arrow(1361,ty,1,brass,5);
        label(to,1494,ty,19,improvement>0?jade:improvement<0?ember:pearl,1,113);
        box(1041,ty+14,455,1,steel);
    };
    const TCHAR* stats[]={lang(TEXT("Damage"),TEXT("Dégâts")),lang(TEXT("Critical Strike Chance"),TEXT("Chance de Coup critique")),
        lang(TEXT("Damage taken"),TEXT("Dégâts reçus")),lang(TEXT("Move speed"),TEXT("Déplacement")),
        lang(TEXT("Attack Speed"),TEXT("Cadence")),lang(TEXT("Power Cooldown"),TEXT("Recharge du pouvoir"))};
    auto bonus=[&](int value){
        if(!value)return FString(TEXT("—"));
        return FString(slot==2||slot==5?TEXT("−"):TEXT("+"))+measure(slot==1?value*.5f:float(value))+(slot==1?TEXT(" pts"):TEXT("%"));
    };
    const int oldRoll=roll(current.piece),newRoll=roll(candidate.piece);
    row(291,stats[slot],bonus(oldRoll),bonus(newRoll),float(newRoll-oldRoll));
    const TCHAR* totals[]={lang(TEXT("Gear bonus"),TEXT("Bonus d’équipement")),lang(TEXT("Critical Strike · Auto"),TEXT("Coup critique · Auto")),
        lang(TEXT("Reduction"),TEXT("Réduction")),lang(TEXT("Speed"),TEXT("Vitesse")),lang(TEXT("Attacks / s"),TEXT("Attaques / s")),
        lang(TEXT("Cooldown"),TEXT("Recharge"))};
    const float before=change.before.value(slot),after=change.after.value(slot);
    const auto* unit=slot<3?TEXT("%"):slot==3?TEXT(" m/s"):slot==4?TEXT(""):TEXT(" s");
    row(321,totals[slot],measure(before)+unit,measure(after)+unit,slot==5?before-after:after-before);

    const auto oldText=current.piece?pieceEffect(current.index,oldLegend,hero):FString();
    const auto newText=candidate.piece?pieceEffect(candidate.index,newLegend,hero):FString();
    const bool retained=!newText.IsEmpty()&&oldText==newText;
    const int bits=terms(oldText)|terms(newText);
    const int reference=200000+10000*hero+100*item.index+int(current.index);
    const int inspect=focusRune(reference,bits);
    if(inspect){
        tipName=pieceName(item.index);tipBits=inspect;tipX=1267;tipY=451;tipRun=u.preview.Get();
    }
    auto effect=[&](Arsenal::Copy piece,const FString& description,float ty,bool gain){
        if(!piece.piece)return;
        const bool inactive=piece.index==Reliquary&&hero!=8;
        const auto tint=inactive?fog:retained?pearl:gain?jade:ember;
        label(inactive?TEXT("!"):retained?TEXT("="):gain?TEXT("+"):TEXT("−"),1053,ty,24,tint,.5f);
        cardParagraph(description,1074,ty,19,417,50,tint,0,false);
        inspectArea(1040,ty-12,459,60,pieceName(piece.index),terms(description),description,u.preview.Get());
    };
    effect(candidate,newText,355,true);
    if(!retained)effect(current,oldText,candidate.piece?417:355,false);
    if(oldLegend||newLegend){
        const bool kept=oldLegend&&newLegend;
        label(FString(kept?TEXT("=   "):newLegend?TEXT("+   "):TEXT("−   "))+gradeText(slot,hero),1041,474,18,kept?amber:newLegend?jade:ember,0,454);
    }
    box(1041,489,455,1,steel);
    int printed=0;
    auto setRow=[&](int group,int threshold){
        const int count=change.after.families[group-1];
        const auto sign=threshold<0?TEXT("−   "):threshold>0?TEXT("+   "):TEXT("");
        const int goal=threshold?FMath::Abs(threshold):count>=2?4:2;
        const auto tint=threshold<0?ember:threshold>0?jade:count>=goal?pearl:fog;
        label(FString(sign)+houseName(group-1)+TEXT("   ")+num(FMath::Min(count,goal))+TEXT("/")+num(goal)+TEXT("    •    ")+setText(group,goal,hero),1041,505+24*printed++,18,tint,0,453);
    };
    for(int g=1;g<=Houses;++g)if(change.threshold(g))setRow(g,change.threshold(g));
    if(printed<2){
        const int group=house+1;
        if(!change.threshold(group))setRow(group,0);
        if(printed<2){
            const int count=change.after.families[house];
            const int other=change.threshold(group)?6-FMath::Abs(change.threshold(group)):count>=2?2:4;
            label(FString(houseName(house))+TEXT("   ")+num(FMath::Min(count,other))+TEXT("/")+num(other)+TEXT("    •    ")+setText(group,other,hero),1041,529,18,count>=other?jade:fog,0,452);
        }
    }
}
#include "AtelierUI.inl"
