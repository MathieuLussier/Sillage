// RT cycles the lexicon in both talent views. Keep LS for presets and RS for seals.
if(link(86,193,333,shortcut(TEXT("S"),TEXT("RS"),u.heroSeals?lang(TEXT("Talent tree"),TEXT("Arbre des talents")):lang(TEXT("Hero seals"),TEXT("Sceaux de classe"))))||
   u.key==EKeys::S||u.key==EKeys::Gamepad_RightThumbstick){
    u.heroSeals=!u.heroSeals;u.studying=false;u.comparing=-1;u.buildKey=-1;u.sound=1;
    return;
}
if(u.heroSeals){
    struct SealCopy {const TCHAR *en,*effectEn,*frName,*effectFr;};
    static constexpr SealCopy seals[]={
        {TEXT("Shield edge"),TEXT("Under shield, melee deals 15 extra damage."),TEXT("Tranchant du rempart"),TEXT("Sous bouclier, vos coups de mêlée gagnent 15 dégâts.")},
        {TEXT("Steel step"),TEXT("Gain 5 shield."),TEXT("Pas d’acier"),TEXT("Gagnez 5 de bouclier.")},
        {TEXT("Rally"),TEXT("Reduce your power cooldown by 2 s."),TEXT("Ralliement"),TEXT("Réduisez de 2 s la recharge du pouvoir.")},
        {TEXT("Fault line"),TEXT("Widen the axe swing and add 8 damage."),TEXT("Faille"),TEXT("Élargissez le coup de hache et ajoutez 8 dégâts.")},
        {TEXT("Aftershock"),TEXT("Knock back foes within 3 m for 24 damage."),TEXT("Réplique"),TEXT("Repoussez les ennemis à 3 m et infligez 24 dégâts.")},
        {TEXT("Rockskin"),TEXT("Gain 9 shield."),TEXT("Peau de roche"),TEXT("Gagnez 9 de bouclier.")},
        {TEXT("Tailwind"),TEXT("Arrows fly 18% faster and gain 5 damage."),TEXT("Vent arrière"),TEXT("Les flèches volent 18 % plus vite et gagnent 5 dégâts.")},
        {TEXT("Tracker"),TEXT("Mark foes within 5 m for 3 s."),TEXT("Pistage"),TEXT("Marquez les ennemis à 5 m pendant 3 s.")},
        {TEXT("Quiver"),TEXT("Gain 65% attack speed for 1.6 s."),TEXT("Carquois"),TEXT("Gagnez 65 % de vitesse d’attaque pendant 1,6 s.")},
        {TEXT("Star dust"),TEXT("Each orb gains 3 damage."),TEXT("Poussière d’astre"),TEXT("Chaque orbe gagne 3 dégâts.")},
        {TEXT("Slipstream"),TEXT("Reduce your power cooldown by 0.65 s."),TEXT("Sillage astral"),TEXT("Réduisez de 0,65 s la recharge du pouvoir.")},
        {TEXT("Storm call"),TEXT("Call lightning on up to 3 foes for 26 damage each."),TEXT("Appel de l’orage"),TEXT("Frappez jusqu’à 3 ennemis avec la foudre pour 26 dégâts chacun.")},
        {TEXT("Long haft"),TEXT("Hammer reach increases by 0.65 m."),TEXT("Hampe sacrée"),TEXT("La portée du marteau augmente de 0,65 m.")},
        {TEXT("Pilgrimage"),TEXT("Recover 3 HP."),TEXT("Pèlerinage"),TEXT("Récupérez 3 PV.")},
        {TEXT("Judgment"),TEXT("Deal 42 damage within 5 m."),TEXT("Jugement"),TEXT("Infligez 42 dégâts dans un rayon de 5 m.")},
        {TEXT("Reversal"),TEXT("The second strike gains 24 damage."),TEXT("Revers"),TEXT("Le deuxième coup gagne 24 dégâts.")},
        {TEXT("Last stand"),TEXT("Below half health, gain 7 shield."),TEXT("Dernier rempart"),TEXT("Sous 50 % de PV, gagnez 7 de bouclier.")},
        {TEXT("Blood oath"),TEXT("Recover 8 HP."),TEXT("Serment de sang"),TEXT("Récupérez 8 PV.")},
        {TEXT("North star"),TEXT("The central shard gains 16 damage."),TEXT("Étoile polaire"),TEXT("L’éclat central gagne 16 dégâts.")},
        {TEXT("Rime"),TEXT("Chill foes within 3 m for 16 damage."),TEXT("Frimas"),TEXT("Glacez les ennemis à 3 m et infligez 16 dégâts.")},
        {TEXT("Premonition"),TEXT("Reduce your power cooldown by 2.5 s."),TEXT("Prémonition"),TEXT("Réduisez de 2,5 s la recharge du pouvoir.")},
        {TEXT("Harvest"),TEXT("Scythe reach increases by 0.45 m. Shots gain 6 damage."),TEXT("Moisson"),TEXT("La faux porte 0,45 m plus loin. Les tirs gagnent 6 dégâts.")},
        {TEXT("Veil step"),TEXT("Reduce your technique cooldown by 0.9 s."),TEXT("Pas du voile"),TEXT("Réduisez de 0,9 s la recharge de la technique.")},
        {TEXT("Omen"),TEXT("Mark foes within 5 m for 2.5 s."),TEXT("Présage"),TEXT("Marquez les ennemis à 5 m pendant 2,5 s.")},
        {TEXT("Soul needle"),TEXT("The central bolt gains 11 damage."),TEXT("Aiguille d’âme"),TEXT("Le trait central gagne 11 dégâts.")},
        {TEXT("Phylactery"),TEXT("Gain 4 shield. If already shielded, recover 3 HP instead."),TEXT("Phylactère"),TEXT("Gagnez 4 de bouclier. Si vous en avez déjà, récupérez plutôt 3 PV.")},
        {TEXT("Requiem"),TEXT("Reduce your power cooldown by 3 s."),TEXT("Requiem"),TEXT("Réduisez de 3 s la recharge du pouvoir.")},
    };
    static_assert(UE_ARRAY_COUNT(seals)==flight::NPilots*3);
    label(lang(TEXT("Complete an Origins ending in the matching branch. Each seal costs 1 point."),TEXT("Apprenez un talent final d’Origines dans la branche indiquée. Chaque sceau coûte 1 point.")),91,274,25,pearl,0,1415);
    if(dx)u.sealFocus=(u.sealFocus+3+dx)%3;
    for(int lane=0;lane<3;++lane){
        const auto& copy=seals[k*3+lane];
        const float sx=88+480*lane;
        const bool active=flight::sealedBranch(all,lane);
        const bool unlocked=open&&flight::completeOrigin(all,lane);
        const bool usable=unlocked&&(active||free>0);
        const bool hot=over(sx,327,460,425);
        if(hot&&click)u.sealFocus=lane;
        const Color hue=active?jade:unlocked?amber:fog;
        tablet(sx,327,460,425,deep,hot||lane==u.sealFocus?amber:steel);
        label(lane==0?lang(TEXT("Weapon"),TEXT("Arme")):lane==1?lang(TEXT("Survival"),TEXT("Survie")):lang(TEXT("Power"),TEXT("Pouvoir")),sx+230,375,25,hue,.5f);
        title(lang(copy.en,copy.frName),sx+230,429,31,pearl,.5f);
        label(lane==0?lang(TEXT("Basic attack"),TEXT("Attaque de base")):lane==1?lang(TEXT("On dodge"),TEXT("À l’esquive")):lang(TEXT("On technique"),TEXT("À la technique")),sx+32,490,24,amber);
        cardParagraph(lang(copy.effectEn,copy.effectFr),sx+32,521,23,396,121,pearl,0,false,5);
        const FString cue=active?lang(TEXT("Active · Refund 1 pt"),TEXT("Actif · Récupérer 1 pt")):
            !unlocked?lang(TEXT("Requires Origins ending"),TEXT("Talent final d’Origines requis")):
            free?lang(TEXT("Learn · 1 pt"),TEXT("Apprendre · 1 pt")):lang(TEXT("Need 1 more point"),TEXT("Il manque 1 point"));
        actionFace(sx+25,665,410,56,cue,usable&&(hot||lane==u.sealFocus),usable?hue:fog);
        if(usable&&(hit(sx+25,665,410,56)||(accept&&lane==u.sealFocus)))request(Action::Train,flight::SealFirst+lane);
    }
    if(back()||u.key==EKeys::T)u.heroSeals=false;
    return;
}
