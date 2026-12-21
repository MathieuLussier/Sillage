// Art from the approved atelier. Load once, outside simulation and replication.
void atelierArt(int id,float x,float y,float w,float h,float a=0,float b=0,float du=1,float dv=1,float alpha=1){
    static TStrongObjectPtr<UTexture2D> textures[15];
    static bool attempted[15]{};
    if(!attempted[id]){
        attempted[id]=true;
        const FString file=id==7?FString(TEXT("Reaper")):id<9?TEXT("hero")+num(id):id==9?TEXT("Objets"):id==10?TEXT("Artisans"):id==11?TEXT("Comptoirs"):id==12?TEXT("Banniere"):id==13?TEXT("Sanctuaire"):TEXT("Citadelle");
        textures[id].Reset(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Atelier")/(file+TEXT(".png"))));
    }
    // Align the torso of full portraits. Cropped icons share their own UV frame.
    if(id>=0&&id<9&&du==1&&dv==1&&w>=180){
        static constexpr float offset[]={.01f,.04f,-.015f,.025f,.035f,.035f,.02f,.05f,.04f};
        x+=w*offset[id];
    }
    auto* tex=textures[id].Get();
    if(!tex||!tex->GetResource())return;
    flush();
    FCanvasTileItem image(pixel({x,y}),tex->GetResource(),XY(w*scale,h*scale),XY(a,b),XY(a+du,b+dv),FLinearColor(1,1,1,alpha));
    image.BlendMode=id==9?SE_BLEND_Additive:SE_BLEND_Translucent;canvas.DrawItem(image);
}
void jewel20(int model,float x,float y,float size){
    static constexpr int art[]={6,7,0,14,1,8,9,2,2,10,10,3,11,15,4,5,5,12,12,13,1,2,3,4,6,14,9,10,11,5,7,8,2,3,15,12};
    int n=art[model];
    atelierArt(9,x,y,size,size,.25f*(n%4),.25f*(n/4),.25f,.25f);
}
FString affixName20(int code,bool effectOnly=false)const{
    const TCHAR* when[]={
        lang(TEXT("Burn"),TEXT("Brûlure")),lang(TEXT("Chill"),TEXT("Givre")),lang(TEXT("Mark"),TEXT("Marque")),
        lang(TEXT("Foe <40% HP"),TEXT("Cible <40 % PV")),lang(TEXT("Foe at 80% HP or more"),TEXT("Cible à 80 % PV ou plus")),
        lang(TEXT("Within 4 m"),TEXT("À 4 m ou moins")),lang(TEXT("Beyond 4 m"),TEXT("Au-delà de 4 m")),
        lang(TEXT("With Shield"),TEXT("Sous Bouclier")),lang(TEXT("You <50% HP"),TEXT("Vous <50 % PV")),
        lang(TEXT("{technique} active or recharging"),TEXT("{technique} en cours ou en recharge")),
        lang(TEXT("Elite or boss"),TEXT("Élite ou chef")),lang(TEXT("Dodge recharging"),TEXT("Esquive en recharge"))};
    const TCHAR* what[]={
        lang(TEXT("Weapon damage"),TEXT("Dégâts d’arme")),lang(TEXT("Other damage"),TEXT("Autres dégâts")),
        lang(TEXT("Critical Strike damage"),TEXT("Dégâts critiques")),lang(TEXT("Skeletons and Bones"),TEXT("Squelettes et Os")),
        lang(TEXT("Burn, Bleed, Fusions"),TEXT("Brûlure, Saignement, Fusions")),lang(TEXT("Gain Shield"),TEXT("Gain de Bouclier")),
        lang(TEXT("Recover HP"),TEXT("Soin en PV")),lang(TEXT("Dodge Cooldown"),TEXT("Recharge d’Esquive")),
        lang(TEXT("{technique} Cooldown"),TEXT("Recharge de {technique}")),
        lang(TEXT("{power} Cooldown"),TEXT("Recharge de {power}"))};
    if(effectOnly)return bindActions(FString(what[code%10]),u.outfitHero);
    return bindActions(FString(what[code%10])+TEXT(" · ")+when[code/10],u.outfitHero);
}
FString affixValue20(int code,int v)const{
    const int k=code%10;
    const auto amount=measure(flight::affixAmount(k,v));
    return (k<7?TEXT("+"):TEXT("−"))+amount+(k<5?TEXT("%"):k<7?TEXT(""):TEXT(" s"));
}
FString affixRule20(int code)const{
    const int effect=code%10;
    if(effect==3&&u.outfitHero!=8)
        return lang(TEXT("Inactive. Only the Necromancer commands Skeletons and uses Bones."),TEXT("Inactif. Seul le Nécromancien commande les Squelettes et utilise les Os."));
    if(effect==4&&u.outfitHero==8)
        return FString(lang(TEXT("Also applies to Bone pickups. Total damage bonus cap +"),TEXT("Aussi pour la collecte d’Os. Plafond du bonus de dégâts +")))+num(flight::AffixBonusCap)+TEXT("%");
    if(effect<5)return FString(lang(TEXT("Matching damage bonuses stack up to +"),TEXT("Bonus de dégâts applicables cumulés jusqu’à +")))+
        num(flight::AffixBonusCap)+TEXT("%");
    return FString(lang(TEXT("Auto-attack hit   •   Shared Cooldown "),TEXT("Impact d’attaque automatique   •   Recharge partagée ")))+
        measure(flight::AffixLock)+TEXT(" s   •   ")+lang(TEXT("Cap "),TEXT("Plafond "))+measure(flight::affixCap(effect))+
        (effect==5?FString(TEXT(" "))+runeName(Guard):effect==6?FString(lang(TEXT(" HP"),TEXT(" PV"))):FString(TEXT(" s")));
}

// On inspection only. A trait tests the target and the bearer as they
// are at runeHit, before the hit applies its own new statuses. The numeric
// column alone cannot convey the difference between a proc and a stat.
FString affixGate20(int code)const{
    const TCHAR* conditions[]={
        lang(TEXT("The target must already have Burn."),TEXT("La cible doit déjà subir la Brûlure.")),
        lang(TEXT("The target must already have Chill."),TEXT("La cible doit déjà subir le Givre.")),
        lang(TEXT("The target must already have Mark."),TEXT("La cible doit déjà porter la Marque.")),
        lang(TEXT("The target has less than 40% HP."),TEXT("La cible a moins de 40 % de ses PV.")),
        lang(TEXT("The target has at least 80% HP."),TEXT("La cible a au moins 80 % de ses PV.")),
        lang(TEXT("The target is within 4 m of you."),TEXT("La cible est à 4 m ou moins de vous.")),
        lang(TEXT("The target is more than 4 m away."),TEXT("La cible est à plus de 4 m de vous.")),
        lang(TEXT("You have Shield when the hit lands."),TEXT("Vous avez du Bouclier à l’impact.")),
        lang(TEXT("You have less than 50% HP."),TEXT("Vous avez moins de 50 % de vos PV.")),
        lang(TEXT("{technique} is active or on Cooldown."),TEXT("{technique} est en cours ou en recharge.")),
        lang(TEXT("The target is an elite or a boss."),TEXT("La cible est une élite ou un chef.")),
        lang(TEXT("Dodge is on Cooldown."),TEXT("L’Esquive est en recharge."))};
    return bindActions(FString(conditions[code/10]),u.outfitHero);
}
FString affixResult20(int code)const{
    const TCHAR* effects[]={
        lang(TEXT("Applies to weapon swings and weapon shots."),TEXT("Renforce les frappes et tirs d’arme.")),
        lang(TEXT("Applies to all damage except auto-attack hits."),TEXT("Renforce les dégâts hors impacts d’attaque automatique.")),
        lang(TEXT("Increases damage on a Critical Strike."),TEXT("Renforce les dégâts des coups critiques.")),
        lang(TEXT("Increases damage from Skeletons and Bones."),TEXT("Renforce les dégâts des Squelettes et des Os.")),
        lang(TEXT("Increases Burn, Bleed and Fusion damage."),TEXT("Renforce Brûlure, Saignement et Fusions.")),
        lang(TEXT("Gain Shield on a auto-attack hit."),TEXT("Gagnez du Bouclier sur un impact d’attaque automatique.")),
        lang(TEXT("Recover HP on a auto-attack hit."),TEXT("Récupérez des PV sur un impact d’attaque automatique.")),
        lang(TEXT("Auto-attack hits cut the remaining Cooldown."),TEXT("Un impact d’attaque automatique réduit la recharge restante."))};
    return FString(effects[FMath::Min(code%10,7)]);
}

// Framed panels and actions follow the approved 1600 x 900 studies.
// Keep rendering helpers below this boundary for the catalogue extractor.
// Long affixes keep their trigger on a second line. Lift the numerical
// columns only if the trigger needs the whole row. Click targets stay put.
struct FAffixLabel {
    FString effect,condition;
    float size=0,offset=0;
    bool lift=false;
};
FAffixLabel affixRow20(int code,bool inactive,float available,float height,bool compare){
    FAffixLabel row;
    const auto phrase=(inactive?FString(TEXT("!  ")):FString())+affixName20(code);
    const float requested=19*u.access.textScale();
    const float natural=width(phrase,requested);
    row.size=requested*FMath::Min(1.f,available/FMath::Max(1.f,natural));
    if(row.size>=16.f){
        row.effect=phrase;
        return row;
    }
    phrase.Split(TEXT(" · "),&row.effect,&row.condition);
    const float line=(height-1.f)*.5f;
    row.offset=line*.5f;
    const float type=line/1.12f;
    const float first=width(row.effect,type);
    row.lift=FMath::Max(first,width(row.condition,type))>available;
    // A compact tier/value pair fits 94 units instead of a 112-unit
    // bordered badge. A raised condition has the entire lower line.
    const float space=available+(row.lift&&compare?18.f:0.f);
    row.size=type*FMath::Min(1.f,space/FMath::Max(1.f,first));
    return row;
}
void drawAffix20(const FAffixLabel& row,float x,float y,Color tone){
    label(row.effect,x,y-row.offset,row.size,tone,0,0,false,false);
    if(row.offset>0)label(row.condition,x,y+row.offset,row.size,fog,0,0,false,false);
}
void rim20(float x,float y,float w,float h,Color c,float t=1){
    line({x,y},{x+w,y},c,t);line({x,y+h},{x+w,y+h},c,t);
    line({x,y},{x,y+h},c,t);line({x+w,y},{x+w,y+h},c,t);
}
void edge20(float x,float y,float w,float h){
    for(int i:{-1,1})for(int j:{-1,1}){
        float a=x+(i<0?w:0),b=y+(j<0?h:0);
        auto point=[&](float l,float k){return XY(a+i*l,b+j*k);};
        line(point(11,0),point(55,0),amber,1.5);line(point(0,11),point(0,55),amber,1.5);
        line(point(11,0),point(0,11),amber,2);
        line(point(14,5),point(5,14),gilding,1.5);
        line(point(14,5),point(32,5),amber);line(point(5,14),point(5,32),amber);
        line(point(22,4),point(4,22),brass);
    }
    line({x+11,y},{x+w-11,y},brass,1.3f);line({x+11,y+h},{x+w-11,y+h},brass,1.3f);
    line({x,y+11},{x,y+h-11},brass,1.3f);line({x+w,y+11},{x+w,y+h-11},brass,1.3f);
}
void panel20(float x,float y,float w,float h,Color tint){
    tablet(x,y,w,h,hex(0x101b28),brass);
    fade(x+6,y+6,w-12,h-12,opacity(tint,.14f),opacity(deep,0),true);
    edge20(x,y,w,h);
}
void lock20(float x,float y,float n,Color c){
    rim20(x-n*.67f,y-n*.15f,n*1.34f,n,c,1.7f);
    for(int d:{-1,1}){
        line({x+n*d*.42,y-n*.15},{x+n*d*.42,y-n*.75},c,1.6f);
        line({x+n*d*.42,y-n*.75},{x,y-n},c,1.6f);
    }
    diamond(x,y+.33f*n,.16f*n,c);
}
void tick20(float x,float y,Color c){
    line({x-6,y},{x-2,y+4},c,2);line({x-2,y+4},{x+7,y-6},c,2);
}
bool primary20(float x,float y,float w,float h,const FString& text,bool enabled,bool gold=false,bool coins=false){
    bool hot=enabled&&over(x,y,w,h);
    auto c=enabled?(gold?amber:jade):steel;
    tablet(x,y,w,h,c,enabled?pearl:steel);
    fade(x+10,y+2,w-20,h-4,opacity(ink,.17f),opacity(ink,0));
    fade(x+w*.5f,y+2,w*.5f-10,h-4,opacity(ink,0),opacity(ink,.2f));
    if(enabled)fade(x+12,y+3,w-24,h-6,opacity(hot?pearl:c,hot?.6f:.3f),opacity(pearl,0),true);
    for(int d:{-1,1})for(float l:{20.f,27.f})arrow(x+w*.5f+d*(w*.5f-l),y+h*.5f,-d,enabled?ink:fog,5);
    const float fit20=w-(coins?108:80);
    label(text,x+w*.5f-(coins?11:0),y+h*.5f,25,enabled?ink:fog,.5f,fit20);
    if(coins)shardIcon(x+w*.5f+6+FMath::Min(fit20,width(text,25*u.access.textScale()))*.5f,y+h*.5f,12);
    return hot&&click;
}
void arsenal(){
    using namespace flight;
    const auto& bag=u.collection.rack;
    const auto& w=bag.wardrobe;
    const int64 stamp=FDateTime::UtcNow().ToUnixTimestamp();
    const uint32 hour=uint32(stamp/3600);
    const auto& key=u.key;
    const TCHAR* tabs[]={lang(TEXT("Armory"),TEXT("Armurerie")),TEXT("Forge"),lang(TEXT("Merchant"),TEXT("Marchand")),lang(TEXT("Vault"),TEXT("Coffre"))};
    const TCHAR* ops[]={lang(TEXT("Temper"),TEXT("Renforcer")),lang(TEXT("Add"),TEXT("Ajouter")),lang(TEXT("Reforge"),TEXT("Reforger")),lang(TEXT("Purge"),TEXT("Purifier")),lang(TEXT("Refine"),TEXT("Perfectionner")),lang(TEXT("Imprint"),TEXT("Imprégner")),lang(TEXT("Seal"),TEXT("Sceller"))};
    const TCHAR* risks[]={
        lang(TEXT("Base +1 within this rarity. Keep all traits."),TEXT("Base +1 dans cette rareté. Tous les traits restent.")),
        lang(TEXT("Add one random trait to an open slot."),TEXT("Ajoute un trait aléatoire dans une place libre.")),
        lang(TEXT("Replace all unsealed traits, including imprints."),TEXT("Remplace les traits non scellés, y compris le trait imprégné.")),
        lang(TEXT("Remove a random unsealed trait."),TEXT("Retire un trait non scellé au hasard.")),
        lang(TEXT("Unsealed values can rise, fall or stay the same within their tier."),TEXT("Même palier. Les valeurs non scellées peuvent monter, baisser ou rester identiques.")),
        lang(TEXT("Choose one T2 trait on the left. One imprint per item."),TEXT("Choisis un trait T2 à gauche. Une imprégnation par objet.")),
        lang(TEXT("Select a trait on the left to protect it permanently."),TEXT("Choisis un trait à gauche pour le protéger définitivement."))};
    int& sel=u.selectedItem;
    int& hero=u.outfitHero;
    u.visibleTrait=-1;
    if(moved)u.inspectByKey=false;
    auto clear=[&](){u.focus=0;u.batch={};u.dragCell=u.heldCell=u.smithLine=u.inspectLine=-1;u.movingItems=false;u.smithChoice=0;u.resultUntil=0;u.lastLine.Reset();u.typingFilter=u.rarityMenu=false;u.atelierSheet=0;};
    if(age==0){
        clear();u.canUndoRack=false;hero=u.back==Page::Lobby||u.back==Page::Company?(u.lobby.resume?u.lobby.savedPilot:u.lobby.pilot):u.pilot;
        u.vaultTab=u.market?2:u.atelierEntry;u.smithOp=0;u.atelierEntry=0;u.market=false;u.shopPos=0;sel=0;u.shelfPage=0;
        u.itemFilter.Reset();u.filterTier=-1;u.pendingShop=-1;u.gearDetails=false;
        for(int j=0;j<bag.capacity();++j)if(bag.at(j).piece&&bag.at(j).index+1==bag.last){sel=j;u.shelfPage=j/16;}
    }
    hero=FMath::Clamp(hero,0,8);
    const int set=w.active[hero];
    const bool modal=u.pendingShop>=0||u.atelierSheet!=0;
    const bool filterOpen=u.rarityMenu;
    const bool submit=accept||key==EKeys::Gamepad_FaceButton_Bottom;
    const bool cancel=esc||key==EKeys::Gamepad_FaceButton_Right;
    const bool wasClick=click;
    if(modal||filterOpen)click=false;else u.stockHour=hour;
    auto issue=[&](int action,bool ask=false,int price=0){
        if(modal||u.action!=Action::None)return;
        u.quotedRevision=w.revision;u.askedPage=bag.pages;
        u.quotedSerial=sel>=0&&sel<166?w.items[sel].serial:0;
        u.stockHour=hour;
        if(ask){u.pendingShop=action;u.offerPrice=price;u.resultUntil=0;}
        else request(Action::Smith,action);
    };
    auto cellButton=[&](float x,float y,float width20,float h,const FString& str,bool on=false,bool enabled=true){
        const bool hot=enabled&&over(x,y,width20,h);
        box(x,y,width20,h,on?azure:hot?steel:hex(0x101925));
        rim20(x,y,width20,h,on?jade:hot?pearl:enabled?hex(0x665a49):steel,on?2:1.3f);
        if(on)box(x,y+h-3,width20,3,jade);
        label(str,x+width20*.5f,y+h*.5f,20,on?jade:enabled?pearl:fog,.5f,width20-10);
        return hot&&click;
    };
    if(!modal&&!filterOpen&&!u.typingFilter){
        if(key==EKeys::Tab)u.vaultTab=u.vaultTab==2?0:2;
        if(key==EKeys::B)u.vaultTab=3;
        if(key==EKeys::U){u.vaultTab=1;u.smithOp=0;}
        if(key==EKeys::Gamepad_RightShoulder)u.vaultTab=(u.vaultTab+1)%4;
        if(key==EKeys::Gamepad_LeftShoulder)u.vaultTab=(u.vaultTab+3)%4;
        if(key==EKeys::Tab||key==EKeys::B||key==EKeys::U||key==EKeys::Gamepad_RightShoulder||key==EKeys::Gamepad_LeftShoulder){clear();u.filterTier=-1;u.itemFilter.Reset();}
        if(key==EKeys::D||key==EKeys::Gamepad_FaceButton_Top){
            u.gearDetails=!u.gearDetails;u.inspectLine=-1;u.inspectByKey=true;
        }
        if(key==EKeys::Z&&u.canUndoRack)issue(10);
        if(key==EKeys::H||key==EKeys::F1){u.atelierSheet=key==EKeys::H?1:2;return;}
    }
    const bool arm=u.vaultTab==0,forge=u.vaultTab==1,shop=u.vaultTab==2,vault=u.vaultTab==3;
    constexpr float ax=44,ay=143,aw=468,ah=657;
    const float top20=arm?ay:122,base20=forge?700:800;
    const float header=arm?116:96;
    if(arm){
        box(-x0,-y0,x0+ax,900+2*y0,ink);box(ax+aw,-y0,1600-ax-aw+x0,900+2*y0,ink);
        box(ax,header,aw,ay-header,ink);
        box(ax,ay+ah,aw,100,ink);
        fade(ax,520,aw,152,opacity(ink,0),ink,true);box(ax,672,aw,128,ink);
        edge20(ax,ay,aw,ah);
    }else box(-x0,-y0,1600+2*x0,900+2*y0,ink);
    const auto mist=forge?hex(0xd87327):shop?hex(0x8d5946):hex(0x416891);
    fade(arm?ax+aw:-x0,header,arm?1088+x0:1600+2*x0,640,opacity(mist,.18f),opacity(ink,0),true);
    box(-x0,-y0,1600+2*x0,header+y0,ink);
    const float cy=header*.5f;
    ring(72,cy,25,amber,5,-HALF_PI,2);ring(72,cy,19,brass,5,-HALF_PI,1.7f);
    star(72,cy,18,gilding);
    title(arm?tabs[0]:TEXT("Sillage"),110,cy-13,38,pearl);
    label(arm?TEXT("S I L L A G E"):lang(TEXT("W O R K S H O P"),TEXT("A T E L I E R")),112,cy+21,17,amber);
    line({-x0,header},{1600+x0,header},brass,1.5f);
    FString funds20=num(p.coins)+lang(TEXT(" shards"),TEXT(" éclats"));
    float fw=FMath::Min(232.f,width(funds20,24*u.access.textScale()));
    const float moneyY=(!u.deferNotice()&&u.time<u.noticeUntil&&!u.notice.IsEmpty())?header-17.f:cy;
    shardIcon(1528-fw,moneyY,15);
    label(funds20,1550,moneyY,24,amber,1,232);
    const TCHAR* merchants[]={TEXT("Orme"),TEXT("Ysilde"),TEXT("Vesper")};
    const TCHAR* trades[]={lang(TEXT("Keeper of relics"),TEXT("Gardien des reliques")),lang(TEXT("Caravan master"),TEXT("Maîtresse des caravanes")),lang(TEXT("Dusk broker"),TEXT("Courtier du crépuscule"))};
    const TCHAR* roman[]={TEXT("I"),TEXT("II"),TEXT("III")};
    for(int j=1;!arm&&j<4;++j){
        const float tw=232,tx=452+(j-1)*tw,ty=0;
        bool active=j==u.vaultTab,hot=over(tx,ty,tw,header-ty);
        if(active||hot){
            fade(tx,ty,tw,header-ty,opacity(amber,0),opacity(amber,.13f),true);
            box(tx,header-3,tw,3,amber);diamond(tx+tw/2,header,8,amber);
        }
        {
            if(j==3)lock20(tx+42,cy,11,active?amber:fog);
            else if(j==2)slotBadge(tx+42,cy,14,4,active?amber:fog);
            else if(j==1)weapon(tx+42,cy,15,1,active?amber:fog);
            else slotBadge(tx+42,cy,14,2,active?amber:fog);
            title(tabs[j],tx+71,cy,26,active?amber:pearl,0,tw-86);
        }
        if(!active&&hot&&click){u.vaultTab=j;clear();u.filterTier=-1;u.itemFilter.Reset();return;}
    }
    if(arm){
        diamond(800,header,9,ink);ring(800,header,9,brass,4,0,2);
        for(int j=0;j<9;++j){
            float x=405+j*89.f;
            bool on=hero==j;
            tablet(x,14,77,82,on?azure:deep,on?jade:over(x,14,77,82)?pearl:amber);
            atelierArt(j,x+3,17,71,76,.22f,.16f,.56f,.60f);
            if(on)diamond(x+38,94,5,jade);
            if(u.back!=Page::Halt&&(hit(x,14,77,82)||(!modal&&!filterOpen&&!u.typingFilter&&dx!=0&&j==(hero+dx+9)%9))){hero=j;clear();return;}
        }
    }
    const float left=shop||vault?41:forge?1095:1115;
    const float gridW=shop?412:vault?453:forge?464:442;
    const int stride=shop?1:4;
    const int rows=shop?6:16;
    const bool navKeys=!modal&&!filterOpen&&!u.typingFilter;
    // Filters affect only the projection. Equip, swap and undo always use the real slot.
    auto filterLabel=[&](int id)->FString{
        if(id<0)return lang(TEXT("Show all"),TEXT("Tout afficher"));
        if(id<5)return rarity(id);
        if(id<11)return gearSlot(id-5);
        if(id==11)return lang(TEXT("Favorites"),TEXT("Favoris"));
        if(id==12)return lang(TEXT("Locked"),TEXT("Verrouillés"));
        return lang(TEXT("Equipped"),TEXT("Équipés"));
    };
    auto fold=[](FString value){
        value.ToLowerInline();
        for(TCHAR& c:value){
            if(c==TEXT('é')||c==TEXT('è')||c==TEXT('ê')||c==TEXT('ë'))c='e';
            if(c==TEXT('à')||c==TEXT('â'))c='a';
            if(c==TEXT('î')||c==TEXT('ï'))c='i';
            if(c==TEXT('û')||c==TEXT('ù'))c='u';
            if(c==TEXT('ô'))c='o';
            if(c==TEXT('ç'))c='c';
        }
        return value;
    };
    // Project the inventory before drawing it. The centre panel still points at the
    // actual worn serial, even if the item lives on another page of the vault.
    auto inspectSlot=[&](int j){
        const int ref=bag.equipped(hero,j);
        u.itemFilter.Reset();u.typingFilter=false;u.filterTier=5+j;
        u.resultUntil=0;u.inspectLine=-1;
        if(ref>=0){sel=ref;if(sel<160)u.shelfPage=sel/16;}
    };
    int socketHover=-1;
    const bool clearByKey=arm&&!modal&&!filterOpen&&!u.typingFilter&&cancel&&
        (u.filterTier>=0||!u.itemFilter.IsEmpty());
    if(arm){
        for(int j=0;j<6;++j)if(over(j<3?57:427,276+(j%3)*110.f,72,72)){
            socketHover=j;
            if(click)inspectSlot(j);
            break;
        }
        if(clearByKey||((u.filterTier>=0||!u.itemFilter.IsEmpty())&&click&&over(left+29,286,235,31))){
            u.filterTier=-1;u.itemFilter.Reset();u.typingFilter=false;
        }
    }
    const bool filtered=arm&&(u.filterTier>=0||!u.itemFilter.IsEmpty());
    const FString search=fold(u.itemFilter);
    auto matches=[&](int cell){
        if(!filtered)return true;
        if(cell<0||(cell>=bag.capacity()&&(cell<160||cell>=166||bag.equipped(hero,cell-160)!=cell)))return false;
        const auto it=bag.at(cell);
        if(!it.piece)return false;
        const int id=u.filterTier;
        if(id>=0&&id<5&&grade(it.piece)!=id)return false;
        if(id>=5&&id<=10&&gearSlotOf(it.index)!=id-5)return false;
        if((id==11&&!(w.items[cell].flags&1))||(id==12&&!(w.items[cell].flags&2)))return false;
        if(id==13&&bag.equipped(hero,gearSlotOf(it.index))!=cell)return false;
        if(search.IsEmpty())return true;
        FString terms=pieceName(it.index)+TEXT(" ")+gearSlot(gearSlotOf(it.index))+TEXT(" ")+pieceEffect(it.index,grade(it.piece)==4,hero);
        for(auto v:w.items[cell].traits.lines)if(v)terms+=TEXT(" ")+affixName20((v>>8)-1);
        return fold(terms).Contains(search);
    };
    int visible[160],visibleCount=0,position=-1;
    for(int i=0;i<bag.capacity();++i)if(matches(i)){
        if(sel==i)position=visibleCount;
        visible[visibleCount++]=i;
    }
    if(filtered&&position<0&&visibleCount&&!matches(sel)){
        position=0;sel=visible[0];u.smithLine=u.inspectLine=-1;u.smithChoice=0;
    }
    if(filtered&&position>=0)u.shelfPage=sel/16;
    const int pages=FMath::Max(1,(visibleCount+15)/16);
    int page=filtered?FMath::Max(0,position)/16:FMath::Clamp(u.shelfPage,0,pages-1);
    auto go=[&](int next){
        if(next<0||next>=pages||next==page)return;
        page=next;position=page*16;sel=visible[position];u.shelfPage=sel/16;
        u.smithLine=u.inspectLine=-1;u.batch={};u.smithChoice=0;u.dragCell=-1;
    };
    if(!shop&&navKeys){
        if(key==EKeys::PageUp||key==EKeys::Gamepad_LeftTrigger)go(page-1);
        if(key==EKeys::PageDown||key==EKeys::Gamepad_RightTrigger)go(page+1);
    }
    if(navKeys){
        const int delta=(arm?0:dx)+int(key==EKeys::Gamepad_DPad_Right)-int(key==EKeys::Gamepad_DPad_Left)+(arm?1:stride)*dy+stride*(int(key==EKeys::Gamepad_DPad_Down)-int(key==EKeys::Gamepad_DPad_Up));
        if(delta){
            if(shop){u.shopPos=(u.shopPos+6+delta)%6;u.inspectLine=-1;}
            else if(visibleCount){
                const int entries=FMath::Min(16,visibleCount-page*16);
                sel=visible[page*16+(FMath::Max(0,position)%16+16*entries+delta)%entries];
                u.shelfPage=sel/16;u.smithLine=u.inspectLine=-1;u.smithChoice=0;
            }
        }
    }
    if(sel<0||sel>=166)sel=0;
    int occupied=0;for(int i=0;i<bag.capacity();++i)occupied+=bag.at(i).piece!=0;
    panel20(left,top20,gridW,base20-top20,hex(0x658ba0));
    const float gy=top20+37;
    title(shop?lang(TEXT("Market stall"),TEXT("Étal du marchand")):vault?lang(TEXT("My items"),TEXT("Mes objets")):lang(TEXT("Shared inventory"),TEXT("Inventaire commun")),left+25,gy,29,amber,0,vault?180:gridW-145);
    int available=6;
    if(hour==bag.rotation)for(int j=0;j<6;++j)available-=bool(bag.sold&(1<<j));
    label(shop?num(available)+lang(TEXT(" / 6 offers"),TEXT(" / 6 offres")):num(occupied)+TEXT(" / ")+num(bag.capacity()),left+gridW-24,gy,19,fog,1,shop?106:87);
    if(vault&&cellButton(left+210,gy-17,109,34,u.movingItems?lang(TEXT("Done"),TEXT("Terminer")):lang(TEXT("Move"),TEXT("Déplacer")),u.movingItems)){
        u.movingItems=!u.movingItems;u.batch={};u.heldCell=-1;
    }
    if(arm){
        if(cellButton(left+29,236,223,46,u.itemFilter.IsEmpty()?lang(TEXT("Search…"),TEXT("Rechercher…")):u.itemFilter,u.typingFilter))u.typingFilter=!u.typingFilter;
        else if(click)u.typingFilter=false;
        if(u.itemFilter.IsEmpty()){ring(left+51,257,8,fog,20);line({left+57,263},{left+63,269},fog,2);}
        if(cellButton(left+261,236,151,46,filterLabel(u.filterTier),u.rarityMenu)||(navKeys&&(key==EKeys::R||key==EKeys::Gamepad_LeftThumbstick))){
            u.rarityCursor=u.filterTier+1;u.rarityMenu=true;
        }
        if(filtered){
            const bool resetHot=over(left+29,286,235,31);
            label(lang(TEXT("Esc   Show all"),TEXT("Échap   Tout afficher")),left+30,301,18,resetHot?pearl:jade,0,230);
            label(num(visibleCount),left+410,301,17,jade,1,64);
        }
        if(u.typingFilter&&!modal){
            const auto letter=key.GetFName().ToString();
            if(key==EKeys::BackSpace&&!u.itemFilter.IsEmpty())u.itemFilter.LeftChopInline(1);
            else if(letter.Len()==1&&u.itemFilter.Len()<20)u.itemFilter+=letter;
            else if(key==EKeys::SpaceBar&&u.itemFilter.Len()<20)u.itemFilter+=TEXT(" ");
            if(cancel||key==EKeys::Enter){u.typingFilter=false;if(cancel)u.itemFilter.Reset();return;}
        }
    }
    int hovered=-1,tabHover=-1;
    if(vault)for(int j=0;j<10;++j){
        const float x=left+24+j*40.7f;
        if(cellButton(x,187,36,35,j<bag.pages?num(j+1):TEXT(""),page==j,j<bag.pages))go(j);
        if(j>=bag.pages)lock20(x+18,204,7,brass);
        if(j<bag.pages&&over(x,187,36,35))tabHover=j;
    }
    if(arm||forge){
        float y=arm?756.f:196.f;
        line({left+30,y-29},{left+gridW-30,y-29},steel);
        label(TEXT("Page  ")+num(page+1)+TEXT(" / ")+num(pages),left+gridW/2,y,20,fog,.5f,180);
        for(int d:{-1,1}){
            float x=left+gridW/2+d*112;
            bool enabled=page+d>=0&&page+d<pages;
            arrow(x,y,d,!enabled?steel:over(x-24,y-20,48,40)?jade:amber,8);
            if(enabled&&hit(x-24,y-20,48,40)){go(page+d);break;}
        }
    }
    auto move=[&](int src,int dest){
        if(src<0||!bag.at(src).piece||dest<0||src==dest)return;
        u.moveFrom=src;u.moveTo=dest;issue(0);u.heldCell=-1;
    };
    auto assign=[&](int src,int slot){u.moveFrom=src;u.moveTo=slot;issue(6);};
    for(int j=0;j<rows;++j){
        const int pos=page*16+j;
        const int cell=pos<visibleCount?visible[pos]:0;
        const auto it=shop?Arsenal::stock(hour,j):bag.at(cell);
        const float pitch=(gridW-(arm?51.f:40.f))/4;
        const float x=left+(arm?30:24)+(shop?0:(j%4)*pitch),y=shop?185+j*87.f:(arm?318.f:forge?229.f:232.f)+(j/4)*(arm?96.f:forge?114.f:125.f);
        const float width20=shop?gridW-48:pitch-8,h=shop?80.f:arm?87.f:forge?108.f:118.f;
        const bool hot=over(x,y,width20,h),lit=shop?u.shopPos==j:sel==cell;
        const bool marked=vault&&u.batch.selected[cell].piece;
        const auto hue=it.piece?rarityColor(grade(it.piece)):steel;
        const float mid=x+width20*.5f;
        if(!shop&&pos>=visibleCount){rim20(x,y,width20,h,steel);diamond(mid,y+h/2,3,steel);continue;}
        if(hot)hovered=cell;
        const bool focus20=(lit&&it.piece)||marked;
        box(x,y,width20,h,focus20?azure:hot?deep:opacity(ink,.56f));
        rim20(x,y,width20,h,focus20?jade:hot?pearl:arm&&it.piece?hue:steel,focus20?2.5f:1.4f);
        if(focus20){
            box(x+3,y+3,4,h-6,jade);tri({x+width20-18,y},{x+width20,y+18},{x+width20,y},jade);
        }
        if(it.piece){
            const float sz=shop?64.f:vault?75.f:forge?71.f:78.f;
            const float px=shop?x+10:mid-sz/2,py=y+(shop?8:arm?4:6);
            fade(px,py,sz,sz,opacity(hue,.025f),opacity(hue,.13f),true);
            jewel20(it.index,px+3,py+3,sz-6);
            if(!arm)rim20(px,py,sz,sz,opacity(hue,.85f),1.5f);
            if(shop){
                label(pieceName(it.index),x+90,y+24,22,lit?jade:pearl,0,width20-103);
                const bool sold=hour==bag.rotation&&(bag.sold&(1<<j));
                FString amount=sold?lang(TEXT("Sold"),TEXT("Vendu")):num(Arsenal::cost(it));
                label(amount,x+90,y+54,20,amber);
                if(!sold)shardIcon(x+101+width(amount,20*u.access.textScale()),y+54,10);
            }else{
                const bool worn=bag.equipped(hero,gearSlotOf(it.index))==cell;
                const bool safe=bag.protectedCopy(cell);
                const auto flags=w.items[cell].flags;
                const auto status=marked?lang(TEXT("Selected"),TEXT("Sélection")):flags&2?lang(TEXT("Locked"),TEXT("Verrouillé")):flags&1?lang(TEXT("Favorite"),TEXT("Favori")):worn?lang(TEXT("Equipped"),TEXT("Équipé")):lang(TEXT("In use"),TEXT("Utilisé"));
                if(!arm){
                    FString hint=safe||marked?FString(status):vault?TEXT("+")+num(4+grade(it.piece)*6):FString(gearSlot(gearSlotOf(it.index)));
                    if(vault&&!marked&&!safe)shardIcon(mid+22,y+h-19,9);
                    label(hint,mid-(vault&&!marked&&!safe?5:0),y+h-18,18,marked?jade:safe?fog:amber,.5f,width20-10);
                }
                if(safe||marked){
                    float bx=arm&&worn?x+width20-13:x+13,by=arm&&worn?y+h-13:y+13;
                    box(bx-11,by-11,22,22,ink);rim20(bx-11,by-11,22,22,worn?jade:steel);
                    if(flags&2)lock20(bx,by,7,amber);
                    else if(flags&1)star(bx,by,9,amber);
                    else if(worn||marked)tick20(bx,by,jade);
                    else lock20(bx,by,7,fog);
                }
                if(u.heldCell==cell)ring(mid,y+44,36,amber,6,0,3);
            }
        }else ring(mid,y+h*.5f,5,steel,4);
        if(!click||!hot)continue;
        if(shop){u.shopPos=j;u.inspectLine=-1;u.resultUntil=0;continue;}
        sel=cell;u.shelfPage=sel/16;u.smithLine=u.inspectLine=-1;u.smithChoice=0;u.resultUntil=0;
        if(vault&&u.movingItems){if(u.heldCell>=0){move(u.heldCell,cell);u.heldCell=-1;}else if(it.piece)u.heldCell=cell;}
        else if(it.piece&&(arm||vault)){u.dragCell=cell;u.grabX=mx;u.grabY=my;u.dragMoved=false;}
    }
    if(shop){
        const int seconds=3600-int(stamp%3600);
        line({left+24,728},{left+gridW-24,728},steel);
        ring(left+45,753,9,amber,20);line({left+45,746},{left+45,753},amber,2);line({left+45,753},{left+50,756},amber,2);
        label(lang(TEXT("Restock in"),TEXT("Renouvellement dans")),left+66,754,19,pearl,0,gridW-196);
        label(FString::Printf(TEXT("%02d:%02d"),seconds/60,seconds%60),left+gridW-34,754,25,jade,1,96);
    }else if(vault&&u.reserveCount&&!u.movingItems){
        const auto caption6=shortcut(TEXT("K"),TEXT("RS"),lang(TEXT("Recover reserve"),TEXT("Retirer de la réserve")))+TEXT("   ·   ")+num(u.reserveCount);
        if(cellButton(left+24,735,gridW-48,46,caption6,true)||(navKeys&&(key==EKeys::K||key==EKeys::Gamepad_RightThumbstick)))
            request(Action::ClaimReserve);
    }else if(vault)label(u.movingItems?lang(TEXT("Choose a piece, then a destination."),TEXT("Choisis une pièce puis sa destination.")):lang(TEXT("Drag an item to a slot or page."),TEXT("Glisse un objet sur une case ou une page.")),left+24,764,18,fog,0,gridW-48);
    if(arm){
        box(153,164,202,40,ink);rim20(153,164,202,40,steel);
        const bool wornSlotHovered=socketHover>=0&&bag.equipped(hero,socketHover)>=0;
        label(wornSlotHovered?lang(TEXT("Right click · Unequip"),TEXT("Clic droit · Déséquiper")):
            lang(TEXT("Click a slot · Filter"),TEXT("Clic sur case · Filtrer")),254,184,19,pearl,.5f,188);
        if(cellButton(363,164,41,40,u.stillHero?TEXT(">"):TEXT("II")))u.stillHero=!u.stillHero;
        for(int j=0;j<6;++j){
            float x=j<3?57:427,y=276+(j%3)*110.f;
            int ref=bag.equipped(hero,j);auto it=bag.at(ref);
            box(x,y,72,72,ink);
            if(it.piece)fade(x+1,y+1,70,70,opacity(ink,.9f),opacity(rarityColor(grade(it.piece)),.21f),true);
            rim20(x,y,72,72,over(x,y,72,72)?jade:it.piece?rarityColor(grade(it.piece)):brass,2);
            if(it.piece)jewel20(it.index,x+4,y+4,64);
            else slotBadge(x+36,y+36,20,j,brass);
            if(u.dragCell>=0&&u.dragMoved&&gearSlotOf(bag.at(u.dragCell).index)==j){
                rim20(x-6,y-6,84,84,jade,3);
                arrow(j<3?x+93:x-21,y+36,j<3?-1:1,jade,10);
                box(x-14,y+78,100,25,ink);
                label(gearSlot(j),x+36,y+90,17,jade,.5f,98);
            }
            if(u.filterTier==j+5){rim20(x-3,y-3,78,78,jade,2);diamond(x+36,y+75,5,jade);}
            if(socketHover==j&&navKeys&&key==EKeys::RightMouseButton&&ref>=0)assign(-1,j);
        }
        title(fr(Pilots[hero].name),277,677,32,pearl,.5f,418);
        label(lang(TEXT("ACTIVE LOADOUT"),TEXT("CONFIGURATION ACTIVE")),277,718,17,fog,.5f,314);
        for(int j=0;j<3;++j)if(cellButton(106+j*116,736,108,45,j==0?TEXT("I"):j==1?TEXT("II"):TEXT("III"),j==set)||
            (navKeys&&(digit(key)==j+1||(!u.gearDetails&&!u.holdAlt&&key==EKeys::Gamepad_FaceButton_Left&&j==(set+1)%3)))){u.moveTo=j;issue(7);}
    }
    if(u.dragCell>=0&&!modal){
        int src=u.dragCell;
        u.dragMoved|=FMath::Abs(mx-u.grabX)+FMath::Abs(my-u.grabY)>7;
        if(!u.heldMouse&&!click){
            if(!u.dragMoved&&vault&&hovered==src)u.batch.toggle(bag,src);
            else if(!u.dragMoved&&arm&&hovered==src&&bag.at(src).piece){
                const int wornSlot=gearSlotOf(bag.at(src).index);
                if(bag.equipped(hero,wornSlot)==src)inspectSlot(wornSlot);
            }
            else if(u.dragMoved&&socketHover==gearSlotOf(bag.at(src).index))assign(src,socketHover);
            else if(u.dragMoved&&hovered>=0)move(src,hovered);
            else if(u.dragMoved&&tabHover>=0&&tabHover!=page){
                for(int i=tabHover*16;i<tabHover*16+16;++i)if(!bag.at(i).piece){move(src,i);break;}
            }
            u.dragCell=-1;
        }
    }
    const int cell=vault&&u.heldCell>=0?u.heldCell:sel;
    const auto it=shop?Arsenal::stock(hour,u.shopPos):bag.at(cell);
    const int slot=gearSlotOf(it.index),old=bag.equipped(hero,slot);
    const auto previous=bag.at(old);
    const auto& meta=w.items[cell];
    const int q=grade(it.piece);
    const auto ins=shop?rollMods(slot,q,hour*13+u.shopPos):meta.traits;
    const float sx=arm?534.f:forge?41.f:961.f,sw=arm?557.f:forge?557.f:598.f;
    const bool details=u.gearDetails||u.holdAlt;
    panel20(sx,top20,sw,base20-top20,it.piece?rarityColor(q):steel);
    int inspection=-1,inspectedValue=0;
    if(it.piece&&(shop||matches(cell))){
        const auto hue=rarityColor(q);
        if((arm||shop)&&u.focus==1){
            const bool removing=arm&&old==sel;
            title(lang(TEXT("Comparison"),TEXT("Comparaison")),sx+25,181,23,amber);
            const float offset20=sx+sw*.5f-1267.f;
            x0+=offset20;mx-=offset20;
            compareGear(hero,slot,family(design(it.piece))-1,previous,it,shop,removing);
            x0-=offset20;mx+=offset20;
            line({sx+24,547},{sx+sw-24,547},brass);
            int lost=0;
            if(old>=0)for(auto z:w.items[old].traits.lines)if(z){
                bool kept=false;
                if(!removing)for(auto line20:ins.lines)if((z>>8)==(line20>>8))kept=true;
                if(kept)continue;
                int code=(z>>8)-1;
                label(TEXT("-  ")+affixName20(code),sx+25,568+25*lost,16,ember,0,sw-162);
                label(affixValue20(code,z&255),sx+sw-25,568+25*lost++,16,fog,1,123);
            }
            if(!lost)label(lang(TEXT("No affixes removed"),TEXT("Aucun affixe retiré")),sx+25,571,18,jade);
        }else{
        const float head=top20+(forge?58:68);
        diamond(sx+85,head,forge?53:56,opacity(hue,.17f));ring(sx+85,head,forge?53:56,hue,4);
        jewel20(it.index,sx+48,head-37,74);
        label(FString(rarity(q))+TEXT(" · ")+gearSlot(slot)+(shop?FString():TEXT(" · #")+num(meta.serial)),sx+154,head-31,20,hue,0,sw-178);
        title(pieceName(it.index),sx+154,head,28,pearl,0,sw-174);
        FString identity=previous.piece?FString(lang(TEXT("Worn · "),TEXT("Porté · ")))+pieceName(previous.index)+TEXT(" #")+num(w.items[old].serial):lang(TEXT("Nothing equipped"),TEXT("Emplacement vide"));
        const bool safe=bag.protectedCopy(cell);
        FString protection=meta.flags&2?lang(TEXT("Locked"),TEXT("Verrouillé")):meta.flags&1?lang(TEXT("Favorite"),TEXT("Favori")):safe?lang(TEXT("In a loadout"),TEXT("En tenue")):lang(TEXT("Free"),TEXT("Libre"));
        if(forge||vault)identity=(vault?FString(lang(TEXT("Dismantle"),TEXT("Démontage"))):FString(lang(TEXT("Shared inventory"),TEXT("Inventaire commun"))))+TEXT(" · ")+protection;
        label(identity,sx+154,head+30,18,fog,0,sw-179);
        const float sep=head+(forge?55:58);
        line({sx+28,sep},{sx+sw-28,sep},brass);diamond(sx+sw/2,sep,7,amber);diamond(sx+sw/2,sep,4,ink);
        const float ty=forge?304:arm?358:354;
        const FString effectText=pieceEffect(it.index,q==4,hero);
        // Paint a single text block. At large sizes, painting the trait
        // over the item could leave the descenders of a third line visible.
        auto itemRules=[&](){
            // Bound the translated effect separately from the legendary signature.
            float body20=FMath::RoundToFloat(20*u.access.textScale());
            auto lineCount=[&](float fontSize){
                TArray<FString> words;effectText.ParseIntoArrayWS(words);
                int n=1;FString row;
                for(const auto& word:words){
                    FString next=row.IsEmpty()?word:row+TEXT(" ")+word;
                    if(!row.IsEmpty()&&width(next,fontSize)>sw-65){++n;row=word;}else row=next;
                }return n;
            };
            float room=ty-sep-14-(q==4?23:0);
            while(body20>14&&lineCount(body20)*body20*1.22f>room)body20-=.5f;
            paragraph(effectText,sx+32,sep+5+body20*.6f,body20,sw-65,pearl,0,false,true);
            if(!modal&&over(sx+24,sep,sw-48,room))
                inspectArea(sx+24,sep,sw-48,room,pieceName(it.index),terms(effectText),effectText,&previewRun(hero,false));
            if(q==4){
                const auto signature=legendaryText(it.index,hero);
                label(signature,sx+32,ty-24,18,amber,0,sw-64);
                if(!modal&&over(sx+24,ty-37,sw-48,25))
                    inspectArea(sx+24,ty-37,sw-48,25,pieceName(it.index),terms(signature),gradeText(slot,hero)+TEXT("  ")+signature,&previewRun(hero,false));
            }
        };
        const bool choosing=forge&&u.smithOp==5;
        const float tx=sx+32,curr=sx+sw-190,nextCol=sx+sw-31,deltaCol=curr+22;
        const auto rule=[&](float at){line({tx,at},{nextCol,at},opacity(steel,.9f));};
        auto stat=[&](int v)->FString{
            if(!v)return TEXT("—");
            return FString(slot==2||slot==5?TEXT("−"):TEXT("+"))+(slot==1?decimal(v*.5f)+TEXT(" pts"):num(v)+TEXT("%"));
        };
        auto arrow20=[&](int diff,float y){
            if(!diff){line({deltaCol-5,y},{deltaCol+5,y},fog);arrow(deltaCol+4,y,1,fog,3);return;}
            float d=diff>0?1:-1;
            tri({deltaCol-5,y+3*d},{deltaCol+5,y+3*d},{deltaCol,y-5*d},d>0?jade:ember);
        };
        const TCHAR* attrs[]={lang(TEXT("Damage"),TEXT("Dégâts")),lang(TEXT("Critical Strike Chance"),TEXT("Chance de Coup critique")),lang(TEXT("Damage taken"),TEXT("Dégâts reçus")),lang(TEXT("Movement Speed"),TEXT("Vitesse de déplacement")),lang(TEXT("Attack Speed"),TEXT("Vitesse d’attaque")),lang(TEXT("{power} Cooldown"),TEXT("Recharge de {power}"))};
        const int first=forge?roll(it.piece):previous.piece?roll(previous.piece):0;
        const int second=roll(it.piece)+int(forge&&u.smithOp==0&&bag.craftPrice(cell,0,-1));
        label(lang(TEXT("BASE & TRAITS"),TEXT("BASE ET TRAITS")),tx,ty,18,fog,0,sw-340);
        label(forge?lang(TEXT("CURRENT"),TEXT("ACTUEL")):vault?lang(TEXT("PROTECTION"),TEXT("PROTECTION")):lang(TEXT("WORN"),TEXT("ÉQUIPÉ")),curr,ty,18,fog,1,129);
        label(forge?lang(TEXT("PREVIEW"),TEXT("APERÇU")):vault?lang(TEXT("ITEM"),TEXT("OBJET")):shop?lang(TEXT("OFFER"),TEXT("OFFRE")):lang(TEXT("SELECTED"),TEXT("SÉLECTION")),nextCol,ty,18,jade,1,126);
        rule(ty+14);
        label(bindActions(attrs[slot],hero),tx,ty+32,21,pearl,0,sw-342);
        label(vault?protection:stat(first),curr,ty+32,20,pearl,1,117);
        if(!vault)arrow20(second-first,ty+32);
        label(stat(second),nextCol,ty+32,21,!vault&&second>first?jade:!vault&&second<first?ember:pearl,1,119);
        rule(ty+49);
        int choices[120],count20=0;
        if(choosing)for(int k=0;k<120;++k)if(bag.canInscribe(cell,k))choices[count20++]=k;
        if(forge&&navKeys&&(u.smithOp==6||choosing)&&(key==EKeys::Gamepad_FaceButton_Left||key==EKeys::T)){
            u.inspectByKey=true;
            for(int step=1;step<=6;++step){int row=(u.inspectLine+step)%6;
                if(choosing?row+6*u.smithChoice<count20:ins.lines[row]!=0){u.inspectLine=row;u.smithLine=choosing?choices[row+6*u.smithChoice]:row;break;}}
        }
        if(details&&navKeys&&!choosing&&(!forge||u.smithOp!=6)&&
           (key==EKeys::T||key==EKeys::Gamepad_FaceButton_Left)){
            u.inspectByKey=true;
            // After the last affix, return to the item and its two
            // legendary rules. A blank slot never traps the cursor.
            for(int step=1;step<=7;++step){
                const int row=(u.inspectLine+1+step)%7-1;
                if(row<0||ins.lines[row]){u.inspectLine=row;break;}
            }
        }
        auto tuple20=[&](float right,float y,int code,int v,Color tone,float compact){
            if(compact>0){
                label(TEXT("T")+num(modTier(v))+TEXT("  ")+affixValue20(code,v),right,y,compact,tone,1,94,false,false);
                return;
            }
            float tx20=right-98;
            box(tx20-14,y-11,28,22,opacity(brass,.22f));rim20(tx20-14,y-11,28,22,brass);
            label(TEXT("T")+num(modTier(v)),tx20,y,15,pearl,.5f,26);
            label(affixValue20(code,v),right,y,19,tone,1,81);
        };
        int removed=0;
        if((arm||shop)&&old>=0)for(auto a:w.items[old].traits.lines)if(a){
            bool found=false;
            for(auto b:ins.lines)found|=(a>>8)==(b>>8);
            if(!found)++removed;
        }
        for(int i=0;i<6;++i){
            // The imprint picker is one list. Only worn traits split into
            // prefixes and suffixes with a separate heading in the middle.
            const float step20=choosing?38:forge?32:35;
            const float y=choosing?ty+102+i*step20:ty+99+(i/3)*4*step20+(i%3)*step20;
            if(i%3==0){
                int filled=0,prior=0;for(int j=i;j<i+3;++j){
                    filled+=ins.lines[j]!=0;
                    if(old>=0)prior+=w.items[old].traits.lines[j]!=0;
                }
                FString familyName=choosing?lang(TEXT("Choose a T2 trait"),TEXT("Choisir un trait T2")):i?lang(TEXT("Suffixes"),TEXT("Suffixes")):lang(TEXT("Prefixes"),TEXT("Préfixes"));
                float hy=y-step20;
                if(!choosing||!i){
                    box(tx-2,hy-14,sw-60,28,opacity(brass,.10f));
                    int free20=modLimit(q)-filled;
                    label(familyName.ToUpper(),tx+4,hy,18,amber,0,choosing?sw-80:106);
                    if(!choosing){
                        if(free20)label(TEXT("· ")+num(free20)+(free20>1?lang(TEXT(" open"),TEXT(" libres")):lang(TEXT(" open"),TEXT(" libre"))),tx+115,hy,17,jade,0,sw-450);
                        FString count=num(filled)+TEXT(" / ")+num(modLimit(q));
                        label(forge?count:!vault&&previous.piece?num(prior)+TEXT(" / ")+num(modLimit(grade(previous.piece))):FString(),curr,hy,19,amber,1,102);
                        label(count,nextCol-3,hy,19,amber,1,101);
                    }
                }
            }
            int pos=i+u.smithChoice*6;
            int x=choosing?(pos<count20?(choices[pos]+1)*256:0):ins.lines[i];
            if(!x){
                if(!choosing&&i%3<modLimit(q)){
                    label(lang(TEXT("Open slot"),TEXT("Emplacement libre")),tx+4,y,17,fog);
                    if(forge&&u.smithOp==1)label(TEXT("?"),nextCol,y,18,jade,1);
                    rule(y+step20*.47f);
                }
                continue;
            }
            int code=(x>>8)-1;
            const bool can=forge&&!(meta.flags&2)&&(choosing||(u.smithOp==6&&!meta.seal));
            const int target=choosing?code:i;
            const bool hot=!modal&&!filterOpen&&!u.inspectByKey&&over(tx-4,y-step20/2,sw-55,step20);
            if(can&&hot&&click){u.smithLine=u.smithLine==target?-1:target;u.inspectLine=i;u.resultUntil=0;}
            const bool picked=can&&u.smithLine==target;
            const bool focused=u.inspectByKey&&(details||picked)&&u.inspectLine==i;
            if(picked||hot||focused)box(tx-4,y-step20/2,sw-54,step20-1,picked?hex(0x265354):azure);
            if(hot||focused){
                inspection=code;
                inspectedValue=x&255;
            }
            const bool sealed=forge&&!choosing&&meta.seal==i+1;
            if(can){
                box(tx+2,y-9,18,18,picked?jade:deep);rim20(tx+2,y-9,18,18,jade,1.4f);
                if(picked)tick20(tx+11,y,ink);
            }else if(sealed)lock20(tx+11,y,9,amber);
            float offset=can||sealed?28.f:0.f;
            const bool inactive=code%10==3&&hero!=8;
            int was=0;
            if(old>=0&&!vault)for(auto z:w.items[old].traits.lines)if((z>>8)==code+1)was=z&255;
            const int v=x&255,t=choosing?2:modTier(v);
            const bool range=choosing||details;
            FString span;
            if(range)span=TEXT("T")+num(t)+TEXT("   ")+affixValue20(code,modMin(t))+TEXT(" … ")+affixValue20(code,modMax(t));
            const float reserve=range?FMath::Min(251.f,width(span,18*u.access.textScale())):
                (forge||was)?271.f:187.f;
            const auto row=affixRow20(code,inactive,sw-74-offset-reserve,step20,!range);
            drawAffix20(row,tx+offset,y,inactive?fog:picked?jade:pearl);
            const float valueY=row.lift?y-row.offset:y;
            const float sizeValue=row.lift?row.size:19.f;
            if(range)label(span,nextCol,valueY,row.lift?row.size:18.f,jade,1,251,false,!row.lift);
            else{
                if(forge||was)tuple20(curr,valueY,code,forge?v:was,pearl,row.lift?row.size:0.f);
                else label(TEXT("—"),curr,valueY,sizeValue,fog,1,0,false,!row.lift);
                if(forge&&(sealed||picked))label(lang(TEXT("Sealed"),TEXT("Scellé")),nextCol,valueY,sizeValue,jade,1,116,false,!row.lift);
                else if(forge&&u.smithOp>=2&&u.smithOp<=4)label(TEXT("?"),nextCol,valueY,sizeValue,amber,1,0,false,!row.lift);
                else{
                    if(!vault&&!forge)arrow20(v-was,valueY);
                    tuple20(nextCol,valueY,code,v,!forge&&!vault&&was!=v?(was>v?ember:jade):pearl,row.lift?row.size:0.f);
                }
            }
            rule(y+step20*.47f);
        }
        if(choosing&&count20>6){
            int maxPage=(count20-1)/6;
            if(cellButton(sx+25,622,63,33,TEXT("<"))||(navKeys&&key==EKeys::Q)){u.smithChoice=(u.smithChoice+maxPage)%(maxPage+1);u.smithLine=u.inspectLine=-1;}
            if(cellButton(sx+sw-88,622,63,33,TEXT(">"))||(navKeys&&(key==EKeys::E||key==EKeys::Gamepad_RightThumbstick))){u.smithChoice=(u.smithChoice+1)%(maxPage+1);u.smithLine=u.inspectLine=-1;}
            label(num(u.smithChoice+1)+TEXT(" / ")+num(maxPage+1),sx+sw/2,639,18,fog,.5f);
        }
        FString note=details?lang(TEXT("T / X    Inspect next trait"),TEXT("T / X    Examiner le trait suivant")):lang(TEXT("T1 is best · D / Y   Trait details"),TEXT("T1 est le meilleur palier · D / Y   Détails des traits"));
        if(vault)note=safe?lang(TEXT("Protected from dismantling."),TEXT("Protégé du démontage.")):TEXT("+")+num(4+grade(it.piece)*6)+lang(TEXT(" shards if dismantled."),TEXT(" éclats au démontage."));
        if(forge&&u.smithOp==6)note=lang(TEXT("Click once to select, again to clear."),TEXT("Un clic sélectionne un trait. Un second annule le choix."));
        if(removed)note=FString(lang(TEXT("Traits lost"),TEXT("Traits perdus")))+TEXT(" · ")+num(removed)+lang(TEXT("     C  Compare"),TEXT("     C  Comparer"));
        if(details&&inspection<0&&!choosing&&!modal&&(!forge||u.smithOp!=6)&&
           u.inspectLine<0&&tipName.IsEmpty()&&!moved){
            tipName=pieceName(it.index);
            tipLine=effectText;
            if(q==4)tipLine+=TEXT("  ")+gradeText(slot,hero)+TEXT("  ")+legendaryText(it.index,hero);
            tipBits=terms(tipLine);tipX=sx+sw*.5f;tipY=431;tipRun=&previewRun(hero,false);
        }
        if(inspection>=0)note=affixRule20(inspection);
        label(note,tx,forge?675:arm?696:753,18,removed&&inspection<0?ember:fog,0,sw-62);
        if(inspection>=0&&!modal&&!filterOpen){
            // Keep the inspected row and the comparison in place. Reuse
            // the space above them, independent of pointer position.
            u.visibleTrait=inspection;
            const float gap20=14.f,traitWidth=sw-64,stepLine=(ty-sep-10.f)/3.f;
            const float startLine=sep-6+stepLine*.5f;
            const float size20=FMath::Min(stepLine*.87f,19*u.access.textScale());
            auto traitText=[&](int code,int amount20,int tier20,bool test){
                const FString value=choosing?FString():TEXT("   ")+affixValue20(code,amount20);
                const FString name20=affixName20(code,true)+value;
                const FString span20=TEXT("T")+num(tier20)+TEXT("  ")+affixValue20(code,modMin(tier20))+
                    TEXT(" … ")+affixValue20(code,modMax(tier20));
                const FString condition=affixGate20(code),ruleText=affixResult20(code);
                const float full=width(name20,size20)+width(span20,size20);
                const float sizeTitle=size20*FMath::Min(1.f,(traitWidth-gap20)/FMath::Max(1.f,full));
                if(test){
                    auto fitted=[&](const FString& str,float font){
                        return font*FMath::Min(1.f,traitWidth/FMath::Max(1.f,width(str,font)));
                    };
                    const FString cap20=affixRule20(code);
                    // Measure a worn / sealed row and a T2 choice with its
                    // range. Both reserve a 28-unit checkbox or lock.
                    const bool muted=code%10==3&&hero!=8;
                    const auto fixed=affixRow20(code,muted,557-74-28-271,32,true);
                    const auto range=affixRow20(code,muted,557-74-28-251,choosing?38:32,false);
                    const auto summary=affixRow20(code,false,350,35,false);
                    u.measuredTraits.Add(FString::Printf(
                        TEXT("%d\t%d\t%d\t%d\t%d\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%s\t%s\t%s\t%s\t%s"),
                        hero,u.access.text,code,amount20,tier20,stepLine,sizeTitle,fitted(condition,size20),
                        fitted(ruleText,size20),fitted(cap20,18*u.access.textScale()),
                        fixed.size,range.size,summary.size,*name20,*span20,*condition,*ruleText,*cap20));
                    return;
                }
                box(sx+20,sep-8,sw-40,ty-sep-8,ink);
                rim20(sx+20,sep-8,sw-40,ty-sep-8,jade);
                // size20 already incorporates the accessibility setting.
                label(name20,tx,startLine,sizeTitle,pearl,0,0,false,false);
                label(span20,nextCol,startLine,sizeTitle,gilding,1,0,false,false);
                label(condition,tx,startLine+stepLine,size20,jade,0,traitWidth,false,false);
                label(ruleText,tx,startLine+2*stepLine,size20,pearl,0,traitWidth,false,false);
            };
            traitText(inspection,inspectedValue,choosing?2:modTier(inspectedValue),false);
            if(u.measureTraits)for(int code=0;code<120;++code){
                if(choosing)traitText(code,0,2,true);
                else for(int tier20=1;tier20<=5;++tier20)
                    traitText(code,modMax(tier20),tier20,true);
            }
        }else itemRules();
        }
        if(arm){
            bool remove=old==sel;
            FString action=FString(lang(TEXT("Enter     "),TEXT("Entrée     ")))+(remove?lang(TEXT("Unequip"),TEXT("Déséquiper")):lang(TEXT("Equip"),TEXT("Équiper")))+TEXT(" · ")+roman[set];
            if(primary20(sx+32,720,sw-64,55,action,true,remove)||(navKeys&&(submit||(remove&&key==EKeys::Delete))))assign(remove?-1:sel,slot);
        }
    }else{
        crest(sx+sw/2,328,57,brass);
        title(lang(TEXT("Shared vault"),TEXT("Coffre commun")),sx+sw/2,452,32,amber,.5f,sw-50);
        if(filtered)paragraph(lang(TEXT("No matching items. Select Show all to clear the filters."),TEXT("Aucun objet correspondant. Choisis Tout afficher pour effacer les filtres.")),sx+sw/2,515,22,sw-78,pearl,.5f);
        else paragraph(lang(TEXT("Select an item or visit the merchant. Finish the act to keep your finds."),TEXT("Sélectionne un objet ou visite le marchand. Termine l’acte pour garder le butin.")),sx+sw/2,515,22,sw-78,pearl,.5f);
    }
    if(!arm){
        const float cx=forge?621.f:shop?474.f:516.f,cw=forge?451.f:shop?468.f:423.f;
        const float h=forge?290.f:394.f;
        const float bottom20=top20+h;
        const int actor=forge?3:u.trader;
        const float uvY=vault?.619f:actor==2?.512f:.012f;
        const float uvH=vault?.377f:forge?.61f:.442f;
        atelierArt(forge?10:11,cx+2,top20+2,cw-4,h-4,vault||actor==1?.501f:0.f,uvY,.495f,uvH);
        fade(cx+2,bottom20-(vault?284:197),cw-4,vault?280:195,opacity(ink,0),ink,true);
        if(vault)fade(cx+2,238,cw-4,200,opacity(ink,0),opacity(ink,.61f),true);
        edge20(cx,top20,cw,h);
        if(shop){
            for(int d:{-1,1}){
                float x=cx+cw/2+d*(cw/2-33);
                if(cellButton(x-19,top20+168,38,45,TEXT("")))u.trader=(u.trader+3+d)%3;
                arrow(x,top20+190,d,amber);
            }
            if(navKeys&&(key==EKeys::M||key==EKeys::Gamepad_Special_Right))u.trader=(u.trader+1)%3;
        }
        FString speech;
        if(!vault){
            const TCHAR* talk[]={lang(TEXT("A keener edge, the same soul."),TEXT("Un fil plus vif, la même âme.")),lang(TEXT("Room for another rune?"),TEXT("Une place pour une autre rune ?")),lang(TEXT("Seal what you love first."),TEXT("Scelle d’abord ce qui t’est cher.")),lang(TEXT("The flame chooses what goes."),TEXT("La flamme choisit ce qui disparaît.")),lang(TEXT("Even good steel can bend."),TEXT("Même le bon acier peut plier.")),lang(TEXT("Your choice. My hammer."),TEXT("Ton choix. Mon marteau.")),lang(TEXT("Show me the trait to keep."),TEXT("Montre-moi le trait à protéger."))};
            const TCHAR* wares[]={lang(TEXT("A blade with a long memory."),TEXT("Une lame qui a la mémoire longue.")),lang(TEXT("Better than a second skull."),TEXT("Mieux qu’un deuxième crâne.")),lang(TEXT("See those marks? It held."),TEXT("Tu vois ces marques ? Elle a tenu.")),lang(TEXT("Quiet steps. A rare luxury."),TEXT("Des pas feutrés. Un luxe rare.")),lang(TEXT("Tilt it towards the light."),TEXT("Incline-la vers la lumière.")),lang(TEXT("Listen. It still hums."),TEXT("Écoute. Elle chante encore."))};
            const TCHAR* caravan[]={lang(TEXT("Straight from the northern pass."),TEXT("Tout droit des cols du Nord.")),lang(TEXT("It survived two ambushes."),TEXT("Il a survécu à deux embuscades.")),lang(TEXT("Sturdy enough for a siege."),TEXT("De quoi tenir un siège.")),lang(TEXT("I walked two kingdoms in those."),TEXT("J’ai traversé deux royaumes avec.")),lang(TEXT("A gift? I won't tell."),TEXT("Un cadeau ? Je ne dirai rien.")),lang(TEXT("My last one this season."),TEXT("C’est le dernier de la saison."))};
            const TCHAR* broker[]={lang(TEXT("Some blades choose their master."),TEXT("Certaines lames choisissent leur maître.")),lang(TEXT("Don't look inside."),TEXT("Ne regarde pas à l’intérieur.")),lang(TEXT("Its owner vanished."),TEXT("Son propriétaire a disparu.")),lang(TEXT("Silence is included."),TEXT("Le silence est compris.")),lang(TEXT("No maker's mark. Curious."),TEXT("Aucune marque. Curieux.")),lang(TEXT("Best worn after dusk."),TEXT("À porter après le crépuscule."))};
            const int shown=shop&&!modal&&hovered>=0?hovered%16:u.shopPos;
            const bool soldHere=shop&&hour==bag.rotation&&(bag.sold&(1<<shown));
            speech=forge?talk[u.smithOp]:(actor==0?wares:actor==1?caravan:broker)[shown];
            if(forge&&u.smithOp==6&&u.smithLine>=0)speech=lang(TEXT("This one will endure."),TEXT("Celui-là tiendra bon."));
            if(soldHere)speech=actor==0?lang(TEXT("A good bargain. It's yours."),TEXT("Belle affaire. C’est à toi.")):actor==1?lang(TEXT("Travel well!"),TEXT("Bonne route !")):lang(TEXT("Our secret."),TEXT("Cela reste entre nous."));
            else if(shop&&bag.emptyCell()<0)speech=lang(TEXT("Make room in your vault first."),TEXT("Fais de la place dans ton coffre."));

            if(u.resultUntil>u.time&&forge&&u.lastSmithAction==3&&u.receiptCount&&u.receipts[0].copySerial==meta.serial)
                speech=u.receipts[0].sameValues?lang(TEXT("Same values this time."),TEXT("Mêmes valeurs cette fois.")):
                    lang(TEXT("There. Feel the difference?"),TEXT("Alors, tu sens la différence ?"));
            const FString cue=num(actor)+speech+(forge?num(sel):num(shown));
            if(cue!=u.lastLine){u.lastLine=cue;u.spokenAt=u.time;}
            float elapsed=u.time-u.spokenAt;
            if(shop&&!soldHere&&p.coins<Arsenal::cost(Arsenal::stock(hour,shown))&&bag.emptyCell()>=0&&elapsed>3){
                speech=actor==0?lang(TEXT("A few shards short, friend."),TEXT("Il te manque quelques éclats.")):actor==1?lang(TEXT("Come back with a few shards."),TEXT("Reviens avec quelques éclats.")):lang(TEXT("No credit. Even for you."),TEXT("Pas de crédit. Même pour toi."));
                elapsed-=3;
            }
            if(!u.access.reducedMotion&&!u.quietKeepers){
                // Keep the painted mouth and beak intact. Only eyes and reflections react.
                auto pt=[&](float x,float y){return XY(cx+2+x*(cw-4)/(.495f*(forge?1774:1254)),top20+2+(y-(forge?887:1254)*uvY)*(h-4)/(uvH*(forge?887:1254)));};
                float beat=FMath::Clamp(1.8f-elapsed,0.f,1.f)*FMath::Max(0.f,FMath::Sin(19*elapsed+1.2f*FMath::Sin(7*elapsed)));
                if(actor==2&&!forge&&beat>.05f){
                    for(int eye=0;eye<2;++eye){
                        auto iris=pt(eye?383:333,eye?218:198);
                        diamond(iris.X,iris.Y,beat*9,opacity(jade,.69f));
                    }
                }
                const float blink=FMath::Max(0.f,1-FMath::Abs(FMath::Fmod(u.time,4.73f)-2.12f)*10);
                if(blink>0&&actor!=2){
                    auto eyeLid=[&](int x,int y,int len,int slope,Color skin){
                        auto a=pt(x-len,y-slope),b=pt(x+len,y+slope);
                        line(a,b,skin,blink*(forge?8:actor==0?16:9));line(a,b,opacity(ink,blink),2);
                    };
                    if(forge){eyeLid(489,212,25,-4,hex(0x883b24));eyeLid(596,212,14,0,hex(0x873821));}
                    else if(actor==1){eyeLid(335,154,20,5,hex(0xa64b32));eyeLid(403,170,15,4,hex(0x994027));}
                    else {eyeLid(286,191,21,8,hex(0x9a5430));eyeLid(388,204,19,-6,hex(0xb97848));}
                }
                const auto shine=actor==0?pt(400,174):actor==1?pt(270,225):forge?pt(227,155):pt(516,321);
                float gleam=FMath::Max(0.f,1-FMath::Abs(FMath::Fmod(elapsed,5.f)-.44f)*2.6f);
                if(gleam>0&&!u.access.reducedFlash){
                    const float n=gleam*(forge?18:14);
                    line(shine-XY(n,0),shine+XY(n,0),gilding,1.6f);
                    line(shine-XY(0,n),shine+XY(0,n),pearl,1.6f);
                    diamond(shine.X,shine.Y,n*.31f,pearl);
                }
                for(int j=0;j<12;++j){
                    float phase=FMath::Frac(u.time*(.24f+.03f*(j%5))+.173f*j);
                    diamond(cx+21+FMath::Fmod(j*117.f,cw-47)+5*FMath::Sin(phase*6),bottom20-74-phase*(h-96),1+2*phase,opacity(forge?amber:jade,FMath::Sin(phase*3.14f)*.88f));
                }
            }
            title(forge?TEXT("Brennor"):merchants[actor],cx+cw/2,bottom20-87,29,pearl,.5f,cw-52);
            label(FString(forge?lang(TEXT("Master smith"),TEXT("Maître de forge")):trades[actor]).ToUpper(),cx+cw/2,bottom20-60,17,gilding,.5f,cw-60);
            if(!u.quietKeepers)label(TEXT("« ")+speech+TEXT(" »"),cx+cw/2,bottom20-31,19,pearl,.5f,cw-45);
        }else{
            title(tabs[3],cx+cw/2,348,34,pearl,.5f);
            label(lang(TEXT("SHARED VAULT · 9 CLASSES"),TEXT("COFFRE COMMUN · 9 CLASSES")),cx+cw/2,379,18,gilding,.5f,cw-40);
            int price=bag.pagePrice();
            label(price?TEXT("+16  ·  ")+num(bag.capacity())+TEXT(" → ")+num(bag.capacity()+16)+TEXT(" / 160"):FString(lang(TEXT("Maximum · 160 slots"),TEXT("Maximum · 160 places"))),cx+cw/2,414,21,jade,.5f,cw-47);
            FString expand=FString(lang(TEXT("Expand vault"),TEXT("Agrandir le coffre")))+(price?TEXT(" · ")+num(price):FString());
            bool afford=price&&p.coins>=price;
            if(primary20(cx+24,440,cw-48,53,expand,afford,true,price>0)||(navKeys&&key==EKeys::N&&afford))issue(1,true,price);
        }
        const float y=forge?434.f:536.f;
        panel20(cx,y,cw,base20-y,hex(0x54b4a4));
        if(vault&&(cellButton(cx+24,y+105,cw-48,36,shortcut(TEXT("R"),TEXT("LS"),lang(TEXT("Select by rarity"),TEXT("Cocher par rareté"))))||
                   (navKeys&&!details&&(key==EKeys::R||key==EKeys::Gamepad_LeftThumbstick)))){
            u.rarityCursor=0;u.rarityMenu=true;
        }
        int cost=forge?bag.craftPrice(sel,u.smithOp,u.smithLine):shop?Arsenal::cost(it):-u.batch.quote(bag,p.coins);
        const bool soldOut=shop&&hour==bag.rotation&&(bag.sold&(1<<u.shopPos));
        bool ready=forge?cost>0:shop?hour>=bag.rotation&&!soldOut&&bag.emptyCell()>=0:cost<0;
        ready&=p.coins>=cost;
        FString verb=forge?ops[u.smithOp]:shop?lang(TEXT("Buy"),TEXT("Acheter")):lang(TEXT("Dismantle"),TEXT("Démonter"));
        title(verb+(vault?TEXT(" · ")+num(u.batch.count()):FString()),cx+24,y+34,24,amber,0,vault?212:cw-50);
        if(vault&&cellButton(cx+cw-169,y+16,146,36,u.batch.count()?lang(TEXT("Clear"),TEXT("Vider le lot")):lang(TEXT("Select page"),TEXT("Toute la page")))){
            if(u.batch.count())u.batch={};
            else for(int i=page*16;i<page*16+16;++i)u.batch.toggle(bag,i);
            u.movingItems=false;u.heldCell=-1;
        }
        if(vault&&navKeys&&!details&&key==EKeys::Gamepad_FaceButton_Left)u.batch.toggle(bag,sel);
        FString info=forge?risks[u.smithOp]:shop?lang(TEXT("Stored in your vault. Your outfit stays the same."),TEXT("Ajout au coffre sans modifier la tenue.")):lang(TEXT("Outfits, favorites and locked pieces are protected."),TEXT("Tenues, favoris et pièces verrouillées sont protégés."));
        if(soldOut)info=lang(TEXT("Purchased. No further charge."),TEXT("Achat effectué. Aucun autre débit."));
        else if(shop&&bag.emptyCell()<0)info=lang(TEXT("Vault full. Free a slot or add a page."),TEXT("Coffre plein. Libère une case ou ajoute une page."));
        else if(shop&&hour<bag.rotation)info=lang(TEXT("Check your system clock."),TEXT("Vérifie l’horloge du PC."));
        if(forge&&!cost&&u.smithOp<5)info=lang(TEXT("Select an eligible item. Check its lock, traits and rarity limit."),TEXT("Sélectionne une pièce admissible. Vérifie verrou, traits et rareté."));
        if(forge&&u.smithOp==6&&meta.seal)info=lang(TEXT("This item already has a seal."),TEXT("Cette pièce a déjà un sceau."));
        if(forge&&it.piece&&(meta.flags&2))info=lang(TEXT("Unlock this item before forging."),TEXT("Déverrouille cette pièce avant de la forger."));
        if(forge&&!it.piece)info=lang(TEXT("Choose an item on the right."),TEXT("Choisis un objet à droite."));
        if(shop&&!soldOut&&bag.emptyCell()>=0&&hour>=bag.rotation){
            label(FString(lang(TEXT("Shared vault · "),TEXT("Coffre commun · ")))+num(occupied)+TEXT(" / ")+num(bag.capacity()),cx+24,y+68,20,pearl,0,cw-48);
            label(FString(lang(TEXT("Compared to "),TEXT("Comparé à ")))+fr(Pilots[hero].name)+TEXT(" · ")+roman[set],cx+24,y+98,18,fog,0,cw-48);
            label(info,cx+24,y+123,17,fog,0,cw-48);
        }else{
            if(vault){
                label(lang(TEXT("Click items to build your batch"),TEXT("Cliquez sur les objets pour former un lot")),cx+24,y+64,18,pearl,0,cw-48);
                label(info,cx+24,y+86,17,fog,0,cw-48);
            }else paragraph(info,cx+24,y+69,19,cw-48,pearl);
            if(forge&&u.smithLine>=0&&(u.smithOp==6||u.smithOp==5)&&cost){
                const int code=u.smithOp==5?u.smithLine:(ins.lines[u.smithLine]>>8)-1;
                box(cx+24,y+106,cw-48,35,azure);box(cx+24,y+106,2,35,jade);
                tick20(cx+43,y+124,jade);
                drawAffix20(affixRow20(code,false,cw-93,35,false),cx+59,y+123,jade);
            }

        }
        const float by=base20-73;
        if(cost>p.coins&&!soldOut)label(lang(TEXT("Insufficient shards"),TEXT("Éclats insuffisants")),cx+cw-24,by-28,18,ember,1,cw*.56f);
        else label(FString(lang(TEXT("After  "),TEXT("Après  ")))+num(ready?p.coins-cost:p.coins),cx+cw-24,by-28,22,ready?jade:fog,1,cw*.48f);
        const FString quote=(soldOut||(forge&&!cost))?FString(TEXT("—")):num(FMath::Abs(cost));
        label(FString(vault?lang(TEXT("Gain  "),TEXT("Gain  ")):lang(TEXT("Cost  "),TEXT("Coût  ")))+quote,cx+24,by-28,22,amber,0,cw*.32f);
        FString action=soldOut?FString(lang(TEXT("Sold"),TEXT("Vendu"))):verb+TEXT(" · ")+(vault?TEXT("+"):TEXT(""))+quote;
        if(primary20(cx+24,by,cw-48,52,action,ready,false,!soldOut&&cost!=0)||(navKeys&&submit&&ready))
            issue(shop?2:forge?3:5,true,cost);
        if(forge){
            panel20(41,722,1518,78,steel);
            for(int j=0;j<7;++j){
                float x=51+215*j;
                const bool on=j==u.smithOp,hot=over(x,731,209,60);
                box(x,731,209,60,on?azure:hot?steel:deep);
                rim20(x,731,209,60,on?jade:brass,on?2:1);
                if(on)box(x,787,209,4,jade);
                int price=bag.craftPrice(sel,j,-1);
                if(j>=5)for(int t=0;t<(j==5?120:6)&&!price;++t)price=bag.craftPrice(sel,j,t);
                const auto tone=on?jade:amber;
                if(j==6)lock20(x+22,761,10,tone);
                else if(j==4)star(x+22,761,12,tone);
                else if(j==0){box(x+12,760,20,2,tone);box(x+21,751,2,20,tone);}
                else if(j==2)weapon(x+22,761,13,1,tone);
                else {ring(x+22,761,10,tone,j==5?6:4,0,1.7f);diamond(x+22,761,4,tone);}
                label(ops[j],x+42,748,20,on?jade:pearl,0,153);
                label(price?num(price):FString(TEXT("—")),x+42,774,18,price?amber:fog);
                if(price)shardIcon(x+51+width(num(price),18*u.access.textScale()),774,9);
                if((hot&&click)||(navKeys&&(digit(key)==j+1||(key==EKeys::Gamepad_Special_Left&&j==(u.smithOp+1)%7)))){
                    u.smithOp=j;u.smithLine=u.inspectLine=-1;u.smithChoice=0;u.resultUntil=0;
                }
            }
        }
    }
    box(-x0,823,1600+2*x0,77+y0,ink);
    line({-x0,823},{1600+x0,823},brass);
    if(filterOpen){
        const int d=dy+int(key==EKeys::Gamepad_DPad_Down)-int(key==EKeys::Gamepad_DPad_Up)+
            8*(dx+int(key==EKeys::Gamepad_DPad_Right)-int(key==EKeys::Gamepad_DPad_Left));
        if(vault){
            u.rarityCursor=(u.rarityCursor+10+d)%5;
            tablet(515,238,570,424,deep,brass);
            title(lang(TEXT("All pages"),TEXT("Toutes les pages")),800,282,29,amber,.5f);
            label(lang(TEXT("Replaces your batch. Protected items excluded."),TEXT("Remplace le lot. Pièces protégées exclues.")),800,324,20,fog,.5f,523);
            for(int g=0;g<5;++g){
                int eligible=0;
                for(int j=0;j<bag.capacity();++j){
                    const auto copy=bag.at(j);
                    if(copy.piece&&grade(copy.piece)==g&&!bag.protectedCopy(j))++eligible;
                }
                const float y=351+g*52;
                const bool hot=over(553,y,494,45);
                cellButton(553,y,494,45,FString(rarity(g))+TEXT("    × ")+num(eligible),hot||g==u.rarityCursor,eligible>0);
                diamond(579,y+22,7,rarityColor(g));
                if(eligible&&((wasClick&&hot)||(submit&&g==u.rarityCursor))){
                    u.batch.selectGrade(bag,g);u.movingItems=false;u.heldCell=-1;u.rarityMenu=false;
                }
            }
            label(lang(TEXT("Esc   Cancel"),TEXT("Échap   Annuler")),800,629,19,fog,.5f);
            if(cancel||(wasClick&&!over(515,238,570,424)))u.rarityMenu=false;
            return;
        }
        u.rarityCursor=(u.rarityCursor+15+d)%15;
        box(left+20,284,401,375,ink);rim20(left+20,284,401,375,brass);
        for(int j=0;j<15;++j){
            float x=left+26+(j/8)*196,y=290+45*(j%8);
            if((wasClick&&over(x,y,192,42))||(submit&&u.rarityCursor==j))u.filterTier=j-1;
            cellButton(x,y,192,42,filterLabel(j-1),j==u.rarityCursor);
        }
        label(lang(TEXT("Arrows   Browse    •    Enter   Select    •    Esc   Back"),TEXT("Flèches   Parcourir    •    Entrée   Sélectionner    •    Échap   Retour")),800,860,21,pearl,.5f,1260);
        if(wasClick||cancel||submit)u.rarityMenu=false;
        return;
    }
    bool return20=hit(34,829,193,62);
    arrow(56,861,-1,amber);
    label(filtered?lang(TEXT("Back"),TEXT("Retour")):lang(TEXT("Esc   Back"),TEXT("Échap   Retour")),80,861,21,pearl,0,147);
    if((return20||cancel||key==EKeys::I)&&!clearByKey&&!modal&&!u.typingFilter){
        if(u.movingItems){clear();return;}
        clear();this->set(u.back);return;
    }
    if((arm||shop)&&(cellButton(1110,841,215,43,lang(TEXT("C  Compare"),TEXT("C  Comparer")),u.focus==1)||(navKeys&&(key==EKeys::C||key==EKeys::Gamepad_RightThumbstick))))u.focus=u.focus==1?0:1;
    if(shop||forge){
        if(cellButton(shop?280:229,841,shop?213:137,43,u.quietKeepers?lang(TEXT("Lines off"),TEXT("Répliques non")):lang(TEXT("Lines on"),TEXT("Répliques oui"))))u.quietKeepers=!u.quietKeepers;
        if(shop)label(lang(TEXT("M   Change merchant"),TEXT("M   Changer de marchand")),723,863,20,fog,.5f,370);
    }
    if(!shop){
        if(cellButton(forge?378:316,841,forge?114:170,43,lang(TEXT("D  Details"),TEXT("D  Détails")),details)){u.gearDetails=!u.gearDetails;u.inspectLine=-1;}
        if(it.piece&&cell==sel&&matches(cell)){
            if(cellButton(501,841,194,43,lang(TEXT("F  Favorite"),TEXT("F  Favori")),meta.flags&1)||(navKeys&&key==EKeys::F))issue(8);
            if(cellButton(708,841,200,43,lang(TEXT("V  Lock"),TEXT("V  Verrouiller")),meta.flags&2)||(navKeys&&key==EKeys::V))issue(9);
        }
        if(u.canUndoRack&&cellButton(arm?1039:922,841,arm?65:175,43,arm?TEXT("Z"):lang(TEXT("Z  Undo"),TEXT("Z  Annuler"))))issue(10);
    }
    if(u.back==Page::Halt){
        if(cellButton(1335,841,222,43,buildLabel()))openJournal();
    }else label(u.back==Page::Lobby?lang(TEXT("Lobby • Ready up again after editing"),TEXT("Salon • Confirme à nouveau ta présence")):lang(TEXT("Applies to new runs"),TEXT("Pour les nouvelles parties")),1540,862,18,fog,1,200);
    if(u.dragCell>=0&&u.dragMoved)jewel20(bag.at(u.dragCell).index,mx-32,my-32,64);
    if(cellButton(arm?918:shop?898:1110,841,arm?115:202,43,arm?lang(TEXT("F1   Help"),TEXT("F1   Aide")):lang(TEXT("H   History"),TEXT("H   Historique"))))u.atelierSheet=arm?2:1;
    if(modal&&u.atelierSheet){
        click=wasClick;
        const bool log20=u.atelierSheet==1;
        box(-x0,-y0,1600+2*x0,900+2*y0,opacity(ink,.86f));
        panel20(330,149,940,596,steel);
        title(log20?lang(TEXT("Session history"),TEXT("Historique de la session")):lang(TEXT("Armory controls"),TEXT("Commandes de l’armurerie")),800,205,35,amber,.5f,840);
        if(log20){
            label(lang(TEXT("Operation"),TEXT("Opération")),375,264,21,fog);
            label(lang(TEXT("Shards"),TEXT("Éclats")),1030,264,21,fog,1);
            label(lang(TEXT("After"),TEXT("Après")),1210,264,21,fog,1);
            if(!u.receiptCount)label(lang(TEXT("No transactions yet."),TEXT("Aucune transaction pour le moment.")),800,425,24,pearl,.5f);
            for(int i=0;i<u.receiptCount;++i){
                const auto& entry20=u.receipts[i];
                float y=313+47*i;
                FString operation=entry20.action==1?lang(TEXT("Expand vault"),TEXT("Agrandir le coffre")):entry20.action==2?lang(TEXT("Buy"),TEXT("Achat")):entry20.action==3?ops[entry20.op]:lang(TEXT("Dismantle"),TEXT("Démontage"));
                if(entry20.sameValues)operation+=FString::Printf(TEXT(" #%u"),entry20.copySerial)+lang(TEXT(" · No change"),TEXT(" · Valeurs inchangées"));
                else if(entry20.model>=0)operation+=TEXT(" · ")+pieceName(entry20.model);
                line({375,y-24},{1210,y-24},steel);
                label(operation,375,y,22,pearl,0,506);
                label((entry20.delta>0?FString(TEXT("+")):FString())+num(entry20.delta),1030,y,22,entry20.delta>0?jade:amber,1,130);
                label(num(entry20.balance),1210,y,22,pearl,1,140);
            }
        }else{
            const TCHAR* help20[]={
                lang(TEXT("Left / Right    Change hero     •     1 / 2 / 3    Switch loadout"),TEXT("Gauche / Droite    Changer de héros     •     1 / 2 / 3    Changer de configuration")),
                lang(TEXT("Up / Down    Select an item     •     Page Up / Page Down    Change page"),TEXT("Haut / Bas    Choisir un objet     •     Page précédente / suivante    Changer de page")),
                lang(TEXT("R    Filter all pages     •     Esc    Clear filters or go back"),TEXT("R    Filtrer toutes les pages     •     Échap    Effacer les filtres ou revenir")),
                lang(TEXT("Enter    Equip or remove     •     Right-click an equipped item to remove it"),TEXT("Entrée    Équiper ou retirer     •     Clic droit sur une pièce portée pour la retirer")),
                lang(TEXT("C   Compare    •    D then T   Inspect traits    •    F   Favorite    •    V   Lock"),TEXT("C   Comparer    •    D puis T   Examiner les traits    •    F   Favori    •    V   Verrouiller")),
                lang(TEXT("U    Forge     •     Tab    Merchant     •     B    Vault     •     H    Session history"),TEXT("U    Forge     •     Tab    Marchand     •     B    Coffre     •     H    Historique de la session"))};
            for(int i=0;i<6;++i)label(help20[i],800,281+i*60,22,pearl,.5f,847);
        }
        if(cellButton(660,642,280,62,lang(TEXT("Close"),TEXT("Fermer")),true)||cancel||submit||key==EKeys::F1||key==EKeys::H||(wasClick&&!over(330,149,940,596)))u.atelierSheet=0;
        return;
    }
    if(modal){
        click=wasClick;
        bool expired=u.pendingShop==2&&hour!=u.stockHour;
        box(-x0,-y0,1600+2*x0,900+2*y0,opacity(ink,.82f));tablet(430,236,740,430,deep,amber);
        const auto confirmName=u.pendingShop==1?lang(TEXT("Expand vault"),TEXT("Agrandir le coffre")):shop?lang(TEXT("Purchase"),TEXT("Achat")):forge?ops[u.smithOp]:lang(TEXT("Dismantle"),TEXT("Démonter"));
        title(confirmName,800,295,32,amber,.5f,620);
        FString description=u.pendingShop==1?num(bag.capacity())+TEXT(" → ")+num(bag.capacity()+16)+lang(TEXT(" permanent slots • 9 heroes"),TEXT(" places permanentes • 9 héros")):shop?pieceName(it.index):forge?pieceName(it.index)+TEXT(" · ")+risks[u.smithOp]:FString();
        if(u.pendingShop==5){
            description=num(u.batch.count())+lang(TEXT(" items · Permanent dismantling"),TEXT(" objets · Démontage définitif"));
            for(int g=0;g<5;++g){
                int total=0;
                for(const auto& pick:u.batch.selected)if(pick.piece&&grade(pick.piece)==g)++total;
                if(total)description+=TEXT("   •   ")+num(total)+TEXT(" × ")+rarity(g);
            }
            if(u.batch.count()<=5)for(int j=0;j<160;++j)if(u.batch.selected[j].piece)description+=TEXT("   #")+num(w.items[j].serial);
        }
        if(expired)description=lang(TEXT("Offer expired. Nothing was charged."),TEXT("Offre expirée. Aucun débit."));
        paragraph(description,800,364,21,610,pearl,.5f);
        label(num(p.coins)+TEXT("    →    ")+num(p.coins-u.offerPrice)+lang(TEXT(" shards"),TEXT(" éclats")),800,512,26,jade,.5f);
        if(cellButton(477,567,300,58,lang(TEXT("Cancel"),TEXT("Annuler")))||cancel)u.pendingShop=-1;
        else if(!expired&&(primary20(822,567,300,58,lang(TEXT("Confirm"),TEXT("Confirmer")),true)||submit)){
            request(Action::Smith,u.pendingShop);u.pendingShop=-1;
        }
    }
}
