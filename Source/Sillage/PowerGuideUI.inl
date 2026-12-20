// One teaching card per input. Values for the hero in play come from the same
// powerStats call as combat. In the lobby the preview uses the co-op loadout.
struct PowerLesson {
    FString aim, effect, fact;
};
struct Lesson {
    PowerLesson primary,shift;
    FString combo;
    bool shiftFirst=false;
};
FString measure(float value) const {
    FString result=decimal(value,2);
    while(result.EndsWith(TEXT("0")))result.LeftChopInline(1);
    if(result.EndsWith(TEXT("."))||result.EndsWith(TEXT(",")))result.LeftChopInline(1);
    return result;
}
Lesson baseLesson(const flight::Run& run,const flight::PowerStats& v) const {
    const int k=run.pilot;
    const auto self=lang(TEXT("On you   •   No aiming needed"),TEXT("Sur vous   •   Sans viser"));
    const auto ground=lang(TEXT("Aim at the ground with your cursor"),TEXT("Visez un point au sol avec le curseur"));
    const auto mobile=lang(TEXT("Around you   •   Follows your movement"),TEXT("Autour de vous   •   Suit vos déplacements"));
    // Substitutions let both languages use their own word order and decimals.
    auto fill=[&](const TCHAR* pattern){
        FString t(pattern);
        t.ReplaceInline(TEXT("{hits}"),*num(v.beats));
        t.ReplaceInline(TEXT("{sec}"),*measure(v.ticks*flight::Dt));
        t.ReplaceInline(TEXT("{radius}"),*measure(v.radius));
        t.ReplaceInline(TEXT("{heal}"),*measure(v.heal));
        t.ReplaceInline(TEXT("{shield}"),*measure(v.shield));
        t.ReplaceInline(TEXT("{damage}"),*decimal(v.damage));
        t.ReplaceInline(TEXT("{last}"),*decimal(v.finish));
        return t;
    };
    const FString hits=v.finish!=v.damage?
        fill(lang(TEXT("First hits   {damage} each   •   Last hit   {last}   •   {radius} m radius"),TEXT("Premiers coups   {damage} chacun   •   Dernier   {last}   •   Rayon de {radius} m"))):
        fill(lang(TEXT("{hits} hits of {damage} damage   •   {radius} m radius"),TEXT("{hits} impacts de {damage} dégâts   •   Rayon de {radius} m")));
    switch(k){
    case 0:
        return {{mobile,
            fill(lang(TEXT("Spin for {sec} s. Your sword hits nearby enemies and reflects incoming shots. You are invulnerable for the first 0.42 s."),
                      TEXT("Pendant {sec} s, votre épée frappe les ennemis proches et renvoie les tirs. Vous êtes invulnérable pendant les 0,42 premières secondes."))),hits},
            {self,run.pending==9?
                lang(TEXT("Your oath prevents you from gaining shield. The barrier still destroys hostile shots that come within 3 m of you for 3 s."),
                     TEXT("Votre serment empêche tout gain de bouclier. Le rempart détruit quand même les tirs ennemis à moins de 3 m de vous pendant 3 s.")):
                lang(TEXT("Gain up to 18 shield immediately. For 3 s, hostile shots vanish within 3 m of you. The barrier deals no damage."),
                     TEXT("Gagnez jusqu’à 18 de bouclier immédiatement. Pendant 3 s, les tirs ennemis disparaissent à moins de 3 m de vous. Le rempart ne cause aucun dégât.")),
             lang(TEXT("3 m radius   •   3 s of protection from shots"),TEXT("Rayon de 3 m   •   3 s contre les tirs"))},
            lang(TEXT("Spin as you enter the crowd to send shots back. Once the spin ends, block the next volley while you move to safety."),
                 TEXT("Entrez dans la mêlée en tournant pour renvoyer les tirs. À la fin de la danse, activez le rempart pour vous replier à couvert."))};
    case 1:
        return {{lang(TEXT("Aim a line through enemies with your cursor"),TEXT("Visez dans la direction du groupe")),
            fill(lang(TEXT("Six eruptions travel 14.55 m in the direction you picked. They clear shots and interrupt ordinary enemies. The last blast is 52% wider."),
                      TEXT("Six éruptions parcourent 14,55 m en ligne droite. Elles dissipent les tirs et interrompent les charges ordinaires. La dernière est 52 % plus large."))),
            fill(lang(TEXT("First five hits   {damage} each   •   Last hit   {last}"),TEXT("5 premiers impacts   {damage} chacun   •   Dernier   {last}")))},
            {self,lang(TEXT("Hit enemies within 8 m, then mark them for 3 s. Marked targets take 50% more damage. Ordinary enemies are pulled toward you."),
                       TEXT("Frappez les ennemis à 8 m ou moins et marquez-les pendant 3 s. Ils subissent 50 % de dégâts en plus. Les ennemis ordinaires sont attirés vers vous.")),
             lang(TEXT("60 damage   •   8 m radius   •   3 s mark"),TEXT("60 dégâts   •   Rayon de 8 m   •   Marque de 3 s"))},
            lang(TEXT("Pull and mark the pack first. Immediately aim the fault through the densest line of marked enemies."),
                 TEXT("Attirez et marquez le groupe. Visez aussitôt la rangée la plus dense pour que la faille frappe les ennemis pendant la marque.")),true};
    case 2:
        return {{ground,
            fill(lang(TEXT("Arrows rain on that spot for {sec} s. Each volley clears shots, interrupts ordinary enemies and marks targets for 1.45 s. Marks increase damage taken by 50%."),
                      TEXT("Pendant {sec} s, chaque volée dissipe les tirs, interrompt les ennemis ordinaires et marque les cibles. La marque augmente les dégâts reçus de 50 % pendant 1,45 s."))),hits},
            {lang(TEXT("Point your cursor toward the pack"),TEXT("Pointez le curseur vers le groupe")),
             lang(TEXT("Fire nine piercing arrows in a fan from your hero. Aim straight at a nearby enemy to land several arrows, or shoot across a wide group."),
                  TEXT("Tirez neuf flèches perforantes en éventail depuis votre position. Visez de près pour toucher une cible plusieurs fois ou de loin pour couvrir un groupe.")),
             lang(TEXT("9 arrows   •   32 base damage per arrow"),TEXT("9 flèches   •   32 dégâts de base par flèche"))},
            lang(TEXT("Pin the pack with the rain of arrows. Step closer and fire the fan through the marked enemies before they can spread out."),
                 TEXT("Clouez le groupe sous la pluie de flèches. Approchez-vous et tirez en éventail sur les ennemis encore marqués."))};
    case 3:
        return {{lang(TEXT("Aim at your landing spot with the cursor"),TEXT("Visez votre point d’arrivée avec le curseur")),
            fill(lang(TEXT("Blink to the cursor, up to your range limit. The trail and both ends deal damage, clear shots and slow enemies for 2.6 s. Each wave hits a target once."),
                      TEXT("Téléportez-vous vers le curseur. Sur le trajet et aux deux extrémités, chaque onde dissipe les tirs, blesse chaque ennemi une fois et le ralentit pendant 2,6 s."))),
            num(run.talent(5)?15:11)+lang(TEXT(" m range   •   "),TEXT(" m de portée   •   "))+decimal(v.damage)+lang(TEXT(" damage per wave"),TEXT(" dégâts par onde"))},
            {lang(TEXT("Automatic   •   Nearest enemy within 15 m"),TEXT("Automatique   •   Ennemi le plus proche à moins de 15 m")),
             lang(TEXT("Lightning strikes the nearest enemy, then jumps between nearby enemies. The chain ends if it runs out of targets. A lone enemy takes just one hit."),
                  TEXT("La foudre frappe la cible la plus proche, puis saute d’un ennemi à l’autre. La chaîne s’arrête faute de cible. Un ennemi isolé ne reçoit qu’un coup.")),
             lang(TEXT("Up to 7 hits   •   52 damage each"),TEXT("Jusqu’à 7 impacts   •   52 dégâts chacun"))},
            lang(TEXT("Blink through a group and land just beyond it. Cast lightning while the slowed enemies are still close together."),
                 TEXT("Traversez le groupe pour atterrir juste derrière lui. Lancez la foudre pendant que les ennemis ralentis sont encore proches."))};
    case 4:
        return {{run.path==1?mobile:lang(TEXT("At your feet   •   Stays where you cast it"),TEXT("À vos pieds   •   Reste au point de lancement")),
            fill(lang(TEXT("For {sec} s the halo burns enemies and erases shots. Stay inside to receive {heal} HP and {shield} shield each second. Only you receive this healing."),
                      TEXT("Pendant {sec} s, le halo brûle les ennemis et dissipe les tirs. Restez dedans pour recevoir {heal} PV et {shield} de bouclier par seconde. Ce soin vous est réservé."))),hits},
            {self,lang(TEXT("Restore 20 HP to yourself and each living ally within 8 m, even outside the halo. Their active skeletons hit 60% harder for 8 s. Cannot revive allies."),
                       TEXT("Rendez 20 PV à vous et aux alliés vivants à 8 m, même hors du halo. Leurs squelettes actifs frappent 60 % plus fort pendant 8 s. Aucune résurrection.")),
             lang(TEXT("20 HP per hero   •   8 m radius   •   Instant"),TEXT("20 PV par héros   •   Rayon de 8 m   •   Instantané"))},
            lang(TEXT("Use the halo to hold your ground. Save Grace for a sudden hit to you or a nearby teammate. They do not need to enter the halo."),
                 TEXT("Tenez votre position dans le halo. Si vous ou un allié proche perdez beaucoup de PV, lancez Grâce. L’allié peut rester hors du halo."))};
    case 5:
        return {{mobile,
            fill(lang(TEXT("Swing your axes {hits} times in {sec} s. Each different enemy hit restores {heal} HP once, up to eight enemies. You do not need to kill them."),
                      TEXT("Donnez {hits} coups de hache en {sec} s. Chaque ennemi différent touché rend {heal} PV une seule fois, jusqu’à huit ennemis. Vous pouvez vous soigner sans les tuer."))),
            fill(lang(TEXT("{damage} per hit   •   Last hit   {last}   •   {radius} m radius"),TEXT("{damage} par coup   •   Dernier   {last}   •   Rayon de {radius} m")))},
            {self,lang(TEXT("For 4 s your normal attacks speed up and your kills restore 3 HP each. Hitting an enemy without killing it gives no healing from this skill."),
                       TEXT("Pendant 4 s, vos attaques normales accélèrent et chaque ennemi que vous tuez vous rend 3 PV. Pour ce soin, il faut porter le coup fatal.")),
             lang(TEXT("+65% attack speed   •   3 HP per kill   •   4 s"),TEXT("+65 % de vitesse d’attaque   •   3 PV par victime   •   4 s"))},
            lang(TEXT("Activate Bloodlust just before entering a crowd. Sweep through it with your axes to heal on first contact, then again on each kill."),
                 TEXT("Activez Soif de sang juste avant d’entrer dans la foule. Traversez-la en frappant pour récupérer des PV au premier contact, puis à chaque élimination.")),true};
    case 6:
        return {{ground,
            fill(lang(TEXT("A blizzard stays at the target for {sec} s. Each ice spike hits enemies, clears shots and applies Chill for 2.6 s."),
                      TEXT("Le blizzard reste sur place pendant {sec} s. Chaque rafale blesse les ennemis, dissipe les tirs et glace les cibles pendant 2,6 s. Le givre ralentit leurs déplacements."))),hits},
            {lang(TEXT("Around you   •   Within 10 m of your hero"),TEXT("Autour de vous   •   À 10 m ou moins de votre héros")),
             lang(TEXT("Burst around you. Chilled enemies take bonus damage and grant 4 shield each (up to 12). Chill them first with your basic attack or blizzard."),
                  TEXT("Frappez autour de vous. Chaque cible glacée subit plus de dégâts et donne 4 de bouclier (12 max). Utilisez d’abord une attaque normale ou le blizzard pour la glacer.")),
             lang(TEXT("45 damage   •   135 against chilled enemies"),TEXT("45 dégâts   •   135 sur les ennemis glacés"))},
            lang(TEXT("Cast the blizzard, wait for its first gust, then get within 10 m before using Shatter. A distant blizzard can be outside your burst."),
                 TEXT("Lancez le blizzard, attendez la première rafale et approchez-vous à moins de 10 m avant Fracture. L’onde part de vous, même si le blizzard est loin."))};
    case 7:
        return {{ground,
            fill(lang(TEXT("Open a rift for {sec} s. Three pulses pull ordinary enemies toward its centre. A fourth, stronger hit detonates there. Each pulse clears shots."),
                      TEXT("Ouvrez une faille pendant {sec} s. Trois pulsations attirent les ennemis ordinaires au centre, puis une explosion les frappe plus fort. Chaque onde dissipe les tirs."))),
            fill(lang(TEXT("3 hits of {damage}   •   Explosion   {last} damage"),TEXT("3 impacts de {damage}   •   Explosion de {last} dégâts")))},
            {lang(TEXT("Around you   •   Within 7 m of your hero"),TEXT("Autour de vous   •   À 7 m ou moins de votre héros")),
             lang(TEXT("Mark foes with your scythe. Judgment hits once, triples base damage on marked foes and grants {ward} shield per mark, up to {cap}."),
                  TEXT("Marquez à la faux. Sentence frappe une fois, triple les dégâts de base sur cible marquée et donne {ward} de bouclier par marque, {cap} max.")),
             lang(TEXT("66 damage   •   297 including the mark bonus"),TEXT("66 dégâts   •   297 avec le bonus de marque"))},
            lang(TEXT("Pull the pack together, get close and let your scythe mark them. Use Judgment while the mark is active."),
                 TEXT("Regroupez les ennemis dans la faille, puis approchez-vous pour les marquer avec la faux. Utilisez Sentence avant que la marque disparaisse."))};
    default: { // Necromancer
        auto rule=flight::legion(run);
        auto info=[&](const TCHAR* pattern){
            auto s=fill(pattern);
            s.ReplaceInline(TEXT("{count}"),*num(rule.size));
            s.ReplaceInline(TEXT("{blast}"),*measure(rule.blast));
            s.ReplaceInline(TEXT("{gain}"),*measure(rule.hp));
            s.ReplaceInline(TEXT("{empty}"),*measure(rule.empty));
            s.ReplaceInline(TEXT("{reach}"),*measure(rule.radius));
            return s;
        };
        return {{lang(TEXT("At your side   •   Automatic targeting"),TEXT("À vos côtés   •   Ciblage automatique")),
            info(lang(TEXT("{count} skeletons for {sec} s. They hit every 0.75 s. First 3 targets within 6 m give 2 shield each, or 4 if burning, chilled or marked."),
                      TEXT("{count} squelettes pour {sec} s. Frappe toutes les 0,75 s. Les 3 premières cibles à 6 m donnent 2 de bouclier, 4 si brûlées, givrées ou marquées."))),
            info(lang(TEXT("{count} skeletons   •   {damage} damage per strike"),TEXT("{count} squelettes   •   {damage} dégâts par coup")))},
            {lang(TEXT("At each skeleton   •   At your feet if none remain"),TEXT("Sur chaque squelette   •   Sur vous si aucun ne reste")),
             info(rule.keep?lang(TEXT("Each skeleton releases a blast for {blast} damage. They keep fighting. You do not heal. With no skeletons, deal {empty} damage around yourself."),
                                 TEXT("Chaque squelette émet une onde de {blast} dégâts et continue de combattre. Aucun soin. Sans squelette, vous infligez {empty} dégâts autour de vous.")):
                 lang(TEXT("Sacrifice every active skeleton. Each explodes in place for {blast} damage and heals you for {gain} HP. With none left, deal {empty} damage around yourself without healing."),
                      TEXT("Sacrifiez vos squelettes. Chacun explose sur place pour {blast} dégâts et vous rend {gain} PV. Sans squelette, infligez {empty} dégâts autour de vous sans soin."))),
             info(lang(TEXT("{reach} m per blast   •   Overlapping blasts stack"),TEXT("Rayon de {reach} m   •   Les explosions se cumulent")))},
            lang(TEXT("Let your skeletons reach the pack, then press Shift. Last Rites adds an explosion when they expire or are sacrificed."),
                 TEXT("Laissez les squelettes approcher, puis appuyez sur Maj. Derniers rites ajoute une explosion à leur disparition ou à leur sacrifice."))};
    }
    }
}

