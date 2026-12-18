// Drives the actual home, guide and talent menus in an isolated test profile.
void GuideTrial(){
    auto click=[&](float x,float y){
        const float scale=FMath::Min(ui.output.X/1600.f,ui.output.Y/900.f);
        ui.mouse=FVector2D(ui.output.X*.5f+(x-800)*scale,ui.output.Y*.5f+(y-450)*scale);
        Key(EKeys::LeftMouseButton);
    };
    if(frame==3){
        d.Profile=flight::Profile{};
        d.Profile.mastery[5]=1200;d.Profile.mastery[8]=80;
        d.Options=sail::Settings{};
        ui.campaign=ui.suspended=false;
        ui.pilot=d.Pilot=5;d.Active=d.otherActive=d.singleCampaign=0;
        ui.noticeUntil=0;
    }
    if(frame==10)Shot(TEXT("guideHome"));
    if(frame==11){
        // The 2.0 home screen resumes slot 1 (Act I), never the old wave slot.
        ui.campaign=true;d.singleCampaign=1;
        flight::start(r,d.Profile,502,5);flight::beginAct(r);
        flight::start(d.other,d.Profile,503,8);
        d.Active=d.otherActive=1;ui.suspended=true;
    }
    if(frame==14)Key(EKeys::T);
    if(frame==18){
        Check(ui.page==Page::Tree&&ui.treeHero==5&&!InFlight,TEXT("home talents with two saved runs"));
        Key(EKeys::Enter);
    }
    if(frame==20)Key(EKeys::Down);
    if(frame==22)Key(EKeys::Enter);
    if(frame==25){
        Check(d.Profile.talents[5]==9&&r.talents==0,TEXT("branch trained without changing saved talents"));
        Shot(TEXT("talentsHome"));
    }
    if(frame==26)Key(EKeys::Tab);
    if(frame==28){
        Check(ui.treeHero==6&&ui.pilot==5,TEXT("Tab browses heroes without changing selected hero"));
        click(967,150);
    }
    if(frame==30)Key(EKeys::Enter);
    if(frame==32){
        Check(ui.treeHero==1&&!d.Profile.talents[1],TEXT("locked tree is read only"));
        Shot(TEXT("talentsLocked"));
    }
    if(frame==33){d.Profile.mastery[1]=80;click(304,411);}
    if(frame==34){
        Check(!(d.Profile.pilots&2)&&d.Profile.talents[1]==1,TEXT("co-op mastery trains a solo-locked hero"));
        click(1472,149);
    }
    if(frame==36)click(304,411);
    if(frame==38){
        Check(ui.treeHero==8&&d.Profile.talents[8]==1&&d.Profile.talents[5]==9,TEXT("mouse selects and trains a second hero"));
        Key(EKeys::R);
    }
    if(frame==41){
        auto restored=MakeUnique<FLedger>();
        Check(!d.Profile.talents[8]&&d.Profile.talents[5]==9&&flight::points(d.Profile,8)==1,TEXT("free refund applies to one hero"));
        Check(restored->Open(true)&&restored->Data.Profile.talents[5]==9&&!restored->Data.Profile.talents[8]&&
            restored->Data.Active&&restored->Data.otherActive&&
            FMemory::Memcmp(&restored->Data.Run,&r,sizeof(r))==0&&
            FMemory::Memcmp(&restored->Data.other,&d.other,sizeof(d.other))==0&&
            r.seed==502&&d.other.seed==503&&r.talents==0&&d.other.talents==0,TEXT("talents persisted and both suspended runs intact"));
        Key(EKeys::Escape);
    }
    if(frame==44){
        Check(ui.page==Page::Home&&!InFlight,TEXT("back from tree to home"));
        click(310,720);
    }
    if(frame==47){Check(ui.page==Page::Tree&&ui.treeHero==5,TEXT("home talent button"));Key(EKeys::T);}
    if(frame==51)click(1376,711);
    if(frame>=54&&frame<118){
        int index=(frame-54)/4,part=(frame-54)%4;
        if(!part){
            d.Options.french=index>=8;
            if(index==8){
                FCStringAnsi::Strcpy(d.Options.keys[sail::Up],"Z");
                FCStringAnsi::Strcpy(d.Options.keys[sail::Left],"Q");
                FCStringAnsi::Strcpy(d.Options.keys[sail::Power],"F");
                Key(EKeys::One);
            }else if(index==1)click(311,364);
            else if(index==2)Key(EKeys::MouseScrollDown);
            else if(index==3)Key(EKeys::Down);
            else if(index>0)Key(EKeys::Tab);
        }
        if(part==3){
            Log(FString::Printf(TEXT("TOPIC section=%d french=%d rows=%d"),ui.guideSection,int(d.Options.french),ui.guideWrap));
            Check(ui.page==Page::Guide&&ui.guideSection==index%8&&ui.guideWrap>0&&ui.guideWrap<=2,TEXT("bilingual combat guide fits"));
            Shot(*FString::Printf(TEXT("topic%02d"),index));
        }
    }
    if(frame==127)Key(EKeys::One);
    if(frame>=129&&frame<183){
        int i=(frame-129)/3;
        if((frame-129)%3==0){d.Options.french=i>=9;Key(EKeys::Right);}
        if((frame-129)%3==2){
            Check(ui.guideHero==(6+i)%9&&ui.guideWrap<=2&&ui.preview&&ui.preview->pilot==ui.guideHero,TEXT("hero controls and techniques fit"));
        }
    }
    if(frame==184)Key(EKeys::Left);
    if(frame==186)Key(EKeys::P);
    if(frame==189){
        Check(ui.inspectPowers&&ui.preview&&ui.preview->pilot==4&&ui.pilot==5,TEXT("power details follow preview hero"));
        Key(EKeys::D);
    }
    if(frame==191){Check(ui.powerNumbers,TEXT("numbers from guide"));Key(EKeys::Escape);}
    if(frame==193){
        Check(!ui.inspectPowers&&ui.page==Page::Guide&&ui.guideHero==4,TEXT("back to same guide hero"));
        Key(EKeys::Escape);
    }
    if(frame==196){Check(ui.page==Page::Home&&ui.pilot==5,TEXT("guide preserved selected hero"));Shot(TEXT("guideHomeFR"));}
    if(frame==198)Key(EKeys::T);
    if(frame==201)Shot(TEXT("talentsHomeFR"));
    if(frame==202)Key(EKeys::Escape);
    if(frame==205)Key(EKeys::Enter);
    if(frame==209)Key(EKeys::Escape);
    if(frame==212)Key(EKeys::G);
    if(frame==215){
        Check(ui.page==Page::Guide&&ui.back==Page::Pause&&r.talents==0&&r.seed==502&&r.act.active,TEXT("solo guide keeps original run"));
        Shot(TEXT("guidePaused"));Key(EKeys::P);
    }
    if(frame==218){Check(ui.inspectPowers&&ui.page==Page::Guide,TEXT("paused guide opens live power details"));Key(EKeys::Escape);}
    if(frame==220)Key(EKeys::Escape);
    if(frame==223){Check(ui.page==Page::Pause,TEXT("back from guide to pause"));StopQA();}
}
