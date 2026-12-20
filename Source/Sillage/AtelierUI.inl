// Art from the approved atelier. Load once, outside simulation and replication.
void atelierArt(int id,float x,float y,float w,float h,float a=0,float b=0,float du=1,float dv=1){
    static TStrongObjectPtr<UTexture2D> textures[12];
    static bool attempted[12]{};
    if(!attempted[id]){
        attempted[id]=true;
        const FString file=id<9?TEXT("hero")+num(id):id==9?TEXT("Objets"):id==10?TEXT("Artisans"):TEXT("Comptoirs");
        textures[id].Reset(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Atelier")/(file+TEXT(".png"))));
    }
    auto* tex=textures[id].Get();
    if(!tex||!tex->GetResource())return;
    flush();
    FCanvasTileItem image(pixel({x,y}),tex->GetResource(),XY(w*scale,h*scale),XY(a,b),XY(a+du,b+dv),FLinearColor::White);
    image.BlendMode=SE_BLEND_Translucent;canvas.DrawItem(image);
}
void jewel20(int model,float x,float y,float size){
    static constexpr int art[]={6,7,0,14,1,8,9,2,2,10,10,3,11,15,4,5,5,12,12,13,1,2,3,4,6,14,9,10,11,5,7,8,2,3,15,12};
    int n=art[model];
    atelierArt(9,x,y,size,size,.25f*(n%4),.25f*(n/4),.25f,.25f);
}
FString affixName20(int code)const{
    const TCHAR* when[]={
        lang(TEXT("Burning foe"),TEXT("Cible en feu")),lang(TEXT("Chilled foe"),TEXT("Cible givrée")),lang(TEXT("Marked foe"),TEXT("Cible marquée")),
        lang(TEXT("Foe <40% HP"),TEXT("Cible <40 % PV")),lang(TEXT("Foe >=80% HP"),TEXT("Cible >=80 % PV")),lang(TEXT("Within 4 m"),TEXT("À 4 m ou moins")),
        lang(TEXT("Beyond 4 m"),TEXT("Au-delà de 4 m")),lang(TEXT("Shielded"),TEXT("Sous bouclier")),lang(TEXT("Below half HP"),TEXT("Sous 50 % PV")),
        lang(TEXT("Shift active / CD"),TEXT("Maj active / recharge")),lang(TEXT("Elite or boss"),TEXT("Élite ou boss")),lang(TEXT("Dodge on CD"),TEXT("Esquive en recharge"))};
    const TCHAR* what[]={
        lang(TEXT("Direct hits"),TEXT("Coups directs")),lang(TEXT("Indirect"),TEXT("Indirects")),lang(TEXT("Crit damage"),TEXT("Dégâts crit.")),
        lang(TEXT("Minions"),TEXT("Invocations")),lang(TEXT("Reactions"),TEXT("Réactions")),lang(TEXT("Shield"),TEXT("Bouclier")),
        lang(TEXT("Heal"),TEXT("Soin")),lang(TEXT("Dodge CD"),TEXT("Recharge esquive")),lang(TEXT("Shift CD"),TEXT("Recharge Maj")),lang(TEXT("Power CD"),TEXT("Recharge pouvoir"))};
    return FString(what[code%10])+TEXT(" · ")+when[code/10];
}
FString affixValue20(int code,int v)const{
    int k=code%10;
    if(k<5)return TEXT("+")+num(v)+TEXT("%");
    if(k<7)return TEXT("+")+decimal(v*(k==5?.2f:.1f));
    return TEXT("−")+decimal(v*(k==7?.01f:.02f),2)+TEXT(" s");
}
const TCHAR* legendaryText(int id)const{
    const TCHAR* text[]={
        lang(TEXT("Power ignites within 3 m for 3s."),TEXT("Pouvoir • embrase sur 3 m, 3 s.")),
        lang(TEXT("Power marks within 4 m for 2s."),TEXT("Pouvoir • marque sur 4 m, 2 s.")),
        lang(TEXT("Power adds a 32 damage frost blast (3 m)."),TEXT("Pouvoir • explosion de givre, 32 dégâts sur 3 m.")),
        lang(TEXT("Shift marks a cluster within 12 m for 3s."),TEXT("Maj • marque un groupe à 12 m ou moins, 3 s.")),
        lang(TEXT("Shift chills within 5 m for 2s."),TEXT("Maj • givre sur 5 m, 2 s.")),
        lang(TEXT("Shift spends 5 shield to repel for 60 damage."),TEXT("Maj • dépense 5 de bouclier pour repousser, 60 dégâts.")),
        lang(TEXT("Dodge below half HP grants 6 shield."),TEXT("Esquive sous 50 % PV • +6 de bouclier.")),
        lang(TEXT("Dodge trades 4 shield for 3 HP."),TEXT("Esquive • convertit 4 de bouclier en 3 PV.")),
        lang(TEXT("Dodge shields nearby allies for 3, or self for 2 solo."),TEXT("Esquive • +3 de bouclier aux alliés proches, +2 à soi en solo.")),
        lang(TEXT("Power pulls and marks nearby lesser foes."),TEXT("Pouvoir • attire et marque les ennemis ordinaires proches.")),
        lang(TEXT("Power repels for 22 damage within 4 m."),TEXT("Pouvoir • repousse sur 4 m, 22 dégâts.")),
        lang(TEXT("Power heals 5 HP or cuts dodge by 0.6s at full HP."),TEXT("Pouvoir • +5 PV ou −0,6 s d’esquive à pleine vie.")),
        lang(TEXT("Shift ignites within 4 m for 2s."),TEXT("Maj • embrase sur 4 m, 2 s.")),
        lang(TEXT("Shift gives 9 shield if empty, else −1s power CD."),TEXT("Maj • +9 de bouclier si vide, sinon −1 s de pouvoir.")),
        lang(TEXT("Shift detonates a 24 damage pulse at a minion."),TEXT("Maj • une invocation émet une onde de 24 dégâts.")),
        lang(TEXT("Dodge chills within 2.5 m for 2s."),TEXT("Esquive • givre sur 2,5 m, 2 s.")),
        lang(TEXT("Dodge burns the nearest foe within 7 m for 3s."),TEXT("Esquive • brûle la cible proche à moins de 7 m, 3 s.")),
        lang(TEXT("Dodge cuts Shift by 0.7s below half HP, else power by 0.35s."),TEXT("Esquive • sous 50 % PV, Maj −0,7 s, sinon pouvoir −0,35 s."))};
    return text[flight::gearSlotOf(id)*3+(flight::gearHouseOf(id)-1)%3];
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
        lang(TEXT("Reroll unsealed values. Same tier, possible losses."),TEXT("Relance les valeurs non scellées. Même palier, baisse possible.")),
        lang(TEXT("Choose one T2 trait on the left. One imprint per item."),TEXT("Choisis un trait T2 à gauche. Une imprégnation par objet.")),
        lang(TEXT("Select a trait on the left to protect it permanently."),TEXT("Choisis un trait à gauche pour le protéger définitivement."))};
    int& sel=u.selectedItem;
    int& hero=u.outfitHero;
    auto clear=[&](){u.focus=0;u.batch={};u.dragCell=u.heldCell=u.smithLine=u.inspectLine=-1;u.movingItems=false;u.smithChoice=0;u.resultUntil=0;u.lastLine.Reset();u.typingFilter=false;};
    if(age==0){
        clear();u.canUndoRack=false;hero=u.back==Page::Lobby?u.lobby.pilot:u.pilot;
        u.vaultTab=u.market?2:0;u.market=false;u.shopPos=0;sel=0;u.shelfPage=0;
        u.itemFilter.Reset();u.filterTier=-1;u.pendingShop=-1;u.gearDetails=false;
        for(int j=0;j<bag.capacity();++j)if(bag.at(j).piece&&bag.at(j).index+1==bag.last){sel=j;u.shelfPage=j/16;}
    }
    hero=FMath::Clamp(hero,0,8);
    const int set=w.active[hero];
    const bool modal=u.pendingShop>=0;
    const bool submit=accept||key==EKeys::Gamepad_FaceButton_Bottom;
    const bool cancel=esc||key==EKeys::Gamepad_FaceButton_Right;
    const bool wasClick=click;
    if(modal)click=false;else u.stockHour=hour;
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
        tablet(x,y,width20,h,on?azure:deep,on?jade:hot?pearl:enabled?brass:steel);
        label(str,x+width20*.5f,y+h*.5f,19,on?jade:enabled?pearl:fog,.5f,width20-12);
        return hot&&click;
    };
    if(!modal&&!u.typingFilter){
        if(key==EKeys::Tab)u.vaultTab=u.vaultTab==2?0:2;
        if(key==EKeys::B)u.vaultTab=3;
        if(key==EKeys::U){u.vaultTab=1;u.smithOp=0;}
        if(key==EKeys::Gamepad_RightShoulder)u.vaultTab=(u.vaultTab+1)%4;
        if(key==EKeys::Gamepad_LeftShoulder)u.vaultTab=(u.vaultTab+3)%4;
        if(key==EKeys::Tab||key==EKeys::B||key==EKeys::U||key==EKeys::Gamepad_RightShoulder||key==EKeys::Gamepad_LeftShoulder)clear();
        if(key==EKeys::D||key==EKeys::Gamepad_FaceButton_Top)u.gearDetails=!u.gearDetails;
        if(key==EKeys::Z&&u.canUndoRack)issue(10);
    }
    const bool arm=u.vaultTab==0,forge=u.vaultTab==1,shop=u.vaultTab==2,vault=u.vaultTab==3;
    if(!arm)backdrop();
    else{
        box(-x0,-y0,540+x0,900+2*y0,opacity(ink,.26f));
        box(511,-y0,1089+x0,900+2*y0,opacity(ink,.87f));
        fade(0,540,520,252,opacity(ink,0),ink,true);
    }
    box(-x0,-y0,1600+2*x0,135+y0,opacity(ink,.95f));
    crest(71,57,24,amber);title(TEXT("Sillage"),111,57,33,pearl);
    bank();
    for(int j=0;j<4;++j)if(cellButton(480+j*164,14,157,43,tabs[j],u.vaultTab==j)){
        if(u.vaultTab!=j){u.vaultTab=j;clear();u.filterTier=-1;u.itemFilter.Reset();return;}
    }
    if(arm){
        for(int j=0;j<9;++j){
            float x=462+j*76.f;
            tablet(x,62,68,68,hero==j?azure:deep,hero==j?jade:brass);
            atelierArt(j,x+4,64,60,64,.08f,0,.84f,.68f);
            if(hit(x,62,68,68)||(!modal&&!u.typingFilter&&digit(key)==j+1)){hero=j;clear();return;}
        }
    }else{
        const TCHAR* merchants[]={TEXT("Orme"),TEXT("Ysilde"),TEXT("Vesper")};
        if(shop){
            if(cellButton(631,74,51,41,TEXT("<")))u.trader=(u.trader+2)%3;
            if(cellButton(918,74,51,41,TEXT(">"))||(!modal&&(key==EKeys::M||key==EKeys::Gamepad_Special_Right)))u.trader=(u.trader+1)%3;
        }
        title(forge?TEXT("Brennor"):shop?merchants[u.trader]:lang(TEXT("Vault"),TEXT("Coffre")),800,97,31,amber,.5f);
    }
    const float left=shop||vault?42:1114;
    const int stride=shop?1:4;
    const int rows=shop?6:16;
    const bool navKeys=!modal&&!u.typingFilter;
    int page=FMath::Clamp(u.shelfPage,0,int(bag.pages)-1);
    auto go=[&](int next){
        if(next<0||next>=bag.pages||next==u.shelfPage)return;
        u.shelfPage=page=next;sel=page*16;u.smithLine=-1;u.batch={};u.smithChoice=0;u.dragCell=-1;
    };
    if(!shop&&navKeys){
        if(key==EKeys::PageUp||key==EKeys::Gamepad_LeftTrigger)go(page-1);
        if(key==EKeys::PageDown||key==EKeys::Gamepad_RightTrigger)go(page+1);
    }
    if(navKeys){
        const int delta=dx+int(key==EKeys::Gamepad_DPad_Right)-int(key==EKeys::Gamepad_DPad_Left)+stride*(dy+int(key==EKeys::Gamepad_DPad_Down)-int(key==EKeys::Gamepad_DPad_Up));
        if(delta){
            if(shop)u.shopPos=(u.shopPos+6+delta)%6;
            else {sel=page*16+(FMath::Max(0,sel)%16+16+delta)%16;u.smithLine=-1;u.smithChoice=0;}
        }
    }
    if(sel<0||sel>=166)sel=0;
    int occupied=0;for(int i=0;i<bag.capacity();++i)occupied+=bag.at(i).piece!=0;
    tablet(left,146,442,forge?558:648,opacity(deep,.96f),brass);
    title(shop?tabs[2]:vault?lang(TEXT("My items"),TEXT("Mes objets")):lang(TEXT("Inventory"),TEXT("Inventaire")),left+24,181,26,amber,0,225);
    if(!shop)label(num(occupied)+TEXT(" / ")+num(bag.capacity()),left+414,181,19,fog,1,92);
    if(vault&&cellButton(left+203,164,115,35,u.movingItems?lang(TEXT("Done"),TEXT("Terminer")):lang(TEXT("Move"),TEXT("Déplacer")),u.movingItems)){
        u.movingItems=!u.movingItems;u.batch={};u.heldCell=-1;
    }
    if(arm){
        if(cellButton(left+24,207,211,42,u.itemFilter.IsEmpty()?lang(TEXT("Search…"),TEXT("Rechercher…")):u.itemFilter,u.typingFilter))u.typingFilter=!u.typingFilter;
        else if(click)u.typingFilter=false;
        if(cellButton(left+243,207,174,42,u.filterTier<0?lang(TEXT("All rarities"),TEXT("Tout afficher")):rarity(u.filterTier)))u.filterTier=(u.filterTier+2)%6-1;
        if(u.typingFilter&&!modal){
            const auto letter=key.GetFName().ToString();
            if(key==EKeys::BackSpace&&!u.itemFilter.IsEmpty())u.itemFilter.LeftChopInline(1);
            else if(letter.Len()==1&&u.itemFilter.Len()<20)u.itemFilter+=letter;
            else if(key==EKeys::SpaceBar)u.itemFilter+=TEXT(" ");
            if(cancel||key==EKeys::Enter){u.typingFilter=false;if(cancel)u.itemFilter.Reset();return;}
        }
    }
    int hovered=-1,tabHover=-1;
    if(!shop)for(int j=0;j<10;++j){
        const float x=left+23+j*40;
        if(cellButton(x,arm?262:211,36,32,j<bag.pages?num(j+1):TEXT("·"),page==j,j<bag.pages))go(j);
        if(j<bag.pages&&over(x,arm?262:211,36,32))tabHover=j;
    }
    auto move=[&](int src,int dest){
        if(src<0||!bag.at(src).piece||dest<0||src==dest)return;
        u.moveFrom=src;u.moveTo=dest;issue(0);u.heldCell=-1;
    };
    auto assign=[&](int src,int slot){u.moveFrom=src;u.moveTo=slot;issue(6);};
    auto matches=[&](int cell){
        if(!arm)return true;
        auto it=bag.at(cell);if(!it.piece)return false;
        if(u.filterTier>=0&&grade(it.piece)!=u.filterTier)return false;
        if(u.itemFilter.IsEmpty())return true;
        FString terms=pieceName(it.index)+TEXT(" ")+gearSlot(gearSlotOf(it.index))+TEXT(" ")+pieceEffect(it.index);
        for(auto x:w.items[cell].traits.lines)if(x)terms+=TEXT(" ")+affixName20((x>>8)-1);
        return terms.Contains(u.itemFilter);
    };
    for(int j=0;j<rows;++j){
        const int cell=page*16+j;
        const auto it=shop?Arsenal::stock(hour,j):bag.at(cell);
        const float x=left+24+(shop?0:(j%4)*100),y=shop?219+j*81.f:(arm?311.f:258.f)+(j/4)*(forge?98.f:vault?111.f:104.f);
        const float width20=shop?394.f:92.f,h=shop?73.f:forge?90.f:vault?103.f:96.f;
        const bool hot=over(x,y,width20,h),lit=shop?u.shopPos==j:sel==cell;
        const bool marked=vault&&u.batch.selected[cell].piece;
        const auto hue=it.piece?rarityColor(grade(it.piece)):steel;
        tablet(x,y,width20,h,lit||marked?azure:ink,lit||marked?jade:hot?pearl:hue);
        if(hot)hovered=cell;
        if(!shop&&!matches(cell)&&it.piece){diamond(x+46,y+46,3,steel);continue;}
        if(it.piece){
            const float sz=shop?62.f:vault?70.f:78.f;
            jewel20(it.index,x+(shop?6:(92-sz)/2),y+5,sz);
            if(shop){
                label(pieceName(it.index),x+79,y+24,21,hue,0,294);
                label(gearSlot(j),x+79,y+51,17,fog);
                label(hour==bag.rotation&&(bag.sold&(1<<j))?lang(TEXT("Sold"),TEXT("Vendu")):num(Arsenal::cost(it)),x+365,y+51,19,amber,1);
            }else{
                const bool worn=bag.equipped(hero,gearSlotOf(it.index))==cell;
                const bool safe=bag.protectedCopy(cell);
                if(vault)label(marked?lang(TEXT("Selected"),TEXT("Sélection")):safe?lang(TEXT("Protected"),TEXT("Protégé")):TEXT("+")+num(4+grade(it.piece)*6),x+46,y+86,15,marked?jade:safe?fog:amber,.5f,80);
                if(worn||safe||marked){
                    box(x+4,y+4,24,23,ink);
                    label(marked?TEXT("+"):w.items[cell].flags&2?TEXT("L"):w.items[cell].flags&1?TEXT("*"):worn?TEXT("E"):TEXT("+"),x+16,y+15,18,worn||marked?jade:amber,.5f);
                }
                if(u.heldCell==cell)ring(x+46,y+44,36,amber,6,0,3);
            }
        }else diamond(x+46,y+h*.5f,5,steel);
        if(!click||!hot)continue;
        if(shop){u.shopPos=j;u.resultUntil=0;continue;}
        sel=cell;u.smithLine=-1;u.smithChoice=0;u.resultUntil=0;
        if(vault&&u.movingItems){if(u.heldCell>=0){move(u.heldCell,cell);u.heldCell=-1;}else if(it.piece)u.heldCell=cell;}
        else if(it.piece&&(arm||vault)){u.dragCell=cell;u.grabX=mx;u.grabY=my;u.dragMoved=false;}
    }
    if(shop){
        const int seconds=3600-int(stamp%3600);
        label(FString(lang(TEXT("Restock in  "),TEXT("Renouvellement dans  ")))+FString::Printf(TEXT("%02d:%02d"),seconds/60,seconds%60),left+221,748,22,jade,.5f,385);
    }else if(!forge)label(vault?u.movingItems?lang(TEXT("Pick a piece, then a slot or another page."),TEXT("Choisis une pièce puis une case, même sur une autre page.")):lang(TEXT("Drag to move • Click to dismantle"),TEXT("Glisser pour déplacer • Clic pour le lot")):lang(TEXT("PgUp / PgDn   •   Shared across heroes"),TEXT("Page préc. / suiv.   •   Commun aux héros")),left+221,756,18,fog,.5f,398);
    int socketHover=-1;
    if(arm){
        label(lang(TEXT("Right click to unequip"),TEXT("Clic droit pour déséquiper")),274,180,19,pearl,.5f,325);
        if(cellButton(436,158,50,40,u.stillHero?TEXT(">"):TEXT("II")))u.stillHero=!u.stillHero;
        for(int j=0;j<6;++j){
            float x=j<3?55:422,y=259+(j%3)*116.f;
            int ref=bag.equipped(hero,j);auto it=bag.at(ref);
            tablet(x,y,78,78,ink,over(x,y,78,78)?jade:it.piece?rarityColor(grade(it.piece)):brass);
            if(it.piece)jewel20(it.index,x+3,y+3,72);
            else slotBadge(x+39,y+39,20,j,brass);
            if(over(x,y,78,78)){
                socketHover=j;
                if(click&&ref>=0){sel=ref;if(sel<160)u.shelfPage=sel/16;u.itemFilter.Reset();u.filterTier=-1;}
                if(navKeys&&key==EKeys::RightMouseButton&&ref>=0)assign(-1,j);
            }
        }
        title(fr(Pilots[hero].name),277,655,30,pearl,.5f,418);
        label(lang(TEXT("Active loadout"),TEXT("Configuration active")),277,702,18,amber,.5f);
        for(int j=0;j<3;++j)if(cellButton(106+j*116,728,108,49,j==0?TEXT("I"):j==1?TEXT("II"):TEXT("III"),j==set)||
            (navKeys&&key==EKeys::Gamepad_FaceButton_Left&&j==(set+1)%3)){u.moveTo=j;issue(7);}
    }
    if(u.dragCell>=0&&!modal){
        int src=u.dragCell;
        u.dragMoved|=FMath::Abs(mx-u.grabX)+FMath::Abs(my-u.grabY)>7;
        if(!u.heldMouse&&!click){
            if(!u.dragMoved&&vault&&hovered==src)u.batch.toggle(bag,src);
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
    const float sx=arm?533.f:forge?40.f:954.f,sw=arm?557.f:forge?555.f:603.f;
    const bool details=u.gearDetails||u.holdAlt;
    tablet(sx,146,sw,forge?558:648,opacity(deep,.98f),brass);
    int inspection=-1;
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
        jewel20(it.index,sx+23,163,78);
        label(FString(rarity(q))+TEXT("  ·  ")+gearSlot(slot)+(shop?FString():TEXT("  ·  #")+num(meta.serial)),sx+119,176,18,hue,0,sw-135);
        title(pieceName(it.index),sx+119,209,27,pearl,0,sw-142);
        label(previous.piece?FString(lang(TEXT("Worn  ·  "),TEXT("Porté  ·  ")))+pieceName(previous.index)+TEXT(" #")+num(w.items[old].serial):lang(TEXT("Nothing equipped"),TEXT("Emplacement vide")),sx+119,237,17,fog,0,sw-136);
        line({sx+24,259},{sx+sw-24,259},brass);
        paragraph(pieceEffect(it.index,q==4),sx+25,283,17,sw-50,pearl);
        if(q==4)label(legendaryText(it.index),sx+25,forge?327:335,17,amber,0,sw-50);
        const float ty=forge?350:366;
        label(gearBonus(slot,roll(it.piece)),sx+25,ty,19,jade,0,sw-226);
        label(forge?lang(TEXT("Current   /   Preview"),TEXT("Actuel   /   Aperçu")):lang(TEXT("Worn   /   Selected"),TEXT("Porté   /   Sélection")),sx+sw-25,ty,16,fog,1,192);
        const bool choosing=forge&&u.smithOp==5;
        int choices[120],count20=0;
        if(choosing)for(int k=0;k<120;++k)if(bag.canInscribe(cell,k))choices[count20++]=k;
        if(forge&&navKeys&&(u.smithOp==6||choosing)&&(key==EKeys::Gamepad_FaceButton_Left||key==EKeys::T)){
            for(int step=1;step<=6;++step){int row=(u.inspectLine+step)%6;
                if(choosing?row+6*u.smithChoice<count20:ins.lines[row]!=0){u.inspectLine=row;u.smithLine=choosing?choices[row+6*u.smithChoice]:row;break;}}
        }
        for(int i=0;i<6;++i){
            const float y=ty+49+(i/3)*129+(i%3)*31;
            if(i%3==0){
                int filled=0;for(int j=i;j<i+3;++j)filled+=ins.lines[j]!=0;
                FString familyName=choosing?lang(TEXT("Choose a T2 trait"),TEXT("Choisir un trait T2")):i?lang(TEXT("Suffixes"),TEXT("Suffixes")):lang(TEXT("Prefixes"),TEXT("Préfixes"));
                if(!choosing||!i)label(familyName+(choosing?FString():TEXT("    ")+num(filled)+TEXT(" / ")+num(modLimit(q))),sx+25,y-27,17,amber,0,sw-65);
            }
            int pos=i+u.smithChoice*6;
            int x=choosing?(pos<count20?(choices[pos]+1)*256:0):ins.lines[i];
            int code=(x>>8)-1;
            const bool can=forge&&x&&(choosing||(u.smithOp==6&&!meta.seal));
            const int target=choosing?code:i;
            const bool hot=over(sx+19,y-15,sw-38,30);
            if(can&&hot&&click)u.smithLine=u.smithLine==target?-1:target;
            const bool picked=can&&u.smithLine==target;
            box(sx+19,y-15,sw-38,29,picked?azure:hot?steel:opacity(ink,.46f));
            if(!x){label(TEXT("—"),sx+29,y,17,steel);continue;}
            if(hot)inspection=code;
            const bool sealed=!choosing&&meta.seal==i+1;
            label((sealed?TEXT("L "):picked?TEXT("> "):can?TEXT("+ "):TEXT(""))+affixName20(code),sx+27,y,17,can||sealed?jade:pearl,0,sw-237);
            int was=0;
            if(old>=0)for(auto z:w.items[old].traits.lines)if((z>>8)==code+1)was=z&255;
            const int v=x&255;
            const int t=choosing?2:modTier(v);
            const auto value=TEXT("T")+num(t)+TEXT(" ")+affixValue20(code,v);
            if(choosing||details)label(TEXT("T")+num(t)+TEXT("   ")+affixValue20(code,modMin(t))+TEXT(" … ")+affixValue20(code,modMax(t)),sx+sw-25,y,16,jade,1,194);
            else{
                label(forge?value:was?affixValue20(code,was):TEXT("—"),sx+sw-128,y,16,fog,1,91);
                label(forge?(sealed||picked?lang(TEXT("Sealed"),TEXT("Scellé")):u.smithOp==2||u.smithOp==3||u.smithOp==4?TEXT("?"):TEXT("=")):value,sx+sw-25,y,17,was>v?ember:jade,1,98);
            }
        }
        if(choosing&&count20>6){
            int maxPage=(count20-1)/6;
            if(cellButton(sx+25,622,63,33,TEXT("<"))||(navKeys&&key==EKeys::Q)){u.smithChoice=(u.smithChoice+maxPage)%(maxPage+1);u.smithLine=-1;}
            if(cellButton(sx+sw-88,622,63,33,TEXT(">"))||(navKeys&&(key==EKeys::E||key==EKeys::Gamepad_RightThumbstick))){u.smithChoice=(u.smithChoice+1)%(maxPage+1);u.smithLine=-1;}
            label(num(u.smithChoice+1)+TEXT(" / ")+num(maxPage+1),sx+sw/2,639,18,fog,.5f);
        }
        const auto note=inspection>=0&&inspection%10>=5?lang(TEXT("Direct hits · shared 1.5s cooldown"),TEXT("Coups directs · délai partagé de 1,5 s")):lang(TEXT("T1 is best · Alt shows ranges"),TEXT("T1 est le meilleur palier · Alt affiche les plages"));
        label(note,sx+25,forge?677:660,17,fog,0,sw-50);
        if(!forge&&previous.piece)label(gearBonus(slot,roll(previous.piece))+TEXT("  →  ")+gearBonus(slot,roll(it.piece)),sx+25,695,17,amber,0,sw-50);
        }
        if(arm){
            bool remove=old==sel;
            if(link(sx+27,726,sw-54,remove?lang(TEXT("Unequip"),TEXT("Déséquiper")):lang(TEXT("Equip"),TEXT("Équiper")))||(navKeys&&submit))assign(remove?-1:sel,slot);
        }
    }else{
        crest(sx+sw/2,328,57,brass);
        title(lang(TEXT("Shared vault"),TEXT("Coffre commun")),sx+sw/2,452,32,amber,.5f,sw-50);
        paragraph(lang(TEXT("Select an item or visit the merchant. Finish the act to keep your finds."),TEXT("Sélectionne un objet ou visite le marchand. Termine l’acte pour garder le butin.")),sx+sw/2,515,22,sw-78,pearl,.5f);
    }
    if(!arm){
        const float cx=forge?616.f:505.f,cw=forge?477.f:428.f;
        const float h=forge?273.f:336.f;
        tablet(cx,146,cw,h,ink,brass);
        const int actor=forge?3:u.trader;
        const float uvY=vault?.52f:actor==2?.512f:.012f;
        const float uvH=vault?.47f:forge?.56f:.464f;
        atelierArt(forge?10:11,cx+4,150,cw-8,h-8,vault||actor==1?.501f:0.f,uvY,.495f,uvH);
        fade(cx+4,146+h-132,cw-8,129,opacity(ink,0),ink,true);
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

            if(u.resultUntil>u.time&&forge)speech=lang(TEXT("There. Feel the difference?"),TEXT("Alors, tu sens la différence ?"));
            const FString cue=num(actor)+speech+(forge?num(sel):num(shown));
            if(cue!=u.lastLine){u.lastLine=cue;u.spokenAt=u.time;}
            float elapsed=u.time-u.spokenAt;
            if(shop&&!soldHere&&p.coins<Arsenal::cost(Arsenal::stock(hour,shown))&&bag.emptyCell()>=0&&elapsed>3){
                speech=actor==0?lang(TEXT("A few shards short, friend."),TEXT("Il te manque quelques éclats.")):actor==1?lang(TEXT("Come back with a few shards."),TEXT("Reviens avec quelques éclats.")):lang(TEXT("No credit. Even for you."),TEXT("Pas de crédit. Même pour toi."));
                elapsed-=3;
            }
            if(!u.access.reducedMotion){
                // Landmarks in each portrait. Animate jaw, eyelids and reflections independently.
                auto pt=[&](float x,float y){return XY(cx+4+x*(cw-8)/(.495f*(forge?1774:1254)),150+(y-(forge?887:1254)*.012f)*(h-8)/(uvH*(forge?887:1254)));};
                float beat=FMath::Clamp(1.8f-elapsed,0.f,1.f)*FMath::Max(0.f,FMath::Sin(19*elapsed+1.2f*FMath::Sin(7*elapsed)));
                if(beat>.05f){
                    if(actor==0){
                        tri(pt(323,243),pt(345,269+beat*16),pt(359,244),hex(0x211522));
                        tri(pt(335,265),pt(345,269+beat*16),pt(353,262),hex(0x504050));
                    }else if(actor==1)quad(pt(336,201),pt(368,207),pt(394,215),pt(360,207+beat*11),hex(0x4c1620));
                    else if(forge)tri(pt(550,296),pt(591,296),pt(569,296+beat*17),hex(0x3b120b));
                    else for(int eye=0;eye<2;++eye){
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
                    diamond(cx+21+FMath::Fmod(j*117.f,cw-47)+5*FMath::Sin(phase*6),146+h-50-phase*(h-80),1+2*phase,opacity(forge?amber:jade,FMath::Sin(phase*3.14f)*.88f));
                }
            }
            label(TEXT("« ")+speech+TEXT(" »"),cx+cw/2,146+h-34,21,pearl,.5f,cw-38);
        }else{
            label(lang(TEXT("Shared by all 9 classes"),TEXT("Commun aux 9 classes")),cx+cw/2,398,20,pearl,.5f);
            int price=bag.pagePrice();
            FString expand=price?TEXT("+16    ·    ")+num(bag.capacity()+16)+TEXT(" / 160    ·    ")+num(price)+lang(TEXT(" shards"),TEXT(" éclats")):lang(TEXT("Maximum · 160 slots"),TEXT("Maximum · 160 places"));
            if(cellButton(cx+20,419,cw-40,46,expand,true,price&&p.coins>=price)||(navKeys&&key==EKeys::N&&price&&p.coins>=price))issue(1,true,price);
        }
        const float y=forge?433.f:499.f;
        tablet(cx,y,cw,forge?271:295,deep,brass);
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
        if(vault&&navKeys&&key==EKeys::Gamepad_FaceButton_Left)u.batch.toggle(bag,sel);
        FString info=forge?risks[u.smithOp]:shop?lang(TEXT("Stored in your vault. Your outfit stays the same."),TEXT("Ajout au coffre sans modifier la tenue.")):lang(TEXT("Outfits, favorites and locked pieces are protected."),TEXT("Tenues, favoris et pièces verrouillées sont protégés."));
        if(soldOut)info=lang(TEXT("Purchased. No further charge."),TEXT("Achat effectué. Aucun autre débit."));
        else if(shop&&bag.emptyCell()<0)info=lang(TEXT("Vault full. Free a slot or add a page."),TEXT("Coffre plein. Libère une case ou ajoute une page."));
        else if(shop&&hour<bag.rotation)info=lang(TEXT("Check your system clock."),TEXT("Vérifie l’horloge du PC."));
        if(forge&&!cost&&u.smithOp<5)info=lang(TEXT("Select an eligible item. Check its lock, traits and rarity limit."),TEXT("Sélectionne une pièce admissible. Vérifie verrou, traits et rareté."));
        if(forge&&u.smithOp==6&&meta.seal)info=lang(TEXT("This item already has a seal."),TEXT("Cette pièce a déjà un sceau."));
        paragraph(info,cx+24,y+80,19,cw-48,pearl);
        if(!soldOut&&cost>p.coins)label(lang(TEXT("Insufficient shards"),TEXT("Éclats insuffisants")),cx+24,y+135,17,ember);
        const float by=forge?632.f:714.f;
        label(FString(lang(TEXT("Balance   "),TEXT("Solde   ")))+num(p.coins)+(ready?TEXT("    →    ")+num(p.coins-cost):FString()),cx+24,by-30,20,ready?jade:fog);
        if(cellButton(cx+20,by,cw-40,52,soldOut?FString(lang(TEXT("Sold"),TEXT("Vendu"))):!cost?verb:verb+TEXT("  ·  ")+(cost<0?TEXT("+"):TEXT(""))+num(FMath::Abs(cost)),ready,ready)||(navKeys&&submit&&ready))
            issue(shop?2:forge?3:5,true,cost);
        if(forge)for(int j=0;j<7;++j){
            if(cellButton(41+j*218,724,210,63,ops[j],u.smithOp==j)||(navKeys&&(digit(key)==j+1||(key==EKeys::Gamepad_Special_Left&&j==(u.smithOp+1)%7)))){
                u.smithOp=j;u.smithLine=-1;u.smithChoice=0;u.resultUntil=0;break;
            }
        }
    }
    box(-x0,805,1600+2*x0,95+y0,ink);
    if((back()||key==EKeys::I||key==EKeys::Gamepad_FaceButton_Right)&&!modal&&!u.typingFilter){
        if(u.movingItems){clear();return;}
        clear();this->set(u.back);return;
    }
    if((arm||shop)&&(cellButton(1110,820,215,43,lang(TEXT("C  Compare"),TEXT("C  Comparer")),u.focus==1)||(navKeys&&(key==EKeys::C||key==EKeys::Gamepad_RightThumbstick))))u.focus=u.focus==1?0:1;
    if(!shop){
        if(cellButton(316,820,170,43,lang(TEXT("D  Details"),TEXT("D  Détails")),details))u.gearDetails=!u.gearDetails;
        if(it.piece&&cell==sel){
            if(cellButton(501,820,194,43,lang(TEXT("F  Favorite"),TEXT("F  Favori")),meta.flags&1)||(navKeys&&key==EKeys::F))issue(8);
            if(cellButton(708,820,200,43,lang(TEXT("V  Lock"),TEXT("V  Verrouiller")),meta.flags&2)||(navKeys&&key==EKeys::V))issue(9);
        }
        if(u.canUndoRack&&cellButton(922,820,175,43,lang(TEXT("Z  Undo"),TEXT("Z  Annuler"))))issue(10);
    }
    label(u.back==Page::Lobby?lang(TEXT("Lobby • Ready up again after editing"),TEXT("Salon • Confirme à nouveau ta présence")):lang(TEXT("Applies to new runs"),TEXT("Pour les nouvelles parties")),1540,842,18,fog,1,arm||shop?200:410);
    if(u.dragCell>=0&&u.dragMoved)jewel20(bag.at(u.dragCell).index,mx-32,my-32,64);
    if(modal){
        click=wasClick;
        bool expired=u.pendingShop==2&&hour!=u.stockHour;
        box(-x0,-y0,1600+2*x0,900+2*y0,opacity(ink,.82f));tablet(430,236,740,430,deep,amber);
        const auto confirmName=u.pendingShop==1?lang(TEXT("Expand vault"),TEXT("Agrandir le coffre")):shop?lang(TEXT("Purchase"),TEXT("Achat")):forge?ops[u.smithOp]:lang(TEXT("Dismantle"),TEXT("Démonter"));
        title(confirmName,800,295,32,amber,.5f,620);
        FString description=u.pendingShop==1?num(bag.capacity())+TEXT(" → ")+num(bag.capacity()+16)+lang(TEXT(" permanent slots • 9 heroes"),TEXT(" places permanentes • 9 héros")):shop?pieceName(it.index):forge?pieceName(it.index)+TEXT(" · ")+risks[u.smithOp]:FString();
        if(u.pendingShop==5)for(int j=0;j<160;++j)if(u.batch.selected[j].piece)description+=TEXT("#")+num(w.items[j].serial)+TEXT("  ");
        if(expired)description=lang(TEXT("Offer expired. Nothing was charged."),TEXT("Offre expirée. Aucun débit."));
        paragraph(description,800,364,21,610,pearl,.5f);
        label(num(p.coins)+TEXT("    →    ")+num(p.coins-u.offerPrice)+lang(TEXT(" shards"),TEXT(" éclats")),800,512,26,jade,.5f);
        if(cellButton(477,567,300,58,lang(TEXT("Cancel"),TEXT("Annuler")))||cancel)u.pendingShop=-1;
        else if(!expired&&(cellButton(822,567,300,58,lang(TEXT("Confirm"),TEXT("Confirmer")),true)||submit)){
            request(Action::Smith,u.pendingShop);u.pendingShop=-1;
        }
    }
}
