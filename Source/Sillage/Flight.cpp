// Fixed-step combat must make the same range and timing decisions in
// the Win64 package and in the standalone tests, even with /fp:fast.
// Limit this to Flight. The renderer keeps its own optimization policy.
#if defined(_MSC_VER)
#pragma float_control(precise, on, push)
#endif

#include "Flight.h"
#include "Deliveries.h"
#include "FenShore.h"

#include <algorithm>
#include <cmath>
#include <new>
#include <cstddef>
#include <cstring>
#include <type_traits>
#include <utility>
#include <memory>

namespace flight {
static_assert(std::is_trivially_copyable_v<Run> && std::is_trivially_copyable_v<Profile>);

const Text Pilots[]={
    {"Chevalier","Parer un tir donne 3 de Bouclier une fois par seconde. Chaque 3e frappe porte 1,2 m plus loin et ajoute 14 dégâts à l’épée et au tir central. L’Esquive réarme l’épée et donne Hâte 1 s. Vos coups en mêlée pendant l’Esquive sont des Coups critiques."},
    {"Brisefer","La hache interrompt les charges et arme un tir lourd. Gagnez 2 de Bouclier au premier impact du tir et 3 si la hache touche 3 cibles à la fois."},
    {"Rôdeuse","Les flèches traversent 4 ennemis et accélèrent de 25 % au premier impact. Les impacts suivants donnent 3 de Bouclier toutes les 1,35 s. Visée manuelle, +37 points de Coup critique."},
    {"Arcaniste","Votre attaque automatique tire 2 orbes guidés qui convergent 4 m devant vous. Deux impacts consécutifs sur une cible en 0,5 s forment une paire. La recharge de base de l’Esquive est de 1,12 s."},
    {"Paladin","Le marteau applique Brûlure 3 s. Une fois par frappe, la plus proche des cibles touchées déjà en feu explose pour 12 dégâts sur 1,65 m."},
    {"Berserker écarlate","Après une taille large, le revers porte plus loin et inflige 14 dégâts de plus. Gagnez jusqu’à 85 % de vitesse d’attaque en perdant des PV."},
    {"Oracle du givre","Tirez 3 éclats qui appliquent Givre 1,25 s. L’éclat central touche jusqu’à 2 cibles."},
    {"Faucheuse du Néant","La faux applique Marque 2,4 s en mêlée. Un coup de mêlée sur cible marquée rend 4 PV toutes les 1,65 s. La lame peut frapper au retour."},
    {"Nécromancien","Au premier impact, si la cible survit, les Squelettes la visent 2 s et attaquent 0,12 s plus tôt. Leurs coups sur elle donnent 4 de Bouclier toutes les 1,5 s. Si elle meurt, le trait central rebondit à 9 m."},
};
const PowerDef Powers[]={
    {"Danse d’acier","Frappez 4 fois en mouvement. Renvoyez les tirs 1,4 s. Gagnez Invulnérabilité pendant les 0,42 premières secondes.",6,84,4.65f},
    {"Fendeterre","Déclenchez 6 éruptions en ligne. Chacune dissipe les tirs et interrompt les charges. Le rayon de la dernière augmente de 52 %.",7,54,2.85f},
    {"Ronceciel","Tirez 5 salves sur la zone visée. Chacune dissipe les tirs, interrompt les charges et applique Marque 1,45 s.",8,120,5.3f},
    {"Pas astral","Téléportez-vous sur 11 m au plus. Chaque onde frappe le trajet et les extrémités. Gagnez Invulnérabilité 0,54 s et 3 de Bouclier par cible distincte, maximum 6 de Bouclier.",5,27,3.35f},
    {"Aube sacrée","Créez un halo pendant 5 s. Chaque pulsation applique Brûlure 3 s. À l’intérieur, récupérez 3 PV et gagnez 3 de Bouclier par pulsation.",12,300,5.75f},
    {"Festin rouge","Frappez 6 fois en mouvement. Récupérez 2 PV par ennemi distinct touché, jusqu’à 8 ennemis.",8,120,4.1f},
    {"Nuit polaire","Frappez 4 fois la zone visée. Chaque vague détruit les tirs et applique Givre 2,6 s.",9,180,5.1f},
    {"Moisson d’âmes","Attirez les ennemis mineurs dans une faille. Après 3 pulsations, elle implose pour 4 fois les dégâts. Chaque pulsation dissipe les tirs.",10,108,5.7f},
    {"Légion funèbre","Levez 3 Squelettes pour 12 s. Frappe toutes les 0,75 s. Les 3 premières cibles distinctes donnent chacune 2 de Bouclier à 6 m, ou 4 si désignées.",14,30,1.85f},
};
const Skill Skills[]={
    {"Rempart","Gagnez 18 de Bouclier. Détruisez les tirs ennemis à 3 m pendant 3 s.",10,3},
    {"Aimant de fer","Infligez 60 dégâts sur 8 m. Attirez les ennemis mineurs vers vous.",8,0},
    {"Éventail","Tirez 9 flèches en éventail pour 32 dégâts de base chacune.",6,0},
    {"Foudre vive","La Foudre frappe jusqu’à 7 fois pour 52 dégâts par impact.",7,0},
    {"Grâce","Vous et les alliés vivants à 8 m récupérez 20 PV. Les Squelettes actifs infligent 60 % de dégâts en plus pendant 8 s.",14,0},
    {"Soif de sang","Pendant 4 s, gagnez Hâte et récupérez 3 PV par élimination. Un revers qui touche un chef sans le tuer rend aussi 3 PV une seule fois.",12,4},
    {"Fracture","Infligez 45 dégâts sur 10 m, ou 135 aux cibles sous Givre. Gagnez 4 de Bouclier par cible givrée touchée, maximum 12.",8,0},
    {"Sentence","Infligez 66 dégâts sur 7 m, ou 297 avec Marque. Gagnez 5 de Bouclier par cible marquée, maximum 20.",9,0},
    {"Ossuaire","Sacrifiez chaque Squelette pour infliger 155 dégâts à 4 m de lui et récupérer 5 PV. Sans Squelette, infligez 80 dégâts autour de vous.",9,0},
};
const char* const Unlock[]={"Disponible","Éliminer 40 ennemis en une bataille","Toucher 3 ennemis avec un seul pouvoir","Visiter 4 autels en une bataille","Abattre un gardien majeur","Disponible","Disponible","Disponible","Disponible"};
const char* const Regions[]={"Forêt du serment","Donjon de l’automne","Cryptes d’améthyste","Col du givre","Forges du crépuscule"};
const char* const Types[]={
    "Squelette","Lancier","Archer","Nécrophage","Loup","Garde","Rat","Fossoyeur","Inquisiteur","Arbalétrier","Alchimiste","Sorcière","Chevalier noir","Ermite","Occultiste",
    "Berserker","Golem","Banshee","Roi des rats","Faucheur","Roi-liche","Hydre","Haut prêtre","Dragon des cendres","Prince infernal"
};
const char* const Elites[]={"Volcanique","Régénérant","Électrique","Blindé","Miroir","Givrant","Magnétique","Nécromant"};
const Text Events[]={
    {"Pluie d’or","Des autels apparaissent en chaîne."},
    {"Orage sec","La foudre cible votre position."},
    {"Vermine","Une nuée de rats rejoint la bataille."},
    {"Pas du lièvre","Le délai d’esquive est divisé par deux."},
    {"Mirage","Des zones de soin s’ouvrent."},
    {"Chasse royale","Trois élites rapportent des éclats."},
    {"Herse","Des rayons maudits balayent le sol."},
    {"Pleine lune","Les tirs ennemis avancent au ralenti."},
    {"Abysses","Évitez les puits de gravité."},
    {"Charnier","Des nécrophages envahissent l’arène."},
    {"Silence","Les armes se taisent. Les pouvoirs frappent double."},
    {"Âmes rebelles","Les ennemis vaincus explosent en projectiles alliés."},
    {"Éclipse","Les ombres au sol brûlent après un court délai."},
    {"Murs de cristal","Tous les tirs rebondissent en bordure."},
    {"Lueur d’aube","L’expérience des éliminations est doublée."}
};
// 0..14 projectiles, 15..24 movement, 25..34 powers, 35..44 reactions, 45..54 survival, 55..59 major.
const Text CommonTools[]={
    {"Réserve profonde","Portez le maximum de Bouclier de 60 à 70 pour cette partie. Gagnez 10 de Bouclier maintenant."},
    {"Bref répit","Vos éliminations réduisent la recharge de {power} de 0,5 s. Recharge 1 s."},
};
const Text Perks[]={
    {"Tir divisé","Chaque attaque ajoute {n} tirs sous différents angles à 65 % des dégâts de base."},
    {"Arrière-garde","Chaque attaque tire aussi {n} projectiles derrière vous."},
    {"Perce-maille","Les projectiles traversent {n} ennemis de plus."},
    {"Ricochet","Les projectiles traversent {n} ennemis de plus. Après chaque traversée, ils dévient vers une autre cible à 16 m."},
    {"Lucioles","Les projectiles suivent l’ennemi visible le plus proche à 18 m. Chaque rang accélère les virages."},
    {"Sang de dragon","Les impacts d’attaque automatique appliquent Brûlure {burn} s. Votre Brûlure inflige {n} % de ses dégâts de base."},
    {"Acier froid","Les impacts d’attaque automatique appliquent Givre pendant {n} s."},
    {"Orage","Sur Coup critique, la Foudre frappe jusqu’à {n} fois pour 21 dégâts par impact, en commençant par un autre ennemi."},
    {"Œil vif","En visée automatique, multipliez votre chance de Coup critique par {n}."},
    {"Croc","Un Coup critique interrompt les ennemis mineurs et les repousse à {n} m/s."},
    {"Longue portée","Augmentez la vitesse et la durée de vol des projectiles de {n} % chacune."},
    {"Première frappe","Votre premier impact d’attaque automatique contre chaque ennemi inflige {n} % de dégâts en plus."},
    {"Soleil couchant","Vos tirs d’arme achèvent les ennemis ordinaires qui restent sous {n} % de PV. Élites et chefs sont immunisés."},
    {"Pointe lourde","Élargissez vos projectiles et augmentez leurs dégâts de {n} %."},
    {"Onde de choc","Chaque impact d’attaque automatique a {n} % de chances d’infliger 13 dégâts à 2,4 m de la cible."},
    {"Impulsion","L’Esquive tire {n} flèches en cercle pour 24 dégâts chacune."},
    {"Pavois de cuivre","Au départ de l’Esquive, infligez {n} dégâts une fois à chaque ennemi sur le trajet."},
    {"Braises","L’Esquive applique Brûlure 4 s à {n} m du départ."},
    {"Vague de froid","À la fin de l’Esquive, infligez 12 dégâts et appliquez Givre 2 s sur {n} m."},
    {"Réflexe","L’Esquive renvoie les tirs traversés à vitesse double et multiplie leurs dégâts par {n}."},
    {"Pas du loup","Réduisez la recharge de l’Esquive de {n} %."},
    {"Grande foulée","Esquivez sur 8,4 m au plus et gagnez Invulnérabilité pendant {n} s."},
    {"Garde haute","Gagnez {n} de Bouclier au départ de l’Esquive."},
    {"Élan","Gagnez Hâte pendant {n} s au départ de l’Esquive."},
    {"Second souffle","L’Esquive réduit la recharge de {power} de {n} s."},
    {"Portée","Augmentez le rayon de {power} de {n} %."},
    {"Offrande","{power} rend {n} PV par ennemi distinct touché, jusqu’à 5 ennemis par utilisation."},
    {"Impatience","Réduisez la recharge de {power} de {n} %."},
    {"Vœu de célérité","Touchez {n} ennemis distincts en un seul lancement de {power} pour annuler la recharge de l’Esquive."},
    {"Exorcisme","Chaque tir ennemi intercepté par {power} inflige {n} dégâts à 2,3 m de l’interception."},
    {"Ciel brisé","Au début de {power}, la Foudre frappe jusqu’à {n} fois pour 42 dégâts par impact."},
    {"Morsure d’hiver","Chaque impact de {power} applique Givre pendant {n} s."},
    {"Garde mystique","Gagnez {n} de Bouclier au lancement de {power}."},
    {"Coup de grâce","Contre les ennemis sous 50 % de PV, multipliez les dégâts de {power} par {n}."},
    {"Sablier","Au début de {power}, ralentissez les ennemis et leurs tirs de 90 % pendant {n} s."},
    {"Petit bois","Tuez un ennemi en feu pour infliger {n} dégâts à 2,3 m de lui."},
    {"Givre éclaté","Tuez un ennemi givré pour lancer {n} flèches depuis sa position, 12 dégâts chacune."},
    {"Acier trempé","Multipliez les dégâts de l’arme par {n} contre les cibles sous Brûlure et Givre."},
    {"Conducteur","Chaque impact de Foudre applique Brûlure pendant {n} s."},
    {"Pyromancie","Multipliez les dégâts de votre Brûlure par {n} contre les cibles sous Marque."},
    {"Malédiction","Toutes les 8 éliminations, lancez {n} projectiles guidés depuis la victime pour 26 dégâts chacun."},
    {"Ferveur","Toutes les {n} éliminations sans subir de coup, annulez la recharge de l’Esquive. La série est partagée en coopération."},
    {"Représailles","Quand vous subissez un coup, infligez {n} dégâts sur 6 m et repoussez les ennemis mineurs."},
    {"Vengeance","Quand vous subissez un coup, gagnez Hâte pendant {n} s."},
    {"Crocs de verre","Tuez une élite pour récupérer {n} PV et gagner 3 de Bouclier. Recharge 4 s."},
    {"Couronne","Chaque seconde, infligez {aura} dégâts et appliquez Brûlure {burn} s sur {radius} m."},
    {"Résilience","Sous 35 % de PV, récupérez {n} PV par seconde."},
    {"Vigueur","Augmentez vos PV maximum de {gain} et récupérez autant de PV que ce nouveau maximum."},
    {"Vase sacré","Activez un autel pour gagner {n} de Bouclier et infliger 85 dégâts à 8 m de lui."},
    {"Aimant","Activez les autels de {n} m plus loin. Chacun rend 15 PV au lieu de 9."},
    {"Bannière","Gagnez {n} de Bouclier à la fin de chaque rencontre principale."},
    {"Marche forcée","À moins de 3,5 m d’une berge ou d’un bâtiment, gagnez 22 % de vitesse de déplacement et {n} % de vitesse d’attaque."},
    {"Sang-froid","Sous 1 m/s, gagnez {n} % de vitesse d’attaque."},
    {"Dernier mot","À {n} % de PV ou moins, vos attaques d’arme sont toujours des Coups critiques."},
    {"Éclaircie","Récupérez {n} PV par carte commune, art de classe ou serment choisi. Cette carte compte aussi."},
    {"Esprits jumelés","Chaque attaque lance aussi {n} projectiles guidés de 9 dégâts chacun."},
    {"Éternité","Toutes les {n} utilisations de {power}, ignorez sa recharge. Attendez la fin du lancement en cours."},
    {"Pas d’orage","À chaque Esquive, la Foudre frappe jusqu’à {n} fois pour 50 dégâts par impact."},
    {"Œuf du soleil","Revenez avec 80 % de PV et 3 s d’Invulnérabilité. Dissipez les tirs ennemis et infligez 150 dégâts sur 10 m."},
    {"Météore","Chaque seconde, infligez {n} dégâts à 3 m de l’ennemi qui a le plus de PV maximum."},
};
const Text Meta[]={
    {"Cuirasse","Commencez chaque partie avec 10 PV de plus et un maximum augmenté de 10 PV."},
    {"Talisman","Commencez chaque partie avec 12 de Bouclier."},
    {"Grèves","Gagnez 7 % de votre vitesse de déplacement de base."},
    {"Boussole","Réduisez la recharge de l’Esquive de 8 %."},
    {"Acier","Ajoutez 1 dégât de base par tir et 2 par coup de mêlée."},
    {"Glyphe","Augmentez de 20 % les dégâts de base de votre pouvoir."},
    {"Cachet","Chaque autel donne 2 éclats supplémentaires au groupe."},
    {"Grimoire","Le premier niveau gagné dans l’acte demande un sixième d’XP en moins au groupe."},
    {"Lisière","Gagnez 1 s d’Invulnérabilité au début d’un combat de relais ou de crypte à proximité."},
    {"Fer de lance","Gagnez Hâte 3 s au début d’un combat de relais ou de crypte à proximité."},
    {"Baume","Récupérez 5 PV supplémentaires à l’activation d’un relais."},
    {"Écaille","Après un coup reçu, gagnez 0,95 s d’Invulnérabilité au lieu de 0,76 s."},
    {"Sablier d’or","Réduisez la recharge de votre pouvoir de 10 %."},
    {"Fanal","Un deuxième autel est garanti à chaque relais et dans la crypte."},
    {"Encrier","Chaque élite rapporte 3 XP supplémentaires au groupe."},
    {"Dague d’or","Ajoutez 5 points à votre chance de Coup critique."},
    {"Flèche","Gagnez 15 % de la vitesse de base de vos projectiles."},
    {"Aurore","À la mort d’un gardien majeur, récupérez autant de PV que votre maximum."},
    {"Reliquaire","Au lancement, votre pouvoir intercepte aussi les tirs ennemis à moins de 4 m de vous."},
    {"Couronne impériale","Le premier niveau gagné utilise le tirage amélioré."},
};
const Text Goals[]={
    {"Premier essai","Terminez une bataille."},
    {"Baptême du feu","Éliminez 40 ennemis en une bataille."},
    {"Coup de maître","Touchez trois ennemis avec un seul pouvoir."},
    {"Pèlerinage","Visitez quatre autels en une bataille."},
    {"Tête couronnée","Battez un gardien majeur."},
    {"Une éclaircie","Atteignez la deuxième vague."},
    {"Bastion","Atteignez la dixième vague."},
    {"Forteresse","Atteignez la vingtième vague."},
    {"Cinq royaumes","Visitez les cinq régions."},
    {"Prestige","Éliminez dix élites en une bataille."},
    {"Spirale","Enchaînez 25 éliminations sans subir de dégâts."},
    {"Prodige","Enchaînez 100 éliminations sans subir de dégâts."},
    {"Point d’orgue","Touchez six ennemis avec un seul pouvoir."},
    {"Héritage","Utilisez 50 pouvoirs au total."},
    {"Contretemps","Dissipez ou renvoyez 25 projectiles en une bataille."},
    {"Garde de nuit","Survivez dix minutes."},
    {"Chronique","Éliminez mille ennemis au total."},
    {"Recueil","Découvrez 20 cartes communes différentes."},
    {"Bibliothèque","Découvrez 50 cartes communes différentes."},
    {"Constellation","Équipez les vingt améliorations permanentes puis terminez une bataille."},
    {"Fresque","Rencontrez quinze types d’ennemis."},
    {"Persévérance","Terminez dix batailles."},
    {"Virtuose","Atteignez le niveau 20."},
    {"Sans limite","Battez cinq gardiens majeurs en une bataille."},
    {"Prophétie","Trouvez un secret."}
};

#include "Chronicle.inl"
#include "Callings.inl"
#include "Lineages.inl"
#include "CardLinks.inl"
#include "SchoolDeck.inl"
namespace {
constexpr Text Winds[]={
    {"Calme","Aucun serment actif."},
    {"Serment du cerf","Gagnez 32 % de vitesse de déplacement. La recharge de l’Esquive dure 20 % plus longtemps."},
    {"Serment de la chasse","Votre pouvoir lance 8 flèches guidées de 72 dégâts chacune. Vos tirs durent 30 % moins longtemps."},
    {"Serment du scribe","Triplez les dégâts de base de votre pouvoir. Vos tirs infligent 25 % de dégâts en moins."},
    {"Serment du roc","Subissez 40 % de dégâts en moins. Perdez 20 % de vitesse de déplacement."},
    {"Serment de l’usurier","Doublez l’XP et les éclats des éliminations. Subissez 30 % de dégâts en plus."},
    {"Serment du veilleur","Chaque seconde, renvoyez les tirs ennemis à 4 m à vitesse double et dégâts triples. La recharge de l’Esquive dure 28 % plus longtemps."},
    {"Serment de la forge","L’Esquive pose 4 mines pour 4 s. Chacune inflige 46 dégâts au contact et 55 sur 3 m. Perdez 30 % des dégâts de base du pouvoir."},
    {"Serment du duel","Doublez votre vitesse d’attaque si un ennemi est à moins de 6 m. Sinon, divisez-la par deux."},
    {"Serment du gouffre","Perdez tout Bouclier et ne pouvez plus en gagner. Chaque seconde, infligez 72 dégâts sur 9 m et attirez les ennemis mineurs."},
};
constexpr int WindCount=9;

constexpr float Tau=6.283185307f;
constexpr int MaxCounter=1000000000;

template<typename T> T lower(T a,T b){return a<b?a:b;}
template<typename T> T higher(T a,T b){return a>b?a:b;}
void count(int& n,int k=1){n=lower(n+k,MaxCounter);}
int bits(uint64_t mask){int n=0;while(mask){++n;mask&=mask-1;}return n;}
float sq(float a){return a*a;}
V operator+(V a,V b){return {a.x+b.x,a.y+b.y};}
V operator-(V a,V b){return {a.x-b.x,a.y-b.y};}
V operator*(V a,float b){return {a.x*b,a.y*b};}
float dot(V a,V b){return a.x*b.x+a.y*b.y;}
float len2(V a){return dot(a,a);}
V normal(V a,V fallback={1,0}){float q=len2(a);return q<.00001f?fallback:a*(1/std::sqrt(q));}
V clip(V a,float m){return len2(a)>sq(m)?normal(a)*m:a;}
V side(V a){return {-a.y,a.x};}
V angle(float radians){return {std::cos(radians),std::sin(radians)};}
V rot(V a,float radians){V b=angle(radians);return a*b.x+side(a)*b.y;}
float segment(V p,V a,V b){
    V d=b-a;
    float f=higher(0.f,lower(1.f,dot(p-a,d)/higher(.00001f,len2(d))));
    return len2(p-a-d*f);
}
float decay(float& n,float t=Dt){return n=higher(0.f,n-t);}
// Float countdowns of up to 20 s can leave 0.000133 s at 60 Hz.
// Bound that drift on combat effects without rounding partial steps,
// altering encounter schedules or changing the v2012 timer layout.
static float tickEffect(float& seconds){
    return seconds=seconds<=Dt+.00015f?0.f:seconds-Dt;
}
uint32_t draw(Run& r){
    uint32_t x=r.rng;
    x^=x<<13; x^=x>>17; x^=x<<5;
    return r.rng=x;
}
int toss(Run& r,int choices){return static_cast<int>(draw(r)%static_cast<uint32_t>(choices));}
float random01(Run& r){return static_cast<float>(draw(r)>>8)/16777216.f;}
V randomPos(Run& r,float m){return angle(Tau*random01(r))*m;}
float difficulty(const Run& r){return std::sqrt(static_cast<float>(lower(100,r.wave)-1));}
thread_local Team* group=nullptr;
int rewardValue(Run& r,int base){
    int extra=base*r.challenge().loot+r.rules.carry;
    r.rules.carry=extra%100;
    return base+extra/100;
}
void earn(Run& r,int base=1){
    count(r.coins,rewardValue(r,base));
}
// Only the world pays kills. Time, occupancy, pickups and damage never
// enter the XP budget. Preserve the old bank field solely for save layout.
void experience(Run& r,float value){
    const int allies=group?higher(0,group->count-1):0;
    r.xp+=value*(r.act.active?.615f*ActXPScale:.44f)/(1+.31f*allies);
}
static float levelLife(const Run& r,int type,int level){
    if(!wideFen(r.act))return 1.f;
    return 1.f+lower(11,higher(0,level-1))*(type>=15?.014f:.035f);
}
static void advanceLevel(Run& r){
    const int prior=r.level;
    count(r.level);
    if(!wideFen(r.act)||prior>=12)return;
    for(int i=0;i<r.nEnemies;++i){
        auto& e=r.enemies[i];
        const float scale=levelLife(r,e.type,r.level)/levelLife(r,e.type,prior);
        e.maxHp*=scale;e.hp*=scale;
    }
}
static int marchParty(const Run& r,V p,float radius);
static bool nearMarch(const Run& r,V p,float radius);
// World rewards use the union of connected purchases, irrespective of who
// picks up the shrine or lands the last hit. Each event is still paid once.
bool sharedForge(const Run& r,int index){
    if(!group)return r.meta[index]!=0;
    for(int i=0;i<4;++i)if((group->connected&(1<<i))&&group->heroes[i].meta[index])return true;
    return false;
}
void emit(Run& r,int kind,V a,float value=0,V b={},V c={},int recipient=-1,int owner=-1,int family=PhysicalHit){
    if(group&&kind==Fire)++group->attacks[group->current];
    if(group&&kind==PowerCast)++group->spells[group->current];
    if(kind==PowerCast||kind==PowerWave)c.x=float(r.pilot+1);
    Fx fx{kind,a,b,c,value};
    const int seat=owner>=0?owner:group?group->current:0;
    if(kind==Fire||kind==PowerCast||kind==PowerWave||kind==Dash||kind==PetStrike||
       kind==PetEnd||kind==BoneBurst||kind==Heal||kind==Supplement||kind==EmberPulse||
       (kind>=SteamBurst&&kind<=SoulFire)||kind==ShardGain)fx.owner=seat;
    if(kind==Heal||kind==Supplement)fx.recipient=recipient>=0?recipient:seat;
    fx.family=family;
    if(kind==Fire)fx.attack=weaponBeat(r);
    queueFx(r.fx,r.nFx,fx);
}
void zone(Run& r,int kind,V a,float radius,float delay,int source=-1,V b={},bool byMonster=false){
    if(r.nZones>=MaxZones)return;
    r.zones[r.nZones++]={a,b,radius,delay,delay,kind,source,unsigned(byMonster)};
}
static void monsterZone(Run& r,int kind,V a,float radius,float delay,int type,V b={},int site=0){
    zone(r,kind,a,radius,delay,type,b,ordinaryMonster(site,type));
}
void protect(Run& r,float n){
    if(r.pending==9)return;
    const float before=r.shield;
    r.shield=lower(r.shieldCap(),r.shield+n);
    if(r.shield<=before)return;
    int target=group?group->current:0;
    // A ward may be cast directly on a teammate's personal record.
    // The host still publishes from the one shared world queue.
    if(group && &r!=&group->world)
        for(int i=0;i<4;++i)if(&r==&group->heroes[i]){target=i;break;}
    emit(group?group->world:r,Supplement,r.p,r.shield-before,{},{},target,-1,ShieldGain);
}
void heal(Run& r,float n){
    if(r.hp<=0)return;
    n=recovery(r,n);
    if(const float excess=overhealShield(r,n);excess>0)protect(r,excess);
    if(r.hp>=r.maxHp)return;
    if(group)group->scores[group->current].heals+=lower(n,r.maxHp-r.hp);
    r.healing+=lower(n,r.maxHp-r.hp);
    int recipient=group?group->current:0;
    if(group && &r!=&group->world)
        for(int i=0;i<4;++i)if(&r==&group->heroes[i]){recipient=i;break;}
    emit(group?group->world:r,Heal,r.p,lower(n,r.maxHp-r.hp),{},{},recipient);
    r.hp=lower(r.maxHp,r.hp+n);
}
void secret(Run& r,uint32_t bit){
    if((r.secrets&bit)!=0)return;
    r.secrets|=bit;
    emit(r,Secret,r.p,15);
    earn(r,15);
}
static bool buried(const Run& r,const Enemy& e){
    return !e.type&&e.phase&&wideFen(r.act)&&e.age<.64f+.29f*(e.uid%3);
}
Enemy* nearest(Run& r,V p,int skip=-1,float range=100,int skip2=-1){
    Enemy* target=nullptr;
    float d=range*range;
    for(int i=0;i<r.nEnemies;++i){
        Enemy& e=r.enemies[i];
        if(r.act.active&&((e.type==20&&e.age<Entrance)||buried(r,e)||crossesWall(r.act,p,e.p,.05f)))continue;
        float dst=len2(e.p-p);
        if(e.hp>0&&e.uid!=skip&&e.uid!=skip2&&dst<d){d=dst;target=&e;}
    }
    return target;
}
void ignite(Run& r,Enemy& e,float seconds){
    // A shorter burn must not take over the other player's damage, credit
    // or Pyromancy multiplier while the stronger timer is still running.
    if(seconds<=e.burn)return;
    if(group)group->igniter[&e-r.enemies]=uint8_t(group->current);
    e.burn=seconds;
}
void combo(Run& r,int kind,V point){
    if(r.vault.flare>.9f)return;
    r.vault.combo=kind;r.vault.flare=1.65f;r.vault.flashAt=point;
    emit(r,Spark,point,2.7f);
}
#include "RelicHooks.inl"
#include "Runes.inl"
void hit(Run& r,Enemy& e,float n,bool crit=false,bool direct=false,bool reaction=false,int family=PhysicalHit,bool melee=false,bool derived=false){
    if(e.hp<=0||(r.act.active&&e.type==20&&e.age<Entrance)||buried(r,e))return;
    // A weapon swing is a direct hit for the forge, but a sword never
    // becomes a projectile for a shield bearer or a late escort.
    const bool weapon=(direct||melee)&&!reaction&&!derived;
    if(n>0)n*=runeHit(r,e,weapon,crit,reaction,family);
    // Test the facing before a hero consumes frost or fire for a combo.
    // Shattering a frozen guard should not restore its armour mid-hit.
    const bool guarded=e.type==5&&e.chill<=0&&e.burn<=0;
    const bool warded=e.ward&&n>=5;
    bool resisted=warded;
    if(warded){e.ward=0;n*=.55f;emit(r,Spark,e.p,1.6f);}
    if(e.mark>0)n*=MarkMultiplier;
    if(r.route.flags){
        if(r.route.trail[5]==2)n*=1.16f;
        if(r.route.sigils&1)n*=1.12f;
        if((r.route.sigils&16)&&e.type>=15)n*=1.4f;
    }
    if(r.charm==2&&(e.elite>=0||e.type>=15))n*=1.3f;
    if(!r.act.active&&n>=5&&!reaction&&!(e.burn>0&&e.chill>0)&&!(e.mark>0&&(e.chill>0||e.burn>0))){
        // Kept only for old arena challenges. Act I pairs never spend
        // a teammate's element or grant a second hidden Mark multiplier.
        if((r.pilot==1||r.pilot==5)&&e.chill>0){
            e.chill=0;n+=72;e.mark=higher(e.mark,2.f);combo(r,1,e.p);
        }else if((r.pilot==2||r.pilot==3)&&e.mark>0){
            n*=1.35f;combo(r,2,e.p);
        }else if((r.pilot==0||r.pilot==7)&&e.burn>0){
            e.burn=0;n+=64;protect(r,3);combo(r,3,e.p);
        }else if(r.pilot==6&&e.burn>0){
            e.burn=0;n+=85;e.chill=higher(e.chill,3.f);combo(r,5,e.p);
        }
    }
    if(guarded&&direct){
        const V toHero=normal(r.p-e.p);
        if(!r.act.active||toHero.x*e.dir.x+toHero.y*e.dir.y>.25f){n*=.48f;resisted=true;}
    }
    if(e.elite==3&&direct&&!wideFen(r.act))n*=.42f;
    // A pulse breaks the swarm's formation. A direct shot still has value
    // but cannot scatter it indefinitely with a stream of burn ticks.
    if(e.breed==3&&!weapon&&n>=5&&!reaction&&e.mark<.35f){
        e.mark=1.18f;e.warn=0;e.clock=1.35f;
        e.vel=normal(e.p-r.p)*8.f;
    }
    if(e.type>=15&&e.phase>0)n*=.9f;
    if(e.type>=20&&direct)n*=.76f;
    // Late elite escorts wear armour against projectiles. Powers and elemental damage bypass it.
    if(e.elite>=0&&direct&&r.wave>15)n*=.65f;
    n*=1+(roll(r.gear.blade)+roll(r.gear.pieces[0]))*.01f;
    if(r.pilot==2&&r.spec==1&&crit)n*=1.30f;
    if(r.pilot==4&&r.spec==2&&e.burn>0)n*=1.25f;
    if(crit&&legendary(r.gear,1))n*=1.25f;
    if(legendary(r.gear,0)&&e.hp<e.maxHp*.3f)n*=1.25f;
    if(setCount(r.gear,1)>=2)n*=1.08f;
    const int blade=design(r.gear.blade);
    if(blade==1&&e.hp<e.maxHp*.35f)n*=1.18f;
    if(blade==2&&crit)n*=1.2f;
    if(blade==3&&e.type>=15)n*=1.14f;
    if(blade==4&&e.mark>0)n*=1.18f;
    if(e.type>=20&&r.ritual.uid>0&&r.ritual.uid==e.uid){
        if(r.ritual.phase==0)n=lower(n,higher(0.f,e.hp-e.maxHp*.67f));
        if(r.ritual.phase==1)n=lower(n*.12f,higher(0.f,e.hp-1));
    }
    if(wideFen(r.act)&&e.elite>=0&&e.type<15){
        const bool duel=encounterTarget(r.act)&&(e.uid&0xffffff)==encounterTarget(r.act);
        if(duel&&e.age<5.5f&&e.hp<e.maxHp*(.86f-.15f*e.age))n*=.21f;
        if(duel||e.age<1.6f){
            float threshold=e.maxHp*(duel?.075f:.29f);
            if(n>threshold)n=threshold+(n-threshold)/(2+(n-threshold)/threshold);
        }
    }
    if(wideFen(r.act)&&e.type>=16&&e.type<=18){
        // Soften a single outsized strike and simultaneous companion hits.
        // The shell fractures with time. Every hit still inflicts damage.
        const float chip=e.maxHp*.044f;
        if(n>chip)n=chip+(n-chip)/(3.f+(n-chip)/(.095f*e.maxHp));
        if(e.age<6.5f&&e.hp<e.maxHp*(.89f-.137f*e.age))n*=.19f;
    }
    const float real=higher(0.f,lower(n,e.hp));
    if(group){
        auto& score=group->scores[group->current];
        score.damage+=real;
        score.best=higher(n,score.best);
    }
    r.bestHit=higher(r.bestHit,n);
    r.dealt+=real;
    if(group)group->attacker[&e-r.enemies]=uint8_t(group->current);
    e.hp-=n;
    if(n>=2)e.flash=.08f;
    if(real>0){
        const int seat=group?group->current:0;
        Fx fx{n>=2?(crit?Critical:Impact):Supplement,e.p,
              {float(seat),e.uid<=16777216?float(e.uid):0.f},normal(e.p-r.p),real};
        fx.owner=seat;fx.family=family;fx.guarded=resisted;
        if(direct&&weapon&&completesOrbPair(r,e))fx.attack=OrbPairContact;
        queueFx(r.fx,r.nFx,fx);
        // Commit credit and damage before on-hit effects. A reaction is
        // allowed to finish the victim without the parent reclaiming it.
        if(weapon)relicHit(r,e,n,crit,true);
    }
}
// Contact means intersection with the target's footprint, including tangency.
bool touchesDisc(V center,float radius,V point,float body){
    return len2(point-center)<=sq(radius+body);
}
#include "Fusions.inl"
void pulse(Run& r,V p,float radius,float dmg,bool chill=false,bool knock=false,int effect=Pulse,float tag=0){
    emit(r,effect,p,radius,{},{tag,dmg});
    AreaFusion area{p};
    for(int i=0;i<r.nEnemies;++i){
        Enemy& e=r.enemies[i];
        if(e.hp<=0||!touchesDisc(p,radius,e.p,e.r))continue;
        const float prior=e.hp;
        if(chill)e.chill=higher(e.chill,2.f);
        hit(r,e,dmg,false,false,false,effect==BoneBurst?MinionHit:chill?FrostHit:
            effect==EmberPulse?FlameHit:BlastHit);
        if(effect==BoneBurst)r.powerDamage+=lower(prior,prior-e.hp);
        if(effect==EmberPulse&&r.perks[45]&&e.hp>0)ignite(r,e,burnTime(r));
        if(knock&&e.type<15)e.vel=normal(e.p-p)*16.f;
        area.consider(r,e);
    }
    area.resolve(r);
}
void lightning(Run& r,V p,int times,float dmg,int skip=-1){
    int previous=-1;
    for(int i=0;i<times;++i){
        Enemy* e=nearest(r,p,skip,15,previous);
        if(!e)break;
        emit(r,Chain,p,dmg,e->p,{float(i),float(times)});
        hit(r,*e,dmg,false,false,false,ArcHit);
        if(r.perks[38]&&e->hp>0){ignite(r,*e,float(r.rankValue(38)));fuse(r,*e);}
        if(r.pilot==3&&r.art(3)&&
           (i+1==times||!nearest(r,e->p,e->uid,15,skip)))
            pulse(r,e->p,2.5f,float(r.art(3)));
        p=e->p;
        previous=skip;skip=e->uid;
    }
}
void hurt(Run& r,float n,int source,int attack=0,V incoming={},bool byMonster=false,unsigned arcRole=0){
    if(r.invuln>0||r.dead||guardianShot(r)>=0)return;
    if(r.act.active&&source>=0){
        if(source==20)n*=KingDamageScale;
        else if(byMonster)n*=MonsterDamageScale;
    }
    n*=1+higher(0.f,difficulty(r)-1.8f)*.135f;
    const float stress=pressure(r);
    n*=1+stress*.34f;
    n*=1-resistance(r);
    if(r.route.sigils&8)n*=.85f;
    n*=.01f*r.challenge().damage+(r.route.tier==3?.2f:0.f);
    if(wildFen(r.act))n*=FenDamage*r.survey.scale(2);
    if(wideFen(r.act))n*=1+.014f*lower(11,r.level-1);
    // More pressure only while allies can actually support this player.
    if(group&&braidedFen(r.act))n*=1+.035f*higher(0,marchParty(r,r.p,17.f)-1);
    // Late Survival hits can pierce a fraction of stacked guard. A dodge still negates the full hit.
    const float absorbed=lower(r.shield,n*(1-.32f*stress));
    r.blocked+=absorbed;
    relicHurt(r,absorbed);
    if(r.armour==Frostmail)pulse(r,r.p,6,25,true);
    if(r.armour==Briars)pulse(r,r.p,5,90);
    r.streak=0;
    r.invuln=(r.meta[11]?.95f:.76f)*(1-.26f*stress);
    r.flash=.2f;
    r.incoming+=n;
    r.lastHit=source;
    const float loss=lower(r.hp,n-absorbed);
    r.hp-=n-absorbed;
    r.shield-=absorbed;
    if(r.perks[42])pulse(r,r.p,6,float(r.rankValue(42)),false,true);
    if(r.perks[43])r.frenzy=higher(r.frenzy,float(r.rankValue(43)));
    Fx injury{Hurt,r.p,{loss,absorbed},normal(incoming,{}),n};
    injury.recipient=group?group->current:0;
    injury.attack=attack;injury.foe=source>=0&&source<NTypes?source+1:0;
    // Store the index at impact. The viewer may have changed regions by
    // the time this personal history line is opened.
    if(source==20)injury.chapterMark=unsigned(r.campaign.ruler()+1);
    else if(arcRole&&source>=0)injury.chapterMark=unsigned(r.campaign.place()+1);
    injury.broken=absorbed>0&&r.shield<=0;
    queueFx(r.fx,r.nFx,injury);
    if(r.hp<=0){
        if(r.perks[58]>r.rules.spent){
            ++r.rules.spent;
            r.hp=r.maxHp*.8f;
            r.invuln=3;
            for(int j=r.nShots-1;j>=0;--j)if(r.shots[j].hostile)r.shots[j]=r.shots[--r.nShots];
            pulse(r,r.p,10,150,false,true);
            emit(r,Heal,r.p,r.hp);
        }else{
            r.hp=0;r.dead=true;r.reward=false;r.gift=Normal;
        }
    }
}
float heroShotLife(const Run& r,float life){
    return life*(1.f+.01f*r.rankValue(10))*(r.pending==2?.7f:1.f);
}
float heroShotRadius(const Run& r){
    return (r.perks[13]?.28f:.14f)+(r.pilot==2?.1f:0.f);
}
void shoot(Run& r,V p,V v,float dmg,float life,int src=-1,int style=0,bool manual=false){
    if(r.nShots>=MaxShots)return;
    Shot& s=r.shots[r.nShots++];
    s={};
    if(group){s.owner=uint8_t(group->current);s.track=(++group->shotSerial)&16383;}
    s.p=p;s.vel=v;s.source=src;s.dmg=dmg;s.life=life;s.hostile=src>=0;s.style=style;
    if(s.hostile){s.r=style==2?.31f:.18f;return;}
    // Forge mines never inherit a weapon talent, even without a secondary flag.
    const bool primary=weaponShot(s);
    s.crit=primary&&random01(r)<critChance(r,manual);
    s.dmg=shotDamage(r,dmg,primary,s.crit);
    s.vel=v*missileSpeed(r);
    s.life=heroShotLife(r,life);
    if((s.style&ShotForm)==MineShot){s.life=4;s.r=.47f;s.pierce=0;return;}
    s.r=heroShotRadius(r);
    s.pierce=projectilePierce(r);
    if(r.pilot==8&&r.talent(3)&&weaponShot(s))++s.pierce;
    if(r.pilot==3&&r.path==2&&weaponShot(s))++s.pierce;
    if(r.pilot==6&&r.path==2&&weaponShot(s)&&!(s.style&CoreShot))++s.pierce;
    if((s.style&ShotForm)==BladeShot){s.r+=.18f;++s.pierce;}
}
void spread(Run& r,V p,int countShots,float speed,float dmg,int src=-1,float offset=0,int style=0){
    for(int i=0;i<countShots;++i)shoot(r,p,angle(offset+Tau*i/countShots)*speed,dmg,src>=0?6.f:1.2f,src,src>=0?style:style|Secondary);
}
#include "PathCombat.inl"
#include "Disciplines.inl"
// The swing intersects enemy discs in a horizontal sector. Cleaves bypass shields and armour.
// First Strike belongs to the owner of the shot or blade, even if a
// teammate or damage over time has already injured the target.
float opening(Run& r,Enemy& e){
    if(!r.perks[11]||(r.act.active&&e.type==20&&e.age<Entrance))return 1;
    const unsigned mask=1u<<(group?group->current:0);
    if(e.opened&mask)return 1;
    e.opened|=mask;
    return 1+.01f*r.rankValue(11);
}
#include "WeaponCombat.inl"
#include "ChapterPlay.inl"
// Velocity is a combination of AI steering and a short knockback impulse.
// Predict only at release. The projectile still flies and collides normally.
static float movementRate(const Run& r){return (r.act.active?EnemyMovement:1.f)*(1.f+lower(.9f,.18f*difficulty(r)))*(1+.14f*pressure(r)+.065f*r.rules.challenge);}
static V enemyDrift(const Enemy& e,V d,float d2,V heading,bool fen,const Run* scene=nullptr){
    int type=e.type;
    V flank=side(d)*((e.uid%2)?1.f:-1.f);
    auto orbit=[&](float distance,float angular){return d*(d2>sq(distance)?2.2f:d2<sq(distance-2)?-1.6f:0.f)+flank*angular;};
    if(fen){
        if(scene&&(e.arcRole||type==20)){
            const int chapterNumber=e.arcRole?chapter_play::territory(*scene):chapter_play::chief(*scene);
            if(chapterNumber>=0)return chapter_play::stride(e,d,flank,d2,chapterNumber);
        }
        // Match the same steering in prediction and in the authoritative tick.
        if(type==6&&e.phase)return e.clock<.59f?V{}:orbit(7.f,1.77f);
        switch(e.breed){
        case 1:return orbit(7,1.35f);
        case 2:return d*2.6f+flank*(1.15f*std::sin(2*e.age));
        case 3:return e.mark>0?flank*.8f:d*3.45f+flank*(2.5f*std::sin(6*e.age));
        case 4:return d*1.82f;
        case 5:return orbit(8,1.44f);
        case 6:return orbit(6,2.05f);
        case 7:return d*1.75f+flank*.82f;
        case 8:return d*3.04f+flank*(d2>sq(4)?3.5f:.7f);
        }
        if(type==11&&e.r==.89f)return {};
        if(type==15)return e.clock<.42f?V{}:d*3.45f;
        if(type==16)return e.clock<.62f?V{}:d*2.15f;
        if(type==17)return e.clock<.42f||e.action%3==1?V{}:orbit(6.f,3.4f);
        if(type==18)return e.clock<.46f?V{}:orbit(5.f,e.phase?4.3f:3.25f);
        if(type==20)return e.clock<.58f?V{}:orbit(7.f,e.phase?2.65f:1.85f);
    }
    V drift=d*2.6f;
    switch(type){
        case 1:drift=d*2.2f;break;
        case 2:drift=e.clock<.44f?V{}:orbit(10,.95f);break;
        case 3:drift=d*1.95f;break;
        case 4:drift=d*3.6f+flank*(3.8f*std::sin(5*e.age));break;
        case 5:drift=e.chill>0||e.burn>0?d*2.1f:d*(e.clock<.65f?1.1f:2.35f);break;
        case 6:drift=d*4.5f;break;
        case 7:drift=orbit(13,.25f);break;
        case 8:drift=orbit(15,.6f);break;
        case 9:drift=e.clock<.54f?V{}:orbit(8,3.8f);break;
        case 10:drift=d*1.4f+flank*1.8f;break;
        case 11:drift=e.age<3?d*2.5f:(e.clock<.8f?V{}:orbit(10,1.2f));break;
        case 12:drift=heading*3.7f;break;
        case 13:drift=orbit(5,2.6f);break;
        case 14:drift=d*1.5f;break;
        default:if(type>=15)drift=orbit(type%2?8.f:5.f,1.3f)*(e.phase?1.3f:1.f);break;
    }
    return drift;
}
static V intercept(const Run& r,const Enemy& e,float speed,float life){
    const Run* prey=&r;
    int seat=group?group->current:0;
    if(group){
        float closest=len2(e.p-r.p);
        for(int i=0;i<4;++i)if(group->connected&(1<<i)){
            const auto& h=group->heroes[i];
            if(i==group->current||h.dead)continue;
            const float dst=len2(h.p-e.p);
            if(dst<closest){closest=dst;prey=&h;seat=i;}
        }
    }
    const V relative=e.p-r.p;
    const V toward=prey->p-e.p,d=normal(toward);
    const V heading=e.type==12?normal(toward+prey->velocity*.42f):d;
    const V drift=enemyDrift(e,d,len2(toward),heading,r.act.active,&r)*movementRate(r);
    const float rate=(e.chill>0?(e.type<15?.34f:.68f):1.f)*(r.slow>0?.1f:1.f);
    const float horizon=lower(.8f,life*(1+.01f*r.rankValue(10))*(r.pending==2?.7f:1.f));
    V delta=relative;
    // Fixed-point flight time includes the limited charge and the decaying kick.
    for(int j=0;j<3;++j){
        const float t=lower(horizon,std::sqrt(len2(delta))/speed);
        const float move=higher(0.f,t*rate-e.warn);
        if(e.rush>0)delta=relative+e.dir*(lower(e.rush,move)*rushSpeed(e.type,r.act.active));
        else if((e.type>=20&&e.phase&&!e.action)||(prey->pilot==2&&prey->power.ticks&&(e.powerHit&(1<<seat))&&e.type<15))return normal(relative);
        else delta=relative+drift*move+e.vel*(rate*Dt*10.f*(1-std::pow(.90f,t/Dt)));
    }
    return normal(delta,normal(relative));
}
constexpr float ScytheReturnLife=.53f;
float autoReach(const Run& r,const AttackProfile& w){
    // Only forward attacks count. Rear shots alone cannot reach the target.
    float reach=w.arc.x;
    if(w.count+r.rankValue(0)>0){
        float life=heroShotLife(r,w.life);
        // guideShot turns the central blade BEFORE the next movement tick.
        // Side shots are angled and cannot guarantee a hit on the aim line.
        if(r.pilot==7)life=Dt*std::ceil(higher(0.f,life-ScytheReturnLife)/Dt);
        const float radius=heroShotRadius(r)+(r.pilot==0?.18f:0.f)+
            (r.pilot==1&&r.signature.strikes==1?.18f:r.pilot==6?.06f:0.f);
        reach=higher(reach,w.speed*missileSpeed(r)*life+radius);
    }
    return reach;
}
void fire(Run& r,Input input){
    if(r.event==SilenceEvent)return;
    Enemy* e=nearest(r,r.p,-1,r.act.active?19.f:100.f);
    bool manual=input.manual&&len2(input.aim)>.0001f;
    if(!e&&!manual)return;
    const int k=r.pilot;
    const auto w=attackProfile(r);
    const bool hammer=k==4&&r.act.active;
    V aim=manual?normal(input.aim):normal(e->p-r.p);
    r.dir=aim;
    if(r.fire>0)return;
    if(!manual&&r.act.active){
        const float range=autoReach(r,w)+e->r;
        if(len2(e->p-r.p)>sq(r.weapon==Stormbow?higher(range,15.f):range))return;
    }
    const V lead=manual?aim:intercept(r,*e,w.speed*missileSpeed(r),w.life);
    if(!manual&&!hammer&&(!w.arc.x||len2(e->p-r.p)>sq(w.arc.x+e->r)))r.dir=aim=lead;
    const auto u=r.perks;
    const float interval=attackInterval(r,r.signature.strikes);
    const int phase=r.signature.strikes;
    emit(r,Fire,r.p,static_cast<float>(k),aim,w.arc);
    if(w.arc.x>0)swing(r,aim,w.arc,manual);
    if(r.weapon==Stormbow)lightning(r,r.p,2,14);
    const int n=w.count+r.rankValue(0);
    for(int j=0;j<n&&r.nShots<MaxShots;++j){
        const bool core=j==n/2;
        float arc=(j-(n-1)*.5f)*(k==1?.18f:k==3?.55f:.23f);
        if(!manual&&n%2==0&&core)arc=0;
        if(k==4&&!hammer)arc+=random01(r)*.2f-.1f;
        const float scale=volleyScale(r,j,n,!group||group->count==1,phase);
        int flags=core?CoreShot:0;
        if(core&&k==0)flags|=BladeShot;
        if(core&&k==1&&phase==1)flags|=Tempered;
        V from=r.p;
        V bearing=rot(lead,arc);
        if(k==3&&j>=u[0]&&j<n-u[0]){
            // Cross the two paths in front of the caster. Do not launch
            // behind the cover that stopped a preceding blink.
            const float lateral=(j-(n-1)*.5f)*1.05f;
            from=walkRoom(r,r.p,r.p+side(lead)*lateral,.12f);
            bearing=normal(r.p+lead*4.f-from,lead);
        }
        shoot(r,from,bearing*w.speed,w.frontShot(j,n)*scale,w.life,-1,flags,manual);
        auto& launched=r.shots[r.nShots-1];
        if(core){
            if(k==1&&phase==1){launched.r+=.18f;launched.pierce+=2;}
            if(wildFen(r.act)&&(k==3||k==8||k==7))++launched.pierce;
            if(k==6){launched.pierce+=shardPierce(r);launched.r+=.06f;}
        }
    }
    if(k==0&&r.signature.surge>0)
        shoot(r,r.p,lead*w.speed,w.shot,.77f,-1,Secondary|BladeShot);
    if(k==3&&r.art(5)){
        const float flank=(r.signature.strikes&1)?-1.8f:1.8f;
        r.signature.strikes=(r.signature.strikes+1)%2;
        const V from=walkRoom(r,r.p,r.p+side(lead)*flank,.14f);
        shoot(r,from,normal(r.p+lead*4-from,lead)*w.speed,float(r.art(5)),w.life,-1,Seeking,manual);
    }
    for(int j=0;j<r.rankValue(1);++j)
        shoot(r,r.p,rot(aim,.32f*(j-(r.rankValue(1)-1)*.5f))*(-w.speed),w.shot,w.life,-1,0,manual);
    if(u[55])spread(r,r.p,r.rankValue(55),25,9,-1,Tau*.25f,Seeking);
    r.fire+=interval;
}
int heroBit(){return group?1<<group->current:1;}
float groupHealth(int n,bool act,int type){
    const int allies=n-1;
    // The extra bodies in an act wave scale separately from its health.
    const float base=(1.f+.70f*allies)*(act&&n>2?1.f+.055f*(n-2):1.f);
    if(!act)return base;
    if(type>=20)return base*(1+.39f*allies);
    if(type>=15)return base*(1+.18f*allies);
    // Count only nearby heroes at encounter fronts. Wider packs already
    // add attacks, so scale life independently of the local hit modifier.
    return base*(1+(type==11?.24f:.165f)*allies);
}
void targetHero(Run& r,V pos,V end,bool line){
    if(!group)return;
    float best=1.e10f;int index=group->current;
    for(int i=0;i<4;++i)if(group->connected&(1<<i)){
        const auto& h=i==group->current?r:group->heroes[i];
        float dist=line?segment(h.p,pos,end):len2(pos-h.p);
        if(!h.dead&&dist<best){index=i;best=dist;}
    }
    group->select(index);
}
#include "Volley.inl"
void projectiles(Run& r,float dt){
    auto u=r.perks;
    for(int i=r.nShots-1;i>=0;--i){
        Shot& s=r.shots[i];
        if(group&&!s.hostile&&s.owner!=group->current)group->select(s.owner);
        float delta=s.hostile?dt:Dt;
        if(!s.hostile)guideShot(r,s);
        if(s.life<=0){s=r.shots[--r.nShots];continue;}
        V prev=s.p;
        s.p=s.p+s.vel*delta;
        s.life-=delta;
        if(r.vault.room&&len2(s.p-constrainRoom(r,s.p))>.36f)s.life=0;
        if(r.act.active){
            if(crossesWall(r.act,prev,s.p,s.r)){s=r.shots[--r.nShots];continue;}
            if(!onTrail(r.act,s.p,-.6f))s.life=0;
        }
        else if(len2(s.p)>sq(Arena+.6f)){
            if(r.event==13){
                V n=normal(s.p);
                s.vel=s.vel-n*(2*dot(s.vel,n));s.p=n*Arena;
            }else s.life=0;
        }
        if(s.hostile){
            const Field* cover=fields(r.biome);
            if(guardianFloor(r))for(int j=0;j<4;++j)
                if(!(r.vault.broken&(1<<j))&&segment(pillar(j),prev,s.p)<sq(1.15f+s.r)){
                    emit(r,Spark,s.p);s.life=0;break;
                }
            for(int j=0;j<4&&!r.act.active&&!r.vault.room&&!guardianFloor(r);++j)if(segment(cover[j].point,prev,s.p)<sq(cover[j].radius+s.r)){
                emit(r,Spark,s.p);s.life=0;break;
            }
            targetHero(r,prev,s.p,true);
            if(s.life>0 && segment(r.p,prev,s.p)<sq(ArrowReach+s.r)){
                if(r.dashTime>0&&u[19]){
                    if(group)s.owner=uint8_t(group->current);
                    s.hostile=false;s.vel=s.vel*-2.f;s.dmg*=r.rankValue(19);s.style=Seeking|Secondary;s.life=1.4f;
                    count(r.parries);
                    if(windingFen(r.act))parryArts(r);
                }else{
                    s.life=0;
                    hurt(r,s.dmg,s.source,1,s.vel*-1.f,ordinaryMonster(0,s.source));
                    if(i>=r.nShots||!r.shots[i].hostile)return; // revival compacted the hostile shots
                }
            }
        }else{
            for(int j=0;j<r.nEnemies;++j){
                Enemy& e=r.enemies[j];
                if(e.uid==s.last||!targetable(r,e)||segment(e.p,prev,s.p)>sq(s.r+e.r))continue;
                impactShot(r,s,e);
                s.last=e.uid;
                if(s.pierce==0){
                    if(r.pilot==7&&weaponShot(s)&&(s.style&CoreShot)&&!(s.style&Returning)){
                        s.life=lower(ScytheReturnLife,s.life);
                    }else s.life=0;
                }else{
                    --s.pierce;
                    if(u[3]&&!(s.style&Returning)){
                        if(Enemy* next=nearest(r,e.p,e.uid,16))s.vel=normal(next->p-e.p)*std::sqrt(len2(s.vel));
                    }
                }
                break;
            }
        }
        if(s.life<=0)s=r.shots[--r.nShots];
    }
}

#include "Starfall.inl"
#include "Techniques.inl"
#include "Powers.inl"
void pilot(Run& r,Input input){
    // Preserve steering, but never spend a manual cooldown while the
    // guardian is immune and the local action bar is off camera.
    if(guardianShot(r)>=0)input.cast=input.skill=input.dash=false;
    auto u=r.perks;
    tickEffect(r.invuln);decay(r.flash);tickEffect(r.frenzy);
    tickEffect(r.modLock);tickEffect(r.dashCD);tickEffect(r.slow);tickEffect(r.pulse);tickEffect(r.ward);tickEffect(r.grace);
    V move=clip(input.move,1.f);
    tickEffect(r.blessed);
    if(r.resonance.lock)--r.resonance.lock;
    advanceArts(r);
    if(decay(r.attune)==0&&!r.vault.room&&!guardianFloor(r)&&!r.act.active&&nearSite(r)){
        r.attune=12;
        if(r.biome==0)heal(r,4);
        if(r.biome==1)protect(r,8);
        if(r.biome==2)decay(r.power.cooldown,2);
        if(r.biome==3)pulse(r,r.p,6,48,true);
        if(r.biome==4)r.frenzy=higher(r.frenzy,3.f);
        emit(r,Pulse,r.p,3);
    }
    tickEffect(r.power.cooldown);
    if(!r.tick&&r.resonance.has(SlowPulse))heal(r,r.maxHp*.008f);
    if(input.cast)beginPower(r,input);
    technique(r,input);
    advancePower(r);
    r.dashMax=dodgeDelay(r);
    if(input.dash&&r.dashCD==0&&r.dashTime==0){
        r.dashCD=r.dashMax;
        if(r.charm==1)heal(r,3);
        if(r.spec==2){
            if(r.pilot==0||r.pilot==2)spread(r,r.p,8,34,r.pilot==0?42.f:32.f);
            if(r.pilot==7)markRing(r,r.p,5,4);
        }
        if(r.pilot==6&&r.spec==1)pulse(r,r.p,5,24,true);
        if(setCount(r.gear,2)>=4)protect(r,5);
        if(legendary(r.gear,2))protect(r,3);
        r.dashDir=normal(move,normal(input.aim,r.dir));
        if(!r.act.active&&len2(r.p)>sq(17.f)&&dot(r.p,r.dashDir)>9)r.dashDir=normal(r.p)*-1;
        dashDisciplines(r);
        if(r.seal(1))switch(r.pilot){
            case 0:protect(r,5);break;
            case 1:pulse(r,r.p,3,24,false,true);break;
            case 2:markRing(r,r.p,5,3);break;
            case 3:decay(r.power.cooldown,.65f);break;
            case 4:heal(r,3);break;
            case 5:if(r.hp<r.maxHp*.5f)protect(r,7);break;
            case 6:pulse(r,r.p,3,16,true);break;
            case 7:decay(r.skill.cooldown,.9f);break;
            case 8:if(r.shield>0)heal(r,3);else protect(r,4);break;
        }
        dashArts(r);starfall(r,2,r.p);
        if(u[24])decay(r.power.cooldown,.1f*r.rankValue(24));
        r.dashTime=u[21]?.2f:.15f;
        r.invuln=higher(r.invuln,u[21]?.01f*r.rankValue(21):.34f);
        if(r.weapon==Comet)spread(r,r.p,3,30,32,-1,0,1);
        if(design(r.gear.cloak)==6)protect(r,3);
        if(r.pilot==5&&r.talent(4))heal(r,r.skill.active>0?4.f:2.f);
        if(r.pilot==2&&r.talent(4))protect(r,3);
        if(u[15])spread(r,r.p,r.rankValue(15),28,24);
        if(u[16]){
            // Resolve one swept capsule at take-off, not once per frame
            // inside the radius of a large opponent.
            V end=r.p;
            for(float left=r.dashTime;left>0;left-=Dt)
                end=walkRoom(r,end,end+r.dashDir*(42*lower(Dt,left)),.4f);
            for(int i=0;i<r.nEnemies;++i){
                auto& e=r.enemies[i];
                if(segment(e.p,r.p,end)<=sq(e.r+.8f)&&!crossesWall(r.act,r.p,e.p,.05f))
                    hit(r,e,float(r.rankValue(16)));
            }
        }
        if(r.pending==7)for(int i=0;i<4;++i){
            V p=walkRoom(r,r.p,r.p+r.dashDir*(1.65f*i),.4f);
            shoot(r,p,{},46,4,-1,MineShot);
        }
        if(u[17]){
            AreaFusion area{r.p};
            for(int i=0;i<r.nEnemies;++i){
                auto& foe=r.enemies[i];
                if(foe.hp>0&&len2(foe.p-r.p)<sq(float(r.rankValue(17)))){
                    ignite(r,foe,4);area.consider(r,foe);
                }
            }
            area.resolve(r);
            emit(r,Pulse,r.p,float(r.rankValue(17)));
        }
        if(u[22])protect(r,float(r.rankValue(22)));
        if(u[23]||r.pilot==0)r.frenzy=higher(r.frenzy,u[23]?.1f*r.rankValue(23):1.f);
        // Back in Stride extends Haste once, after the Knight, Momentum,
        // the school and Crimson Wake. An existing longer effect is safe.
        if(r.resonance.has(SecondWind)&&r.frenzy<5)r.frenzy=lower(5.f,r.frenzy+1);
        if(r.pilot==0)r.fire=0;
        if(u[57])lightning(r,r.p,r.rankValue(57),50);
        emit(r,Dash,r.p,0,walkRoom(r,r.p,r.p+r.dashDir*(42*r.dashTime),.4f));
    }
    if(r.dashTime>0){
        r.p=walkRoom(r,r.p,r.p+r.dashDir*(42*lower(Dt,r.dashTime)),.4f);
        if(tickEffect(r.dashTime)==0){
            if(u[18])pulse(r,r.p,float(r.rankValue(18)),12,true);
            if(r.pilot==4&&wideFen(r.act)&&r.line.ember>0){
                r.line.ember=0;
                emit(r,PowerWave,r.p,5);
                wardCircle(r,0,4);
            }
            if(r.pilot==1&&r.art(6))pulse(r,r.p,float(r.art(6)),24,false,true);
            if(r.pilot==4&&r.art(6))imprint(r,4,float(r.art(6)));
            if(r.pilot==5&&r.art(7))pulse(r,r.p,4,r.art(7)*(1.f+(1.f-r.hp/r.maxHp)));
            if(r.pilot==8&&r.art(7)){
                int j=0;
                for(auto& pet:r.skill.minions)if(pet.life>0){
                    pet.p=walkRoom(r,r.p,r.p+angle(Tau*j++/5)*1.4f,.3f);
                    pet.wait=0;
                    emit(r,Spark,pet.p,.65f);
                }
            }
        }
    }else{
        float speed=stride(r);
        r.velocity=r.velocity*.65f+move*(speed*.35f);
        r.p=walkRoom(r,r.p,r.p+r.velocity*Dt,.4f);
        if(len2(move)>.05f)r.dir=normal(move);
    }
    if(r.vault.room)r.p=constrainRoom(r,r.p,.4f);
    r.fire=higher(-.016f,r.fire-Dt);
    fire(r,input);
    if(r.pulse<=0){
        r.pulse=1;
        if(r.pending==6){
            emit(r,Pulse,r.p,4);
            for(int i=0;i<r.nShots;++i){
                Shot& s=r.shots[i];
                if(!s.hostile||len2(s.p-r.p)>16)continue;
                count(r.parries);
                if(group)s.owner=uint8_t(group->current);
                s.hostile=false;s.vel=s.vel*-2;s.dmg*=3;s.style=Seeking|Secondary;s.life=1.4f;
            }
        }
        if(r.pending==9){
            pulse(r,r.p,9,72);
            for(int i=0;i<r.nEnemies;++i){
                Enemy& e=r.enemies[i];
                if(e.type<15&&len2(e.p-r.p)<81)e.vel=normal(r.p-e.p)*18;
            }
        }
        if(auraRadius(r)>0)pulse(r,r.p,auraRadius(r),u[45]?(r.pilot==4?55.f:27.f)*.01f*r.rankValue(45):27.f,false,false,EmberPulse,float(u[45]));
        if(u[46]&&r.hp<.35f*r.maxHp)heal(r,float(r.rankValue(46)));
        if(u[59]&&r.nEnemies){
            Enemy* biggest=nullptr;
            for(int i=0;i<r.nEnemies;++i){
                auto& e=r.enemies[i];
                if(e.hp>0&&!buried(r,e)&&(!biggest||e.maxHp>biggest->maxHp))biggest=&e;
            }
            if(biggest)pulse(r,biggest->p,3,float(r.rankValue(59)));
        }
    }
}

void spawn(Run& r,int type,V p,int elite=-1){
    // Bosses, summons, splits and regular groups all draw from one finite wave.
    // Keep the slot pending when the arena is full.
    if(!r.waiting||r.nEnemies>=MaxEnemies||(type<15&&r.nEnemies>=MaxEnemies-2))return;
    --r.waiting;
    if(r.serial>=MaxCounter)r.serial=0;
    Enemy& e=r.enemies[r.nEnemies++];
    e={};e.p=constrainRoom(r,p,.2f);e.type=type;e.elite=elite;e.uid=++r.serial;
    e.dir=normal(r.p-e.p);
    e.clock=.5f+random01(r)*1.15f;
    e.hp=enemyLife(type,r.wave);
    if(type>=15){
        bool major=type>=20;
        e.r=major?1.85f:1.2f;
        if(r.wave>25){
            static constexpr int variants[]={1,2,4,5,6};
            e.elite=variants[toss(r,5)];
        }
        e.clock=1.6f;
        emit(r,Alarm,e.p,e.r);
    }else{
        if(elite>=0)e.hp*=wideFen(r.act)?3.16f:2.1f;
        e.r=type==6||type==4?.36f:type==5||type==7||type==11?.72f:.52f;
        if(elite>=0)e.r*=1.33f;
    }
    if(group)e.hp*=groupHealth(group->count,r.act.active,type);
    // Patrols and summons keep this roll. Site enemies replace it with
    // frontCapacity, including the site-specific type 11 exemption.
    if(r.act.active)e.hp*=monsterLifeScale(0,type);
    if(wildFen(r.act))e.hp*=FenLife*r.survey.scale(type>=15)*levelLife(r,type,r.level);
    e.hp*=.01f*r.challenge().life+.15f*r.route.tier;
    if(r.route.active){
        if(r.route.flags&&r.route.trail[2]==2&&r.wave>=4)e.hp*=1.2f;
        if(markedFoe(r,e))e.hp*=1.35f;
        if(r.route.event==1)e.hp*=1.18f;
        if(r.route.event==3)e.hp*=r.vault.room?1.f+.15f*r.vault.room:1.33f;
        if(r.vault.room==3&&type>=15)e.hp*=1.5f;
    }
    if(!r.act.active&&type>=20&&(group||r.route.active)){r.ritual={};r.ritual.uid=e.uid;}
    e.maxHp=e.hp;
    r.seen|=1u<<type;
}
#include "MarchCombat.inl"
// Release personal target windows after the kill has been resolved. Never
// clear another class's use of the same fields (notably the Crystal mask).
static void leaveTarget(Run& h,int uid){
    if(h.pilot==7){consumeWounds(h,uid);return;}
    if(h.line.target!=uid)return;
    if(h.pilot==3){h.line.target=0;h.line.guard=0;}
    if(h.pilot==5||h.pilot==8){h.line.target=0;h.line.ember=0;h.line.streak=0;}
}
static void removeFallen(Run& r,int i){
    const int uid=r.enemies[i].uid;
    leaveTarget(r,uid);
    if(group)for(int seat=0;seat<4;++seat)
        if(seat!=group->current)leaveTarget(group->heroes[seat],uid);
    const int last=--r.nEnemies;
    if(r.act.active)r.act.origins[i]=r.act.origins[last];
    r.enemies[i]=r.enemies[last];
    if(group){
        group->attacker[i]=group->attacker[last];
        group->igniter[i]=group->igniter[last];
    }
}
static void scatterShards(Run& r,V p,int amount){
    if(!group){r.shards.drop(p,amount);return;}
    for(int seat=0;seat<4;++seat)if(group->connected&(1<<seat))
        group->heroes[seat].shards.drop(p,amount);
}
static void gatherShards(Run& r){
    for(int seat=0;seat<(group?4:1);++seat){
        if(group&&!(group->connected&(1<<seat)))continue;
        const auto& h=group&&seat!=group->current?group->heroes[seat]:r;
        if(h.dead||h.hp<=0)continue;
        auto& bag=group?group->heroes[seat].shards:r.shards;
        for(int i=bag.size-1;i>=0;--i){
            const auto pile=bag.piles[i];
            if(len2(pile.p-h.p)>sq(ShardReach))continue;
            if(r.act.active&&crossesWall(r.act,h.p,pile.p,0.f))continue;
            count(group?bag.collected:r.coins,pile.amount);
            bag.piles[i]=bag.piles[--bag.size];
            bag.piles[bag.size]={};
            emit(r,ShardGain,pile.p,float(pile.amount),h.p,{0,1},-1,seat);
        }
    }
}
void defeat(Run& r){
    auto u=r.perks;
    for(int i=r.nEnemies-1;i>=0;--i){
        Enemy& e=r.enemies[i];
        if(e.hp>0)continue;
        if(!e.type&&e.phase&&wideFen(r.act)){
            // The king's dead don't grant coins, XP, kill streaks, minions
            // or a second cascade of on-kill effects. They own no objective.
            emit(r,Kill,e.p,e.r,e.dir,{1,deathMark(e.uid,0)});
            removeFallen(r,i);
            continue;
        }
        if(group)group->select(group->attacker[i]);
        int type=e.type;
        V p=e.p;
        // An echo kill advances the owner's counters like any other kill.
        // Suppress only the Bone from this body, including assists below.
        relicKill(r,e);
        if(r.stack(QuickReprieve)&&!r.line.tempo&&r.power.cooldown>0){
            decay(r.power.cooldown,.5f);r.line.tempo=1;
        }
        bool lord=type>=15;
        if(group){
            count(group->scores[group->current].kills);
            if(lord)count(group->scores[group->current].bosses);
        }
        if(!e.secondary&&r.pilot==8&&(r.art(0)||r.art(1)))traceAt(r,p,8);
        // A skeleton that contributed still leaves a personal bone if a
        // partner finishes the victim. Never evict a saved detonation for it.
        // No seat switch, kill credit, secondary loop or shared resource.
        if(group&&windingFen(r.act)&&!e.secondary&&e.powerHit){
            for(int seat=0;seat<4;++seat){
                if(seat==group->current||!(e.powerHit&group->connected&(1<<seat)))continue;
                auto& h=group->heroes[seat];
                if(h.dead||h.pilot!=8||!(h.art(0)||h.art(1))||len2(h.p-p)>sq(14))continue;
                for(const auto& node:h.line.nodes)if(!node.life){
                    const int owner=group->current;
                    group->select(seat);traceAt(r,p,8);group->select(owner);
                    break;
                }
            }
        }
        if(r.pilot==2&&r.art(3)&&e.mark>0&&!r.line.guard){
            spread(r,p,r.art(3),28,24);r.line.guard=.5f;
            markRing(r,p,3,2);
        }
        if(r.pilot==7){
            // Resolve before the new mark. A relay halves the original wound
            // load, so an unassisted chain dies out after at most two hops.
            const int carried=wideFen(r.act)&&r.art(4)&&e.mark>0?consumeWounds(r,e.uid)/2:0;
            if(carried||r.art(1)){
                if(auto* next=nearest(r,p,e.uid,10)){
                    if(carried)addWounds(r,next->uid,carried);
                    emit(r,Chain,p,1,next->p);
                    if(r.art(1)){next->mark=higher(next->mark,float(r.art(1)));fuse(r,*next);}
                }
            }
        }
        if(r.pilot==5&&r.skill.active>0){
            heal(r,techniqueStats(r).heal);
            if(r.art(10)&&r.signature.surge>0){
                const float bonus=lower(.5f,r.signature.surge);
                r.signature.surge-=bonus;
                r.skill.active=lower(4.f+r.art(10),r.skill.active+bonus);
                r.frenzy=higher(r.frenzy,r.skill.active);
            }
            if(r.art(11)&&!r.signature.lock){
                r.signature.lock=.5f;
                pulse(r,p,4,float(r.art(11)),false,true);
            }
        }
        if(r.pilot==7&&r.spec==1)heal(r,1);
        if(r.pilot==6&&r.spec==2)decay(r.skill.cooldown,.3f);
        if(setCount(r.gear,1)>=4)decay(r.power.cooldown,.15f);
        if(type>=20&&!r.vault.room&&!r.act.active)++r.drops;
        if(type>=20){
            r.vault.earned|=1<<(type-20);r.vault.entrance=0;
            r.ritual={};
        }
        if(design(r.gear.cloak)==7&&(r.kills+1)%10==0)heal(r,3);
        if(wideFen(r.act)&&!lord)salvageBone(r,e);
        // Carry the skin past removal, including on guests. Keep the death
        // marker and base type intact for the visual effect and UID tracking.
        const int visual=e.breed&&e.breed<=8?25+e.breed:type+1;
        Fx fallen{lord?Major:Kill,p,normal(p-r.p),{float(visual),deathMark(e.uid,e.chill>0?1:e.burn>0?2:0)},e.r};
        if(type>=16&&type<=18&&(e.breed==9||e.breed==10))fallen.attack=e.breed-8;
        if(e.arcRole)fallen.attack=e.arcRole+2;
        queueFx(r.fx,r.nFx,fallen);
        count(r.kills);count(r.streak);count(r.slain[type]);
        if(r.weapon==Hourglass)decay(r.power.cooldown,.08f);
        if(r.armour==Chalice&&r.kills%12==0)heal(r,4);
        r.maxStreak=higher(r.streak,r.maxStreak);
        float value=type==6?1.f:2.f;
        int bounty=0;
        if(lord){
            bounty=rewardValue(r,type>=20?15:7);
            if(type>=20){
                count(r.bosses);
                ++r.queued;
                heal(r,r.meta[17]?r.maxHp:22);
                if(group){
                    const int killer=group->current;
                    for(int j=0;j<4;++j)if(j!=killer&&(group->connected&(1<<j))&&group->heroes[j].meta[17]){
                        group->select(j);heal(r,r.maxHp);
                    }
                    group->select(killer);
                }
                if(r.streak>=100)secret(r,4);
                r.nShots=0;
                r.nZones=0;
            }else value=15;
        }
        if(e.elite>=0){
            count(r.eliteKills);
            bounty+=rewardValue(r,1);
            value+=sharedForge(r,14)?5:2;
            if(u[44]&&r.grace<=0){heal(r,float(r.rankValue(44)));protect(r,3);r.grace=4;}
        }
        if(r.kills%13==0)bounty+=rewardValue(r,1);
        if(r.pending==5){value*=2;bounty*=2;}
        // The last guardian closes the act on this very tick. His bounty
        // belongs to the completion payout, not an unreachable ground pile.
        const bool finale=r.act.active&&r.act.origins[i]==4&&r.act.live[4]==1;
        if(bounty){
            if(r.act.active&&!finale)scatterShards(r,p,bounty);
            else count(r.coins,bounty);
        }
        experience(r,value*(r.event==14?2:1));
        if(type==3){
            // Normal spawn consumes a wave budget, which is zero in the act.
            // Count both splitters against their actual encounter and keep a
            // short birth grace so a melee kill cannot inflict instant damage.
            if(r.act.active){
                const int site=r.act.origins[i];
                for(int sign:{-1,1}){
                    const V at=walkRoom(r,p,p+side(normal(r.p-p))*(sign*1.7f),.46f);
                    if(enlist(r,site,6,at))emit(r,BoneBurst,at,.78f);
                }
            }else for(int j=0;j<3;++j)spawn(r,6,p+randomPos(r,.85f));
        }
        if(markedFoe(r,e))monsterZone(r,Blast,p,3.1f,1.35f,type,{},r.act.origins[i]);
        if(e.elite==0)monsterZone(r,Blast,p,2.7f,.95f,type,{},r.act.origins[i]);
        if(e.elite==7)for(int j=0;j<4;++j)spawn(r,1,p+randomPos(r,1.2f));
        if(u[35]&&e.burn>0)pulse(r,p,2.3f,float(r.rankValue(35)),false,false,Detonate);
        if(u[36]&&e.chill>0)spread(r,p,r.rankValue(36),26,12);
        if(u[40]&&(group?group->scores[group->current].kills:r.kills)%8==0)spread(r,p,r.rankValue(40),22,26,-1,0,1);
        if(u[41]&&r.streak%r.rankValue(41)==0)r.dashCD=0;
        if(r.event==11)spread(r,p,4,19,13);
        if(r.act.active){
            const int site=r.act.origins[i];
            // The king may fall before the last rat. Preserve his drop point
            // through checkpoints but issue no loot until the entire pack dies.
            if((site==5&&type==16)||(site==8&&type==18)){
                r.act.progress[site]=1;
                r.act.cache[site]=e.p;
            }
            if(site&&--r.act.live[site]==0&&(site==4||r.act.progress[site]>=1))
                secureMarch(r,site,e.p);
        }
        removeFallen(r,i);
    }
}
void beam(Run& r,V p,V d,float radius,float delay,int src){
    monsterZone(r,Beam,p,radius,delay,src,p+d*42);
}
void salvo(Run& r,const Enemy& e,int n,float speed,float turn=.22f){
    for(int i=0;i<n;++i)shoot(r,e.p,rot(e.dir,(i-(n-1)*.5f)*turn)*speed,10,5,e.type);
}
void rush(Enemy& e,float time){e.warn=time;e.rush=.54f;}
static void looseRank(Run& r,Enemy& e,int rays){
    count(e.action);
    for(int i=0;i<rays;++i){
        const auto lane=arrowPath(r.act,e,i);
        if(lane.distance>.35f)shoot(r,e.p,lane.axis*8.f,10,lane.distance/8.f,e.type);
    }
    e.clock=!e.type?2.75f:1.78f;
}
// A planted shield offers a single ward to the closest ally behind it.
// Flanking still bypasses the shield's own frontal reduction.
static void braceRank(Run& r,Enemy& e){
    e.warn=1.38f;e.clock=2.6f;e.vel={};
    Enemy* guard=nullptr;
    float best=sq(4.8f);
    for(int i=0;i<r.nEnemies;++i){
        auto& ally=r.enemies[i];
        const V delta=ally.p-e.p;
        if(ally.hp<=0||ally.ward||ally.type>=15||ally.type==5||len2(delta)>=best||
           dot(delta,e.dir)>-.35f||std::abs(dot(delta,side(e.dir)))>1.85f||
           crossesWall(r.act,e.p,ally.p,.18f))continue;
        best=len2(delta);guard=&ally;
    }
    if(guard){guard->ward=83;emit(r,Chain,e.p,0,guard->p);}
}
#include "FenRulers.inl"
void ruler(Run& r,Enemy& e){
    int k=e.type;
    if(k==20&&chapter_play::strike(r,e))return;
    if(r.act.active&&((k>=15&&k<=18)||k==20)){fenRuler(r,e);return;}
    bool hard=e.phase>0;
    int mode=(e.action-1)%(hard?3:2);
    V p=e.p, d=e.dir;
    float speed=8.f+e.phase*1.8f;
    e.clock=(k>=20?1.9f:2.3f)-(hard?.4f:0);
    // A named second-phase attack. Delay every impact so crossing the pattern is viable.
    if(k>=20&&hard&&e.action%4==1){
        e.clock=2.85f;
        emit(r,Alarm,p,e.r);
        switch(k){
        case 20:
            for(int i=0;i<9;++i)zone(r,Mine,r.p+rot(d,i*Tau/9)*(i*.68f),2.15f,1.1f+i*.17f,k);
            break;
        case 21:
            for(int i=-2;i<=2;++i)beam(r,p,rot(d,.29f*i),.73f,1.1f+.25f*(i+2),k);
            break;
        case 22:
            for(int j=0;j<2;++j)for(int i=0;i<7;++i)
                zone(r,Blast,r.p+angle(Tau*(i+j*.5f)/7)*(j?3.f:7.f),j?1.6f:2.1f,1.25f+j*.85f,k);
            break;
        case 23:
            for(int i=0;i<4;++i){
                V v=rot(d,Tau*i/8);
                beam(r,p-v*21,v,1.08f,1.15f+.34f*i,k);
            }
            break;
        case 24:
            for(int i=-3;i<=3;++i){
                V a=r.p+side(d)*(4.8f*i);
                beam(r,a-d*21,d,1.1f,1.1f+.29f*float(3-std::abs(i)),k);
            }
            zone(r,Blast,r.p,4,2.55f,k);
            break;
        }
        return;
    }
    // Each ruler has a second half-health pattern as well as its own opening.
    switch(k){
    case 15:
        if(mode==0)salvo(r,e,5,speed);
        else if(mode==1)for(int sign:{-1,1})beam(r,p+side(d)*(1.7f*sign),d,.85f,1,k);
        else rush(e,.7f);
        break;
    case 16:
        if(mode==0)rush(e,.76f);
        else if(mode==1)zone(r,Blast,r.p,3,.92f,k);
        else for(int i=1;i<6;++i)zone(r,Mine,p+d*(i*3.f),2,.7f+i*.23f,k);
        break;
    case 17:
        if(mode==0)spread(r,p,12,6,10,k,e.age);
        else if(mode==1)for(int i=0;i<3;++i)spawn(r,0,p+randomPos(r,2));
        else zone(r,Vortex,r.p,8,2.5f,k);
        break;
    case 18:
        if(mode==0){zone(r,Blast,p,8,1.4f,k);for(int i=0;i<5;++i)spawn(r,6,p+randomPos(r,1.8f));}
        else if(mode==1)beam(r,p,d,1.3f,1.18f,k);
        else for(int i=0;i<4;++i)zone(r,Blast,r.p+angle(i*Tau/4)*3.f,2.4f,1,k);
        break;
    case 19:
        if(mode==0){rush(e,.66f);salvo(r,e,2,speed,.98f);}
        else if(mode==1)for(int i=0;i<3;++i)spawn(r,4,p+randomPos(r,1.7f));
        else spread(r,p,8,speed,11,k);
        break;
    case 20:
        if(mode==0){rush(e,.85f);zone(r,Drain,p,3,4,k);spawn(r,0,p);spawn(r,1,p+side(d));}
        else if(mode==1)for(int i=0;i<5;++i)zone(r,Blast,r.p+d*((i-2)*3.f),2.1f,.9f+i*.18f,k);
        else {salvo(r,e,7,speed);spawn(r,12,p);}
        break;
    case 21:
        if(mode==0)for(int i=-1;i<=1;++i)beam(r,p,rot(d,i*.4f),.82f,1.12f,k);
        else if(mode==1){rush(e,.8f);spread(r,p,10,speed,12,k,e.age);}
        else {zone(r,Blast,r.p,4,1,k);zone(r,Blast,p,6,1.48f,k);}
        break;
    case 22:
        if(mode==0)for(int i=0;i<6;++i){
            V anchor=r.p+angle(i*Tau/6)*4.f;
            zone(r,Mine,anchor,2,1.1f+i*.11f,k);
        }else if(mode==1){salvo(r,e,7,speed);salvo(r,e,6,speed*.68f);}
        else for(int i=0;i<3;++i)spawn(r,10,p+randomPos(r,2.6f));
        break;
    case 23:
        if(mode==0){zone(r,Vortex,p,16,3,k);zone(r,Blast,p,6,2.4f,k);}
        else if(mode==1){spread(r,p,18,speed,12,k,e.age);for(int i=0;i<5;++i)zone(r,Drain,p+d*(i*3.f),1.8f,3.1f,k);}
        else for(int i=0;i<5;++i)beam(r,p,rot(d,i*Tau/5),1,1.2f,k);
        break;
    case 24:
        if(mode==0){rush(e,.78f);salvo(r,e,6,speed,.37f);}
        else if(mode==1)for(int i=-3;i<=3;++i)zone(r,Blast,r.p+side(d)*(i*3.f),2,.95f+.18f*std::abs(i),k);
        else {spread(r,p,14,9,13,k);spread(r,p,14,6,11,k,.22f);zone(r,Drain,r.p,3,3,k);}
        break;
    }
}

#include "Ritual.inl"
#include "FenHunt.inl"
// Resolve Burn under this tick's Mark, before expiring either. A corpse
// keeps its lethal conditions until defeat() resolves the owner's triggers.
static void tickAilments(Run& r,Enemy& e,int index){
    if(e.burn>0){
        const int victim=group?group->current:0;
        if(group)group->select(group->igniter[index]);
        hit(r,e,Dt*burnRate(r,e.mark>0),false,false,true,FlameHit);
        if(group)group->select(victim);
        if(e.hp<=0)return;
        tickEffect(e.burn);
    }
    advanceFusions(e);
    tickEffect(e.mark);tickEffect(e.chill);
}
void foes(Run& r,float dt){
    float difficultySpeed=movementRate(r);
    const bool hunting=wideFen(r.act);
    int total=r.nEnemies;
    for(int i=0;i<total;++i){
        Enemy& e=r.enemies[i];
        if(e.hp<=0)continue;
        const V before=e.p;
        targetHero(r,e.p,{},false);
        if(e.ward)--e.ward;
        if(r.act.active&&!e.type&&e.phase&&e.age<.88f+(hunting?.29f*(e.uid%3):0.f)){
            e.age+=Dt;e.dir=normal(r.p-e.p);e.vel={};continue;
        }
        if(r.act.active&&e.type==20&&e.age<Entrance){
            e.age+=Dt;e.dir=normal(r.p-e.p);e.vel={};
            e.burn=e.chill=e.mark=0;
            if(e.age>=Entrance){
                if(!chapter_play::strike(r,e,8)){
                    const int firstZone=r.nZones;
                    const V centre=land(r.act).sites[4].p;
                    if(wildFen(r.act))wakeGuard(r,e);
                    for(int j:{-1,1}){
                        const V d=angle(.29f*j);
                        zone(r,Beam,centre-d*15,.88f,1.85f,20,centre+d*15);
                    }
                    zone(r,Blast,e.p,4.8f,2.32f,20);
                    if(r.campaign.chapter)gestureMark(r,firstZone,0);
                }
                emit(r,Alarm,e.p,e.r);
            }
            continue;
        }
        if(e.type>=20&&e.uid>0&&e.uid==r.ritual.uid){
            ritual(r,e);
            if(r.ritual.phase==1||decay(r.ritual.stun)>0){e.vel={};decay(e.flash);continue;}
        }
        decay(e.flash);
        const bool cold=e.chill>0;
        tickAilments(r,e,i);
        if(e.hp<=0)continue;
        float delta=dt*(cold?(e.type<15?.34f:.68f):1.f);
        // A withdrawn encounter cannot target the other bank. Return to the
        // clearing without erasing wounds or granting a second entrance.
        if(r.act.active&&r.act.origins[i]){
            const int front=r.act.origins[i];
            const auto home=frontArena(r.act,front);
            const bool gallery=galleryFight(r.act,front);
            if(!nearMarch(r,home.p,home.radius+(gallery?6.f:15.f))){
                e.p=walkRoom(r,before,before+clip(home.p-before,delta*3.f*EnemyMovement),.35f);
                e.dir=normal(home.p-e.p,e.dir);e.vel={};e.warn=e.rush=0;
                e.clock=higher(e.clock,.55f);continue;
            }
            if(gallery&&len2(r.p-before)>sq(13.f)){
                // Follow the bend before resuming attacks. Never shoot from
                // the opposite chamber or chase a player beyond the approach.
                const V target=dot(r.p-home.p,before-home.p)<0&&len2(before-home.p)>sq(4.f)?home.p:r.p;
                const V next=home.p+clip(before+clip(target-before,delta*3.3f*EnemyMovement)-home.p,home.radius-1);
                e.p=walkRoom(r,before,next,.35f);e.dir=normal(target-before,e.dir);
                e.vel={};e.warn=e.rush=0;e.clock=higher(e.clock,.52f);continue;
            }
        }
        float last=e.age;
        e.age+=delta;
        if(e.age>7200)e.age=0;
        int type=e.type;
        if(r.act.active&&!r.act.origins[i]&&len2(r.p-e.p)>sq(18.f)){
            // Roaming packs that fall behind follow the bends instead of
            // casting through water. Reconsider only three times per second,
            // staggered per UID to avoid a spike in a four-player party.
            if((r.tick+e.uid)%20==0||e.age<Dt*1.1f){
                int site=0;
                float best=1.e8f;
                for(int k=0;k<SiteCount;++k){
                    const auto point=land(r.act).sites[k].p;
                    const float cost=len2(point-r.p);
                    if(cost<best){site=k;best=cost;}
                }
                const bool direct=onTrail(r.act,e.p+(r.p-e.p)*.5f,.45f)&&
                    !crossesWall(r.act,e.p,r.p,.4f);
                const V guide=crossing(r.act)?crossingGuide(r.act,e.p,r.p):direct?r.p:marchWaypoint(r.act,e.p,site);
                e.dir=normal(guide-e.p,normal(r.p-e.p));e.vel={};
            }
            e.p=walkRoom(r,before,before+e.dir*(delta*3.1f*EnemyMovement),.35f);
            e.warn=e.rush=0;e.clock=higher(e.clock,.5f);
            continue;
        }
        if(type>=15&&e.phase==0&&e.hp<e.maxHp*.5f){
            ++e.phase;e.clock=r.act.active?1.32f:.55f;
            const int preChange=r.nZones;
            const bool newCourt=type==20&&chapter_play::chief(r)>=0;
            if(type>=20){
                e.action=0;e.clock=1.7f;e.warn=e.rush=0;e.vel={};
                r.vault.awakened=1;r.vault.fury=1.85f;
                e.r=2.28f;
                if(newCourt)chapter_play::strike(r,e,9);
                else if(wildFen(r.act)&&type==20){
                    wakeGuard(r,e);
                    if(windingFen(r.act)){
                        // The broken crown sweeps inward. Two opposite doors
                        // align with the king's gaze and stay open throughout.
                        const V axis=normal(e.dir,{1,0});
                        for(int sign:{-1,1})for(int j=1;j<=3;++j){
                            const V ray=rot(axis,sign*j*Tau/8);
                            zone(r,Mine,e.p+ray*7.35f,2.18f,2.38f+.21f*j,20);
                        }
                        e.clock=3.1f;
                    }
                }
                emit(r,Pulse,e.p,8.f);
            }
            emit(r,Alarm,e.p,e.r);
            if(!newCourt){
                zone(r,Blast,e.p,5,r.act.active?1.54f:1.16f,type);
                if(r.campaign.chapter&&type==20)gestureMark(r,preChange,1);
            }
        }
        if(e.hp<=0)continue;
        if(r.rules.challenge>=2&&type>=15&&int(last/5)!=int(e.age/5)){
            beam(r,e.p,normal(r.p-e.p),.66f,1.35f,type);
            if(r.rules.challenge==3)spread(r,e.p,8,6,7,type,e.age);
        }
        if(r.rules.challenge==3&&e.elite>=0&&type<15&&int(last/6)!=int(e.age/6))
            monsterZone(r,Blast,e.p,3.f,1.32f,type);
        if((r.route.tier>=2||r.route.event==5)&&markedFoe(r,e)&&int(last*.25f)!=int(e.age*.25f))
            spread(r,e.p,6,6,7,type,e.age*.7f);
        if(hunting&&e.elite>=0&&encounterTarget(r.act)&&(e.uid&0xffffff)==encounterTarget(r.act)){
            const float cycle=e.hp>e.maxHp*.5f?4.6f:3.6f;
            if(int((last+cycle-.45f)/cycle)!=int((e.age+cycle-.45f)/cycle)){
                const V reach=normal(r.p-e.p);
                emit(r,Alarm,e.p,e.r);
                for(int side:{-1,1})
                    monsterZone(r,Beam,e.p,.78f,1.15f,type,e.p+rot(reach,.32f*side)*12);
                if(e.hp<e.maxHp*.5f)monsterZone(r,Blast,r.p,2.45f,1.93f,type);
            }
        }
        if(hunting&&e.elite>=0)fenBadge(r,e,last);
        else if(e.elite>=0&&int(last*.31f)!=int(e.age*.31f)){
            switch(e.elite){
                case 1:if(type<15)e.hp=lower(e.maxHp,e.hp+.10f*e.maxHp);else spawn(r,5,e.p+randomPos(r,2.f));break;
                case 2:beam(r,e.p,normal(r.p-e.p),.56f,1.1f,type);break;
                case 4:salvo(r,e,3,9);break;
                case 5:monsterZone(r,Mine,r.p,2.8f,1.45f,type);break;
                case 6:zone(r,Vortex,e.p,9,2.8f,type);break;
            }
        }
        float d2=len2(r.p-e.p);
        V d=normal(r.p-e.p);
        const bool specialist=e.breed>=1&&e.breed<=8;
        const bool winding=e.warn>0;
        if(type>=20&&e.phase&&e.action==0){
            e.dir=d;
            if(decay(e.clock,r.act.active?.5f*(dt+delta):delta)==0){
                count(e.action);
                const int firstZone=r.nZones;
                ruler(r,e);
                if(type==20&&r.campaign.chapter&&chapter_play::chief(r)<0)gestureMark(r,firstZone,0);
            }
        }else if(r.pilot==2 && r.power.ticks && (e.powerHit&heroBit()) && type<15){
            e.vel={}; // Pin ordinary targets but keep their contact damage.
        }else if(specialist)fenHunt(r,e,d,d2,delta,difficultySpeed);
        else if(hunting&&e.elite==3&&e.warn>0&&e.rush==0){
            if(!decay(e.warn,delta)){
                // A locked distance and a cooldown are different actions.
                count(e.action);
                const V end=e.p+e.dir*e.clock;
                if(!nearMarch(r,end,1.2f)&&!crossesWall(r.act,e.p,end,.45f)){
                    e.p=walkRoom(r,e.p,end,.45f);
                    emit(r,Chain,before,0,e.p);
                }
                e.clock=1.f;
            }
        }else if(const int rays=drawnBows(r.act,e)){
            if(!decay(e.warn,delta))looseRank(r,e,rays);
        }else if(e.warn>0)decay(e.warn,delta);
        else if(e.rush>0){
            e.p=e.p+e.dir*(lower(e.rush,delta)*rushSpeed(type,r.act.active));
            decay(e.rush,delta);
        }else{
            e.dir=d;
            if(type==12)e.dir=normal(r.p+r.velocity*.42f-e.p);
            V drift=enemyDrift(e,d,d2,e.dir,r.act.active,&r);
            const bool lockShot=windingFen(r.act)&&rankArcher(e)&&(type||!(e.action%2));
            const bool archer=lockShot||(hunting&&(type==2||type==9||(type==6&&e.phase)));
            const bool occluded=archer&&crossesWall(r.act,e.p,r.p,.22f);
            if(lockShot&&d2>sq(13))drift=d*2.65f;
            if(occluded)drift=d*2.f+side(d)*(e.uid%2?2.65f:-2.65f);
            if(r.act.active&&type==0&&d2<sq(2.4f)){
                e.clock=lower(e.clock,.5f);
                drift=d*(e.clock<.22f?4.2f:1.65f);
            }
            if(crossing(r.act)&&!r.act.origins[i]&&d2>sq(1.5f)&&dot(drift,d)>0){
                const V target=crossingGuide(r.act,e.p,r.p);
                if(len2(target-r.p)>.01f)drift=normal(target-e.p,d)*std::sqrt(len2(drift));
            }
            if(!(r.act.active&&type==11&&r.act.origins[i]==2))
                e.p=e.p+(drift*difficultySpeed+e.vel)*delta;
            e.vel=e.vel*.90f;
            // Frost still slows the whole stride, including a charge. A
            // crowned caster can keep weaving while their feet are rooted.
            const bool casting=r.act.active&&(type>=15||(type==11&&r.act.origins[i]==2));
            if(occluded)e.clock=higher(.44f,e.clock-delta);
            else if(lockShot&&e.clock<=delta){
                if(d2>sq(13)||!pressureLane(r,e,r.p))e.clock=.24f+.04f*(e.uid%5);
                else{
                    e.dir=normal(r.p-e.p,d);e.vel={};
                    e.warn=type==2?.72f:.94f;
                    e.clock=.65f;
                }
            }else if(windingFen(r.act)&&type==5&&e.elite<0&&e.clock<=delta&&
                     e.chill<=0&&e.burn<=0&&d2<sq(8)&&!crossesWall(r.act,e.p,r.p,.25f)){
                braceRank(r,e);
            }else if(hunting&&e.clock<=delta&&(type==1||type==8||type==12||type==14)&&!pressureLane(r,e,r.p))
                e.clock=.28f+.03f*(e.uid%7);
            else if(decay(e.clock,casting?.5f*(dt+delta):delta)==0){
                count(e.action);
                e.clock=2.4f;
                if(e.arcRole)chapter_play::strike(r,e);
                else if(type>=15){
                    const int firstZone=r.nZones;
                    ruler(r,e);
                    if(r.campaign.chapter&&e.type==20&&chapter_play::chief(r)<0)
                        gestureMark(r,firstZone,(e.action-1)%4);
                }
                else if(type==11&&r.act.active&&r.act.origins[i]==2)wardenHex(r,e);
                else switch(type){
                    case 0:
                        if(r.act.active&&e.phase&&e.r>.75f){
                            zone(r,Blast,e.p,2.25f,1.27f,20);e.clock=3.6f;
                        }else if(r.act.active&&d2<sq(e.r+1.12f)){
                            hurt(r,12,type,0,e.p-r.p,ordinaryMonster(r.act.origins[i],type));e.vel=d*-9.f;
                        }
                        break;
                    case 1:if(d2<196)rush(e,.57f);else e.clock=.2f;break;
                    case 2:salvo(r,e,1,8);break;
                    case 6:
                        if(hunting&&e.phase){salvo(r,e,1,6.85f);e.clock=2.93f;}
                        break;
                    case 7:
                        if(r.act.active){
                            const int owner=r.act.origins[i];
                            if(r.nEnemies<16+3*(group?group->count:1))
                                enlist(r,dungeon(r.act,owner)?owner:0,6,e.p+randomPos(r,.8f));
                        }else{spawn(r,6,e.p+randomPos(r,.8f));spawn(r,6,e.p+randomPos(r,.8f));}
                        e.clock=3.6f;break;
                    case 8:beam(r,e.p,e.dir,.62f,1.06f,type);e.clock=3.2f;break;
                    case 9:salvo(r,e,3,8,.26f);break;
                    case 10:monsterZone(r,Mine,e.p,3,2.5f,type);break;
                    case 11:monsterZone(r,Blast,r.p,2.7f,1.08f,type);e.clock=3.35f;break;
                    case 12:if(d2<170)rush(e,.68f);else e.clock=.28f;break;
                    case 13:spread(r,e.p,7,6,9,type,e.age);e.clock=3.65f;break;
                    case 14:zone(r,Vortex,e.p,8,2.8f,type);e.clock=4.9f;break;
                }
            }
        }
        if(e.rush==0&&e.warn==0){
            for(int j=0;j<i;++j){
                const Enemy& other=r.enemies[j];
                V away=e.p-other.p;
                float rr=e.r+other.r;
                if(len2(away)<rr*rr)e.p=e.p+normal(away,side(d))*(delta*2.7f);
            }
        }
        // Guardians stay with their objective. Ranged foes cannot strand a relay on a side road.
        if(r.act.active&&r.act.origins[i]){
            const auto site=frontArena(r.act,r.act.origins[i]);
            e.p=site.p+clip(e.p-site.p,site.radius-1);
        }
        e.p=walkRoom(r,before,e.p,r.act.active?.35f:r.vault.room?.3f:0.f);
        if(r.act.active&&(type==12||specialist)&&e.rush>0&&e.warn<=0&&(!hunting||(!winding&&delta>.004f))&&len2(e.p-before)<sq(.04f)){
            // A wall stops a charge. Expose the knight briefly after a miss.
            e.rush=0;e.clock=2.8f;e.mark=1.45f;emit(r,Spark,e.p,1.5f);
        }
        const bool melee=specialist?(!winding&&e.breed!=7&&e.rush>0&&e.warn<=0):!(r.act.active&&type==0);
        if(e.hp>0&&e.age>.28f&&len2(e.p-r.p)<sq(e.r+BodyReach)&&melee){
            const bool shove=r.act.active&&type==12&&e.rush>0&&e.warn<=0&&r.invuln<=0;
            const float incoming=r.incoming;
            hurt(r,type>=15?20.f:e.rush>0?16.f:12.f,type,0,e.p-r.p,ordinaryMonster(r.act.origins[i],type),e.arcRole);
            if(hunting&&e.elite==1&&e.hp>0&&r.incoming>incoming){
                e.hp=lower(e.maxHp,e.hp+.09f*e.maxHp);
                emit(r,Chain,r.p,0,e.p);
            }
            if(shove&&!r.dead&&r.flash>0){
                const V from=r.p;
                for(int step=0;step<8;++step)r.p=walkRoom(r,r.p,r.p+e.dir*.36f,.4f);
                e.rush=0;
                if(len2(r.p-from)<sq(2.4f))emit(r,Spark,r.p,1.4f);
            }
            e.vel=d*-12.f;
        }
    }
}
void areas(Run& r,float dt){
    V pull[4]{};
    for(int i=r.nZones-1;i>=0;--i){
        Zone& z=r.zones[i];
        z.time-=dt;
        // Resolve presentation once, independently of the host's life or
        // currently selected seat. Fx keeps the same footprint on the wire.
        if(r.campaign.chapter&&z.time<=0&&timedDamage(z)){
            Fx impact{Pulse,z.a,z.b,{float(z.source),float(z.kind)},dangerRadius(z)};
            impact.attack=1+(z.source>=0?z.arcRole:0);
            queueFx(r.fx,r.nFx,impact);
        }
        for(int seat=0;seat<(group?4:1);++seat){
        if(group){
            if(!(group->connected&(1<<seat)))continue;
            group->select(seat);
            if(r.dead)continue;
        }
        float d2=z.kind==Beam?segment(r.p,z.a,z.b):len2(r.p-z.a);
        switch(z.kind){
        case Shrine:
            if(d2<sq(z.r+.45f+r.rankValue(49))){
                const int prior=r.coins;
                count(r.shrines);earn(r,4+2*sharedForge(r,6));
                if(wideFen(r.act)&&r.coins>prior)emit(r,ShardGain,z.a,float(r.coins-prior),r.p);
                heal(r,r.perks[49]?15.f:9.f);
                if(r.perks[48]){protect(r,float(r.rankValue(48)));pulse(r,z.a,8,85);}
                emit(r,Spark,z.a,4);
                z.time=0;
            }
            break;
        case Sanctuary:
            if(d2<sq(z.r)&&r.ward<=0){heal(r,5);r.ward=.65f;}
            break;
        case Vortex:
            if(d2<sq(z.r)&&r.dashTime<=0)
                pull[seat]=pull[seat]+normal(z.a-r.p,V{})*(z.source==17&&wideFen(r.act)?4.12f:3.25f);
            break;
        case Drain:
            if(d2<sq(dangerRadius(z))&&drainDelay(z)<0){
                const float life=r.hp;
                const bool royal=z.source==20&&wideFen(r.act);
                hurt(r,royal?13.f:9.f,z.source,5,z.a-r.p,z.byMonster!=0,z.arcRole);
                if(royal&&life>r.hp)for(int j=0;j<r.nEnemies;++j){
                    auto& king=r.enemies[j];
                    if(king.type!=20||king.hp<=0)continue;
                    king.hp=lower(king.maxHp,king.hp+4*(life-higher(0.f,r.hp)));
                    emit(r,Chain,r.p,1,king.p);break;
                }
            }
            break;
        default:
            if(z.time<=0){
                if(!r.campaign.chapter&&(!group||seat==0)){
                    if(wildFen(r.act)&&(z.source==15||z.source==16||z.source==20))
                        emit(r,Pulse,z.a,dangerRadius(z),z.b,{float(z.source),float(z.kind)});
                    else if(z.kind==Beam)emit(r,Chain,z.a,0,z.b);
                    else emit(r,Pulse,z.a,z.r);
                }
                if(d2<=sq(dangerRadius(z))){
                    // The longer red telegraph gives time to walk out, even without a dodge.
                    float power=z.kind==Beam?15.f:13.f;
                    if(r.act.active&&z.source==20)power+=3.f;
                    if(z.kind==Blast)power*=1+pressure(r)*1.85f;
                    hurt(r,power,z.source,z.kind==Beam?3:z.kind==Mine?4:2,z.a-r.p,z.byMonster!=0,z.arcRole);
                }
            }
            break;
        }
        if(z.kind==Shrine&&z.time<=0)break;
        }
        if(z.time<=0)z=r.zones[--r.nZones];
    }
    // The slowest class under the rock oath still moves at 5.6 m/s.
    // Resolve all fields together so the result cannot pin a walking player.
    for(int i=0;i<(group?4:1);++i)if(len2(pull[i])>0){
        if(group)group->select(i);
        r.p=walkRoom(r,r.p,r.p+clip(pull[i],4.25f)*dt,.4f);
    }
}

V atEdge(Run& r){
    V p=randomPos(r,Arena-.4f);
    return len2(p-r.p)<sq(10.f)?p*-1.f:p;
}
void eventStep(Run& r){
    switch(r.event){
    case 0:zone(r,Shrine,randomPos(r,13),1.18f,7);break;
    case 1:zone(r,Blast,r.p,3.4f,.96f);break;
    case 2:for(int i=0;i<4;++i)spawn(r,6,atEdge(r));break;
    case 4:zone(r,Sanctuary,randomPos(r,11),3,7);break;
    case 5:if(r.eventTime>=7){
        int elite=toss(r,8);
        V pos=atEdge(r);
        spawn(r,toss(r,5),pos,elite);
    }break;
    case 6:{
        V line=randomPos(r,1);
        beam(r,r.p-line*21,line,.95f,1.2f,-1);
        break;
    }
    case 8:zone(r,Vortex,randomPos(r,6),10,4);break;
    case 9:spawn(r,3,atEdge(r));spawn(r,3,atEdge(r));break;
    case 12:zone(r,Drain,r.p,3.6f,6);break;
    }
}
// One legible, biome-specific combination. Late waves add a parallel sweep with a free lane.
void hazard(Run& r){
    V d=randomPos(r,1);
    V center=clip(r.p+r.velocity*.64f,Arena-2);
    switch(r.biome){
    case 0:
        zone(r,Vortex,center,8,2.4f);
        zone(r,Blast,center,4.1f,1.65f);
        break;
    case 1:
        for(int j=-1;j<=1;++j)beam(r,center-d*23+side(d)*(j*5.f),d,1.16f,1.45f,-1);
        break;
    case 2:
        for(int j=0;j<3;++j){
            V line=rot(d,Tau*j/6);
            beam(r,center-line*21,line,.84f,1.4f,-1);
        }
        break;
    case 3:
        for(int i=0;i<7;++i)zone(r,Mine,center+rot(d,Tau*i/7)*4.2f,2.2f,1.05f+i*.1f);
        break;
    case 4:
        for(int i=0;i<6;++i)zone(r,Blast,clip(center+r.velocity*(.23f*i),Arena-.3f),3.7f,1.08f+.2f*i);
        break;
    }
    if(r.wave>=12){
        for(int j=-2;j<=2;++j){
            V line=side(d);
            beam(r,center-line*22+d*(j*4.8f),line,.73f,1.92f,-1);
        }
    }
}
void dealRelics(Run& r){
    int a=Fang+toss(r,5),b=Aegis+toss(r,5);
    r.choice[0]=a==r.weapon?Fang+a%5:a;
    r.choice[1]=b==r.armour?Aegis+(b-Aegis+1)%5:b;
    r.choice[2]=Mend;
}
void openingBuffs(Run& h){
    if(h.route.flags&&h.vault.room<2){
        if(h.wave>=4&&h.route.trail[2]==1)protect(h,12);
        if(h.wave>=7&&h.route.trail[5]==1)heal(h,12.f);
        if(h.route.sigils&2)protect(h,18);
    }
    if(h.meta[8])h.invuln=higher(h.invuln,1.f);
    if(h.meta[9])h.frenzy=3;
}
#include "Chambers.inl"
void wave(Run& r,bool interact=false){
    if(r.act.active){marchStep(r,interact);return;}
    decay(r.vault.flare);
    if(r.rest>0){
        if(decay(r.rest)>0)return;
        count(r.wave);
        r.vault.awakened=r.vault.broken=0;r.vault.entrance=0;
        if(r.route.active){
            r.waveTime=0;r.spawn=0;r.stage=0;
            r.route.choosing=1;
            return;
        }
        if(r.wave%5==1){r.biome=(r.biome+1)%5;r.attune=0;}
        r.regions|=1u<<r.biome;
        r.waveTime=0;r.spawn=0;r.stage=0;
    }
    if(r.waveTime==0){
        auto& j=r.route;
        if(j.flags&&j.trail[0]==1&&(r.wave==3||r.wave==6||r.wave==9)){
            const auto stamp=uint8_t(1u<<(r.wave/3));
            if(!(j.flags&stamp)){
                j.flags|=stamp;
                r.reward=true;r.gift=Caravan;r.heat=0;r.premium=false;
                for(int i=0;i<3;++i)r.choice[i]=i;
                return;
            }
        }
        r.waiting=uint16_t(waveSize(r));
        r.special=7;
        openingBuffs(r);
        if(group)for(int i=0;i<4;++i)
            if(i!=group->current&&(group->connected&(1<<i))&&!group->heroes[i].dead){
                const int lead=group->current;
                group->select(i);openingBuffs(r);group->select(lead);
            }
        if(sharedForge(r,13))zone(r,Shrine,randomPos(r,9),1.15f,20);
        if(r.vault.room){
            r.vault.trap=3.6f;
            if(r.vault.room==3)spawn(r,15+r.biome,{6,0});
        }else if(r.wave%5==0){
            int sideIndex=toss(r,4);
            V pos=angle(sideIndex*Tau*.25f)*8.f;
            if(len2(pos-r.p)<36)pos=pos*-1;
            spawn(r,20+r.biome,pos);
            r.vault.entrance=1.85f;r.vault.awakened=r.vault.broken=0;
        }
        else if(r.wave%3==0)spawn(r,15+((r.wave/3)-1-(r.wave/15))%5,atEdge(r)*.77f);
    }
    r.waveTime+=Dt;
    if(r.vault.entrance>0){
        if(!r.nEnemies||r.enemies[0].hp<r.enemies[0].maxHp)r.vault.entrance=0;
        else if(decay(r.vault.entrance)>0)return;
    }
    if(guardianFloor(r))throneStep(r);
    if(r.vault.room){
        vaultStep(r);
        if(r.vault.room&&r.vault.cleared)return;
    }
    if(!r.waiting && !r.nEnemies){
        r.nZones=0;r.nShots=0;
        r.rest=4.f-.45f*r.rules.challenge;r.event=-1;r.eventTime=0;r.dashCD=0;
        // Keep the extraction reward on the original dungeon waves.
        const bool dungeon=r.route.active&&r.route.event==3;
        if((r.wave%4==0||(dungeon&&r.wave%2==0))&&r.wave%5!=0)++r.drops;
        earn(r,3);
        heal(r,4+5.f*r.meta[10]);
        if(r.perks[50])protect(r,float(r.rankValue(50)));
        emit(r,Storm,r.p);
        if(r.route.active){
            r.route.completed=r.wave;
            if(r.route.flags){
                if(r.wave==1&&r.route.trail[0]==2)++r.drops;
                if(r.wave==3&&r.route.trail[2]==2)r.drops+=2;
                if(r.route.event==5)r.drops+=2;
            }
            if(r.wave==10){
                r.route.ending=conclusion(r.route);
                r.rest=0;earn(r,70);++r.drops;
                return;
            }
        }
        // Resolve the run-specific reward before resuming normal level-up draws.
        if(r.wave>=2 && !r.path){
            r.gift=Evolution;
            for(int i=0;i<3;++i)r.choice[i]=i;
        }else if(r.wave==3||r.wave%5==0){
            r.gift=Legendary;
            dealRelics(r);
        }
        if(r.gift!=Normal){r.reward=true;emit(r,Level,r.p);}
        return;
    }
    // Aim at the occupied ground, never predict movement. All seats see the same warning.
    if(float stress=pressure(r);stress>0&&r.waveTime>Dt){
        float interval=4.2f/stress;
        if(int(r.waveTime/interval)>int((r.waveTime-Dt)/interval)){
            for(int i=0;i<(group?4:1);++i){
                if(group&&!(group->connected&(1<<i)))continue;
                const Run& h=group&&i!=group->current?group->heroes[i]:r;
                if(!h.dead)zone(r,Blast,h.p,1.65f+1.6f*stress,1.45f-.37f*stress);
            }
        }
    }
    if(r.rules.challenge==3&&!r.vault.room&&int(r.waveTime/15)>int((r.waveTime-Dt)/15)){
        for(int j=0;j<6;++j)zone(r,Blast,clip(r.p+angle(j*Tau/6)*4.f,Arena),2.25f,1.6f);
        zone(r,Blast,r.p,2.5f,2.45f);
    }
    if(!r.vault.room&&r.wave>=3&&decay(r.special)==0){
        r.special=higher(4.1f,11.f-.8f*difficulty(r));
        hazard(r);
    }
    if(!r.vault.room&&r.waveTime>=5&&r.stage==0){
        zone(r,Shrine,randomPos(r,8+random01(r)*8),1.15f,24);
        r.stage=1;
    }
    if(!r.vault.room&&r.waveTime>=13&&r.stage==1){
        if(r.wave%5!=0){
            r.event=r.wave==1?0:toss(r,NEvents);
            r.eventTime=EventDuration;
            r.delay=0;
            emit(r,Storm,r.p);
        }
        r.stage=2;
    }
    // After the first circuit of five realms a second, shorter event sometimes
    // changes the last rush. Difficulty varies by cycle beyond the stat cap.
    if(r.wave>25 && r.waveTime>=26 && r.stage==2){
        r.stage=3;
        int cycle=(r.wave-1)/25;
        if(r.wave%5!=0 && toss(r,5)<2+(cycle%3)){
            int second[]={0,1,2,3,4,5,6,7,8,9,11,12,13,14};
            r.event=second[toss(r,14)];
            r.eventTime=7.9f;
            r.delay=0;
            emit(r,Storm,r.p);
        }
        if(r.wave>100 && r.wave%5!=0 && (r.wave+cycle)%7==0)
            spawn(r,15+toss(r,5),atEdge(r));
    }
    if(r.event>=0){
        if(decay(r.delay)<=0){eventStep(r);r.delay=2.15f;}
        if(decay(r.eventTime)<=0)r.event=-1;
    }
    if(r.waiting && (decay(r.spawn)==0 || (!r.nEnemies && r.waveTime>Dt))){
        float t=difficulty(r);
        float freq=(1.58f+t*1.22f)*(1+.12f*pressure(r))*(r.waveTime>23?1.32f:1.f)*(r.wave%5==0?.29f:1.f);
        int n=r.waveTime<.03f?5:r.wave>=6?4:2;
        r.spawn=n/(freq*(1.f+.16f*r.rules.challenge));
        int limit=lower(15,lower(15,r.wave)*2+1);
        for(int i=0;i<n && r.waiting;++i){
            int type=toss(r,limit);
            bool elite=r.wave>1&&random01(r)<.025f+t*.022f+.022f*r.rules.challenge;
            if(r.rules.challenge>=2&&r.wave>1&&i==0&&r.waiting>1&&toss(r,5)==0){
                // Alternate ranged screens and charging escorts.
                type=(r.serial/4)%2?2:4;
                if(r.rules.challenge==3)elite=true;
            }
            V p=atEdge(r);
            if(r.wave>2&&i==1&&r.waveTime>4.f){
                V ahead=normal(r.velocity,randomPos(r,1));
                V ambush=clip(r.p+rot(ahead,random01(r)-.5f)*9.5f,Arena);
                if(len2(ambush-r.p)>49)p=ambush;
            }
            if(r.wave==1&&r.waveTime<1){type=i==0?2:0;p=p*(.4f+i*.08f);}
            if(r.vault.room){
                p=constrainRoom(r,p,.45f);
                if(len2(p-r.p)<25)p=p*-1;
            }
            spawn(r,type,p,elite?toss(r,8):-1);
            if(type==6)for(int j=1;j<=2;++j)spawn(r,6,p+randomPos(r,1.4f));
        }
    }
}
void dealCards(Run& r,const int* seen=nullptr,int allies=0,const Run* scene=nullptr);
// Draw only when the owner is ready for the next hand. The PRNG belongs
// to that seat, so deferring a choice never rerolls a pending hand.
static void milestoneDeal(Run& r,int (&ids)[4],bool signature);
void actHand(Run& r,int allies=0,int handLevel=0,const Run* scene=nullptr){
    if(!handLevel)handLevel=r.level;
    const auto bonus=discovery(r.act);
    // Combat, loot and the time spent looking at a hand must not consume
    // the next roll. The actual build and health still affect eligibility.
    struct PreserveRandom {
        Run& owner;uint32_t before;
        ~PreserveRandom(){if(wideFen(owner.act))owner.rng=before;}
    } restore{r,r.rng};
    if(wideFen(r.act)){
        uint32_t key=r.seed^(uint32_t(r.act.seat+1)*0x9e3779b9u)^
            (uint32_t(r.pilot+1)*0x85ebca6bu)^(uint32_t(handLevel)*0xc2b2ae35u);
        key^=uint32_t(bonus)*0x27d4eb2du;
        if(r.campaign.chapter>1)key^=uint32_t(r.campaign.chapter)*0x48c7bc1du;
        key^=key>>16;key*=0x7feb352du;key^=key>>15;key*=0x846ca68bu;key^=key>>16;
        r.rng=key?key:1;
    }
    r.reward=true;r.gift=Normal;r.heat=0;r.premium=false;
    if(bonus!=Discovery::None){
        dealCards(r,nullptr,allies,scene);
    }else if(handLevel==3||handLevel==7){
        r.gift=Attunement;
        if(wideFen(r.act)){
            // Separate pools at the two milestones. Neither the ally nor a
            // weapon determines the hero's identity. No reroll on reconnect.
            constexpr int motif[NPilots][2]={
                {Thornward,RedWake},{RedWake,Thornward},{RedWake,Thornward},
                {RedWake,Thornward},{Firefly,Thornward},{RedWake,Thornward},
                {BlackIce,RedWake},{RedWake,Thornward},{LastRites,TwinSouls}};
            // Two disjoint packs. Shuffle only from immutable personal context,
            // so finishing an encounter or deferring a choice cannot reroll it.
            int order[]={Tempo,IronHide,SlowPulse,RelayStep,SecondWind,HandOff};
            uint32_t shuffle=r.seed^((uint32_t(r.act.seat)+11u)*0x9e3779b9u)^uint32_t(r.pilot*9871);
            for(int j=5;j>0;--j){
                shuffle=shuffle*1664525u+1013904223u;
                int k=int((shuffle>>8)%uint32_t(j+1));
                int a=order[j];order[j]=order[k];order[k]=a;
            }
            const int phase=handLevel==7?1:0;
            const int first=phase*3;
            int options[]={motif[r.pilot][phase^int((shuffle>>20)&1)],order[first],order[first+1],order[first+2]};
            for(int& id:options)if(r.resonance.has(id)){
                for(int n=Tempo;n<PassiveEnd;++n)if(!r.resonance.has(n)&&
                   n!=options[1]&&n!=options[2]&&n!=options[3]){id=n;break;}
            }
            milestoneDeal(r,options,true);
            return;
        }
        int bag[RedWake]{},n=0;
        for(int i=1;i<=RedWake;++i){
            if(r.resonance.has(i))continue;
            // A summoner can start either way. Other heroes need a source of
            // summons before a multiplier competes with a class-neutral pick.
            if((i==TwinSouls||i==LastRites)&&r.pilot!=8)continue;
            bag[n++]=i;
        }
        for(int& card:r.choice){int k=toss(r,n);card=bag[k];bag[k]=bag[--n];}
    }else if(handLevel==5||handLevel==9){
        r.gift=handLevel==5?Calling:Evolution;
        if(wideFen(r.act)){
            int options[]={0,1,2,3};
            milestoneDeal(r,options,false);
        }else{r.choice[0]=0;r.choice[1]=1;r.choice[2]=handLevel==5?0:2;}
    }else{
        r.premium=(handLevel==2&&r.meta[19])||handLevel%6==0;
        dealCards(r,nullptr,allies,scene);
    }
}
// One owner, one open hand. Level milestones keep their order. An optional
// reward never advances XP, monster scaling, or a specialization milestone.
static bool dealActChoice(Run& r,int level,int allies,const Run* scene){
    if(r.reward||r.dead)return false;
    auto& a=r.act;
    if(a.offered<level){
        ++a.offered;
        if(scene)r.level=a.offered;
        actHand(r,allies,a.offered,scene);
        return true;
    }
    const auto bonus=nextDiscovery(a);
    if(bonus==Discovery::None)return false;
    a.beat[0]|=(discoveryBit(bonus)<<17)|(int(bonus)<<20);
    if(scene)r.level=level;
    actHand(r,allies,a.offered,scene);
    return true;
}
void draft(Run& r){
    if(r.dead)return;
    if(r.act.active){
        if(r.route.ending||r.campaign.halt())return;
        r.rules.bank=0;
        // Do not consume a threshold until its personal hand can be recorded.
        while(r.xp>=r.need&&r.level<MaxCounter&&(!r.campaign.chapter||r.level<Campaign::Capacity-32)){
            r.xp-=r.need;
            advanceLevel(r);
            r.need=wildFen(r.act)?54.f+lower(20,r.level)*3.f:42.f+lower(20,r.level)*2.f;
            if(wideFen(r.act))r.need/=1.12f;
            if(!r.campaign.chapter)break;
        }
        // Pending hands are stable. Deal them in level order, just like Team::dealPersonal.
        if(!group&&dealActChoice(r,r.level,0,nullptr))emit(r,Level,r.p);
        return;
    }
    if(r.reward)return;
    r.rules.bank=0;
    if(r.xp<r.need)return;
    r.xp=lower(5.f,r.xp-r.need);
    count(r.level);
    r.need=94.f+2.f*lower(10,r.level);
    if(r.level>=5&&!r.spec){
        r.reward=true;r.gift=Calling;r.heat=0;r.premium=false;
        r.choice[0]=0;r.choice[1]=1;r.choice[2]=0;
        emit(r,Level,r.p);return;
    }
    r.premium=r.queued>0||(!group&&r.level==2&&r.meta[19]);
    if(r.queued>0)--r.queued;
    dealCards(r);
}
// Evaluate only at deal time. A player may store this hand, lose their
// ally or leave the area and still return to exactly the same choices.
#include "HybridDraft.inl"
static CardGate handGate(const Run& h,const Run& scene,int id,int own,int allies){
    if(id>=NPerks+4&&!wildFen(h.act))return CardGate::Closed;
    if(h.stack(id)>=cardCap(id))return CardGate::Closed;
    if(id==29&&h.pilot==8)return CardGate::Class;
    if(id==DeepReserve)return h.pending!=9?CardGate::Open:CardGate::Closed;
    if(id==QuickReprieve)return CardGate::Open;
    if(wildFen(h.act)&&h.pending==9){
        // Mixed effects survive the no-Shield oath. A generation art
        // whose entire payoff requires Shield is ineligible.
        if(id==22||id==32||id==50)return CardGate::Closed;
        if(classArt(id)){
            constexpr unsigned guardOnly[NPilots]={
                (1<<2)|(1<<4)|(1<<5),(1<<7)|(1<<10),0,1<<10,1,1,1<<2,1<<8,1|(1<<2)|(1<<11)};
            if(guardOnly[h.pilot]&(1u<<(id-NPerks)))return CardGate::Closed;
        }
    }
    if(!h.act.active||id>=NPerks)return CardGate::Open;
    if(wideFen(h.act)){
        const auto gate=travellerGate(h,id,own);
        if(gate!=CardGate::Open)return gate;
    }
    if(!hasCardSource(h,id,own,allies))return CardGate::MissingEffect;
    if(h.pending==9&&(id==22||id==32||id==50))return CardGate::Closed;
    if(id==50&&(scene.act.done&14)==14)return CardGate::Closed;
    if((id==48||id==49)&&(scene.act.started&142)==142){
        for(int i=0;i<scene.nZones;++i)if(scene.zones[i].kind==Shrine&&scene.zones[i].time>0)return CardGate::Open;
        return CardGate::Closed;
    }
    // Do not sell a shorter Chill or a duplicate interval.
    if(id==6&&h.pilot==6&&rankValue(6,h.stack(6)+1)*.1f<=tridentChill(h))return CardGate::ShortChill;
    // Offer recovery to wounded adventurers or to builds which deliberately
    // exploit overhealing. These cards grant healing rather than require it.
    if((id==26||id==44||id==46||id==54)&&h.hp>=h.maxHp&&!(h.pilot==4&&h.art(0)))return CardGate::FullHealth;
    return CardGate::Open;
}
static bool readyForHand(const Run& h,const Run& scene,int id,int own,int allies){
    return handGate(h,scene,id,own,allies)==CardGate::Open;
}
// Keep one of the three offers, replace the other two once per expedition.
// Redraws use the regular source checks, never grant an extra rank, and
// cannot farm the dry streak, consume combat RNG or move a milestone.
static int alternatives(const Run& r,int allies,const Run* scene,int* ids){
    if(!r.act.active||!wideFen(r.act)||redrawn(r.act)||!r.reward||r.dead||
        r.route.ending||r.gift!=Normal||overdrive(r))return 0;
    const int own=elements(r);
    int n=0;
    for(int id=0;id<CardCount;++id){
        if(id==r.choice[0]||id==r.choice[1]||id==r.choice[2])continue;
        if(!readyForHand(r,scene?*scene:r,id,own,allies))continue;
        if(ids)ids[n]=id;
        if(++n==2&&!ids)break;
    }
    return n;
}
void dealCards(Run& r,const int* seen,int allies,const Run* scene){
    int remaining=0;
    const int own=elements(r),available=own|allies;
    bool ready[CardCount]{};
    for(int i=0;i<CardCount;++i){
        ready[i]=readyForHand(r,scene?*scene:r,i,own,allies);
        remaining+=ready[i];
    }
    r.reward=true;
    // Never show duplicate cards. At saturation, rare bonuses persist and the focus shifts to trade-offs.
    r.heat=remaining<3||(!r.premium&&r.level>=24&&r.level%6==0)?1.f:0.f;
    if(overdrive(r)){
        int bag[WindCount]={}, n=0;
        for(int i=0;i<WindCount;++i)if(i+1!=r.pending)bag[n++]=i;
        for(int j=0;j<3;++j){
            int pick=toss(r,n);
            r.choice[j]=bag[pick];bag[pick]=bag[--n];
        }
        emit(r,Level,r.p);
        return;
    }
    if(wildFen(r.act)){hybridHand(r,ready,seen);return;}
    // Every regular act hand reserves one slot for the hero's own tier.
    // Remember even a selected Art, so learning it doesn't immediately
    // hide the alternative. Do not dilute the remaining shared choices.
    const auto& history=r.premium?r.line.rare:r.rules.recent;
    int first=0,shared=remaining;
    if(r.act.active){
        int pool[ClassCards]{},n=0,last=-1;
        for(int id=NPerks;id<ArtEnd;++id){
            if(!ready[id])continue;
            --shared;
            if(rareCard(id)!=r.premium)continue;
            if(std::find(history,history+3,id+1)!=history+3)last=id;
            else pool[n++]=id;
        }
        if(n||last>=0)r.choice[first++]=n?pool[toss(r,n)]:last;
    }
    for(int j=first;j<3;++j){
        int pool[CardCount]={},weights[CardCount]={},countPool=0,total=0;
        const bool specialty=!r.act.active&&j==0&&(r.level==2||r.premium||r.level%4==0);
        const bool rare=r.premium||(!specialty&&toss(r,10)==0);
        const bool improve=j==1&&(r.level<=1||toss(r,100)<62);
        // Prefer fresh cards, then relax one hand at a time. Only a depleted
        // rarity can fall back to the other pool. A newly enabled combo can return.
        for(int pass=0;pass<7&&!countPool;++pass){
            for(int i=0;i<CardCount;++i){
                if(!ready[i])continue;
                if(r.act.active&&i>=NPerks&&shared>=3-first)continue;
                const int rank=r.stack(i);
                if(rank>=MaxRank||std::find(r.choice,r.choice+j,i)!=r.choice+j)continue;
                const auto* last=r.rules.recent;
                const bool alternate=pass==4&&r.premium&&j==2&&!rareCard(i)&&!rank&&
                    std::find(last,last+3,i+1)==last+3;
                const bool anyUpgrade=!pass&&improve&&!r.premium;
                if(pass<6&&rare!=rareCard(i)&&!alternate&&!anyUpgrade)continue;
                if(!pass&&specialty&&i<NPerks)continue;
                if(pass<2&&improve!=bool(rank))continue;
                const int req=needs(i);
                const bool enabled=(req&&!(req&~available)&&(req&~r.line.known))||
                    (i==38&&conductor(r)&&!(r.line.known&8));
                int age=2;
                for(int a=5;a>=0;--a)if(history[a]==i+1)age=a/3;
                if(!enabled&&((age==0&&pass<5)||(age==1&&pass<4)))continue;
                // Give an equally eligible teammate another option before using
                // a shared one. Personal upgrades remain available to both.
                if(seen&&seen[i]&&!pass&&!improve)continue;
                int weight=i>=NPerks?48:12;
                if(req)weight=(req&~available)?3:enabled?72:29;
                if(i==38)weight=conductor(r)?36:3;
                if(i==r.rules.reserved[0]-1&&r.level>1)weight=2;
                if(seen&&seen[i])weight=1;
                total+=weight;weights[countPool]=total;pool[countPool++]=i;
            }
        }
        int rollCard=total?toss(r,total):0,at=0;
        while(at+1<countPool&&rollCard>=weights[at])++at;
        r.choice[j]=pool[at];
    }
    if(first)std::swap(r.choice[0],r.choice[toss(r,3)]);
    emit(r,Level,r.p);
}
} // namespace
bool adjustTrial(Run& run,int actor,int action){return applyTrial(run,actor,action);}


#include "Ranks.inl"
#include "Progression.inl"
#include "Trail.inl"
#include "GroundShards.inl"
// The second-phase gauge ends on the same beat as the transition.
float changeDuration(const Campaign& campaign){
    const int code=campaign.ruler();
    return code>0&&chapterActive(code)?ChapterScore[(code-1)*10+9].recovery:1.7f;
}
// Limit the announced corridor by the same banks and encounter footprint
// as the charging creature. No aim, time, random draw or health change here.
V chargeEnd(const Run& r,int enemy){
    if(enemy<0||enemy>=r.nEnemies)return {};
    const Enemy& e=r.enemies[enemy];
    const int origin=r.act.active?r.act.origins[enemy]:0;
    const auto bound=origin?frontArena(r.act,origin):ActSite{};
    const float speed=rushSpeed(e.type,r.act.active);
    V point=e.p;
    float left=lower(1.f,e.rush);
    for(int step=0;step<60&&left>0;++step){
        V aim=point+e.dir*(lower(Dt,left)*speed);
        if(origin)aim=bound.p+clip(aim-bound.p,bound.radius-1);
        const auto next=walkRoom(r,point,aim,r.act.active?.35f:r.vault.room?.3f:0.f);
        if(len2(next-point)<sq(.00001f))break;
        point=next;
        left-=Dt;
    }
    return point;
}
// Terrain shared by shot, off-screen bearing and ground inlay. Measure once
// per ray at release. A stopped bolt cannot damage through the opposite bank.
ArrowPath arrowPath(const Act& a,const Enemy& e,int ray){
    const V aim=rot(e.dir,e.type==9?(ray-1)*.26f:0);
    float reach=15.f;
    for(int i=1;i<=30;++i){
        if(!onTrail(a,e.p+aim*(i*.5f),-.6f)){reach=(i-1)*.5f;break;}
    }
    if(crossesWall(a,e.p,e.p+aim*reach,.18f)){
        float safe=0;
        for(int i=0;i<8;++i){
            const float mid=(safe+reach)*.5f;
            if(crossesWall(a,e.p,e.p+aim*mid,.18f))reach=mid;
            else safe=mid;
        }
        reach=safe;
    }
    return {e.p+aim*reach,aim,reach};
}

#include "Catacombs.inl"
#include "Expedition.inl"
// The Chronicles present the current starting kit in isolation, not a
// promise about the next roll or a recommendation to build a combination.
CardGate startingGate(const Run& hero,int id){
    if(id<0||id>=NPerks)return CardGate::Closed;
    return handGate(hero,hero,id,elements(hero),0);
}
bool canRedraw(const Run& r,int allies,const Run* scene){
    return alternatives(r,allies,scene,nullptr)>=2;
}
bool redraw(Run& r,int keep,int allies,const Run* scene){
    if(keep<0||keep>=3)return false;
    int ids[CardCount]{};
    int n=alternatives(r,allies,scene,ids);
    if(n<2)return false;
    const uint32_t combat=r.rng;
    r.rng=(r.seed^0x25984b11u^(uint32_t(r.act.seat+1)*0x9e3779b9u)^
        (uint32_t(r.pilot+1)*0x85ebca6bu)^(handToken(r)*0xc2b2ae35u))|1u;
    for(int j=0;j<3;++j)if(j!=keep){
        const int old=r.choice[j];
        const int tier=powerRarity(Normal,old);
        int best=100,total=0,weights[CardCount]{};
        for(int i=0;i<n;++i){
            const int id=ids[i],quality=powerRarity(Normal,id);
            // Keep the family and rarity where possible. Favour a fresh
            // action over another rank without forcing a particular link.
            const int cost=(classArt(id)!=classArt(old)?4:0)+(quality==tier?0:quality<tier?1:2);
            if(cost>best)continue;
            if(cost<best){best=cost;total=0;for(int k=0;k<i;++k)weights[k]=0;}
            int w=r.stack(id)?2:7;
            if(classArt(id)&&classArt(r.choice[keep])&&
               artAction(r.pilot,id-NPerks)!=artAction(r.pilot,r.choice[keep]-NPerks))w+=4;
            if(connects(r,id))w+=3;
            for(int k=0;k<3;++k)if(r.rules.recent[k]==id+1||r.line.rare[k]==id+1)w=1;
            weights[i]=w;total+=w;
        }
        int ticket=toss(r,total);
        for(int i=0;i<n;++i)if((ticket-=weights[i])<0){
            r.choice[j]=ids[i];ids[i]=ids[--n];break;
        }
    }
    r.rng=combat;
    r.act.beat[0]|=Redrawn;
    return true;
}
// The final rank of an Oath must read the live map even when the
// offer is stored on a hero whose own Act only tracks personal choices.
static void chooseIn(Run& r,int slot,const Run& scene);
static float baseLife(const Run& r){
    static constexpr float life[]={100,130,94,84,106,115,90,98,90};
    return life[r.pilot]+10.f*r.meta[0]+(r.talent(1)?12.f:0.f);
}
#include "Campaign.inl"
#include "Deliveries.inl"
#include "Team.inl"

int waveSize(const Run& r){
    if(r.vault.room)return (r.challenge().density*(12+3*r.wave+6*r.vault.room)+50)/100;
    const int quota=48+int(51*difficulty(r)+.5f);
    return ((r.wave%5==0 ? 1+quota*38/100 : quota)*r.challenge().density+50)/100;
}
float powerDelay(const Run& r){
    return Powers[r.pilot].cooldown*(r.route.sigils&4?.78f:1.f)*(r.charm==3?.88f:1.f)*(1-.01f*roll(r.gear.pieces[5]))*(setCount(r.gear,3)>=2?.92f:1.f)*(design(r.gear.cloak)==8?.91f:1.f)*(r.talent(2)?.92f:1.f)*(r.meta[12]?.90f:1.f)*(1-.01f*r.rankValue(27))/(1+.075f*focusRanks(r));
}
float shiftRadius(const Run& r){
    switch(r.pilot){
    case 0:return 3;
    case 1:return 8;
    case 4:return r.spec==1?12.f:8.f;
    case 6:return 10;
    case 7:return r.spec==2?10.f:7.f;
    default:return 0; // Projectiles, chains, buffs and per-pet explosions have separate geometry.
    }
}
float powerRadius(const Run& r){
    float scale=r.talent(5)?(r.pilot==0||r.pilot==4?1.2f:r.pilot==2?1.25f:1.f):1.f;
    if(r.pilot==6&&r.path==1)scale*=1.4f;
    if(r.pilot==1&&r.path==3)scale*=1.55f;
    return Powers[r.pilot].radius*scale*(1+.01f*r.rankValue(25));
}
V powerTarget(const Run& r,V cursor){
    V d=cursor-r.p;
    if(r.pilot==1)return r.p+normal(d,r.dir)*14.55f;
    if(r.pilot==2||r.pilot==6||r.pilot==7)return constrainRoom(r,cursor,.3f);
    if(r.pilot==3)return walkRoom(r,r.p,r.p+clip(d,blinkRange(r)),.4f);
    return r.p;
}

void start(Run& r,const Profile& profile,uint32_t seed,int pilotIndex){
    r.~Run();
    ::new (static_cast<void*>(&r)) Run{};
    r.pilot=pilotIndex>=0&&pilotIndex<NPilots?pilotIndex:0;
    r.seed=r.rng=seed?seed:1;
    for(int i=0;i<NMeta;++i)r.meta[i]=profile.meta[i];
    r.talents=profile.talents[r.pilot];
    for(int n=12;n<TraitCount;++n)if(r.talent(n))r.artRank(seedArt(n))=1;
    r.hp=r.maxHp=baseLife(r);
    r.shield=12.f*r.meta[1];
    r.need=r.meta[7]?78.f:91.f;
}
// The dummy receives actual attacks. No wave, loot, kills or profile events.
void spar(Run& r,V origin,V dummy,Input input){
    // The camp and the talent book give a relative target. Keep the
    // stationary fighter in the open starting circle of the reference
    // act. Absolute camp coordinates can be underwater on that map.
    if(r.act.active){dummy=r.p+(dummy-origin);origin=r.p;}
    r.nFx=0;r.nEnemies=1;r.p=origin;r.attune=60;r.invuln=60;
    if(++r.tick==60){r.tick=0;count(r.seconds);}
    auto& e=r.enemies[0];
    e.uid=1;e.p=dummy;e.vel={};e.hp=e.maxHp=100000;e.r=.7f;
    input.hasTarget=true;input.target=dummy;
    pilot(r,input);
    decay(e.flash);tickAilments(r,e,0);
    projectiles(r,Dt);areas(r,Dt);
    r.p=origin;
}
// The ordinary training dummy neither dies nor strikes back. For Dawn and
// Dusk, replay one catalyst on a disposable field instead. Apply the actual
// three nodes in order, with no event damage, equipment or campaign rewards.
SchoolSample sampleSchool(Run& r,int hero,int last,int book){
    if(group||hero<0||hero>=NPilots||!finalTrait(last)||last>=TraitCount||book<1||book>2)return {};
    const int lane=last%3,event=catalyst(lane,book);
    const int tree=schoolBits(lane,book)|(1<<lane)|(1<<prerequisite(last))|(1<<last);
    startTrained(r,{0,uint32_t(tree),4},301,hero);
    beginAct(r);
    r.hp=r.maxHp*.4f;r.shield=4;
    r.power.cooldown=r.skill.cooldown=6;r.dashCD=2;
    r.nEnemies=0;
    // Keep all hops in the open starting circle. The more distant target
    // was behind a wall when the test translated the entire formation.
    const V at=r.p;
    if(event<2)r.p.x-=2;
    for(float range:{.75f,2.5f,4.5f}){
        auto& e=r.enemies[r.nEnemies++];
        e={};e.uid=++r.serial;e.age=10;e.hp=e.maxHp=10000;
        e.p=at+V{range,0};e.r=.38f;
    }
    if(hero==2||hero==7)r.enemies[0].mark=1;
    if(hero==4)r.enemies[0].burn=1;
    applySchool(r,event,at);
    SchoolSample s{};
    auto timeSaved=[](float seconds){return int(seconds*100+.5f);};
    s.damage=int(r.dealt+.5f);s.heal=int(r.healing+.5f);s.shield=int(r.shield-4+.5f);
    s.power=timeSaved(6-r.power.cooldown);s.skill=timeSaved(6-r.skill.cooldown);
    s.dodge=timeSaved(2-r.dashCD);s.haste=timeSaved(r.frenzy);
    for(int i=0;i<r.nEnemies;++i){
        const auto& e=r.enemies[i];
        s.marked+=e.mark>1;s.chilled+=e.chill>0;s.burning+=e.burn>1;
        s.pulled+=e.vel.x<0;s.pushed+=e.vel.x>0;
    }
    for(const auto& pet:r.skill.minions)s.raised+=pet.life>0;
    return s;
}

Practice study(Run& r,int hero,int last,int book){
    if(hero<0||hero>=NPilots||!finalTrait(last)||last>=TraitCount||group)return {};
    const int root=last%3,tree=schoolBits(root,book)|(1<<root)|(1<<prerequisite(last))|(1<<last);
    startTrained(r,{0,uint32_t(tree),4},301,hero);
    beginAct(r);
    r.hp=r.maxHp*.4f;
    Practice result{};
    for(int frame=0;frame<360;++frame){
        Input in{};
        in.cast=frame==0;in.skill=frame==86;in.dash=frame==93||frame==280;
        in.aim={1,0};
        spar(r,{},{1.7f,0},in);
        result.marks+=r.enemies[0].mark>0;
        result.chill+=r.enemies[0].chill>0;
        result.fire+=r.enemies[0].burn>0;
    }
    result.damage=int(r.dealt+.5f);result.heal=int(r.healing+.5f);result.shield=int(r.shield+.5f);
    return result;
}
void step(Run& r,Input input){
    r.nFx=0;
    if(r.campaign.chapter&&r.act.won()){settleSolo(r);return;}
    if(r.dead||(r.reward&&!r.act.active)||r.route.choosing||r.route.ending)return;
    ++r.tick;
    if(r.tick>=60){r.tick=0;count(r.seconds);}
    wave(r,input.revive);
    if((r.reward&&!r.act.active)||r.route.choosing||r.route.ending||r.vault.entrance>0)return;
    pilot(r,input);
    float dt=r.slow>0?Dt*.1f:Dt;
    foes(r,dt);
    projectiles(r,r.event==7?.43f*dt:dt);
    areas(r,dt);
    defeat(r);
    gatherShards(r);
    draft(r);
    if(r.campaign.chapter&&r.act.won())settleSolo(r);
}
void choose(Run& r,int slot){
    chooseIn(r,slot,r);
    if(r.campaign.chapter&&r.act.won())settleSolo(r);
}
static void chooseIn(Run& r,int slot,const Run& scene){
    if(!r.reward||slot<0||slot>=3||r.dead)return;
    if(r.gift!=Normal){
        const int id=r.choice[slot];
        if(r.gift==Attunement){
            if(id<1||id>=PassiveEnd||r.resonance.has(id)||r.resonance.passives[1])return;
            r.resonance.passives[r.resonance.passives[0]?1:0]=uint8_t(id);
        }else if(r.gift==Caravan){
            // With no vouchers left the same three slots carry free supplies.
            if(slot==2)heal(r,28);
            else if(vouchers(r.route)>0)r.route.sigils|=uint8_t(1<<((r.wave/3-1)*2+slot));
            else if(slot==0)protect(r,35);
            else {r.power.cooldown=0;r.skill.cooldown=0;r.frenzy=higher(r.frenzy,8.f);}
        }else if(r.gift==Calling){
            if(r.spec||id<0||id>(wideFen(r.act)?3:1)||(!wideFen(r.act)&&slot==2))return;
            r.spec=id+1;
        }else if(r.gift==Evolution)r.path=id+1;
        else if(id==Mend)heal(r,25);
        else if(id<Aegis)r.weapon=id;
        else r.armour=id;
        if(r.gift==Attunement||r.gift==Calling||r.gift==Evolution)
            noteChoice(r,r.gift==Attunement?ChoiceEntry::Passive:r.gift==Calling?ChoiceEntry::Specialization:ChoiceEntry::EvolutionPath,id,1);
        r.reward=false;r.gift=Normal;
        return;
    }
    auto grant=[&](int power){
        const auto gain=advanceCard(r,power);
        noteChoice(r,ChoiceEntry::Card,power,r.stack(power),overdrive(r)?4:-1);
        if(gain.shield>0)protect(r,gain.shield);
        if(gain.hp>0)heal(r,gain.hp);
    };
    if(overdrive(r)){
        r.pending=r.choice[slot]+1;
        noteChoice(r,ChoiceEntry::Oath,r.pending,1);
        if(r.pending==9)r.shield=0;
        if(r.premium){heal(r,18);earn(r,10);}
        // Only the cards of this ruleset count. Legacy runs have four
        // class arts, so unreachable slots must not block the final gifts.
        const int own=elements(r);
        int remaining=0,first=-1;
        for(int i=0;i<ArtEnd;++i)if(readyForHand(r,scene,i,own,0)){
            if(first<0)first=i;
            if(++remaining>2)break;
        }
        if(first>=0&&remaining<=2)grant(first);
        r.heat=0;
    }else{
        const int id=r.choice[slot];
        if(id<0||id>=CardCount||r.stack(id)>=cardCap(id))return;
        auto& history=r.premium?r.line.rare:r.rules.recent;
        r.line.known=uint8_t(elements(r)|(conductor(r)?8:0));
        r.rules.reserved[0]=uint8_t(id+1);
        for(int i=0;i<3;++i){
            history[i+3]=history[i];
            history[i]=i==slot&&!(r.act.active&&id>=NPerks)?0:uint8_t(r.choice[i]+1);
        }
        grant(id);
    }
    if(r.perks[54])heal(r,float(r.rankValue(54)));
    if(r.act.active)r.act.beat[0]&=~(3<<20);
    r.reward=false;r.premium=false;
    r.invuln=higher(r.invuln,.52f);
}
// Resolve the same choice on private scratch storage. The caller cannot
// roll a new hand, send inputs, emit to another seat or mutate the run.
OathReceipt previewOath(const Run& hero,int slot,Run& scratch){
    if(group||&hero==&scratch||slot<0||slot>=3||!hero.reward||hero.gift!=Normal||
       hero.dead||!overdrive(hero))return {};
    scratch=hero;
    choose(scratch,slot);
    OathReceipt result;
    for(int i=0;i<ArtEnd;++i)if(scratch.stack(i)!=hero.stack(i)){
        result.card=i;result.rank=scratch.stack(i);break;
    }
    result.coins=scratch.coins-hero.coins;
    result.hp=scratch.hp-hero.hp;result.shield=scratch.shield-hero.shield;
    return result;
}
bool overdrive(const Run& r){
    return r.heat>0;
}
const Text& stanceAt(int id){return Winds[id>0&&id<=WindCount?id:0];}
const Text& stance(const Run& r){return stanceAt(r.pending);}
const Text& offering(const Run& r,int slot){
    if(r.gift==Attunement)return passiveInfo(r.choice[slot]);
    if(r.gift==Calling)return Calls[r.pilot][r.choice[slot]];
    if(r.gift==Evolution)return Paths[r.pilot][r.choice[slot]];
    if(r.gift==Legendary)return Gear[r.choice[slot]];
    if(overdrive(r))return Winds[1+r.choice[slot]];
    const int id=r.choice[slot];
    if(id>=ArtEnd)return CommonTools[id-ArtEnd];
    return id<NPerks?Perks[id]:Arts[r.pilot][id-NPerks].card;
}
int cost(int i){
    if(i<0||i>=NMeta)return 0;
    constexpr int base[]={10,55,134,278}, stepCost[]={5,10,18,34};
    return base[i/5]+(i%5)*stepCost[i/5];
}
bool buy(Profile& p,int i){
    if(i<0||i>=NMeta||p.meta[i]||p.coins<cost(i))return false;
    p.coins-=cost(i);p.meta[i]=1;
    return true;
}
void finish(Profile& p,const Run& r){
    count(p.mastery[r.pilot],r.kills-r.campaign.paidKills);
    for(int i=0;i<NTypes;++i)count(p.slain[i],r.slain[i]);
    count(p.runs);count(p.coins,r.coins-r.campaign.paidCoins);count(p.kills,r.kills);count(p.bosses,r.bosses);count(p.casts,r.casts);
    p.bestSeconds=higher(r.seconds,p.bestSeconds);p.bestKills=higher(r.kills,p.bestKills);p.bestWave=higher(r.wave,p.bestWave);
    p.regions|=r.regions;p.seenEnemies|=r.seen;p.secrets|=r.secrets;
    for(int i=0;i<NPerks;++i)if(r.perks[i])p.found|=uint64_t(1)<<i;
    int owned=0;for(int k:p.meta)owned+=k;
    bool goals[NGoals]={
        true,r.kills>=40,r.bestPower>=3,r.shrines>=4,r.bosses>=1,
        r.wave>=2,r.wave>=10,r.wave>=20,p.regions==31,r.eliteKills>=10,
        r.maxStreak>=25,r.maxStreak>=100,r.bestPower>=6,p.casts>=50,r.parries>=25,
        r.seconds>=600,p.kills>=1000,bits(p.found)>=20,bits(p.found)>=50,owned>=20,
        bits(p.seenEnemies)>=15,p.runs>=10,r.level>=20,r.bosses>=5,p.secrets!=0
    };
    for(int i=0;i<NGoals;++i){
        if(goals[i]&&!(p.goals&(1u<<i))){
            p.goals|=1u<<i;
            if(i<5)p.pilots|=1u<<i;
            count(p.coins,5);
        }
    }
}

bool valid(const Profile& p){
    if((p.pilots&1)==0||p.pilots>=(1u<<NPilots)||p.goals>=(1u<<NGoals)||p.regions>=32||
        p.seenEnemies>=(1u<<NTypes)||p.secrets>=8||p.found>=(uint64_t(1)<<NPerks))return false;
    for(int i:p.meta)if(i<0||i>1)return false;
    for(int i=0;i<NPilots;++i){
        int tree=p.talents[i];
        if(p.mastery[i]<0||p.mastery[i]>MaxCounter||!legalTree(tree)||points(p,i)<0)return false;
    }
    for(int n:p.slain)if(n<0||n>MaxCounter)return false;
    for(int n:{p.coins,p.runs,p.kills,p.bosses,p.casts,p.bestSeconds,p.bestKills,p.bestWave})if(n<0||n>MaxCounter)return false;
    return true;
}
bool valid(const Run& r){
    auto finite=[](V v){return len2(v)<=1000000;};
    if(!campaignSound(r)||!r.resonance.valid()||!r.survey.sound()||!r.shards.sound())return false;
    if(r.loot.revision>PersonalLoot::RevisionMask||(r.loot.dropped&~(r.act.taken&PersonalLoot::Sites))||
       (!r.act.active&&r.loot.dropped))return false;
    for(const V p:r.loot.ground)if(!finite(p))return false;
    if(r.act.active){
        const Act& a=r.act;
        if(!r.route.active||r.route.choosing||r.route.tier||r.rules.challenge||r.wave>5||
           !soundDiscoveries(a)||(discovery(a)!=Discovery::None&&r.gift!=Normal)||
           a.quality[0]>2||a.offered<1||a.offered>r.level||a.seat<0||a.seat>3||a.lane<0||a.lane>2||
           (a.started&~510)||(a.done&~a.started)||((a.taken|a.loot)&~a.done)||
           (a.won()&&((a.done&14)!=14||!(a.taken&16)))||(!r.campaign.chapter&&a.won()!=bool(r.route.ending)))return false;
        for(int j=0;j<SiteCount;++j)if(!(a.progress[j]>=0&&a.progress[j]<=1&&
            a.live[j]>=0&&a.live[j]<=MaxEnemies&&a.quality[j]>=0&&a.quality[j]<=4&&
            a.next[j]>=0&&a.next[j]<=120&&a.beat[j]>=0&&a.beat[j]<encounterBeatLimit(a,j)&&finite(a.cache[j])))return false;
    }
    if(r.gift==Attunement){
        if(!r.act.active||r.resonance.passives[1])return false;
        for(int id:r.choice)if(id<1||id>=PassiveEnd||r.resonance.has(id))return false;
    }
    if(!routeValid(r)||!r.seed||!r.rng||r.biome<0||r.biome>=5||r.pilot<0||r.pilot>=NPilots||r.wave<1||r.level<1||
        r.power.ticks>Powers[r.pilot].ticks||!(r.power.cooldown>=0&&r.power.cooldown<=14)||
        !(r.power.yaw>=-3.142f&&r.power.yaw<=3.142f)||r.nEnemies<0||r.nEnemies>MaxEnemies||r.nZones<0||r.nZones>MaxZones||
        r.nShots<0||r.nShots>MaxShots||r.nFx<0||r.nFx>MaxFx||r.lastHit< -1||r.lastHit>=NTypes||
        r.event< -1||r.event>=NEvents||r.tick<0||r.tick>=60||r.secrets>=8||r.seen>=(1u<<NTypes)||r.regions>=32)return false;
    if(!legalTree(r.talents)||traitSpent(r.talents)>MaxTraining||r.path<0||r.path>(wideFen(r.act)?4:3)||
        r.weapon<0||r.weapon>Aegis-1||(r.armour&&(r.armour<Aegis||r.armour>=Mend))||
        r.gift<Normal||r.gift>Attunement||r.spec<0||r.spec>(wideFen(r.act)?4:2)||r.criticals<0||r.criticals>MaxCounter)return false;
    for(int n:r.slain)if(n<0||n>MaxCounter)return false;
    for(float n:{r.healing,r.blocked,r.powerDamage,r.bestHit,r.attune})if(!(n>=0&&n<1.e30f))return false;
    if((!wideFen(r.act)&&r.rules.reserved[1]>3)||r.rules.challenge<0||r.rules.challenge>3||r.rules.spent<0||r.rules.spent>r.perks[58]||
        r.rules.carry<0||r.rules.carry>=100||!(r.rules.bank>=0&&r.rules.bank<=16))return false;
    for(auto id:r.rules.recent)if(id>CardCount)return false;
    if(r.pilot==6&&r.line.target>15)return false;
    for(auto id:r.line.rare)if(id>CardCount)return false;
    const auto& sig=r.signature;
    for(auto rank:sig.ranks)if(rank>MaxRank)return false;
    if(sig.strikes<0||sig.strikes>11||!(sig.lock>=0&&sig.lock<=10&&sig.surge>=0&&sig.surge<=10&&sig.echo>=0&&sig.echo<=10)
        ||!std::isfinite(sig.anchor.x)||!std::isfinite(sig.anchor.y)||!std::isfinite(sig.origin.x)||!std::isfinite(sig.origin.y))return false;
    for(auto w:sig.wounds)if(w.stacks>5||w.time>180||w.uid<0)return false;
    for(auto rank:r.line.ranks)if(rank>MaxRank)return false;
    if(r.line.cursor>=4||r.line.known>15||r.line.streak<0||r.line.streak>3||r.line.target<0)return false;
    for(float t:{r.line.guard,r.line.tempo,r.line.ember})if(!(t>=0&&t<=20))return false;
    for(const auto& node:r.line.nodes)if(!(node.life>=0&&node.life<=9&&len2(node.p)<(r.act.active?(wideFen(r.act)?102400:57600):1024)))return false;
    if(r.gift && (!r.reward||r.heat!=0||r.premium))return false;
    if(r.gift==Calling||r.gift==Evolution){
        if(r.gift==Calling?r.spec!=0:r.path!=0)return false;
        if(wideFen(r.act)){
            for(int i=0;i<3;++i){
                if(r.choice[i]<0||r.choice[i]>3)return false;
                for(int j=0;j<i;++j)if(r.choice[i]==r.choice[j])return false;
            }
        }else if(r.choice[0]!=0||r.choice[1]!=1||r.choice[2]!=(r.gift==Calling?0:2))return false;
    }
    if(r.gift==Legendary&&(r.choice[0]<Fang||r.choice[0]>=Aegis||r.choice[1]<Aegis||r.choice[1]>=Mend||r.choice[2]!=Mend))return false;
    if(r.stage>3||r.waiting>waveSize(r)||(r.rest>0&&(r.waiting||r.nEnemies)))return false;
    if(r.pending<0||r.pending>WindCount||!(r.heat==0||r.heat==1))return false;
    for(int k:r.choice)if(k<0||k>=(overdrive(r)?WindCount:CardCount))return false;
    for(int k=0;k<NPerks;++k)if(r.perks[k]<0||r.perks[k]>MaxRank)return false;
    for(int k:r.meta)if(k<0||k>1)return false;
    for(int n:{r.seconds,r.kills,r.bosses,r.casts,r.coins,r.wave,r.level,r.serial,int(r.stage),r.pending,r.queued,r.streak,
        r.maxStreak,r.eliteKills,r.shrines,r.bestPower,r.parries})if(n<0||n>MaxCounter)return false;
    if(!(len2(r.p)<=sq(r.act.active?(wideFen(r.act)?280.f:200.f):Arena)&&r.hp>=0&&r.maxHp>0&&r.hp<=r.maxHp&&r.maxHp<1000&&r.need>=1&&r.shield>=0&&r.shield<=r.shieldCap()))return false;
    for(V v:{r.velocity,r.dir,r.power.focus,r.dashDir})if(!finite(v))return false;
    for(float f:{r.waveTime,r.rest,r.eventTime,r.xp,r.need,r.dashCD,r.dashMax,r.dashTime,r.invuln,r.flash,
        r.spawn,r.fire,r.slow,r.frenzy,r.special,r.pulse,r.ward,r.delay,r.grace,r.heat,r.incoming,r.dealt})
        if(!(f>=-1&&f<1.e30f))return false;
    for(int i=0;i<r.nEnemies;++i){
        const auto& e=r.enemies[i];
        if(r.act.active&&r.act.origins[i]>=SiteCount)return false;
        if(e.type<0||e.type>=NTypes||e.breed>10||e.ward>240||((e.breed||e.ward)&&!wideFen(r.act))||e.elite< -1||e.elite>=8||!finite(e.p)||!finite(e.dir)||!finite(e.vel)||
           (e.breed>8&&(e.type<16||e.type>18))||(e.breed&&e.breed<=8&&(e.type>=5||e.type==3||e.elite>=0))||
           !(e.maxHp>0&&e.maxHp<1.e6f&&e.hp<=e.maxHp&&e.hp>=-1.e6f&&e.r>0&&e.r<5&&e.age>=0&&e.age<7201)
           ||e.spare||e.arcRole>2||(e.arcRole&&(!r.campaign.chapter||e.breed||e.type!=(e.arcRole==1?4:16)||e.elite>=0||chapter_play::territory(r)<0))||e.phase<0||e.phase>1||e.powerHit>1||e.reactionTime>48||e.nextReaction>48||e.lastReaction>48||e.reactionType>3||
           ((e.reactionTime||e.nextReaction||e.lastReaction)&&!e.reactionType)||e.action<0||e.action>MaxCounter)return false;
        for(float f:{e.flash,e.chill,e.burn,e.warn,e.clock,e.rush,e.mark})if(!(f>=0&&f<1000))return false;
    }
    for(int i=0;i<r.nShots;++i){
        const auto& s=r.shots[i];
        if(!finite(s.p)||!finite(s.vel)||s.source< -1||s.source>=NTypes||s.pierce<0||s.pierce>6+rankValue(2,MaxRank)+rankValue(3,MaxRank)+1||
           !(s.r>=0&&s.r<5&&s.dmg>0&&s.dmg<10000&&s.life>0&&s.life<15))return false;
    }
    for(int i=0;i<r.nZones;++i){
        const auto& z=r.zones[i];
        if(!finite(z.a)||!finite(z.b)||(r.campaign.chapter&&z.source>=0&&(z.firstGesture>4||(z.signer&&(!z.firstGesture||!z.arcRole))||(z.arcRole==3&&(z.firstGesture||(z.source!=11&&z.source!=18)))))||z.kind<0||z.kind>Vortex||z.source< -1||z.source>=NTypes||
            !(z.r>0&&z.r<50&&z.time>0&&z.time<=z.total&&z.total<100))return false;
    }
    return true;
}
Input autopilot(const Run& r,int seat){
    Input input;
    if(r.act.active){
        int site=1;
        while(site<4&&(r.act.done&(1<<site)))++site;
        const float seconds=r.seconds+r.tick*Dt;
        const V focus=land(r.act).sites[site].p;
        const V orbit=angle(seconds*1.32f+seat*1.57f);
        V goal=focus+orbit*4.1f;
        if(len2(r.p-focus)>sq(8.f))goal=marchWaypoint(r.act,r.p,site);
        float closest=1.e6f;
        for(int i=0;i<r.nEnemies;++i){
            V diff=r.enemies[i].p-r.p;
            if(len2(diff)<closest){
                closest=len2(diff);input.target=r.enemies[i].p;input.hasTarget=true;
            }
        }
        if(site!=4&&r.act.progress[site]>=1&&input.hasTarget){
            float nearestGuard=1.e6f;
            for(int i=0;i<r.nEnemies;++i)if(r.act.origins[i]==site&&len2(r.enemies[i].p-r.p)<nearestGuard){
                nearestGuard=len2(r.enemies[i].p-r.p);goal=r.enemies[i].p;
            }
        }
        if(site==4&&closest<20&&closest>1&&len2(r.p-focus)<sq(12.f))goal=r.p+side(normal(input.target-r.p))*4.f;
        if(r.pilot==4&&closest>sq(2.75f)&&closest<sq(9.f)&&len2(r.p-focus)<sq(9.f)&&
           (site==4||r.act.progress[site]>=1))goal=input.target;
        if(site==4&&len2(r.p-Portcullis)<sq(1.6f))goal=Portcullis+V{2.4f,0};
        if(guardianShot(r)>=0)return {};
        input.move=normal(goal-r.p);
        input.revive=true;
        input.dash=(closest<3.f||len2(r.p-focus)>sq(14.f))&&r.dashCD<=0;
        input.cast=closest<100&&r.power.cooldown<=0&&!r.power.ticks;
        input.skill=closest<81&&r.skill.cooldown<=0;
        // Let the legion strike before detonating it. Only detonate an
        // empty formation if the next summon is still far away.
        if(input.skill&&r.pilot==8){
            float life=0;
            for(const auto& pet:r.skill.minions)life=higher(life,pet.life);
            input.skill=!input.cast&&(life>0?life<1.25f:(closest<16&&r.power.cooldown>5));
        }
        return input;
    }
    if(r.vault.room&&r.vault.cleared){
        const int pad=vaultKey(r)^((seat%2)*3);
        V target=r.vault.solved?vaultGate(r):vaultPad(pad);
        if(len2(target-r.p)>.16f)input.move=normal(target-r.p);
        return input;
    }
    V v=normal(r.p);
    V path=side(v)*1.1f+v*((11.f-std::sqrt(len2(r.p)))*.32f);
    for(int i=0;i<r.nEnemies;++i){
        V diff=r.p-r.enemies[i].p;
        if(len2(diff)<20)path=path+normal(diff)*(.85f/(.3f+len2(diff)));
    }
    // Hunt down the last stragglers instead of orbiting stationary casters forever.
    if(!r.waiting && r.nEnemies){
        for(int i=0;i<r.nEnemies;++i)if(r.enemies[i].hp>0){
            path=r.enemies[i].p-r.p;
            break;
        }
    }
    input.move=normal(path);
    input.dash=r.dashCD<=0;
    if(r.power.cooldown<=0&&!r.power.ticks&&r.rest<=0){
        float nearestDist=1.e6f;
        for(int i=0;i<r.nEnemies;++i){
            const auto& e=r.enemies[i];
            const float d2=len2(e.p-r.p);
            if(d2<nearestDist){nearestDist=d2;input.target=e.p;input.hasTarget=true;}
        }
        input.cast=nearestDist<sq(r.pilot==0||r.pilot==4?5.3f:13.f);
    }
    return input;
}
} // namespace flight

#if defined(WITH_EDITOR) || defined(SILLAGE_DRILL)
// Isolated camera lab. Access to exactly the simulation's private cast
// functions, without exporting them to gameplay or the network.
#include "ChapterDrill.inl"
#endif

#if defined(_MSC_VER)
#pragma float_control(pop)
#endif
