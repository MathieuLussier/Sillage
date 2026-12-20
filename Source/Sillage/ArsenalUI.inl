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
        lang(TEXT("Weapon crits call {n} for 23 damage each. Cooldown 1.5s."),TEXT("Un critique d’arme lance {n} de 23 dégâts. Délai 1,5 s.")),
        lang(TEXT("Weapon crits grant {n} shield. Cooldown 2s."),TEXT("Un critique d’arme donne {n} de bouclier. Délai 2 s.")),
        lang(TEXT("Beyond 7 m, weapon hits mark foes for {n}s."),TEXT("Au-delà de 7 m, vos coups d’arme marquent les ennemis pendant {n} s.")),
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
    const TCHAR* stats[]={lang(TEXT("Damage"),TEXT("Dégâts")),lang(TEXT("Critical chance"),TEXT("Chance de critique")),
        lang(TEXT("Damage taken"),TEXT("Dégâts reçus")),lang(TEXT("Move speed"),TEXT("Déplacement")),
        lang(TEXT("Attack speed"),TEXT("Cadence")),lang(TEXT("Power cooldown"),TEXT("Recharge du pouvoir"))};
    auto bonus=[&](int value){
        if(!value)return FString(TEXT("—"));
        return FString(slot==2||slot==5?TEXT("−"):TEXT("+"))+measure(slot==1?value*.5f:float(value))+(slot==1?TEXT(" pts"):TEXT("%"));
    };
    const int oldRoll=roll(current.piece),newRoll=roll(candidate.piece);
    row(291,stats[slot],bonus(oldRoll),bonus(newRoll),float(newRoll-oldRoll));
    const TCHAR* totals[]={lang(TEXT("Gear bonus"),TEXT("Bonus d’équipement")),lang(TEXT("Auto crit"),TEXT("Critique auto")),
        lang(TEXT("Reduction"),TEXT("Réduction")),lang(TEXT("Speed"),TEXT("Vitesse")),lang(TEXT("Attacks / s"),TEXT("Attaques / s")),
        lang(TEXT("Cooldown"),TEXT("Recharge"))};
    const float before=change.before.value(slot),after=change.after.value(slot);
    const auto* unit=slot<3?TEXT("%"):slot==3?TEXT(" m/s"):slot==4?TEXT(""):TEXT(" s");
    row(321,totals[slot],measure(before)+unit,measure(after)+unit,slot==5?before-after:after-before);

    const auto oldText=current.piece?pieceEffect(current.index,oldLegend):FString();
    const auto newText=candidate.piece?pieceEffect(candidate.index,newLegend):FString();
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
    const TCHAR* effects[]={lang(TEXT("+25% damage against foes below 30% HP"),TEXT("+25 % de dégâts sur les cibles sous 30 % de PV")),
        lang(TEXT("+25% critical damage"),TEXT("+25 % de dégâts critiques")),lang(TEXT("Dodge grants 3 shield"),TEXT("L’esquive donne 3 de bouclier")),
        lang(TEXT("Dodge cooldown −25%"),TEXT("Recharge de l’esquive −25 %")),lang(TEXT("+25% attack speed at half HP or less"),TEXT("+25 % de cadence à mi-vie ou moins")),
        lang(TEXT("Shift restores 6 HP"),TEXT("Maj rend 6 PV"))};
    if(oldLegend||newLegend){
        const bool kept=oldLegend&&newLegend;
        label(FString(kept?TEXT("=   "):newLegend?TEXT("+   "):TEXT("−   "))+effects[slot],1041,474,18,kept?amber:newLegend?jade:ember,0,454);
    }
    auto setText=[&](int group,int required){
        if(required==2)return group==1?lang(TEXT("Damage +8%"),TEXT("Dégâts +8 %")):group==2?lang(TEXT("Damage taken −8%"),TEXT("Dégâts reçus −8 %")):lang(TEXT("Power cooldown −8%"),TEXT("Recharge du pouvoir −8 %"));
        return group==1?lang(TEXT("Kill • Power −0.15 s"),TEXT("Victime • Pouvoir −0,15 s")):group==2?lang(TEXT("Dodge • +5 shield"),TEXT("Esquive • +5 bouclier")):lang(TEXT("Power damage +25%"),TEXT("Dégâts du pouvoir +25 %"));
    };
    box(1041,489,455,1,steel);
    int printed=0;
    auto setRow=[&](int group,int threshold){
        const int count=change.after.families[group-1];
        const auto sign=threshold<0?TEXT("−   "):threshold>0?TEXT("+   "):TEXT("");
        const int goal=threshold?FMath::Abs(threshold):count>=2?4:2;
        const auto tint=threshold<0?ember:threshold>0?jade:count>=goal?pearl:fog;
        label(FString(sign)+houseName(group-1)+TEXT("   ")+num(FMath::Min(count,goal))+TEXT("/")+num(goal)+TEXT("    •    ")+setText(group,goal),1041,505+24*printed++,18,tint,0,453);
    };
    for(int g=1;g<=Houses;++g)if(change.threshold(g))setRow(g,change.threshold(g));
    if(printed<2){
        const int group=house+1;
        if(!change.threshold(group))setRow(group,0);
        if(printed<2){
            const int count=change.after.families[house];
            const int other=change.threshold(group)?6-FMath::Abs(change.threshold(group)):count>=2?2:4;
            label(FString(houseName(house))+TEXT("   ")+num(FMath::Min(count,other))+TEXT("/")+num(other)+TEXT("    •    ")+setText(group,other),1041,529,18,count>=other?jade:fog,0,452);
        }
    }
}
#include "AtelierUI.inl"
