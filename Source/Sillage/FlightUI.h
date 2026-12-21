#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Flight.h"
#include "ArmoryTools.h"
#include "Readability.h"
#include "FirstSteps.h"
#include "CombatFigures.h"
#include "Haven.h"

class AHUD;
class UCanvas;
class UFont;

namespace sail
{
enum class Page : uint8
{
    Home, Pilots, Workshop, Log, Options, Keys, Credits, Guide,
    Play, Pause, Draft, Dead, Abandon, Exit, Inventory, Sheet, Tree, Beast, Company, Lobby, Browser, Roads, Armory, Results, Network, Abilities, Achievements, Halt
};

enum class Action : uint8
{
    None, Start, Resume, Suspend, Abandon, Choose, PreviewCard, Difficulty, Buy, Settings, Quit, Train, Host, Local, Join, Leave, Invite, Launch, Paste, Browse, Refresh, SelectRoom, Visibility, Equip, Road, SoloMode, NetworkPref, Rematch, ReturnHome, PlaySolo, Smith, Practice, Charm, SwitchKit, RestartRoom, Advance, ClaimReserve, Resave
};

enum Binding : uint8 { Up, Left, Down, Right, Dash, Power, Aim, BindCount };

// Stable preset indices. The last choice follows the current output.
inline const FIntPoint RenderSizes[]={{1280,720},{1920,1080},{2560,1440},{3840,2160}};
inline constexpr int NativeSize=UE_ARRAY_COUNT(RenderSizes);

struct Settings
{
    int music = 65, effects = 80, shake = 60, intensity = 100;  // percent
    int resolution = NativeSize;
    int fps = 120;          // 0=unlimited
    uint8 displayMode = 0; // Same byte as legacy windowed. 0 borderless, 1 windowed, 2 fullscreen.
    bool hints = true;
    char keys[BindCount][32] = {"W","A","S","D","SpaceBar","RightMouseButton","LeftMouseButton"};
    uint8 master = 100; // occupies the first reserved tail byte of the original Win64 layout
    uint8 french = 0; // last reserved byte, English by default
    int slider(int i) const {return i==0?master:i==1?music:i==2?effects:i==3?shake:intensity;}
    void setSlider(int i,int value)
    {
        value=FMath::Clamp(value,0,100);
        if(i==0) master=uint8(value);
        else if(i==1) music=value;
        else if(i==2) effects=value;
        else if(i==3) shake=value;
        else if(i==4) intensity=value;
    }
    FKey key(int index) const { return FKey(FName(ANSI_TO_TCHAR(keys[index]))); }
};

static_assert(sizeof(Settings)==252 && STRUCT_OFFSET(Settings,master)==250 && STRUCT_OFFSET(Settings,french)==251);

struct Avatar{
    flight::V p{},dir{},velocity{},focus{};
    int pilot=0,weapon=0,armour=0,ticks=0;
    float radius=0,dash=0,flash=0,shield=0,invuln=0,hp=0;
    uint32 shots=0,casts=0;
    float max=0;
    int cooling=0;
    flight::Loadout gear;
    flight::Technique skill;
    float blessed=0,aura=0;
    int elements=0;
    // Four explicit bytes in the former burning word (protocol 20210).
    uint8 burning=0,nextBeat=0,feast=0,longDodge=0;
    float reload=0;
    int shotTraits=0; // Projectiles only. elements describes all available fusion sources.
    static Avatar read(const flight::Run& r,uint32 fired=0,uint32 powers=0){
        return {r.p,r.dir,r.dashTime>0?flight::V{42.f*r.dashDir.x,42.f*r.dashDir.y}:r.velocity,r.power.focus,r.pilot,r.weapon,r.armour,int(r.power.ticks),
            flight::powerRadius(r),r.dashTime,r.flash,r.shield,r.invuln,r.hp,fired,powers,r.maxHp,int(r.dashCD>0),r.gear,r.skill,r.blessed,flight::auraRadius(r),flight::elements(r),uint8(r.perks[45]!=0),
            uint8(flight::weaponBeat(r)),uint8(r.pilot==5?flight::feastStrikes(r):0),uint8(r.perks[21]!=0),r.fire,
            flight::weaponTraits(r)};
    }
};
void LogTrial(const flight::Run& run,const FString& checkpoint);
struct Cabin
{
    int study=flight::RandomCrossing; // QA can force a particular layout
    FString nick,code,lastJoined;
    bool camp=false,table=false;
    int destination=-1;
    haven::Visitor walkers[4];
    flight::V campInput{};
    bool saveError=false,help=false;
    bool checkpointCampaign=false,campaign=false,resume=false,canResume=false,finished=false,again=false,saveRun=false;
    int readyAgain=0,partyMask=0,checkpointWave=0;
    int ms=0,loss=0,pingOwner=-1;
    float pingTime=0;
    uint32 pingId=0,tuneSerial=0,tuneAction=0,lootOrder=0;
    flight::V marker{};
    flight::Loadout gear;
    flight::Imprint imprint;
    flight::Preparation fitted,proposal;
    int stop=0,received=0;
    bool confirmed=false;
    flight::Training kits[flight::NPilots]{},savedKit{};
    flight::Loadout savedGear;
    flight::Imprint savedImprint;
    int charm=0,savedCharm=0;
    int savedPilot=0;
    uint32 unreadySeq=0;
    void refreshTraining(const flight::Profile& profile){
        for(int k=0;k<flight::NPilots;++k)kits[k]=flight::training(profile,k);
    }
    flight::Score scores[4]{};
    flight::Rescue rescues[4]{};
    int ballots[3]{},tier=0,challenge=0;
    uint32 rulesRevision=0;
    int newItem=-1;
    struct Row{FString host,route;int seats;int mode=-1;};
    TArray<Row> rows;
    FString listingError;
    int offset=0;
    int scans=0,ignored=0,selfRooms=0,fullRooms=0;
    bool indexVerified=false,indexLate=false,indexFallback=false;
    bool wantPublic=true,open=false,listing=false,searching=false,local=false;
    bool host=false,pending=false,playing=false,ready=false,editing=false,stale=false;
    int mask=0,seat=0,pilot=0;
    uint32 round=0;
    int participants=0,answered=0,chosen=-1,automatic=0,secondsLeft=0;
    float confirm=0;
    struct Member{
        FString name;
        int pilot=0;
        bool ready=false;
        Avatar pose;
    };
    Member party[4];
};
struct Preferences {
    Settings options;
    Readability access;
    int quality=2;
    uint32 network=4;
    bool same(const Preferences& other)const{
        return FMemory::Memcmp(&options,&other.options,sizeof(Settings))==0&&
            FMemory::Memcmp(&access,&other.access,sizeof(Readability))==0&&quality==other.quality&&network==other.network;
    }
};
struct UI
{
    Preferences pendingPrefs,originalPrefs;
    bool editingPrefs=false,discardPrefs=false,resetPrefs=false,commitPrefs=false;
    int category=0,settingMenu=-1,dragSlider=-1;
    float appliedAt=-10;
    bool mouseHeld=false,heroMenu=false;
    int roomFilter=1,roomEdit=0,roomRestart=-1;
    FString hostFilter,editName,stagedInvite;
    int roomHero=0;
    bool retryRoom=false;
    Cabin lobby;
    flight::FigureStream figures;
    flight::VitalHistory chronicle;
    float observedDamage[flight::ShieldGain]{};
    int observedPairs[3]{};
    float orbPairAt=-10;
    void resetFigures(){
        watchedCourt=0;lastStandAt=-10;
        orbPairAt=-10;tips.startRun();figures={};chronicle={};lastSample=-1;nextHit=0;
        for(auto& total:observedDamage)total=0;
        for(auto& total:observedPairs)total=0;
    }
    int nextHit=0;
    static constexpr float VictoryDuration=2.65f;
    float victoryAt=-10,lastStandAt=-10;
    int watchedCourt=0;
    static constexpr float LastStandDuration=1.42f;
    bool farewell()const{return page==Page::Halt&&time-lastStandAt<LastStandDuration&&!deliveryFailed;}
    bool finale()const{return page==Page::Results&&time-victoryAt<VictoryDuration;}
    struct Reading{int tick=-1;float amount=0;};
    Reading readings[17]{};
    int lastSample=-1;
    float dps=0;
    void sample(const flight::Run& run){
        const int tick=run.seconds*60+run.tick;
        const float amount=lobby.playing?lobby.scores[lobby.seat].damage:run.dealt;
        if(lastSample<0||tick<lastSample||amount<readings[(lastSample/15)%17].amount){
            for(auto& value:readings)value={};
            if(lastSample>=0)resetFigures();
            dps=0;lastSample=-1;
        }
        figures.refresh(run,time);
        if(lastSample>=0&&tick/15==lastSample/15)return;
        lastSample=tick;
        readings[(tick/15)%17]={tick,amount};
        Reading oldest={tick,amount};
        for(const auto& value:readings)if(value.tick>=0&&value.tick>=tick-240&&value.tick<oldest.tick)oldest=value;
        dps=(amount-oldest.amount)*60.f/FMath::Max(60,tick-oldest.tick);
    }
    void contact(const flight::Fx& fx){
        if(int(fx.owner)==(lobby.playing?lobby.seat:0)){
            if(flight::impactNumber(fx)&&flight::validNumber(fx)){
                observedDamage[fx.family]+=fx.value;
                if(fx.attack==flight::OrbPairContact)orbPairAt=time;
            }
            if(fx.kind>=flight::SteamBurst&&fx.kind<=flight::SoulFire)++observedPairs[fx.kind-flight::SteamBurst];
        }
        if(figures.push(fx,time,lobby.playing?lobby.seat:0,access,chronicle))++nextHit;
    }
    Readability access;
    bool accessDirty=false,accessOpen=false;
    int accessTab=0;
    float captionAfter[4]{};
    int quality=2;
    uint32 networkPrefs=0;
    flight::Collection collection;
    int tier=0,challenge=0,previewCard=-1,records[2][4]{};
    bool showDifficulty=false, pickOpen=false;
    int announcedOffer=0;
    int seenSites=-1,completedSite=-1;
    int newFinds=0;
    int reserveCount=0,heldFinds=0,heldMask=0;
    uint32 receivedSerial[flight::SiteCount]{};
    bool deliveryFailed=false,readingBuild=false;
    int buildAct=0,buildLine=0,buildOffset=0,haltFocus=0;
    int buildReturnFocus=0;
    bool haltEditor()const{return back==Page::Halt&&(page==Page::Armory||page==Page::Tree);}
    bool atHalt()const{return page==Page::Halt||haltEditor();}
    bool showHistory=false;
    FirstSteps tips;
    bool dismissTip=false;
    float completionAt=-10;
    bool pickHover=false;
    int soloSeconds=0;
    double soloDeadline=0;
    float magnification=1.f;
    float offerAt=-10.f;
    int savedFocus=0;
    Action vigil=Action::None;
    bool journalOpen=false;
    bool deferNotice()const{return ((page==Page::Play&&pickOpen)||page==Page::Draft||page==Page::Roads||page==Page::Results)&&lobby.confirm<=time;}
    bool campaign=false;
    int savedWave[2]{},savedHero[2]{};
    int trophies=0,charm=0;
    flight::TalentBuilds builds;
    flight::DismantleList batch;
    bool batching=false;
    int overwriteBuild=-1,buildKey=-1;
    float overwriteUntil=0;
    bool heroSeals=false;
    int sealFocus=0;
    int studyBook=0,studyLane=-1,studyPressed=-1;
    float studyX=0;
    bool studying=false;
    bool heldMouse=false,dragMoved=false;
    int shelfPage=0,dragCell=-1,moveFrom=-1,moveTo=-1,shopPos=0,previousCell=-1;
    float grabX=0,grabY=0,clickedAt=-1;
    uint32 stockHour=0;
    int selectedItem=0,vaultTab=0,salvage=-1;
    int outfitHero=0,smithOp=0,smithLine=-1,smithChoice=0,filterTier=-1,rarityCursor=0,heldCell=-1,inspectLine=-1;
    int pendingShop=-1,offerPrice=0,askedPage=0;
    uint32 quotedSerial=0,quotedRevision=0;
    bool movingItems=false,gearDetails=false,holdAlt=false,stillHero=false,typingFilter=false;
    FString itemFilter;
    float resultUntil=0,spokenAt=0;
    int atelierEntry=0,lastSmithAction=-1;
    bool quietKeepers=false,rarityMenu=false;
    struct Receipt {int action=0,op=0,delta=0,balance=0,model=-1;uint32 copySerial=0;bool sameValues=false;};
    Receipt receipts[7]{};
    int receiptCount=0,atelierSheet=0;
    int trader=0;FString lastLine;
    flight::Arsenal priorRack;
    bool canUndoRack=false;
    uint32 undoRevision=0;
    float confirmUntil=0;
    bool market=false;
    int demoMode=0;
    TSharedPtr<flight::Run> practice;
    bool inCamp()const{return lobby.camp&&!lobby.pending&&!lobby.playing&&!inspectPowers&&(page==Page::Company||page==Page::Lobby);}
    Page helpReturn=Page::Pilots;
    FIntPoint output{0,0};
    Page page = Page::Home;
    float time = 0;
    FVector2D mouse = FVector2D::ZeroVector; // canvas px
    float cursorFlare = 0;
    bool combatCursor() const
    {
        return !readingBuild && page==Page::Play && !lobby.help && mouse.X>=0 && mouse.Y>=0 && mouse.X<output.X && mouse.Y<output.Y;
    }
    int pilot = 0;
    bool suspended = false;
    bool padHints=false;         // follow the last key, including while it is released
    FKey key;                    // one newly pressed key, including mouse, per frame
    Action action = Action::None; // set by draw, caller handles immediately
    int index = 0;               // Buy or Choose index
    uint32 seed = 0;             // Start with 0 for random
    bool aiming=false;
    float callTime=0;
    uint32 eventSeed=0,boneUses=0;
    int eventWave=0,lastEvent=-1,endedEvent=-1,eventStartCount=0;
    int glossaryMask=0,lookupCard=-1,lookupRune=0;
    int actFind=0,actSeen=0,lootFocus=0;
    float lootUntil=0;
    uint32 actSeed=0;
    float actFindUntil=0;
    int inspectChoice=-1;
    bool actChart=false,trialPanel=false,termsOpen=false;
    int fieldTerm=1;
    int hoverSkill=-1,boneCount=0,boneBefore=0;
    float eventUntil=0,hoverSince=0,boneTime=0;
    float silenceLifted=0; // transient feedback, never advances in menus
    FString call;
    flight::V cursorWorld{};
    bool hasCursor=false;
    int sound = 0;               // 0 none, 1 focus, 2 accept, 3 deny
    FString notice;              // optional transient status
    float noticeUntil = 0;       // in UI.time
    Page last = Page::Play, back = Page::Home;
    uint32 goalsBefore = 0, pilotsBefore = 1;
    int closingShards = 0;
    float entered = 0;
    int focus = 0, section = 0, binding = -1;
    TSharedPtr<flight::Run> preview;
    TSharedPtr<flight::Run> cardPreview;
    int panel=0, beast=0;
    bool powerNumbers=false,showArts=false,inspectPowers=false,partyGuide=false,inspectStats=false,statDetails=false;
    flight::Practice testPaths[2]{};
    flight::SchoolSample samples[2]{};
    int comparing=-1;
    int treeHero=0,guideHero=0,guideSection=0,guideWrap=0;
    int artPage=0,guideRank=0,vaultPage=0,vaultCell=0;
    // The viewed class can differ from the last solo pick or equipped kit.
    // Keep UI previews local. Never change the active fighter to browse.
    int menuPilot()const{
        const int party=lobby.resume?lobby.savedPilot:lobby.pilot;
        const bool fromRoom=(back==Page::Lobby||back==Page::Company)&&
            (page==Page::Workshop||page==Page::Options||page==Page::Keys);
        const int hero=page==Page::Armory?outfitHero:page==Page::Tree?treeHero:
            (page==Page::Guide||(page==Page::Log&&section==3))?guideHero:page==Page::Abilities?focus:
            (page==Page::Company||page==Page::Lobby||fromRoom)?party:pilot;
        return FMath::Clamp(hero,0,flight::NPilots-1);
    }
    // Filled only by the isolated ActTour inspection, outside the save.
    bool measureSchools=false;
    TArray<FString> measuredSchools;
    bool measureTraits=false,inspectByKey=false;
    int visibleTrait=-1;
    TArray<FString> measuredTraits;
    bool measureRecords=false;
    TArray<FString> measuredRecords;
    bool measureOffers=false;
    TArray<FString> measuredOffers,measuredTerms,measuredLines;
    int guideLines=0; // Longest wrapped description in the current guide.
    Page returnTo=Page::Pause;
    FVector2D previous = FVector2D(-1000,-1000);
};

bool translationReady();
void draw(AHUD& hud, UCanvas* canvas, UI& ui, flight::Run& run,
          flight::Profile& profile, Settings& options, UFont* title, UFont* body);
}
