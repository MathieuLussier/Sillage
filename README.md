# Sillage

Sillage est un roguelite médiéval fantastique pour Windows, en solo et en coopération de deux à quatre joueurs. Cette copie publique présente le code de la version **1.11.0** pour la revue technique.

## Points d’entrée

| Sujet | Fichiers dans [Source/Sillage](Source/Sillage) |
| --- | --- |
| Simulation C++20 à 60 Hz | [Flight.h](Source/Sillage/Flight.h), [Flight.cpp](Source/Sillage/Flight.cpp), Powers.inl, Techniques.inl |
| Campagne et progression | Expedition.inl, Fates.inl, Chambers.inl, Arsenal.inl |
| Équipe et votes | [Team.inl](Source/Sillage/Team.inl), Session.inl |
| Recherche des salons Epic | [Directory.inl](Source/Sillage/Directory.inl), [CompanyNet.inl](Source/Sillage/CompanyNet.inl), CompanyUI.inl |
| Transport et réplication | Company.cpp, Party.inl, Timeline.inl |
| Sauvegardes | Ledger.h, Checkpoint.inl |
| Intégration Unreal Engine 5.9 | SkyMode.cpp, FlightUI.cpp, WindStage.cpp |

## Relire les évolutions du jeu

Le code des difficultés, du rythme de progression et des trois rangs de la 1.9.2 est inclus. Voir Ranks.inl, PickUI.inl, Team.inl et QA/Ranks.cpp.

La 1.11 ajoute quatre arts à trois rangs par héros. [Lineages.inl](Source/Sillage/Lineages.inl) définit les cartes et [PathCombat.inl](Source/Sillage/PathCombat.inl) leur comportement. Dans la fiche des pouvoirs, C ouvre les quatre descriptions. Les tirages ordinaires et bonifiés gardent des historiques séparés. Le carnet v12 et le point de reprise 1110 migrent les sauvegardes de la 1.10. Tous les joueurs doivent adopter le protocole 1110.

Les scénarios [Arts](QA/Arts.cpp), [Hands](QA/Hands.cpp) et [Builds](QA/Builds.cpp) vérifient les effets et mesurent les répétitions et les combats à nombre de choix égal. Utiliser `./QA/CombatCheck.ps1 -Suite Arts`, puis remplacer Arts par Hands ou Builds. Le scénario Survival mesure la fréquence du premier gain rare avec et sans trophée. L’option `-ArgsTest trace` de Hands détaille les cartes proposées, leurs rangs et le choix par place et par niveau. Les trajectoires simulées suivent des décisions programmées.

La 1.10 partage les définitions des effets entre les écrans dans [Lexicon.inl](Source/Sillage/Lexicon.inl). [FieldUI.inl](Source/Sillage/FieldUI.inl) affiche les alertes en combat. Les scénarios Showcase et Effects couvrent respectivement la lecture des cartes et les effets en réseau. La simulation, le protocole 192 et le format de sauvegarde v11 restent compatibles avec la 1.9.2.

## Revue des salons publics

Le premier commit contient la version 1.9.0. La 1.9.1 conserve le protocole 190. Dans [Directory.inl](Source/Sillage/Directory.inl), suivre les appels à `publish`, `find`, `done` et `poll`. L’hôte relit sa propre annonce. Le navigateur lance une seconde recherche par attribut public si la recherche par compartiment ne donne aucune partie utilisable. Le ticket public devient invalide quand l’hôte repasse en privé ou lance la partie.

Le test `Pair` de [QA/Coop.ps1](QA/Coop.ps1) utilise deux processus, un compartiment de test aléatoire et la même identité Epic sur un seul compte Windows. [PartyTest.inl](Source/Sillage/PartyTest.inl) vérifie la découverte, la recherche de secours et le retrait. Il reste à contrôler la visibilité entre comptes sur deux réseaux.

## Tester la simulation

Depuis la racine, avec PowerShell 7 et Visual Studio 2022 équipé des outils C++ x64, exécuter les commandes suivantes.

~~~powershell
./QA/Sim.ps1 -LongSeconds 0
./QA/CombatCheck.ps1 -Suite Ranks
./QA/CombatCheck.ps1 -Suite Destiny
./QA/CombatCheck.ps1 -Suite Ossuary
python QA/Locale.py
~~~

Les tests C++ de simulation sont indépendants du moteur. Les tests Windows et réseau demandent le jeu compilé et des profils de test isolés.

## Périmètre

Ce dépôt contient les sources, les tests, les scripts de production et la table de traduction. Les ressources binaires, le moteur, les SDK, la configuration Epic, les profils, les résultats privés et les exécutables restent hors du dépôt. Ce seul instantané ne permet donc pas de lancer le jeu complet ou de se connecter au service en ligne du jeu.

Le code décrit les secrets et les fins de campagne.
