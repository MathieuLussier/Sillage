const Text Paths[][3]={
{
    {"Ouragan","Six frappes au lieu de quatre sur la même durée."},
    {"Égide solaire","Chaque projectile renvoyé donne 3 de bouclier."},
    {"Force des marées","Chaque frappe attire les ennemis ordinaires vers vous."}
},
{
    {"Glacier","La faille glace chaque cible pendant 3 s."},
    {"Bouche du volcan","La dernière explosion double ses dégâts."},
    {"Séisme","La faille s’élargit de 55 % et repousse deux fois plus fort."}
},
{
    {"Flèches de braise","Les volées embrasent les cibles pendant 4 s."},
    {"Déluge","Huit volées sur deux secondes au lieu de cinq."},
    {"Braconnière","Les volées volent 2 PV à chaque nouvelle cible, jusqu’à 12 PV."}
},
{
    {"Rémanence","Une deuxième déchirure frappe juste avant la fin du pouvoir."},
    {"Éclat du néant","La traversée inflige 65 % de dégâts en plus."},
    {"Refuge astral","Chaque traversée rend 9 PV et prolonge l’invulnérabilité à 1 s."}
},
{
    {"Soleil errant","Le sanctuaire suit vos pas pendant toute sa durée."},
    {"Source de vie","Chaque onde rend 6 PV et 6 de bouclier dans le halo."},
    {"Midi ardent","La dernière onde inflige quatre fois ses dégâts."}
},
{{"Carnage","Huit frappes en deux secondes."},
 {"Voracité","Chaque nouvelle victime rend 4 PV au lieu de 2."},
 {"Exécution","La dernière frappe inflige le triple de dégâts."}},
{{"Banquise","Le rayon du blizzard augmente de 40 %."},
 {"Grêle","Le blizzard frappe six fois."},
 {"Miroir de gel","Chaque bourrasque vous donne 4 de bouclier."}},
{{"Abîme","La dernière pulsation double ses dégâts."},
 {"Entraves","Les victimes sont marquées pendant 4 s."},
 {"Tribut","La faille rend 3 PV par cible unique, jusqu’à six cibles."}},
{{"Garde éternelle","Les squelettes durent 16 s."},{"Os tranchants","Les squelettes infligent 50 % de dégâts en plus."},{"Dîme de sang","Chaque coup de squelette vous rend 1 PV."}}
};
const Text Gear[]={
    {"Aucun objet","Vainquez un capitaine pour obtenir un premier choix."},
    {"Croc de lune","Les frappes critiques de votre arme infligent 35 % de dégâts en plus."},
    {"Comète","Une esquive libère trois étoiles guidées de puissance 32."},
    {"Sablier du roi","Les éliminations réduisent la recharge du pouvoir de 0,08 s chacune."},
    {"Tison sacré","Les coups de votre arme et ses projectiles embrasent pour 4 s."},
    {"Arc de l’orage","Chaque attaque lance un éclair de 14 dégâts qui rebondit une fois."},
    {"Pavois du veilleur","Les dégâts reçus diminuent de 18 %."},
    {"Cotte de givre","Quand on vous touche, une onde de givre frappe à 6 m."},
    {"Ailes du vent","Déplacement accéléré de 18 %. Recharge de l’esquive réduite de 20 %."},
    {"Ronces royales","Chaque coup reçu inflige 90 dégâts autour de vous à 5 m."},
    {"Calice écarlate","Toutes les 12 éliminations, récupérez 4 PV."},
    {"Feu de camp","Gardez vos deux objets et récupérez 25 PV."}
};
const Text Roots[]={
    {"Précision","+5 points de chance de critique de l’arme."},
    {"Vigueur","+12 PV maximum au départ."},
    {"Concentration","Recharge du pouvoir réduite de 8 %."}
};
const Text Crowns[][3]={
{
    {"Taille croisée","Les coups de lame infligent 25 % de dégâts en plus."},
    {"Garde haute","Chaque tir paré par la lame rend 1 de bouclier."},
    {"Grand cercle","Le rayon de la danse augmente de 20 %."}
},
{
    {"Fendoir","La hache gagne 0,7 m de portée."},
    {"Peau de fer","Frapper trois ennemis rend 7 de bouclier au lieu de 3."},
    {"Rupture","Toutes les éruptions infligent 20 % de dégâts en plus."}
},
{
    {"Pointe d’argent","Les flèches traversent deux ennemis de plus."},
    {"Pas léger","Chaque esquive donne 3 de bouclier."},
    {"Racines profondes","Le rayon des volées augmente de 25 %."}
},
{
    {"Orbe jumeau","Tirez un orbe supplémentaire par attaque."},
    {"Voile stellaire","Chaque traversée donne 8 de bouclier."},
    {"Zénith","La portée de la traversée passe de 11 à 15 m."}
},
{
    {"Marteau solaire","Chaque coup de marteau inflige 30 % de dégâts en plus."},
    {"Reliquaire","Chaque onde du sanctuaire donne 3 de bouclier en plus."},
    {"Clarté","Le rayon du sanctuaire augmente de 20 %."}
},
{{"Arme des anciens","Dégâts de l’arme augmentés de 15 %."},
 {"Souffle neuf","Chaque esquive rend 2 PV."},
 {"Sang royal","Dégâts du pouvoir augmentés de 20 %."}},
{{"Arme des anciens","Dégâts de l’arme augmentés de 15 %."},
 {"Souffle neuf","Chaque esquive rend 2 PV."},
 {"Sang royal","Dégâts du pouvoir augmentés de 20 %."}},
{{"Arme des anciens","Dégâts de l’arme augmentés de 15 %."},
 {"Souffle neuf","Chaque esquive rend 2 PV."},
 {"Sang royal","Dégâts du pouvoir augmentés de 20 %."}},
{{"Arme des anciens","Dégâts de l’arme augmentés de 15 %."},{"Souffle neuf","Chaque esquive rend 2 PV."},{"Sang royal","Dégâts du pouvoir augmentés de 20 %."}}
};
const Text Sites[]={
    {"Bois protecteur","Traversez les arbres runiques pour vous soigner de 4 PV."},
    {"Bastions","Les bastions vous rendent 8 de bouclier."},
    {"Portes de cendre","Les portes retirent 2 s à la recharge du pouvoir."},
    {"Stèles du gel","Les stèles libèrent une onde de givre à 6 m."},
    {"Enclumes","Les enclumes accélèrent vos attaques pendant 3 s."}
};
const Text Creatures[]={
    {"Poursuite","Avance tout droit. Rassemblez le groupe et frappez en arc."},
    {"Charge","Esquivez de côté dès que la lance se fixe."},
    {"Tir simple","Tournez autour de lui ou interposez un pilier."},
    {"Division","Laissez une issue avant le coup fatal. Les petits puisent dans la vague."},
    {"Meute","Rapide et fragile. Éliminez les flancs avant de reculer."},
    {"Garde frontale","Les projectiles perdent 52 % de leurs dégâts. Glacez ou embrasez le garde."},
    {"Nuée","Peu de vie. Une attaque de zone ouvre un passage."},
    {"Invocation","Invoque des rats tant que des renforts restent disponibles."},
    {"Rayon","Quittez le trait rouge avant son déclenchement."},
    {"Salve","Trois tirs en éventail. Gardez vos distances pour passer entre eux."},
    {"Mine","Attirez-le hors de sa mine avant l’explosion."},
    {"Maléfice","Après son approche elle reste immobile. Quittez le cercle sous vos pieds."},
    {"Interception","Anticipe votre course. Changez de direction pendant la charge."},
    {"Étoile","Sept projectiles rayonnent autour de lui. Éloignez-vous pour ouvrir les angles."},
    {"Attraction","Le tourbillon attire. Une esquive interrompt son emprise."},
    {"Lames jumelles","Tenez le centre entre les rayons. Après la transition, surveillez les charges."},
    {"Marche de pierre","Ses mines explosent en chaîne. Sortez de leur axe."},
    {"Cri spectral","Traversez la couronne de projectiles avant que le vortex ne se referme."},
    {"Déferlement","Quittez le grand cercle et laissez passer les renforts."},
    {"Moisson","Esquivez en diagonale pour éviter les deux tirs qui encadrent sa charge."},
    {"Cortège funèbre","Ses runes éclatent par vagues. Revenez sur une rune déjà éteinte."},
    {"Trois gueules","Évitez la jonction des rayons. Un angle libre s’ouvre à distance."},
    {"Litanie","Les mines forment un anneau. Tenez le centre ou esquivez vers l’extérieur."},
    {"Souffle ardent","L’attraction précède le souffle. Gardez une esquive pour sortir du piège."},
    {"Jugement","Évitez le premier impact puis revenez entre les deux fronts."}
};
