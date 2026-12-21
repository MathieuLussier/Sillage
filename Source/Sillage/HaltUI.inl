// Same R3 inventory, same comparison, same tree. Opening the journal never
// changes page, focus, quote, previewed piece, RNG, or the host's ready flag.
const TCHAR* numeral(int chapter)const{
    static const TCHAR* chapters[]={TEXT("—"),TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV")};
    return chapters[FMath::Clamp(chapter,0,4)];
}
FString chapterText(int chapter)const{
    return FString(lang(TEXT("Act "),TEXT("Acte ")))+numeral(chapter);
}
int shardsThisAct()const{
    const int chapter6=r.campaign.chapter;
    if(chapter6<=1||chapter6>flight::ActCount)return r.coins;
    return FMath::Max(0,r.coins-r.campaign.purse[chapter6-2]);
}
const TCHAR* findDestination(int site)const{
    return (u.heldMask&(1<<site))?lang(TEXT("Reserve"),TEXT("Réserve")):lang(TEXT("Vault"),TEXT("Coffre"));
}
FString buildLabel()const{
    return shortcut(TEXT("J"),u.page==Page::Armory&&u.vaultTab==1?TEXT("Menu"):TEXT("View"),lang(TEXT("My build"),TEXT("Mon build")));
}
void openJournal(){
    u.readingBuild=true;u.buildReturnFocus=u.focus;u.buildAct=u.buildLine=u.buildOffset=0;u.sound=2;
}
void progressBar(float x,float y,float span){
    label(FString(lang(TEXT("Level "),TEXT("Niveau ")))+num(r.level),x,y,26,pearl,0,span*.38f);
    label(decimal(r.xp,2)+TEXT(" / ")+decimal(r.need,2)+TEXT(" XP"),x+span,y,23,jade,1,span*.6f);
    gauge(x,y+22,span,7,r.xp,r.need,jade);
}
void halt(){
    auto& c=u.lobby;
    const auto& route6=r.campaign;
    const auto stage6=int(route6.chapter);
    const bool partial=stage6>=flight::playableActs();
    const bool failed=u.deliveryFailed;
    const bool canEdit=!failed&&!c.confirmed;
    const bool group=c.playing;
    const auto& kit=c.proposal;
    backdrop();
    crest(102,78,34,amber);
    title(failed?lang(TEXT("Save interrupted"),TEXT("Sauvegarde interrompue")):
          FString(lang(TEXT("Rest stop   /   "),TEXT("Halte   /   ")))+chapterText(stage6),163,78,48,pearl,0,702);
    label(fr(flight::Pilots[r.pilot].name),1500,56,29,pearl,1,440);
    label(clockLabel(r.seconds)+TEXT("     ·     ")+num(r.kills)+(r.kills==1?lang(TEXT(" kill"),TEXT(" victime")):lang(TEXT(" kills"),TEXT(" victimes"))),1500,99,21,fog,1,550);
    line({82,140},{1518,140},brass,2);diamond(82,140,5,amber);diamond(1518,140,5,amber);
    tablet(84,170,648,594,opacity(ink,.93f),brass);
    progressBar(118,214,580);
    const auto status=failed?lang(TEXT("Deposit pending"),TEXT("Dépôt en attente")):
        lang(TEXT("Deposited in your vault"),TEXT("Dépôt dans votre coffre"));
    label(status,118,290,25,failed?ember:jade,0,397);
    label(FString(TEXT("+ "))+num(route6.rewardAt(stage6))+lang(TEXT(" shards"),TEXT(" éclats")),698,290,21,amber,1,172);
    int index6=0;
    const auto& rack=u.collection.rack;
    for(int site=1;site<flight::SiteCount;++site){
        const auto piece=route6.spoils[stage6-1][site-1];
        if(!piece.piece)continue;
        const auto id=u.receivedSerial[site];
        const auto tint=rarityColor(flight::grade(piece.piece));
        const float yy=336+45*index6++;
        if(index6%2)box(108,yy-21,600,42,opacity(steel,.21f));
        jewel20(piece.index,118,yy-18,36);
        label(pieceName(piece.index),170,yy,21,tint,0,255);
        label(FString(TEXT("#"))+FString::Printf(TEXT("%u"),id),436,yy,18,fog,0,94);
        bool wearing=false;
        for(auto serial:kit.copies)wearing|=serial&&serial==id;
        const bool stored=rack.locate(id)>=0;
        const bool held=(u.heldMask&(1<<site))!=0;
        label(failed?TEXT("…"):held?lang(TEXT("Reserve"),TEXT("Réserve")):
              wearing?lang(TEXT("Equipped"),TEXT("Équipé")):stored?lang(TEXT("Vault"),TEXT("Coffre")):
              lang(TEXT("Used"),TEXT("Utilisé")),696,yy,19,held?amber:wearing?jade:pearl,1,155);
    }
    label(num(index6)+(index6==1?lang(TEXT(" item   ·   "),TEXT(" pièce   ·   ")):lang(TEXT(" items   ·   "),TEXT(" pièces   ·   ")))+num(u.heldFinds)+
        lang(TEXT(" in reserve"),TEXT(" en réserve")),118,722,21,fog,0,344);
    label(FString(lang(TEXT("Balance   "),TEXT("Solde   ")))+num(p.coins),698,722,21,amber,1,210);
    tablet(760,170,756,594,opacity(ink,.93f),brass);
    title(lang(TEXT("Prepare"),TEXT("Préparation")),796,219,34,gilding,0,425);
    if(group&&!partial&&!failed){
        const int votes=FMath::CountBits(uint32(route6.ready&c.mask));
        label(FString(lang(TEXT("Ready  "),TEXT("Prêts  ")))+num(votes)+TEXT(" / ")+num(FMath::CountBits(uint32(c.mask))),1480,219,22,jade,1,240);
    }
    label(lang(TEXT("You keep your powers. Gear stays fixed during each act."),
        TEXT("Vous gardez vos pouvoirs. La tenue reste fixe pendant l’acte.")),796,268,21,fog,0,682);
    if(age==0)u.haltFocus=0;
    if(dx||dy){
        static const int horizontal[]={6,2,1,4,3,5,0},down[]={2,3,4,5,5,0,1},up[]={5,6,0,1,2,4,5};
        u.haltFocus=dx?horizontal[u.haltFocus]:dy>0?down[u.haltFocus]:up[u.haltFocus];
        if(partial&&u.haltFocus==6)u.haltFocus=dx?0:dy>0?1:5;
        if(!canEdit&&u.haltFocus>1&&u.haltFocus<6)u.haltFocus=u.focus==1?0:1;
    }
    focus(u.haltFocus);
    auto command6=[&](int i,const FString& caption,float x,float y,float w,bool enabled,Color accent){
        const bool fire=button(i,caption,x,y,w,61,enabled,accent);
        if(over(x,y,w,61)&&moved)u.haltFocus=i;
        return age>.05f&&enabled&&fire;
    };
    auto atelier=[&](int tab){u.back=Page::Halt;u.atelierEntry=tab;u.market=false;u.pilot=r.pilot;set(Page::Armory);};
    if(command6(1,buildLabel(),796,309,332,true,jade))openJournal();
    if(command6(2,lang(TEXT("Vault"),TEXT("Coffre")),1146,309,332,canEdit,amber))atelier(3);
    if(command6(3,lang(TEXT("Armory"),TEXT("Armurerie")),796,386,332,canEdit,amber))atelier(0);
    if(command6(4,lang(TEXT("Traits & talents"),TEXT("Traits et talents")),1146,386,332,canEdit,amber))openTalents(Page::Halt);
    if(command6(5,lang(TEXT("Forge   /   Item traits"),TEXT("Forge   /   Traits des pièces")),796,463,682,canEdit,amber))atelier(1);
    if(!u.cardPreview)u.cardPreview=MakeShared<flight::Run>();
    auto& after=*u.cardPreview;after=r;
    flight::previewPreparation(after,kit);
    int replaced=0;
    for(int j=0;j<flight::Slots;++j)replaced+=kit.copies[j]!=route6.copies[j]||kit.gear.pieces[j]!=r.gear.pieces[j]||
        FMemory::Memcmp(&kit.imprint.slots[j],&r.imprint.slots[j],sizeof(r.imprint.slots[j]))!=0;
    const bool skills=kit.skills.talents!=uint32(r.talents);
    label(num(replaced)+(replaced==1?lang(TEXT(" slot changed   ·   "),TEXT(" case modifiée   ·   ")):lang(TEXT(" slots changed   ·   "),TEXT(" cases modifiées   ·   ")))+
        (skills?lang(TEXT("Talents changed"),TEXT("Talents modifiés")):lang(TEXT("Same talents"),TEXT("Mêmes talents"))),
        796,572,21,skills||replaced?jade:fog,0,438);
    label(FString(lang(TEXT("Max HP  "),TEXT("PV max  ")))+decimal(r.maxHp,0)+TEXT(" → ")+decimal(after.maxHp,0),
          1480,572,21,after.maxHp<r.maxHp?ember:pearl,1,219);
    if(failed||c.saveError){
        cardParagraph(lang(TEXT("Check free disk space. Save again before leaving."),TEXT("Vérifiez l’espace disque. Sauvegardez à nouveau avant le départ.")),796,622,24,675,102,ember);
    }else if(partial){
        cardParagraph(lang(TEXT("End of this preview. Your adventure stays here until the next act is available."),
             TEXT("Fin de cette alpha. Votre aventure reste à cette halte en attendant l’acte suivant.")),796,622,24,675,102,amber);
    }else if(group){
        cardParagraph(c.confirmed?lang(TEXT("Waiting for the group. Withdraw to change your loadout."),TEXT("En attente du groupe. Retirez votre accord pour modifier la tenue.")):
          lang(TEXT("Confirm when ready. Only connected players decide when to leave."),TEXT("Confirmez votre départ. Seuls les joueurs connectés doivent être prêts.")),796,622,24,675,102,pearl);
    }else{
        cardParagraph(lang(TEXT("Confirm this loadout. Leaving grants no healing and does not reset cooldowns."),
           TEXT("Confirmez cette tenue. Le départ ne soigne pas et ne réinitialise pas les temps de recharge.")),796,622,24,675,102,pearl);
    }
    const auto leaveText=group?lang(TEXT("Leave the party"),TEXT("Quitter le groupe")):lang(TEXT("Resume later"),TEXT("Reprendre plus tard"));
    const auto departText=failed?FString(lang(TEXT("Retry save"),TEXT("Réessayer la sauvegarde"))):
        partial?FString(group?lang(TEXT("Leave the party"),TEXT("Quitter le groupe")):lang(TEXT("Save and leave"),TEXT("Sauvegarder et quitter"))):
        c.confirmed?FString(lang(TEXT("Withdraw ready"),TEXT("Retirer mon accord"))):
        FString(group?lang(TEXT("Ready for "),TEXT("Prêt pour l’")):lang(TEXT("Continue to "),TEXT("Continuer vers l’")))+
        (useEnglish?chapterText(stage6+1):FString(TEXT("acte "))+numeral(stage6+1));
    const auto quit=group?Action::Leave:Action::Suspend;
    if(partial)label(lang(TEXT("Combat paused   ·   No time limit"),TEXT("Combat suspendu   ·   Temps illimité")),92,827,22,pearl,0,509);
    if((!partial&&command6(6,leaveText,84,795,508,!failed,fog))||(!failed&&esc&&age>.12f))request(quit);
    if(command6(0,departText,777,795,739,failed||!c.saveError,amber))
        request(failed?Action::Resave:partial?quit:Action::Advance);
}
