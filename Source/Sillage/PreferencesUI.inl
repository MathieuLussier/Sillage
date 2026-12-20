// Settings B. Applied state remains outside the HUD until the player commits.
void options(){
    if(u.accessOpen){accessScreen();return;}
    const TCHAR* categories[]={lang(TEXT("Sound"),TEXT("Son")),SKY_TEXT("Affichage"),lang(TEXT("Gameplay"),TEXT("Jeu")),TEXT("Interface"),SKY_TEXT("Commandes"),lang(TEXT("Co-op"),TEXT("Coopération"))};
    const TCHAR* names[]={SKY_TEXT("Volume général"),SKY_TEXT("Musique"),SKY_TEXT("Effets sonores"),SKY_TEXT("Secousses de caméra"),
        lang(TEXT("Effects intensity"),TEXT("Intensité des effets")),SKY_TEXT("Conseils en combat"),lang(TEXT("Display mode"),TEXT("Mode d’affichage")),SKY_TEXT("Résolution de rendu"),
        lang(TEXT("Frame limit"),TEXT("Images par seconde")),SKY_TEXT("Langue"),SKY_TEXT("Qualité graphique"),lang(TEXT("Damage numbers"),TEXT("Dégâts affichés")),
        lang(TEXT("Text size"),TEXT("Taille du texte")),lang(TEXT("Bright cursor"),TEXT("Curseur contrasté")),lang(TEXT("Stronger warnings"),TEXT("Dangers renforcés")),
        lang(TEXT("Network statistics"),TEXT("Statistiques réseau")),lang(TEXT("Party markers"),TEXT("Marqueurs de groupe")),lang(TEXT("Host checkpoints"),TEXT("Sauvegarde de l’hôte")),
        SKY_TEXT("Esquive"),SKY_TEXT("Pouvoir"),SKY_TEXT("Visée manuelle")};
    const TCHAR* tips[]={
        lang(TEXT("Controls the volume of all sounds."),TEXT("Ajuste le volume de tous les sons.")),
        lang(TEXT("Music in the menus and during a run."),TEXT("Musique des menus et de la partie.")),
        lang(TEXT("Impacts, powers and warnings."),TEXT("Impacts, pouvoirs et alertes.")),
        lang(TEXT("Reduce camera movement on impact."),TEXT("Réduit le mouvement de caméra lors des impacts.")),
        lang(TEXT("Adjusts the visual effects of powers."),TEXT("Ajuste les effets visuels des pouvoirs.")),
        lang(TEXT("Show tips during a run."),TEXT("Affiche les conseils en cours de partie.")),
        lang(TEXT("Choose a window, a borderless desktop or fullscreen."),TEXT("Choisissez une fenêtre, le mode sans bordure ou le plein écran.")),
        lang(TEXT("Controls 3D detail. In fullscreen the output matches the desktop."),TEXT("Ajuste la finesse du décor. En plein écran, la sortie suit le bureau.")),
        lang(TEXT("Limits frames rendered each second."),TEXT("Limite le nombre d’images calculées par seconde.")),
        lang(TEXT("Preview the menu language."),TEXT("Prévisualisez la langue des menus.")),
        lang(TEXT("Low and medium reduce scenery and particles. Warnings remain visible."),TEXT("Faible et moyenne allègent le décor et les particules. Les alertes restent visibles.")),
        lang(TEXT("Group repeated hits or see every impact."),TEXT("Regroupez les coups répétés ou affichez chaque impact.")),
        lang(TEXT("Increases the text size where space allows."),TEXT("Agrandit les textes dans l’espace disponible.")),
        lang(TEXT("Follow the cursor in crowded fights."),TEXT("Aide à suivre le viseur dans la mêlée.")),
        lang(TEXT("Emphasizes dangerous attacks."),TEXT("Renforce le contour des attaques dangereuses.")),
        lang(TEXT("Show latency and missing updates."),TEXT("Affiche la latence et les pertes réseau.")),
        lang(TEXT("Middle click to mark a spot for 3.5 s."),TEXT("Clic molette pour marquer un point pendant 3,5 s.")),
        lang(TEXT("Save as host and resume privately with the original group."),TEXT("Sauvegardez comme hôte et reprenez en privé avec le groupe d’origine."))};
    constexpr int rows[][4]={{0,1,2},{6,7,8,10},{9,3,4,5},{11,12,13,14},{18,19,20},{15,16,17}};
    const int rates[]={30,45,60,90,120,144,165,240,0};
    const TCHAR* modes[]={lang(TEXT("Borderless"),TEXT("Sans bordure")),SKY_TEXT("Fenêtré"),lang(TEXT("Fullscreen"),TEXT("Plein écran"))};
    const TCHAR* numbers[]={SKY_TEXT("Non"),lang(TEXT("Essential"),TEXT("Essentiel")),lang(TEXT("Grouped"),TEXT("Regroupés")),lang(TEXT("Detailed"),TEXT("Détaillé"))};
    auto value=[&](int i)->FString{
        if(i<5)return num(s.slider(i))+TEXT(" %");
        if(i==6)return modes[s.displayMode];
        if(i==7)return s.resolution==NativeSize?FString(SKY_TEXT("Automatique")):num(RenderSizes[s.resolution].X)+TEXT(" × ")+num(RenderSizes[s.resolution].Y);
        if(i==8)return s.fps?num(s.fps):FString(SKY_TEXT("Illimitée"));
        if(i==9)return s.french?TEXT("Français"):TEXT("English");
        if(i==10)return uiQuality();
        if(i==11)return numbers[u.access.numbers];
        if(i==12)return num(FMath::RoundToInt(u.access.textScale()*100))+TEXT(" %");
        if(i>=18)return keyName(s.key(i-18+Dash));
        const bool on=i==5?s.hints:i==13?u.access.cursorContrast!=0:i==14?u.access.hazardContrast!=0:(u.networkPrefs&(1u<<(i-15)))!=0;
        return on?SKY_TEXT("Oui"):SKY_TEXT("Non");
    };
    auto change=[&](int id,int step){
        if(id<5)s.setSlider(id,s.slider(id)+10*step);
        else if(id==5)s.hints=!s.hints;
        else if(id==6)s.displayMode=uint8((s.displayMode+3+step)%3);
        else if(id==7)s.resolution=(s.resolution+NativeSize+1+step)%(NativeSize+1);
        else if(id==8){int j=0;while(j<8&&rates[j]!=s.fps)++j;s.fps=rates[(j+9+step)%9];}
        else if(id==9)s.french=!s.french;
        else if(id==10)u.quality=(u.quality+step+3)%3;
        else if(id==11)u.access.numbers=uint8((u.access.numbers+step+4)%4);
        else if(id==12)u.access.text=uint8((u.access.text+step+3)%3);
        else if(id==13)u.access.cursorContrast^=1;
        else if(id==14)u.access.hazardContrast^=1;
        else if(id<=17)u.networkPrefs^=1u<<(id-15);
        else set(Page::Keys);
        u.sound=2;
    };
    const bool modal=u.discardPrefs||u.resetPrefs;
    auto draft=[&](){return Preferences{s,u.access,u.quality,u.networkPrefs};};
    auto restore=[&](const Preferences& pref){
        s=pref.options;u.access=pref.access;u.quality=pref.quality;u.networkPrefs=pref.network;
    };
    const auto key=u.key;
    const bool overlay=modal||u.settingMenu>=0;
    const bool wasClick=click;
    if(overlay)click=moved=false;
    auto switchPage=[&](int index){u.category=(index+6)%6;u.focus=0;u.dragSlider=-1;u.sound=2;};
    if(!overlay){
        if(key==EKeys::I){u.category=3;u.accessOpen=true;u.accessTab=0;u.focus=0;return;}
        if(key==EKeys::N)switchPage(5);
        if(key==EKeys::Tab){set(Page::Keys);return;}
        if(key==EKeys::Gamepad_RightShoulder||key==EKeys::E)switchPage(u.category+1);
        if(key==EKeys::Gamepad_LeftShoulder||key==EKeys::Q)switchPage(u.category-1);
    }
    menuFrame(SKY_TEXT("Réglages"),TEXT("S I L L A G E     /     O P T I O N S"),true);
    for(int j=0;j<6;j++){
        float x=53+j*251.7f;
        if(menuBtn(x,147,235.5f,69,categories[j],u.category==j,false,true,j))switchPage(j);
    }
    const int cat=u.category,count=cat==1||cat==2||cat==3?4:3;
    if(!overlay)nav(count+1);
    if(u.focus>count)u.focus=0;
    tablet(53,240,935,532,deep,brass);tablet(1011,240,536,532,deep,brass);
    ring(117,304,31,brass,32);ring(117,304,26,brass,32);menuIcon(cat,117,304,16,amber);
    title(categories[cat],165,304,32,amber);
    line({85,356},{953,356},steel);
    // A row may change its value as it handles a click. Draw the thumbnail
    // from the same frame as the labels, including on the transition frame.
    const FString displayPreview=cat==1?value(6)+TEXT("   ·   ")+value(7):FString();
    if(!u.mouseHeld&&!wasClick)u.dragSlider=-1;
    for(int j=0;j<count;++j){
        const int id=rows[cat][j];
        const float y=413+93*j;
        bool on=selected(j,85,y-38,870,77);
        if(on)fade(85,y-38,870,77,azure,opacity(azure,.55f));
        label(names[id],102,y,26,on?jade:pearl,0,402);
        line({85,y+38},{954,y+38},steel);
        if(id<5){
            if(hit(466,y-35,400,70))u.dragSlider=id;
            if(u.dragSlider==id&&!overlay)s.setSlider(id,FMath::RoundToInt((mx-483)/3.65f));
            gauge(483,y-4,365,9,float(s.slider(id)),100,jade);
            diamond(483+3.65f*s.slider(id),y,16,gilding);diamond(483+3.65f*s.slider(id),y,13,ink);diamond(483+3.65f*s.slider(id),y,10,jade);
            label(value(id),938,y,24,jade,1,78);
        }else{
            box(568,y-26,370,52,ink);rim20(568,y-26,370,52,on?jade:steel);
            label(value(id),753,y,23,pearl,.5f,281);
            arrow(590,y,-1,fog);arrow(916,y,1,fog);
            if(hit(85,y-36,866,72)){
                if(id==6&&mx>=620&&mx<=890)u.settingMenu=s.displayMode;
                else change(id,mx>=568&&mx<620?-1:1);
            }
        }
        if(!overlay&&on&&(dx||accept))change(id,dx?dx:1);
    }
    const int id=rows[cat][FMath::Clamp(u.focus,0,count-1)];
    const float center=1279;
    if(cat==1){
        atelierArt(12,1044,298,470,191,.12f,0,.81f,1);
        fade(1044,385,470,104,opacity(ink,0),ink,true);
        label(displayPreview,center,461,22,gilding,.5f,430);
    }else if(cat==0){
        box(1044,276,470,183,ink);rim20(1044,276,470,183,brass);
        for(int i=-18;i<=18;++i){
            if(FMath::Abs(i)<4)continue;
            const float height=12+115*FMath::Abs(FMath::Sin(i*.32f)*FMath::Cos(i*13.f));
            fade(center+i*12-2,369-height*.5f,4,height,amber,jade,true);
        }
        ring(center,368,42,amber);menuIcon(0,center,368,23,amber);
    }else{
        atelierArt(13,1044,290,470,185,0,.53f,1,.37f);
        menuFace(u.lobby.playing||u.back==Page::Pause?r.pilot:u.menuPilot(),1227,336,104);
        if(cat==3&&u.access.numbers)label(TEXT("−64"),1394,337,28,amber);
        if(cat==5){menuFace(2,1097,336,104);menuFace(6,1357,336,104);}
        if(cat==4)label(value(id),center,456,22,gilding,.5f,366);
    }
    flourish(center,514,448,amber);
    label(names[id],1046,555,24,amber,0,463);
    paragraph(id<18?tips[id]:lang(TEXT("Select an action to edit the bindings."),TEXT("Sélectionnez une commande pour modifier vos touches.")),1046,602,22,457,fog);
    if(cat==0&&menuBtn(1045,682,467,59,lang(TEXT("Test sound"),TEXT("Tester le son")),true,false,true,0))u.sound=2;
    if(cat==3&&menuBtn(1045,682,467,59,lang(TEXT("I   Advanced options"),TEXT("I   Réglages avancés")),true)){u.category=3;u.accessOpen=true;u.accessTab=0;u.focus=0;}
    if(cat==4&&menuBtn(1045,682,467,59,SKY_TEXT("Tab    Commandes"),true))set(Page::Keys);
    const bool dirty=!draft().same(u.originalPrefs);
    menuFoot();
    const bool leave=menuBack();
    label(dirty?lang(TEXT("Unapplied changes"),TEXT("Modifications en attente")):u.time-u.appliedAt<2.5f?lang(TEXT("Settings applied"),TEXT("Réglages appliqués")):lang(TEXT("Q / E   Change tab"),TEXT("Q / E   Changer d’onglet")),488,859,21,dirty?amber:jade,.5f,415);
    if(menuBtn(749,830,217,58,SKY_TEXT("Annuler"),false,false,dirty))restore(u.originalPrefs);
    if(menuBtn(982,830,253,58,lang(TEXT("Reset"),TEXT("Réinitialiser"))))u.resetPrefs=true;
    if((menuBtn(1251,826,295,67,lang(TEXT("Apply"),TEXT("Appliquer")),u.focus==count,true,dirty,7)||
       (!overlay&&((u.focus==count&&accept)||key==EKeys::Gamepad_Special_Right||key==EKeys::F5)))&&dirty)u.commitPrefs=true;
    if(!overlay&&leave){
        if(dirty)u.discardPrefs=true;
        else set(u.back);
    }
    click=wasClick;
    if(overlay&&!modal){
        u.settingMenu=(u.settingMenu+dy+dx+3)%3;
        bool picked=accept;
        box(566,442,374,177,ink);
        for(int j=0;j<3;++j){
            if(menuBtn(568,445+j*57,370,57,modes[j],u.settingMenu==j)){u.settingMenu=j;picked=true;}
        }
        if(picked)s.displayMode=uint8(u.settingMenu);
        if(picked||esc||click)u.settingMenu=-1;
    }else if(modal){
        box(-x0,-y0,1600+2*x0,900+2*y0,opacity(ink,.84f));
        tablet(422,298,756,287,deep,brass);
        title(u.resetPrefs?lang(TEXT("Reset settings?"),TEXT("Réinitialiser les réglages ?")):lang(TEXT("Discard changes?"),TEXT("Annuler les modifications ?")),800,373,34,amber,.5f,690);
        if(menuBtn(465,470,315,66,lang(TEXT("Keep editing"),TEXT("Continuer à modifier")))||esc)u.resetPrefs=u.discardPrefs=false;
        else if(menuBtn(820,470,315,66,lang(TEXT("Confirm"),TEXT("Confirmer")),true)||accept){
            if(u.resetPrefs){
                Preferences defaults;defaults.access.guideSeen=u.access.guideSeen;defaults.options.french=s.french;restore(defaults);
            }else set(u.back);
            u.resetPrefs=u.discardPrefs=false;
        }
    }
}
