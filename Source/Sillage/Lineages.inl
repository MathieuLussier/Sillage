// Two normal and two rare cards per hero. The bilingual UI uses these same rank totals.
const ArtDef Arts[NPilots][ClassCards]={
    {
        {{"Acier miroir","Parade ou Maj libère une onde de {n} dégâts sur 4 m. Délai 1 s."},{38,65,105}},
        {{"Chemin de lames","Esquivez pour laisser trois lames. Chacune frappe après 0,6 s pour {n} dégâts."},{24,42,68}},
        {{"Bastion mobile","Le pouvoir marque les ennemis à 6 m pendant 3 s. Gagnez {n} de bouclier par cible, cinq au plus."},{3,5,8}},
        {{"Serment du tonnerre","Maj lance {n} éclairs de 45 dégâts. Vos éclairs marquent 2 s et peuvent activer Conducteur."},{4,7,11}},
    },
    {
        {{"Contrecoup","Les coups de hache projettent une onde de {n} dégâts sur 3 m derrière la cible. Délai 0,6 s."},{28,52,90}},
        {{"Soufflet de forge","Fendeterre consomme jusqu’à 12 de bouclier. Dernier impact +{n} dégâts, plus 6 par point."},{60,110,180}},
        {{"Magnétite","L’esquive attire les ennemis ordinaires sur {n} m et les marque 2 s."},{5,7,10}},
        {{"Faille jumelle","Après 0,8 s, Maj frappe à nouveau sur 6 m. {n} dégâts et Brûlure pendant 2 s."},{85,155,250}},
    },
    {
        {{"Œil du guet","Au-delà de 7 m, vos projectiles infligent +{n} % de dégâts."},{28,48,78}},
        {{"Battue","Le pouvoir attire la horde depuis {n} m vers le centre de la première volée."},{7,9,12}},
        {{"Piège givrant","L’esquive pose un piège. Après 0,6 s, il inflige {n} dégâts et givre 2 s sur 4 m."},{44,86,135}},
        {{"Curée","Tuer une cible marquée givre sur 3 m pendant 2 s et libère {n} flèches de 24 dégâts. Délai 0,5 s."},{5,8,12}},
    },
    {
        {{"Relais astral","À l’arrivée du saut, la foudre frappe jusqu’à {n} fois pour 34 dégâts."},{3,5,8}},
        {{"Reflet astral","Le point de départ du saut explose après 0,8 s. {n} dégâts sur 5 m."},{72,130,215}},
        {{"Courant d’air","Esquiver lance {n} éclairs de 29 dégâts depuis votre point de départ."},{3,5,8}},
        {{"Arc polaire","Vos éclairs appliquent Givre pendant {n} s et Marque pendant 2 s."},{2,4,6}},
    },
    {
        {{"Grâce débordante","Convertissez {n} % de vos soins excédentaires en bouclier, jusqu’à 60."},{40,70,100}},
        {{"Chemin des braises","L’esquive laisse trois foyers. Après 0,6 s, chacun inflige {n} dégâts et embrase 3 s sur 2,5 m."},{22,38,62}},
        {{"Consécration solaire","Maj embrase et marque les ennemis sur {n} m pendant 4 s."},{7,10,14}},
        {{"Pèlerin du jour","Hors du halo ou en marchant avec Soleil errant, chaque onde inflige {n} dégâts et marque 2 s sur 5 m autour de vous."},{58,100,170}},
    },
    {
        {{"Fureur tenace","Sous 50 % de PV, une frappe de mêlée rend {n} de bouclier. Délai 1 s."},{4,7,11}},
        {{"Duel sanglant","Frappes de mêlée sur la même cible en 2 s. +{n} % par répétition, trois cumuls."},{15,26,40}},
        {{"Soif du loup","Maj rend {n} PV et déclenche une onde de 85 dégâts sur 5 m."},{12,21,33}},
        {{"Charge cramoisie","Au départ de l’esquive, {n} dégâts sur 4 m et Brûlure de 2 s. Dégâts doublés sous 35 % de PV."},{45,75,120}},
    },
    {
        {{"Prisme vivant","Votre blizzard pose un cristal et un autre par tir dissipé, quatre au plus. Après 1 s, chacun givre 2 s et inflige {n} dégâts sur 3 m."},{38,70,112}},
        {{"Avalanche","Fracture trace une ligne de glace de 15 m vers votre cible. Elle inflige {n} dégâts et givre 3 s."},{65,115,190}},
        {{"Cœur de glacier","Fracture donne {n} de bouclier en plus par cible givrée à 10 m, jusqu’à six cibles."},{3,5,8}},
        {{"Sillage de grêle","L’esquive laisse 3 cristaux. Après 0,6 s, chacun inflige {n} dégâts, Givre et Marque sur 3 m pendant 2 s."},{34,54,88}},
    },
    {
        {{"Fil des âmes","Vos coups de faux transmettent {n} dégâts à une autre cible sur 8 m. Délai 0,35 s."},{30,54,90}},
        {{"Passeuse","À chaque élimination, marquez l’ennemi le plus proche de la victime à 10 m pendant {n} s."},{3,5,8}},
        {{"Moisson pâle","Maj rend {n} PV par cible marquée sur 8 m, jusqu’à cinq cibles."},{3,5,8}},
        {{"Porte du voile","L’esquive marque sur 6 m pendant 2 s. Après 0,6 s, le portail inflige {n} dégâts et givre 2 s sur 4 m."},{55,95,155}},
    },
    {
        {{"Gardien du charnier","Vos victimes et vos invocations laissent des os pendant 8 s. Ramassez-les pour {n} de bouclier."},{4,7,11}},
        {{"Guet funèbre","Vos victimes et invocations laissent des os. Maj les fait exploser sur 4 m pour {n} dégâts."},{68,118,185}},
        {{"Bannière des morts","Chaque invocation marque les ennemis à 9 m pendant 3 s et donne {n} de bouclier par squelette levé."},{4,7,11}},
        {{"Dette des morts","Même sans squelette, Maj givre 2 s sur 5 m et lance {n} esprits de 35 dégâts autour de vous."},{8,13,20}},
    },
};
