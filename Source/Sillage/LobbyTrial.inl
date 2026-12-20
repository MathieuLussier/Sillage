// Two real rendered peers. Exercise the same clicks, keys and ready acknowledgements
// as the lobby, including a launch attempt while the guest is still preparing.
bool lobbyProbe=false;
int prepPhase=-11,prepEquip=0,prepCash=200;
uint16 prepSword=0;
bool prepTab=false,prepFilterCleared=false;
double prepNext=0;
FGuid prepRoom;
void LobbyTrial(double now){
    auto& c=ui.lobby;
    const bool host=peerTest==1;
    const int id=peerTest-1, node=host?1:2;
    auto matchesGear=[&](flight::Loadout gear){
        return prepSword&&gear.pieces[0]==prepSword&&!gear.blade&&!gear.cloak;
    };
    auto correct=[&](flight::Training kit){
        return kit.forge==(1u<<id)&&kit.talents==(1<<node);
    };
    auto click=[&](float x,float y){
        const float scale=FMath::Min(ui.output.X/1600.f,ui.output.Y/900.f);
        ui.mouse=FVector2D(ui.output.X*.5f+(x-800)*scale,ui.output.Y*.5f+(y-450)*scale);
        Key(EKeys::LeftMouseButton);
    };
    if(host&&!issued){issued=FFileHelper::SaveStringToFile(c.code,*LobbyFile());Log(TEXT("LISTEN"));}
    if(c.playing){
        if(!combatAt){
            combatAt=now;
            Check(prepPhase==26&&Net.match!=prepRoom,TEXT("both ready after lobby preparation"));
            Check(Net.view.pilot==id&&correct(flight::training(Net.view))&&Net.view.maxHp==(host?122:130),
                  TEXT("lobby changes applied to correct fighter"));
            Check(matchesGear(Net.view.gear),TEXT("lobby gear applied without legacy enchantments"));
        }
        if(host&&now-combatAt>1.5){LeaveParty();done=true;}
        return;
    }
    if(c.mask!=3||now<prepNext)return;
    auto advance=[&](double delay=.16){++prepPhase;prepNext=now+delay;};
    switch(prepPhase){
    case -11:
        Check(ui.page==Page::Lobby&&!ui.inCamp(),TEXT("arrived in lobby"));Key(EKeys::B);advance();break;
    case -10:
        Check(ui.inCamp(),TEXT("joined the shared camp"));advance(.6);break;
    case -9:
        Shot(TEXT("camp"));c.destination=haven::Vendor;advance(2.4);break;
    case -8:
        Check(ui.page==Page::Armory&&ui.vaultTab==2&&c.walkers[1-id].p.y>3,TEXT("both walked to the merchant"));
        advance();break;
    case -7:{
        const auto offer=flight::Arsenal::stock(ui.stockHour,0);
        prepSword=offer.piece;prepCash=200-flight::Arsenal::cost(offer);
        Key(EKeys::Enter);advance();break;
    }
    case -6:
        if(ui.pendingShop==2){Key(EKeys::Enter);prepNext=now+.25;break;}
        if(!d.collection.rack.at(0).piece&&prepSword!=flight::Arsenal::stock(ui.stockHour,0).piece&&d.Profile.coins==200){prepPhase=-7;prepNext=now+.4;break;}
        Check(d.collection.rack.at(0).piece==prepSword&&!c.gear.pieces[0]&&d.Profile.coins==prepCash,TEXT("personal merchant purchase stored, not equipped"));
        Key(EKeys::Tab);advance();break;
    case -5:
        if(prepEquip==0){Check(ui.vaultTab==0,TEXT("Merchant shortcut returns to equipment"));Key(EKeys::Enter);++prepEquip;prepNext=now+.25;break;}
        if(prepEquip==1){
            Check(c.gear.pieces[0]==prepSword&&d.Profile.coins==prepCash,TEXT("personal merchant item equipped"));
            const int level=flight::roll(prepSword);
            if(level%4!=2){prepCash-=6+2*level;prepSword+=64;Key(EKeys::U);prepEquip=2;}else prepEquip=3;
            prepNext=now+.25;break;
        }
        if(prepEquip==2){Key(EKeys::Enter);++prepEquip;prepNext=now+.25;break;}
        if(ui.pendingShop==3){Key(EKeys::Enter);prepNext=now+.25;break;}
        Check(c.gear.pieces[0]==prepSword&&d.Profile.coins==prepCash,TEXT("weapon upgrade respects rarity cap"));
        Shot(TEXT("merchant"));Key(EKeys::Escape);advance();break;
    case -4:
        c.destination=haven::Dummy;advance(2.5);break;
    case -3:
        Check(ui.practice&&ui.practice->dealt>0,TEXT("camp training dealt damage"));
        Key(EKeys::RightMouseButton);advance(.25);break;
    case -2:
        Shot(TEXT("practice"));Key(EKeys::E);advance();break;
    case -1:
        Check(ui.inCamp()&&!ui.practice&&d.Profile.coins==prepCash,TEXT("left dummy without rewards"));
        Key(EKeys::B);advance();break;
    case 0:
        prepRoom=Net.match;
        Key(EKeys::Enter);advance();break;
    case 1:
        if(!c.party[0].ready||!c.party[1].ready)return;
        Shot(TEXT("lobby-ready"));advance(.42);break;
    case 2:
        if(host)click(804,739);else Key(EKeys::T);
        advance();break;
    case 3:
        if(c.unreadySeq||c.party[c.seat].ready)return;
        Check(ui.page==Page::Tree&&ui.back==Page::Lobby&&ui.treeHero==id&&!c.ready,
              TEXT("lobby talent tree unready and selected hero"));
        Key(EKeys::R);advance();break;
    case 4:
        Check(!d.Profile.talents[id],TEXT("lobby talent refund"));
        Key(host?EKeys::Two:EKeys::Three);advance();break;
    case 5:
        if(prepEquip==3){Key(EKeys::Enter);++prepEquip;prepNext=now+.25;break;}
        Check(d.Profile.talents[id]==(1<<node),TEXT("lobby talent learned"));
        Shot(TEXT("lobby-talents"));Key(EKeys::Escape);advance();break;
    case 6:
        Check(ui.page==Page::Lobby&&!c.ready&&Net.match==prepRoom,TEXT("back to same lobby from talents"));
        if(host)Key(EKeys::F);else click(988,739);
        advance();break;
    case 7:
        Check(ui.page==Page::Workshop&&ui.back==Page::Lobby,TEXT("lobby forge opened"));
        click(178+185*id,350);advance();break;
    case 8:
        Key(EKeys::Enter);advance();break;
    case 9:{
        auto disk=MakeUnique<FLedger>();
        Check(disk->Open(true)&&correct(flight::training(disk->Data.Profile,id))&&
            disk->Data.Profile.coins==prepCash-flight::cost(id)&&correct(c.kits[id])&&
            c.kits[8].forge==(1u<<id),TEXT("lobby purchase and talents saved once"));
        Shot(TEXT("lobby-forge"));Key(host?EKeys::F:EKeys::Escape);advance();break;
    }
    case 10:
        Check(ui.page==Page::Lobby&&Net.match==prepRoom&&!c.ready&&c.mask==3&&c.pilot==id,
              TEXT("back to same lobby from forge"));
        Key(EKeys::Enter);advance();break;
    case 11:
        if(!c.party[0].ready||!c.party[1].ready)return;
        advance(.45);break;
    case 12:
        if(host)Key(EKeys::I);else click(612,739);
        advance();break;
    case 13:
        if(c.unreadySeq||c.party[c.seat].ready)return;
        if(!prepTab){prepTab=true;Key(EKeys::Tab);prepNext=now+.22;return;}
        Check(ui.page==Page::Armory&&ui.back==Page::Lobby&&!c.ready&&Net.match==prepRoom,
              TEXT("lobby armory opened and unready"));
        Check(ui.vaultTab==2,TEXT("Tab leads directly to merchant"));advance();break;
    case 14:
        Key(EKeys::Tab);advance();break;
    case 15:
        Check(ui.vaultTab==0&&matchesGear(c.gear),TEXT("returned to equipment"));
        click(94,300);advance();break;
    case 16:
        Check(ui.filterTier==5&&ui.selectedItem==d.collection.rack.equipped(id,0),TEXT("Lobby slot filters worn weapon without removal"));
        Key(EKeys::Enter);advance();break;
    case 17:
        Check(!c.gear.pieces[0]&&d.collection.rack.at(ui.selectedItem).piece==prepSword,TEXT("lobby removed weapon"));
        advance();break;
    case 18:
        Key(EKeys::Enter);advance();break;
    case 19:{
        auto disk=MakeUnique<FLedger>();
        Check(disk->Open(true)&&matchesGear(disk->Data.collection.rack.kit(id))&&matchesGear(c.gear)&&
              matchesGear(ui.collection.rack.kit(id))&&disk->Data.Profile.coins==prepCash-flight::cost(id),
              TEXT("lobby gear saved and shard balance unchanged"));
        Shot(TEXT("lobby-armory"));advance();break;
    }
    case 20:
        if(!host&&!prepFilterCleared){
            prepFilterCleared=true;Key(EKeys::Escape);prepNext=now+.18;return;
        }
        Check(ui.page==Page::Armory&&Net.match==prepRoom&&ui.filterTier==(host?5:-1)&&matchesGear(c.gear),
              TEXT("Guest clears slot filter before exit, host can leave directly"));
        Key(host?EKeys::I:EKeys::Escape);advance();break;
    case 21:
        Check(ui.page==Page::Lobby&&Net.match==prepRoom&&!c.ready&&c.mask==3&&c.pilot==id,
              TEXT("back to same lobby from armory"));
        Shot(TEXT("lobby-updated"));Key(EKeys::P);advance();break;
    case 22:
        Check(ui.inspectPowers&&ui.preview&&matchesGear(ui.preview->gear),TEXT("lobby power card uses equipped gear"));
        Check(ui.inspectPowers&&ui.preview&&correct(flight::training(*ui.preview)),TEXT("lobby power card refreshed"));
        Key(EKeys::Escape);advance();break;
    case 23:
        if(host)Key(EKeys::Enter);
        advance();break;
    case 24:
        if(!c.party[0].ready)return;
        if(host)Handle(Action::Launch);
        advance(host?.28:.85);break;
    case 25:
        if(host)Check(!c.playing&&!c.party[1].ready,TEXT("launch blocked until guest readies again"));
        else Key(EKeys::Enter);
        advance();break;
    case 26:
        if(host&&c.party[1].ready)Handle(Action::Launch);
        break;
    }
}
