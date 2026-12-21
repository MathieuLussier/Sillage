// Contextual hints and the combat guide share the same bilingual copy.
const TCHAR* adviceTitle(int topic)const{
    switch(topic){
    case FirstSteps::Banks:return lang(TEXT("Explore the marsh"),TEXT("Explorer le marais"));
    case FirstSteps::Vote:return lang(TEXT("Choose a skill"),TEXT("Choisir une compétence"));
    case FirstSteps::Link:return lang(TEXT("Trigger a fusion"),TEXT("Déclencher une fusion"));
    case FirstSteps::Loot:return lang(TEXT("Keep your loot"),TEXT("Conserver le butin"));
    case FirstSteps::Down:return lang(TEXT("Review the fight"),TEXT("Revoir le combat"));
    case FirstSteps::Hunt:return lang(TEXT("Mini-boss nearby"),TEXT("Mini-boss à proximité"));
    case FirstSteps::Dungeon:return lang(TEXT("Dungeon entrance"),TEXT("Entrée du donjon"));
    default:return lang(TEXT("Combat glossary"),TEXT("Lexique de combat"));
    }
}
const TCHAR* adviceText(int topic)const{
    switch(topic){
    case FirstSteps::Banks:return lang(TEXT("Reach the Watch and the Crossroads in either order. Press M for the map."),TEXT("Rejoignez le Guet et le Carrefour dans l’ordre voulu. M ouvre la carte."));
    case FirstSteps::Vote:return lang(TEXT("Check what triggers each skill. Pick one you can activate often."),TEXT("Repérez le déclencheur de chaque compétence. Choisissez celle que vous pouvez activer souvent."));
    case FirstSteps::Loot:return lang(TEXT("Finish the act to keep your loot. Equip it at a rest stop or before a run."),TEXT("Terminez l’acte pour garder votre butin. Équipez-le à la halte ou avant le départ."));
    case FirstSteps::Link:return lang(TEXT("Combine the same two effects again to repeat a fusion. Both powers stay available."),TEXT("Combinez à nouveau les deux effets pour répéter la fusion. Vos deux pouvoirs restent disponibles."));
    case FirstSteps::Down:return lang(TEXT("Press F on the results screen to review recent hits, healing and fusions."),TEXT("Au bilan, appuyez sur F pour revoir les derniers coups, soins et fusions."));
    case FirstSteps::Hunt:return lang(TEXT("Defeat the leader to stop reinforcements. Clear the guards to unlock the chest."),TEXT("Abattez le chef pour arrêter les renforts. Éliminez les gardes pour ouvrir le coffre."));
    case FirstSteps::Dungeon:return lang(TEXT("Approach a brazier to wake the guards. Leave room to dodge before advancing."),TEXT("Approcher du brasier réveille les gardes. Gardez une sortie pour esquiver."));
    default:return lang(TEXT("Press F1 for the glossary. In co-op, combat continues while you read."),TEXT("F1 ouvre le lexique. En coopération, le combat continue pendant la lecture."));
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
    tips.over=over(x,y,728,108);
    if(tips.over)u.pickHover=true;
    tablet(x,y,728,108,opacity(ink,.96f),brass);
    box(x+1,y+14,3,80,jade);
    diamond(x+25,y+25,6,jade);
    label(adviceTitle(tips.current),x+43,y+25,22,amber,0,480);
    label(lang(TEXT("F2   Skip"),TEXT("F2   Passer")),x+704,y+25,19,tips.over?jade:fog,1,163);
    paragraph(adviceText(tips.current),x+21,y+57,20,686,pearl);
}
void replayAdvice(){
    auto& tips=u.tips;
    const int total=FirstSteps::Count;
    if(tips.review<0||tips.review>=total)tips.review=0;
    tablet(267,250,1066,414,opacity(deep,.98f),brass);
    label(lang(TEXT("COMBAT TIPS"),TEXT("CONSEILS DE COMBAT")),326,304,21,jade,0,630);
    label(num(tips.review+1)+TEXT(" / ")+num(total),1274,304,22,fog,1);
    title(adviceTitle(tips.review),326,366,36,amber,0,935);
    paragraph(adviceText(tips.review),326,443,27,942,pearl);
    for(int i=0;i<total;++i)diamond(611+i*17,579,i==tips.review?6:3,i==tips.review?jade:brass);
    const bool skip=esc||u.key==EKeys::G||link(326,563,235,lang(TEXT("Esc   Close"),TEXT("Échap   Fermer")));
    const bool prior=link(774,563,223,lang(TEXT("Previous"),TEXT("Précédent")))||dx<0;
    const bool advance=link(1016,563,258,tips.review+1==total?lang(TEXT("Done"),TEXT("Terminer")):
        lang(TEXT("Next"),TEXT("Suivant")))||accept||dx>0;
    if(skip||(advance&&tips.review+1==total)){tips.review=-1;u.sound=2;return;}
    if(prior||advance){tips.review=(tips.review+total+(prior?-1:1))%total;}
}
