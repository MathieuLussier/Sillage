// Presentation-only state. All durations and counters come from the local or replicated arena.
void eventPanel(float cy){
    const int id=r.event;
    if(id<0||id>=flight::NEvents)return;
    const TCHAR* tips[]={
        lang(TEXT("Arena   •   Collect the gold shrines"),TEXT("Arène   •   Rejoignez les autels dorés")),
        lang(TEXT("Marked ground   •   Leave the red circles"),TEXT("Sol ciblé   •   Sortez des cercles rouges")),
        lang(TEXT("Arena edge   •   Keep a path through the rats"),TEXT("Bord de l’arène   •   Tracez un passage entre les rats")),
        lang(TEXT("Arena   •   Dodge twice as often"),TEXT("Arène   •   Esquivez deux fois plus souvent")),
        lang(TEXT("Green pools   •   Stand inside to heal"),TEXT("Zones vertes   •   Entrez pour vous soigner")),
        lang(TEXT("Arena edge   •   Hunt the crowned elites"),TEXT("Bord de l’arène   •   Traquez les élites couronnées")),
        lang(TEXT("Red lanes   •   Step between the beams"),TEXT("Lignes rouges   •   Passez entre les rayons")),
        lang(TEXT("Arena   •   Weave between slowed shots"),TEXT("Arène   •   Traversez les tirs ralentis")),
        lang(TEXT("Violet field   •   Move away from the centre"),TEXT("Champ violet   •   Éloignez-vous du centre")),
        lang(TEXT("Arena edge   •   Keep the ghouls at range"),TEXT("Bord de l’arène   •   Gardez les goules à distance")),
        lang(TEXT("Arena   •   Use your power"),TEXT("Arène   •   Utilisez votre pouvoir")),
        lang(TEXT("Arena   •   Kills launch friendly shots"),TEXT("Arène   •   Chaque élimination libère des tirs alliés")),
        lang(TEXT("Dark circles   •   Leave before they drain HP"),TEXT("Ombres   •   Sortez avant de perdre des PV")),
        lang(TEXT("Arena edge   •   Watch for bouncing shots"),TEXT("Bord de l’arène   •   Attention aux rebonds")),
        lang(TEXT("Arena   •   Defeat enemies for double kill XP"),TEXT("Arène   •   Éliminez les ennemis pour doubler leur XP"))};
    static_assert(UE_ARRAY_COUNT(tips)==flight::NEvents);
    const float duration=r.stage==3?7.9f:flight::EventDuration;
    const bool start=duration-r.eventTime<1.45f;
    Color tone=id==0||id==3||id==4||id==7||id==11||id==14?jade:amber;
    if(r.eventTime<2)tone=ember;
    tablet(487,cy-31,626,93,opacity(ink,.95f),tone);
    fade(499,cy-27,548,44,opacity(tone,start?.18f:.08f),opacity(tone,0));
    if(start)star(519,cy-5,11,tone);else ring(519,cy-5,8,tone,4,0,2);
    FString name=fr(flight::Events[id].name);
    if(id==0)name+=TEXT("    •    ")+num(FMath::Max(0,r.shrines-u.eventStartCount))+lang(TEXT(" collected"),TEXT(" ramassés"));
    if(id==5)name+=TEXT("    •    ")+num(FMath::Max(0,r.eliteKills-u.eventStartCount))+lang(TEXT(" defeated"),TEXT(" vaincues"));
    label(name,547,cy-6,26,tone,0,400);
    label(num(FMath::CeilToInt(r.eventTime))+TEXT(" s"),1083,cy-6,25,tone,1,91);
    label(tips[id],515,cy+25,22,pearl,0,571);
    gauge(509,cy+47,580,4,r.eventTime,duration,tone);
}
void eventTransition(float cy){
    if(u.eventSeed!=r.seed||u.eventWave!=r.wave){
        u.eventSeed=r.seed;u.eventWave=r.wave;u.lastEvent=u.endedEvent=-1;
        u.boneUses=r.skill.uses;u.boneTime=0;
    }
    if(r.event!=u.lastEvent){
        u.endedEvent=u.lastEvent;u.lastEvent=r.event;
        u.eventUntil=u.time+1.65f;
        u.eventStartCount=r.event==0?r.shrines:r.eliteKills;
    }
    if(r.event==-1&&u.endedEvent>=0&&u.endedEvent<flight::NEvents&&u.time<u.eventUntil&&u.endedEvent!=flight::SilenceEvent&&!r.vault.room){
        const float yy=cy+(r.rest>0?54:0);
        tablet(565,yy-20,470,40,opacity(ink,.92f),jade);
        label(fr(flight::Events[u.endedEvent].name)+lang(TEXT("   •   Ended"),TEXT("   •   Terminé")),800,yy,21,jade,.5f,430);
    }
}
void threatCue(XY pos){
    if(r.dead||r.rest>0)return;
    float soon=1.61f;
    for(int i=0;i<r.nZones;++i){
        const auto& z=r.zones[i];
        if(z.kind!=flight::Mine&&z.kind!=flight::Blast&&z.kind!=flight::Beam)continue;
        if(z.time>=soon)continue;
        XY a(z.a.x,z.a.y),seg(z.b.x-z.a.x,z.b.y-z.a.y),at(r.p.x,r.p.y);
        if(z.kind==flight::Beam&&seg.SizeSquared()>.000001)
            a+=seg*FMath::Clamp(XY::DotProduct(at-a,seg)/seg.SizeSquared(),0.,1.);
        if((at-a).SizeSquared()<=FMath::Square(z.r+.24f))soon=z.time;
    }
    if(soon>1.6f)return;
    const float tx=FMath::Clamp(float(pos.X),110.f,1490.f);
    const float ty=FMath::Clamp(float(pos.Y)+45.f,185.f,742.f);
    tablet(tx-88,ty-16,176,33,hex(0x381525),ember);
    label(FString(lang(TEXT("Move   "),TEXT("Bougez   ")))+decimal(FMath::Max(.1f,soon))+TEXT(" s"),tx,ty,21,pearl,.5f,151);
}
void skillHints(float x,float b){
    const auto& a=r;
    int slot=over(x-10,b-75,202,85)?0:over(x+192,b-75,208,85)?1:over(x+400,b-75,232,85)?2:-1;
    if(slot!=u.hoverSkill){u.hoverSkill=slot;u.hoverSince=u.time;}
    if(slot<0||u.time-u.hoverSince<.38f||u.aiming||r.dead)return;
    const auto info=explain(a,flight::powerStats(a));
    const auto& lesson=slot==2?info.shift:info.primary;
    const int bits=slot?terms(lesson.effect):Roll;
    const float xx=x+(slot==0?-10:slot==1?192:400);
    const float w=slot==0?202:slot==1?208:232;
    const FString name=slot==0?FString(lang(TEXT("Dodge"),TEXT("Esquive"))):fr(slot==1?flight::Powers[a.pilot].name:flight::Skills[a.pilot].name);
    inspectArea(xx,b-75,w,85,name,bits,slot?lesson.effect:bind(Dash));
    tipX=1100;tipY=b-324;
}
void ossuaryPanel(float x,float b){
    const auto rule=flight::legion(r);
    int count=0;float life=13;
    for(const auto& pet:r.skill.minions)if(pet.life>0){++count;life=FMath::Min(life,pet.life);}
    if(u.boneUses!=r.skill.uses){
        u.boneUses=r.skill.uses;u.boneTime=u.time+1.35f;u.boneBefore=u.boneCount;
    }
    u.boneCount=count;
    const bool recent=u.time<u.boneTime,ready=r.skill.cooldown<=0;
    const Color tone=recent?gilding:count&&life<=2?ember:count?jade:fog;
    FString info;
    if(recent){
        if(u.boneBefore>0)info=FString(rule.keep?lang(TEXT("Kept   "),TEXT("Conservés   ")):lang(TEXT("Sacrificed   "),TEXT("Sacrifiés   ")))+num(u.boneBefore);
        else info=lang(TEXT("Solo pulse"),TEXT("Onde solo"));
    }else{
        info=num(count)+TEXT(" / ")+num(rule.size);
        if(count)info+=TEXT("   •   ")+decimal(life)+TEXT(" s");
        else info+=lang(TEXT("   •   Pulse"),TEXT("   •   Onde"));
    }
    tablet(x+406,b-117,225,40,opacity(ink,.96f),tone);
    runeIcon(LegionSign,x+432,b-97,1.16f);
    label(info,x+530,b-97,21,tone,.5f,162);
    if(over(x+406,b-117,225,40)){
        FString note=measure(count?rule.blast:rule.empty)+lang(TEXT(" base damage per blast   •   "),TEXT(" dégâts de base par onde   •   "))+measure(rule.radius)+TEXT(" m");
        if(count)note+=rule.keep?lang(TEXT(". Keep your skeletons."),TEXT(". Vos squelettes survivent.")):
            FString(lang(TEXT(". Heal up to "),TEXT(". Soin maximal de ")))+measure(count*rule.hp)+lang(TEXT(" HP."),TEXT(" PV."));
        inspectArea(x+406,b-117,225,40,fr(flight::Skills[8].name),LegionSign,note);
        tipX=1100;tipY=b-320;
    }
    if(ready&&count&&life<2&&!recent){
        label(shiftKey()+lang(TEXT("   •   Detonate"),TEXT("   •   Détonation")),x+517,b-139,20,amber,.5f,214);
    }
}
