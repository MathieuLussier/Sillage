// Original silhouette drawn in HUD coordinates from the team's approved visual references.
void familiar(float x,float y,float unit,int topic,bool still=false){
    const auto point=[=](float a,float b){return XY(x+a*unit,y+b*unit);};
    const auto facet=[&](float a,float b,float c,float d,float e,float f,uint32 hue){
        tri(point(a,b),point(c,d),point(e,f),hex(hue));};
    const auto gem=[&](float a,float b,float w,uint32 hue){
        diamond(x+a*unit,y+b*unit,w*unit,hex(hue));};
    const bool blink=!still&&!u.access.reducedMotion&&FMath::Fmod(u.time,4.6f)<.115f;
    facet(-41,44,-5,5,31,44,0x602581);
    facet(-33,43,7,12,-4,43,0xbd71df);
    facet(-21,44,0,18,24,44,0x331842);
    for(float side:{-1.f,1.f}){
        facet(side*34,-43,side*32,0,side*4,-13,0x24172e);
        facet(side*34,-43,side*30,-12,side*8,-14,0x9d55b5);
        facet(side*32,-38,side*29,-8,side*13,-15,0x401632);
        facet(side*31,-29,side*18,-14,side*27,-10,0xbd386c);
    }
    ring(x-32*unit,y-17*unit,5*unit,gilding,18,0,2*unit);
    facet(-45,9,-4,-37,0,35,0x9b54c4);
    facet(-45,9,-1,35,-34,26,0x773595);
    facet(-4,-37,31,-24,0,35,0x783297);
    facet(31,-24,42,14,0,35,0x431b51);
    facet(-39,14,6,-32,30,-24,0xffc36a);
    facet(-39,14,30,-24,40,14,0x1e112a);
    facet(-39,14,40,14,1,35,0x24162c);
    facet(-30,9,3,-26,28,9,0x41304b);
    facet(3,-26,27,-13,28,9,0x56415e);
    facet(-31,9,0,28,27,9,0x876585);
    facet(-28,5,5,1,-10,20,0x755570);
    facet(3,1,31,6,0,27,0x996d88);
    facet(-15,7,4,-2,22,8,0x836387);
    for(float side:{-1.f,1.f}){
        const float a=side*14+2;
        facet(a-side*10,0,a+side*10,-10,a+side*4,6,0x140e21);
        if(!blink){
            facet(a-side*8,0,a+side*8,-7,a+side*4,4,0xffad3e);
            gem(a+1,-1,2.7f,0x180d21);
        }
        for(int stripe=0;stripe<2;++stripe)
            line(point(side*19,9+stripe*2),point(side*42,5+stripe*12),pearl,unit*.95f);
        line(point(3,12),point(3+side*5,14),ink,1.7f*unit);
        line(point(3+side*5,14),point(3+side*9,11),ink,1.7f*unit);
    }
    facet(-1,8,7,8,3,11,0x490d36);
    if(topic!=FirstSteps::Down)facet(8,13,12,11,10,16,0xfff2dd);
    ring(x+4*unit,y-15*unit,5*unit,amber,18,0,2.5f*unit);
    facet(-2,-21,10,-20,5,-14,0x41304b);
    ring(x+3*unit,y+35*unit,7*unit,amber,18,0,4*unit);
    gem(3,35,7,0xf8a93b);gem(1,32,2,0xffebac);
    line(point(3,36),point(4,42),ink,2*unit);
}
const TCHAR* whisper(int k)const{
    switch(k){
    case FirstSteps::Banks:
        if(flight::crossing(r.act))return lang(TEXT("Explore freely. Visit the Watch and the Crossroads in either order."),TEXT("Explorez librement. Rejoignez le Guet et le Carrefour dans l’ordre de votre choix."));
        return lang(TEXT("Follow either lantern trail. Both banks count. The map is yours to explore."),TEXT("Suivez les lanternes. Les deux rives comptent. À vous de choisir la première."));
    case FirstSteps::Vote:return lang(TEXT("Your next level gives you a choice. Check what triggers each card before confirming."),TEXT("Au prochain niveau, repérez ce qui déclenche chaque carte avant de confirmer."));
    case FirstSteps::Loot:return lang(TEXT("That find is yours if you finish this act. Equip it between runs in the Armory."),TEXT("Terminez cet acte pour garder le butin. Équipez-le entre deux parties à l’armurerie."));
    case FirstSteps::Link:return lang(TEXT("Two effects just combined. Your original powers still work. Try it again!"),TEXT("Deux effets ont fusionné. Vos pouvoirs restent intacts. On recommence ?"));
    case FirstSteps::Down:return lang(TEXT("Press F on the results screen to see your last hits, healing and fusions."),TEXT("Au bilan, appuyez sur F pour revoir les derniers coups, les soins et les fusions."));
    default:return lang(TEXT("Press F1 in combat to read the glossary. Watch your step while reading online!"),TEXT("F1 ouvre le lexique en combat. En ligne, gare aux coups pendant la lecture !"));
    }
}
void firstAdvice(){
    auto& tips=u.tips;
    const bool possible=u.access.guide&&s.hints&&u.page==Page::Play&&r.act.active&&!u.lobby.help&&
        !u.termsOpen&&!u.actChart&&!u.trialPanel&&!u.pickOpen&&u.noticeUntil<=u.time&&
        u.callTime<=0&&u.time-u.completionAt>3.4f&&tipName.IsEmpty()&&!u.pickHover&&!u.aiming;
    const int wanted=possible?tips.wanted(r,u.access.guideSeen):-1;
    const bool quiet=possible&&wanted>=0&&FirstSteps::quiet(r);
    // Click and F2 dismiss the visible tip only. The input is intercepted before gameplay.
    const bool close=u.dismissTip;
    u.dismissTip=false;
    if(tips.step(u.time,quiet,wanted,u.access.guideSeen,close))u.accessDirty=true;
    if(tips.current<0)return;
    const float x=436,y=18-y0;
    tips.over=over(x,y,728,110);
    if(tips.over)u.pickHover=true;
    tablet(x,y,728,110,opacity(ink,.97f),brass);
    familiar(x+57,y+53,1.f,tips.current);
    label(lang(TEXT("DECIBELLE"),TEXT("DÉCIBELLE")),x+116,y+23,21,amber,0,300);
    label(lang(TEXT("F2   Skip"),TEXT("F2   Passer")),x+704,y+23,19,tips.over?jade:fog,1,163);
    paragraph(whisper(tips.current),x+116,y+58,20,588,pearl);
    if(tips.voiced){u.chirp=true;tips.voiced=false;}
}
void replayAdvice(){
    auto& tips=u.tips;
    const int total=FirstSteps::Count;
    if(tips.review<0||tips.review>=total)tips.review=0;
    tablet(204,256,1192,412,opacity(deep,.98f),brass);
    familiar(386,448,3.f,tips.review);
    title(lang(TEXT("Decibelle"),TEXT("Décibelle")),580,332,40,amber,0,540);
    label(num(tips.review+1)+TEXT(" / ")+num(total),1318,332,25,jade,1);
    paragraph(whisper(tips.review),581,425,30,724,pearl);
    const bool skip=esc||u.key==EKeys::G||link(580,563,225,lang(TEXT("Esc   Close"),TEXT("Échap   Fermer")));
    const bool prior=link(822,563,218,lang(TEXT("Previous"),TEXT("Précédent")))||dx<0;
    const bool advance=link(1059,563,257,tips.review+1==total?lang(TEXT("Done"),TEXT("Terminer")):
        lang(TEXT("Next"),TEXT("Suivant")))||accept||dx>0;
    if(skip||(advance&&tips.review+1==total)){tips.review=-1;u.sound=2;return;}
    if(prior||advance){tips.review=(tips.review+total+(prior?-1:1))%total;u.chirp=true;}
}
