// Four seats share the score table. The satchel is always personal.
#include "HistoryUI.inl"
void actResults(){
    auto& c=u.lobby;
    const bool coop=c.playing;
    const bool won=r.act.won();
    const Color accent=won?jade:ember;
    backdrop();
    top(r.campaign.final()?lang(TEXT("Victory"),TEXT("Victoire")):won?lang(TEXT("Act complete"),TEXT("Acte terminé")):lang(TEXT("The last stand"),TEXT("La dernière bataille")),false);
    if(won){
        // The first motion resolves above the stats. Rematch and inventory remain usable.
        const float bloom=FMath::SmoothStep(0.f,1.55f,age);
        const float fadeOut=1-FMath::SmoothStep(1.3f,3.85f,age);
        const float cx=885,cy=133;
        for(int j=0;j<32;++j){
            const float a=j*UE_TWO_PI/32+.12f*bloom;
            XY unit(FMath::Cos(a),FMath::Sin(a)),origin(cx,cy);
            line(origin+unit*(36+26*bloom),origin+unit*(63+(j%2?22:53)*bloom),
                opacity(gilding,.58f*fadeOut),j%2?1:2.4f);
        }
        for(int side:{-1,1})for(int j=0;j<7;++j){
            const float x=cx+side*(53+j*17)*bloom;
            const float y=cy+29-j*j*.83f;
            const Color leaf=opacity(amber,bloom*(1-.067f*j));
            tri({x,y},{x+side*14,y-18},{x+side*5,y-3},leaf);
            tri({x,y},{x+side*19,y+3},{x+side*7,y+6},leaf);
        }
        crest(cx,cy,32+12*bloom,gilding);
        for(int j=0;j<28;++j){
            const float t=FMath::Frac(age*.28f+j*.357f);
            star(118+((j*257)%1363),238-213*t,2+(j%5),opacity(gilding,fadeOut*4*t*(1-t)));
        }
    }
    title(actTitle(),1500,68,26,amber,1,656);
    label(clockLabel(r.seconds)+TEXT("    /    ")+lang(TEXT("Level  "),TEXT("Niveau  "))+num(r.level),1500,154,24,fog,1,466);
    if(u.showHistory){historyPanel();return;}
    const int carried=r.loot.held(r.act);
    const int finds=FMath::CountBits(uint32(carried));
    const FString lineText=won?
        lang(TEXT("One by one the beacons answer. Across the water, a distant horn replies."),
             TEXT("Les relais se rallument un à un. Par-delà les eaux, un cor répond.")):
        lang(TEXT("The watchfires fade. Return to camp to prepare another attempt."),
             TEXT("Les feux de guet s’éteignent. Revenez au camp préparer une autre tentative."));
    int recent=0;
    while(recent<u.chronicle.count&&u.chronicle.record[recent].loss<=0)++recent;
    if(!won&&recent<u.chronicle.count){
        const auto& e=u.chronicle.record[recent];
        const FString cause=FString(lang(TEXT("Last hit   •   "),TEXT("Dernier coup   •   ")))+causeLine(e)+
            TEXT("    −")+decimal(e.loss,e.loss<1?1:0)+lang(TEXT(" HP"),TEXT(" PV"));
        label(cause,96,251,25,ember,0,1163);
    }else label(lineText,96,251,25,amber,0,1163);
    if(age<.24f)click=false;
    if(r.campaign.chapter&&link(627,555,294,buildLabel()))openJournal();
    if(link(954,555,554,lang(TEXT("F    Damage, healing and fusions"),TEXT("F    Dégâts, soins et fusions")))||u.key==EKeys::F){
        u.showHistory=true;u.sound=1;return;
    }
    const FString collected=FString(TEXT("+ "))+num(shardsThisAct())+
        (r.campaign.chapter?lang(TEXT(" this act"),TEXT(" cet acte")):lang(TEXT(" shards"),TEXT(" éclats")));
    shardIcon(1484-FMath::Min(193.f,width(collected,24*u.access.textScale())),251,15);
    label(collected,1500,251,24,jade,1,193);
    const TCHAR* stats[]={lang(TEXT("Damage"),TEXT("Dégâts")),lang(TEXT("Kills"),TEXT("Victimes")),
        lang(TEXT("Healing"),TEXT("Soins")),
        // Team scores count every type >= 15. The solo counter only
        // records major guardians, just like the permanent profile.
        coop&&r.campaign.chapter?lang(TEXT("Bosses + minis"),TEXT("Boss + mini-boss")):lang(TEXT("Bosses"),TEXT("Boss")),
        lang(TEXT("Revives"),TEXT("Secours")),lang(TEXT("Best hit"),TEXT("Record"))};
    label(lang(TEXT("Hero"),TEXT("Héros")),124,305,21,fog);
    for(int j=0;j<6;++j)label(stats[j],560+j*164,305,21,fog,.5f,147);
    int rows=0;
    for(int i=0;i<(coop?4:1);++i){
        if(coop&&!(c.partyMask&(1<<i)))continue;
        const float y=326+57.f*rows++;
        const bool self=!coop||i==c.seat;
        const int pilot=coop?c.party[i].pilot:r.pilot;
        tablet(88,y,1422,50,self?azure:deep,self?amber:steel);
        menuFace(pilot,110,y+4,42);
        label(coop?c.party[i].name:fr(flight::Pilots[pilot].name),172,y+25,25,pearl,0,288);
        const auto score=coop?c.scores[i]:flight::Score{r.dealt,r.healing,r.bestHit,r.kills,r.bosses,0};
        const FString values[]={decimal(score.damage,0),num(score.kills),decimal(score.heals,0),
            num(score.bosses),num(score.rescues),decimal(score.best,0)};
        for(int j=0;j<6;++j)label(values[j],560+j*164,y+25,24,j==2?jade:j==5?amber:pearl,.5f,149);
    }
    if(rows<=2){
        const float yy=rows==1?453:492;
        const auto* hero=flight::Pilots[r.pilot].name;
        FString build=r.spec?fr(flight::Calls[r.pilot][r.spec-1].name):fr(hero);
        if(r.path)build+=TEXT("   /   ")+fr(flight::Paths[r.pilot][r.path-1].name);
        for(int id:r.resonance.passives)if(id)build+=TEXT("   /   ")+passiveName(id);
        tablet(88,yy-31,1422,62,opacity(ink,.88f),brass);
        star(126,yy,13,amber);
        label(lang(TEXT("Your build"),TEXT("Votre voie")),156,yy,22,amber,0,238);
        label(build,1471,yy,24,pearl,1,1047);
    }
    label(FString(r.campaign.final()?lang(TEXT("Final deposit"),TEXT("Dernier dépôt")):
        won?lang(TEXT("Gear recovered"),TEXT("Butin ramené")):
        lang(TEXT("Gear lost"),TEXT("Butin perdu")))+TEXT("    /    ")+num(finds),100,582,25,accent,0,475);
    int hover=0,position=0;
    float hoverX=0;
    for(int i=1;i<flight::SiteCount;++i){
        if(!(carried&(1<<i)))continue;
        const float left=88+position++*179.f;
        int index=0;
        const auto item=marchFind(i,index);
        const int grade=flight::grade(item);
        const Color hue=rarityColor(grade);
        const bool hot=over(left,612,168,97);
        tablet(left,612,168,97,hot?azure:deep,hue);
        const float shine=1-FMath::Clamp(FMath::Abs(age-.63f-position*.135f)*3.1f,0.f,1.f);
        if(won&&shine>0)fade(left+7,615,154,86,opacity(hue,.38f*shine),opacity(hue,0),true);
        if(r.campaign.final()&&u.receivedSerial[i]){
            slotBadge(left+22,638,13,flight::gearSlotOf(index),hue);
            label(FString::Printf(TEXT("#%u"),u.receivedSerial[i])+TEXT(" · ")+findDestination(i),
                  left+155,638,18,(u.heldMask&(1<<i))?amber:jade,1,115);
        }else slotBadge(left+84,638,15,flight::gearSlotOf(index),hue);
        label(pieceName(index),left+84,669,20,hue,.5f,150);
        label(rarity(grade),left+84,693,18,fog,.5f,150);
        if(hot){hover=i;hoverX=left+84;}
    }
    if(!finds){
        tablet(88,612,1422,97,opacity(ink,.9f),steel);
        label(lang(TEXT("No gear collected this act"),TEXT("Aucune pièce ramassée pendant cet acte")),800,660,25,fog,.5f);
    }
    if(r.campaign.final()){
        label(FString(lang(TEXT("Vault    "),TEXT("Coffre    ")))+num(finds-u.heldFinds)+
              lang(TEXT("    ·    In reserve    "),TEXT("    ·    En réserve    "))+num(u.heldFinds)+
              lang(TEXT("    ·    Gear unchanged"),TEXT("    ·    Équipement inchangé")),
              100,744,22,fog,0,590);
        FString wallet6=FString(lang(TEXT("Run shards   +"),TEXT("Éclats en aventure   +")))+num(r.coins);
        if(!coop&&u.closingShards>0)
            wallet6+=FString(lang(TEXT("    ·    Goals   +"),TEXT("    ·    Succès   +")))+num(u.closingShards);
        wallet6+=FString(lang(TEXT("    ·    Balance   "),TEXT("    ·    Solde   ")))+num(p.coins);
        label(wallet6,1495,744,22,amber,1,777);
    }else label(won?lang(TEXT("Open the Vault to inspect your finds. Your equipment stays in place."),TEXT("Consultez le butin au coffre. Votre équipement reste en place.")):
        r.campaign.cleared?lang(TEXT("Only this act’s finds are lost. Earlier deposits are safe."),TEXT("Seul le butin de cet acte est perdu. Les dépôts précédents sont conservés.")):
        lang(TEXT("Finish the act to keep its finds. Your starting equipment is safe."),TEXT("Terminez l’acte pour garder le butin. Votre équipement de départ est conservé.")),
        100,744,22,fog,0,1395);
    if(hover)inspectFind(hover,FMath::Clamp(hoverX,345.f,1255.f),600,true);
    if(age<.24f){accept=false;click=false;}
    nav(2);
    if(dx)focus(1-u.focus);
    if(coop){
        int votes=0,total=0;
        for(int i=0;i<4;++i)if(c.mask&(1<<i)){++total;if(c.readyAgain&(1<<i))++votes;}
        if(button(0,FString(c.again?lang(TEXT("Cancel"),TEXT("Annuler")):lang(TEXT("Play again"),TEXT("Rejouer")))+TEXT("   •   ")+num(votes)+TEXT(" / ")+num(total),89,783,627,65,total>1)&&total>1)request(Action::Rematch);
        if(button(1,lang(TEXT("Leave party"),TEXT("Quitter le groupe")),959,783,550,65))request(Action::Leave);
    }else{
        if(button(0,lang(TEXT("Return home"),TEXT("Retour au menu")),89,783,627,65)||esc)set(Page::Home);
        if(button(1,lang(TEXT("I   Armory"),TEXT("I   Armurerie")),959,783,550,65,true,jade)||u.key==EKeys::I){
            u.back=Page::Home;set(Page::Armory);
        }
    }
}
void results(){
    if(r.act.active){actResults();return;}
    auto& c=u.lobby;
    bool coop=c.playing;
    int ending=r.route.ending;
    const TCHAR* stories[]={lang(TEXT("Your watch ends here. Your gear and earnings are safe."),TEXT("La garde s’achève. Ton équipement et tes gains sont conservés.")),
        lang(TEXT("You return the sun to the watchtowers. A new order guards the mountain passes."),TEXT("Tu rallumes les tours de guet. Un nouvel ordre veille sur les cols.")),
        lang(TEXT("The shadow bends the knee. You carry the kingdom below the mountains, beyond winter’s reach."),TEXT("L’ombre s’incline. Tu emmènes le royaume sous la montagne, à l’abri de l’hiver.")),
        lang(TEXT("You break the crown. The five realms will choose their own rulers."),TEXT("Tu brises la couronne. Chacune des cinq terres choisira son destin.")),
        lang(TEXT("The watch fires answer the village lanterns. For the first time in a century, the gates stay open at night."),TEXT("Les feux du fort répondent aux lanternes du village. Pour la première fois en un siècle, les portes restent ouvertes la nuit.")),
        lang(TEXT("The pact claims its price. When the last star goes out, only your shadow still wears the crown."),TEXT("Le pacte réclame son dû. Quand la dernière étoile s’éteint, seule ton ombre porte encore la couronne."))};
    backdrop();
    if(r.route.flags)skyline(r.route);
    top(epilogueName(ending),false);
    if(r.route.flags)label(chronicleLine(r.route),1505,70,22,jade,1,1070);
    if(ending){
        auto rank=flight::unlocked(u.collection);
        label(rank==3&&(u.collection.endings&0x800u)?lang(TEXT("Ascension III conquered"),TEXT("Ascension III vaincue")):
            FString(lang(TEXT("Available next campaign    /    Ascension "),TEXT("Disponible en campagne    /    Ascension ")))+num(rank),1500,716,24,amber,1,583);
    }
    label(stories[ending],101,256,25,amber,0,1388);
    const TCHAR* names[]={lang(TEXT("Hero"),TEXT("Héros")),lang(TEXT("Damage"),TEXT("Dégâts")),lang(TEXT("Kills"),TEXT("Victimes")),lang(TEXT("Healing"),TEXT("Soins")),lang(TEXT("Bosses"),TEXT("Boss")),lang(TEXT("Revives"),TEXT("Secours")),lang(TEXT("Best hit"),TEXT("Record"))};
    for(int j=0;j<7;++j)label(names[j],j?404+j*163:131,327,23,fog,j?.5f:0);
    int row=0;
    for(int i=0;i<(coop?4:1);++i){
        if(coop&&!(c.partyMask&(1<<i)))continue;
        float y=355+row++*78.f;
        bool own=!coop||i==c.seat;
        auto& m=c.party[i];
        int pilot=coop?m.pilot:r.pilot;
        tablet(88,y,1422,66,own?azure:deep,own?amber:brass);
        menuFace(pilot,109,y+5,56);
        label(coop?m.name:fr(flight::Pilots[pilot].name),185,y+33,27,pearl,0,279);
        auto score=coop?c.scores[i]:flight::Score{r.dealt,r.healing,r.bestHit,r.kills,r.bosses,0};
        FString values[]={decimal(score.damage,0),num(score.kills),decimal(score.heals,0),num(score.bosses),num(score.rescues),decimal(score.best,0)};
        for(int j=0;j<6;++j)label(values[j],567+j*163,y+33,26,j==2?jade:j==5?amber:pearl,.5f,148);
    }
    label(FString(lang(TEXT("Wave  "),TEXT("Vague  ")))+num(r.wave)+TEXT("    /    ")+num(r.kills)+lang(TEXT(" kills   •   "),TEXT(" victimes   •   "))+num(r.coins)+lang(TEXT(" coins   •   "),TEXT(" pièces   •   "))+num(r.drops)+lang(TEXT(" finds"),TEXT(" trouvailles")),102,716,25,jade);
    if(coop){
        int votes=0,total=0;
        for(int i=0;i<4;++i)if(c.mask&(1<<i)){++total;if(c.readyAgain&(1<<i))++votes;}
        nav(2);
        if(button(0,FString(c.again?lang(TEXT("Cancel"),TEXT("Annuler")):lang(TEXT("Play again"),TEXT("Rejouer")))+TEXT("   •   ")+num(votes)+TEXT(" / ")+num(total),89,783,627,65,total>1)&&total>1)request(Action::Rematch);
        if(button(1,lang(TEXT("Leave party"),TEXT("Quitter le groupe")),959,783,550,65))request(Action::Leave);
    }else if(button(0,lang(TEXT("Return home"),TEXT("Retour au menu")),960,774,550,65)||esc)set(Page::Home);
}
FString shiftKey()const{return lang(TEXT("SHIFT"),TEXT("MAJ"));}
void partyHelp(){
    auto& c=u.lobby;
    tablet(323,52,954,796,opacity(ink,.982f),brass);
    title(lang(TEXT("Party"),TEXT("Groupe")),800,114,42,pearl,.5f);
    label(lang(TEXT("Combat continues online"),TEXT("Le combat continue en ligne")),800,157,23,amber,.5f);
    controlCard(454,191);
    label(lang(TEXT("Hold E near a fallen ally for 2 s to revive them"),TEXT("Maintiens E deux secondes près d’un allié à terre pour le ranimer")),800,380,22,jade,.5f,810);
    box(384,417,832,1,brass);
    inspectButton(383,444,405);
    if(link(812,444,405,lang(TEXT("G    Combat Guide"),TEXT("G    Art du combat")))||u.key==EKeys::G){
        u.partyGuide=true;u.guideSection=0;u.sound=2;c.confirm=0;return;
    }
    if(link(383,513,405,FString(TEXT("O    "))+SKY_TEXT("Réglages"))||u.key==EKeys::O){
        u.back=Page::Play;c.confirm=0;set(Page::Options);return;
    }
    if(link(812,513,405,lang(TEXT("K    Key bindings"),TEXT("K    Commandes")))||u.key==EKeys::K){
        u.back=Page::Play;c.confirm=0;set(Page::Keys);return;
    }
    if(r.act.active){
        const bool help=link(383,582,405,lang(TEXT("F1    Glossary"),TEXT("F1    Lexique")))||u.key==EKeys::F1;
        const bool debug=link(812,582,405,lang(TEXT("F8    Playtest settings"),TEXT("F8    Réglages de test")))||u.key==EKeys::F8;
        if(help||debug){
            c.help=false;c.confirm=0;u.termsOpen=help;u.trialPanel=debug;u.actChart=false;u.sound=1;return;
        }
    }
    box(384,666,832,1,brass);
    nav(2);
    if(button(0,lang(TEXT("Resume"),TEXT("Reprendre")),383,703,405,62)){
        c.help=false;c.confirm=0;u.focus=0;return;
    }
    const auto* leave=c.confirm>u.time?lang(TEXT("Confirm departure"),TEXT("Confirmer le départ")):
        c.host?lang(TEXT("End session"),TEXT("Fermer la session")):lang(TEXT("Leave party"),TEXT("Quitter le groupe"));
    if(c.confirm>u.time)
        label(c.host?lang(TEXT("This ends the game for everyone."),TEXT("Le départ de l’hôte met fin à la partie pour tous.")):
            lang(TEXT("Press Esc to stay."),TEXT("Échap pour rester.")),800,801,21,ember,.5f,812);
    if(button(1,leave,812,703,405,62,true,ember)){
        if(c.confirm>u.time)request(Action::Leave);
        else c.confirm=u.time+3;
    }
}
void combatExtras(){
    auto& c=u.lobby;
    if(!r.act.active&&r.route.active)label((r.route.tier?FString(TEXT("Ascension "))+num(r.route.tier)+TEXT("    /    "):FString(lang(TEXT("Journey   "),TEXT("Campagne   "))))+num(r.wave)+TEXT(" / 10"),1510,185,20,amber,1);
    if(r.ritual.phase==1){
        auto& rite=r.ritual;
        tablet(464,167,672,60,opacity(ink,.94f),amber);
        label(FString(rite.need>1?lang(TEXT("Hold both circles together"),TEXT("Occupez les deux cercles ensemble")):lang(TEXT("Hold one golden circle"),TEXT("Occupe un cercle doré")))+TEXT("   •   ")+decimal(rite.clock)+TEXT(" s"),800,193,25,gilding,.5f,634);
        gauge(486,212,628,5,rite.progress,1.25f,jade);
        bearing(rite.a,amber);bearing(rite.b,amber);
    }
    if(!c.playing)return;
    auto project=[this](flight::V p,float z){
        auto v=hud.Project(FVector(p.x*100,p.y*100,z*100));
        return XY(v.X/scale-x0,v.Y/scale-y0);
    };
    if(u.networkPrefs&1){
        FString stat=FString(c.host?lang(TEXT("Party max  "),TEXT("Max groupe  ")):TEXT(""))+num(c.ms)+TEXT(" ms");
        if(!c.host)stat+=TEXT("    /    ")+num(c.loss)+lang(TEXT("% missed"),TEXT(" % perdues"));
        label(stat,150-x0,161-y0,18,jade,0,272);
    }
    if(c.saveError)label(lang(TEXT("Checkpoint unavailable"),TEXT("Échec de sauvegarde coop")),802,265,26,ember,.5f);
    if((u.networkPrefs&2)&&c.pingOwner>=0&&c.pingTime>0){
        bearing(c.marker,jade);
        auto point=project(c.marker,2.1f);
        label(c.party[c.pingOwner].name,FMath::Clamp(float(point.X),100.f,1500.f),FMath::Clamp(float(point.Y),130.f,753.f),22,jade,.5f,150);
    }
    XY occupied[4]{};int placed=0;
    for(int i=0;i<4;++i)if(c.rescues[i].time>0&&(c.mask&(1<<i))){
        auto& revive=c.rescues[i];
        const auto& hero=c.party[i].pose;
        bearing(hero.p,ember);
        auto point=project(hero.p,1.5f);
        float xx=FMath::Clamp(float(point.X),172.f,1428.f),yy=FMath::Clamp(float(point.Y)-58,259.f,652.f);
        const float offset=yy>453?-75.f:75.f;
        for(int attempt=0;attempt<placed;++attempt){
            bool clash=false;
            for(int k=0;k<placed;++k)if(FMath::Abs(occupied[k].X-xx)<318&&FMath::Abs(occupied[k].Y-yy)<74)clash=true;
            if(!clash)break;
            yy+=offset;
        }
        occupied[placed++]=XY(xx,yy);
        line({xx,yy},point,opacity(ember,.8f),1.5f);
        tablet(xx-151,yy-32,302,67,opacity(ink,.95f),ember);
        runeIcon(Life,xx-126,yy-12,.8f);
        label(c.party[i].name,xx-103,yy-12,21,pearl,0,159);
        label(num(FMath::CeilToInt(revive.time))+TEXT(" s"),xx+125,yy-12,22,ember,1,75);
        if(revive.progress>0){
            label(FString(lang(TEXT("Reviving   "),TEXT("Réanimation   ")))+num(FMath::FloorToInt(revive.progress*50))+TEXT(" %"),xx,yy+10,20,jade,.5f,266);
            ring(point.X,point.Y,19,ink,24,0,6);
            for(int k=0;k<24&&k<revive.progress*12;++k){
                const float a=k*PI/12;
                diamond(point.X+19*FMath::Sin(a),point.Y-19*FMath::Cos(a),3,jade);
            }
        }else label(i==c.seat?lang(TEXT("Down   •   Awaiting help"),TEXT("À terre   •   En attente d’aide")):lang(TEXT("Hold E nearby for 2 s"),TEXT("À proximité, maintenir E 2 s")),xx,yy+12,20,pearl,.5f,266);
        gauge(xx-127,yy+24,254,7,revive.progress,2,jade);
    }
}
