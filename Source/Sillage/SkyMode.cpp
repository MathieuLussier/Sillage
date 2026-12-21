#include "SkyMode.h"
#include "Ledger.h"
#include "Company.h"
#include "RoutePilot.h"
#include "ChapterDrill.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Orchestre.h"
#include "WindStage.h"
#include "MotionSkin.h"
#include "Engine/Font.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Canvas.h"
#include "GameFramework/GameUserSettings.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "RHI.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "RenderTimer.h"
#include "Misc/CommandLine.h"
#include "Framework/Application/SlateApplication.h"

namespace
{
using sail::Page;
using sail::Action;
UFont* Typeface(const TCHAR* face,int size)
{
    UFont* font=NewObject<UFont>();
    font->FontCacheType=EFontCacheType::Runtime;
    font->LegacyFontSize=size;
    font->LegacyFontName=TEXT("Regular");
    font->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.Emplace(
        FName(TEXT("Regular")),FPaths::ProjectContentDir()/TEXT("Type")/face,EFontHinting::AutoLight,EFontLoadingPolicy::LazyLoad);
    return font;
}
}
struct FSky
{
    ASkyHelm* Controller=nullptr;
    FLedger Book;
    FVoyage& d=Book.Data;
    flight::Run& r=d.Run;
    sail::UI ui;
    FCompanyNet Net;
    flight::Run& Current(){return ui.lobby.playing?Net.view:r;}
    FWindStage Stage;
    FOrchestre Music;
    TStrongObjectPtr<UFont> Title,Body;
    bool QA=false, InFlight=false, dash=false, cast=false;
    bool skill=false,actReel=false,chapterAudio=false;
    int frame=0;
    // The ActTour Oracle rehearsal holds Shift to trigger Shatter.
    // Release it before measuring effects in later live frames.
    bool inspectOffers=false;
    int reserveTick=0;
    float acc=0, hold=0, checkpoint=0;
    // DrawHUD is still using the swap chain when a button is clicked. Resize
    // only from PlayerTick on the following frame, before drawing starts.
    bool applyOnTick=true, persistOnTick=false;
    int wasMode=-1;
    int lastPreset=-1;
    FIntPoint lastOutput{0,0};
    void Log(const FString& msg)
    {
        UE_LOG(LogTemp,Display,TEXT("SKY %s"),*msg);
        if(QA) FFileHelper::SaveStringToFile(msg+LINE_TERMINATOR,*(Book.Folder/TEXT("run.log")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
    }
    void Notice(const FString& s){ui.notice=s;ui.noticeUntil=ui.time+4.f;}
    bool Save()
    {
        if(Benchmark || Gallery || PowerTest || WaveTest || SilenceTest || CursorTest || LegendTest || KeyTest || Marathon || DisplayTest) return true;
        if(!Book.Save()){Notice(TEXT("Échec d’écriture du carnet. Vérifiez l’espace disponible."));return false;}
        checkpoint=0;
        return true;
    }
    void ApplySettings()
    {
        if(QA && !DisplayTest) return;
        const auto& opt=d.Options;
        auto* video=UGameUserSettings::GetGameUserSettings();
        if(!video) return;
        if(lastPreset<0 || opt.displayMode!=wasMode || (opt.displayMode==1 && lastPreset!=opt.resolution))
        {
            const auto& metrics=FSlateApplication::Get().GetCachedDisplayMetricsByRef();
            FIntPoint size(metrics.PrimaryDisplayWidth,metrics.PrimaryDisplayHeight);
            if(opt.displayMode==1)
            {
                const auto& area=metrics.PrimaryDisplayWorkAreaRect;
                const int availableW=FMath::Max(640,area.Right-area.Left-32);
                const int availableH=FMath::Max(360,area.Bottom-area.Top-64);
                const auto target=opt.resolution==sail::NativeSize?size:sail::RenderSizes[opt.resolution];
                // Fit the client area and its title bar inside the working desktop.
                int units=FMath::Min(availableW/16,availableH/9);
                units=FMath::Min(units,FMath::Min(target.X/16,target.Y/9));
                size={16*units,9*units};
            }
            // Keep the native desktop mode in fullscreen too. The render slider controls 3D resolution.
            video->SetFullscreenMode(opt.displayMode==1?EWindowMode::Windowed:
                opt.displayMode==2?EWindowMode::Fullscreen:EWindowMode::WindowedFullscreen);
            video->SetScreenResolution(size);
            video->ApplyResolutionSettings(false);
            video->ConfirmVideoMode();
        }
        wasMode=opt.displayMode;
        lastPreset=opt.resolution;
        lastOutput=FIntPoint::ZeroValue;
        if(auto* cap=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))) cap->Set(float(opt.fps),ECVF_SetByCode);
    }
    void UpdateOutput()
    {
        FIntPoint size;
        Controller->GetViewportSize(size.X,size.Y);
        if(size.X<=0 || size.Y<=0) return;
        ui.output=size;
        if(size==lastOutput) return;
        lastOutput=size;
        // Change only the 3D render scale in borderless mode. Slate and the HUD
        // stay at the output resolution, including after a manual window resize.
        float pct=100.f;
        if((!QA || DisplayTest) && d.Options.resolution!=sail::NativeSize)
            pct=FMath::Clamp(100.f*sail::RenderSizes[d.Options.resolution].Y/size.Y,25.f,200.f);
        if(!QA||DisplayTest){
            const int cap=ui.quality==0?960:ui.quality==1?1600:0;
            if(cap)pct=FMath::Min(pct,FMath::Clamp(100.f*cap/size.X,25.f,100.f));
            if(auto* bloom=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BloomQuality")))bloom->Set(ui.quality==0?0:ui.quality==1?2:3,ECVF_SetByCode);
        }
        if(auto* scale=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
            scale->Set(pct,ECVF_SetByCode);
    }
    void Open(ASkyHelm* c)
    {
        Controller=c;
        QA=FParse::Param(FCommandLine::Get(),TEXT("SkyTest"));
#if WITH_EDITOR
        int catalogueStage=flight::PublishedChapterStage;
        if(QA&&FParse::Value(FCommandLine::Get(),TEXT("ChapterStage="),catalogueStage)&&
           catalogueStage>=flight::PublishedChapterStage&&catalogueStage<=flight::ChapterEntries)
            flight::chapterStudyStage=catalogueStage;
#endif
        motionStudy=QA&&FParse::Param(FCommandLine::Get(),TEXT("MotionStudy"));
        actReel=QA&&!motionStudy&&FParse::Param(FCommandLine::Get(),TEXT("ActReel"));
        DisplayTest=QA && FParse::Param(FCommandLine::Get(),TEXT("SkyDisplay"));
        Benchmark=QA && FParse::Param(FCommandLine::Get(),TEXT("SkyBench"));
        Gallery=QA && FParse::Param(FCommandLine::Get(),TEXT("SkyTour"));
        Verify=QA && FParse::Param(FCommandLine::Get(),TEXT("SkyVerify"));
        LegendTest=QA && FParse::Param(FCommandLine::Get(),TEXT("SkyLegends"));
        CursorTest=QA && FParse::Param(FCommandLine::Get(),TEXT("SkyCursor"));
        SilenceTest=QA && FParse::Param(FCommandLine::Get(),TEXT("SkySilence"));
        WaveTest=QA && FParse::Param(FCommandLine::Get(),TEXT("SkyWaves"));
        PowerTest=QA && FParse::Param(FCommandLine::Get(),TEXT("SkyPowers"));
        KeyTest=QA && FParse::Param(FCommandLine::Get(),TEXT("SkyKeys"));
        PendingLoad=QA && FParse::Param(FCommandLine::Get(),TEXT("SkyPendingLoad"));
        PendingSave=QA && FParse::Param(FCommandLine::Get(),TEXT("SkyPendingSave"));
        Marathon=QA && FParse::Param(FCommandLine::Get(),TEXT("SkyMarathon"));
        proof.active=QA&&FParse::Param(FCommandLine::Get(),TEXT("InputProof"));
        ui.lobby.study=QA?0:flight::RandomCrossing;
        if(QA&&FParse::Value(FCommandLine::Get(),TEXT("Crossing="),ui.lobby.study))
            ui.lobby.study=FMath::Clamp(ui.lobby.study,flight::RandomCrossing,3);
        bool ok=Book.Open(QA);
        ui.builds=Book.Builds;ui.reserveCount=Book.Log.waiting();
        FString preset;
        if(FFileHelper::LoadFileToString(preset,*(Book.Folder/TEXT("Graphics.txt")))&&
           (preset==TEXT("0")||preset==TEXT("1")||preset==TEXT("2")))ui.quality=FCString::Atoi(*preset);
        FString language;
        if(FParse::Value(FCommandLine::Get(),TEXT("SkyLang="),language))
        {
            if(language.Equals(TEXT("fr"),ESearchCase::IgnoreCase)) d.Options.french=1;
            if(language.Equals(TEXT("en"),ESearchCase::IgnoreCase)) d.Options.french=0;
        }
        if(DisplayTest)
        {
            Log(FString::Printf(TEXT("READ version=%u valid=%d serial=%llu master=%d"),d.Version,int(ok),d.Serial,int(d.Options.master)));
            d.Options=sail::Settings{};
        }
        ui.campaign=d.singleCampaign!=0;
        flight::unlock(d.collection.rack,d.Profile.bosses,d.Profile.bestWave);
        d.collection.rack.prepare();
        if(ok)d.Checksum=d.Hash();
        ui.trophies=d.trophies;ui.charm=d.charm;
        ui.collection=d.collection;ui.networkPrefs=d.networkPrefs;ui.access=Book.LoadAccess();
        FMemory::Memcpy(ui.records,d.records,sizeof(d.records));
        OpenParty();
        BeginJourney();
        Net.FindSave(ui.lobby,Book.Folder);
        ui.pilot=d.Pilot;
        ui.suspended=d.Active!=0;
        if(Book.BadCopies) Notice(ok?TEXT("Copie de secours chargée."):TEXT("Carnet illisible. Profil temporaire créé."));
        Title.Reset(Typeface(TEXT("Cinzel.ttf"),106));
        Body.Reset(Typeface(TEXT("Outfit.ttf"),32));
        Stage.Init(c->GetWorld());
        if(QA){
            OpenMotionStudy();OpenReview();
            if(travel.enabled||review6.enabled){
                int animated6=0;
                if(Stage.castRig)for(int slot6=FMovingCast::Guardians;slot6<FMovingCast::Ensemble;++slot6)
                    if(Stage.castRig->models[slot6].batch.Mesh)++animated6;
                Log(FString::Printf(TEXT("RESOURCE visit=%u stage=%d study=%d rigs=%d signs=%d/%d land=%d"),
                    travel.visit,flight::chapterStage(),int(WITH_EDITOR),animated6,
                    Stage.arcLoaded,Stage.arcExpected,Stage.landLoaded));
            }
        }
        chapterAudio=QA&&(travel.enabled||review6.enabled)&&FParse::Param(FCommandLine::Get(),TEXT("ChapterAudio"));
        Music.capture=DisplayTest||actReel||(motionStudy&&!motionPerf)||chapterAudio;
        Stage.measure=QA;
        Stage.closeup=actReel&&FParse::Param(FCommandLine::Get(),TEXT("FeetStudy"));
        Music.Init(c->GetWorld());
        Log(FString::Printf(TEXT("OPEN meshes=%d/%d file=%d serial=%llu bad=%d active=%d seed=%u tick=%d runs=%d music=%d"),Stage.loaded,int(FWindStage::Count),int(ok),d.Serial,Book.BadCopies,d.Active,r.seed,r.tick,d.Profile.runs,d.Options.music));
    }
#include "CampControl.inl"
#include "HaltControl.inl"
    void UpdateRecord(const flight::Run& run){
        d.Record(run);
        FMemory::Memcpy(ui.records,d.records,sizeof(d.records));
    }
    void Grant(const flight::Run& run,int seat,int& awarded){
        UpdateRecord(run);
        const int fresh=(run.vault.earned|(run.act.active?0:flight::legacyTrophies(run)))&~d.trophies;
        if(fresh){d.trophies|=fresh;ui.trophies=d.trophies;}
        auto old=d.collection.rack.buildings;
        flight::unlock(d.collection.rack,d.Profile.bosses+run.bosses,FMath::Max(run.wave,d.Profile.bestWave));
        if(old!=d.collection.rack.buildings){
            ui.collection=d.collection;
            Notice(d.Options.french?TEXT("Fort-Braise s’agrandit !"):TEXT("Emberhold has grown!"));
        }
        if(run.act.active){
            if(run.campaign.chapter)return;
            const auto occupied=[](const flight::Arsenal& rack){
                int n=0;
                for(int j=0;j<rack.capacity();++j)n+=rack.cellAt(j).piece!=0;
                return n;
            };
            const int before=run.act.won()?occupied(d.collection.rack):0;
            if(flight::bankAct(run,d.collection,d.Profile,awarded)){
                ui.newFinds+=FMath::Max(0,occupied(d.collection.rack)-before);
                ui.collection=d.collection;
                ui.lobby.newItem=d.collection.latest;
            }
            return; // The caller persists the receipt and result together.
        }
        if(awarded>=run.drops){
            if(fresh){Save();Notice(d.Options.french?TEXT("Nouveau succès"):TEXT("Achievement unlocked"));}
            return;
        }
        // Apply every confirmed drop once, in the same A/B record as the watermark.
        for(;awarded<run.drops;++awarded){
            int slot=0;
            const auto piece=flight::spoils(run.seed,awarded+1,seat,slot,run.route.tier,run.rules.challenge);
            if(!d.collection.rack.deposit(slot,piece)){
                const TCHAR* en[]={TEXT("Weapon"),TEXT("Helm"),TEXT("Armor"),TEXT("Boots"),TEXT("Ring"),TEXT("Amulet")};
                const TCHAR* fr[]={TEXT("Arme"),TEXT("Casque"),TEXT("Armure"),TEXT("Bottes"),TEXT("Anneau"),TEXT("Amulette")};
                const TCHAR* tier[]={TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Legendary")};
                const TCHAR* rang[]={TEXT("Commun"),TEXT("Inhabituel"),TEXT("Rare"),TEXT("Épique"),TEXT("Légendaire")};
                int grade=flight::grade(piece);
                Notice(FString(d.Options.french?fr[slot/3]:en[slot/3])+TEXT("   •   ")+(d.Options.french?rang[grade]:tier[grade]));
            }else d.Profile.coins=FMath::Min(d.Profile.coins+5,1000000000);
            auto item=flight::treasure(run.seed,awarded+1,seat,run.route.tier,run.rules.challenge);
            if(d.collection.collect(item)){
                ui.lobby.newItem=d.collection.latest;
                if(!ui.notice.Len()||ui.noticeUntil<=ui.time)Notice(d.Options.french?TEXT("Nouvel équipement dans l’armurerie"):TEXT("New gear in the armory"));
            }else d.Profile.coins=FMath::Min(d.Profile.coins+5,1000000000);
        }
        if(fresh)Notice(d.Options.french?TEXT("Nouveau succès"):TEXT("Achievement unlocked"));
        ui.collection=d.collection;Save();
    }
    void Handle(Action a)
    {
        if(HaltCommand(a))return;
        if(a==Action::PlaySolo&&!Net.wire&&!InFlight){
            if(ui.campaign!=(ui.index==1))Handle(Action::SoloMode);
            if(d.Active)Handle(Action::Resume);
            else ui.page=Page::Pilots;
            return;
        }
        if(a==Action::SoloMode&&!Net.wire&&!InFlight){
            Swap(d.Active,d.otherActive);Swap(r,d.other);Swap(d.soloGranted,d.otherGranted);
            ui.campaign=!ui.campaign;d.singleCampaign=int(ui.campaign);
            ui.suspended=d.Active!=0;
            if(d.Active)ui.pilot=d.Pilot=r.pilot;
            Save();return;
        }
        if(a==Action::SwitchKit){
            auto& c=ui.lobby;
            const bool lobby=ui.page==Page::Lobby;
            if((!lobby&&ui.page!=Page::Pilots)||InFlight||c.playing||ui.index<0||ui.index>=3||
               (lobby&&(c.pending||c.resume||c.ready||c.unreadySeq)))return;
            auto& rack=d.collection.rack;
            const int hero=lobby?c.pilot:ui.pilot;
            if(hero<0||hero>=flight::NPilots||!(d.Profile.pilots&(1u<<hero)))return;
            const auto before=rack.wardrobe;
            rack.wardrobe.active[hero]=uint8(ui.index);
            ++rack.wardrobe.revision;
            if(!Save()){rack.wardrobe=before;ui.sound=3;return;}
            ui.collection=d.collection;ui.preview.Reset();
            c.gear=rack.kit(c.pilot);c.imprint=rack.imprint(c.pilot);return;
        }
        if(a==Action::NetworkPref){
            d.networkPrefs^=1u<<ui.index;ui.networkPrefs=d.networkPrefs;
            if(ui.index==3){
                ui.access.numbers=(d.networkPrefs&8)?0:2;
                ui.access.dps=ui.access.vitalNumbers=ui.access.numbers!=0;
                ui.accessDirty=true;
            }
            if(!(d.networkPrefs&4))ui.lobby.resume=false;
            Save();return;
        }
        if(a==Action::Practice){
            auto& c=ui.lobby;
            if(InFlight||!ui.inCamp()||c.ready)return;
            const int hero=c.resume?c.savedPilot:c.pilot;
            ui.practice=MakeShared<flight::Run>();sparTime=0;
            flight::startTrained(*ui.practice,c.resume?c.savedKit:flight::training(d.Profile,hero),671u,hero);
            flight::beginAct(*ui.practice);
            const int seat=ui.page==Page::Lobby?c.seat:0;
            if(seat>=0&&seat<4)c.walkers[seat].practice={};
            ui.practice->charm=c.resume?c.savedCharm:d.charm;
            ui.practice->gear=c.resume?c.savedGear:d.collection.rack.kit(c.pilot);
            ui.practice->imprint=c.resume?c.savedImprint:d.collection.rack.imprint(hero);
            return;
        }
        if(a==Action::Train||a==Action::Buy||a==Action::Smith||a==Action::Charm){
            auto& c=ui.lobby;
            const Page panel=a==Action::Train?Page::Tree:a==Action::Buy?Page::Workshop:a==Action::Charm?Page::Achievements:Page::Armory;
            const bool stop=InFlight&&ui.haltEditor()&&Current().campaign.halt()&&!ui.deliveryFailed&&!ui.readingBuild;
            if(ui.page!=panel)return;
            if(stop){
                if(c.confirmed||(a==Action::Train?ui.treeHero:ui.outfitHero)!=Current().pilot)return;
            }else if(InFlight||c.playing||(Net.wire&&(ui.back!=Page::Lobby||c.pending||c.ready||c.unreadySeq)))return;
            // Edit the persistent profile only. A suspended run keeps its original build.
            if(a==Action::Charm){
                if(ui.page!=Page::Achievements||ui.index<0||ui.index>=flight::TrophyCount||!(d.trophies&(1<<ui.index)))return;
                const int old=d.charm;d.charm=old==ui.index+1?0:ui.index+1;
                if(!Save()){d.charm=old;return;}
                c.charm=ui.charm=d.charm;ui.preview.Reset();return;
            }
            if(a==Action::Smith){
                auto& bag=d.collection.rack;
                const auto before=bag;
                auto& funds=d.Profile.coins;
                const int balance=funds;
                const uint32 hour=uint32(FDateTime::UtcNow().ToUnixTimestamp()/3600);
                bool ok=false;
                auto& w=bag.wardrobe;
                const int hero=ui.outfitHero,cell=ui.selectedItem;
                if(hero<0||hero>=flight::NPilots||!w.schema||w.revision!=ui.quotedRevision)return;
                if(ui.quotedSerial&&(cell<0||cell>=166||w.items[cell].serial!=ui.quotedSerial))return;
                switch(ui.index){
                    case 0:ok=bag.move(ui.moveFrom,ui.moveTo);break;
                    case 1:ok=bag.manage(ui.askedPage,0,funds);if(ok)bag.reclaim();break;
                    case 2:ok=ui.stockHour==hour&&bag.shop(hour,ui.shopPos,funds);break;
                    case 3:ok=bag.craft(cell,ui.smithOp,ui.smithLine,funds,ui.quotedRevision);break;
                    case 5:ok=ui.batch.apply(bag,funds);break;
                    case 6:ok=bag.assign(hero,ui.moveFrom,ui.moveTo);break;
                    case 7:if(ui.moveTo>=0&&ui.moveTo<3){w.active[hero]=uint8(ui.moveTo);ok=true;}break;
                    case 8:case 9:if(bag.at(cell).piece){w.items[cell].flags^=uint8(ui.index==8?1:2);ok=true;}break;
                    case 10:if(ui.canUndoRack&&w.revision==ui.undoRevision){bag=ui.priorRack;ok=true;}break;
                }
                if(ok)w.revision=before.wardrobe.revision+1;
                if(!ok||!bag.sound()||!SaveEdit(ui.index==6||ui.index==7||ui.index==10||(ui.index==3&&bag.equipped(hero,flight::gearSlotOf(before.at(cell).index))==cell)?1:0)){bag=before;funds=balance;ui.sound=3;ui.collection=d.collection;return;}
                // Local session history. Only a completed save creates a receipt.
                if(ui.index==1||ui.index==2||ui.index==3||ui.index==5){
                    ui.receiptCount=FMath::Min(7,ui.receiptCount+1);
                    for(int j=ui.receiptCount-1;j>0;--j)ui.receipts[j]=ui.receipts[j-1];
                    const int model=ui.index==2?bag.at(before.emptyCell()).index:ui.index==3?bag.at(cell).index:-1;
                    ui.receipts[0]={ui.index,ui.smithOp,funds-balance,funds,model};
                    if(ui.index==3){
                        ui.receipts[0].copySerial=w.items[cell].serial;
                        ui.receipts[0].sameValues=ui.smithOp==4&&!FMemory::Memcmp(
                            &before.wardrobe.items[cell].traits,&w.items[cell].traits,sizeof(flight::Inscription));
                    }
                }
                ui.canUndoRack=ui.index==0||(ui.index>=6&&ui.index<=9);
                if(ui.canUndoRack){ui.priorRack=before;ui.undoRevision=w.revision;}
                ui.batch={};ui.batching=false;ui.heldCell=-1;ui.smithLine=-1;ui.smithChoice=0;
                if(ui.index==1){ui.shelfPage=bag.pages-1;ui.selectedItem=ui.shelfPage*16;}
                if(ui.index==2){ui.selectedItem=before.emptyCell();ui.shelfPage=ui.selectedItem/16;}
                if(ui.index==0){ui.selectedItem=ui.moveTo;ui.shelfPage=ui.moveTo/16;}
                ui.lastSmithAction=ui.index;ui.resultUntil=ui.time+3;
                ui.collection=d.collection;c.gear=bag.kit(c.pilot);c.imprint=bag.imprint(c.pilot);ui.preview.Reset();return;
            }
            if(a==Action::Train&&ui.index>=100&&ui.index<=105){
                const int i=ui.index-100;
                const auto before=d.Profile;
                if(i<3){
                    if(!Book.StoreBuild(d.Profile,ui.treeHero,i)){ui.sound=3;return;}
                    ui.builds=Book.Builds;
                }else if(!Book.Builds.apply(d.Profile,ui.treeHero,i-3)||!SaveEdit(2)){
                    d.Profile=before;ui.sound=3;return;
                }
                c.refreshTraining(d.Profile);ui.preview.Reset();return;
            }
            const auto profileBefore=d.Profile;
            const bool changed=a==Action::Train?flight::train(d.Profile,ui.treeHero,ui.index):
                                                flight::buy(d.Profile,ui.index);
            if(changed){
                if(!SaveEdit(2)){d.Profile=profileBefore;ui.sound=3;return;}
                c.refreshTraining(d.Profile);
                ui.preview.Reset();
            }
            return;
        }
        if(PartyAction(a))return;
        switch(a)
        {
        case Action::Start:
        case Action::Resume:
            if(Net.wire||InFlight)return;
            ui.previewCard=-1;ui.readingBuild=ui.deliveryFailed=false;
            ui.lobby.stop=ui.lobby.received=0;ui.lobby.confirmed=false;
            ui.newFinds=ui.heldFinds=0;
            if(a==Action::Start)
            {
                if(d.Active || !(d.Profile.pilots & (1<<ui.pilot))) break;
                d.Pilot=ui.pilot;
                flight::start(r,d.Profile,ui.seed?ui.seed:FMath::Max(1u,FGuid::NewGuid().A),d.Pilot);
                r.rules.challenge=ui.challenge;
                d.soloGranted=0;ui.lobby.newItem=-1;
                r.gear=d.collection.rack.kit(d.Pilot);r.imprint=d.collection.rack.imprint(d.Pilot);r.charm=d.charm;
                if(!QA||ui.campaign){
                    const auto id=FGuid::NewGuid();
                    flight::beginCampaign(r,{id.A,id.B,id.C,id.D},flight::prepare(d.Profile,d.collection.rack,d.Pilot),ui.lobby.study);
                    if(!r.campaign.chapter)return;
                }
                d.Active=1;
                if(!Save()){d.Active=0;return;}
            }
            if(!d.Active) break;
            if(r.act.active&&!r.campaign.chapter&&!r.route.ending){
                const auto prior=MakeUnique<flight::Run>(r);
                FLedger::MigrateAdventure(r,d.Profile);
                if(!Save()){r=*prior;return;}
            }
            ui.soloDeadline=0;ui.announcedOffer=0;ui.previewCard=-1;ui.pickOpen=ui.pickHover=false;ui.seenSites=-1;ui.completedSite=-1;
            acc=hold=ui.callTime=ui.silenceLifted=0; dash=cast=skill=false;
            ui.pilot=r.pilot;ui.campaign=r.route.active!=0;
            ui.noticeUntil=0;
            Stage.Focus=FVector2D(r.p.x*.86,r.p.y*.8);
            ui.resetFigures();Stage.ResetEffects();
            InFlight=true;
            ui.suspended=false;
            ui.page=r.route.choosing?Page::Roads:r.reward&&!r.act.active?Page::Draft:Page::Play;
            if(r.campaign.halt()||r.campaign.final())SettleSolo();
            Log(FString::Printf(TEXT("PLAY seed=%u pilot=%d tick=%d wave=%d"),r.seed,r.pilot,r.tick,r.wave));
            break;
        case Action::Suspend:
            if(Save())
            {
                ui.page=Page::Home; ui.suspended=true; InFlight=false;ui.lobby.stop=0;ui.readingBuild=false;
                Notice(TEXT("Partie sauvegardée"));
            }
            break;
        case Action::Abandon:
            if(d.Active)
            {
                Music.Fire(19);
                // A lethal first step after loading can precede the first HUD draw.
                ui.goalsBefore=d.Profile.goals;ui.pilotsBefore=d.Profile.pilots;
                flight::finish(d.Profile,r);
                d.Active=0; ui.suspended=false; InFlight=false;
                ui.page=Page::Dead;
                Log(FString::Printf(TEXT("END seed=%u wave=%d kills=%d casts=%d duration=%d damage=%.1f incoming=%.1f cause=%d runs=%d"),r.seed,r.wave,r.kills,r.casts,r.seconds,r.dealt,r.incoming,r.lastHit,d.Profile.runs));
                Save();
            }
            break;
        case Action::Road:
            if(r.route.choosing){
                flight::takeRoad(r,ui.index);ui.page=Page::Play;
                Grant(r,0,d.soloGranted);acc=0;Save();
            }
            break;
        case Action::Choose:
            ui.previewCard=-1;
            if(ui.index>=3)flight::redraw(r,ui.index-3);
            else{flight::choose(r,ui.index);ui.soloDeadline=0;}
            ui.page=r.route.choosing?Page::Roads:r.reward&&!r.act.active?Page::Draft:Page::Play;
            ui.pickOpen=false;dash=cast=skill=false; acc=0;
            if(r.campaign.halt()||r.campaign.final())SettleSolo();
            else Save();
            break;
        case Action::Settings:
            d.networkPrefs=ui.networkPrefs;
            if(!(d.networkPrefs&4))ui.lobby.resume=false;
            applyOnTick=persistOnTick=true;
            break;
        case Action::Quit:
            Save();
            FPlatformMisc::RequestExit(false);
            break;
        default: break;
        }
    }
    void Key(FKey key)
    {
        ui.padHints=key.IsGamepadKey();
        if(ui.farewell()){
            if(key==EKeys::Escape||key==EKeys::Enter||key==EKeys::Gamepad_FaceButton_Bottom||
               key==EKeys::Gamepad_FaceButton_Right||key==EKeys::LeftMouseButton)ui.lastStandAt=-10.f;
            ui.key=FKey();return;
        }
        if(ui.readingBuild){ui.key=key;return;}
        if(!ui.typingFilter&&Current().campaign.chapter&&(ui.atHalt()||ui.page==Page::Pause||ui.page==Page::Dead||
             ui.page==Page::Results||ui.page==Page::Play)&&!Current().reward&&!ui.lobby.help){
            bool bound=false;
            if(ui.page==Page::Play)for(int i=0;i<sail::BindCount;++i)bound|=d.Options.key(i)==key;
            const auto pad=ui.page==Page::Play?EKeys::Gamepad_RightThumbstick:ui.page==Page::Armory&&ui.vaultTab==1?EKeys::Gamepad_Special_Right:EKeys::Gamepad_Special_Left;
            if((!bound&&key==EKeys::J)||key==pad||key==EKeys::F4){
                ui.readingBuild=true;ui.buildLine=ui.buildOffset=0;ui.buildAct=0;
                ui.buildReturnFocus=ui.focus;ui.key=FKey();dash=cast=skill=false;return;
            }
        }
        if(ui.page==Page::Play&&!ui.lobby.help&&ui.tips.current>=0){
            bool bound=false;
            for(int i=0;i<sail::BindCount;++i)if(d.Options.key(i)==EKeys::F2)bound=true;
            if((key==EKeys::F2&&!bound)||(key==EKeys::LeftMouseButton&&ui.tips.over)){
                ui.dismissTip=true;ui.key=FKey();return;
            }
        }
        if(ui.page==Page::Play&&!ui.lobby.help&&!ui.actChart&&!ui.pickHover&&
           (key==EKeys::MouseScrollUp||key==EKeys::MouseScrollDown)){
            ui.magnification=FMath::Clamp(ui.magnification+(key==EKeys::MouseScrollDown?.08f:-.08f),.72f,1.24f);
            return;
        }
        if(ui.page==Page::Play&&!ui.lobby.help&&Current().act.active){
            if(key==EKeys::Gamepad_Special_Left&&!ui.pickOpen)key=EKeys::F1;
            if(key==EKeys::Gamepad_FaceButton_Right&&(ui.termsOpen||ui.actChart||ui.trialPanel))key=EKeys::Escape;
            if(key==EKeys::Gamepad_Special_Right&&!ui.pickOpen)key=Net.wire?EKeys::Escape:EKeys::Tab;
        }
        if(ui.page==Page::Play&&ui.lootFocus&&key==EKeys::Escape&&!ui.termsOpen&&!ui.actChart&&!ui.trialPanel){
            ui.lootFocus=0;ui.key=FKey();return;
        }
        if(ui.page==Page::Play&&ui.pickHover&&key==EKeys::LeftMouseButton){ui.key=key;return;}
        if(ui.page==Page::Play&&key==EKeys::Escape&&(ui.termsOpen||ui.actChart||ui.trialPanel)){
            ui.termsOpen=ui.actChart=ui.trialPanel=false;ui.key=FKey();return;
        }
        if(ui.journalOpen&&ui.page==Page::Roads&&key==EKeys::Escape){ui.key=key;return;}
        if(ui.page==Page::Play&&Current().act.active&&Current().reward&&!ui.lobby.help){
            if(key==EKeys::Escape&&ui.pickOpen){
                ui.pickOpen=false;ui.key=FKey();return;
            }
            if((ui.pickOpen&&!ui.termsOpen&&!ui.actChart&&!ui.trialPanel)||
                (ui.pickHover&&key==EKeys::LeftMouseButton)){ui.key=key;return;}
        }
        if(Net.wire&&ui.lobby.playing&&key==EKeys::Escape){
            // Settings, rebinding and co-op options own Esc. Closing a nested
            // screen can never become the second half of a leave request.
            ui.lobby.confirm=0;
            if(ui.lobby.help&&(ui.page!=Page::Play||ui.inspectPowers||ui.partyGuide)){
                ui.key=key;return;
            }
            if(ui.page==Page::Play){
                ui.lobby.help=!ui.lobby.help;
                ui.lobby.confirm=ui.noticeUntil=0;
                ui.key=FKey();ui.focus=0;dash=cast=skill=false;
            }
            else if(ui.page==Page::Draft&&Current().act.active){
                if(ui.lobby.chosen>=0)Net.Choose(-1,false);
                ui.key=FKey();
            }
            else ui.key=key;
            return;
        }
        if(ui.lobby.help){ui.key=key;return;}
        if(ui.page==Page::Play)
        {
            if(!Net.wire && key==EKeys::Tab && !(r.act.active&&r.reward)){
                bool bound=false;
                for(int i=0;i<sail::BindCount;++i)bound|=d.Options.key(i)==key;
                if(!bound){ui.back=Page::Play;ui.page=Page::Sheet;ui.panel=0;ui.key=FKey();return;}
            }
            dash|=key==d.Options.key(sail::Dash);
            cast|=key==d.Options.key(sail::Power);
            skill|=key==EKeys::LeftShift||key==EKeys::RightShift;
            if(Net.wire&&(d.networkPrefs&2)&&key==EKeys::MiddleMouseButton&&ui.hasCursor){
                ui.lobby.marker=ui.cursorWorld;++ui.lobby.pingId;
            }
        }
        ui.key=key;
    }
    flight::Input Sample()
    {
        auto held=[&](int i){return float(Controller->IsInputKeyDown(d.Options.key(i)));};
        flight::Input in;
        in.revive=Controller->IsInputKeyDown(EKeys::E);
        in.move={held(sail::Up)-held(sail::Down),held(sail::Right)-held(sail::Left)};
        FVector origin,dir;
        if(ui.combatCursor() && Controller->DeprojectScreenPositionToWorld(ui.mouse.X,ui.mouse.Y,origin,dir) && dir.Z<-.05)
        {
            const FVector hit=(origin-dir*(origin.Z/dir.Z))*.01;
            in.target={float(hit.X),float(hit.Y)};
            in.hasTarget=true;
            if(ui.aiming)
            {
                in.aim={in.target.x-Current().p.x,in.target.y-Current().p.y};
                in.manual=true;
            }
        }
        if(PowerTest){in.target={6,0};in.hasTarget=true;}
        ui.cursorWorld=in.target;
        ui.hasCursor=in.hasTarget;
        return in;
    }
    void Sim(float dt)
    {
        if(!QA && (!FSlateApplication::Get().IsActive() || ui.key==EKeys::Escape)) return;
        if(hold>0 && !Marathon){ hold-=dt;return; }
        acc+=dt;
        flight::Input in=Sample();
        for(;acc>=flight::Dt;acc-=flight::Dt)
        {
            in.cast=cast;in.dash=dash;in.skill=skill;
            cast=dash=skill=false;
            if(QA && !peerTest && !Gallery && !Benchmark && !KeyTest && !PowerTest && !WaveTest && !SilenceTest && !CursorTest && !LegendTest) in=travel.enabled?journeytest::walk(r,0,nullptr,travel.scope):flight::autopilot(r);
            if(proof.active)ProofControls(in);
            if(QA&&!peerTest&&frame>=573&&FParse::Param(FCommandLine::Get(),TEXT("ActTour"))){
                in={};in.skill=frame>=575&&!inspectOffers;
            }
            if(QA&&FParse::Param(FCommandLine::Get(),TEXT("AmberStudy"))){
                in={};in.cast=frame==213;in.skill=frame==231;
            }
            if(actReel){
                const int step=frame-25;
                in={};
                if(FParse::Param(FCommandLine::Get(),TEXT("CrossingTour"))){
                    if(step%180<110)in.move={1,0};
                }else if(Stage.closeup){StudyFeet(step);acc=0;return;}
                else if(views){
                    if(step<85)in.move={0,.62f};
                    else if(step>=120&&step<188)in.move={0,1};
                    else if(step>=240&&step<327)in.move={.6f,0};
                    else if(step>=360&&step<412)in.move={0,-.6f};
                }
                else if(step<163)in.move={1,0};
                else if(step<255)in.move={0,1};
                else if(step<347)in.move={-1,0};
                else if(step<443)in.move={0,-1};
                else in.move={1,0};
            }
            bool arrival=r.waveTime==0 || r.rest>0;
            if(Marathon) r.hp=r.maxHp;
            const bool wasSilent=r.event==flight::SilenceEvent;
            const bool hadWon=r.act.won();
            const int priorCasts6=r.casts;
            const float priorLock6=r.modLock;
            flight::step(r,in);
            Music.Listen(r);
            if(travel.enabled&&(r.casts!=priorCasts6||r.modLock>priorLock6))JourneyBattle(priorCasts6,priorLock6);
            if(proof.active)ProofStep();
            if(r.act.active||!QA||peerTest)Grant(r,0,d.soloGranted);
            if(r.campaign.halt()||r.campaign.final()){SettleSolo();break;}
            if(!hadWon&&r.campaign.chapter&&r.act.won())Save();
            if(r.route.ending){
                flight::recordVictory(d.collection,r);ui.collection=d.collection;
                flight::finish(d.Profile,r);d.Active=0;InFlight=false;ui.suspended=false;
                if(r.act.won()){ui.victoryAt=ui.time;Music.Fire(49);}
                ui.page=Page::Results;Save();break;
            }
            if(r.route.choosing){ui.page=Page::Roads;Save();break;}
            if(wasSilent && r.event!=flight::SilenceEvent && !r.dead) ui.silenceLifted=1.35f;
            if(arrival && r.rest<=0 && (r.wave%5==0 || r.wave%3==0)) Music.Fire(29,r.wave%5==0?.88f:1.17f);
            Stage.BeginEffects(ui,r);
            for(int i=0;i<r.nFx;++i)
            {
                const auto& fx=r.fx[i];
                ui.contact(fx);Stage.Burst(fx);
                if(fx.kind==flight::PowerCast)
                {
                    Music.Effect(fx,r);
                    ui.call=UTF8_TO_TCHAR(flight::Powers[r.pilot].name);
                    ui.callTime=.85f;
                    hold=.023f;
                    continue;
                }
                if(fx.kind==flight::Level&&r.act.active)continue;
                if((fx.kind==flight::Secret && fx.value==15) || fx.kind==flight::Major || (fx.kind==flight::Spark && fx.value==4&&!r.vault.room))
                {
                    ui.call=fx.kind==flight::Secret?TEXT("Secret découvert   •   + 15"):fx.kind==flight::Major?TEXT("Gardien vaincu"):TEXT("Autel activé");
                    ui.callTime=1.32f;
                }
                Music.Effect(fx,r);
                if(fx.kind==flight::Major) hold=.065f;
            }
            if(flight::timedHand(r)&&flight::guardianShot(r)<0){acc=0;break;}
            if(r.dead){ Handle(Action::Abandon);break; }
            if(r.reward&&!r.act.active){ui.page=Page::Draft;break;}
        }
        checkpoint+=dt;
        if(checkpoint>25) Save();
    }
    void Shot(const TCHAR* name)
    {
        auto file=FPaths::ConvertRelativePathToFull(Book.Folder/(FString(name)+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(file,false,false);
        Log(FString::Printf(TEXT("CAPTURE %s page=%d frame=%d tick=%d enemies=%d"),name,int(ui.page),frame,Current().tick,Current().nEnemies));
    }
    #include "Trial.inl"
    #include "Party.inl"
    #include "PartyTest.inl"
    #include "ActTrial.inl"
    #include "CampaignTrial.inl"
    #include "JourneyTrial.inl"
    #include "InputProof.inl"
    #include "MotionLab.inl"
    #include "ChapterReview.inl"
    #include "AmberStudy.inl"
    void Tick(float delta)
    {
        ++frame;
        if(ui.accessDirty){
            ui.accessDirty=false;
            if(!Book.SaveAccess(ui.access))Notice(d.Options.french?TEXT("Échec de sauvegarde des réglages d’interface"):TEXT("Could not save interface settings"));
        }
        Net.Pump();
        if(!Net.wire&&ui.lobby.lootOrder){
            const uint32 order=ui.lobby.lootOrder;
            ui.lobby.lootOrder=0;
            if(InFlight&&ui.page==Page::Play)flight::moveLoot(r,r.act,order);
        }
        // F8 belongs to the interface. A level can stop Sim for 45 s, and
        // postponing these clicks would overwrite every action but the last.
        if(!Net.wire&&ui.lobby.tuneAction){
            const int action=int(ui.lobby.tuneAction);
            ui.lobby.tuneAction=0;
            if(InFlight&&ui.page==Page::Play&&!r.dead&&flight::adjustTrial(r,0,action))
                sail::LogTrial(r,FPaths::ProjectSavedDir()/(QA?TEXT("BancEssai/Solo"):TEXT("Solo")));
        }
        if(applyOnTick)
        {
            applyOnTick=false;
            ApplySettings();
            if(persistOnTick){
                persistOnTick=false;Save();
                if(!FFileHelper::SaveStringToFile(FString::FromInt(ui.quality),*(Book.Folder/TEXT("Graphics.txt"))))
                    Notice(TEXT("Erreur d’écriture des réglages"));
            }
        }
        UpdateOutput();
        float dt=QA && !Benchmark && !peerTest ? flight::Dt : FMath::Clamp(delta,0.f,.08f);
        if(motionStudy){ui.time+=dt;MotionFrame();return;}
        if(motionTrace)BeginMotionTrace(dt);
        if(ui.deferNotice()&&ui.noticeUntil>ui.time)ui.noticeUntil+=dt;
        ui.time+=dt;
        if(ui.page==Page::Home){
            const int active=d.singleCampaign?1:0;
            ui.savedWave[active]=d.Active?r.wave:0;
            ui.savedWave[1-active]=d.otherActive?d.other.wave:0;
            ui.savedHero[active]=d.Active?r.pilot:d.Pilot;
            ui.savedHero[1-active]=d.otherActive?d.other.pilot:d.Pilot;
        }
        const bool hadPointer=ui.combatCursor();
        ui.holdAlt=Controller->IsInputKeyDown(EKeys::LeftAlt)||Controller->IsInputKeyDown(EKeys::RightAlt);
        ui.heldMouse=!QA&&Controller->IsInputKeyDown(EKeys::LeftMouseButton);
        if(QA || !Controller->GetMousePosition(ui.mouse.X,ui.mouse.Y)) ui.mouse=FVector2D(-1,-1);
        if(review6.enabled){if(!ReviewFrame(delta))return;}
        else if(travel.enabled){JourneyTick();if(travel.complete)return;}
        else if(proof.active){if(!ProofFrame())return;}
        else if(QA&&FParse::Param(FCommandLine::Get(),TEXT("AmberStudy")))AmberStudy();
        else if(actReel)ActReel();
        else if(QA&&FParse::Param(FCommandLine::Get(),TEXT("CampaignTour")))CampaignTour();
        else if(QA&&FParse::Param(FCommandLine::Get(),TEXT("ActTour")))ActTour();
        else if(peerTest)PartyTest();
        else if(QA) Test();
        if(!Net.wire && !QA && ui.page==Page::Play && !FSlateApplication::Get().IsActive()) ui.page=Page::Pause;
        ui.aiming=ui.combatCursor() && !ui.pickHover && Controller->IsInputKeyDown(d.Options.key(sail::Aim));
        // Only the surround expands. The centre and the world ray use the same raw sample.
        if(hadPointer && ui.combatCursor() && dt>0 && d.Options.intensity>0 && !ui.access.reducedMotion)
        {
            const float scale=FMath::Min(ui.output.X/1600.f,ui.output.Y/900.f);
            const float speed=float((ui.mouse-ui.previous).Size())/(dt*scale);
            const float flare=FMath::Clamp((speed-350.f)/1100.f,0.f,1.f)*d.Options.intensity*.01f;
            ui.cursorFlare=FMath::Max(flare,ui.cursorFlare-dt*3.6f);
        }
        else ui.cursorFlare=0;
        CampInput(dt);
        if(review6.enabled){ /* ReviewFrame has already made exactly one 60 Hz step. */ }
        else if(Net.wire)PartyTick(dt);
        else if(ui.page==Page::Play&&!ui.readingBuild)
        {
            ui.callTime=FMath::Max(0.f,ui.callTime-dt);
            ui.silenceLifted=FMath::Max(0.f,ui.silenceLifted-dt);
            if(flight::timedHand(r)&&flight::guardianShot(r)<0){
                const double now=FPlatformTime::Seconds();
                if(!ui.soloDeadline)ui.soloDeadline=now+flight::PickSeconds;
                ui.soloSeconds=FMath::Clamp(FMath::CeilToInt(ui.soloDeadline-now),0,flight::PickSeconds);
                dash=cast=skill=false;acc=0;r.nFx=0;
                if(now>=ui.soloDeadline){
                    ui.index=ui.previewCard>=0?ui.previewCard:0;Handle(Action::Choose);
                    Notice(d.Options.french?TEXT("Délai écoulé • Choix automatique"):TEXT("Time up • Upgrade selected automatically"));
                }
            }else{
                ui.soloDeadline=0;ui.soloSeconds=0;
                // A personal discovery has no deadline. In solo, showing it
                // pauses the world; folding it gives control back immediately.
                if(ui.pickOpen&&r.act.active&&r.reward&&!r.dead&&flight::guardianShot(r)<0){
                    dash=cast=skill=false;acc=0;r.nFx=0;
                }else Sim(Marathon?6.f*flight::Dt:travel.fast?8.f*flight::Dt:dt);
            }
        }
        else {dash=cast=skill=false;}

        if(!Net.wire&&ui.page==Page::Play&&r.act.active&&r.reward&&!r.dead&&
            flight::guardianShot(r)<0&&int(flight::handToken(r))>ui.announcedOffer){
            ui.termsOpen=ui.actChart=ui.trialPanel=false;
            ui.announcedOffer=int(flight::handToken(r));ui.offerAt=ui.time;ui.pickOpen=true;
            ui.previewCard=-1;Music.Fire(44);
        }
        if(InFlight&&Current().act.active){
            const int completedMask=Current().act.done;
            if(ui.seenSites>=0){
                const int gained=completedMask&~ui.seenSites;
                for(int site=1;site<flight::SiteCount;++site)if(site!=4&&(gained&(1<<site))){
                    ui.completedSite=site;ui.completionAt=ui.time;Music.Fire(49);
                    break;
                }
            }
            ui.seenSites=completedMask;
        }
        int x=0,y=0;
        Controller->GetViewportSize(x,y);
        if(QA&&InFlight&&Current().act.active&&frame>40&&delta>0)ActMs.Add(1000*delta);
        if(InFlight&&ui.page==Page::Play)ui.sample(Current());
        RefreshMotionRoster();
        if(motionTrace)ObserveMotion(Current(),ui.lobby.playing&&Net.changed);
        const double renderStart=motionTiming?FPlatformTime::Seconds():0;
        Stage.Frame(ui,Current(),d.Options,Marathon?6.f*flight::Dt:dt,x>0 && y>0?float(x)/y:1.77778f,(InFlight&&!ui.atHalt())||ui.finale()||ui.farewell());
        if(motionTiming&&frame>85&&frame<505)SampleMotionStats(renderStart);
        for(const auto& cue:Stage.sounds)Music.Fire(cue.id,cue.pitch,cue.gain,cue.pan,cue.personal);
        if(InFlight&&ui.page==Page::Play&&Music.Alert<=0&&!Current().reward&&!Current().dead){
            // One quiet return cue at most. Skip dash, which can reset many
            // times per second, and let any immediate warning take priority.
            if(ui.figures.ready[1]==ui.time)Music.Fire(16,1.19f,.44f);
            else if(ui.figures.ready[2]==ui.time)Music.Fire(16,.91f,.38f);
        }
        Music.Step(Current(),ui.editingPrefs&&ui.page==Page::Options?ui.pendingPrefs.options:d.Options,InFlight,InFlight && (ui.page!=Page::Play||(!Net.wire&&(flight::timedHand(Current())||(ui.pickOpen&&Current().reward)))),dt,ui.page==Page::Results&&Current().act.won());
    }
};
ASkyMode::ASkyMode()
{
    PlayerControllerClass=ASkyHelm::StaticClass();
    HUDClass=ASkyHud::StaticClass();
    DefaultPawnClass=nullptr;
    SpectatorClass=nullptr;
}
void ASkyHelm::BeginPlay()
{
    Super::BeginPlay();
    if(!IsLocalPlayerController()) return;
    bAutoManageActiveCameraTarget=false;
    SetViewTarget(this);
    SetActorHiddenInGame(false);
    bShowMouseCursor=true;
    DefaultMouseCursor=EMouseCursor::Default;
    FInputModeGameAndUI mode;
    mode.SetHideCursorDuringCapture(false);
    mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    SetInputMode(mode);
    Sky=MakeShared<FSky>();
    Sky->Open(this);
}
void ASkyHelm::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Sky&&Sky->Net.wire)Sky->LeaveParty();
    else if(Sky && Sky->InFlight && !Sky->QA) Sky->Save();
    if(Sky){
        if(sillage::probe::active==&Sky->motionProbe)sillage::probe::active=nullptr;
        if(Sky->ui.accessDirty)Sky->Book.SaveAccess(Sky->ui.access);
        Sky->Music.Stop();
    }
    Sky.Reset();
    Super::EndPlay(Reason);
}
void ASkyHelm::PlayerTick(float dt)
{
    Super::PlayerTick(dt);
    if(Sky) Sky->Tick(dt);
}
bool ASkyHelm::InputKey(const FInputKeyEventArgs& k)
{
    bool got=Super::InputKey(k);
    if(Sky && (!Sky->QA || Sky->Simulating) && (k.Event==IE_Pressed || k.Event==IE_DoubleClick)) Sky->Key(k.Key);
    return got;
}
void ASkyHelm::CalcCamera(float dt,FMinimalViewInfo& v)
{
    if(Sky){
        Sky->Stage.View(v);
        if(Sky->motionProfile)Sky->MotionCamera(v);
    }
    else Super::CalcCamera(dt,v);
}
void ASkyHud::DrawHUD()
{
    Super::DrawHUD();
    auto* c=Cast<ASkyHelm>(PlayerOwner);
    if(!c || !c->Sky || !Canvas) return;
    auto& sky=*c->Sky;
    if(sky.motionStudy||(sky.actReel&&FParse::Param(FCommandLine::Get(),TEXT("NoPanels"))))return;
    sky.ui.mouseHeld=sky.Controller->IsInputKeyDown(EKeys::LeftMouseButton);
    sail::draw(*this,Canvas,sky.ui,sky.Current(),sky.d.Profile,sky.d.Options,sky.Title.Get(),sky.Body.Get());
    if(sky.ui.sound) sky.Music.Fire(15+sky.ui.sound);
    sky.Handle(sky.ui.action);
    c->CurrentMouseCursor=sky.ui.page==Page::Play&&!sky.ui.lobby.help&&!sky.ui.readingBuild?EMouseCursor::Crosshairs:EMouseCursor::Default;
}
