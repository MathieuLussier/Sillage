# Sillage

Sillage est un roguelite médiéval fantastique pour Windows, en solo et en coopération de deux à quatre joueurs. Cette copie publique présente le code de la version **1.9.0** pour la revue technique.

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

## Tester la simulation

Depuis la racine, avec PowerShell 7 et Visual Studio 2022 équipé des outils C++ x64, exécuter les commandes suivantes.

~~~powershell
./QA/Sim.ps1 -LongSeconds 0
./QA/CombatCheck.ps1 -Suite Destiny
./QA/CombatCheck.ps1 -Suite Ossuary
python QA/Locale.py
~~~

Les tests C++ de simulation sont indépendants du moteur. Les tests Windows et réseau demandent le jeu compilé et des profils de test isolés.

## Périmètre

Ce dépôt contient les sources, les tests, les scripts de production et la table de traduction. Les ressources binaires, le moteur, les SDK, la configuration Epic, les profils, les résultats privés et les exécutables restent hors du dépôt. Ce seul instantané ne permet donc pas de lancer le jeu complet ou de se connecter au service en ligne du jeu.

Le code décrit les secrets et les fins de campagne.
