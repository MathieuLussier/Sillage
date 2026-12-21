#pragma once
#include "Flight.h"
#include <vector>
#include <type_traits>
namespace flight {
// Only the local ledger owns this log. Delivery and inventory share a single
// checksum/rename boundary. Never put the account or reserve in a snapshot.
struct Delivery {
    struct Item { Arsenal::Copy copy; RelicCopy stamp; uint32_t held=0; };
    CampaignId id;
    uint32_t chapter=0,seat=0;
    int coins=0,kills=0;
    uint32_t edits=0;
    Preparation plan;
    Item finds[SiteCount-1]{};
    int mask()const{
        int m=0;
        for(int j=1;j<SiteCount;++j)if(finds[j-1].copy.piece)m|=1<<j;
        return m;
    }
};
static_assert(std::is_trivially_copyable_v<Delivery>);
struct Deliveries {
    std::vector<Delivery> receipts;
    const Delivery* find(CampaignId id,int act,int seat)const;
    Delivery* recent(CampaignId id,int act,int seat);
    int waiting()const;
    bool sound(const Arsenal& rack)const;
    int claim(Arsenal& rack);
};
// Returns the number of new copies, 0 on exact replay and -1 on mismatch.
int bankAct(const Run& hero,Collection& book,Deliveries& log,int owner);
}
