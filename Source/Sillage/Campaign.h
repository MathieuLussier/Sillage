#pragma once
// Included by Flight.h inside namespace flight. The legacy Run is a byte-exact
// prefix. Nothing below owns a pointer, a wall clock or a player's inventory.
inline constexpr int ActCount=4, ChapterVariants=3, ChapterEntries=ActCount*ChapterVariants;
inline constexpr int PublishedChapterStage=12;
constexpr int chapterStageOf(int index){return (index%3)*4+index/3+1;}
#if (defined(WITH_EDITOR) && WITH_EDITOR) || defined(SILLAGE_STUDY)
// Process-local. No field from the network, profile or command line of the
// packaged game can open unshipped chapters. This is a catalogue, never a
// command selecting an act, seed, difficulty or sign of victory.
inline int chapterStudyStage=PublishedChapterStage;
inline int chapterStage(){return chapterStudyStage;}
#else
inline constexpr int chapterStage(){return PublishedChapterStage;}
#endif
inline int playableActs(){return chapterStage()<ActCount?chapterStage():ActCount;}
inline int drawnVariants(int chapter){
    return chapter<1||chapter>ActCount||chapter>chapterStage()?1:(chapterStage()-chapter)/4+1;
}
inline bool chapterActive(int index){return index>=0&&index<ChapterEntries&&chapterStageOf(index)<=chapterStage();}
inline bool arcStoneActive(int number){
    return number>=0&&number<73&&(number<25||number>=61||chapterActive((number-25)%12));
}
struct CampaignId {
    uint32_t a=0,b=0,c=0,d=0;
    bool live()const{return a||b||c||d;}
    bool operator==(const CampaignId&)const=default;
};
struct ChoiceEntry {
    enum Kind : uint8_t { Card, Passive, Specialization, EvolutionPath, Oath };
    uint16_t level=0;
    uint8_t id=0,rank=0;
    Kind kind=Card;
    uint8_t origin=0; // high nibble: act (0 unknown); low: Discovery, 4 oath grant
    int chapter()const{return origin>>4;}
    int source()const{return origin&15;}
};
struct Preparation {
    Training skills;
    Loadout gear;
    Imprint imprint;
    uint32_t copies[Slots]{};
    uint32_t mastery=0;
};
struct Campaign {
    CampaignId id;
    uint8_t chapter=0,cleared=0,region=0,guardian=0;
    Preparation pending;
    int paidKills=0,paidCoins=0;
    int purse[ActCount]{}; // Cumulative total at each guardian, including personal drops
    int rewardAt(int act)const{
        return act>=1&&act<=cleared?purse[act-1]-(act>1?purse[act-2]:0):0;
    }
    uint32_t mastery=0;
    uint8_t budget=0,roster=0,ready=0,imported=0;
    uint32_t copies[Slots]{};
    // Frozen rolls for every cleared act. An absent seat receives the same
    // list on reconnect even if a different encounter now occupies site 6.
    Arsenal::Copy spoils[ActCount][SiteCount-1]{};
    uint8_t levels[ClassCards]{}; // art ranks earned without talent bonuses
    uint16_t size=0,revision=0;
    static constexpr int Capacity=320;
    ChoiceEntry journal[Capacity]{};
    int place()const{return chapter>=1&&chapter<=4&&region>=1&&region<=3?3*(chapter-1)+region-1:-1;}
    int ruler()const{return chapter>=1&&chapter<=4&&guardian>=1&&guardian<=3?3*(chapter-1)+guardian-1:-1;}
    bool halt()const{return chapter&&cleared==chapter&&chapter<ActCount;}
    bool final()const{return cleared==ActCount;}
    int secured(int act)const{
        int mask=0;
        if(act>=1&&act<=ActCount)for(int j=1;j<SiteCount;++j)
            if(spoils[act-1][j-1].piece)mask|=1<<j;
        return mask;
    }
};
static_assert(sizeof(Campaign)%4==0);
struct Itinerary {int region=0,guardian=0;uint32_t layout=0;};
Itinerary itinerary(uint32_t seed,int chapter,int regions=3,int guardians=3);
Preparation prepare(const Run& r);
Preparation prepare(const Profile& profile,const Arsenal& vault,int hero);
void settleAccount(Profile& owner,Run& hero);
void previewPreparation(Run& preview,const Preparation& plan);
bool admissible(const Run& hero,const Preparation& plan);
void beginCampaign(Run& r,CampaignId id,const Preparation& plan,int study=RandomCrossing);
void importCampaign(Run& r,CampaignId id,int roster,int budget);
bool leaveHalt(Run& r,const Preparation& plan,int available=playableActs());
bool campaignSound(const Run& r);
uint32_t handToken(const Run& r);
