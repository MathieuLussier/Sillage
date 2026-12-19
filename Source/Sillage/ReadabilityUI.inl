// These indicators use the same seat, outline and hue in the HUD, journal and map.
Color seatTint(int seat)const{return hex(u.access.teamColor(seat));}
void seatMark(int seat,float x,float y,float radius,Color tone){
    constexpr int sides[]={4,3,6,20};
    const int id=seat&3;
    ring(x,y,radius,tone,sides[id],id==1?-HALF_PI:0,2);
}
void accessPreview(float x,float y){
    const auto& a=u.access;
    const float middle=x+232;
    tablet(x,y,464,275,opacity(ink,.96f),brass);
    label(lang(TEXT("Live preview"),TEXT("Aperçu en direct")),x+24,y+29,22,jade,0,385);
    const float h=a.hudScale();
    tablet(x+22,y+56,266*h,57*h,deep,steel);
    gauge(x+35,y+68,236*h,11*h,74,116,ember);
    label(lang(TEXT("74 / 116 HP"),TEXT("74 / 116 PV")),x+35,y+56+40*h,20*h,pearl,0,135*h);
    if(a.dps)label(TEXT("36 DPS"),x+22+251*h,y+56+40*h,19*h,amber,1,85*h);
    const float cx=x+374,cy=y+128,cr=22*a.cursorScale();
    const Color danger=hex(a.dangerColor());
    ring(cx,cy,54,ink,40,0,8);ring(cx,cy,54,danger,40,0,a.hazardContrast?5:2);
    for(int j=-2;j<=2;++j){
        const double len=FMath::Sqrt(2500.-j*j*256.);
        line({cx-len,cy+16*j},{cx+len,cy+16*j},opacity(danger,.38f),3);
    }
    ring(cx,cy,cr,ink,36,0,8);ring(cx,cy,cr,a.cursorContrast?hex(0xffffff):hex(0xffed30),36,0,a.cursorContrast?5:3);
    // Use the in-game compositor, with a fixed age and no live combat state.
    // A detailed hit is individual, grouped hits display their count in B/C.
    flight::FigureLayout preview;
    if(a.numbers){
        flight::CombatFigure strike;
        strike.at=u.time-.30f;strike.count=a.numbers==2?3:1;strike.amount=64;
        const float halfH=22.f*a.numberScale()*1.1f*.55f+3.f;
        drawFigure(preview,strike,XY(x+96,y+164+halfH+9+(a.reducedMotion?0:12)),a.figureStyle+1);
    }
    if(a.vitalNumbers){
        flight::CombatFigure heal;
        heal.at=u.time-.30f;heal.kind=flight::NoticeKind::Heal;heal.amount=12;
        const float halfH=25.f*a.numberScale()*1.1f*.55f+3.f;
        drawFigure(preview,heal,XY(x+154,y+164-halfH-22+(a.reducedMotion?0:7)),a.figureStyle+1);
    }
    for(int i=0;i<4;++i){
        const float at=middle+(i-1.5f)*88;
        seatMark(i,at,y+226,i==1?26.f:20.f,seatTint(i));
        label(num(i+1),at,y+226+(i==1?4:0),17,seatTint(i),.5f,16);
    }
}
void accessScreen(){
    auto& a=u.access;
    backdrop();top(lang(TEXT("Interface & readability"),TEXT("Interface et lisibilité")),false,false);
    const auto k=u.key;
    if(back()){
        u.accessOpen=false;u.focus=13;u.sound=2;return;
    }
    const TCHAR* tabs[]={lang(TEXT("Combat"),TEXT("Combat")),lang(TEXT("Text & contrast"),TEXT("Texte et contraste")),lang(TEXT("Effects & guidance"),TEXT("Effets et conseils"))};
    auto tab=[&](int i){u.accessTab=(3+i)%3;u.focus=0;u.sound=1;};
    if(k==EKeys::Tab||k==EKeys::Gamepad_RightShoulder)tab(u.accessTab+1);
    if(k==EKeys::Gamepad_LeftShoulder)tab(u.accessTab-1);
    for(int i=0;i<3;++i){
        const bool active=u.accessTab==i;
        const float x=86+480*i;
        tablet(x,212,464,59,active?azure:deep,active?jade:brass);
        if(active)diamond(x+27,241,7,jade);
        label(tabs[i],x+232,242,25,active?jade:pearl,.5f,385);
        if(hit(x,212,464,59))tab(i);
    }
    nav(8);
    const auto* yes=lang(TEXT("On"),TEXT("Oui"));
    const auto* no=lang(TEXT("Off"),TEXT("Non"));
    const auto* basic=lang(TEXT("Essential"),TEXT("Essentiel"));
    const auto* normal=lang(TEXT("Balanced"),TEXT("Équilibré"));
    const auto* detailed=lang(TEXT("Detailed"),TEXT("Détaillé"));
    const auto* reduced=lang(TEXT("Reduced"),TEXT("Réduit"));
    const auto* full=lang(TEXT("Full"),TEXT("Complet"));
    const auto* automatic=lang(TEXT("Contextual"),TEXT("Contextuel"));
    const auto* preset=a.profile()<0?lang(TEXT("Custom"),TEXT("Personnalisé")):a.profile()==0?basic:a.profile()==1?normal:detailed;
    int count=0;
    auto row=[&](const TCHAR* name,const FString& value){
        const int id=count++;
        const float y=321+60*id;
        const bool on=selected(id,86,y-28,925,56);
        if(on){
            fade(86,y-28,925,56,azure,deep);
            box(86,y-28,4,56,jade);
        }else line({104,y+29},{990,y+29},steel);
        label(name,113,y,25,on?jade:pearl,0,487);
        arrow(637,y,-1,on?jade:fog);arrow(977,y,1,on?jade:fog);
        label(value,807,y,24,on?jade:amber,.5f,290);
        if(!on||!(dx||accept||hit(86,y-28,925,56)))return 0;
        u.sound=2;u.accessDirty=true;
        return dx?dx:click&&mx>590&&mx<807?-1:1;
    };
    auto choice=[&](const TCHAR* name,uint8& field,int total,const FString& value){
        const int direction=row(name,value);
        if(direction)field=uint8((field+total+direction)%total);
    };
    auto toggle=[&](const TCHAR* name,uint8& field){choice(name,field,2,field?yes:no);};
    auto percent=[](float v){return FString::FromInt(FMath::RoundToInt(v*100))+TEXT(" %");};
    const TCHAR* hint=nullptr;
    if(u.accessTab==0){
        const int step=row(lang(TEXT("Display profile"),TEXT("Profil d’affichage")),preset);
        if(step)a.apply(a.profile()<0?1:(a.profile()+step+3)%3);
        choice(lang(TEXT("Damage numbers"),TEXT("Dégâts affichés")),a.numbers,4,
            a.numbers==0?no:a.numbers==1?basic:a.numbers==2?lang(TEXT("Grouped"),TEXT("Regroupés")):detailed);
        toggle(lang(TEXT("Include allies’ damage"),TEXT("Inclure les dégâts alliés")),a.allyNumbers);
        toggle(lang(TEXT("Healing and shields"),TEXT("Soins et boucliers")),a.vitalNumbers);
        toggle(lang(TEXT("Damage per second"),TEXT("Dégâts par seconde")),a.dps);
        choice(lang(TEXT("Enemy health bars"),TEXT("Vie des ennemis")),a.bars,3,a.bars==0?no:a.bars==1?automatic:full);
        toggle(lang(TEXT("Names above allies"),TEXT("Noms au-dessus des alliés")),a.names);
        choice(lang(TEXT("Allied effects"),TEXT("Effets alliés")),a.allyFX,4,a.allyFX==0?basic:a.allyFX==1?reduced:a.allyFX==2?lang(TEXT("Normal"),TEXT("Normal")):full);
        hint=u.focus==2?lang(TEXT("Requires visible damage numbers. Healing received stays separate."),TEXT("Nécessite les dégâts affichés. Les soins reçus restent distincts.")):
            u.focus==7?lang(TEXT("Healing, revivals and danger warnings always stay visible."),TEXT("Les soins, les réanimations et les dangers restent visibles.")):
            lang(TEXT("Profiles adjust combat and scenery. Your reading and motion preferences stay unchanged."),TEXT("Le profil ajuste le combat et le décor. Vos choix de lecture et de mouvement restent intacts."));
    }else if(u.accessTab==1){
        choice(lang(TEXT("Text size"),TEXT("Taille des textes")),a.text,3,percent(a.textScale()));
        choice(lang(TEXT("Health & skill HUD"),TEXT("Cadres de vie et de compétences")),a.hud,3,percent(a.hudScale()));
        choice(lang(TEXT("Floating numbers"),TEXT("Chiffres flottants")),a.figures,4,percent(a.numberScale()));
        choice(lang(TEXT("Aim cursor"),TEXT("Curseur de visée")),a.cursor,4,percent(a.cursorScale()));
        toggle(lang(TEXT("Bright cursor"),TEXT("Curseur contrasté")),a.cursorContrast);
        toggle(lang(TEXT("Text outlines"),TEXT("Contours de texte")),a.contrast);
        toggle(lang(TEXT("Stronger warnings"),TEXT("Dangers renforcés")),a.hazardContrast);
        choice(lang(TEXT("Party and danger palette"),TEXT("Palette du groupe et des dangers")),a.palette,4,
            !a.palette?lang(TEXT("Original"),TEXT("Originale")):a.palette==1?lang(TEXT("Blue / orange"),TEXT("Bleu / orange")):
            a.palette==2?lang(TEXT("Mint / pink"),TEXT("Menthe / rose")):lang(TEXT("Sky / coral"),TEXT("Ciel / corail")));
        hint=lang(TEXT("Text adapts to the available space. Shapes identify each ally even when colours look similar."),TEXT("La taille du texte respecte la place disponible. Chaque allié a une forme, même si les couleurs se ressemblent."));
    }else{
        choice(lang(TEXT("Ambient effects"),TEXT("Effets du décor")),a.scenery,3,!a.scenery?basic:a.scenery==1?normal:full);
        toggle(lang(TEXT("Reduce flashes"),TEXT("Réduire les flashs")),a.reducedFlash);
        toggle(lang(TEXT("Reduce motion"),TEXT("Réduire les mouvements")),a.reducedMotion);
        const int change=row(lang(TEXT("Overall visual effects"),TEXT("Intensité globale des effets")),num(s.intensity)+TEXT(" %"));
        if(change){s.setSlider(4,(s.intensity+110+10*change)%110);request(Action::Settings);}
        choice(lang(TEXT("Number style"),TEXT("Style des chiffres")),a.figureStyle,3,
            a.figureStyle==0?lang(TEXT("A   Outline"),TEXT("A   Contour")):a.figureStyle==1?
            lang(TEXT("B   Plaque"),TEXT("B   Tablette")):lang(TEXT("C   Rule"),TEXT("C   Filet")));
        toggle(lang(TEXT("Decibelle’s tips"),TEXT("Conseils de Décibelle")),a.guide);
        const int volume=row(lang(TEXT("Decibelle’s voice"),TEXT("Voix de Décibelle")),num(a.guideVolume)+TEXT(" %"));
        if(volume)a.guideVolume=uint8((a.guideVolume+105+5*volume)%105);
        if(row(lang(TEXT("Restart tips"),TEXT("Revoir les conseils")),a.guideSeen?lang(TEXT("Reset"),TEXT("Réinitialiser")):lang(TEXT("Ready"),TEXT("Prêts")))){
            a.guideSeen=0;a.guide=1;u.tips.startRun();
        }
        hint=u.focus==4?lang(TEXT("Pick a style for floating damage values. Combat density stays the same."),TEXT("Choisissez l’apparence des dégâts flottants sans changer leur densité.")):
            u.focus>4&&!s.hints?lang(TEXT("Turn on Combat tips in Settings to hear from Decibelle."),TEXT("Activez les conseils en combat dans les réglages pour retrouver Décibelle.")):
            u.focus>4?lang(TEXT("Restart tips to see them again as you play. This does not reset progress."),TEXT("Les conseils réapparaîtront au fil du jeu. La progression reste intacte.")):
            lang(TEXT("Reduce particles, flashes and camera shake. Combat timing and enemy attacks stay unchanged."),TEXT("Atténuez les particules, les flashs et les secousses. Le rythme des combats et des attaques reste intact."));
    }
    accessPreview(1046,294);
    paragraph(hint,1060,617,23,428,pearl);
    label(lang(TEXT("Tab / LB RB    Section       •       Arrows / D-pad    Adjust       •       Saved on this device"),
        TEXT("Tab / LB RB    Onglet       •       Flèches / Croix    Régler       •       Enregistré sur cet appareil")),1508,838,21,fog,1,1150);
}
