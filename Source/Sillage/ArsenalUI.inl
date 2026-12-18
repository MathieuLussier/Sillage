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
FString passiveEffect(int id)const{
    const auto& item=flight::passiveInfo(id,useEnglish);
    return FString(UTF8_TO_TCHAR(item.desc));
}
FString pieceName(int id)const{
    if(id==flight::Reliquary)return lang(TEXT("Hollow Reliquary"),TEXT("Reliquaire creux"));
    const TCHAR* names[]={
        lang(TEXT("Cinderwake"),TEXT("Sillage de braise")),lang(TEXT("Rimebreaker"),TEXT("Brise-givre")),lang(TEXT("Gravecall"),TEXT("Appel des tombes")),
        lang(TEXT("Stormcrest"),TEXT("Cimier d’orage")),lang(TEXT("Iron Vigil"),TEXT("Veille de fer")),lang(TEXT("The Far Eye"),TEXT("L’Œil lointain")),
        lang(TEXT("Ashen Heart"),TEXT("Cœur de cendre")),lang(TEXT("The Fourth Wall"),TEXT("Le quatrième mur")),lang(TEXT("Shroud of Ink"),TEXT("Suaire d’encre")),
        lang(TEXT("Firewalk"),TEXT("Pas de feu")),lang(TEXT("Winterstride"),TEXT("Foulée d’hiver")),lang(TEXT("Undertow"),TEXT("Ressac noir")),
        lang(TEXT("Votive Band"),TEXT("Anneau votif")),lang(TEXT("Glacier’s Seal"),TEXT("Sceau du glacier")),lang(TEXT("Hunter’s Moon"),TEXT("Lune de chasse")),
        lang(TEXT("Sun Brand"),TEXT("Fer solaire")),lang(TEXT("Saint’s Knot"),TEXT("Nœud du saint")),lang(TEXT("Bell of Storms"),TEXT("Cloche des tempêtes"))
    };
    static_assert(UE_ARRAY_COUNT(names)==flight::Slots*flight::Houses);
    return FString(names[FMath::Clamp(id,0,flight::Slots*flight::Houses-1)]);
}
FString pieceEffect(int id,bool leg=false)const{
    if(id==flight::Reliquary)return leg?
        lang(TEXT("Necromancer bone arts. Pickup deals 24 damage in 2 m. Blasts give 2 Shield each, up to 6 per Shift."),TEXT("Arts du Nécromancien. Os ramassé, 24 dégâts sur 2 m. Os détoné, +2 de bouclier, 6 max par Maj.")):
        lang(TEXT("Necromancer bone arts. Pickup deals 16 damage in 2 m. Blasts give 1 Shield each, up to 3 per Shift."),TEXT("Arts du Nécromancien. Os ramassé, 16 dégâts sur 2 m. Os détoné, +1 de bouclier, 3 max par Maj."));
    const TCHAR* lines[]={
        lang(TEXT("Every 4th weapon hit ignites foes within {n} m for 3s."),TEXT("Chaque 4e coup embrase sur {n} m pendant 3 s.")),
        lang(TEXT("Every 4th weapon hit chills foes within {n} m for 2s."),TEXT("Chaque 4e coup givre sur {n} m pendant 2 s.")),
        lang(TEXT("7 hits call {n} for 4s (2s CD). Bleed heals 1 HP per beat, 2 at legendary."),TEXT("7 coups appellent {n} pour 4 s (délai 2 s). Plaies : +1 PV par pulsation, 2 au rang légendaire.")),
        lang(TEXT("Critical shots call {n} for 23 damage each. Cooldown 1.5s."),TEXT("Un tir critique lance {n} de 23 dégâts. Délai 1,5 s.")),
        lang(TEXT("Critical shots grant {n} shield. Cooldown 2s."),TEXT("Un tir critique donne {n} de bouclier. Délai 2 s.")),
        lang(TEXT("Beyond 7 m, your projectiles mark foes for {n}s."),TEXT("Au-delà de 7 m, vos tirs marquent les ennemis pendant {n} s.")),
        lang(TEXT("Taking a hit ignites foes within {n} m for 4s."),TEXT("Encaisser un coup embrase les ennemis sur {n} m pendant 4 s.")),
        lang(TEXT("Every 4th kill grants {n} shield."),TEXT("Chaque 4e victime vous donne {n} de bouclier.")),
        lang(TEXT("Taking a hit marks foes within {n} m for 3s."),TEXT("Encaisser un coup marque les ennemis sur {n} m pendant 3 s.")),
        lang(TEXT("Dodge ignites foes within {n} m for 3s."),TEXT("L’esquive embrase les ennemis sur {n} m pendant 3 s.")),
        lang(TEXT("Dodge chills foes within {n} m for 2s."),TEXT("L’esquive givre les ennemis sur {n} m pendant 2 s.")),
        lang(TEXT("Dodge pulls ordinary foes within {n} m and marks them for 2s."),TEXT("L’esquive attire les ennemis ordinaires sur {n} m et les marque 2 s.")),
        lang(TEXT("Shift fires {n} seeking sparks for 18 base damage each."),TEXT("Maj lance {n} étincelles guidées de 18 dégâts de base chacune.")),
        lang(TEXT("Your power chills foes within {n} m for 2s and deals 29 damage."),TEXT("Le pouvoir givre sur {n} m pendant 2 s et inflige 29 dégâts.")),
        lang(TEXT("A kill within 4 m grants {n}s of haste. Cooldown 4s."),TEXT("Une victime à moins de 4 m donne {n} s de hâte. Délai 4 s.")),
        lang(TEXT("Your power marks burning foes within {n} m for 4s."),TEXT("Le pouvoir marque les ennemis en feu sur {n} m pendant 4 s.")),
        lang(TEXT("Shift grants {n} shield."),TEXT("Maj donne {n} de bouclier.")),
        lang(TEXT("Shift calls {n} bolts of lightning for 26 damage each."),TEXT("Maj lance {n} éclairs de 26 dégâts chacun."))
    };
    static_assert(UE_ARRAY_COUNT(lines)==flight::Slots*flight::Houses);
    if(id<0||id>=flight::Slots*flight::Houses)return {};
    FString countText=num(flight::pieceMagnitude(id,leg));
    if(id==2)countText+=leg?lang(TEXT(" skeletons"),TEXT(" squelettes")):lang(TEXT(" skeleton"),TEXT(" squelette"));
    if(id==3)countText+=leg?lang(TEXT(" lightning bolts"),TEXT(" éclairs")):lang(TEXT(" lightning bolt"),TEXT(" éclair"));
    return FString(lines[id]).Replace(TEXT("{n}"),*countText);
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
void vaultShelf(const flight::Arsenal& bag){
    using namespace flight;
    int used=0;
    for(auto& item:bag.reserve)used+=item.piece!=0;
    label(lang(TEXT("Permanent vault"),TEXT("Coffre permanent")),94,245,36,gilding);
    label(num(used)+TEXT(" / ")+num(bag.capacity())+lang(TEXT(" slots occupied"),TEXT(" places occupées")),95,293,23,pearl);
    label(lang(TEXT("Your strongest items stay in Equipment. Extra copies are kept here after a victory."),TEXT("Vos meilleures pièces restent dans Équipement. Les exemplaires en plus arrivent ici après une victoire.")),94,340,22,fog,0,1400);
    u.vaultPage=FMath::Clamp(u.vaultPage,0,bag.pages-1);
    const int old=u.vaultPage*8+u.vaultCell;
    if(dx)u.vaultCell=(u.vaultCell+dx+8)%8;
    if(dy)u.vaultCell=(u.vaultCell+4)%8;
    for(int k=0;k<3;++k){
        const float x=459+144*k;
        const bool open=k<bag.pages;
        if(open&&(hit(x,269,132,48)||(u.key==EKeys::N&&k==(old/8+1)%bag.pages)))u.vaultPage=k;
        tablet(x,269,132,48,u.vaultPage==k?azure:deep,open?jade:brass);
        label(FString(open?TEXT("PAGE  "):TEXT("—   "))+num(k+1),x+66,293,21,open?pearl:fog,.5f);
    }
    for(int i=0;i<8;++i){
        const auto& cell=bag.reserve[8*u.vaultPage+i];
        const float x=94+(i%4)*214,y=385+(i/4)*163;
        if(hit(x,y,201,148))u.vaultCell=i;
        const bool chosen=i==u.vaultCell;
        const auto hue=cell.piece?rarityColor(grade(cell.piece)):steel;
        tablet(x,y,201,148,chosen?azure:deep,chosen?gilding:over(x,y,201,148)?jade:hue);
        if(cell.piece){
            fade(x+9,y+9,183,123,opacity(hue,.18f),opacity(hue,0),true);
            slotBadge(x+101,y+55,32,gearSlotOf(cell.index),hue);
            label(pieceName(cell.index),x+101,y+107,22,pearl,.5f,185);
            label(rarity(grade(cell.piece)),x+101,y+132,18,hue,.5f,184);
        }else{diamond(x+101,y+63,7,steel);label(num(1+i+8*u.vaultPage),x+101,y+104,20,fog,.5f);}
    }
    const int at=u.vaultPage*8+u.vaultCell;
    if(at!=old||u.time>u.confirmUntil)u.salvage=-1;
    const auto& cell=bag.reserve[at];
    tablet(968,385,540,311,deep,brass);
    if(cell.piece){
        const int id=cell.index;
        title(pieceName(id),1238,436,32,rarityColor(grade(cell.piece)),.5f,475);
        label(gearBonus(gearSlotOf(id),roll(cell.piece)),1238,483,24,pearl,.5f,490);
        paragraph(pieceEffect(id,grade(cell.piece)==4),1238,528,22,472,pearl,.5f,true);
        if(!bag.usable(id)){
            if(link(995,615,488,lang(TEXT("Equip from vault"),TEXT("Équiper depuis le coffre"))))request(Action::Smith,96+at);
        }else label(lang(TEXT("A matching item is in Equipment"),TEXT("Déjà disponible dans Équipement")),1238,645,22,jade,.5f,485);
        if(link(974,718,532,u.salvage==at?FString(lang(TEXT("X   Confirm destruction"),TEXT("X   Confirmer la destruction"))):
            FString(lang(TEXT("X   Dismantle   +"),TEXT("X   Démanteler   +")))+num(4+6*grade(cell.piece)))||u.key==EKeys::X){
            if(u.salvage==at){u.salvage=-1;request(Action::Smith,120+at);}else{u.salvage=at;u.confirmUntil=u.time+4;}
        }
    }else{
        slotBadge(1238,464,39,2,brass);
        label(lang(TEXT("Empty slot"),TEXT("Emplacement libre")),1238,551,28,pearl,.5f);
        paragraph(lang(TEXT("Win the act to secure your bag. When the vault fills, extra copies yield 5 shards."),TEXT("Gagnez l’acte pour sécuriser votre sac. Une fois le coffre plein, chaque doublon rapporte 5 éclats.")),1238,601,22,453,fog,.5f,true);
    }
    if(bag.pagePrice()){
        const bool afford=p.coins>=bag.pagePrice();
        const FString price=FString(lang(TEXT("Unlock 8 slots    •    "),TEXT("Ouvrir 8 places    •    ")))+num(bag.pagePrice())+lang(TEXT(" shards"),TEXT(" éclats"));
        if(afford){if(link(92,718,600,price))request(Action::Smith,72+bag.pages);}
        else label(price,96,746,23,fog);
    }
    label(lang(TEXT("N   Next page      Tab   Change section      I   Close"),TEXT("N   Page suivante      Tab   Changer de section      I   Fermer")),1500,837,23,fog,1);
    if(back()||u.key==EKeys::I)set(u.back);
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
    if(u.key==EKeys::Tab)page=(page+1)%5;
    if(hit(417,104,155,49))page=0;
    if(hit(746,104,165,49))page=4;
    if(hit(582,104,154,49))page=1;
    if(hit(921,104,267,49))page=2;
    if(hit(1198,104,310,49))page=3;
    if(page!=u.vaultTab){u.vaultTab=page;u.focus=page==3?FMath::Max(0,u.charm-1):FMath::Max(0,u.collection.latest);u.salvage=-1;}
    if(page==1)armory();
    else{backdrop();top(lang(TEXT("Armory"),TEXT("Armurerie")));}
    auto tab=[&](float x,float w,int j,const TCHAR* name){
        const bool sel=page==j;
        tablet(x,104,w,49,sel?azure:deep,sel||over(x,104,w,49)?jade:brass);
        label(name,x+w/2,129,23,sel?jade:pearl,.5f,w-20);
    };
    tab(417,155,0,lang(TEXT("Equipment"),TEXT("Équipement")));
    tab(582,154,1,lang(TEXT("Enchant"),TEXT("Enchant.")));
    tab(921,267,2,stationLabel(haven::Vendor));
    tab(1198,310,3,lang(TEXT("Trophies"),TEXT("Trophées")));
    tab(746,165,4,lang(TEXT("Vault"),TEXT("Coffre")));
    if(page==4){vaultShelf(bag);return;}
    if(page==1)return;
    if(page==3){trophyPage();return;}
    label(lang(TEXT("Tab   Change section    •    New solo and co-op runs only"),TEXT("Tab   Changer de section    •    Nouvelles parties solo et coop")),1503,183,20,fog,1,912);
    int slot=gearSlotOf(u.selectedItem),house=gearHouseOf(u.selectedItem)-1;
    const int prior=u.selectedItem;
    if(dy)slot=(slot+dy+6)%6;
    if(dx)house=(house+dx+designsFor(slot))%designsFor(slot);
    const Color banners[]={hex(0xff9669),jade,hex(0xc59eff),hex(0x93dcf6)};
    for(int j=0;j<6;++j){
        float y=244+j*87.f;auto item=worn.pieces[j];
        if(hit(88,y,363,79)){slot=j;house=item?design(item)-1:house;}
        bool on=slot==j;
        tablet(88,y,363,79,on?azure:deep,on?jade:over(88,y,363,79)?amber:brass);
        slotBadge(129,y+40,23,j,item?rarityColor(grade(item)):fog);
        label(gearSlot(j),171,y+24,24,on?jade:pearl,0,214);
        label(item?pieceName(j*Houses+design(item)-1):FString(lang(TEXT("Empty"),TEXT("Vide"))),171,y+55,20,item?rarityColor(grade(item)):fog,0,255);
    }
    house=FMath::Clamp(house,0,designsFor(slot)-1);
    const bool compact=slot==5;
    for(int j=0;j<designsFor(slot);++j){
        const float y=244+j*(compact?97.f:130.f),rowH=compact?90.f:119.f;
        int i=slot*3+j;uint16 piece=bag.piece(i);
        if(hit(468,y,432,rowH))house=j;
        tablet(468,y,432,rowH,j==house?azure:deep,j==house?amber:over(468,y,432,rowH)?jade:brass);
        slotBadge(519,y+rowH*.5f,compact?23:29,slot,banners[j]);
        label(pieceName(i),573,y+(compact?19:27),compact?22:26,banners[j],0,bag.worn[slot]==j+1?192:301);
        if(bag.worn[slot]==j+1)label(lang(TEXT("Equipped"),TEXT("Équipé")),882,y+(compact?19:26),19,jade,1,104);
        label(FString(houseName(j))+TEXT("   •   ")+(piece?rarity(grade(piece)):lang(TEXT("Not owned"),TEXT("Non acquis"))),573,y+(compact?44:59),20,piece?rarityColor(grade(piece)):fog,0,301);
        if(piece)label(gearBonus(slot,roll(piece)),573,y+(compact?68:90),21,pearl,0,301);
        else if(slot&&i!=Reliquary)label(num(merchantFee(slot))+lang(TEXT(" shards"),TEXT(" éclats")),573,y+(compact?68:90),21,amber);
        else label(lang(TEXT("Loot only"),TEXT("Butin uniquement")),573,y+(compact?68:90),20,amber);
    }
    int id=u.selectedItem=slot*3+house;
    if(id!=prior||u.time>u.confirmUntil)u.salvage=-1;
    const auto* two=house==0?lang(TEXT("Damage +8%"),TEXT("Dégâts +8 %")):house==1?lang(TEXT("Damage taken −8%"),TEXT("Dégâts reçus −8 %")):lang(TEXT("Power cooldown −8%"),TEXT("Recharge du pouvoir −8 %"));
    const auto* four=house==0?lang(TEXT("Kill   •   Power −0.15 s"),TEXT("Victime   •   Pouvoir −0,15 s")):house==1?lang(TEXT("Dodge   •   +5 shield"),TEXT("Esquive   •   +5 bouclier")):lang(TEXT("Power damage +25%"),TEXT("Dégâts du pouvoir +25 %"));
    int count=setCount(worn,house==3?3:house+1);
    tablet(468,635,432,123,deep,brass);
    label(FString(houseName(house))+TEXT("   •   ")+num(count)+TEXT(" / 6"),490,661,22,banners[house]);
    label(FString(TEXT("2    "))+two,490,699,21,count>=2?jade:fog,0,380);
    label(FString(TEXT("4    "))+four,490,732,21,count>=4?jade:fog,0,380);
    tablet(918,244,594,514,deep,brass);
    uint16 item=bag.piece(id),current=worn.pieces[slot];
    int strength=item?roll(item):(bag.buildings&2?7:4);
    bool equipped=item&&current==item;
    const bool leg=item&&grade(item)==4;
    const auto hue=item?rarityColor(grade(item)):banners[house];
    fade(931,255,568,102,opacity(hue,.13f),opacity(hue,0),true);
    label(pieceName(id),1215,282,34,hue,.5f,514);
    label(FString(gearSlot(slot))+TEXT("   •   ")+houseName(house)+TEXT("   •   ")+(item?rarity(grade(item)):
        slot&&id!=Reliquary?lang(TEXT("Merchant stock"),TEXT("Stock du marchand")):lang(TEXT("Loot only"),TEXT("Butin uniquement"))),1215,318,21,fog,.5f,526);
    label((!slot||id==Reliquary)&&!item?lang(TEXT("Base stat varies by rarity"),TEXT("Valeur variable selon la rareté")):gearBonus(slot,strength),1215,353,25,pearl,.5f,523);
    if(equipped)label(lang(TEXT("Equipped"),TEXT("Équipé")),1215,386,21,jade,.5f);
    else if(current&&((slot&&id!=Reliquary)||item)){
        const int delta=strength-roll(current);
        label(FString(lang(TEXT("Equipped    "),TEXT("Équipé    ")))+gearBonus(slot,roll(current))+TEXT("    /    ")+(delta>0?TEXT("+"):TEXT(""))+(slot==1?decimal(.5f*delta):num(delta))+TEXT(" %"),1215,386,20,delta>=0?jade:ember,.5f,525);
    }
    const TCHAR* effects[]={lang(TEXT("+25% damage against foes below 30% HP"),TEXT("+25 % de dégâts sur les cibles sous 30 % de PV")),
        lang(TEXT("+25% critical damage"),TEXT("+25 % de dégâts critiques")),lang(TEXT("Dodge grants 3 shield"),TEXT("L’esquive donne 3 de bouclier")),
        lang(TEXT("Dodge cooldown −25%"),TEXT("Recharge de l’esquive −25 %")),lang(TEXT("+25% attack speed at half HP or less"),TEXT("+25 % de cadence à mi-vie ou moins")),
        lang(TEXT("Shift restores 6 HP"),TEXT("Maj rend 6 PV"))};
    const FString special=pieceEffect(id,leg);
    paragraph(special,1215,420,22,531,pearl,.5f,true);
    const auto note=FString(leg?lang(TEXT("Legendary   •   "),TEXT("Légendaire   •   ")):lang(TEXT("At legendary rank   •   "),TEXT("Au rang légendaire   •   ")))+effects[slot];
    label(note,1215,496,20,leg?amber:fog,.5f,531);
    const bool replacing=current&&current!=item;
    const FString tooltip=replacing?FString(lang(TEXT("Replaces   "),TEXT("Remplace   ")))+pieceName(slot*Houses+design(current)-1)+TEXT("   •   ")+pieceEffect(slot*Houses+design(current)-1,grade(current)==4):special;
    inspectArea(918,244,594,271,pieceName(id),terms(tooltip)|terms(special)|terms(gearBonus(slot,strength)),tooltip);
    if(over(468,635,432,123))inspectArea(468,635,432,123,houseName(house),terms(two)|terms(four),FString(TEXT("2   "))+two+TEXT("    /    4   ")+four);
    auto option=[&](int n,FString name,bool can,FKey key,int op){
        float y=531.f+n*67;
        if(can){
            if(link(960,y,509,name)||u.key==key){
                if(op==Salvage&&u.salvage!=id){u.salvage=id;u.confirmUntil=u.time+4;u.sound=1;}
                else{u.salvage=-1;request(Action::Smith,id==Reliquary?144+op:op*18+id);}
            }
        }else label(name,1215,y+25,22,fog,.5f,493);
    };
    if(item){
        option(0,equipped?lang(TEXT("Enter   Remove"),TEXT("Entrée   Retirer")):lang(TEXT("Enter   Equip"),TEXT("Entrée   Équiper")),true,EKeys::Enter,Wear);
        int fee=bag.price(id);
        option(1,fee?FString(lang(TEXT("U   Improve    •    "),TEXT("U   Renforcer    •    ")))+num(fee)+lang(TEXT(" shards    →    "),TEXT(" éclats    →    "))+gearBonus(slot,strength+1):
            lang(TEXT("Maximum for this rarity"),TEXT("Maximum pour cette rareté")),fee>0&&p.coins>=fee,EKeys::U,Temper);
        option(2,equipped?lang(TEXT("Remove before dismantling"),TEXT("Retirez l’objet avant de le démanteler")):u.salvage==id?
            FString(lang(TEXT("X   Confirm destruction"),TEXT("X   Confirmer la destruction"))):
            FString(lang(TEXT("X   Dismantle    •    +"),TEXT("X   Démanteler    •    +")))+num(bag.salvage(id))+lang(TEXT(" shards"),TEXT(" éclats")),!equipped,EKeys::X,Salvage);
    }else if(id==Reliquary){
        paragraph(lang(TEXT("Loot only. Boneyard Keeper enables pickups. Grave Watch enables detonations. The cooldown bonus works for every hero."),TEXT("Butin uniquement. Gardien du charnier permet la collecte. Guet funèbre permet les détonations. Le bonus de recharge sert à tous.")),1215,561,22,488,pearl,.5f);
    }else if(!slot){
        paragraph(lang(TEXT("Weapons are found in the wild. Hunt a mini-boss or an act boss for better odds."),TEXT("Les armes se trouvent en aventure. Affrontez les mini-boss et les boss d’acte pour augmenter vos chances.")),1215,559,22,489,pearl,.5f);
        label(lang(TEXT("Finish the act to keep your finds."),TEXT("Terminez l’acte pour conserver vos trouvailles.")),1215,697,22,jade,.5f,502);
    }else if(page==2){
        const int fee=merchantFee(slot);
        option(0,FString(lang(TEXT("Enter   Buy    •    "),TEXT("Entrée   Acheter    •    ")))+num(fee)+lang(TEXT(" shards"),TEXT(" éclats")),p.coins>=fee,EKeys::Enter,Trade);
        label(p.coins<fee?lang(TEXT("Not enough shards"),TEXT("Éclats insuffisants")):lang(TEXT("Equip it here before your next run."),TEXT("Équipez-le ici avant votre prochaine partie.")),1215,639,22,fog,.5f,491);
    }else{
        if(link(960,534,509,stationLabel(haven::Vendor))||accept)u.vaultTab=2;
        paragraph(lang(TEXT("Finish the act to keep your finds. The best copy stays here for your next run."),TEXT("Terminez l’acte pour garder vos trouvailles. Le meilleur exemplaire reste ici pour la prochaine partie.")),1215,628,22,488,fog,.5f);
    }
    preparationNote();
    label(lang(TEXT("Up / Down   Slot      Left / Right   Set      I   Close"),TEXT("Haut / Bas   Emplacement      Gauche / Droite   Ensemble      I   Fermer")),1504,837,22,fog,1,1124);
    if(back()||u.key==EKeys::I)set(u.back);
}
