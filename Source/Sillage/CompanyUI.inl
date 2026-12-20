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
#include "RoomMenus.inl"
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
