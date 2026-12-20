const TCHAR* lang(const TCHAR* en,const TCHAR* french) const{return useEnglish?en:french;}
const TCHAR* uiQuality()const{
    return u.quality==0?lang(TEXT("Low"),TEXT("Faible")):u.quality==1?lang(TEXT("Medium"),TEXT("Moyenne")):lang(TEXT("High"),TEXT("Élevée"));
}
void graphicsHelp(){
    label(uiQuality(),1097,465,28,jade);
    paragraph(u.quality==0?lang(TEXT("Up to 960 px wide. Minimal scenery and particles. Bloom off."),TEXT("Largeur de rendu limitée à 960 px. Décor et particules au minimum. Halo désactivé.")):
        u.quality==1?lang(TEXT("Up to 1600 px wide. Fewer trees and particles."),TEXT("Largeur de rendu limitée à 1600 px. Moins d’arbres et de particules.")):
        lang(TEXT("Full scenery and effects at the selected render resolution."),TEXT("Décor et effets complets à la résolution de rendu choisie.")),1097,520,24,380,pearl);
    paragraph(lang(TEXT("Menus and attack warnings stay visible."),TEXT("Les menus et les alertes d’attaque restent visibles.")),1097,685,22,380,fog);
}
const TCHAR* lockedLabel()const{return lang(TEXT("Selected"),TEXT("Choisi"));}
void serverBrowser(){
    auto& c=u.lobby;
    backdrop(false);
    top(lang(TEXT("Public parties"),TEXT("Salons publics")),false);
    if(back()){request(Action::Leave);return;}
    if(link(90,246,558,lang(TEXT("Paste invitation   •   Private / LAN"),TEXT("Coller un code   •   Privé / LAN"))))request(Action::Join);
    if(!c.lastJoined.IsEmpty()&&link(679,246,441,lang(TEXT("Rejoin last party"),TEXT("Rejoindre le dernier groupe"))))request(Action::SelectRoom,-1);
    if(link(1150,246,357,lang(TEXT("R    Refresh"),TEXT("R    Actualiser")))||u.key==EKeys::R)request(Action::Refresh);
    if(c.listingError.IsEmpty()){
        FString scan=c.searching?lang(TEXT("Searching…"),TEXT("Recherche…")):lang(TEXT("Auto-refresh"),TEXT("Actualisation auto"));
        if(c.scans>0)scan+=TEXT("    /    ")+num(c.scans);
        label(scan,1500,142,24,jade,1,460);
    }
    const int total=c.rows.Num();
    c.offset=FMath::Clamp(c.offset,0,FMath::Max(total-1,0)/5*5);
    if(!c.listingError.IsEmpty()){
        label(lang(TEXT("Search unavailable. You can still paste a code."),TEXT("Recherche indisponible. Tu peux toujours coller un code.")),800,478,30,amber,.5f,1200);
        label(c.listingError,800,536,24,pearl,.5f,1240);
    }else if(!total){
        label(!c.scans?lang(TEXT("Searching…"),TEXT("Recherche en cours…")):lang(TEXT("No open parties yet"),TEXT("Aucun salon ouvert pour le moment")),800,458,35,pearl,.5f);
        if(c.scans){
            label(lang(TEXT("Public parties appear while their host is in camp or the lobby."),TEXT("Les parties publiques apparaissent tant que l’hôte est au camp ou dans le salon.")),800,529,25,fog,.5f,1360);
            const auto* status=c.ignored?lang(TEXT("Epic returned incomplete listings. Retrying…"),TEXT("Annonces Epic incomplètes. Nouvelle recherche…")):
                c.fullRooms?lang(TEXT("Full rooms are hidden."),TEXT("Les salons pleins sont masqués.")):
                c.selfRooms?lang(TEXT("Your own rooms are hidden."),TEXT("Tes propres salons sont masqués.")):
                lang(TEXT("Private games, LAN, saves and battles in progress are hidden."),TEXT("Parties privées, locales, reprises ou déjà lancées masquées."));
            label(status,800,585,23,c.ignored?amber:jade,.5f,1360);
        }
    }else{
        int count=FMath::Min(5,total-c.offset);
        nav(count);
        for(int i=0;i<count;++i){
            const auto& row=c.rows[c.offset+i];
            float y=327+i*81.f;
            tablet(90,y,1417,70,opacity(ink,.92f),brass);
            crest(147,y+35,19,amber);
            label(row.host,206,y+35,29,pearl,0,365);
            label(actTitle(),620,y+35,24,amber,0,290);
            label(num(row.seats)+TEXT(" / 4"),1000,y+35,27,jade,.5f);
            if(button(i,lang(TEXT("Join"),TEXT("Rejoindre")),1159,y+7,322,56))request(Action::SelectRoom,c.offset+i);
        }
        if(total>5){
            if(link(530,764,146,TEXT("<"))&&c.offset>=5)c.offset-=5;
            if(link(924,764,146,TEXT(">"))&&c.offset+5<total)c.offset+=5;
            label(num(1+c.offset/5)+TEXT(" / ")+num((total+4)/5),800,788,23,pearl,.5f);
        }
    }
    label(FString(lang(TEXT("Online parties   •   "),TEXT("Salons compatibles   •   ")))+actVersion(),1500,843,21,fog,1);
}
void preparationNote(){
    if(u.back!=Page::Lobby&&u.back!=Page::Company)return;
    const bool waiting=u.back==Page::Lobby&&u.lobby.unreadySeq!=0;
    const auto* message=waiting?lang(TEXT("Syncing with the lobby…"),TEXT("Synchronisation avec le salon…")):
        u.lobby.resume?lang(TEXT("Saved party   •   Changes apply to your next new run"),TEXT("Reprise   •   Vos choix s’appliqueront à la prochaine partie")):
        u.back==Page::Lobby?lang(TEXT("Still in the lobby   •   Ready up again when you’re done"),TEXT("Dans le salon   •   Déclarez-vous prêt une fois vos choix terminés")):
            lang(TEXT("Changes apply to new runs"),TEXT("Modifications pour les nouvelles parties"));
    label(message,800,783,22,waiting?amber:jade,.5f,1340);
}
FString visibilityText()const{
    const auto& c=u.lobby;
    if(c.local)return lang(TEXT("Local network"),TEXT("Réseau local"));
    if(c.resume)return lang(TEXT("Private resume"),TEXT("Reprise privée"));
    if(!c.host)return c.open?lang(TEXT("Public"),TEXT("Public")):lang(TEXT("Private"),TEXT("Privé"));
    if(!c.listingError.IsEmpty())return lang(TEXT("Listing failed"),TEXT("Annonce indisponible"));
    if(c.listing||c.wantPublic!=c.open)return lang(TEXT("Updating…"),TEXT("Mise à jour…"));
    if(!c.open)return lang(TEXT("Private"),TEXT("Privé"));
    if(c.mask==15)return lang(TEXT("Full"),TEXT("Complet"));
    if(c.indexVerified)return lang(TEXT("Public • Found on Epic"),TEXT("Public • Trouvé sur Epic"));
    if(c.indexLate)return lang(TEXT("Public • Unconfirmed"),TEXT("Public • Non confirmé"));
    return lang(TEXT("Public • Checking…"),TEXT("Public • Vérification…"));
}
void companyMenu()
{
    auto& c=u.lobby;
    bool room=u.page==Page::Lobby;
    if(u.inCamp()){campMenu();return;}
    backdrop(false);
    top(room?lang(TEXT("Lobby"),TEXT("Salon")):lang(TEXT("Co-op"),TEXT("Coopération")),false);
    if(c.pending){
        label(lang(TEXT("Connecting…    •    22 s maximum"),TEXT("Connexion…    •    22 s maximum")),800,442,34,amber,.5f);
        if(back())request(Action::Leave);
        return;
    }
    if(!c.editing&&(link(516,122,329,lang(TEXT("B    Visit camp"),TEXT("B    Campement")))||u.key==EKeys::B)){
        c.camp=true;c.table=false;c.destination=-1;return;
    }
    if(back()){
        if(room)request(Action::Leave);
        else{c.editing=false;set(Page::Home);}
        return;
    }
    tablet(86,251,494,511,opacity(ink,.87f),brass);
    label(lang(TEXT("YOUR HERO"),TEXT("VOTRE HÉROS")),333,282,22,amber,.5f);
    if(!room){
        if(link(123,306,420,(c.nick.IsEmpty()?lang(TEXT("Enter name"),TEXT("Votre pseudo")):c.nick)+(c.editing?TEXT(" |"):TEXT("   •   "))))c.editing=true;
        if(c.editing){
            if(u.key==EKeys::BackSpace&&!c.nick.IsEmpty())c.nick.LeftChopInline(1);
            FString ch=u.key.GetDisplayName(false).ToString();
            if(ch.Len()==1&&ch[0]<128&&FChar::IsAlnum(ch[0])&&c.nick.Len()<14)c.nick+=c.nick.IsEmpty()?ch:ch.ToLower();
            if(accept|| (click&&!over(123,306,420,49)))c.editing=false;
            accept=false;
        }
        label(lang(TEXT("Click to edit   •   A–Z   0–9"),TEXT("Cliquez pour modifier   •   A–Z   0–9")),333,376,20,fog,.5f);
    }else label(c.nick,333,339,36,pearl,.5f,400);
    if(!c.ready&&!c.resume){
        int delta=dx;
        if(link(121,396,62,TEXT("<")))delta=-1;
        if(link(481,396,62,TEXT(">")))delta=1;
        c.pilot=(c.pilot+9+delta)%9;
        c.gear=u.collection.rack.kit(c.pilot);c.imprint=u.collection.rack.imprint(c.pilot);
    }
    const int selectedHero=c.resume?c.savedPilot:c.pilot;
    title(fr(flight::Pilots[selectedHero].name),332,421,32,pearl,.5f,286);
    if(!c.editing)inspectButton(123,460,203,true);
    else label(fr(flight::Powers[c.pilot].name),224,484,22,jade,.5f,203);
    const auto kit=c.resume?c.savedKit:flight::training(p,selectedHero);
    const bool equipment=link(340,460,203,lang(TEXT("I   Armory"),TEXT("I   Armurerie")))||(!c.editing&&u.key==EKeys::I);
    const bool talents=link(123,522,203,TEXT("T   Talents    ")+num(kit.learned())+TEXT("/10"))||(!c.editing&&u.key==EKeys::T);
    const bool forge=link(340,522,203,FString(lang(TEXT("F  Masteries  "),TEXT("F  Maîtrises  ")))+num(kit.forgeCount())+TEXT("/20"))||(!c.editing&&u.key==EKeys::F);
    if(talents||forge||equipment){
        c.ready=false;
        u.back=u.page;
        if(talents)u.treeHero=selectedHero;
        set(talents?Page::Tree:forge?Page::Workshop:Page::Armory);
    }
    const auto gear=c.resume?c.savedGear:u.collection.rack.kit(c.pilot);
    int wornCount=0;
    for(auto piece:gear.pieces)wornCount+=piece!=0;
    label(FString(lang(TEXT("Gear equipped    "),TEXT("Objets équipés    ")))+num(wornCount)+TEXT(" / 6"),333,605,21,amber,.5f,413);
    if(!room){
        label(actTitle(),1505,146,29,jade,1,597);
        label(lang(TEXT("2–4 players   •   Shared XP"),TEXT("2 à 4 joueurs   •   XP partagée")),333,647,24,jade,.5f,438);
        label(heroRhythm(selectedHero),333,687,21,pearl,.5f,442);
        label(lang(TEXT("Larger groups draw more enemies."),TEXT("La horde grandit avec le groupe.")),333,726,21,fog,.5f,438);
        const bool ok=!c.nick.IsEmpty();
        const bool saved=c.canResume&&(u.networkPrefs&4);
        const bool previous=c.resume;
        c.campaign=true;
        if(!saved)c.resume=false;
        if(saved&&!c.editing&&u.key==EKeys::M)c.resume=!c.resume;
        tablet(620,244,890,360,opacity(deep,.85f),brass);
        label(lang(TEXT("HOST A GAME"),TEXT("HÉBERGER UNE PARTIE")),650,280,24,amber);
        if(saved)label(lang(TEXT("M    Change run"),TEXT("M    Changer de partie")),1476,280,21,fog,1);
        const float cardWidth=saved?414.f:842.f;
        for(int i=0;i<(saved?2:1);++i){
            const float x=644+i*(cardWidth+14);
            if(hit(x,310,cardWidth,106)){c.resume=i!=0;u.sound=1;}
            const bool current=c.resume==(i!=0);
            tablet(x,310,cardWidth,106,current?azure:ink,current?jade:over(x,310,cardWidth,106)?amber:brass);
            if(current)diamond(x+24,343,7,jade);
            else ring(x+24,343,6,brass,4,0,2);
            title(i?lang(TEXT("Resume"),TEXT("Reprendre")):lang(TEXT("New run"),TEXT("Nouvelle partie")),x+46,345,27,current?jade:pearl,0,cardWidth-62);
            const auto* note=i?lang(TEXT("With your original party"),TEXT("Avec le groupe d’origine")):
                lang(TEXT("Act I    •    Explore together or split up"),TEXT("Acte I    •    À explorer ensemble ou séparément"));
            label(note,x+19,386,21,fog,0,cardWidth-35);
        }
        if(previous&&!c.resume)c.wantPublic=true;
        if(c.resume){
            c.wantPublic=false;
            label(lang(TEXT("Private   •   Original party required"),TEXT("Privée   •   Groupe d’origine requis")),1065,462,24,jade,.5f);
        }else if(link(645,437,839,c.wantPublic?lang(TEXT("V   Public   •   Listed for everyone   /   Change"),TEXT("V   Publique   •   Visible par tous   /   Modifier")):
            lang(TEXT("V   Private   •   Invitation code only   /   Change"),TEXT("V   Privée   •   Par code uniquement   /   Modifier")))||(!c.editing&&u.key==EKeys::V))request(Action::Visibility);
        nav(4);
        const auto* host=c.resume?lang(TEXT("Resume online"),TEXT("Reprendre en ligne")):lang(TEXT("Host online"),TEXT("Héberger en ligne"));
        if(button(0,host,644,513,415,63,ok)&&ok)request(Action::Host);
        if(button(1,lang(TEXT("Host on LAN"),TEXT("Héberger en local")),1073,513,412,63,ok)&&ok)request(Action::Local);
        tablet(620,624,890,138,opacity(deep,.85f),brass);
        label(lang(TEXT("JOIN A GAME"),TEXT("REJOINDRE UNE PARTIE")),650,667,24,amber);
        label(lang(TEXT("Browse public rooms or paste a code."),TEXT("Salons publics ou invitation par code.")),650,714,23,fog,0,423);
        if(button(2,lang(TEXT("Browse"),TEXT("Salons")),1093,656,177,65,ok,jade)&&ok)request(Action::Browse);
        if(button(3,lang(TEXT("Paste code"),TEXT("Coller code")),1281,656,204,65,ok,jade)&&ok)request(Action::Join);
        label(ok?lang(TEXT("Your solo run is saved separately."),TEXT("Votre partie solo reste sauvegardée séparément.")):
                 lang(TEXT("Enter your name to continue."),TEXT("Entrez votre pseudo pour continuer.")),1504,836,22,ok?fog:amber,1,1136);
        return;
    }
    FString roomMode=FString(modeName(true))+TEXT("    /    ")+actTitle();
    if(c.resume){
        roomMode=c.host?FString(modeName(c.checkpointCampaign))+TEXT("    /    "):FString();
        roomMode+=lang(TEXT("Resume with the original party"),TEXT("Reprise avec le groupe d’origine"));
    }
    label(roomMode,1498,149,28,jade,1,638);
    nav(c.host?2:1);
    const auto* readyLabel=c.unreadySeq?lang(TEXT("Updating…"),TEXT("Mise à jour…")):
        c.ready?lang(TEXT("Ready   •   Cancel"),TEXT("Prêt   •   Annuler")):lang(TEXT("Ready up"),TEXT("Je suis prêt"));
    if(button(0,readyLabel,131,636,404,64,!c.unreadySeq,jade)&&!c.unreadySeq)c.ready=!c.ready;
    label(c.resume?lang(TEXT("Changes apply to new runs."),TEXT("Modifications pour les nouvelles parties.")):
        c.ready?lang(TEXT("Editing your hero cancels Ready."),TEXT("Modifier le héros annule le statut « Prêt ».")):
                lang(TEXT("Prepare your hero, then ready up."),TEXT("Préparez votre héros puis validez.")),333,728,20,fog,.5f,442);
    int count=0;
    bool ready=c.ready;
    for(int i=0;i<4;++i){
        auto& m=c.party[i];bool here=(c.mask&(1<<i))!=0;
        float y=250+i*87.f;
        tablet(625,y,887,73,opacity(ink,.85f),i==c.seat?amber:brass);
        label(num(i+1),665,y+36,26,amber,.5f);
        if(!here){label(lang(TEXT("Open"),TEXT("Libre")),727,y+36,25,fog);continue;}
        ++count;ready&=m.ready;
        label(m.name+(i?TEXT(""):lang(TEXT("  • Host"),TEXT("  • Hôte"))),722,y+36,25,pearl,0,320);
        label(fr(flight::Pilots[m.pilot].name),1076,y+36,23,amber,0,212);
        label(m.ready?lang(TEXT("Ready"),TEXT("Prêt")):lang(TEXT("Waiting"),TEXT("En attente")),1473,y+36,24,m.ready?jade:fog,1);
    }
    label(FString(lang(TEXT("Players    "),TEXT("Joueurs    ")))+num(count)+TEXT(" / 4"),1498,70,25,amber,1);
    if(link(624,619,430,lang(TEXT("Copy invitation"),TEXT("Copier le code"))))request(Action::Invite);
    const auto visibility=visibilityText();
    if(c.host&&!c.local&&!c.resume){
        if((link(1077,619,435,TEXT("V    ")+visibility)||u.key==EKeys::V)&&!c.listing)
            request(Action::Visibility);
        if(c.indexLate&&c.open&&c.mask!=15)label(lang(TEXT("Epic has not confirmed visibility. Share the invitation or toggle V twice."),TEXT("Visibilité non confirmée. Partage le code ou repasse en privé puis en public.")),1480,840,23,amber,1,1100);
        else if(!c.listingError.IsEmpty())label(FString(lang(TEXT("Listing unavailable. Private code active. "),TEXT("Annonce indisponible. Code privé actif. ")))+c.listingError,1480,840,23,amber,1,1100);
    }else label(visibility,1290,643,23,jade,.5f);
    if(c.host){
        if(c.resume&&c.mask!=c.partyMask)ready=false;
        if(button(1,lang(TEXT("Start battle"),TEXT("Lancer le combat")),624,700,888,62,ready&&count>=2)&&ready&&count>=2)request(Action::Launch);
    }else label(lang(TEXT("Waiting for the host"),TEXT("En attente de l’hôte")),1068,730,25,fog,.5f);
}
FString teamControls()const{
    return movement()+lang(TEXT("    Move     /     Auto-attack     /     Esc    Resume"),TEXT("    Marcher     /     Attaque automatique     /     Échap    Reprendre"));
}
FString teamHint()const{
    return lang(TEXT("Esc   •   Controls and party menu"),TEXT("Échap   •   Commandes et menu du groupe"));
}
bool captionAllowed[4]{};
template<class Projection>
void checkAllyCaptions(const flight::FigureLayout& exclusion,const Projection& project){
    for(int i=0;i<4;++i)if(i!=u.lobby.seat&&(u.lobby.mask&(1<<i))){
        const auto& pose=u.lobby.party[i].pose;
        if(pose.hp<=0)continue;
        const XY at=project(pose.p,2.5f);
        const float px=float(at.X),py=float(at.Y);
        const flight::FigureRect caption{px-82,py-17,px+82,py+20};
        bool clear=exclusion.free(caption);
        for(int j=0;j<4&&clear;++j)if(j!=i&&j!=u.lobby.seat&&(u.lobby.mask&(1<<j))){
            const auto& other=u.lobby.party[j].pose;
            const XY feet=project(other.p),head=project(other.p,2.45f);
            clear=!caption.intersects({float(head.X)-35,float(head.Y)-12,float(head.X)+35,float(feet.Y)+10});
        }
        if(!clear){
            // Hide immediately. After a volley, wait for a short clear interval
            // to avoid toggling back on between adjacent shots.
            u.captionAfter[i]=u.time+.2f;
        }else captionAllowed[i]=u.time>=u.captionAfter[i];
    }
}
void companyHUD()
{
    auto& c=u.lobby;
    int rowNumber=0,shown=0;
    XY captions[3]{};
    const auto hero=hud.Project(FVector(r.p.x*100,r.p.y*100,140));
    const XY local(hero.X/scale-x0,hero.Y/scale-y0);
    for(int i=0;i<4;++i)if(i!=c.seat&&!c.party[i].name.IsEmpty()){
        const auto& m=c.party[i];
        const bool on=(c.mask&(1<<i))!=0;
        const float y=213.f-y0+62*rowNumber++,x=21.f-x0;
        const bool down=on&&m.pose.hp<=0;
        const auto& revive=c.rescues[i];
        const auto hue=on?seatTint(i):fog;
        const auto color=!on?fog:down?ember:m.pose.hp<m.pose.max*.33f?amber:pearl;
        const float meters=on?marchDistance(m.pose.p):0;
        tablet(x,y-27,408,56,opacity(ink,.92f),down?ember:steel);
        seatMark(i,x+25,y,i==1?22:17,hue);
        label(num(i+1),x+25,y+(i==1?4:0),16,hue,.5f,14);
        weapon(x+63,y-2,13,m.pilot,hue);
        label(m.name,x+89,y-11,18,pearl,0,139);
        const bool silent=on&&!down&&r.event==flight::SilenceEvent;
        const auto heroName=fr(flight::Pilots[FMath::Clamp(m.pilot,0,flight::NPilots-1)].name);
        label(silent?FString(lang(TEXT("Silenced"),TEXT("Silence"))):heroName,x+89,y+9,16,silent?amber:hue,0,140);
        FString value=on?num(FMath::CeilToInt(m.pose.hp))+TEXT(" / ")+num(FMath::CeilToInt(m.pose.max))+lang(TEXT(" HP"),TEXT(" PV")):FString(lang(TEXT("Offline"),TEXT("Hors ligne")));
        if(down)value=revive.time>0?FString(lang(TEXT("Revive   "),TEXT("Secours   ")))+num(FMath::CeilToInt(revive.time))+TEXT(" s"):FString(lang(TEXT("Next beacon"),TEXT("Prochain relais")));
        label(value,x+390,y-11,19,color,1,151);
        if(!on)continue;
        gauge(x+89,y+21,301,3,down?revive.time:m.pose.hp,down?30.f:FMath::Max(1.f,m.pose.max),down?ember:hue);
        if(!down&&m.pose.shield>.01f){
            runeIcon(Guard,x+250,y+8,.58f);
            label(num(FMath::CeilToInt(m.pose.shield)),x+264,y+8,16,hex(0x9acfff),0,48);
        }
        if(meters>=9||down){
            const XY toward=XY(m.pose.p.y-r.p.y,r.p.x-m.pose.p.x).GetSafeNormal();
            const XY side(-toward.Y,toward.X),tip(x+325,y+8);
            tri(tip+toward*8,tip-toward*5+side*5,tip-toward*5-side*5,hue);
            label(num(FMath::RoundToInt(meters))+TEXT(" m"),x+390,y+9,16,hue,1,53);
        }
        if(down||!captionAllowed[i]||u.actChart||u.termsOpen||u.trialPanel)continue;
        const auto v=hud.Project(FVector(m.pose.p.x*100,m.pose.p.y*100,250));
        const float px=float(v.X/scale-x0),py=float(v.Y/scale-y0);
        if(px<82||px>1518||py<131||py>765||(px<519&&py<405)||(px>1246&&py<493))continue;
        if(FMath::Abs(px-local.X)<121&&FMath::Abs(py-local.Y)<93)continue;
        bool obscure=false;
        for(int j=0;j<shown;++j)
            if(FMath::Abs(px-captions[j].X)<163&&FMath::Abs(py-captions[j].Y)<37)obscure=true;
        for(int k=0;k<4&&!obscure;++k)if(c.rescues[k].time>0){
            const auto& who=c.party[k].pose;
            auto centre=hud.Project(FVector(who.p.x*100,who.p.y*100,150));
            if(FMath::Abs(px-centre.X/scale+x0)<238&&FMath::Abs(py-centre.Y/scale+y0+58)<88)obscure=true;
        }
        if(obscure)continue;
        captions[shown++]=XY(px,py);
        box(px-79,py-14,158,29,opacity(ink,.86f));
        seatMark(i,px-63,py,i==1?12.f:9.f,hue);
        label(m.name,px+10,py,17,pearl,.5f,124);
        box(px-79,py+14,158*m.pose.hp/FMath::Max(1.f,m.pose.max),3,hue);
    }
    const TCHAR* msg=c.stale?lang(TEXT("Reconnecting…"),TEXT("Reconnexion…")):
        r.dead&&c.rescues[c.seat].time<=0?lang(TEXT("Return at the next beacon"),TEXT("Retour au prochain relais")):nullptr;
    if(msg){tablet(500,605,600,50,ink,brass);label(msg,800,630,24,amber,.5f,560);}
}
