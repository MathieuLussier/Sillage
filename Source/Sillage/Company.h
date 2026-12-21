#pragma once
#include "FlightUI.h"
#include "ContactResponse.h"

struct FWire;
struct FCompanyNet
{
    TSharedPtr<FWire> wire,retiring;
    void Pump();
    void FindSave(sail::Cabin& c,const FString& folder);
    void Refresh();
    void Visibility(bool open);
    bool Probe(int phase);
    void TrialDown();
    static bool TrialCampaign(const FString& folder);
    static bool TrialLoot(const FString& folder);
    void TrialDefeat();
    uint32 Blends()const;
    uint32 MonsterBlends()const;
    uint32 Repairs()const;

    flight::Run view;
    sillage::contact::GuestContacts contacts;
    const flight::Run& Confirmed()const;
    FGuid match;
    FString error;
    bool changed=false,ended=false;
    void Open(sail::Cabin& cabin,const FString& folder,bool host,bool local,bool french,bool test,bool browse=false);
    void Step(sail::Cabin& cabin,float dt,flight::Input input);
    void Start(sail::Cabin& cabin);
    void Choose(int slot,bool confirm=true);
    void Difficulty(sail::Cabin& c,int value);
    void Close(bool silent=false);
};
