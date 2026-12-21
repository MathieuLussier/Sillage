void fieldTools(){
    if(!r.act.active||r.dead||flight::guardianShot(r)>=0)return;
    auto& c=u.lobby;
    auto& trial=r.survey;
    bool shortcut=true;
    for(int j=0;j<BindCount;++j)if(s.key(j)==u.key)shortcut=false;
    if(shortcut&&u.key==EKeys::F8){u.trialPanel=!u.trialPanel;u.termsOpen=u.actChart=false;u.sound=1;}
    if(shortcut&&u.key==EKeys::F1){u.termsOpen=!u.termsOpen;u.trialPanel=u.actChart=false;u.sound=1;}
    if(u.termsOpen){
        if(over(242,133,1116,642))u.pickHover=true;
        tablet(242,133,1116,642,opacity(ink,.986f),brass);
        label(lang(TEXT("Combat glossary"),TEXT("Lexique de combat")),278,172,30,gilding);
        label(lang(TEXT("F1    Close"),TEXT("F1    Fermer")),1322,172,22,jade,1,170);
        if(hit(1146,143,192,56)){u.termsOpen=false;return;}
        // Passives describe the two personal slots, not a new status bit.
        // Leave the existing rune grid and its tooltip identifiers intact.
        constexpr int rows=(RuneCount+1)/2,entries=RuneCount+1;
        int selection=RuneCount;
        for(int i=0;i<RuneCount;++i)if(u.fieldTerm==(1<<i))selection=i;
        const int step=u.key==EKeys::Down||u.key==EKeys::Gamepad_DPad_Down?1:
            u.key==EKeys::Up||u.key==EKeys::Gamepad_DPad_Up?-1:
            u.key==EKeys::Right||u.key==EKeys::Gamepad_DPad_Right?rows:
            u.key==EKeys::Left||u.key==EKeys::Gamepad_DPad_Left?-rows:0;
        if(step){
            selection=(selection+step+entries)%entries;
            u.fieldTerm=selection==RuneCount?0:1<<selection;
        }
        if((moved||click)&&!step&&over(267,733,497,35))u.fieldTerm=0;
        for(int t=1,j=0;t<=LastRune;t*=2,++j){
            const float top=214+(j%rows)*37,left=267+(j/rows)*252;
            if((moved||click)&&!step&&over(left,top,245,36))u.fieldTerm=t;
            if(u.fieldTerm==t)tablet(left,top,245,36,azure,brass);
            runeIcon(t,left+22,top+18,.76f);
            label(runeName(t),left+46,top+18,21,t==u.fieldTerm?pearl:fog,0,188);
        }
        if(!u.fieldTerm)tablet(267,733,497,35,azure,brass);
        for(int i=0;i<2;++i)ring(286+22*i,750,9,r.resonance.passives[i]?jade:steel,6,PI/6,1.7f);
        label(lang(TEXT("Passives"),TEXT("Passifs")),333,750,21,u.fieldTerm?fog:pearl,0,410);
        const int term=u.fieldTerm;
        box(786,214,1,508,steel);
        if(!term){
            label(lang(TEXT("Passives"),TEXT("Passifs")),828,244,31,jade,0,463);
            cardParagraph(lang(TEXT("Choose one at level 3 and another at level 7. Both work automatically until the run ends. They have no ranks."),
                TEXT("Choisissez un passif au niveau 3 et un autre au niveau 7. Les deux agissent automatiquement jusqu’à la fin de la partie. Ils n’ont pas de rang.")),
                828,278,22,463,135,pearl,0,false);
            for(int i=0;i<2;++i){
                const int id=r.resonance.passives[i];
                const float y=432.f+132*i;
                box(828,y-19,462,1,steel);
                ring(844,y+4,13,id?jade:steel,6,PI/6,1.7f);
                label(FString(lang(TEXT("Level "),TEXT("Niveau ")))+num(i?7:3)+TEXT("   ·   ")+
                    (id?passiveName(id):FString(lang(TEXT("No pick yet"),TEXT("À choisir")))),870,y+4,22,gilding,0,420);
                if(id)cardParagraph(passiveEffect(id),828,y+30,20,463,78,pearl,0,false);
            }
            box(828,685,462,1,steel);
            label(lang(TEXT("The 8 circles hold loot."),TEXT("Les 8 ronds contiennent le butin.")),828,719,20,fog,0,463);
            return;
        }
        runeIcon(term,849,263,1.58f);
        label(runeName(term),899,263,32,runeTone(term),0,393);
        cardParagraph(runeText(term,r),828,329,25,463,128,pearl,0,false);
        FString current;
        const auto pair=[&](float value,float cap){return measure(value)+TEXT(" / ")+measure(cap);};
        switch(term){
        case Precision:
            if(r.perks[53])current=FString(lang(TEXT("Guaranteed at "),TEXT("Garanti à ")))+num(r.rankValue(53))+lang(TEXT("% HP or less."),TEXT(" % de PV ou moins."));
            break;
        case Spell:current=FString(lang(TEXT("Base damage per hit   "),TEXT("Dégâts de base par coup   ")))+measure(flight::powerStats(r).damage);break;
        case HasteSign:case WeaponSign:current=measure(flight::attackRate(r))+lang(TEXT(" attacks per second right now."),TEXT(" attaques par seconde en ce moment."));break;
        case Guard:current=FString(runeName(Guard))+TEXT("   ")+pair(r.shield,r.shieldCap());break;
        case Life:current=FString(runeName(Life))+TEXT("   ")+pair(r.hp,r.maxHp);break;
        case Recovery:case TechniqueSign:
            current=fr(flight::Powers[r.pilot].name)+TEXT("   ")+pair(r.power.cooldown,flight::powerDelay(r))+TEXT(" s    •    ")+
                fr(flight::Skills[r.pilot].name)+TEXT("   ")+pair(r.skill.cooldown,flight::techniqueDelay(r))+TEXT(" s");break;
        case Roll:current=FString(runeName(Roll))+TEXT("   ")+pair(r.dashCD,flight::dodgeDelay(r))+TEXT(" s");break;
        case Flame:case Frost:case Brand:
            current=lang(TEXT("Two compatible effects can trigger a Fusion. The first hero to complete the pair owns the burst."),
                TEXT("Deux effets compatibles peuvent déclencher une Fusion. L’onde appartient au héros qui complète la paire."));break;
        case FusionSign:
            current=lang(TEXT("The same Fusion cannot hit a target again for 0.8 s, even from another hero."),
                TEXT("Une cible ne peut pas subir la même Fusion pendant 0,8 s, même si elle vient d’un autre héros."));break;
        case BleedSign:current=lang(TEXT("A hero can maintain Bleed on 16 enemies. The shortest remaining duration expires first."),
            TEXT("Un héros peut maintenir Saignement sur 16 cibles. La durée restante la plus courte expire en premier."));break;
        case FocusSign:current=FString(runeName(term))+TEXT("   ")+num(flight::focusRanks(r));break;
        }
        if(!current.IsEmpty())cardParagraph(current,828,508,22,463,105,jade,0,false);
        box(828,637,462,1,steel);
        label(bind(Power),828,671,20,fog,0,125);
        label(fr(flight::Powers[r.pilot].name),1288,671,22,jade,1,305);
        label(shiftKey(),828,711,20,fog,0,125);
        label(fr(flight::Skills[r.pilot].name),1288,711,22,gilding,1,305);
        return;
    }
    if(trial.enabled&&!u.trialPanel){
        tablet(19,168,245,36,opacity(ink,.91f),amber);
        label(lang(TEXT("F8    Playtest active"),TEXT("F8    Réglages de test")),36,186,20,gilding,0,214);
    }
    if(u.actChart){
        // Max-size health and shield end at x=470, the objective starts at
        // x=1182. Keep the lower edge above Ossuary, status and pouch hints.
        tablet(482,32,684,698,opacity(ink,.985f),brass);
        label(r.campaign.place()>=0?arcRegion(r.campaign.place()):actTitle(),505,63,28,gilding,0,468);
        label(lang(TEXT("M    Close"),TEXT("M    Fermer")),1143,63,20,jade,1,136);
        if(hit(994,37,158,51)){u.actChart=false;return;}
        const int goal=flight::nearestObjective(r.act,r.p);
        marchChart(499,94,goal,true);
        label(lang(TEXT("You"),TEXT("Vous")),562,693,20,pearl,0,100);
        diamond(544,693,6,pearl);
        label(lang(TEXT("Party"),TEXT("Groupe")),699,693,20,hex(0x85d4ff),0,112);diamond(681,693,6,hex(0x85d4ff));
        if(flight::crossing(r.act)){
            label(lang(TEXT("Land"),TEXT("Terre")),846,693,20,fog,0,108);box(818,684,18,18,hex(0x536952));
            label(lang(TEXT("Water"),TEXT("Eau")),996,693,20,fog,0,120);box(968,684,18,18,hex(0x286580));
        }else{
        label(lang(TEXT("Route"),TEXT("Route")),846,693,20,amber,0,114);diamond(828,693,6,amber);
        label(lang(TEXT("Detours"),TEXT("Détours")),996,693,20,jade,0,129);diamond(978,693,6,jade);
        }
        if(over(482,32,684,698))u.pickHover=true;
        return;
    }
    if(!u.trialPanel){
        if(u.pickOpen||!u.hasCursor)return;
        if(!u.hasCursor||u.pickHover)return;
        int chosen=-1;float best=1.e6f;
        for(int i=0;i<r.nEnemies;++i){
            const auto& e=r.enemies[i];const float x=e.p.x-u.cursorWorld.x,y=e.p.y-u.cursorWorld.y;
            const float d=x*x+y*y;
            if(d<best&&d<(e.r+.85f)*(e.r+.85f)&&e.hp>0){best=d;chosen=i;}
        }
        if(chosen<0){
            for(int j=0;j<r.nZones;++j){
                const auto& shrine=r.zones[j];
                if(shrine.kind!=flight::Shrine)continue;
                const float gapX=shrine.a.x-u.cursorWorld.x,gapY=shrine.a.y-u.cursorWorld.y;
                if(gapX*gapX+gapY*gapY>FMath::Square(shrine.r+.68f))continue;
                tipName=runeName(ShrineSign);tipBits=ShrineSign;tipX=mx;tipY=my;tipRun=&r;
                tipLine=measure(shrine.time)+lang(TEXT(" s left"),TEXT(" s restantes"));break;
            }
            return;
        }
        const auto& e=r.enemies[chosen];FString tags;
        auto tag=[&](const TCHAR* effect,float value){
            if(value>0)tags+=FString(TEXT("   •   "))+effect+TEXT(" ")+measure(value)+TEXT(" s");
        };
        tag(runeName(Frost),e.chill);
        tag(runeName(Flame),e.burn);
        tag(runeName(Brand),e.mark);
        if(e.ward)tags+=lang(TEXT("   •   Guard"),TEXT("   •   Garde"));
        for(const auto& mark:r.signature.wounds)if(mark.uid==e.uid&&mark.time&&mark.stacks)
            tags+=FString(TEXT("   •   "))+runeName(BleedSign)+TEXT(" ×")+num(mark.stacks)+TEXT("  ")+measure(mark.time*flight::Dt)+TEXT(" s");
        const float span=FMath::Clamp(float(width(tags,19))+176,174.f,630.f);
        const float x=FMath::Clamp(mx-span*.5f,28.f,1572.f-span),y=FMath::Clamp(my-85.f,115.f,716.f);
        tablet(x,y,span,42,opacity(ink,.94f),steel);
        gauge(x+11,y+33,span-22,3,e.hp,e.maxHp,ember);
        label(num(FMath::CeilToInt(e.hp))+TEXT(" / ")+num(FMath::CeilToInt(e.maxHp))+tags,x+13,y+17,19,pearl,0,span-26);
        return;
    }
    const bool owner=!c.playing||c.host;
    constexpr float x=48,y=214,w=460;
    if(over(x,y,w,447))u.pickHover=true;
    tablet(x,y,w,447,opacity(ink,.986f),brass);
    label(lang(TEXT("Playtest   /   F8"),TEXT("Essais   /   F8")),x+24,y+34,26,gilding);
    auto button=[&](int action,float left,float top,float size,const TCHAR* text,bool allow){
        const bool hot=allow&&over(left,top,size,38);
        tablet(left,top,size,38,hot?azure:ink,hot?jade:allow?brass:steel);
        label(text,left+size*.5f,top+18,21,allow?pearl:fog,.5f,size-10);
        if(allow&&hit(left,top,size,38)){c.tuneAction=action;++c.tuneSerial;u.sound=1;}
    };
    button(1,x+258,y+15,180,trial.enabled?lang(TEXT("End test"),TEXT("Arrêter le test")):lang(TEXT("Adjust"),TEXT("Modifier")),owner);
    const TCHAR* names[]={lang(TEXT("Enemy HP"),TEXT("PV ennemis")),lang(TEXT("Boss HP"),TEXT("PV des boss")),
        lang(TEXT("Incoming damage"),TEXT("Dégâts reçus")),lang(TEXT("Assault frequency"),TEXT("Fréquence des assauts")),lang(TEXT("Patrol size"),TEXT("Taille des patrouilles"))};
    for(int j=0;j<5;++j){
        float top=y+82+j*53;
        label(names[j],x+23,top+18,21,pearl,0,226);
        button(3+j*2,x+256,top,44,TEXT("−"),trial.enabled!=0);
        label(num(trial.factor[j])+TEXT("%"),x+347,top+18,22,trial.factor[j]==flight::defaultFactor(r.act,j)?pearl:jade,.5f,91);
        button(4+j*2,x+394,top,44,TEXT("+"),trial.enabled!=0);
    }
    button(2,x+22,y+359,184,lang(TEXT("Reset all"),TEXT("Réinitialiser")),trial.enabled!=0);
    label(trial.enabled?lang(TEXT("Shared   •   Live"),TEXT("Partagé   •   En direct")):lang(TEXT("Current values"),TEXT("Valeurs actives")),x+437,y+378,20,jade,1,220);
    label(lang(TEXT("Applies to everyone. Changes logged by host."),TEXT("Pour tout le groupe. Journal chez l’hôte.")),x+23,y+420,18,fog,0,416);
}
