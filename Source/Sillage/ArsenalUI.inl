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
    if(id>18&&id<flight::PieceCount){
        const TCHAR* extra[]={
            lang(TEXT("Lantern hook"),TEXT("Crochet des veilleurs")),
            lang(TEXT("Debt collector"),TEXT("Collecteur")),
            lang(TEXT("Mirror mail"),TEXT("Mailles miroir")),
            lang(TEXT("Night patrol"),TEXT("Ronde de nuit")),
            lang(TEXT("Drawbridge"),TEXT("Pont-levis")),
            lang(TEXT("Coal tooth"),TEXT("Croc de houille")),
            lang(TEXT("Furnace crown"),TEXT("Couronne du four")),
            lang(TEXT("Heartwood"),TEXT("Bois de cœur")),
            lang(TEXT("Flint heels"),TEXT("Talons de silex")),
            lang(TEXT("Solstice"),TEXT("Solstice")),
            lang(TEXT("Firebird"),TEXT("Oiseau de feu")),
            lang(TEXT("Sleet"),TEXT("Grésil")),
            lang(TEXT("Cold forge"),TEXT("Forge froide")),
            lang(TEXT("Breakwater"),TEXT("Brise-lames")),
            lang(TEXT("Ice crossing"),TEXT("Passe des glaces")),
            lang(TEXT("Hailstone"),TEXT("Grêlon")),
            lang(TEXT("Silent watch"),TEXT("Guet silencieux"))
        };
        return extra[id-19];
    }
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
    if(id>18&&id<flight::PieceCount){
        const TCHAR* extra[]={
            lang(TEXT("Every fourth hit marks within 3 m for 3s. Gain 5 shield if the target is chilled."),TEXT("Au 4e coup, marque sur 3 m pendant 3 s. +5 de bouclier si la cible est givrée.")),
            lang(TEXT("Critical hits cut power cooldown by 0.35s, or 1s against marked targets. Once per 2s."),TEXT("Critique, recharge du pouvoir réduite de 0,35 s ou 1 s sur cible marquée. Délai 2 s.")),
            lang(TEXT("Absorbing damage takes 0.65s off dodge cooldown."),TEXT("Absorber des dégâts réduit la recharge de l’esquive de 0,65 s.")),
            lang(TEXT("Dodge during power cooldown to gain 5 shield."),TEXT("Esquivez pendant la recharge du pouvoir pour gagner 5 de bouclier.")),
            lang(TEXT("Cast during dodge cooldown to pull ordinary foes within 6 m and mark for 3s."),TEXT("Pouvoir pendant la recharge de l’esquive, attire les ennemis ordinaires sur 6 m et marque 3 s.")),
            lang(TEXT("Every fourth hit burns for 3s. On a marked target, Shift recovers 0.8s."),TEXT("Chaque 4e coup brûle 3 s. Sur cible marquée, Maj récupère 0,8 s.")),
            lang(TEXT("Critical hits ignite within 2 m for 3s, or 5 m with shield. Once per 2s."),TEXT("Critique, embrase sur 2 m pendant 3 s, ou 5 m sous bouclier. Délai 2 s.")),
            lang(TEXT("Take an unshielded hit to gain 0.8s of haste."),TEXT("Un coup sans bouclier donne 0,8 s de hâte.")),
            lang(TEXT("Dodge grants 4 shield. If already shielded, ignite within 5 m for 3s instead."),TEXT("Esquiver donne 4 de bouclier. Déjà protégé, vous embrasez sur 5 m pendant 3 s.")),
            lang(TEXT("Your power heals 10 HP below half health. Otherwise it ignites within 5 m for 4s."),TEXT("Sous la moitié des PV, votre pouvoir rend 10 PV. Sinon, il embrase sur 5 m pendant 4 s.")),
            lang(TEXT("Shift ignites within 4 m for 3s. While hasted, also recover 2s of power cooldown."),TEXT("Maj embrase sur 4 m pendant 3 s. Sous hâte, le pouvoir récupère aussi 2 s.")),
            lang(TEXT("Every fourth hit chills within 3 m for 2s. Recover 1s of dodge if the target burns."),TEXT("Chaque 4e coup givre sur 3 m pendant 2 s. Si la cible brûle, esquive récupère 1 s.")),
            lang(TEXT("Critical hits chill within 2 m for 2s. Gain 4 shield if the target burns. Once per 2s."),TEXT("Critique, givre sur 2 m pendant 2 s. Si la cible brûle, +4 de bouclier. Délai 2 s.")),
            lang(TEXT("Absorb damage to chill within 4 m for 2s."),TEXT("Absorber des dégâts givre sur 4 m pendant 2 s.")),
            lang(TEXT("Dodge shortens Shift cooldown by 1.2s."),TEXT("L’esquive réduit la recharge de Maj de 1,2 s.")),
            lang(TEXT("Your power chills within 5 m for 2s. With shield, Shift also recovers 2s."),TEXT("Le pouvoir givre sur 5 m pendant 2 s. Sous bouclier, Maj récupère aussi 2 s.")),
            lang(TEXT("Shift grants 7 shield. If already shielded, mark within 7 m for 3s instead."),TEXT("Maj donne 7 de bouclier. Déjà protégé, vous marquez sur 7 m pendant 3 s."))
        };
        return extra[id-19];
    }
    if(id==flight::Reliquary)return leg?
        lang(TEXT("Necromancer bone arts. Pickup deals 24 damage in 2 m. Blasts give 2 Shield each, up to 6 per Shift."),TEXT("Arts du Nécromancien. Os ramassé, 24 dégâts sur 2 m. Os détoné, +2 de bouclier, 6 max par Maj.")):
        lang(TEXT("Necromancer bone arts. Pickup deals 16 damage in 2 m. Blasts give 1 Shield each, up to 3 per Shift."),TEXT("Arts du Nécromancien. Os ramassé, 16 dégâts sur 2 m. Os détoné, +1 de bouclier, 3 max par Maj."));
    const TCHAR* lines[]={
        lang(TEXT("Every 4th weapon hit ignites foes within {n} m for 3s."),TEXT("Chaque 4e coup embrase sur {n} m pendant 3 s.")),
        lang(TEXT("Every 4th weapon hit chills foes within {n} m for 2s."),TEXT("Chaque 4e coup givre sur {n} m pendant 2 s.")),
        lang(TEXT("7 hits summon {n} for 4s. Cooldown 2s. Reaper bleed restores 1 HP per tick, 2 at legendary."),TEXT("7 coups invoquent {n} pour 4 s. Délai 2 s. Plaies de la Faucheuse, +1 PV par pulsation, 2 au rang légendaire.")),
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
FString gearBonus(int slot,int value,int cap=0){
    const TCHAR* bonus[]={lang(TEXT("% damage"),TEXT(" % de dégâts")),lang(TEXT(" pts crit chance"),TEXT(" pts de chance de critique")),lang(TEXT("% damage taken"),TEXT(" % de dégâts reçus")),
        lang(TEXT("% move speed"),TEXT(" % de vitesse de marche")),lang(TEXT("% attack speed"),TEXT(" % de cadence")),lang(TEXT("% power cooldown"),TEXT(" % de recharge du pouvoir"))};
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
// All inventory commands use stable cell numbers. Equipped slots occupy 160..165.
// Hovering a page while dragging never commits an item move.
void fitting(float x,float y,int hero){
    const auto worn=u.collection.worn();
    const int colors[]={0x87ded3,0xf68c60,0xa2d682,0xb1bfff,0xffdb81,0xfa6456,0x74caff,0xc394ef,0x69ead3};
    Color silk=hex(colors[hero]);
    ring(x,y,114,opacity(silk,.13f),48,0,3);
    ring(x,y,101,brass,12);
    for(int j=0;j<12;++j){
        const float a=j*.523599f;
        diamond(x+114*FMath::Cos(a),y+114*FMath::Sin(a),j%3?2:5,brass);
    }
    for(int side:{-1,1}){
        auto at=[&](float dxp,float dyp){return XY(x+side*dxp,y+dyp);};
        auto tint=opacity(silk,side<0?.56f:.27f);
        tri(at(0,-50),at(89,120),at(11,103),tint);
        quad(at(6,33),at(32,31),at(40,109),at(16,103),hex(0x253643));
        quad(at(0,-52),at(55,-31),at(30,42),at(0,29),side<0?hex(0x364b57):hex(0x192735));
        tri(at(0,-39),at(47,-29),at(0,14),tint);
        tri(at(38,-50),at(69,-21),at(23,-33),side<0?silk:brass);
        tri(at(0,-108),at(34,-65),at(0,-28),side<0?hex(0x354450):hex(0x192635));
        if(worn.pieces[1]){
            auto metal=rarityColor(flight::grade(worn.pieces[1]));
            tri(at(0,-117),at(36,-69),at(0,-89),opacity(metal,side<0?.85f:.64f));
            tri(at(26,-72),at(45,-101),at(34,-52),metal);
        }
        if(worn.pieces[2]){
            auto metal=rarityColor(flight::grade(worn.pieces[2]));
            quad(at(11,-23),at(53,-37),at(32,15),at(0,27),opacity(metal,side<0?.67f:.38f));
        }
        if(worn.pieces[3])quad(at(13,81),at(37,78),at(45,110),at(15,107),opacity(rarityColor(flight::grade(worn.pieces[3])),.72f));
        line(at(0,-60),at(19,-66),silk,3);
        line(at(0,-31),at(31,-59),brass,2);
    }
    if(worn.pieces[4])ring(x,y+10,38,rarityColor(flight::grade(worn.pieces[4])),8,0,3);
    diamond(x,y+10,36,deep);weapon(x,y+10,25,hero,worn.pieces[0]?rarityColor(flight::grade(worn.pieces[0])):amber);
    if(worn.pieces[5])diamond(x,y-29,7,rarityColor(flight::grade(worn.pieces[5])));
}
void achievements(){
    backdrop();
    top(lang(TEXT("Achievements"),TEXT("Succès")));
    int ids[flight::NGoals],count=0;
    for(int i=0;i<flight::NGoals;++i)if(actGoals&(1u<<i))ids[count++]=i;
    if(age==0||u.focus<0||u.focus>=count)focus(0);
    nav(count,3);
    label(FString(actTitle())+TEXT("     •     ")+num(FMath::CountBits(p.goals&actGoals))+TEXT(" / ")+num(count),1505,158,27,jade,1,730);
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
    paragraph(id==5?FString(lang(TEXT("Light the first beacon."),TEXT("Allumez le premier relais."))):fr(flight::Goals[id].desc),
        1277,400,23,404,fog,.5f);
    const bool owned=(u.trophies&1)!=0;
    tablet(1043,543,469,231,deep,brass);
    medallion(1098,597,29,3,owned?jade:brass);
    title(lang(TEXT("Heartwood"),TEXT("Cœur de sève")),1149,597,28,pearl,0,319);
    label(lang(TEXT("Each dodge restores 3 HP."),TEXT("Chaque esquive rend 3 PV.")),1277,647,22,jade,.5f,420);
    if(owned){
        if(link(1076,692,403,u.charm==1?lang(TEXT("Enter    Remove"),TEXT("Entrée    Retirer")):lang(TEXT("Enter    Equip"),TEXT("Entrée    Équiper")))||accept)request(Action::Charm,0);
    }else label(lang(TEXT("Defeat the guardian to unlock"),TEXT("Battez le gardien pour le débloquer")),1277,717,21,amber,.5f,428);
    label(SKY_TEXT("+ 5 éclats par succès"),562,838,22,amber,.5f,452);
    label(lang(TEXT("Equipment changes apply to new runs."),TEXT("Équipement modifié pour les nouvelles parties.")),1505,838,21,fog,1,622);
    if(back()||u.key==EKeys::H)set(Page::Home);
}
void arsenal(){
    using namespace flight;
    const auto& bag=u.collection.rack;
    const auto worn=u.collection.worn();
    if(age==0){
        u.salvage=u.dragCell=u.previousCell=-1;u.vaultTab=u.market?2:0;u.market=false;
        u.selectedItem=0;u.shelfPage=0;u.shopPos=0;u.batch={};u.batching=false;
        for(int i=0;i<bag.capacity();++i)if(bag.at(i).piece&&bag.at(i).index+1==bag.last){u.selectedItem=i;u.shelfPage=i/16;}
    }
    int page=u.vaultTab;
    if(u.key==EKeys::Tab)page=page==2?0:2;
    if(hit(417,104,315,49))page=0;
    if(hit(743,104,267,49))page=2;
    if(page!=u.vaultTab){u.dragCell=-1;u.vaultTab=page;u.salvage=-1;u.batching=false;u.batch={};}
    backdrop();top(lang(TEXT("Armory"),TEXT("Armurerie")),true,false);
    auto tab=[&](float x,float w,int j,const TCHAR* name){
        const bool sel=page==j;
        tablet(x,104,w,49,sel?azure:deep,sel||over(x,104,w,49)?jade:brass);
        label(name,x+w/2,129,23,sel?jade:pearl,.5f,w-20);
    };
    tab(417,315,0,lang(TEXT("Equipment & vault"),TEXT("Équipement et coffre")));
    tab(743,267,2,stationLabel(haven::Vendor));
    const bool shop=page==2;
    if(!shop&&(link(1050,104,459,u.batching?lang(TEXT("B    Cancel selection"),TEXT("B    Annuler la sélection")):
            lang(TEXT("B    Dismantle several items"),TEXT("B    Démanteler plusieurs objets")))||u.key==EKeys::B)){
        u.batching=!u.batching;u.batch={};u.dragCell=u.previousCell=u.salvage=-1;
    }
    const int64 stamp=FDateTime::UtcNow().ToUnixTimestamp();
    const uint32 hour=uint32(stamp/3600);
    const int atPage=u.shelfPage=FMath::Clamp(u.shelfPage,0,int(bag.pages)-1);
    int& sel=u.selectedItem;
    if(sel<0||(sel>=bag.capacity()&&sel<160)||sel>=166)sel=0;
    if(shop)u.shopPos=(u.shopPos+6+dx+2*dy)%6;
    else if(dx||dy){const int cells=u.batching?16:22;int cursor=((sel>=160?sel-144:sel%16)+cells+dx+4*dy)%cells;sel=cursor>=16?144+cursor:atPage*16+cursor;u.salvage=-1;}
    auto go=[&](int j){
        u.shelfPage=(j+bag.pages)%bag.pages;
        if(u.dragCell<0)sel=u.shelfPage*16;
        u.salvage=-1;
    };
    if(!shop){
        if(u.key==EKeys::PageUp)go(atPage-1);
        if(u.key==EKeys::PageDown)go(atPage+1);
        if(u.batching){
            if(sel>=160)sel=u.shelfPage*16;
            if(accept&&!u.batch.toggle(bag,sel))u.sound=3;
        }
    }
    int hovered=-1;
    bool twice=false;
    auto tile=[&](int id,float x,float y,float w,float h,int slot){
        const bool hot=over(x,y,w,h);
        const bool stock=id>=170;
        const int pos=id-170;
        const auto item=stock?Arsenal::stock(hour,pos):bag.at(id);
        const bool selected=stock?pos==u.shopPos:!shop&&id==sel;
        const auto hue=item.piece?rarityColor(grade(item.piece)):fog;
        const bool target=u.dragCell>=0&&id>=160&&id<166&&gearSlotOf(bag.at(u.dragCell).index)==slot;
        if(u.batching&&id<160&&click&&hot){
            sel=id;
            if(!u.batch.toggle(bag,id))u.sound=3;
        }
        const bool marked=u.batching&&id<160&&u.batch.selected[id].piece;
        tablet(x,y,w,h,marked?opacity(ember,.36f):selected?azure:deep,target||marked?jade:selected?amber:hot?pearl:opacity(hue,item.piece?.55f:.24f));
        if(hot){
            hovered=id;
            if(click&&stock)u.shopPos=pos;
            if(click&&!stock&&!shop&&!u.batching){
                twice=u.previousCell==id&&u.time-u.clickedAt<.33f;
                if(sel!=id)u.salvage=-1;
                sel=id;u.previousCell=twice?-1:id;u.clickedAt=u.time;
                u.grabX=mx;u.grabY=my;u.dragMoved=false;
                u.dragCell=item.piece&&!twice?id:-1;
            }
        }
        const float bx=x+w*.5f,by=y+h*.5f;
        if(item.piece){
            if(marked){
                line({x+w-28,y+15},{x+w-21,y+22},jade,3);
                line({x+w-21,y+22},{x+w-9,y+8},jade,3);
            }
            fade(x+6,y+6,w-12,h-12,opacity(hue,.015f),opacity(hue,.15f),true);
            slotBadge(bx,by-(stock?14:3),stock?19:23,gearSlotOf(item.index),hue);
            const int stars=1+grade(item.piece);
            for(int j=0;j<stars;++j)diamond(bx+(j-(stars-1)*.5f)*10,y+h-10,3,hue);
            diamond(x+12,y+13,4,hex(family(gearHouseOf(item.index))==1?0xff9768:family(gearHouseOf(item.index))==2?0x68f7cf:0xd392ff));
            if(stock)label(hour==bag.rotation&&(bag.sold&(1<<pos))?FString(lang(TEXT("Sold"),TEXT("Vendu"))):pieceName(item.index),bx,y+h-30,19,hue,.5f,w-10);
        }else if(slot>=0)slotBadge(bx,by,20,slot,opacity(fog,.32f));
        else diamond(bx,by,2,brass);
        if(id>=160&&id<166)label(gearSlot(slot),bx,y+h+14,18,item.piece?hue:fog,.5f,w+20);
    };
    const int hero=FMath::Clamp(int(u.back==Page::Lobby?u.lobby.pilot:u.pilot),0,NPilots-1);
    label(fr(Pilots[hero].name),313,212,28,amber,.5f,432);
    tablet(81,243,459,494,opacity(deep,.72f),brass);
    fitting(310,473,hero);
    for(int i=0;i<6;++i)tile(160+i,98+(i/3)*336,267+(i%3)*150,89,99,i);
    int equipped=0;
    for(auto part:worn.pieces)equipped+=part!=0;
    label(FString(lang(TEXT("Equipped   "),TEXT("Équipé   ")))+num(equipped)+TEXT(" / 6"),310,634,22,jade,.5f,220);
    label(lang(TEXT("Shared gear"),TEXT("Objets partagés")),310,668,19,fog,.5f,219);
    if(shop){
        label(stationLabel(haven::Vendor),782,212,26,amber,.5f,418);
        for(int i=0;i<6;++i)tile(170+i,571+(i%2)*214,248+(i/2)*130,204,119,i);
        label(FString(lang(TEXT("New stock in "),TEXT("Renouvellement dans ")))+num(60-int(stamp%3600)/60)+TEXT(" min"),783,662,22,fog,.5f);
        if(link(590,692,386,lang(TEXT("Open vault"),TEXT("Voir le coffre"))))u.vaultTab=0;
    }else{
        int used=0;
        for(int i=0;i<bag.capacity();++i)used+=bag.at(i).piece!=0;
        label(FString(lang(TEXT("Vault"),TEXT("Coffre")))+TEXT("    ")+num(used)+TEXT(" / ")+num(bag.capacity()),781,212,26,jade,.5f,410);
        for(int i=0;i<16;++i)tile(16*u.shelfPage+i,571+(i%4)*107,244+(i/4)*102,98,94,-1);
        for(int i=0;i<bag.pages;++i){
            float x=781+(i-bag.pages*.5f)*41;
            bool hot=over(x,658,39,38);
            tablet(x,658,39,38,i==u.shelfPage?azure:deep,hot?pearl:brass);
            label(num(i+1),x+19,677,20,i==u.shelfPage?jade:fog,.5f);
            if(hot&&(click||u.dragCell>=0))go(i);
        }
        if(!u.batching&&bag.pagePrice()){
            const auto fee=FString(lang(TEXT("+16 slots    •    "),TEXT("+16 places    •    ")))+num(bag.pagePrice())+lang(TEXT(" shards"),TEXT(" éclats"));
            if(p.coins>=bag.pagePrice()){if(link(586,706,390,fee)||u.key==EKeys::N)request(Action::Smith,1);}
            else label(fee,781,730,21,fog,.5f);
        }
    }
    if(!shop&&sel<160&&sel/16!=u.shelfPage&&u.dragCell<0){
        sel=16*u.shelfPage;u.salvage=-1;
    }
    const auto item=shop?Arsenal::stock(hour,u.shopPos):bag.at(sel);
    const int synergy=item.index==Reliquary?8:item.index==2?7:item.index==5?2:-1;
    if(item.piece&&synergy>=0){
        const int art=synergy==8?0:synergy==7?4:3;
        FString pairing=fr(Pilots[synergy].name)+TEXT("   •   ")+fr(Arts[synergy][art].card.name);
        if(synergy==8)pairing+=TEXT(" / ")+fr(Arts[8][1].card.name);
        label(pairing,310,711,20,hero==synergy?jade:amber,.5f,434);
    }else if(item.piece&&gearSlotOf(item.index)<=1){
        label(lang(TEXT("Only direct shots trigger this effect."),TEXT("Seuls les tirs directs déclenchent cet effet.")),310,711,20,fog,.5f,434);
    }else label(lang(TEXT("All heroes can wear this gear."),TEXT("Tous les héros peuvent porter ces objets.")),310,711,20,fog,.5f,434);
    tablet(1020,198,498,559,deep,brass);
    auto transfer=[&](int a,int b){u.moveFrom=a;u.moveTo=b;u.salvage=-1;request(Action::Smith,0);};
    if(u.batching){
        const int n=u.batch.count(),credit=u.batch.quote(bag,p.coins);
        title(lang(TEXT("Dismantle"),TEXT("Démanteler")),1269,250,33,amber,.5f,432);
        label(FString(lang(TEXT("Selected    "),TEXT("Sélection    ")))+num(n),1269,306,26,pearl,.5f,440);
        if(item.piece){
            label(pieceName(item.index)+TEXT("    •    ")+rarity(grade(item.piece)),1269,364,22,rarityColor(grade(item.piece)),.5f,449);
            label(gearBonus(gearSlotOf(item.index),roll(item.piece)),1269,399,22,pearl,.5f,446);
        }
        paragraph(lang(TEXT("Click vault items on any page to add or remove them. Equipped gear is protected."),
            TEXT("Cliquez pour ajouter ou retirer des objets sur chaque page du coffre. Les objets portés sont protégés.")),1269,454,21,409,fog,.5f);
        if(credit<0)label(lang(TEXT("Vault changed. Start again."),TEXT("Coffre modifié. Recommencez.")),1269,598,22,amber,.5f,436);
        else{
            label(FString(lang(TEXT("Total    +"),TEXT("Total    +")))+num(credit)+lang(TEXT(" shards"),TEXT(" éclats")),1269,566,27,jade,.5f,431);
            if(n>0)label(credit?lang(TEXT("This permanently destroys the selected items."),TEXT("Les objets sélectionnés seront détruits définitivement.")):
                lang(TEXT("Shard limit reached"),TEXT("Limite d’éclats atteinte")),1269,611,20,amber,.5f,450);
            if(credit>0&&link(1055,664,429,lang(TEXT("Confirm dismantling"),TEXT("Confirmer le démontage"))))request(Action::Smith,5);
        }
    }else if(item.piece){
        const int id=item.index,slot=gearSlotOf(id),house=family(gearHouseOf(id))-1;
        const bool leg=grade(item.piece)==4;
        const auto hue=rarityColor(grade(item.piece));
        title(pieceName(id),1269,241,31,hue,.5f,449);
        label(FString(gearSlot(slot))+TEXT("   •   ")+rarity(grade(item.piece))+TEXT("   •   ")+houseName(house),1269,282,20,hue,.5f,454);
        const int cap=6+4*grade(item.piece);
        label(gearBonus(slot,roll(item.piece),cap),1269,319,21,pearl,.5f,465);
    const TCHAR* effects[]={lang(TEXT("+25% damage against foes below 30% HP"),TEXT("+25 % de dégâts sur les cibles sous 30 % de PV")),
        lang(TEXT("+25% critical damage"),TEXT("+25 % de dégâts critiques")),lang(TEXT("Dodge grants 3 shield"),TEXT("L’esquive donne 3 de bouclier")),
        lang(TEXT("Dodge cooldown −25%"),TEXT("Recharge de l’esquive −25 %")),lang(TEXT("+25% attack speed at half HP or less"),TEXT("+25 % de cadence à mi-vie ou moins")),
        lang(TEXT("Shift restores 6 HP"),TEXT("Maj rend 6 PV"))};
    const FString special=pieceEffect(id,leg);
    const auto* two=house==0?lang(TEXT("Damage +8%"),TEXT("Dégâts +8 %")):house==1?lang(TEXT("Damage taken −8%"),TEXT("Dégâts reçus −8 %")):lang(TEXT("Power cooldown −8%"),TEXT("Recharge du pouvoir −8 %"));
    const auto* four=house==0?lang(TEXT("Kill   •   Power −0.15 s"),TEXT("Victime   •   Pouvoir −0,15 s")):house==1?lang(TEXT("Dodge   •   +5 shield"),TEXT("Esquive   •   +5 bouclier")):lang(TEXT("Power damage +25%"),TEXT("Dégâts du pouvoir +25 %"));
        paragraph(special,1269,353,20,441,id==Reliquary&&hero!=8?fog:pearl,.5f,true);
        if(leg)label(effects[slot],1269,431,19,amber,.5f,446);
        const int n=setCount(worn,house+1);
        label(FString(houseName(house))+TEXT("    ")+num(FMath::Min(n,2))+TEXT("/2    •    ")+two,1269,458,19,n>=2?jade:fog,.5f,449);
        label(FString(houseName(house))+TEXT("    ")+num(FMath::Min(n,4))+TEXT("/4    •    ")+four,1269,482,19,n>=4?jade:fog,.5f,449);
        auto current=bag.at(160+slot);
        if(current.piece&&(shop||sel<160))label(FString(lang(TEXT("Worn   "),TEXT("Porté   ")))+pieceName(current.index)+TEXT("   •   ")+gearBonus(slot,roll(current.piece)),1269,516,20,jade,.5f,449);
        inspectArea(1020,198,498,331,pieceName(id),terms(special),special);
        if(shop){
            int price=Arsenal::cost(item);
            if(hour<bag.rotation)label(lang(TEXT("Check the system clock"),TEXT("Vérifiez l’horloge du PC")),1269,611,22,amber,.5f);
            else if(hour==bag.rotation&&(bag.sold&(1<<u.shopPos)))label(lang(TEXT("Sold"),TEXT("Vendu")),1269,611,26,jade,.5f);
            else if(bag.emptyCell()<0)label(lang(TEXT("Vault full"),TEXT("Coffre plein")),1269,611,24,amber,.5f);
            else if(p.coins<price)label(FString(lang(TEXT("Need more shards    •    "),TEXT("Éclats requis    •    ")))+num(price),1269,611,22,amber,.5f);
            else if(link(1062,592,414,FString(lang(TEXT("Buy for "),TEXT("Acheter pour ")))+num(price)+lang(TEXT(" shards"),TEXT(" éclats")))||accept){
                if(u.stockHour==hour)request(Action::Smith,2);
            }
            u.stockHour=hour;
        }else{
            const bool equip=sel<160;
            if(!equip&&bag.emptyCell()<0)label(lang(TEXT("Vault full"),TEXT("Coffre plein")),1269,584,22,amber,.5f);
            else if(link(1062,551,414,equip?lang(TEXT("Enter   Equip"),TEXT("Entrée   Équiper")):lang(TEXT("Enter   Store"),TEXT("Entrée   Ranger")))||accept||twice){
                int dest=equip?160+slot:bag.emptyCell();if(!equip)u.shelfPage=dest/16;
                transfer(sel,dest);
            }
            const int fee=6+2*roll(item.piece);
            if(roll(item.piece)<cap){
                auto str=FString(lang(TEXT("U   Improve    •    "),TEXT("U   Renforcer    •    ")))+num(fee)+lang(TEXT(" shards"),TEXT(" éclats"));
                if(p.coins>=fee){if(link(1062,616,414,str)||u.key==EKeys::U){u.salvage=-1;request(Action::Smith,3);}}
                else label(str,1269,641,20,fog,.5f);
            }else label(lang(TEXT("Maximum for this rarity"),TEXT("Maximum pour cette rareté")),1269,641,20,fog,.5f);
            if(u.time>u.confirmUntil)u.salvage=-1;
            if(equip&&(link(1062,682,414,u.salvage==sel?FString(lang(TEXT("Confirm dismantle"),TEXT("Confirmer le démontage"))):FString(lang(TEXT("X   Dismantle   +"),TEXT("X   Démanteler   +")))+num(4+6*grade(item.piece)))||u.key==EKeys::X)){
                if(u.salvage==sel){u.salvage=-1;request(Action::Smith,4);}
                else{u.salvage=sel;u.confirmUntil=u.time+4;}
            }
        }
    }else{
        crest(1269,357,63,brass);
        paragraph(lang(TEXT("Finish the act to keep your finds. Drag a piece onto its slot or double-click to equip it."),TEXT("Terminez l’acte pour garder le butin. Glissez une pièce sur son emplacement ou double-cliquez pour l’équiper.")),1269,470,24,382,pearl,.5f);
        if(link(1077,644,384,stationLabel(haven::Vendor)))u.vaultTab=2;
    }
    if(u.dragCell>=0){
        u.dragMoved|=FMath::Abs(mx-u.grabX)+FMath::Abs(my-u.grabY)>7;
        if(!u.heldMouse&&!click){
            if(u.dragMoved)u.previousCell=-1;
            if(u.dragMoved&&hovered>=0&&hovered!=u.dragCell)transfer(u.dragCell,hovered);
            u.dragCell=-1;
        }else if(u.dragMoved)slotBadge(mx,my,24,gearSlotOf(bag.at(u.dragCell).index),amber);
    }
    label(u.batching?lang(TEXT("Enter    Select / deselect    •    PgUp / PgDn"),TEXT("Entrée    Cocher / décocher    •    Page préc. / suiv.")):
        lang(TEXT("Drag or double-click    •    Arrows + Enter    •    PgUp / PgDn    •    Tab"),TEXT("Glisser ou double-clic    •    Flèches + Entrée    •    Page préc. / suiv.    •    Tab")),1498,830,21,fog,1,1037);
    preparationNote();
    if(back()||u.key==EKeys::I){
        if(u.batching){u.batch={};u.batching=false;}
        else set(u.back);
    }
}
