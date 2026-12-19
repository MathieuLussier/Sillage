// A personal view of the last received events. No reconstruction from totals
// after a reconnect, no global pause, and no change to the authoritative score.
FString causeLine(const flight::VitalEvent& event)const{
    const TCHAR* causes[]={
        lang(TEXT("Contact"),TEXT("Contact")),lang(TEXT("Projectile"),TEXT("Projectile")),
        lang(TEXT("Explosion"),TEXT("Explosion")),lang(TEXT("Beam"),TEXT("Rayon")),
        lang(TEXT("Mine"),TEXT("Mine")),lang(TEXT("Drain"),TEXT("Drain")),
        lang(TEXT("Damage"),TEXT("Dégâts"))
    };
    if(event.heal>0)return lang(TEXT("Healing"),TEXT("Soin"));
    if(event.shield>0)return lang(TEXT("Shield gained"),TEXT("Bouclier reçu"));
    FString cause=causes[FMath::Clamp(event.attack,0,6)];
    if(event.foe>=0&&event.foe<flight::NTypes)cause=fr(flight::Types[event.foe])+TEXT("   •   ")+cause;
    return cause;
}
void historyPanel(){
    const auto& history=u.chronicle;
    const float origin=history.count?history.record[0].at:0;
    tablet(89,206,1421,548,opacity(ink,.97f),brass);
    const float left=118;
    label(lang(TEXT("PERSONAL LOG"),TEXT("JOURNAL PERSONNEL")),left,242,22,amber,0,385);
    label(lang(TEXT("HP"),TEXT("PV")),750,242,20,amber,.5f,110);
    label(lang(TEXT("Shield"),TEXT("Bouclier")),907,242,20,amber,.5f,158);
    if(link(1174,218,302,lang(TEXT("F   Back to results"),TEXT("F   Retour au bilan")))||esc||u.key==EKeys::F){
        u.showHistory=false;u.sound=1;return;
    }
    if(!history.count)label(lang(TEXT("No recent hits recorded"),TEXT("Aucun impact récent enregistré")),542,368,24,fog,.5f,740);
    const auto amount=[](float v){return v>0&&v<1?FString(TEXT("<1")):num(FMath::RoundToInt(v));};
    for(int row=0;row<FMath::Min(history.count,8);++row){
        const auto& e=history.record[row];
        const float y=294+row*52.f;
        const auto tint=(e.heal>0||e.shield>0)?jade:e.loss>0?ember:gilding;
        if(row%2==0)box(102,y-23,907,46,deep);
        diamond(125,y,6,tint);
        label(row?FString(TEXT("−"))+decimal(FMath::Max(0.f,origin-e.at))+TEXT(" s"):
            FString(lang(TEXT("Latest"),TEXT("Récent"))),144,y,20,fog,0,98);
        label(causeLine(e),254,y,22,pearl,0,409);
        if(e.loss>0||e.heal>0)label(FString(e.heal>0?TEXT("+"):TEXT("−"))+amount(e.heal>0?e.heal:e.loss),750,y,23,tint,.5f,125);
        if(e.shield>0||e.absorbed>0||e.broken){
            FString text=FString(e.shield>0?TEXT("+"):TEXT("−"))+amount(e.shield>0?e.shield:e.absorbed);
            if(e.broken)text+=lang(TEXT("   Broken"),TEXT("   Brisé"));
            label(text,907,y,21,e.broken?ember:jade,.5f,163);
        }
    }
    const TCHAR* family[]={
        lang(TEXT("Physical"),TEXT("Physique")),lang(TEXT("Fire"),TEXT("Feu")),
        lang(TEXT("Frost"),TEXT("Givre")),lang(TEXT("Summons"),TEXT("Invocations")),
        lang(TEXT("Wounds"),TEXT("Plaies")),lang(TEXT("Lightning"),TEXT("Foudre")),
        lang(TEXT("Blasts"),TEXT("Explosions")),lang(TEXT("Power"),TEXT("Pouvoir")),
        lang(TEXT("Fusions"),TEXT("Fusions"))};
    static_assert(UE_ARRAY_COUNT(family)==flight::ShieldGain);
    box(1022,279,1,394,steel);
    label(lang(TEXT("Top damage sources"),TEXT("Principales sources de dégâts")),1050,297,22,gilding,0,413);
    int used=0;
    for(int j=0;j<4;++j){
        int best=-1;
        for(int k=0;k<flight::ShieldGain;++k)
            if(!(used&(1<<k))&&u.observedDamage[k]>0&&(best<0||u.observedDamage[k]>u.observedDamage[best]))best=k;
        if(best<0)break;
        used|=1<<best;
        label(family[best],1050,347+j*43,21,pearl,0,230);
        label(amount(u.observedDamage[best]),1465,347+j*43,22,jade,1,163);
    }
    const TCHAR* pairs[]={lang(TEXT("Steam burst"),TEXT("Choc thermique")),lang(TEXT("Star prison"),TEXT("Prison astrale")),lang(TEXT("Soul fire"),TEXT("Feu des âmes"))};
    label(lang(TEXT("Fusions triggered"),TEXT("Fusions déclenchées")),1050,532,22,gilding,0,401);
    for(int j=0;j<3;++j){
        label(pairs[j],1050,575+38*j,21,pearl,0,296);
        label(num(u.observedPairs[j]),1465,575+38*j,22,jade,1,108);
    }
    label(lang(TEXT("Events received since joining or resuming. The results page has the official totals."),
               TEXT("Événements reçus depuis votre arrivée ou la reprise. Les totaux officiels figurent au bilan.")),119,715,20,fog,0,1340);
}
