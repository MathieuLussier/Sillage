# Sillage

**2.0.0-alpha.37.4** · Campagne · Windows · Solo et coopération de 2 à 4 joueurs

Cette copie publique permet de relire le code et de tester les transitions de campagne au banc. Pour examiner les changements depuis la [1.11.0](https://github.com/MathieuLussier/Sillage/tree/v1.11.0), consulter le [différentiel de l’alpha](https://github.com/MathieuLussier/Sillage/compare/v1.11.0...v2.0.0-alpha.37.4).

## Suivre une partie dans le code

| Question | Points d’entrée |
| --- | --- |
| Où peut-on marcher et comment les détours sont-ils dessinés ? | [Act.h](Source/Sillage/Act.h), [Trail.inl](Source/Sillage/Trail.inl), [Marches.inl](Source/Sillage/Marches.inl) |
| Qui déclenche les rencontres et applique les dégâts ? | [MarchCombat.inl](Source/Sillage/MarchCombat.inl), [Flight.cpp](Source/Sillage/Flight.cpp), [Flight.h](Source/Sillage/Flight.h) |
| Comment les équipements et passifs interagissent-ils ? | [Arsenal.inl](Source/Sillage/Arsenal.inl), [Resonance.inl](Source/Sillage/Resonance.inl), [ResonantCombat.inl](Source/Sillage/ResonantCombat.inl) |
| Qui choisit pendant une pause de groupe et quand le combat reprend-il ? | [Flight.h](Source/Sillage/Flight.h), [Team.inl](Source/Sillage/Team.inl), [Session.inl](Source/Sillage/Session.inl), [PickUI.inl](Source/Sillage/PickUI.inl) |
| Comment les salons, la réplication et la reconnexion fonctionnent-ils ? | [Directory.inl](Source/Sillage/Directory.inl), [CompanyNet.inl](Source/Sillage/CompanyNet.inl), [Party.inl](Source/Sillage/Party.inl), [Timeline.inl](Source/Sillage/Timeline.inl) |
| Comment la progression traverse-t-elle une halte ? | [Campaign.h](Source/Sillage/Campaign.h), [Campaign.inl](Source/Sillage/Campaign.inl), [HaltControl.inl](Source/Sillage/HaltControl.inl) |
| Comment retrouver les pouvoirs et les rangs choisis ? | [BuildJournal.inl](Source/Sillage/BuildJournal.inl), [HaltUI.inl](Source/Sillage/HaltUI.inl) |
| Comment un reçu est-il rattaché à son propriétaire ? | [Deliveries.h](Source/Sillage/Deliveries.h), [Deliveries.inl](Source/Sillage/Deliveries.inl) |
| Quand le butin est-il acquis et comment reprendre une partie ? | [SkyMode.cpp](Source/Sillage/SkyMode.cpp), [Ledger.h](Source/Sillage/Ledger.h), [Checkpoint.inl](Source/Sillage/Checkpoint.inl) |

L’hôte simule la partie à 60 Hz et valide les actions des joueurs. L’XP est commune. Les choix et les trouvailles appartiennent à chaque joueur. Terminer l’acte permet de conserver les pièces ramassées. Chaque joueur peut déposer et reprendre ses propres pièces pendant l’acte.

## Alpha.37.4 · Signaux des gardiens

Les douze gardiens ont chacun 36 effets retravaillés. Les souffles, les appels et les chocs donnent à chacun son propre timbre. Les fenêtres d’esquive, les musiques et les réglages de volume restent inchangés. Les effets sont inclus dans la version Windows. [Changements dans les sources](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.37.3...v2.0.0-alpha.37.4).

## Alpha.37.3 · Douze voix de gardiens

Les douze gardiens des quatre actes reçoivent chacun 36 nouveaux effets. Souffles, mouvements et matières distinguent les gestes avant le choc. Les temps d’esquive, les musiques et les réglages de volume restent inchangés. [Sources et tests modifiés](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.37.2...v2.0.0-alpha.37.3).

## Alpha.37.2 · Timbre des gardiens

Les coups, cris et souffles des douze gardiens ont des aigus plus doux. Les résonances métalliques s’estompent après l’attaque. Les signaux d’esquive gardent un début plus net. Le réglage concerne uniquement les effets des gardiens de campagne. [Sources et tests modifiés](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.37.1...v2.0.0-alpha.37.2).

## Alpha.37.1 · Alertes et retour de la musique

Les appels graves du premier gardien du quatrième acte ressortent davantage pendant le duel. Quand les coups s’enchaînent, les réactions du gardien s’atténuent pour laisser entendre les impacts. La musique reprend son niveau en 200 ms après chaque alerte. Les fenêtres d’esquive et le protocole 20371 restent identiques. [Sources et tests modifiés](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.37...v2.0.0-alpha.37.1).

## Alpha.37 · Neuf couples du IV

Chaque acte propose trois régions et trois gardiens indépendants. Les 36 combinaisons conduisent à une aventure de quatre actes, trois haltes et quatre dépôts.

Le protocole 20371 et le répertoire de salons distinguent les versions qui proposent des tirages différents. Le carnet v29 et la reprise 2014 restent lisibles. [Sources et tests modifiés](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.36...v2.0.0-alpha.37).

## Alpha.36 · Neuf couples du III

Au III, les trois gardiens peuvent chacun apparaître dans les trois régions. Les avertissements des attaques restent prioritaires quand les effets se superposent.

Le protocole 20361 et le répertoire de salons distinguent les versions qui proposent des tirages différents. Le carnet v29 et la reprise 2014 restent lisibles. [Sources et tests modifiés](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.35...v2.0.0-alpha.36).

## Alpha.35 · Neuf couples du II

Les trois régions du II accueillent chacune trois gardiens possibles. Le détour et son retour restent attachés à la même carte.

Le protocole 20351 et le répertoire de salons distinguent les versions qui proposent des tirages différents. Le carnet v29 et la reprise 2014 restent lisibles. [Sources et tests modifiés](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.34...v2.0.0-alpha.35).

## Alpha.34 · Neuf couples du I

Les trois gardiens du I peuvent chacun apparaître sur les trois terrains de départ. Les premiers indices permettent de préparer la rencontre.

Le protocole 20341 et le répertoire de salons distinguent les versions qui proposent des tirages différents. Le carnet v29 et la reprise 2014 restent lisibles. [Sources et tests modifiés](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.33...v2.0.0-alpha.34).

## Alpha.33 · Deuxième tirage du IV

Le deuxième tirage du IV complète les quatre paires de variantes. La préparation reste accessible aux trois haltes.

Le protocole 20331 et le répertoire de salons distinguent les versions qui proposent des tirages différents. Le carnet v29 et la reprise 2014 restent lisibles. [Sources et tests modifiés](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.32...v2.0.0-alpha.33).

## Alpha.32 · Deuxième tirage du III

Le deuxième tirage du III ajoute une région et un gardien. Une reprise après le II retrouve la progression et les choix du groupe.

Le protocole 20321 et le répertoire de salons distinguent les versions qui proposent des tirages différents. Le carnet v29 et la reprise 2014 restent lisibles. [Sources et tests modifiés](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.31...v2.0.0-alpha.32).

## Alpha.31 · Deuxième tirage du II

Le deuxième tirage du II ajoute une région et un gardien. La carte permet de situer les autres joueurs lorsque le groupe se sépare.

Le protocole 20311 et le répertoire de salons distinguent les versions qui proposent des tirages différents. Le carnet v29 et la reprise 2014 restent lisibles. [Sources et tests modifiés](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.30...v2.0.0-alpha.31).

## Alpha.30 · Deuxième tirage du I

Sur un même terrain du I, les signes rencontrés sur le chemin dépendent du gardien tiré indépendamment du terrain.

Le protocole 20301 et le répertoire de salons distinguent les versions qui proposent des tirages différents. Le carnet v29 et la reprise 2014 restent lisibles. [Sources et tests modifiés](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.29...v2.0.0-alpha.30).

## Alpha.29 · Les quatre actes

Les trois haltes séparent désormais quatre actes. La victoire intervient après le dernier dépôt personnel du IV. La partie suivante repart avec les acquis permanents du coffre et un nouveau choix de pouvoirs.

Le protocole 20290 et le répertoire de salons distinguent les versions qui proposent des tirages différents. Le carnet v29 et la reprise 2014 restent lisibles. [Sources et tests modifiés](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.28...v2.0.0-alpha.29).

## Alpha.28 · Du II au III

Après la deuxième halte, la même partie continue au III. Les pièces des deux premiers dépôts restent au coffre en cas de défaite ou d’abandon dans le III. La troisième halte est la limite provisoire.

Le protocole 20280 et le répertoire de salons distinguent les versions qui proposent des tirages différents. Le carnet v29 et la reprise 2014 restent lisibles. [Sources et tests modifiés](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.27...v2.0.0-alpha.28).

## Alpha.27 · Du I au II

Une aventure suspendue à la première halte peut continuer dans le II. Équiper une pièce et confirmer un talent à la halte met à jour la tenue avant le premier combat. La deuxième halte termine provisoirement ce parcours.

Le protocole 20270 et le répertoire de salons distinguent les versions qui proposent des tirages différents. Le carnet v29 et la reprise 2014 restent lisibles. [Sources et tests modifiés](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.26...v2.0.0-alpha.27).

## Alpha.26 · Première halte

Depuis le 21 décembre 2026, la campagne est prévue pour quatre actes. Cette étape conserve les trois terrains du I et s’arrête à sa première halte. Le héros peut comparer les objets du coffre, préparer sa tenue pour l’acte suivant, modifier ses talents ou reprendre plus tard. Le journal distingue les choix acquis et les bonus portés. La tenue reste fixe pendant chaque acte. Seul le quatrième acte peut donner la victoire finale.

[Campaign](QA/Campaign.cpp) exerce des états de transition ciblés. [Journey](QA/Journey.ps1) utilise les actions du menu et des profils d’essai isolés. [JourneyCohort](QA/JourneyCohort.py) distingue une étude privée des quatre traversées sur un même paquet Windows. Les lecteurs de traces dépendent des enregistrements et des mesures du studio. Le contrôle des paquets utilise aussi les outils privés de production. Le [banc des signaux](QA/ChapterCues.cpp) et [son en-tête](QA/ChapterCues.h) vérifient les déclenchements en silence. Le [mixeur stéréo](Source/Sillage/ChapterMix.h) utilise les [signaux de campagne](Source/Sillage/CampaignCues.h). La vérification du mix nécessite les banques privées.

Protocole réseau 20260. La reprise 2014 lit aussi 2013, 2012, 2011, 2010, 2009, 2008, 2007 et 2005. Le carnet v29 utilise Carnet6. Il lit les anciennes banques v28, v27, v26, v25, v24, v23, v22 et v21. L’import direct v20 conserve la remise à zéro des pièces de l’alpha.7.

## Alpha.25 · Les trois terrains de l’acte I

La carte est tirée au départ de chaque nouvelle partie. Une reprise garde la même carte et les réglages associés. Les PV des ennemis et des boss, les dégâts reçus, la fréquence des assauts et la taille des patrouilles commencent respectivement à 120, 90, 130, 120 et 180 %. F8 permet de modifier ces valeurs. Les donjons reçoivent des renforts plus nombreux. Les mini-boss appellent des gardes jusqu’à leur défaite. Les conseils en combat sont silencieux et se relisent dans le guide avec F2.

[Alpha25](QA/Alpha25.cpp) vérifie les tirages, les chasses et les deux donjons à un, deux, trois et quatre sièges. Le mode `./QA/CombatCheck.ps1 -Suite FirstAct -ArgsTest crossings` compare les choix de compétence des duos.

## Alpha.24 · Trois terrains à comparer

À l’accueil, 1, 2 et 3 sélectionnent la forêt, les marais ou la région mixte pour la prochaine partie. L’hôte choisit pour le groupe. La reprise garde le terrain enregistré. Cette édition isole son carnet d’essai des sauvegardes habituelles.

Les trois compositions gardent les objectifs du plan 101. [Géographie](Source/Sillage/Crossing.inl), [navigation](Source/Sillage/CrossingPaths.inl), [contacts](Source/Sillage/Buildings.inl), [carte et découverte](Source/Sillage/FieldUI.inl). Comparer les contacts, les diagonales et les accès avec `./QA/CombatCheck.ps1 -Suite Crossing`. Le banc [Crossing](QA/Crossing.cpp) inclut le terrain témoin. La version inclut aussi les changements de combat développés en alpha.23.

## Alpha.23 · Choisir ensemble et combattre à portée

[Comparer avec l’alpha.22](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.22...v2.0.0-alpha.37.4). En coopération, les bonus de quête annexe, de mini-boss et de donjon suspendent le combat. Seuls les bénéficiaires choisissent, avec un maximum de 45 secondes par offre. Le [banc Alpha23](QA/Alpha23.cpp) teste aussi la portée aller de la faux, le bouclier du Pas astral, l’attraction vers les Squelettes et les déplacements ennemis. Les ennemis se déplacent 10 % plus vite. Le Roi-liche a 5 % de PV en moins et inflige 10 % de dégâts en plus.

Depuis PowerShell 7 avec les outils C++ de Visual Studio 2022, lancer `./QA/CombatCheck.ps1 -Suite Alpha23`, puis Council, Earned et OmegaEdges.

## Alpha.22 · Préparer son héros et choisir son butin

[Comparer avec l’alpha.21](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.21...v2.0.0-alpha.22). Le [banc Alpha22](QA/Alpha22.cpp) exerce les neuf classes, les sceaux de branche, les quatre modes du mannequin, le démontage et la portée. Le panneau des [sceaux](Source/Sillage/HeroSeals.inl) utilise les points et préréglages du héros. Le [salon](Source/Sillage/RoomMenus.inl) sépare le choix personnel des places distantes. Les dépôts de butin restent propres au joueur. Le protocole passe à 20220.

Depuis PowerShell 7 avec les outils C++ de Visual Studio 2022, lancer `./QA/CombatCheck.ps1 -Suite Alpha22`, puis les suites Earned, Council, Arsenal17 et Foundry. Le modèle de groupe de FirstAct prend systématiquement la première offre. À trois, ses défaites demandent un contrôle de difficulté avec des joueurs.

## Alpha.21 · Les neuf héros et les choix de progression

[Comparer avec l’alpha.20.3](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.20.3...v2.0.0-alpha.37.4). Les règles des armes se lisent dans [WeaponRhythm](Source/Sillage/WeaponRhythm.inl) et [WeaponCombat](Source/Sillage/WeaponCombat.inl). [Rulebook](Tools/Rulebook.py) produit les tables des deux langues, les définitions et les affinités de classe. La [fiche de partie](Source/Sillage/RunSheet.inl) et les [propositions](Source/Sillage/PickUI.inl) décrivent le prochain effet selon le héros et le rang. Le choix reste individuel.

[OmegaRules](QA/OmegaRules.cpp) isole les conditions de résolution. [OmegaLinks](QA/OmegaLinks.cpp) vérifie les affinités des tirages. [OmegaEdges](QA/OmegaEdges.cpp) fait varier séparément les deux cartes de chaque association dans les fonctions de combat et compare les neuf couples de rangs. [OmegaRuns](QA/OmegaRuns.cpp) suit les choix du même pilote sur plusieurs graines. Le paramètre `2:slow:proof` joue deux séries par orientation et mesure ce qui change en retirant un effet acquis. Un écart indique que cet effet a servi, même s’il a parfois nui à la partie. Ces essais ne mesurent ni l’agrément ni la compréhension.

Les [neuf scènes indépendantes](Art/HeroSources.py) alimentent [HeroExport](Art/HeroExport.py), [HeroPortrait](Art/HeroPortrait.py) et le [contrôle de la banque](Art/HeroBank.py). Les scènes Blender, les études individuelles de construction, les textures et les relevés de cuisson restent dans le projet privé. [MotionSkin](Source/Sillage/MotionSkin.cpp) applique les gestes et les superpositions. Les [prises du salon et des menus](QA/HeroPortraits.py) demandent une version Windows complète.

## Alpha.20.3 · Signatures sonores et armurerie

[Comparer avec l’alpha.20.2](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.20.2...v2.0.0-alpha.20.3). Les commandes des neuf héros, les variantes du bestiaire et les sons de combat utilisent le [mixeur](Source/Sillage/Orchestre.h) et les [identifiants du bestiaire](Source/Sillage/BestiaryAudio.h). [Concert](Tools/Concert.py) produit les arrangements et accompagnements. [Soundscape](QA/Soundscape.py) contrôle les 310 fichiers et les 27 boucles. Les sources d’enregistrements, montages et ressources compilées sont privées. La vérification intégrale de la banque et le rendu du jeu demandent ces ressources locales.

Dans l’[armurerie](Source/Sillage/AtelierUI.inl), un clic sur une pièce équipée filtre le type sur toutes les pages et conserve la référence de la bonne copie. [MenuTour](Source/Sillage/MenuTour.inl) teste la comparaison, le retrait et le démontage par lot. [LobbyTrial](Source/Sillage/LobbyTrial.inl) vérifie les deux chemins de retour au salon.

## Correctif alpha.20.2

[Comparer avec l’alpha.20.1](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.20.1...v2.0.0-alpha.20.2). Le [carrousel](Source/Sillage/ChosenMenus.inl) et les [salons](Source/Sillage/RoomMenus.inl) partagent les commandes de préparation. Les [réglages](Source/Sillage/PreferencesUI.inl) utilisent un brouillon commun entre accueil et pause, avec application explicite. [MenuTour](Source/Sillage/MenuTour.inl) couvre la navigation avec des données de démonstration. Les scénarios réseau utilisent des processus séparés. Les ressources, captures et builds restent locaux.

## Correctif alpha.20.1

[Comparer avec l’alpha.20](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.20...v2.0.0-alpha.20.1). Les quatre accès directs de [l’accueil](Source/Sillage/BannerUI.inl) ouvrent les vues de [l’atelier](Source/Sillage/AtelierUI.inl). Les filtres projettent les cases de toutes les pages sans réordonner le coffre. Le [parcours de test](Source/Sillage/ActTrial.inl) couvre les allers-retours, un favori situé sur la deuxième page, le changement de héros et la facturation unique du sceau. Les images et le paquet Windows restent hors de ce dépôt.

## Alpha.20 · Équipement

La collection commune conserve chaque exemplaire avec ses propres traits. Les neuf classes ont chacune trois configurations d’équipement. Voir [la forge et les tirages](Source/Sillage/Foundry.inl), [les déclencheurs](Source/Sillage/Runes.inl), [les signatures](Source/Sillage/Starfall.inl) et [les contrôles](QA/Foundry.cpp). Exécuter `./QA/CombatCheck.ps1 -Suite Foundry` pour les tests hors moteur. Les illustrations et ressources du jeu restent locales.

## Correctif alpha.19.1

Les éclats des monstres sont personnels. Passez à 3,2 m pour les attirer sans interrompre votre course. Les récompenses d’objectif et de fin d’acte restent immédiates. Le cristal brut et ses icônes reprennent la même silhouette. Voir [le test des éclats](QA/GroundShards.cpp).

Les neuf héros gardent leurs armes, leurs couleurs et leurs ornements de classe quel que soit l’équipement. Les bonus et les objets portés restent actifs. Comparer les neuf captures de sélection de QA/ActOne.ps1 avec et sans -GearPortraits.

## Alpha.19 · Gestes et contacts

Les neuf héros ont des poses et des matières retravaillées. Les impacts visuels se regroupent par victime. Le mixage distingue le geste du joueur de celui d’un allié de même classe. Les temps d’action et les gains restent sous l’autorité de la simulation.

Vérifier `ContactMix`, `Playback`, `MotionScene` et `Legion` via `QA/CombatCheck.ps1`. Les mesures de rendu et du mixage nécessitent le jeu complet.

## Correctif alpha.18.1

Les [cartes](Source/Sillage/PickUI.inl) servent aux montées de niveau et aux bonus d’exploration. Le clic sur une carte sélectionne ou retire le choix. Le bouton **Confirmer** en bas à droite et Entrée valident la sélection. En coop, seul un passage de niveau suspend le combat. Chaque joueur peut masquer son bonus personnel avec Échap et le rouvrir avec Tab. En solo, F8 traite les clics même lorsque le combat attend le choix.

Rejouer les essais `Council`, `Discovery` et `Survey` avec `QA/CombatCheck.ps1`. Avec une installation Windows de même version, `QA/ActOne.ps1 -Mode Solo` vérifie les clics et le changement de niveau pendant F8. `QA/Coop.ps1 -Mode FenTrial -Render` teste la sélection, la relance et la validation sur les deux postes locaux.

## Explorer l’alpha.18

- Pour comparer les trajectoires des neuf héros à un, deux, trois et quatre joueurs, lancer `./QA/CombatCheck.ps1 -Suite CompareCombat`, puis le même test avec `-Source` vers `Source/Sillage` de l’alpha.17. Comparer les lignes qui commencent par un chiffre. [FigureStress](QA/FigureStress.cpp) mesure séparément le placement des valeurs à trois densités, sans le rendu du moteur.

- Les [chiffres](Source/Sillage/CombatFigures.h) suivent la cible et le joueur propriétaire. [Figures](QA/Figures.cpp) contrôle leur regroupement. Le [journal personnel](Source/Sillage/HistoryUI.inl) expose les événements reçus sur ce poste.
- Les [préférences locales](Source/Sillage/Readability.h) sont séparées des sauvegardes de parties. [FirstSteps](QA/FirstSteps.cpp) contrôle l’interruption des conseils et [Readouts18](QA/Readouts18.cpp) les variations de rang et d’équipement.
- Le projet continue de protéger les commandes, les gains et les choix individuels. Activer la simulation des retards dans les essais multijoueurs.

## Référence de départ

[Changements depuis l’alpha.17](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.17...v2.0.0-alpha.18). L’hôte attend les confirmations ou 45 secondes. Chaque joueur peut modifier sa sélection avant la résolution commune. Le bonus d’exploration reste personnel.

- Rejouer la file des choix avec `./QA/CombatCheck.ps1 -Suite Council`. Suivre [la simulation](Source/Sillage/Flight.h), [les messages de l’hôte](Source/Sillage/Session.inl) et [les cartes](Source/Sillage/PickUI.inl).
- Examiner [les configurations et le coffre](Source/Sillage/ArmoryTools.h) avec `./QA/CombatCheck.ps1 -Suite Arsenal17`. Les neuf héros disposent chacun de trois configurations de talents. Le fichier annexe `Talents.sav` conserve ces choix entre lancements.
- Comparer les 255 plans avec `./QA/CombatCheck.ps1 -Suite Wetlands`. Examiner [les rencontres](Source/Sillage/Encounters.inl) et [la carte](Source/Sillage/FieldUI.inl).
- Les [sons de combat](Tools/CombatAudio.py) alimentent [le mixeur](Source/Sillage/Orchestre.h). Les ressources audio et le jeu Windows restent dans le projet privé.

## Explorer l’alpha.17

[Changements depuis l’alpha.15](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.15...v2.0.0-alpha.17). Pour examiner le rendu, commencer par [MotionSkin](Source/Sillage/MotionSkin.cpp) et [WindStage](Source/Sillage/WindStage.cpp). Les clips de Blender, les matériaux et le contenu du jeu sont conservés dans le projet privé. Les tests de lecture réseau et le banc de mouvement sont sous QA.

## Explorer l’alpha.15

[Diff depuis l’alpha.14](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.14...v2.0.0-alpha.15). L’acte I propose six formations sur les deux rives, aux remparts et dans la crypte. Les neuf héros disposent d’une page de tactiques bilingue. Lire [Tactics](Source/Sillage/Tactics.inl) pour le placement, [Flight](Source/Sillage/Flight.cpp) pour les tirs et la garde, [WindStage](Source/Sillage/WindStage.cpp) pour les signaux. Les tirs sont décidés par l’hôte. Les répliques conservent l’axe pendant la préparation.

Exécuter `./QA/CombatCheck.ps1 -Suite Tactics` pour les scènes contrôlées et `./QA/CombatCheck.ps1 -Suite PracticeRuns -ArgsTest tactics` pour trois cartes par héros et par effectif de 1, 2 ou 4 joueurs identiques. L’argument `siege` prolonge le cas des quatre Paladins. Le test sans argument conserve ses groupes mixtes, ses tirages réels et son plafond de dix minutes. Les scènes préparées montrent des possibilités de jeu. Le ressenti demande un essai humain.

## Explorer l’alpha.14

Lancer `./QA/CombatCheck.ps1 -Suite Council`. Examiner les [écoles](Source/Sillage/SchoolDeck.inl), les [effets](Source/Sillage/Schools.inl), les [échanges](Source/Sillage/Arsenal.inl) et la [pause de niveau](Source/Sillage/Session.inl). Les neuf héros gardent dix points et peuvent mélanger les écoles entre branches. La pause de groupe dure au maximum 45 s par décision de niveau. Une récompense de détour reste individuelle.

## Explorer l’alpha.13

[Changements depuis l’alpha.12](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.12...v2.0.0-alpha.13). [Combat de classe](Source/Sillage/PathCombat.inl), [relance individuelle](Source/Sillage/Flight.cpp), [réception par l’hôte](Source/Sillage/Team.inl). Les neuf classes gagnent des façons de combiner leurs gestes. Sur une main ordinaire, sélectionner puis appuyer sur R pour conserver la proposition et en renouveler deux, une fois par partie.

Lancer `./QA/CombatCheck.ps1 -Suite Bridges` pour les effets aux trois rangs et la relance. `-Suite Styles` puis `-Suite Styles -ArgsTest rescue` comparent les mêmes graines. `-Suite Pivots` joue l’acte avec un changement d’objectif à partir du niveau 4 en solo et à deux, avec des variantes d’équipement et d’exploration. Les [repères](QA/StylePlans.inl) vivent uniquement dans les essais. Une victoire du pilote ne mesure pas le plaisir ou la facilité pour un humain.

## Explorer l’alpha.12

[Changements depuis l’alpha.11](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.11...v2.0.0-alpha.12). Les [reçus de découverte](Source/Sillage/EncounterDeck.h) et [les offres personnelles](Source/Sillage/Team.inl) séparent le niveau partagé de la confirmation d’un choix. Trois catégories facultatives dans l’acte I, une récompense par catégorie et par héros. Les [liens entre arts](Source/Sillage/CardLinks.inl) guident le tirage sans verrouiller de voie.

Utiliser `./QA/CombatCheck.ps1 -Suite Styles` pour les 45 pistes et les comparaisons avec et sans récompenses. Le test [Styles](QA/Styles.cpp) passe par les tirages du jeu. [StyleActions](QA/StyleActions.inl) compare chaque mécanisme avec une copie sans l’art central. Les scènes de horde et de boss isolé testent un geste précis. Compléter par `SourceProof` pour les statuts, `Discovery` pour les reçus et la reprise, `Hybrids` pour les variantes et `FirstAct` pour les traversées. Les pilotes automatiques n’estiment pas un taux de victoire humain.

## Explorer l’alpha.11

[Modifications depuis l’alpha.10](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.10...v2.0.0-alpha.11). [Orchestre.h](Source/Sillage/Orchestre.h) arbitre les voix avant la sortie Unreal. [Soundtrack.py](Tools/Soundtrack.py) et [Chamber.py](Tools/Chamber.py) écrivent les musiques et les sons avec [Foley.py](Tools/Foley.py). Les arrangements incluent des échantillons [VSCO 2 CE](https://versilian-studios.com/vsco-community/) sous licence CC0. La commande `python -B Tools/Soundtrack.py --fetch` requiert Git, Python, NumPy, FFmpeg et un accès à la banque publique. Les échantillons restent locaux. Le test [Earned](QA/Earned.cpp) contrôle les gains d’expérience, la progression ennemie et la conservation de la vie relative. [Atlas.inl](Source/Sillage/Atlas.inl) affiche les trois branches de chaque héros. Les tests de simulation sont autonomes. Les captures et mesures audio nécessitent les ressources locales du jeu.

## Explorer l’alpha.10

[Diff depuis l’alpha.9.4](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.9.4...v2.0.0-alpha.10). Les nouvelles cartes conservent leurs découvertes pour la durée de l’aventure. Les deux rives peuvent être défendues dans les deux sens ou simultanément. M agrandit la carte. F1 ouvre le lexique. F8 propose des réglages de test partagés après activation par l’hôte. La simulation valide les modifications dans [MarchCombat](Source/Sillage/MarchCombat.inl). Les tests [Survey](QA/Survey.cpp), [Fen](QA/Fen.cpp) et [Wetlands](QA/Wetlands.cpp) couvrent le partage, les trajets et les donjons. Pour les modèles et les sons, les recettes sont dans [Dynasty](Tools/Dynasty.py) et [Timbres](Tools/Timbres.py).

## Explorer l’alpha.9.4

- [HybridDraft.inl](Source/Sillage/HybridDraft.inl) et [Flight.cpp](Source/Sillage/Flight.cpp) tirent trois propositions par joueur. Les réservoirs de classe et les outils généraux tiennent compte des sources disponibles. La rareté, le rang et la position dans l’interface sont indépendants. Le compteur de rareté avance lors du tirage. [DraftPools](QA/DraftPools.cpp) vérifie les neuf classes, les paliers, les rangs et le rejeu. [CompareDraft](QA/CompareDraft.cpp) compare le nombre de trios sans compter les permutations.
- [FenPack.inl](Source/Sillage/FenPack.inl), [FenHunt.inl](Source/Sillage/FenHunt.inl) et [EncounterDeck.h](Source/Sillage/EncounterDeck.h) séparent les compositions, les réactions de combat et les rencontres déterminées par la graine. [EncounterDeck](QA/EncounterDeck.cpp) teste le partage des objectifs et les récompenses individuelles.
- [FenAtmosphere.h](Source/Sillage/FenAtmosphere.h) et [FenScore.py](Tools/FenScore.py) décrivent les ambiances et la génération audio. Les binaires et ressources produites restent hors de cette copie de revue.
- [Timeline.inl](Source/Sillage/Timeline.inl) conserve les ennemis sur leur chronologie interpolée et affiche les reçus, choix et protections personnels depuis le même état confirmé. [FenTrial](Source/Sillage/PartyTest.inl) exerce l’interaction d’un invité jusqu’au départ de l’hôte.

## Explorer l’alpha.8

Les neuf héros ont douze arts chacun. [CardLinks](Source/Sillage/CardLinks.inl) distingue les rôles et les liens. [HybridDraft](Source/Sillage/HybridDraft.inl) compose chaque choix en fonction du héros, des options déjà vues et des ressources disponibles. [PathCombat](Source/Sillage/PathCombat.inl) et [Signatures](Source/Sillage/Signatures.inl) traduisent les choix en actions. Les cartes communes peuvent se trouver avant ou après les identifiants des arts.

Avec Visual Studio 2022 et PowerShell 7, lancer `./QA/CombatCheck.ps1 -Suite Hybrids`, puis les suites ClassDraft, Arts, Signatures, Resonance et HybridPace. Les 45 exemples testés sont des combinaisons de départ. Aucun de ces chemins ne verrouille un héros.

## Explorer l’alpha.7

[Changements depuis l’alpha.6](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.6...v2.0.0-alpha.37.4). Les neuf héros ont chacun 12 arts et 21 talents. [Lineages](Source/Sillage/Lineages.inl) déclare les rangs, [Signatures](Source/Sillage/Signatures.inl) applique les effets et [Team](Source/Sillage/Team.inl) isole les joueurs. [Signatures.cpp](QA/Signatures.cpp) vérifie le coffre, les points, les blessures, la reconnexion simulée et les renforts. [Disciplines](QA/Disciplines.cpp) examine les 2 097 152 masques de talents. [ClassDraft](QA/ClassDraft.cpp) teste les offres.

## Explorer l’alpha.6

[Changements depuis l’alpha.5.5](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.5.5...v2.0.0-alpha.37.4). Un nouveau départ crée un marais étendu avec un ou deux donjons. [Wetlands](QA/Wetlands.cpp) compare les surfaces de collision sur 255 paires de plans. [Fen](QA/Fen.cpp) vérifie les trajets, les brasiers, les récompenses et les reconnexions. Le rendu du terrain se trouve dans [Wetlands.inl](Source/Sillage/Wetlands.inl).

[Buildings](QA/Buildings.cpp) teste les maisons, les arches et les obstacles. [Roads](QA/Roads.cpp) vérifie sept rencontres de chemin par plan. [VaultStone](Source/Sillage/VaultStone.inl) dessine les salles souterraines. [Pressure](QA/Pressure.cpp) mesure la densité des combats et les intervalles entre les niveaux pour chaque taille de groupe.

[Confrontations](QA/Confrontations.cpp) rejoue des combats isolés. [PracticeRuns](QA/PracticeRuns.cpp) simule 444 parties de un à quatre joueurs. Ces scénarios automatisés servent à comparer les versions et demandent une validation par des joueurs.

## Changements de l’alpha.5.5

[Disciplines](QA/Disciplines.cpp) contrôle les 4 096 masques, les choix de branches et les réactions élémentaires. [ClassDraft](QA/ClassDraft.cpp) vérifie la place des arts de chaque héros dans les offres. [PracticeRuns](QA/PracticeRuns.cpp) comparait 324 parties automatisées dans cette version. [Playback](QA/Playback.cpp) rejoue les arrivées d’événements et le déplacement des monstres.

## Changements de l’alpha.5.4

Acte I. Les cartes de l’acte I partagent des repères fixes. [Fen](QA/Fen.cpp) teste 255 variantes et le tracé historique avec les collisions du jeu, les embuscades et la reconnexion. [FrostPair](QA/FrostPair.cpp) compare l’Oracle et la Faucheuse sur les mêmes graines avec permutation des sièges. Les nouveaux maillages et le rendu Unreal nécessitent les ressources du projet complet.

## Changements de l’alpha.5.3

[Différence depuis l’alpha.5.2](https://github.com/MathieuLussier/Sillage/compare/v2.0.0-alpha.5.2...v2.0.0-alpha.5.3). Les médaillons permettent de choisir en mouvement, en solo comme en groupe. Les zones des techniques de proximité tiennent compte du corps des cibles. Le son et le balisage suivent la progression du joueur dans l’acte I.

[Footprints](QA/Footprints.cpp) vérifie les neuf héros, les contacts en bordure, les effets transmis à la vue et les changements de musique. [ActScore.py](Tools/ActScore.py) régénère les thèmes et la cadence finale avec NumPy. Le dépôt public ne contient pas les fichiers audio compilés.

Les tests [Marches](QA/Marches.cpp) couvrent les esquives et les téléportations à la herse, ainsi que la séparation du groupe. [Pressure](QA/Pressure.cpp) vérifie le délai des premières attaques et la vie des mini-boss après reconnexion. [FirstAct](QA/FirstAct.cpp) parcourt aussi les détours hors carte.

## Tester la simulation sans Unreal Engine

Depuis la racine sous Windows, utiliser PowerShell 7, Visual Studio 2022 avec les outils C++ x64 et Python 3. Les tests C++ écrivent dans le dossier local ignoré par Git.

~~~powershell
./QA/CombatCheck.ps1 -Suite Wetlands
./QA/CombatCheck.ps1 -Suite Confrontations
./QA/CombatCheck.ps1 -Suite Fen
./QA/CombatCheck.ps1 -Suite FrostPair
./QA/CombatCheck.ps1 -Suite Footprints
./QA/CombatCheck.ps1 -Suite Marches
./QA/CombatCheck.ps1 -Suite Resonance
./QA/CombatCheck.ps1 -Suite FirstAct
./QA/CombatCheck.ps1 -Suite Pressure
./QA/CombatCheck.ps1 -Suite OmegaRules
./QA/CombatCheck.ps1 -Suite OmegaStatus
./QA/CombatCheck.ps1 -Suite OmegaLinks
./QA/CombatCheck.ps1 -Suite OmegaEdges
./QA/CombatCheck.ps1 -Suite OmegaRuns -ArgsTest '2:slow:proof'
python -B Tools/Rulebook.py --check
python -B QA/Locale.py
~~~

- [Marches](QA/Marches.cpp) vérifie les chemins, les choix individuels, la reprise et le ramassage.
- [Resonance](QA/Resonance.cpp) teste les effets, les raretés et les associations entre héros et passifs.
- [FirstAct](QA/FirstAct.cpp) simule des parcours solo et des groupes de deux à quatre joueurs. Ces parcours ne mesurent pas la latence Internet.
- [Pressure](QA/Pressure.cpp) vérifie les tirs latéraux, les effectifs et les PV à la reconnexion. Les mesures de densité et de temps sans ennemis portent sur les trois rencontres principales.
- [Locale](QA/Locale.py) contrôle les traductions et la cohérence des versions du salon, du client Epic et du lanceur.

## Périmètre de la copie publique

Cette copie contient les sources filtrées, leurs tests, les outils publiables et la table de traduction. Les études, les ateliers de fabrication et les sélections audio et visuelles de campagne restent privés. Le jeu complet nécessite aussi les ressources binaires, le moteur, les SDK et la configuration Epic. Ces éléments, les profils, les résultats privés et les exécutables restent hors du dépôt. Les essais Windows de [QA/ActOne.ps1](QA/ActOne.ps1) demandent une installation du jeu et des profils de test isolés.
