#include "Flight.h"

#include <algorithm>
#include <cmath>
#include <new>
#include <cstddef>
#include <cstring>
#include <type_traits>

namespace flight {
static_assert(std::is_trivially_copyable_v<Run> && std::is_trivially_copyable_v<Profile>);

const Text Pilots[]={
    {"Chevalier","Lame enchantée. Fauche en arc, dévie les tirs et accélère après chaque esquive."},
    {"Brisefer","Sa hache repousse et fragilise. Frapper trois ennemis d’un coup rend 3 de bouclier."},
    {"Rôdeuse","Arc long. Ses flèches transpercent la horde. Viser à la main favorise les critiques."},
    {"Arcaniste","Bâton runique. Deux orbes guidés et une esquive vive, mais peu de vie."},
    {"Paladin","Marteau ardent. Embrase ses cibles et irradie les ennemis proches."},
    {"Berserker écarlate","Deux haches. Vos attaques accélèrent à mesure que vos PV diminuent."},
    {"Oracle du givre","Trident de glace. Les éclats ralentissent les ennemis. L’éclat central traverse une cible."},
    {"Faucheuse du voile","Une faux et un grimoire. Les frappes de faux marquent leurs cibles et les fragilisent."},
    {"Nécromancien","Un sceptre d’os. Ses projectiles poursuivent les ennemis. Levez une armée puis sacrifiez-la avec Maj."}
};
const PowerDef Powers[]={
    {"Danse d’acier","Tournez en avançant. Votre lame frappe quatre fois autour de vous et renvoie les tirs.",6,84,4.65f},
    {"Fendeterre","Visez une direction. Une faille de pierre brise les charges et culmine en une explosion.",7,54,2.85f},
    {"Ronceciel","Visez le sol. Cinq volées de flèches clouent vos proies sur place et les rendent vulnérables.",8,120,5.3f},
    {"Pas astral","Traversez les ennemis vers le curseur. Déchirez votre trajectoire et gelez les deux extrémités.",5,27,3.35f},
    {"Aube sacrée","Dressez un refuge de lumière. Restez dans son halo pour guérir pendant que vos ennemis brûlent.",12,300,5.75f},
    {"Festin rouge","Déchaînez six frappes autour de vous en marchant. Chaque nouvelle victime vous rend 2 PV, jusqu’à huit victimes.",8,120,4.1f},
    {"Nuit polaire","Visez le sol pour lever un blizzard. Quatre bourrasques glacent les cibles et dissipent les tirs.",9,180,5.1f},
    {"Moisson d’âmes","Attirez les monstres vers le point visé. Après trois pulsations, la faille implose.",10,108,5.7f},
    {"Légion funèbre","Trois squelettes combattent 12 s. Ils frappent toutes les 0,75 s. Les dégâts affichés sont ceux d’un coup.",14,30,1.85f}
};
const Skill Skills[] = {
    {"Rempart","Gagnez 18 de bouclier et dissipez les tirs dans un rayon de 3 m pendant 3 s.",10,3},
    {"Aimant de fer","Attirez les monstres à moins de 8 m. Infligez 60 dégâts et marquez-les 3 s.",8,0},
    {"Éventail","Tirez 9 flèches de 32 dégâts vers le curseur.",6,0},
    {"Foudre vive","La foudre frappe jusqu’à 7 fois pour 52 dégâts par impact.",7,0},
    {"Grâce","Rendez 20 PV à tous les alliés vivants dans un rayon de 8 m, vous compris.",14,0},
    {"Soif de sang","Pendant 4 s, attaquez 65 % plus vite et récupérez 3 PV par élimination.",12,4},
    {"Fracture","Sur 10 m, infligez 45 dégâts, ou 135 aux cibles glacées. Chaque cible glacée vous donne 4 de bouclier (12 max).",8,0},
    {"Sentence","À 7 m, 66 dégâts ou 297 sur cible marquée. +3 de bouclier par marque, 12 max.",9,0},
    {"Ossuaire","Sacrifiez chaque squelette pour 155 dégâts sur 4 m et 5 PV. Sans légion, une onde de 80 dégâts vous entoure.",9,0}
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
    {"Réserve profonde","Gagnez 10 de bouclier. Plafond porté de 60 à 70 pour cette partie."},
    {"Bref répit","Quand vous ou vos serviteurs tuez un ennemi, votre clic droit récupère 0,5 s de recharge. Une fois par seconde maximum."}
};
const Text Perks[]={
    {"Trident","Chaque salve tire deux projectiles obliques à 65 % de puissance."},
    {"Arrière-garde","Tirez aussi vers l’arrière."},
    {"Perce-maille","Les tirs traversent deux cibles supplémentaires."},
    {"Ricochet","Les tirs repartent vers une cible proche après impact."},
    {"Lucioles","Les tirs suivent l’ennemi proche. Les orbes de l’arcaniste virent plus vite."},
    {"Sang de dragon","Les impacts embrasent leurs cibles. Les flammes du paladin durent six secondes."},
    {"Givre","Les tirs ralentissent les ennemis."},
    {"Orage","Les critiques propagent la foudre vers deux voisins."},
    {"Œil vif","Double les chances de coup critique en tir automatique."},
    {"Croc","Les critiques repoussent les ennemis et les rendent vulnérables."},
    {"Longue portée","Les tirs sont plus rapides et portent plus loin."},
    {"Première frappe","Votre premier coup d’arme contre chaque ennemi inflige 25 % de dégâts supplémentaires."},
    {"Soleil couchant","Les tirs achèvent les ennemis ordinaires sous 25 % de vie."},
    {"Pointe lourde","Les projectiles grossissent et frappent 20 % plus fort."},
    {"Onde de choc","Une fois sur cinq, un impact déclenche une onde de choc."},

    {"Impulsion","L’esquive libère six flèches dans toutes les directions."},
    {"Pavois de cuivre","Infligez des dégâts de collision pendant l’esquive."},
    {"Braises","Embrasez les ennemis au départ de chaque esquive."},
    {"Dégel","L’esquive gèle les ennemis à l’arrivée."},
    {"Réflexe","Esquivez à travers les projectiles pour les retourner."},
    {"Pas du loup","Récupérez votre esquive 30 % plus vite."},
    {"Longue foulée","L’esquive porte plus loin et accorde une protection prolongée."},
    {"Garde haute","L’esquive régénère deux points de bouclier."},
    {"Élan","Tirez en rafale après chaque esquive."},
    {"Second souffle","Chaque esquive réduit de 0,7 s la recharge du pouvoir."},

    {"Ampleur","Augmentez le rayon des effets de votre pouvoir de 25 %."},
    {"Offrande","Votre pouvoir rend 2 PV par ennemi distinct touché, jusqu’à 10 PV."},
    {"Impatience","Réduisez la recharge du pouvoir de 22 %."},
    {"Vœu de célérité","Toucher trois ennemis avec un pouvoir réarme votre esquive."},
    {"Exorcisme","Les tirs interceptés par votre pouvoir explosent et blessent les ennemis."},
    {"Ciel brisé","Lancer un pouvoir déclenche une chaîne de trois éclairs."},
    {"Morsure de l’hiver","Votre pouvoir gèle ses victimes et les rend vulnérables."},
    {"Garde mystique","Lancer un pouvoir donne 12 points de bouclier."},
    {"Sentence","Votre pouvoir frappe deux fois plus fort les ennemis sous la moitié de leur vie."},
    {"Sablier","Lancer un pouvoir ralentit les ennemis pendant une seconde."},

    {"Flammèche","Les ennemis en feu explosent en mourant."},
    {"Frimas","Les ennemis gelés libèrent cinq flèches en mourant."},
    {"Acier trempé","Vos tirs et coups de mêlée infligent le triple de dégâts aux cibles en feu et givrées."},
    {"Conducteur","Vos éclairs appliquent Brûlure pendant 3 s et Marque."},
    {"Pyromancie","La Brûlure fait plus de dégâts aux cibles marquées."},
    {"Malédiction","Une élimination sur huit libère trois projectiles guidés."},
    {"Effervescence","Dix éliminations sans subir de dégâts réarment l’esquive."},
    {"Onde de retour","Quand vous êtes touché, repoussez les ennemis proches par une onde."},
    {"Vengeance","Après avoir subi des dégâts, accélérez le tir pendant trois secondes."},
    {"Dents de verre","Tuer une élite rend 5 PV et 3 de bouclier. Délai de quatre secondes."},

    {"Couronne","Chaque seconde, une aura blesse et embrase les ennemis proches."},
    {"Résilience","Sous 35 % de vos PV, vous récupérez de la vie chaque seconde."},
    {"Vigueur","Gagnez 35 points de vie maximum et soignez vos blessures."},
    {"Vase sacré","Chaque autel libère une onde et recharge le bouclier."},
    {"Aimant","Absorbez les autels à distance et récupérez 15 PV au lieu de 9."},
    {"Bannière","Un bouclier se recharge entre les vagues."},
    {"Marche forcée","Près de la bordure, courez et attaquez plus vite."},
    {"Sang-froid","À l’arrêt, gagnez 55 % de cadence de tir."},
    {"Dernier mot","Sous 30 % de vie, chaque tir est critique."},
    {"Éclaircie","Vos choix de sort restaurent 15 points de vie."},

    {"Esprits jumeaux","Deux esprits traquent vos ennemis à chaque salve."},
    {"Éternité","Chaque quatrième pouvoir est prêt à nouveau dès la fin de son effet."},
    {"Jugement","Chaque esquive lance une chaîne de quatre éclairs."},
    {"Œuf du soleil","Revenez une fois à la vie en purgeant les tirs ennemis."},
    {"Météore","Chaque seconde, une onde explosive cible l’ennemi le plus imposant."}
};
const Text Meta[]={
    {"Cuirasse","Démarrez avec 10 points de vie supplémentaires."},
    {"Talisman","Démarrez avec 12 points de bouclier."},
    {"Grèves","Augmentez la vitesse de course de 7 %."},
    {"Boussole","Raccourcissez la recharge de l’esquive de 8 %."},
    {"Acier","Gagnez un point de dégâts par tir."},
    {"Glyphe","Vos pouvoirs infligent 20 % de dégâts en plus."},
    {"Cachet","Les autels rapportent deux éclats supplémentaires."},
    {"Grimoire","Le premier choix de sort arrive plus tôt."},
    {"Lisière","Gagnez une seconde de protection au début des vagues."},
    {"Fer de lance","Démarrez chaque vague avec trois secondes de tir rapide."},
    {"Baume","Récupérez cinq points de vie en fin de vague."},
    {"Écaille","Prolongez la protection après un coup."},
    {"Sablier d’or","Réduisez la recharge de votre pouvoir de 10 %."},
    {"Fanal","Chaque vague comporte un autel supplémentaire."},
    {"Encrier","Les élites rapportent davantage d’expérience."},
    {"Dague d’or","Augmentez la chance de critique de cinq points."},
    {"Flèche","Accélérez vos projectiles de 15 %."},
    {"Aurore","Chaque gardien majeur vaincu remplit la jauge de vie."},
    {"Reliquaire","Lancer un pouvoir dissipe aussi les tirs à moins de 4 m de vous."},
    {"Couronne impériale","Obtenez un sort rare au premier niveau gagné."}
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
    {"Recueil","Découvrez 20 sorts."},
    {"Bibliothèque","Découvrez 50 sorts."},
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
    {"Serment du cerf","Courez 32 % plus vite. L’esquive se recharge 20 % moins vite."},
    {"Serment de la chasse","Huit flèches surgissent à chaque pouvoir. Vos tirs portent 30 % moins loin."},
    {"Serment du scribe","Les pouvoirs triplent leurs dégâts. Les projectiles perdent 25 % de puissance."},
    {"Serment du roc","Subissez 40 % de dégâts en moins. Votre vitesse de course baisse de 20 %."},
    {"Serment de l’usurier","Doublez les récompenses des éliminations. Subissez 30 % de dégâts en plus."},
    {"Serment du veilleur","Un champ détourne les tirs proches chaque seconde. Recharge d’esquive allongée."},
    {"Serment de la forge","Chaque esquive lance quatre mines alliées. Votre pouvoir perd 30 % de puissance."},
    {"Serment du duel","Tirez deux fois plus vite à moins de six mètres, moitié moins vite au-delà."},
    {"Serment du gouffre","Une onde aspire et blesse les ennemis proches. Vous perdez votre bouclier."}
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
    r.xp+=value*(r.act.active?.615f:.44f)/(1+.31f*allies);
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
    queueFx(r.fx,r.nFx,fx);
}
void zone(Run& r,int kind,V a,float radius,float delay,int source=-1,V b={}){
    if(r.nZones>=MaxZones)return;
    r.zones[r.nZones++]={a,b,radius,delay,delay,kind,source};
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
    if(r.route.tier>=2)n*=.65f;
    if(r.route.flags&&r.route.trail[5]==2)n*=.5f;
    if(r.pilot==4&&r.art(0)&&r.pending!=9&&r.hp+n>r.maxHp)
        protect(r,(r.hp+n-r.maxHp)*(.01f*r.art(0)));
    if(r.hp>=r.maxHp)return;
    if(group)group->scores[group->current].heals+=lower(n,r.maxHp-r.hp);
    r.healing+=lower(n,r.maxHp-r.hp);
    emit(r,Heal,r.p,lower(n,r.maxHp-r.hp));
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
void hit(Run& r,Enemy& e,float n,bool crit=false,bool direct=false,bool reaction=false,int family=PhysicalHit){
    if(e.hp<=0||(r.act.active&&e.type==20&&e.age<Entrance)||buried(r,e))return;
    if(n>0)n*=runeHit(r,e,direct,crit,reaction,family);
    // Test the facing before a hero consumes frost or fire for a combo.
    // Shattering a frozen guard should not restore its armour mid-hit.
    const bool guarded=e.type==5&&e.chill<=0&&e.burn<=0;
    const bool warded=e.ward&&n>=5;
    bool resisted=warded;
    if(warded){e.ward=0;n*=.55f;emit(r,Spark,e.p,1.6f);}
    if(n>=5&&!reaction)relicHit(r,e,n,crit,direct);
    if(e.mark>0)n*=1.5f;
    if(r.route.flags){
        if(r.route.trail[5]==2)n*=1.16f;
        if(r.route.sigils&1)n*=1.12f;
        if((r.route.sigils&16)&&e.type>=15)n*=1.4f;
    }
    if(r.charm==2&&(e.elite>=0||e.type>=15))n*=1.3f;
    if(n>=5&&!reaction&&!(e.burn>0&&e.chill>0)&&!(e.mark>0&&(e.chill>0||e.burn>0))){
        // During the Act, let a pair complete before an older class bonus
        // can spend its only ingredient. The bonus still applies to lone hits.
        const bool weaving=r.act.active&&((r.pilot==6&&e.burn>0)||
            (e.chill>0&&(r.perks[5]||r.weapon==Emberbrand||(r.pilot==5&&r.talent(6))))||
            (e.burn>0&&(r.perks[6]||r.pilot==7||(r.pilot==0&&r.talent(6)&&r.dashTime>0))));
        if(!weaving&&(r.pilot==1||r.pilot==5)&&e.chill>0){
            e.chill=0;n+=72;e.mark=higher(e.mark,2.f);combo(r,1,e.p);
        }else if((r.pilot==2||r.pilot==3)&&e.mark>0){
            n*=1.35f;combo(r,2,e.p);
        }else if(!weaving&&(r.pilot==0||r.pilot==7)&&e.burn>0){
            e.burn=0;n+=64;protect(r,3);combo(r,3,e.p);
        }else if(!weaving&&r.pilot==6&&e.burn>0){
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
    if(e.breed==3&&!direct&&n>=5&&!reaction&&e.mark<.35f){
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
        queueFx(r.fx,r.nFx,fx);
    }
}
// Contact means intersection with the target's footprint, including tangency.
bool touchesDisc(V center,float radius,V point,float body){
    return len2(point-center)<=sq(radius+body);
}
#include "Fusions.inl"
void pulse(Run& r,V p,float radius,float dmg,bool chill=false,bool knock=false,int effect=Pulse,float tag=0){
    emit(r,effect,p,radius,{},{tag,dmg});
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
        fuse(r,e);
    }
}
void lightning(Run& r,V p,int times,float dmg,int skip=-1){
    int previous=-1;
    for(int i=0;i<times;++i){
        Enemy* e=nearest(r,p,skip,15,previous);
        if(r.pilot==0&&r.art(3)&&i>0){
            float best=225;
            for(int j=0;j<r.nEnemies;++j){
                auto& target=r.enemies[j];
                const float d=len2(target.p-p);
                if(target.hp>0&&target.mark>0&&target.uid!=skip&&target.uid!=previous&&d<best){
                    e=&target;best=d;
                }
            }
        }
        if(!e)break;
        emit(r,Chain,p,dmg,e->p,{float(i),float(times)});
        // A burning foe must keep its fire until Thunder Oath can pair it.
        const bool oath=r.pilot==0&&r.art(3);
        if(oath&&e->burn>0)e->mark=higher(e->mark,2.f);
        hit(r,*e,dmg,true,false,false,ArcHit);
        if(r.perks[38]){ignite(r,*e,3);e->mark=higher(e->mark,float(r.rankValue(38)));}
        if(oath)e->mark=higher(e->mark,2.f);
        if(r.pilot==3&&r.art(3)){e->chill=higher(e->chill,float(r.art(3)));e->mark=higher(e->mark,2.f);}
        fuse(r,*e);
        p=e->p;
        previous=skip;skip=e->uid;
    }
}
void hurt(Run& r,float n,int source,int attack=0,V incoming={}){
    if(r.invuln>0||r.dead||guardianShot(r)>=0)return;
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
    if(r.perks[43])r.frenzy=float(r.rankValue(43));
    Fx injury{Hurt,r.p,{loss,absorbed},normal(incoming,{}),n};
    injury.recipient=group?group->current:0;
    injury.attack=attack;injury.foe=source>=0&&source<NTypes?source+1:0;
    injury.broken=absorbed>0&&r.shield<=0;
    queueFx(r.fx,r.nFx,injury);
    if(r.hp<=0){
        if(r.perks[58]>r.rules.spent){
            ++r.rules.spent;
            r.hp=r.maxHp*.8f;
            r.invuln=3;
            r.nShots=0;
            pulse(r,r.p,10,150,true,true);
            emit(r,Heal,r.p,r.hp);
        }else{
            r.hp=0;r.dead=true;r.reward=false;r.gift=Normal;
        }
    }
}
static float missileSpeed(const Run& r){
    return 1.f+r.rankValue(10)*.01f+r.meta[16]*.15f;
}
void shoot(Run& r,V p,V v,float dmg,float life,int src=-1,int style=0,bool manual=false){
    if(r.nShots>=MaxShots)return;
    Shot& s=r.shots[r.nShots++];
    s={};
    if(group){s.owner=uint8_t(group->current);s.track=(++group->shotSerial)&16383;}
    if(src<0&&r.pilot>=5&&r.talent(3))dmg*=1.15f;
    s.p=p;s.vel=v;s.source=src;s.dmg=dmg;s.life=life;s.hostile=src>=0;s.style=style;
    if(s.hostile){s.r=style==2?.31f:.18f;return;}
    auto u=r.perks;
    s.crit=random01(r)<critChance(r,manual);
    s.dmg=(dmg+r.meta[4])*(s.crit&&r.weapon==Fang?1.35f:1.f)*(s.crit?2.1f:1.f)*(1+.01f*r.rankValue(13));
    s.vel=v*missileSpeed(r);
    s.life*=1+.01f*r.rankValue(10);
    if(r.pending==2)s.life*=.7f;
    if(r.pending==3)s.dmg*=.75f;
    if(s.style==3){s.life=4;s.r=.47f;s.pierce=0;return;}
    s.r=(u[13]?.28f:.14f)+(r.pilot==2?.1f:0);
    s.pierce=(r.pilot==2?(r.talent(3)?6:4):0)+r.rankValue(2)+r.rankValue(3);
    if(r.pilot==8&&r.talent(3))++s.pierce;
    if(s.style==4){s.r+=.18f;++s.pierce;}
}
void spread(Run& r,V p,int countShots,float speed,float dmg,int src=-1,float offset=0,int style=0){
    for(int i=0;i<countShots;++i)shoot(r,p,angle(offset+Tau*i/countShots)*speed,dmg,src>=0?6.f:1.2f,src,style);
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
void swing(Run& r,V aim,V arc,bool manual){
    const bool charged=r.pilot==0&&r.art(3)&&r.line.ember>0;

    int cleaved=0;
    const float edge=std::cos(arc.y);
    auto touches=[&](V p,float radius){
        V d=p-r.p;
        return len2(d)<=sq(radius+arc.x)&&(len2(d)<=radius*radius||dot(aim,normal(d))>=edge);
    };
    if(r.pilot==0){
        for(int i=r.nShots-1;i>=0;--i){
            Shot& s=r.shots[i];
            if(!s.hostile||!touches(s.p,s.r))continue;
            emit(r,Spark,s.p);
            if(r.talent(4))protect(r,1);
            count(r.parries);parryArts(r);
            s=r.shots[--r.nShots];
        }
    }
    const auto u=r.perks;
    for(int i=0;i<r.nEnemies;++i){
        Enemy& e=r.enemies[i];
        if(e.hp<=0||!touches(e.p,e.r))continue;
        if(!cleaved&&charged){
            const bool full=r.line.ember>5;
            r.line.ember=0;r.line.streak=0;
            lightning(r,e.p,r.art(3),full?45.f:26.f);
        }
        ++cleaved;
        if(e.hp<=0)continue;
        bool crit=(r.pilot==0&&r.dashTime>0)||(u[53]&&r.hp<=.01f*r.rankValue(53)*r.maxHp)||
            random01(r)<critChance(r,manual);
        if(crit)count(r.criticals);
        float force=r.pilot==1?47.f:r.pilot==4?(r.act.active?63.f:42.f):31.f;
        if(r.pilot>=5&&r.talent(3))force*=1.15f;
        if(r.talent(3))force*=r.pilot==0?1.25f:r.pilot==4?1.3f:1.f;
        if(crit&&r.weapon==Fang)force*=1.35f;
        if(e.chill>0&&e.burn>0&&u[37])force*=r.rankValue(37);
        if(r.pilot==5){
            if(r.art(0)&&r.hp<.5f*r.maxHp&&!r.line.guard){protect(r,float(r.art(0)));r.line.guard=1;}
            if(r.art(1)){
                auto& l=r.line;
                l.streak=l.ember&&l.target==e.uid?lower(3,l.streak+1):0;
                l.target=e.uid;l.ember=2;
                force*=1+.01f*r.art(1)*l.streak;
            }
        }
        const int k=r.pilot;
        const bool tempered=k==1&&wideFen(r.act)&&(e.chill>0||e.mark>0);
        const bool marked=e.mark>0,champion=e.elite>=0||e.type>=15;
        if(k==1&&r.talent(0)&&marked)force*=1.15f;
        if(k==1&&r.talent(9)&&champion)force*=1.35f;
        if(k==4&&r.talent(6)&&e.burn>0)force*=1.30f;
        if(k==5&&r.talent(0)&&r.hp<r.maxHp*.5f)force*=1.15f;
        if(k==5&&r.talent(9)&&e.chill>0)force*=1.25f;
        if(wildFen(r.act)&&!group&&marked&&r.signature.lock<=0){
            // A second scythe pass reaps a mark. It remains available to
            // Sentence, including when several targets share the same swing.
            if(k==7){heal(r,4);r.signature.lock=1.65f;}
        }
        if(k==7&&r.talent(6)&&champion)force*=1.25f;
        signatureHit(r,e,force);
        if(force>=5&&e.hp>0)relicHit(r,e,force,crit,true);
        hit(r,e,(force+2*r.meta[4])*(crit?2.f:1.f)*opening(r,e),crit);
        if(k==0&&r.talent(6)&&r.dashTime>0)e.mark=higher(e.mark,2.f);
        if(crit&&((k==0&&r.talent(9))||(k==5&&r.talent(6))))ignite(r,e,4);
        if(k==1&&r.talent(6))e.chill=higher(e.chill,1.4f);
        if(k==4&&r.talent(9)&&crit)ignite(r,e,7);
        if(k==7&&r.talent(9)&&marked)e.chill=higher(e.chill,2.f);
        if(r.pilot==1&&r.art(0)&&!r.line.guard){
            if(tempered&&r.pending!=9){protect(r,3);emit(r,Spark,r.p,1.4f);}
            pulse(r,e.p+normal(e.p-r.p)*1.5f,3,float(r.art(0)),false,true);r.line.guard=.6f;
        }
        if(r.pilot==7&&r.art(0)&&!r.line.guard){
            if(auto* next=nearest(r,e.p,e.uid,8)){
                emit(r,Chain,e.p,float(r.art(0)),next->p);
                hit(r,*next,float(r.art(0)));r.line.guard=.35f;
            }
        }
        if(r.pilot==4||u[5])ignite(r,e,r.pilot==4&&u[5]?6.f:3.f);
        if(r.weapon==Emberbrand)ignite(r,e,higher(e.burn,4.f));
        if(u[6])e.chill=higher(e.chill,.1f*r.rankValue(6));
        if(r.pilot==1||r.pilot==7||(crit&&u[9]))e.mark=higher(e.mark,crit&&u[9]?.1f*r.rankValue(9):2.4f);
        if(k==7&&r.talent(3))e.mark=higher(e.mark,3.5f);
        if(e.type<15){
            e.vel=normal(e.p-r.p)*(r.pilot==1?14.f:6.f);
            if(r.pilot==1)e.rush=0;
        }
        fuse(r,e);
        if(crit&&u[7])lightning(r,e.p,r.rankValue(7),21,e.uid);
    }
    if(cleaved&&r.pilot==0&&r.art(3)){
        if(!charged&&!r.line.ember&&r.shield>0&&++r.line.streak>=3){
            r.line.streak=0;r.line.ember=1;
        }
    }
    if(r.pilot==1&&r.talent(1)&&cleaved>=2)protect(r,1);
    if(r.pilot==1 && cleaved>=3 && r.shield<r.shieldCap() && r.pending!=9){
        protect(r,r.talent(4)?7.f:3.f);
        emit(r,Spark,r.p);
    }
}
// Velocity is a combination of AI steering and a short knockback impulse.
// Predict only at release. The projectile still flies and collides normally.
static float movementRate(const Run& r){return (1.f+lower(.9f,.18f*difficulty(r)))*(1+.14f*pressure(r)+.065f*r.rules.challenge);}
static V enemyDrift(const Enemy& e,V d,float d2,V heading,bool fen){
    int type=e.type;
    V flank=side(d)*((e.uid%2)?1.f:-1.f);
    auto orbit=[&](float distance,float angular){return d*(d2>sq(distance)?2.2f:d2<sq(distance-2)?-1.6f:0.f)+flank*angular;};
    if(fen){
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
    const V drift=enemyDrift(e,d,len2(toward),heading,r.act.active)*movementRate(r);
    const float rate=(e.chill>0?(e.type<15?.34f:.68f):1.f)*(r.slow>0?.1f:1.f);
    const float horizon=lower(.8f,life*(1+.01f*r.rankValue(10))*(r.pending==2?.7f:1.f));
    V delta=relative;
    // Fixed-point flight time includes the limited charge and the decaying kick.
    for(int j=0;j<3;++j){
        const float t=lower(horizon,std::sqrt(len2(delta))/speed);
        const float move=higher(0.f,t*rate-e.warn);
        if(e.rush>0)delta=relative+e.dir*(lower(e.rush,move)*(e.type>=15?25.f:21.f));
        else if((e.type>=20&&e.phase&&!e.action)||(prey->pilot==2&&prey->power.ticks&&(e.powerHit&(1<<seat))&&e.type<15))return normal(relative);
        else delta=relative+drift*move+e.vel*(rate*Dt*10.f*(1-std::pow(.90f,t/Dt)));
    }
    return normal(delta,normal(relative));
}
void fire(Run& r,Input input){
    if(r.event==SilenceEvent)return;
    Enemy* e=nearest(r,r.p,-1,r.act.active?19.f:100.f);
    bool manual=input.manual&&len2(input.aim)>.0001f;
    if(!e&&!manual)return;
    static constexpr V arcs[]={{2.45f,1.23f},{2.1f,1.62f},{},{},{2.3f,1.3f},{2.5f,1.47f},{},{3.2f,1.65f},{}};
    static constexpr float strength[]={23,10,43,12,24,14,19,22,22};
    static constexpr float speed[]={31,27,48,24,26,28,38,23,24};
    static constexpr float life[]={.77f,.47f,1.f,1.42f,.67f,.53f,.88f,.91f,1.35f};
    static constexpr int amount[]={1,5,1,2,1,2,3,1,1};
    int k=r.pilot;
    const bool hammer=k==4&&r.act.active;
    V aim=manual?normal(input.aim):normal(e->p-r.p);
    r.dir=aim;
    if(r.fire>0)return;
    const V lead=manual?aim:intercept(r,*e,speed[k]*missileSpeed(r),life[k]);
    if(!manual&&!hammer&&(!arcs[k].x||len2(e->p-r.p)>sq(arcs[k].x+e->r)))r.dir=aim=lead;
    auto u=r.perks;
    float rate=attackRate(r);
    V arcSize=hammer?V{3.2f,1.48f}:arcs[k];
    if(k==1&&r.talent(3))arcSize.x+=.7f;
    if(k==0&&r.talent(0))arcSize.x+=.35f;
    if((k==4||k==7)&&r.talent(0))arcSize.x+=.4f;
    if(k==5&&r.talent(3))arcSize.x+=.3f;
    // Hold the hammer until contact. Purchased volleys and special
    // weapons remain real ranged attacks, including their on-hit effects.
    if(hammer&&!manual&&len2(e->p-r.p)>sq(arcSize.x+e->r)&&
       !u[0]&&!u[1]&&!u[55]&&r.weapon!=Stormbow)return;
    emit(r,Fire,r.p,static_cast<float>(k),aim,arcSize);
    if(arcSize.x>0)swing(r,aim,arcSize,manual);
    if(r.weapon==Stormbow)lightning(r,r.p,2,14);
    int n=(hammer?0:amount[k])+r.rankValue(0)+(k==3&&r.talent(3)?1:0);
    for(int j=0;j<n;++j){
        float arc=(j-(n-1)*.5f)*(k==1?.18f:k==3?.55f:.23f);
        // An even fan used to put the target in the gap between the inner shots.
        if(!manual&&n%2==0&&j==n/2)arc=0;
        if(k==4&&!hammer)arc+=random01(r)*.2f-.1f;
        float strengthScale=u[0]&&(j<u[0]||j>=n-u[0])?.65f:1.f;
        if(wildFen(r.act)&&k==2&&j==n/2)strengthScale*=1.23f;
        if(wildFen(r.act)&&!group&&j==n/2){
            // Solo ranged heroes cannot split a crowd with a partner.
            if(k==2)strengthScale*=1.16f;
            if(k==3||k==6)strengthScale*=1.15f;
        }
        const int before=r.nShots;
        shoot(r,r.p,rot(lead,arc)*speed[k],strength[k]*strengthScale,life[k],-1,k==0&&j==n/2?4:0,manual);
        if(wildFen(r.act)&&!group&&j==n/2&&r.nShots>before&&(k==3||k==8||k==7)){
            ++r.shots[before].pierce;
        }
        if(k==6&&j==n/2&&r.nShots>before){
            auto& ice=r.shots[before];ice.pierce+=r.talent(3)?2:1;ice.r+=.06f;
        }
    }
    for(int j=0;j<r.rankValue(1);++j)shoot(r,r.p,rot(aim,.32f*(j-(r.rankValue(1)-1)*.5f))*(-speed[k]),strength[k],life[k],-1,0,manual);
    if(u[55]){
        for(int j=0;j<r.rankValue(55);++j)shoot(r,r.p,rot(side(aim),Tau*j/r.rankValue(55))*25,9,1.2f,-1,1);
    }
    r.fire+=1.f/rate;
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
void projectiles(Run& r,float dt){
    auto u=r.perks;
    for(int i=r.nShots-1;i>=0;--i){
        Shot& s=r.shots[i];
        if(group&&!s.hostile&&s.owner!=group->current)group->select(s.owner);
        float delta=s.hostile?dt:Dt;
        if(!s.hostile&&s.style!=3&&(s.style==1||u[4]||r.pilot==3||r.pilot==8)){
            if(Enemy* e=nearest(r,s.p,s.last,18)){
                float speed=std::sqrt(len2(s.vel));
                V d=normal(e->p-s.p);
                s.vel=normal(normal(s.vel)+d*(delta*(u[4]?r.rankValue(4)+(r.pilot==3?14:0):16)))*speed;
            }
        }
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
            if(s.life>0 && segment(r.p,prev,s.p)<sq(.37f+s.r)){
                if(r.dashTime>0&&u[19]){
                    if(group)s.owner=uint8_t(group->current);
                    s.hostile=false;s.vel=s.vel*-2.f;s.dmg*=r.rankValue(19);s.style=1;s.life=1.4f;
                    count(r.parries);
                    if(windingFen(r.act))parryArts(r);
                }else{
                    s.life=0;
                    hurt(r,s.dmg,s.source,1,s.vel*-1.f);
                    if(r.nShots==0)return; // resurrection clears all projectiles
                }
            }
        }else{
            for(int j=0;j<r.nEnemies;++j){
                Enemy& e=r.enemies[j];
                if(e.uid==s.last||e.hp<=0||segment(e.p,prev,s.p)>sq(s.r+e.r))continue;
                float n=s.dmg;
                n*=opening(r,e);
                if(u[37]&&e.burn>0&&e.chill>0)n*=r.rankValue(37);
                if(s.crit)count(r.criticals);
                if(r.pilot==2&&r.art(0)&&len2(e.p-r.p)>49)n*=1+.01f*r.art(0);
                const int k=r.pilot;
                const bool frozen=e.chill>0;
                if(k==2&&r.talent(0)&&len2(e.p-r.p)>36)n*=1.15f;
                if(wildFen(r.act)&&!group&&k==2&&s.last>=0&&r.signature.lock<=0){
                    protect(r,3);r.signature.lock=1.35f;
                }
                if(k==2&&r.talent(6)&&s.last>=0)n*=1.3f;
                if(e.mark>0&&((k==3&&r.talent(9))||(k==8&&r.talent(6))))n*=1.3f;
                if(k==6&&r.talent(9)&&frozen)n*=1.25f;
                signatureHit(r,e,n);
                hit(r,e,n,s.crit,true,false,(k==6||u[6])&&s.style!=3?FrostHit:PhysicalHit);
                if(s.crit){
                    if(k==2&&r.talent(9))e.mark=higher(e.mark,3.f);
                    if(k==3&&r.talent(0))e.mark=higher(e.mark,1.5f);
                    if((k==6&&frozen&&r.talent(6))||(k==8&&r.talent(0)))e.mark=higher(e.mark,2.f);
                }
                if(k==3&&r.talent(6))e.chill=higher(e.chill,1.5f);
                if((r.pilot==6||u[6])&&s.style!=3)
                    emit(r,FrostBreak,e.p,s.r,normal(s.vel));
                if(u[12]&&e.type<15&&e.hp<e.maxHp*(.01f*r.rankValue(12)))e.hp=0;
                if(r.pilot==6)e.chill=higher(e.chill,r.talent(0)?2.f:1.25f);
                if(u[5]||r.pilot==4)ignite(r,e,r.pilot==4&&u[5]?6.f:3.f);
                if(r.weapon==Emberbrand)ignite(r,e,higher(e.burn,4.f));
                if(u[6])e.chill=higher(e.chill,.1f*r.rankValue(6));
                if(s.crit&&u[7])lightning(r,e.p,r.rankValue(7),21,e.uid);
                if(s.crit&&u[9]){
                    if(e.type<15)e.vel=normal(s.vel)*9.f;
                    e.mark=higher(e.mark,.1f*r.rankValue(9));
                }
                fuse(r,e);
                if(u[14]&&toss(r,100)<r.rankValue(14))pulse(r,e.p,2.4f,13);
                if(s.style==3)pulse(r,e.p,3,55);
                s.last=e.uid;
                if(s.pierce--<=0)s.life=0;
                else if(u[3]){
                    if(Enemy* next=nearest(r,e.p,e.uid,16))s.vel=normal(next->p-e.p)*std::sqrt(len2(s.vel));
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
    decay(r.invuln);decay(r.flash);decay(r.frenzy);
    decay(r.modLock);decay(r.dashCD);decay(r.slow);decay(r.pulse);decay(r.ward);decay(r.grace);
    V move=clip(input.move,1.f);
    decay(r.blessed);
    if(r.resonance.lock)--r.resonance.lock;
    advanceArts(r);
    if(decay(r.attune)==0&&!r.vault.room&&!guardianFloor(r)&&!r.act.active&&nearSite(r)){
        r.attune=12;
        if(r.biome==0)heal(r,4);
        if(r.biome==1)protect(r,8);
        if(r.biome==2)decay(r.power.cooldown,2);
        if(r.biome==3)pulse(r,r.p,6,48,true);
        if(r.biome==4)r.frenzy=3;
        emit(r,Pulse,r.p,3);
    }
    decay(r.power.cooldown);
    if(!r.tick&&r.resonance.has(SlowPulse)&&r.hp<r.maxHp)heal(r,r.maxHp*.008f);
    if(input.cast)beginPower(r,input);
    technique(r,input);
    advancePower(r);
    r.dashMax=(r.pilot==3?1.12f:1.55f)*(1-.01f*r.rankValue(20))*(r.meta[3]?.92f:1.f)*(r.event==3?.5f:1.f);
    if(r.route.sigils&32)r.dashMax*=.68f;
    if(r.armour==Wings)r.dashMax*=.8f;
    if(r.pending==1)r.dashMax*=1.20f;
    if(r.pending==6)r.dashMax*=1.28f;
    if(input.dash&&r.dashCD==0&&r.dashTime==0){
        r.dashCD=r.dashMax;
        if(r.charm==1)heal(r,3);
        if(r.spec==2){
            if(r.pilot==0||r.pilot==2)spread(r,r.p,8,34,r.pilot==0?42.f:32.f);
            if(r.pilot==7)markRing(r,r.p,5,4);
        }
        if(r.pilot==6&&r.spec==1)pulse(r,r.p,5,24,true);
        if(legendary(r.gear,3))r.dashCD*=.75f;
        if(setCount(r.gear,2)>=4)protect(r,5);
        if(legendary(r.gear,2))protect(r,3);
        r.dashDir=normal(move,normal(input.aim,r.dir));
        if(!r.act.active&&len2(r.p)>sq(17.f)&&dot(r.p,r.dashDir)>9)r.dashDir=normal(r.p)*-1;
        dashDisciplines(r);
        dashArts(r);starfall(r,2,r.p);
        if(u[24])decay(r.power.cooldown,.1f*r.rankValue(24));
        r.dashTime=u[21]?.2f:.15f;
        r.invuln=higher(r.invuln,u[21]?.01f*r.rankValue(21):.34f);
        if(r.weapon==Comet)spread(r,r.p,3,30,32,-1,0,1);
        if(design(r.gear.cloak)==6)protect(r,3);
        if(r.pilot==5&&r.talent(4))heal(r,r.skill.active>0?4.f:2.f);
        if(r.pilot==2&&r.talent(4))protect(r,3);
        if(u[15])spread(r,r.p,r.rankValue(15),28,24);
        if(r.pending==7)for(int i=0;i<4;++i){
            V p=walkRoom(r,r.p,r.p+r.dashDir*(1.65f*i),.4f);
            shoot(r,p,{},46,4,-1,3);
        }
        if(u[17]){
            for(int i=0;i<r.nEnemies;++i){
                auto& foe=r.enemies[i];
                if(foe.hp>0&&len2(foe.p-r.p)<sq(float(r.rankValue(17)))){
                    ignite(r,foe,4);fuse(r,foe);
                }
            }
            emit(r,Pulse,r.p,float(r.rankValue(17)));
        }
        if(u[22])protect(r,float(r.rankValue(22)));
        if(u[23]||r.pilot==0)r.frenzy=higher(r.frenzy,u[23]?.1f*r.rankValue(23):1.f);
        if(r.pilot==0)r.fire=0;
        if(u[57])lightning(r,r.p,r.rankValue(57),50);
        emit(r,Dash,r.p,0,walkRoom(r,r.p,r.p+r.dashDir*(42*r.dashTime),.4f));
    }
    if(r.dashTime>0){
        r.p=walkRoom(r,r.p,r.p+r.dashDir*(42*lower(Dt,r.dashTime)),.4f);
        if(u[16]){
            for(int i=0;i<r.nEnemies;++i){
                Enemy& e=r.enemies[i];
                if(len2(e.p-r.p)<sq(e.r+.8f))hit(r,e,float(r.rankValue(16)));
            }
        }
        if(decay(r.dashTime)==0){
            if(u[18])pulse(r,r.p,float(r.rankValue(18)),12,true);
            if(r.pilot==4&&wideFen(r.act)&&r.line.ember>0){
                r.line.ember=0;
                emit(r,PowerWave,r.p,5);
                wardCircle(r,0,4);
            }
            if(r.pilot==5&&r.art(7)){
                blaze(r,r.p,4,float(r.art(7)));
                markRing(r,r.p,4,2);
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
                s.hostile=false;s.vel=s.vel*-2;s.dmg*=3;s.style=1;s.life=1.4f;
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
            Enemy* biggest=&r.enemies[0];
            for(int i=1;i<r.nEnemies;++i)if(r.enemies[i].maxHp>biggest->maxHp)biggest=&r.enemies[i];
            pulse(r,biggest->p,3,float(r.rankValue(59)));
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
static void removeFallen(Run& r,int i){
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
        if(!e.secondary)relicKill(r,e);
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
            chillRing(r,p,3);
        }
        if(r.pilot==7){
            // Resolve before the new mark. A relay halves the original wound
            // load, so an unassisted chain dies out after at most two hops.
            const int carried=wideFen(r.act)&&r.art(4)&&e.mark>0?woundCount(r,e.uid)/2:0;
            if(carried||r.art(1)){
                if(auto* next=nearest(r,p,e.uid,10)){
                    if(carried)addWounds(r,next->uid,carried);
                    emit(r,Chain,p,1,next->p);
                    if(r.art(1)){next->mark=higher(next->mark,float(r.art(1)));fuse(r,*next);}
                }
            }
        }
        if(r.pilot==5&&r.skill.active>0)heal(r,3);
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
        if(markedFoe(r,e))zone(r,Blast,p,3.1f,1.35f,type);
        if(e.elite==0)zone(r,Blast,p,2.7f,.95f,type);
        if(e.elite==7)for(int j=0;j<4;++j)spawn(r,1,p+randomPos(r,1.2f));
        if(u[35]&&e.burn>0)pulse(r,p,2.3f,float(r.rankValue(35)),false,false,Detonate);
        if(u[36]&&e.chill>0)spread(r,p,r.rankValue(36),26,12);
        if(u[40]&&r.kills%8==0)spread(r,p,r.rankValue(40),22,26,-1,0,1);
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
    zone(r,Beam,p,radius,delay,src,p+d*42);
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
                const V centre=land(r.act).sites[4].p;
                if(wildFen(r.act))wakeGuard(r,e);
                for(int j:{-1,1}){
                    const V d=angle(.29f*j);
                    zone(r,Beam,centre-d*15,.88f,1.85f,20,centre+d*15);
                }
                zone(r,Blast,e.p,4.8f,2.32f,20);
                emit(r,Alarm,e.p,e.r);
            }
            continue;
        }
        if(e.type>=20&&e.uid>0&&e.uid==r.ritual.uid){
            ritual(r,e);
            if(r.ritual.phase==1||decay(r.ritual.stun)>0){e.vel={};decay(e.flash);continue;}
        }
        decay(e.flash);
        if(e.burn>0){
            const int victim=group?group->current:0;
            if(group)group->select(group->igniter[i]);
            hit(r,e,Dt*burnRate(r,e.mark>0),false,false,false,FlameHit);
            if(group)group->select(victim);
            decay(e.burn);
        }
        if(e.reactionTime)--e.reactionTime;
        decay(e.mark);decay(e.chill);
        if(e.hp<=0)continue;
        float delta=dt*(e.chill>0?(e.type<15?.34f:.68f):1.f);
        // A withdrawn encounter cannot target the other bank. Return to the
        // clearing without erasing wounds or granting a second entrance.
        if(r.act.active&&r.act.origins[i]){
            const int front=r.act.origins[i];
            const auto home=frontArena(r.act,front);
            const bool gallery=galleryFight(r.act,front);
            if(!nearMarch(r,home.p,home.radius+(gallery?6.f:15.f))){
                e.p=walkRoom(r,before,before+clip(home.p-before,delta*3.f),.35f);
                e.dir=normal(home.p-e.p,e.dir);e.vel={};e.warn=e.rush=0;
                e.clock=higher(e.clock,.55f);continue;
            }
            if(gallery&&len2(r.p-before)>sq(13.f)){
                // Follow the bend before resuming attacks. Never shoot from
                // the opposite chamber or chase a player beyond the approach.
                const V target=dot(r.p-home.p,before-home.p)<0&&len2(before-home.p)>sq(4.f)?home.p:r.p;
                const V next=home.p+clip(before+clip(target-before,delta*3.3f)-home.p,home.radius-1);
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
                const V guide=direct?r.p:marchWaypoint(r.act,e.p,site);
                e.dir=normal(guide-e.p,normal(r.p-e.p));e.vel={};
            }
            e.p=walkRoom(r,before,before+e.dir*(delta*3.1f),.35f);
            e.warn=e.rush=0;e.clock=higher(e.clock,.5f);
            continue;
        }
        if(type>=15&&e.phase==0&&e.hp<e.maxHp*.5f){
            ++e.phase;e.clock=r.act.active?1.32f:.55f;
            if(type>=20){
                e.action=0;e.clock=1.7f;e.warn=e.rush=0;e.vel={};
                r.vault.awakened=1;r.vault.fury=1.85f;
                e.r=2.28f;
                if(wildFen(r.act)&&type==20){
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
            zone(r,Blast,e.p,5,r.act.active?1.54f:1.16f,type);
        }
        if(e.hp<=0)continue;
        if(r.rules.challenge>=2&&type>=15&&int(last/5)!=int(e.age/5)){
            beam(r,e.p,normal(r.p-e.p),.66f,1.35f,type);
            if(r.rules.challenge==3)spread(r,e.p,8,6,7,type,e.age);
        }
        if(r.rules.challenge==3&&e.elite>=0&&type<15&&int(last/6)!=int(e.age/6))
            zone(r,Blast,e.p,3.f,1.32f,type);
        if((r.route.tier>=2||r.route.event==5)&&markedFoe(r,e)&&int(last*.25f)!=int(e.age*.25f))
            spread(r,e.p,6,6,7,type,e.age*.7f);
        if(hunting&&e.elite>=0&&encounterTarget(r.act)&&(e.uid&0xffffff)==encounterTarget(r.act)){
            const float cycle=e.hp>e.maxHp*.5f?4.6f:3.6f;
            if(int((last+cycle-.45f)/cycle)!=int((e.age+cycle-.45f)/cycle)){
                const V reach=normal(r.p-e.p);
                emit(r,Alarm,e.p,e.r);
                for(int side:{-1,1})
                    zone(r,Beam,e.p,.78f,1.15f,type,e.p+rot(reach,.32f*side)*12);
                if(e.hp<e.maxHp*.5f)zone(r,Blast,r.p,2.45f,1.93f,type);
            }
        }
        if(hunting&&e.elite>=0)fenBadge(r,e,last);
        else if(e.elite>=0&&int(last*.31f)!=int(e.age*.31f)){
            switch(e.elite){
                case 1:if(type<15)e.hp=lower(e.maxHp,e.hp+.10f*e.maxHp);else spawn(r,5,e.p+randomPos(r,2.f));break;
                case 2:beam(r,e.p,normal(r.p-e.p),.56f,1.1f,type);break;
                case 4:salvo(r,e,3,9);break;
                case 5:zone(r,Mine,r.p,2.8f,1.45f,type);break;
                case 6:zone(r,Vortex,e.p,9,2.8f,type);break;
            }
        }
        float d2=len2(r.p-e.p);
        V d=normal(r.p-e.p);
        const bool specialist=e.breed>=1&&e.breed<=8;
        const bool winding=e.warn>0;
        if(type>=20&&e.phase&&e.action==0){
            e.dir=d;
            if(decay(e.clock,r.act.active?.5f*(dt+delta):delta)==0){count(e.action);ruler(r,e);}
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
            e.p=e.p+e.dir*(delta*(type>=15?25.f:21.f));
            decay(e.rush,delta);
        }else{
            e.dir=d;
            if(type==12)e.dir=normal(r.p+r.velocity*.42f-e.p);
            V drift=enemyDrift(e,d,d2,e.dir,r.act.active);
            const bool lockShot=windingFen(r.act)&&rankArcher(e)&&(type||!(e.action%2));
            const bool archer=lockShot||(hunting&&(type==2||type==9||(type==6&&e.phase)));
            const bool occluded=archer&&crossesWall(r.act,e.p,r.p,.22f);
            if(lockShot&&d2>sq(13))drift=d*2.65f;
            if(occluded)drift=d*2.f+side(d)*(e.uid%2?2.65f:-2.65f);
            if(r.act.active&&type==0&&d2<sq(2.4f)){
                e.clock=lower(e.clock,.5f);
                drift=d*(e.clock<.22f?4.2f:1.65f);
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
                if(type>=15)ruler(r,e);
                else if(type==11&&r.act.active&&r.act.origins[i]==2)wardenHex(r,e);
                else switch(type){
                    case 0:
                        if(r.act.active&&e.phase&&e.r>.75f){
                            zone(r,Blast,e.p,2.25f,1.27f,20);e.clock=3.6f;
                        }else if(r.act.active&&d2<sq(e.r+1.12f)){
                            hurt(r,12,type,0,e.p-r.p);e.vel=d*-9.f;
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
                    case 10:zone(r,Mine,e.p,3,2.5f,type);break;
                    case 11:zone(r,Blast,r.p,2.7f,1.08f,type);e.clock=3.35f;break;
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
        if(e.hp>0&&e.age>.28f&&len2(e.p-r.p)<sq(e.r+.34f)&&melee){
            const bool shove=r.act.active&&type==12&&e.rush>0&&e.warn<=0&&r.invuln<=0;
            const float incoming=r.incoming;
            hurt(r,type>=15?20.f:e.rush>0?16.f:12.f,type,0,e.p-r.p);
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
                hurt(r,royal?13.f:9.f,z.source,5,z.a-r.p);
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
                if(!group||seat==0){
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
                    hurt(r,power,z.source,z.kind==Beam?3:z.kind==Mine?4:2,z.a-r.p);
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
                {BlackIce,Thornward},{Firefly,Thornward},{RedWake,Firefly},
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
            if(i==TwinSouls&&r.pilot!=8&&!r.resonance.has(LastRites)&&design(r.gear.pieces[0])!=3)continue;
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
        if(r.route.ending)return;
        r.rules.bank=0;
        if(r.xp>=r.need){
            r.xp-=r.need;
            advanceLevel(r);
            r.need=wildFen(r.act)?54.f+lower(20,r.level)*3.f:42.f+lower(20,r.level)*2.f;
            if(wideFen(r.act))r.need/=1.12f;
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
static bool readyForHand(const Run& h,const Run& scene,int id,int own,int allies){
    if(id>=NPerks+4&&!wildFen(h.act))return false;
    if(h.stack(id)>=cardCap(id)||(id==29&&h.pilot==8))return false;
    if(id==DeepReserve)return h.pending!=9;
    if(id==QuickReprieve)return true;
    if(wildFen(h.act)&&h.pending==9){
        // Keep mixed effects such as Iron Step's knockback, Cinders' chill
        // on pets and Mobile Bastion's mark. Only pure guard effects go.
        if(id==22||id==32||id==50)return false;
        if(classArt(id)){
            constexpr int shieldOnly[NPilots]={4,7,-1,10,0,0,2,8,0};
            const int a=id-NPerks;
            if(a==shieldOnly[h.pilot]||(h.pilot==1&&a==10)||(h.pilot==8&&a==11))return false;
        }
    }
    if(!h.act.active||id>=NPerks)return true;
    if(wideFen(h.act)&&!travellerCard(h,id))return false;
    if(!hasCardSource(h,id,own,allies))return false;
    if(h.pending==9&&(id==22||id==32||id==50))return false;
    if(id==50&&(scene.act.done&14)==14)return false;
    if((id==48||id==49)&&(scene.act.started&142)==142){
        for(int i=0;i<scene.nZones;++i)if(scene.zones[i].kind==Shrine&&scene.zones[i].time>0)return true;
        return false;
    }
    // The innate Chill of a trained trident already exceeds rank I.
    if(id==6&&h.pilot==6&&h.talent(0)&&!h.perks[6])return false;
    // Offer recovery to wounded adventurers or to builds which deliberately
    // exploit overhealing. These cards grant healing rather than require it.
    if((id==26||id==44||id==46||id==54)&&h.hp>=h.maxHp&&!(h.pilot==4&&h.art(0)))return false;
    return true;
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
        (uint32_t(r.pilot+1)*0x85ebca6bu)^(uint32_t(handNumber(r.act))*0xc2b2ae35u))|1u;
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
    if(r.pilot==3)return walkRoom(r,r.p,r.p+clip(d,r.talent(5)?15.f:11.f),.4f);
    return r.p;
}

void start(Run& r,const Profile& profile,uint32_t seed,int pilotIndex){
    r.~Run();
    ::new (static_cast<void*>(&r)) Run{};
    r.pilot=pilotIndex>=0&&pilotIndex<NPilots?pilotIndex:0;
    r.seed=r.rng=seed?seed:1;
    for(int i=0;i<NMeta;++i)r.meta[i]=profile.meta[i];
    static constexpr float life[]={100,130,94,84,106,115,90,98,90};
    r.talents=profile.talents[r.pilot];
    for(int n=12;n<TraitCount;++n)if(r.talent(n))r.artRank(seedArt(n))=1;
    r.hp=r.maxHp=life[r.pilot]+10.f*r.meta[0]+(r.talent(1)?12.f:0.f);
    r.shield=12.f*r.meta[1];
    r.need=r.meta[7]?78.f:91.f;
}
// The dummy receives actual attacks. No wave, loot, kills or profile events.
void spar(Run& r,V origin,V dummy,Input input){
    r.nFx=0;r.nEnemies=1;r.p=origin;r.attune=60;r.invuln=60;
    if(++r.tick==60){r.tick=0;count(r.seconds);}
    auto& e=r.enemies[0];
    e.uid=1;e.p=dummy;e.vel={};e.hp=e.maxHp=100000;e.r=.7f;
    if(e.reactionTime)--e.reactionTime;
    decay(e.flash);decay(e.mark);decay(e.chill);
    if(e.burn>0){hit(r,e,Dt*burnRate(r,e.mark>0),false,false,false,FlameHit);decay(e.burn);}
    input.hasTarget=true;input.target=dummy;
    pilot(r,input);
    projectiles(r,Dt);areas(r,Dt);
    r.p=origin;
}
Practice study(Run& r,int hero,int last,int book){
    if(hero<0||hero>=NPilots||!finalTrait(last)||last>=TraitCount||group)return {};
    const int root=last%3,tree=schoolBits(root,book)|(1<<root)|(1<<prerequisite(last))|(1<<last);
    startTrained(r,{0,uint32_t(tree),4},301,hero);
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
}
void choose(Run& r,int slot){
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
            else {r.power.cooldown=0;r.skill.cooldown=0;r.frenzy=8;}
        }else if(r.gift==Calling){
            if(r.spec||id<0||id>(wideFen(r.act)?3:1)||(!wideFen(r.act)&&slot==2))return;
            r.spec=id+1;
        }else if(r.gift==Evolution)r.path=id+1;
        else if(id==Mend)heal(r,25);
        else if(id<Aegis)r.weapon=id;
        else r.armour=id;
        r.reward=false;r.gift=Normal;
        return;
    }
    auto grant=[&](int power){
        if(r.stack(power)>=cardCap(power))return;
        if(power>=ArtEnd){
            r.rules.reserved[1]|=uint8_t(1u<<(power-ArtEnd));
            if(power==DeepReserve)protect(r,10);
            return;
        }
        if(power>=NPerks){++r.artRank(power-NPerks);return;}
        ++r.perks[power];
        if(power==47){r.maxHp+=r.rankValue(47)-rankValue(47,r.perks[47]-1);heal(r,r.maxHp);}
    };
    if(overdrive(r)){
        r.pending=r.choice[slot]+1;
        r.heat=0;
        if(r.pending==9)r.shield=0;
        if(r.premium){heal(r,18);earn(r,10);}
        int remaining=0;
        for(int i=0;i<ArtEnd;++i)remaining+=r.stack(i)<MaxRank&&!(r.pilot==8&&i==29);
        // The last two unowned abilities arrive as gifts alongside subsequent wind changes.
        if(remaining<=2)for(int i=0;i<ArtEnd;++i)if(r.stack(i)<MaxRank&&!(r.pilot==8&&i==29)){grant(i);break;}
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
bool overdrive(const Run& r){
    return r.heat>0;
}
const Text& stance(const Run& r){return Winds[r.pending];}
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
    count(p.mastery[r.pilot],r.kills);
    for(int i=0;i<NTypes;++i)count(p.slain[i],r.slain[i]);
    count(p.runs);count(p.coins,r.coins);count(p.kills,r.kills);count(p.bosses,r.bosses);count(p.casts,r.casts);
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
    if(!r.resonance.valid()||!r.survey.sound()||!r.shards.sound())return false;
    if(r.act.active){
        const Act& a=r.act;
        if(!r.route.active||r.route.choosing||r.route.tier||r.rules.challenge||r.wave>5||
           !soundDiscoveries(a)||(discovery(a)!=Discovery::None&&r.gift!=Normal)||
           a.quality[0]>2||a.offered<1||a.offered>r.level||a.seat<0||a.seat>3||a.lane<0||a.lane>2||
           (a.started&~510)||(a.done&~a.started)||((a.taken|a.loot)&~a.done)||
           (a.won()&&((a.done&14)!=14||!(a.taken&16)))||a.won()!=bool(r.route.ending))return false;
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
           ||e.spare||e.phase<0||e.phase>1||e.powerHit>1||e.reactionTime>48||e.reactionType>3||(e.reactionTime&&!e.reactionType)||e.action<0||e.action>MaxCounter)return false;
        for(float f:{e.flash,e.chill,e.burn,e.warn,e.clock,e.rush,e.mark})if(!(f>=0&&f<1000))return false;
    }
    for(int i=0;i<r.nShots;++i){
        const auto& s=r.shots[i];
        if(!finite(s.p)||!finite(s.vel)||s.source< -1||s.source>=NTypes||s.pierce<0||s.pierce>6+rankValue(2,MaxRank)+rankValue(3,MaxRank)+1||
           !(s.r>=0&&s.r<5&&s.dmg>0&&s.dmg<10000&&s.life>0&&s.life<15))return false;
    }
    for(int i=0;i<r.nZones;++i){
        const auto& z=r.zones[i];
        if(!finite(z.a)||!finite(z.b)||z.kind<0||z.kind>Vortex||z.source< -1||z.source>=NTypes||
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

