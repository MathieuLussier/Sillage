// Isolated, deterministic menu captures. Network data on this tour are fixtures.
// Live sessions are tested separately by LobbyTrial and PartyTest.
void MenuTour(){
    auto& c=ui.lobby;
    auto tap=[&](float x,float y){ui.mouse=TourPoint(x,y);Key(EKeys::LeftMouseButton);};
    auto out=[&](const TCHAR* path){Shot(path);};
    if(frame==2){
        ui.page=Page::Home;d.Profile.pilots=511;ui.pilot=c.pilot=7;c.nick=TEXT("Mathieu");
        d.Options.master=20;d.Options.effects=50;d.Options.music=20;d.Options.shake=40;
        d.Options.resolution=3;ui.access.numbers=3;
        ui.back=Page::Home;ui.page=Page::Pilots;
    }
    if(frame==12)out(TEXT("solo"));
    if(frame==15)tap(1344,342);
    if(frame==18){Check(ui.pilot==8,TEXT("Carousel next hero"));Key(EKeys::Left);}
    if(frame==20)tap(515,705);
    if(frame==23){Check(ui.page==Page::Sheet,TEXT("Attack opens details"));Key(EKeys::Escape);}
    if(frame==27){Check(ui.page==Page::Pilots,TEXT("Return to selected hero"));Key(EKeys::Escape);}
    if(frame==30)Key(EKeys::Gamepad_Special_Right);
    if(frame==34){Check(ui.page==Page::Options&&ui.back==Page::Home,TEXT("Home settings"));out(TEXT("settings"));}
    if(frame==38)tap(560,413);
    if(frame==40){Check(d.Options.master==20&&ui.pendingPrefs.options.master!=20,TEXT("Audio preview isolated"));tap(813,860);}
    if(frame==42){Check(ui.pendingPrefs.options.master==20,TEXT("Cancel restores audio"));tap(420,176);}
    if(frame==45)tap(756,413);
    if(frame==47)out(TEXT("modes"));
    if(frame==49)tap(755,581);
    if(frame==51){
        Check(ui.pendingPrefs.options.displayMode==2&&d.Options.displayMode==0,TEXT("Fullscreen pending only"));out(TEXT("display"));
    }
    if(frame==54)tap(1399,855);
    if(frame==56){
        Check(d.Options.displayMode==2,TEXT("Apply commits fullscreen"));
        tap(909,412);
    }
    if(frame==58)Key(EKeys::Escape);
    if(frame==60){Check(ui.discardPrefs,TEXT("Pending changes protected"));Key(EKeys::Enter);}
    if(frame==64){
        Check(ui.page==Page::Home&&d.Options.displayMode==2,TEXT("Leave discards pending mode"));
        ui.back=Page::Home;ui.page=Page::Pause;
    }
    if(frame==67)tap(270,581);
    if(frame==70){Check(ui.back==Page::Pause&&ui.page==Page::Options&&ui.pendingPrefs.options.displayMode==2,TEXT("Pause inherits home settings"));tap(425,173);}
    if(frame==72)out(TEXT("pause"));
    if(frame==73)tap(588,413);
    if(frame==75)Check(ui.pendingPrefs.options.displayMode==1&&d.Options.displayMode==2,TEXT("Pause keeps pending mode local"));
    if(frame==76)Key(EKeys::F5);
    if(frame==78){Check(d.Options.displayMode==1,TEXT("Pause applies windowed mode"));Key(EKeys::Escape);}
    if(frame==80){Check(ui.page==Page::Pause,TEXT("Settings return to pause"));ui.page=Page::Home;}
    if(frame==82)Key(EKeys::Gamepad_Special_Right);
    if(frame==85){Check(ui.pendingPrefs.options.displayMode==1,TEXT("Home inherits pause settings"));Key(EKeys::Escape);}
    if(frame==86){Check(ui.page==Page::Home,TEXT("Settings back to home"));}
    if(frame==88){
        c.code=TEXT("fixture");c.host=true;c.mask=1;c.open=c.wantPublic=c.indexVerified=true;c.seat=0;c.party[0].name=c.nick;c.party[0].pilot=c.pilot;c.campaign=true;
        ui.page=Page::Lobby;
    }
    if(frame==92){out(TEXT("host"));tap(164,738);}
    if(frame==93){Check(ui.heroMenu,TEXT("Lobby picker open"));Key(EKeys::Gamepad_DPad_Right);}
    if(frame==94)Key(EKeys::Gamepad_FaceButton_Bottom);
    if(frame==95){
        Check(!ui.heroMenu&&c.pilot==8&&!c.ready,TEXT("Lobby picker changes before ready"));c.pilot=7;
        c.mask=15;
        for(int i=1;i<4;i++){c.party[i].name=FString::Printf(TEXT("Ranger%d"),i);c.party[i].pilot=i;c.party[i].ready=true;}
        Key(EKeys::Enter);
    }
    if(frame==99){Check(c.ready,TEXT("Lobby ready"));out(TEXT("full"));}
    if(frame==104){
        c.code.Reset();
        c.ready=c.host=false;c.mask=0;
        c.rows={{TEXT("Vincent"),TEXT(""),1},{TEXT("Aveline"),TEXT(""),3},{TEXT("Soren"),TEXT(""),2},{TEXT("Cendre"),TEXT(""),1}};
        c.scans=1;ui.page=Page::Browser;
    }
    if(frame==107)out(TEXT("join"));
    if(frame==108)tap(790,319);
    if(frame==109)Key(EKeys::V);
    if(frame==110){Check(c.editing&&ui.hostFilter==TEXT("V"),TEXT("Typing filter bypasses invitation shortcut"));ui.hostFilter.Reset();tap(1140,324);}
    if(frame==113){Check(ui.roomFilter==2,TEXT("Seat filter"));out(TEXT("filtered"));}
    if(frame==116){c.rows.Reset();ui.roomFilter=1;}
    if(frame==119)out(TEXT("empty"));
    if(frame==122){
        auto& bag=ui.collection.rack;
        bag={};bag.pages=2;bag.prepare();
        for(int j=0;j<13;++j){
            int model=j==0?2:j==1?1:(j-1)%6*3+j%3;
            int q=j<2?3:j%5;
            bag.deposit(model,uint16(flight::gearHouseOf(model)|(q==4?0x8000:q<<4)|((5+4*q)<<6)),j==0?108:37+j);
        }
        for(int j=0;j<6;++j)bag.assign(7,1+j,j);
        bag.wardrobe.items[9].flags=1;bag.wardrobe.items[10].flags=2;
        bag.last=0;d.Profile.coins=756;
        ui.page=Page::Armory;ui.back=Page::Home;ui.atelierEntry=0;
    }
    if(frame==124){ui.selectedItem=0;ui.shelfPage=0;}
    if(frame==128)out(TEXT("armory"));
    if(frame==130){ui.page=Page::Home;}
    if(frame==132){ui.page=Page::Armory;ui.atelierEntry=1;}
    if(frame==134){ui.smithOp=6;ui.smithLine=0;ui.selectedItem=0;}
    if(frame==136)out(TEXT("forge"));
    if(frame==139)tap(794,52);
    if(frame==141){ui.shopPos=1;ui.trader=1;}
    if(frame==142){Check(ui.vaultTab==2,TEXT("Center merchant"));out(TEXT("merchant"));}
    if(frame==144)tap(1027,50);
    if(frame==146)ui.selectedItem=0;
    if(frame==147){Check(ui.vaultTab==3,TEXT("Right vault"));out(TEXT("vault"));}
    if(frame==150){ui.page=Page::Options;ui.access.text=2;}
    if(frame==154)tap(920,175);
    if(frame==156)out(TEXT("large"));
    if(frame==158)tap(1031,855);
    if(frame==160){Check(ui.resetPrefs,TEXT("Reset needs confirmation"));Key(EKeys::Escape);}
    if(frame==162){Check(ui.pendingPrefs.access.text==2&&!ui.resetPrefs,TEXT("Cancel reset keeps draft"));Key(EKeys::Tab);}
    if(frame==164){Check(ui.page==Page::Keys,TEXT("Bindings from tabs"));Key(EKeys::Enter);}
    if(frame==166)Key(EKeys::Z);
    if(frame==168){Check(ui.pendingPrefs.options.key(0)==EKeys::Z&&d.Options.key(0)!=EKeys::Z,TEXT("Binding isolated in draft"));Key(EKeys::Escape);}
    if(frame==170)Key(EKeys::F5);
    if(frame==172){
        Check(d.Options.key(0)==EKeys::Z,TEXT("Binding applied"));
        auto disk=MakeUnique<FLedger>();
        Check(disk->Open(true)&&disk->Data.Options.key(0)==EKeys::Z&&disk->Data.Options.displayMode==1&&disk->Data.Options.master==20,
            TEXT("Reopen applied key and window mode without cancelled audio"));
        ui.pilot=7;ui.back=Page::Home;ui.atelierEntry=0;ui.page=Page::Armory;
        auto& bag=ui.collection.rack;
        Check(bag.equipped(7,3)==4&&bag.move(4,18)&&bag.equipped(7,3)==18,TEXT("Move worn boots to second page"));
        d.collection.rack=bag;
    }
    if(frame==176){ui.itemFilter=TEXT("no_match");ui.filterTier=11;}
    if(frame==178)tap(462,311);
    if(frame==181){
        Check(ui.filterTier==8&&ui.itemFilter.IsEmpty()&&ui.selectedItem==18&&ui.shelfPage==1&&ui.collection.rack.equipped(7,3)==18,
              TEXT("Worn boots select their type and exact copy"));
        out(TEXT("boots"));
    }
    if(frame==183)tap(1192,358);
    if(frame==185){
        Check(ui.selectedItem==10&&ui.filterTier==8&&ui.collection.rack.equipped(7,3)==18,TEXT("Compare matching boots without equipping"));
        tap(92,310);
    }
    if(frame==188){Check(ui.filterTier==5&&ui.selectedItem==1,TEXT("Switch directly to worn weapon"));Key(EKeys::Escape);}
    if(frame==190){Check(ui.page==Page::Armory&&ui.filterTier<0,TEXT("Escape clears slot only"));tap(1286,356);}
    // Test input resets the pointer offscreen every tick. Keep it over the
    // checked cell for release, as a real click does, to distinguish a drag.
    if(frame==191)ui.mouse=TourPoint(1286,356);
    if(frame==193){Check(ui.filterTier==5&&ui.selectedItem==1,TEXT("Checked inventory item filters on release"));tap(1200,300);}
    if(frame==195){Check(ui.filterTier<0,TEXT("Show all restores inventory"));tap(462,312);}
    if(frame==197){ui.mouse=TourPoint(462,312);Key(EKeys::RightMouseButton);}
    if(frame==200){
        Check(ui.collection.rack.equipped(7,3)<0&&ui.collection.rack.at(18).piece,TEXT("Right click removes only equipped copy"));
        tap(92,310);
    }
    if(frame==202)tap(462,312);
    if(frame==205){
        Check(ui.filterTier==8&&ui.selectedItem==10&&ui.collection.rack.equipped(7,3)<0,TEXT("Empty slot still filters alternatives"));
        Key(EKeys::B);
    }
    // One page contains five free pieces, five worn, one favourite and one lock.
    // The newly unequipped boots on page two must survive either operation.
    if(frame==208)tap(849,567);
    if(frame==210){
        Check(ui.vaultTab==3&&ui.batch.count()==5&&ui.batch.quote(d.collection.rack,d.Profile.coins)==86&&
              !ui.batch.selected[1].piece&&!ui.batch.selected[9].piece&&!ui.batch.selected[10].piece&&
              !ui.batch.selected[18].piece,TEXT("Page selects five free items only"));
        out(TEXT("salvage"));Key(EKeys::Enter);
    }
    if(frame==213){Check(ui.pendingShop==5&&d.Profile.coins==756,TEXT("Bulk quote without credit"));Key(EKeys::Escape);}
    if(frame==215){Check(ui.pendingShop<0&&d.Profile.coins==756&&ui.batch.count()==5,TEXT("Cancel preserves batch"));tap(735,751);}
    if(frame==217)tap(953,596);
    if(frame==221){
        auto disk=MakeUnique<FLedger>();
        const bool reread=disk->Open(true);
        const auto& rack=disk->Data.collection.rack;
        Check(reread&&disk->Data.Profile.coins==842&&d.Profile.coins==842&&!ui.batch.count()&&
              !rack.at(0).piece&&!rack.at(7).piece&&!rack.at(8).piece&&!rack.at(11).piece&&!rack.at(12).piece&&
              rack.equipped(7,0)==1&&rack.at(9).piece&&rack.at(10).piece&&rack.at(18).piece,
              TEXT("One batch credit on disk and protected pieces intact"));
        Key(EKeys::R);
    }
    if(frame==224){
        Check(ui.rarityMenu,TEXT("R opens vault rarity selection"));
        out(TEXT("salvage-rarity"));
        tap(800,373+52*flight::grade(ui.collection.rack.at(18).piece));
    }
    if(frame==227){
        Check(!ui.rarityMenu&&ui.batch.count()==1&&ui.batch.selected[18].piece&&
              !ui.batch.selected[9].piece&&!ui.batch.selected[10].piece&&d.Profile.coins==842,
              TEXT("Rarity selects free boots on page two without credit"));
        tap(730,658);
    }
    if(frame==230){
        Check(ui.rarityMenu,TEXT("Mouse reopens vault rarity selection"));
        Key(EKeys::Escape);
    }
    if(frame==233){
        Check(!ui.rarityMenu&&ui.batch.count()==1&&ui.pendingShop<0,TEXT("Closing rarity selector keeps batch"));
        StopQA();
    }
}
