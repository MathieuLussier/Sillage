// Two real rendered peers. Exercise the same clicks, keys and ready acknowledgements
// as the lobby, including a launch attempt while the guest is still preparing.
bool lobbyProbe=false;
int prepPhase=-11;
bool prepTab=false;
double prepNext=0;
FGuid prepRoom;
void LobbyTrial(double now){
    auto& c=ui.lobby;
    const bool host=peerTest==1;
    const int id=peerTest-1, node=host?1:2;
    const int blade=host?1:2,cloak=host?5:7;
    auto matchesGear=[&](flight::Loadout gear){
        return flight::design(gear.pieces[0])==id+1&&flight::roll(gear.pieces[0])==5&&gear.blade&&gear.cloak&&gear.blade==d.collection.items[blade]&&gear.cloak==d.collection.items[cloak];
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
            Check(matchesGear(Net.view.gear),TEXT("lobby armory applied both items to correct fighter"));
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
        if(!host)Key(EKeys::Right);
        advance();break;
    case -7:
        Key(EKeys::Enter);advance();break;
    case -6:
        Check(flight::design(c.gear.pieces[0])==id+1&&d.Profile.coins==186,TEXT("personal merchant item equipped"));
        Key(EKeys::U);advance();break;
    case -5:
        Check(flight::roll(c.gear.pieces[0])==5&&d.Profile.coins==172,TEXT("weapon upgraded once"));
        Shot(TEXT("merchant"));Key(EKeys::Escape);advance();break;
    case -4:
        c.destination=haven::Dummy;advance(2.5);break;
    case -3:
        Check(ui.practice&&ui.practice->dealt>0,TEXT("camp training dealt damage"));
        Key(EKeys::RightMouseButton);advance(.25);break;
    case -2:
        Shot(TEXT("practice"));Key(EKeys::E);advance();break;
    case -1:
        Check(ui.inCamp()&&!ui.practice&&d.Profile.coins==172,TEXT("left dummy without rewards"));
        Key(EKeys::B);advance();break;
    case 0:
        prepRoom=Net.match;
        Key(EKeys::Enter);advance();break;
    case 1:
        if(!c.party[0].ready||!c.party[1].ready)return;
        Shot(TEXT("lobby-ready"));advance(.42);break;
    case 2:
        if(host)click(210,546);else Key(EKeys::T);
        advance();break;
    case 3:
        if(c.unreadySeq||c.party[c.seat].ready)return;
        Check(ui.page==Page::Tree&&ui.back==Page::Lobby&&ui.treeHero==id&&!c.ready,
              TEXT("lobby talent tree unready and selected hero"));
        Key(EKeys::R);advance();break;
    case 4:
        Check(!d.Profile.talents[id],TEXT("lobby talent refund"));
        click(300+482*node,400);advance();break;
    case 5:
        Check(d.Profile.talents[id]==(1<<node),TEXT("lobby talent learned"));
        Shot(TEXT("lobby-talents"));Key(EKeys::Escape);advance();break;
    case 6:
        Check(ui.page==Page::Lobby&&!c.ready&&Net.match==prepRoom,TEXT("back to same lobby from talents"));
        if(host)Key(EKeys::F);else click(432,546);
        advance();break;
    case 7:
        Check(ui.page==Page::Workshop&&ui.back==Page::Lobby,TEXT("lobby forge opened"));
        click(201+235*id,328);advance();break;
    case 8:
        Key(EKeys::Enter);advance();break;
    case 9:{
        auto disk=MakeUnique<FLedger>();
        Check(disk->Open(true)&&correct(flight::training(disk->Data.Profile,id))&&
            disk->Data.Profile.coins==172-flight::cost(id)&&correct(c.kits[id])&&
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
        if(host)Key(EKeys::I);else click(439,484);
        advance();break;
    case 13:
        if(c.unreadySeq||c.party[c.seat].ready)return;
        if(!prepTab){prepTab=true;Key(EKeys::Tab);prepNext=now+.22;return;}
        Check(ui.page==Page::Armory&&ui.back==Page::Lobby&&!c.ready&&Net.match==prepRoom,
              TEXT("lobby armory opened and unready"));
        click(655,437);advance();break;
    case 14:
        Key(EKeys::Enter);advance();break;
    case 15:
        Check(c.gear.blade==d.collection.items[0]&&!c.gear.cloak&&d.collection.cloak<0,
              TEXT("lobby removed only cloak"));
        click(234,437+94*blade);advance();break;
    case 16:
        click(1250,700);advance();break;
    case 17:
        Check(c.gear.blade==d.collection.items[blade]&&!c.gear.cloak,TEXT("lobby replaced enchantment"));
        click(655,437+94*(cloak-4));advance();break;
    case 18:
        Key(EKeys::Enter);advance();break;
    case 19:{
        auto disk=MakeUnique<FLedger>();
        Check(disk->Open(true)&&matchesGear(disk->Data.collection.worn())&&matchesGear(c.gear)&&
              matchesGear(ui.collection.worn())&&disk->Data.Profile.coins==172-flight::cost(id),
              TEXT("lobby gear saved and shard balance unchanged"));
        Shot(TEXT("lobby-armory"));advance();break;
    }
    case 20:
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
