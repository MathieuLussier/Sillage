const Text Calls[NPilots][4]={
    {
        {"Gardien du seuil","Rempart donne 32 de Bouclier. Récupérez 2 PV par tir renvoyé par Danse d’acier et à la parade (une fois par seconde)."},
        {"Lame tempête","Tirez 8 lames à l’Esquive et 1 toutes les 3 frappes. Chacune inflige 42 dégâts. Avec Rempart, la Foudre frappe jusqu’à 5 fois pour 55 dégâts par impact."},
        {"Mur de serments","Rempart réarme l’Esquive et donne 12 de Bouclier supplémentaires à vous et aux alliés à 5 m."},
        {"Coup de bouclier","Rempart rend 6 PV, inflige 45 dégâts sur 5 m et repousse les ennemis mineurs."},
    },
    {
        {"Montagne","Aimant de fer donne 18 de Bouclier et applique Givre 3 s à l’impact. Le tir lourd donne 5 de Bouclier au lieu de 2."},
        {"Marteau du volcan","Chaque impact de Fendeterre applique Brûlure 4 s. Aimant de fer inflige 160 dégâts au lieu de 60."},
        {"Faille magnétique","Le tir lourd attire le premier ennemi touché, sauf les boss. Aimant de fer réarme l’Esquive et donne 9 de Bouclier."},
        {"Enclume vivante","Avec Aimant de fer, la Foudre frappe jusqu’à 5 fois pour 48 dégâts par impact."},
    },
    {
        {"Œil du faucon","Éventail tire 5 flèches groupées de 96 dégâts. Vos Coups critiques infligent 30 % de dégâts en plus."},
        {"Vent sauvage","Tirez en cercle 18 flèches avec Éventail et 8 à l’Esquive. La première traversée de la flèche centrale en tire 2 de côté. Chacune inflige 32 dégâts."},
        {"Volée croisée","Éventail tire aussi 8 flèches de 34 dégâts en cercle et réarme l’Esquive."},
        {"Chasse glacée","Avant le tir, Éventail applique Givre 2 s aux ennemis à 7 m de vous."},
    },
    {
        {"Tisseuse d’éclairs","À l’arrivée de Pas astral, la Foudre frappe jusqu’à 5 fois pour 60 dégâts par impact. Foudre vive gagne 5 impacts et inflige 72 dégâts par impact."},
        {"Miroir astral","Pas astral donne 16 de Bouclier. Foudre vive réarme l’Esquive, inflige 48 dégâts et applique Givre 2 s sur 8 m."},
        {"Flux de mana","Foudre vive réduit la recharge de Pas astral de 3 s et donne 12 de Bouclier. Gagnez 1 de Bouclier par paire d’orbes."},
        {"Orage scellé","Attirez les ennemis mineurs à 6 m vers vous avant Foudre vive et à 2,5 m vers l’impact de chaque paire d’orbes."},
    },
    {
        {"Hospitalier","Grâce rend 32 PV sur 12 m. Dans le halo, chaque pulsation d’Aube sacrée vous rend 3 PV de plus."},
        {"Inquisiteur","Grâce inflige 140 dégâts sur 8 m. Vous infligez 25 % de dégâts en plus aux cibles en feu."},
        {"Vigile solaire","Grâce applique Brûlure 4 s sur 6 m et donne 10 de Bouclier à vous et aux alliés à 5 m. Chaque explosion du marteau vous en donne 2."},
        {"Sceau du pèlerin","Grâce réarme l’Esquive et réduit la recharge d’Aube sacrée de 3 s."},
    },
    {
        {"Saigneur","Festin rouge rend 2 PV de plus par cible distincte, jusqu’à 8 cibles. Frappez au moins 3 ennemis en un coup pour récupérer 2 PV."},
        {"Brise-monde","Soif de sang inflige 180 dégâts sur 8 m et repousse les ennemis mineurs. Le dernier coup de Festin rouge inflige le double de dégâts."},
        {"Rage de la meute","Soif de sang donne Hâte 6 s et réduit la recharge de Festin rouge de 1 s, ou de 3 s sous 50 % de PV."},
        {"Défi du géant","Soif de sang attire les ennemis mineurs à 7 m. Sous 50 % des PV, il donne aussi 16 de Bouclier et la première frappe de chaque paire attire les ennemis mineurs."},
    },
    {
        {"Hiver éternel","Fracture applique Givre 4 s à l’impact. L’Esquive inflige 24 dégâts et Givre 2 s sur 5 m. Le Givre du trident dure 1 s de plus."},
        {"Glace fragile","Fracture inflige 290 dégâts aux cibles givrées. Chaque élimination réduit sa recharge de 0,3 s."},
        {"Miroir de givre","Fracture donne 3 de Bouclier de plus par ennemi givré à 8 m, jusqu’à 18, et réarme l’Esquive."},
        {"Aurore boréale","Avant les dégâts, Fracture applique Givre 2 s sur 5 m et votre éclat central applique Givre à sa cible."},
    },
    {
        {"Veuve rouge","Sentence rend 4 PV par cible marquée touchée, jusqu’à 20 PV. Récupérez 1 PV par élimination."},
        {"Exécutrice","Sentence porte à 10 m et inflige 480 dégâts aux cibles marquées, Marque comprise. L’Esquive applique Marque 4 s sur 5 m."},
        {"Moisson du voile","Avant les dégâts, Sentence applique Marque 3 s sur 6 m. À l’aller, la lame applique Marque 3 s après chaque impact."},
        {"Passage des ombres","Sentence donne Invulnérabilité pendant 0,8 s et réarme l’Esquive."},
    },
    {
        {"Seigneur des os","Légion funèbre lève 5 Squelettes. Ossuaire les préserve et inflige 75 dégâts autour de chacun sans vous soigner."},
        {"Moissonneur","Ossuaire inflige 260 dégâts et rend 9 PV par sacrifice. Sans Squelette, infligez 160 dégâts autour de vous. Une élimination par le trait central rend 1 PV."},
        {"Seconde sépulture","Après un sacrifice, Ossuaire lève 1 Squelette pour 4 s et réduit la recharge de Légion funèbre de 2 s. Le trait central rebondit à chaque élimination."},
        {"Reliquaire d’os","Chaque Squelette sacrifié par Ossuaire donne 5 de Bouclier à vous et aux alliés à 5 m de vous."},
    },
};
