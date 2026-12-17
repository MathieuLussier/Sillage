const TCHAR* gearSlot(int i)const{
    const TCHAR* slots[]={lang(TEXT("Weapon"),TEXT("Arme")),lang(TEXT("Helm"),TEXT("Casque")),lang(TEXT("Armor"),TEXT("Armure")),
        lang(TEXT("Boots"),TEXT("Bottes")),lang(TEXT("Ring"),TEXT("Anneau")),lang(TEXT("Amulet"),TEXT("Amulette"))};
    return slots[i];
}
const TCHAR* houseName(int i)const{
    const TCHAR* names[]={lang(TEXT("Ember"),TEXT("Braise")),lang(TEXT("Bastion"),TEXT("Bastion")),lang(TEXT("Eclipse"),TEXT("Éclipse"))};
    return names[i];
}
const TCHAR* rarity(int n)const{
    const TCHAR* tiers[]={lang(TEXT("Common"),TEXT("Commun")),lang(TEXT("Rare"),TEXT("Rare")),lang(TEXT("Epic"),TEXT("Épique")),lang(TEXT("Legendary"),TEXT("Légendaire"))};
    return tiers[n];
}
FString gearBonus(int slot,int value){
    const TCHAR* bonus[]={lang(TEXT("% damage"),TEXT(" % de dégâts")),lang(TEXT("% critical chance"),TEXT(" % de critique")),lang(TEXT("% defense"),TEXT(" % de défense")),
        lang(TEXT("% speed"),TEXT(" % de vitesse")),lang(TEXT("% attack speed"),TEXT(" % de cadence")),lang(TEXT("% cooldown"),TEXT(" % de recharge"))};
    return FString(slot==5?TEXT("−"):TEXT("+"))+(slot==1?decimal(value*.5f):num(value))+bonus[slot];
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
void arsenal(){
    using namespace flight;
    const auto& bag=u.collection.rack;
    const Loadout worn=u.collection.worn();
    if(age==0){
        u.salvage=-1;u.vaultTab=u.market?2:0;u.market=false;
        u.selectedItem=bag.last?bag.last-1:0;
    }
    int page=u.vaultTab;
    if(u.key==EKeys::Tab)page=(page+1)%4;
    if(hit(480,104,245,49))page=0;
    if(hit(736,104,300,49))page=1;
    if(hit(1048,104,226,49))page=2;
    if(hit(1286,104,222,49))page=3;
    if(page!=u.vaultTab){u.vaultTab=page;u.focus=page==3?FMath::Max(0,u.charm-1):FMath::Max(0,u.collection.latest);u.salvage=-1;}
    if(page==1)armory();
    else{backdrop();top(lang(TEXT("Armory"),TEXT("Armurerie")));}
    auto tab=[&](float x,float w,int j,const TCHAR* name){
        const bool sel=page==j;
        tablet(x,104,w,49,sel?azure:deep,sel||over(x,104,w,49)?jade:brass);
        label(name,x+w/2,129,23,sel?jade:pearl,.5f,w-20);
    };
    tab(480,245,0,lang(TEXT("Equipment"),TEXT("Équipement")));
    tab(736,300,1,lang(TEXT("Enchant & cloak"),TEXT("Enchant. et cape")));
    tab(1048,226,2,stationLabel(haven::Vendor));
    tab(1286,222,3,lang(TEXT("Trophies"),TEXT("Trophées")));
    if(page==1)return;
    if(page==3){trophyPage();return;}
    label(lang(TEXT("Tab   Change section    •    New solo and co-op runs only"),TEXT("Tab   Changer de section    •    Nouvelles parties solo et coop")),1503,183,20,fog,1,912);
    int slot=u.selectedItem/3,house=u.selectedItem%3;
    const int prior=u.selectedItem;
    if(dy)slot=(slot+dy+6)%6;
    if(dx)house=(house+dx+3)%3;
    const Color tones[]={pearl,hex(0x63caff),hex(0xc18aff),amber};
    const Color banners[]={hex(0xff9669),jade,hex(0xc59eff)};
    for(int j=0;j<6;++j){
        float y=244+j*87.f;auto item=worn.pieces[j];
        if(hit(88,y,363,79)){slot=j;house=item?design(item)-1:house;}
        bool on=slot==j;
        tablet(88,y,363,79,on?azure:deep,on?jade:over(88,y,363,79)?amber:brass);
        slotBadge(129,y+40,23,j,item?tones[grade(item)]:fog);
        label(gearSlot(j),171,y+24,24,on?jade:pearl,0,214);
        label(item?FString(houseName(design(item)-1))+TEXT("   •   ")+num(roll(item)):lang(TEXT("Empty"),TEXT("Vide")),171,y+55,20,item?tones[grade(item)]:fog,0,255);
    }
    for(int j=0;j<3;++j){
        float y=244+j*130.f;
        int i=slot*3+j;uint16 piece=bag.vault[i];
        if(hit(468,y,432,119))house=j;
        tablet(468,y,432,119,j==house?azure:deep,j==house?amber:over(468,y,432,119)?jade:brass);
        slotBadge(519,y+59,29,slot,banners[j]);
        title(houseName(j),573,y+27,25,banners[j],0,194);
        if(bag.worn[slot]==j+1)label(lang(TEXT("Equipped"),TEXT("Équipé")),882,y+26,19,jade,1,104);
        label(piece?rarity(grade(piece)):lang(TEXT("Not owned"),TEXT("Non acquis")),573,y+59,20,piece?tones[grade(piece)]:fog);
        if(piece)label(gearBonus(slot,roll(piece)),573,y+90,21,pearl,0,301);
        else label(num(merchantFee(slot))+lang(TEXT(" shards"),TEXT(" éclats")),573,y+90,21,amber);
    }
    int id=u.selectedItem=slot*3+house;
    if(id!=prior||u.time>u.confirmUntil)u.salvage=-1;
    const auto* two=house==0?lang(TEXT("Damage +8%"),TEXT("Dégâts +8 %")):house==1?lang(TEXT("Damage taken −8%"),TEXT("Dégâts reçus −8 %")):lang(TEXT("Power cooldown −8%"),TEXT("Recharge du pouvoir −8 %"));
    const auto* four=house==0?lang(TEXT("Kill   •   Power −0.15 s"),TEXT("Victime   •   Pouvoir −0,15 s")):house==1?lang(TEXT("Dodge   •   +5 shield"),TEXT("Esquive   •   +5 bouclier")):lang(TEXT("Power damage +25%"),TEXT("Dégâts du pouvoir +25 %"));
    int count=setCount(worn,house+1);
    tablet(468,635,432,123,deep,brass);
    label(FString(houseName(house))+TEXT("   •   ")+num(count)+TEXT(" / 6"),490,661,22,banners[house]);
    label(FString(TEXT("2    "))+two,490,699,21,count>=2?jade:fog,0,380);
    label(FString(TEXT("4    "))+four,490,732,21,count>=4?jade:fog,0,380);
    tablet(918,244,594,514,deep,brass);
    uint16 item=bag.vault[id],current=worn.pieces[slot];
    int strength=item?roll(item):(bag.buildings&2?7:4);
    bool equipped=item&&current==item;
    title(FString(gearSlot(slot))+TEXT("   •   ")+houseName(house),1215,293,33,banners[house],.5f,534);
    label(gearBonus(slot,strength),1215,347,29,pearl,.5f,537);
    if(equipped)label(lang(TEXT("Equipped"),TEXT("Équipé")),1215,393,22,jade,.5f);
    else if(current){
        const int delta=strength-roll(current);
        label(FString(lang(TEXT("Equipped    "),TEXT("Équipé    ")))+gearBonus(slot,roll(current))+TEXT("    /    ")+(delta>0?TEXT("+"):TEXT(""))+(slot==1?decimal(.5f*delta):num(delta))+TEXT(" %"),1215,393,21,delta>=0?jade:ember,.5f,530);
    }else label(item?rarity(grade(item)):lang(TEXT("Merchant stock"),TEXT("Stock du marchand")),1215,393,22,amber,.5f);
    const TCHAR* effects[]={lang(TEXT("+25% damage against foes below 30% HP"),TEXT("+25 % de dégâts sur les cibles sous 30 % de PV")),
        lang(TEXT("+25% critical damage"),TEXT("+25 % de dégâts critiques")),lang(TEXT("Dodge grants 3 shield"),TEXT("L’esquive donne 3 de bouclier")),
        lang(TEXT("Dodge cooldown −25%"),TEXT("Recharge de l’esquive −25 %")),lang(TEXT("+25% attack speed at half HP or less"),TEXT("+25 % de cadence à mi-vie ou moins")),
        lang(TEXT("Shift restores 6 HP"),TEXT("Maj rend 6 PV"))};
    const bool leg=item&&grade(item)==3;
    label(leg?lang(TEXT("LEGENDARY   •   ACTIVE WHEN EQUIPPED"),TEXT("LÉGENDAIRE   •   ACTIF SI ÉQUIPÉ")):
        lang(TEXT("UNLOCKS AT LEGENDARY"),TEXT("DÉBLOCAGE AU RANG LÉGENDAIRE")),1215,451,19,leg?amber:fog,.5f,527);
    illuminated(effects[slot],1215,484,22,530,leg?pearl:fog,.5f);
    const auto note=FString(leg?lang(TEXT("Legendary effect   "),TEXT("Effet légendaire   ")):lang(TEXT("At legendary rank   "),TEXT("Au rang légendaire   ")))+effects[slot];
    inspectArea(918,244,594,271,gearSlot(slot),terms(effects[slot])|terms(gearBonus(slot,strength)),note);
    if(over(468,635,432,123))inspectArea(468,635,432,123,houseName(house),terms(two)|terms(four),FString(TEXT("2   "))+two+TEXT("    /    4   ")+four);
    auto option=[&](int n,FString name,bool can,FKey key,int op){
        float y=531.f+n*67;
        if(can){
            if(link(960,y,509,name)||u.key==key){
                if(op==Salvage&&u.salvage!=id){u.salvage=id;u.confirmUntil=u.time+4;u.sound=1;}
                else{u.salvage=-1;request(Action::Smith,op*18+id);}
            }
        }else label(name,1215,y+25,22,fog,.5f,493);
    };
    if(item){
        option(0,equipped?lang(TEXT("Enter   Remove"),TEXT("Entrée   Retirer")):lang(TEXT("Enter   Equip"),TEXT("Entrée   Équiper")),true,EKeys::Enter,Wear);
        int fee=bag.price(id);
        option(1,fee?FString(lang(TEXT("U   Improve    •    "),TEXT("U   Renforcer    •    ")))+num(fee)+lang(TEXT(" shards    →    "),TEXT(" éclats    →    "))+gearBonus(slot,strength+1):
            lang(TEXT("Maximum rank"),TEXT("Rang maximum")),fee>0&&p.coins>=fee,EKeys::U,Temper);
        option(2,equipped?lang(TEXT("Remove before dismantling"),TEXT("Retirez l’objet avant de le démanteler")):u.salvage==id?
            FString(lang(TEXT("X   Confirm destruction"),TEXT("X   Confirmer la destruction"))):
            FString(lang(TEXT("X   Dismantle    •    +"),TEXT("X   Démanteler    •    +")))+num(bag.salvage(id))+lang(TEXT(" shards"),TEXT(" éclats")),!equipped,EKeys::X,Salvage);
    }else if(page==2){
        const int fee=merchantFee(slot);
        option(0,FString(lang(TEXT("Enter   Buy    •    "),TEXT("Entrée   Acheter    •    ")))+num(fee)+lang(TEXT(" shards"),TEXT(" éclats")),p.coins>=fee,EKeys::Enter,Trade);
        label(p.coins<fee?lang(TEXT("Not enough shards"),TEXT("Éclats insuffisants")):lang(TEXT("Auto-equipped if the slot is empty."),TEXT("Équipé si l’emplacement est vide.")),1215,639,22,fog,.5f,491);
    }else{
        if(link(960,534,509,stationLabel(haven::Vendor))||accept)u.vaultTab=2;
        paragraph(lang(TEXT("Find items in dungeons, from bosses and after even waves. Better finds replace weaker copies."),TEXT("Butin dans les donjons, sur les boss et après les vagues paires. Vous gardez le meilleur exemplaire.")),1215,628,22,488,fog,.5f);
    }
    preparationNote();
    label(lang(TEXT("Up / Down   Slot      Left / Right   Set      I   Close"),TEXT("Haut / Bas   Emplacement      Gauche / Droite   Ensemble      I   Fermer")),1504,837,22,fog,1,1124);
    if(back()||u.key==EKeys::I)set(u.back);
}