Lesson specializedLesson(const flight::Run& run,const flight::PowerStats& stats)const{
    auto lesson=baseLesson(run,stats);
    auto ransom=[&](){
        if(run.pilot==7){
            const int ward=flight::reaperGuard(run);
            lesson.shift.effect.ReplaceInline(TEXT("{ward}"),*num(ward));
            lesson.shift.effect.ReplaceInline(TEXT("{cap}"),*num(ward*4));
        }
        return lesson;
    };
    if(run.spec<1||run.spec>2||run.pilot==8)return ransom();
    auto& move=lesson.shift;
    const bool first=run.spec==1;
    move.aim=fr(flight::Calls[run.pilot][run.spec-1].name);
    switch(run.pilot){
    case 0:
        if(run.pending!=9){
            move.effect=first?lang(TEXT("Gain 32 shield. Block nearby enemy shots for 3 s."),TEXT("Gagnez 32 de bouclier. Bloquez les tirs ennemis proches pendant 3 s.")):
                lang(TEXT("Gain 18 shield and block nearby shots for 3 s. Trigger up to 5 Lightning strikes for 55 damage each."),TEXT("Gagnez 18 de bouclier et bloquez les tirs proches 3 s. Déclenchez jusqu’à 5 éclairs de 55 dégâts."));
        }
        break;
    case 1:
        move.effect=first?lang(TEXT("Gain 18 shield. Pull in enemies, deal 60 damage and apply Chill and Mark for 3 s."),TEXT("Gagnez 18 de bouclier. Attirez les ennemis, infligez 60 dégâts, givrez et marquez pendant 3 s.")):
            lang(TEXT("Pull in nearby enemies, deal 160 damage and apply Mark for 3 s."),TEXT("Attirez les ennemis proches, infligez 160 dégâts et marquez pendant 3 s."));
        move.fact=lang(TEXT("8 m radius   •   Mark increases damage by 50%"),TEXT("Rayon de 8 m   •   La marque augmente les dégâts de 50 %"));
        break;
    case 2:
        move.effect=first?lang(TEXT("Fire five arrows in a tight spread toward the cursor. Each arrow can hit the same enemy."),TEXT("Tirez cinq flèches en éventail serré vers le curseur. Chacune peut toucher le même ennemi.")):
            lang(TEXT("Fire 18 arrows around you in a full circle. No aiming needed."),TEXT("Tirez 18 flèches en cercle autour de vous. Aucune visée nécessaire."));
        move.fact=first?lang(TEXT("96 base damage per arrow"),TEXT("96 dégâts de base par flèche")):lang(TEXT("32 base damage per arrow"),TEXT("32 dégâts de base par flèche"));
        break;
    case 3:
        move.effect=first?lang(TEXT("Lightning strikes the nearest target and jumps between enemies. Each jump can travel up to 15 m."),TEXT("La foudre atteint la cible la plus proche et rebondit entre ennemis. Portée de 15 m par éclair.")):
            lang(TEXT("Release Lightning, reset your dodge and hit enemies within 8 m for 48 damage and 2 s of Chill."),TEXT("Déclenchez la foudre, réarmez votre esquive et infligez 48 dégâts et 2 s de givre sur 8 m."));
        move.fact=first?lang(TEXT("Up to 12 strikes   •   72 damage each"),TEXT("12 éclairs maximum   •   72 dégâts chacun")):
            lang(TEXT("Up to 7 strikes   •   52 damage each"),TEXT("7 éclairs maximum   •   52 dégâts chacun"));
        break;
    case 4:
        move.effect=first?lang(TEXT("Restore 32 HP to yourself and living allies within 12 m. Empower their active skeletons for 8 s."),TEXT("Rendez 32 PV à vous-même et aux alliés vivants sur 12 m. Renforcez leurs squelettes actifs pendant 8 s.")):
            lang(TEXT("Deal 140 damage to nearby enemies. Heal yourself and living allies within 8 m for 20 HP and empower their skeletons for 8 s."),TEXT("Infligez 140 dégâts aux ennemis proches. Rendez 20 PV à vous-même et aux alliés vivants sur 8 m et renforcez leurs squelettes pendant 8 s."));
        move.fact=lang(TEXT("Empowered skeletons deal 60% more melee damage"),TEXT("Les squelettes renforcés infligent 60 % de plus en mêlée"));
        break;
    case 5:
        if(!first)move.effect=lang(TEXT("Deal 180 damage within 8 m, knock enemies back and apply Chill for 2 s. For 4 s, gain 65% attack speed and restore 3 HP per kill."),
            TEXT("Sur 8 m, infligez 180 dégâts, repoussez et givrez 2 s. Pendant 4 s, gagnez 65 % de cadence et récupérez 3 PV par élimination."));
        break;
    case 6:
        move.effect=first?lang(TEXT("Hit within 10 m, then chill for 4 s. Already chilled foes take triple damage and grant 4 shield each (up to 12)."),TEXT("Frappez sur 10 m et givrez 4 s. Chaque cible déjà givrée subit le triple des dégâts et donne 4 de bouclier (12 max).")):
            lang(TEXT("Hit within 10 m. Each chilled target grants 4 shield (up to 12). Kills cut this cooldown by 0.3 s."),TEXT("Frappez sur 10 m. Chaque cible givrée donne 4 de bouclier (12 max). Chaque élimination réduit la recharge de 0,3 s."));
        if(!first)move.fact=lang(TEXT("45 damage   •   290 against chilled enemies"),TEXT("45 dégâts   •   290 sur les ennemis givrés"));
        break;
    case 7:
        move.effect=first?lang(TEXT("Within 7 m, each marked enemy hit grants {ward} shield and 4 HP. Up to {cap} shield and 20 HP."),TEXT("À 7 m, chaque cible marquée donne {ward} de bouclier et 4 PV. Maximum {cap} de bouclier et 20 PV.")):
            lang(TEXT("Within 10 m, gain {ward} shield per marked foe hit, up to {cap}. Dodge to mark for 4 s."),TEXT("À 10 m, gagnez {ward} de bouclier par cible marquée, {cap} max. Esquivez pour marquer 4 s."));
        if(!first)move.fact=lang(TEXT("66 damage   •   480 including the Mark bonus"),TEXT("66 dégâts   •   480 avec le bonus de marque"));
        break;
    }
    return ransom();
}
Lesson explain(const flight::Run& run,const flight::PowerStats& stats)const{
    auto out=specializedLesson(run,stats);
    if(run.pilot==8&&run.talent(5)){
        out.primary.effect.ReplaceInline(TEXT("0.75"),TEXT("0.65"));
        out.primary.effect.ReplaceInline(TEXT("0,75"),TEXT("0,65"));
    }
    if(run.pilot==6&&run.talent(4)){
        out.shift.effect.ReplaceInline(TEXT("4 shield"),TEXT("6 shield"));
        out.shift.effect.ReplaceInline(TEXT("4 de bouclier"),TEXT("6 de bouclier"));
        out.shift.effect.ReplaceInline(TEXT("12"),TEXT("18"));
    }
    if(run.pilot==3&&run.talent(8)){
        out.shift.fact.ReplaceInline(run.spec==1?TEXT("12"):TEXT("7"),run.spec==1?TEXT("15"):TEXT("10"));
    }
    return out;
}
void minionCount(const flight::Run& run){
    brief(666,472,388,lang(TEXT("Skeletons"),TEXT("Squelettes")),num(flight::legion(run).size));
}
void extraBenefits(int k,const flight::PowerStats& v){
    if(v.heal>0)brief(666,527,388,k==8?lang(TEXT("Heal per strike"),TEXT("Soin par coup")):
        lang(TEXT("Heal per target"),TEXT("Soin par cible")),measure(v.heal));
    if(v.shield>0)brief(1118,527,388,lang(TEXT("Shield per gust"),TEXT("Bouclier par rafale")),measure(v.shield));
}
void powerCard(float x,const flight::Run& run,const PowerLesson& lesson,bool shift,float cooldown){
    const int k=run.pilot;
    const Color accent=shift?jade:amber;
    const Color head=hex(shift?0x163337:0x382B20);
    tablet(x,240,697,387,opacity(deep,.96f),opacity(accent,.82f));
    fade(x+13,247,670,106,opacity(head,.98f),opacity(deep,.2f));
    ring(x+64,301,38,opacity(accent,.7f),32,0,1.6f);
    if(shift){
        ring(x+64,301,27,accent,4,0,2);
        star(x+64,301,20,accent);
    }else weapon(x+64,301,25,k,accent);
    label((shift?shiftKey():bind(Power)).ToUpper(),x+127,277,23,accent,0,231);
    label(FString(lang(TEXT("Cooldown   "),TEXT("Recharge   ")))+measure(cooldown)+TEXT(" s"),
          x+664,277,23,accent,1,282);
    title(fr(shift?flight::Skills[k].name:flight::Powers[k].name),x+126,322,36,pearl,0,532);
    box(x+30,356,637,1,opacity(accent,.4f));
    diamond(x+37,389,5,accent);
    label(lesson.aim,x+56,389,24,accent,0,611);
    int rows=paragraph(lesson.effect,x+33,436,24,630,pearl,0,true);
    u.guideLines=FMath::Max(rows,u.guideLines);
    box(x+30,554,637,1,opacity(accent,.35f));
    label(lesson.fact,x+349,589,23,accent,.5f,636);
}
void powerOverview(const flight::Run& run,const flight::PowerStats& v,const Lesson& lesson){

    u.guideLines=0;
    powerCard(88,run,lesson.primary,false,v.delay);
    powerCard(815,run,lesson.shift,true,flight::techniqueDelay(run));
    tablet(88,649,1424,130,opacity(ink,.93f),brass);
    const int bits=terms(lesson.primary.effect)|terms(lesson.shift.effect)|terms(lesson.primary.fact)|terms(lesson.shift.fact)|Recovery;
    const int term=focusRune(100000+run.pilot,bits,hit(88,649,435,130));
    if(term){
        runeIcon(term,153,709,1.2f);
        label(runeName(term),182,698,24,runeTone(term),0,315);
        label(lang(TEXT("F   Next term"),TEXT("F   Terme suivant")),182,737,19,fog,0,315);
        box(517,674,1,80,opacity(brass,.64f));
        cardParagraph(runeText(term,run),555,695,23,913,77,pearl,0,false);
        return;
    }
    label(lang(TEXT("TRY THIS COMBO    /    F   Terms"),TEXT("ENCHAÎNEMENT    /    F   Lexique")),125,685,20,amber,0,368);
    for(int j=0;j<2;++j){
        bool shift=lesson.shiftFirst==(j==0);
        float x=122.f+202*j;
        Color accent=shift?jade:amber;
        tablet(x,709,159,44,opacity(accent,.08f),opacity(accent,.8f));
        label(shift?shiftKey():bind(Power),x+79,731,22,accent,.5f,138);
    }
    arrow(302,731,1,brass,8);
    box(517,674,1,80,opacity(brass,.64f));
    const int rows=paragraph(lesson.combo,555,689,23,913,pearl);
    u.guideLines=FMath::Max(rows+1,u.guideLines);
}
void artBook(const flight::Run& run){
    u.guideLines=0;
    const int rankKey=digit(u.key);
    const int stepRank=dx+int(u.key==EKeys::Gamepad_DPad_Right)-int(u.key==EKeys::Gamepad_DPad_Left);
    if(rankKey>=1&&rankKey<=flight::MaxRank)u.guideRank=rankKey;
    else if(stepRank)u.guideRank=(u.guideRank+stepRank+flight::MaxRank+1)%(flight::MaxRank+1);
    if(link(1190,812,310,lang(TEXT("N    Next page    "),TEXT("N    Page suivante    "))+num(u.artPage+1)+TEXT(" / 3"))||u.key==EKeys::N||u.key==EKeys::Gamepad_FaceButton_Bottom){u.artPage=(u.artPage+1)%3;u.sound=1;}
    int pageBits=0;
    for(int jCard=0;jCard<4;++jCard){
        const int i=4*u.artPage+jCard;
        const auto& art=flight::Arts[run.pilot][i];
        const int rank=run.artRank(i);
        const int quality=flight::powerRarity(flight::Normal,flight::NPerks+i);
        const auto tone=rarityColor(quality);
        const float x=88+727*(i%2),y=240+279*(jCard/2);
        tablet(x,y,697,260,opacity(ink,.96f),opacity(tone,.68f));
        fade(x+12,y+10,673,77,opacity(tone,.14f),deep);
        ring(x+60,y+49,31,tone,4+i,0,1.5f);weapon(x+60,y+49,17,run.pilot,tone);
        label(fr(art.card.name),x+111,y+49,29,pearl,0,389);
        label(FString(rarity(quality)).ToUpper(),x+662,y+49,20,tone,1,146);
        int selected=u.guideRank?u.guideRank:FMath::Max(1,rank);
        for(int j=1;j<=3;++j){
            const float xx=x+31+215*(j-1);
            const bool hot=over(xx,y+190,205,47);
            if(hot){selected=j;if(click)u.guideRank=j;}
            const auto color=hot||u.guideRank==j||(!u.guideRank&&rank==j)?tone:fog;
            const bool highlighted=hot||u.guideRank==j||(!u.guideRank&&rank==j);
            tablet(xx,y+190,205,47,opacity(tone,highlighted?.16f:.025f),opacity(color,highlighted?.94f:.30f));
            if(highlighted)box(xx+22,y+233,161,2,tone);
            label(j==1?TEXT("I"):j==2?TEXT("II"):TEXT("III"),xx+32,y+214,21,color,.5f);
            if(j<=rank)diamond(xx+65,y+214,4,tone);
            label(num(art.amount[j-1]),xx+130,y+214,25,color,.5f,110);
        }
        FString info=artDescription(run,i,selected);
        label(artScale(run.pilot,i,selected,false),x+111,y+80,19,jade,0,545);
        int rows=paragraph(info,x+33,y+114,21,632,pearl,0,true);
        u.guideLines=FMath::Max(rows,u.guideLines);
        pageBits|=terms(info);
    }
    const int term=focusRune(100100+run.pilot*3+u.artPage,pageBits,hit(305,798,859,70));
    if(term){
        label(FString(TEXT("F    •    "))+runeName(term),735,815,20,runeTone(term),.5f,851);
        label(runeText(term,run),735,845,21,pearl,.5f,854);
    }else label(lang(TEXT("1 / 2 / 3   Preview rank    •    Diamonds show owned ranks    •    F   Terms"),
        TEXT("1 / 2 / 3   Rang    •    Losanges des rangs acquis    •    F   Lexique")),735,837,21,fog,.5f,861);
}
void powerPage(const flight::Run& run){
    if(link(655,123,303,u.showArts?lang(TEXT("C    Powers"),TEXT("C    Pouvoirs")):
        lang(TEXT("C    Class arts"),TEXT("C    Arts de classe")))||u.key==EKeys::C||u.key==EKeys::Gamepad_FaceButton_Left){
        u.showArts=!u.showArts;u.guideRank=0;u.sound=1;
    }
    if(u.showArts){artBook(run);return;}
    const auto stats=flight::powerStats(run);
    const auto lesson=explain(run,stats);
    if(link(1052,812,458,u.powerNumbers?lang(TEXT("D    How to play"),TEXT("D    Mode d’emploi")):
        lang(TEXT("D    Numbers and evolution"),TEXT("D    Chiffres et évolution")))||u.key==EKeys::D||u.key==EKeys::Gamepad_FaceButton_Top){
        u.powerNumbers=!u.powerNumbers;u.sound=1;
    }
    if(u.powerNumbers)powerBreakdown(run,stats,lesson);
    else powerOverview(run,stats,lesson);
    if(run.spec>0&&run.spec<=4){
        auto& role=flight::Calls[run.pilot][run.spec-1];
        label(fr(role.name),664,816,22,jade,.5f,701);
        label(fr(role.desc),664,847,21,pearl,.5f,713);
        if(over(310,806,700,62))inspectArea(310,806,700,62,fr(role.name),terms(fr(role.desc)),fr(role.desc),&run);
        return;
    }
    label(u.powerNumbers?lang(TEXT("Base damage before weapon and target modifiers."),TEXT("Dégâts de base avant bonus d’arme et effets sur la cible.")):
        lang(TEXT("Tap once per skill. Each has its own cooldown."),TEXT("Une pression par pouvoir. Chacun a sa propre recharge.")),656,837,22,fog,.5f,700);
}
const flight::Run& previewRun(int k,bool party){
    const bool saved=party&&u.lobby.resume;
    const auto kit=saved?u.lobby.savedKit:flight::training(p,k);
    const int talents=kit.talents;
    if(!u.preview||u.preview->pilot!=k||u.preview->talents!=talents||flight::training(*u.preview).forge!=kit.forge||age==0){
        u.preview=MakeShared<flight::Run>();
        flight::startTrained(*u.preview,kit,1,k);
        // Act I uses its own early power growth curve. A vanilla Run would
        // preview the historic arena damage and focus bonus.
        flight::beginAct(*u.preview);
    }
    u.preview->charm=saved?u.lobby.savedCharm:u.charm;
    u.preview->gear=saved?u.lobby.savedGear:u.collection.rack.kit(k);
    return *u.preview;
}
void powerPreview(int k,bool party){
    powerPage(previewRun(k,party));
}
void inspectButton(float x,float y,float w,bool compact=false){
    const auto* caption=compact?lang(TEXT("P   Powers"),TEXT("P   Pouvoirs")):
        lang(TEXT("P    Power details"),TEXT("P    Fiche des pouvoirs"));
    if(link(x,y,w,caption)||u.key==EKeys::P){
        u.preview.Reset();u.inspectPowers=true;u.powerNumbers=false;u.showArts=false;
        u.sound=2;
    }
}
void inspectPage(){
    const bool online=u.page==Page::Play;
    const bool live=online||(u.page==Page::Guide&&u.back==Page::Pause);
    const bool group=u.page==Page::Company||u.page==Page::Lobby;
    const int k=live?r.pilot:group?(u.lobby.resume?u.lobby.savedPilot:u.lobby.pilot):u.page==Page::Guide?u.guideHero:u.focus;
    backdrop();
    top(lang(TEXT("Power details"),TEXT("Fiche des pouvoirs")),false);
    label(fr(flight::Pilots[k].name),1504,70,25,jade,1,920);
    if(live){
        if(online)label(lang(TEXT("Combat continues online"),TEXT("Le combat continue en ligne")),1504,155,26,amber,1,501);
        powerPage(r);
    }else powerPreview(k,group);
    if(back()||u.key==EKeys::P){u.inspectPowers=false;u.sound=2;}
}
