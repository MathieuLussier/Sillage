// The simulation and both translations share the exact catalyst, magnitude and effect.
// A lesson may apply statuses, but never calls an attack or triggers its own catalyst.
// Each row names the root, one fork and its endings, then the other and its endings.
// Rows follow the triggers: weapon critical, sixth kill, Dodge, hit, Power, Technique.
// These are effects, never node keys. A saved tree keeps its branches and point spend.
namespace schoolDeck {
using namespace SchoolRule;
static constexpr Id tree[NPilots][6][7]={
    { // Knight · hold the line, or break contact
        {Plating, Grasp, ShieldPulse, Toll, FleetFoot, Recoil, Backdraft},
        {FleetFoot, Plating, ShieldPulse, Grasp, Hunger, Pendulum, Recoil},
        {Plating, FleetFoot, Grasp, ShieldPulse, Backdraft, Recoil, Hunger},
        {Plating, Grasp, ShieldPulse, Pendulum, FleetFoot, Recoil, Toll},
        {Backdraft, Plating, ShieldPulse, Grasp, Toll, Hunger, FleetFoot},
        {FleetFoot, Plating, ShieldPulse, Toll, Hunger, Grasp, Pendulum},
    },
    { // Ironbreaker · gather the pack, or scatter it
        {Hunger, Grasp, ShieldPulse, Toll, Plating, Recoil, FleetFoot},
        {Backdraft, Plating, ShieldPulse, FleetFoot, Grasp, Toll, Hunger},
        {Plating, Grasp, Toll, ShieldPulse, Hunger, Backdraft, Recoil},
        {Backdraft, FleetFoot, Grasp, Recoil, Plating, ShieldPulse, Hunger},
        {Plating, Hunger, Grasp, Backdraft, FleetFoot, ShieldPulse, Toll},
        {Hunger, Toll, Plating, Grasp, Backdraft, ShieldPulse, FleetFoot},
    },
    { // Ranger · open a gap, or keep a marked quarry
        {FleetFoot, Hunt, Scourge, Recoil, Hunger, Pursuit, Toll},
        {Hunt, Hunger, Backdraft, Scourge, FleetFoot, Recoil, Toll},
        {Hunger, Hunt, Scourge, Toll, Recoil, Pursuit, Backdraft},
        {FleetFoot, Recoil, Pursuit, Hunger, Hunt, Scourge, Backdraft},
        {Hunger, Hunt, Scourge, Backdraft, FleetFoot, Pursuit, Toll},
        {Hunt, FleetFoot, Recoil, Scourge, Hunger, Backdraft, Toll},
    },
    { // Arcanist · cluster for a chain, or open the next pair
        {Backdraft, Grasp, Static, Toll, FleetFoot, Hunger, Recoil},
        {Toll, Hunger, Static, FleetFoot, Plating, Grasp, Backdraft},
        {Hunger, Grasp, Static, Pendulum, FleetFoot, Recoil, Toll},
        {FleetFoot, Plating, Recoil, Pendulum, Grasp, Static, Hunger},
        {Backdraft, Grasp, Static, Hunger, FleetFoot, Toll, Recoil},
        {Toll, FleetFoot, Static, Hunger, Plating, Grasp, Backdraft},
    },
    { // Paladin · sustain the fire, or spend the guard
        {Plating, Ash, Stoke, Grasp, Scales, ShieldPulse, Mercy},
        {Mercy, Ash, Grasp, Stoke, Plating, ShieldPulse, Scales},
        {Plating, Scales, Stoke, Grasp, FleetFoot, Ash, ShieldPulse},
        {Mercy, Plating, ShieldPulse, Grasp, Ash, Stoke, Backdraft},
        {Plating, Ash, Stoke, Toll, Backdraft, Grasp, ShieldPulse},
        {Mercy, Scales, Stoke, ShieldPulse, Ash, Grasp, Toll},
    },
    { // Blood Berserker · take risks, or reset the exchange
        {FleetFoot, Mercy, Recoil, Toll, Hunger, Backdraft, LastStand},
        {Backdraft, Hunger, Recoil, FleetFoot, Mercy, Toll, LastStand},
        {Toll, Mercy, Grasp, Recoil, Hunger, FleetFoot, LastStand},
        {Plating, Hunger, Recoil, Backdraft, Mercy, LastStand, Toll},
        {Backdraft, FleetFoot, LastStand, Mercy, Toll, Grasp, Hunger},
        {FleetFoot, Hunger, Grasp, Toll, Mercy, LastStand, Backdraft},
    },
    { // Frost Oracle · control the crowd, or shelter behind ice
        {Backdraft, Tide, Grasp, FleetFoot, Plating, Snowdrift, ShieldPulse},
        {FleetFoot, Snowdrift, Grasp, Pendulum, Backdraft, Tide, ShieldPulse},
        {Plating, Tide, FleetFoot, Grasp, Backdraft, Snowdrift, ShieldPulse},
        {FleetFoot, Plating, Snowdrift, ShieldPulse, Tide, Grasp, Toll},
        {Backdraft, Tide, Grasp, ShieldPulse, FleetFoot, Snowdrift, Toll},
        {Toll, Snowdrift, Grasp, FleetFoot, Plating, Tide, ShieldPulse},
    },
    { // Veil Reaper · bring the marked together, or pursue them
        {Grasp, Hunt, Scourge, LastStand, FleetFoot, Pursuit, Hunger},
        {FleetFoot, Hunt, Scourge, Grasp, Hunger, Pursuit, Backdraft},
        {Grasp, FleetFoot, Pursuit, LastStand, Hunt, Hunger, Scourge},
        {FleetFoot, Grasp, Pursuit, Hunger, Hunt, Scourge, LastStand},
        {Hunger, Hunt, Scourge, Backdraft, FleetFoot, Pursuit, LastStand},
        {Hunt, Grasp, Scourge, LastStand, FleetFoot, Toll, Hunger},
    },
    { // Necromancer · maintain the line, or replace losses
        {Plating, Backdraft, Hunger, Grasp, FleetFoot, ShieldPulse, Toll},
        {Toll, Grasp, Plating, ShieldPulse, Backdraft, FleetFoot, Reveille},
        {Plating, FleetFoot, Reveille, Grasp, Toll, ShieldPulse, Hunger},
        {Backdraft, Plating, Reveille, ShieldPulse, FleetFoot, Grasp, Toll},
        {Plating, Grasp, Backdraft, ShieldPulse, Hunger, FleetFoot, Toll},
        {Toll, Plating, ShieldPulse, Grasp, Backdraft, Reveille, FleetFoot},
    },
};
}
int lesson(int hero,int event,int depth){return schoolDeck::tree[hero][event][depth];}
const Text& lessonText(int id,bool english){
    static constexpr Text en[]={
        {"Plating","Gain {n} Shield."},
        {"Ash","Apply Burn for 3 s within {n} m."},
        {"Hunt","Apply Mark for 3 s within {n} m."},
        {"Tide","Apply Chill for 2 s within {n} m."},
        {"Toll","Cut the Cooldown of {power} by {n} s."},
        {"Scales","With Shield, apply Burn for 3 s within {n} m. Otherwise, gain {n} Shield."},
        {"Mercy","Below 50% HP, recover {n} HP. Otherwise, gain Haste for 1 s."},
        {"Grasp","Pull lesser enemies within {n} m to the centre."},
        {"Snowdrift","Apply Chill for 2 s within {n} m. Below 50% HP, gain {n} Shield."},
        {"Fleet Foot","Cut your Dodge Cooldown by {n} s."},
        {"Backdraft","Cut the Cooldown of {technique} by {n} s."},
        {"Hunger","Gain Haste for {n} s."},
        {"Stoke","Extend Burn to at least 6 s within {n} m. Recover 1 HP per burning foe, up to 3 HP."},
        {"Recoil","Knock back lesser enemies within {n} m and deal 28 damage in the area."},
        {"Scourge","Deal 54 damage to each marked enemy within {n} m, including Mark."},
        {"Reveille","Raise a Skeleton for 4 s. Advance Skeleton attacks by {n} s."},
        {"Shield Pulse","Gain {n} Shield. Deal damage equal to your current Shield within 4 m."},
        {"Pursuit","Apply Mark for 3 s within {n} m. Cut your Dodge Cooldown by 0.5 s."},
        {"Last Stand","Below 50% HP, gain {n} Shield and Haste for 1 s."},
        {"Static","Chain Lightning up to {n} times for 18 damage per hit."},
        {"Pendulum","Cut the Cooldowns of {power} and {technique} by {n} s."},
    };
    static constexpr Text fr[]={
        {"Gorgerin","Gagnez {n} de Bouclier."},
        {"Cendre","Appliquez Brûlure 3 s sur {n} m."},
        {"Pistage","Appliquez Marque 3 s sur {n} m."},
        {"Marée","Appliquez Givre 2 s sur {n} m."},
        {"Glas","Réduisez la recharge de {power} de {n} s."},
        {"Écailles","Sous Bouclier, appliquez Brûlure 3 s sur {n} m. Sinon, gagnez {n} de Bouclier."},
        {"Clémence","Sous 50 % de PV, récupérez {n} PV. Sinon, gagnez Hâte 1 s."},
        {"Étreinte","Attirez au centre les ennemis mineurs à {n} m."},
        {"Congère","Appliquez Givre 2 s sur {n} m. Sous 50 % de PV, gagnez {n} de Bouclier."},
        {"Pied vif","Réduisez la recharge de l’Esquive de {n} s."},
        {"Traverse","Réduisez la recharge de {technique} de {n} s."},
        {"Faim","Gagnez Hâte pendant {n} s."},
        {"Brandon","Portez Brûlure à 6 s minimum sur {n} m. Récupérez 1 PV par cible en feu, maximum 3 PV."},
        {"Recul","Repoussez les ennemis mineurs sur {n} m et infligez 28 dégâts dans la zone."},
        {"Fléau","Infligez 54 dégâts aux ennemis marqués à {n} m, bonus de Marque inclus."},
        {"Réveil","Levez un Squelette pour 4 s. Avancez les attaques des Squelettes de {n} s."},
        {"Onde de bouclier","Gagnez {n} de Bouclier. Sur 4 m, infligez sa valeur actuelle en dégâts."},
        {"Poursuite","Appliquez Marque 3 s sur {n} m et réduisez la recharge de l’Esquive de 0,5 s."},
        {"Baroud","Sous 50 % de PV, gagnez {n} de Bouclier et Hâte 1 s."},
        {"Électricité","La Foudre frappe jusqu’à {n} fois pour 18 dégâts par impact."},
        {"Balancier","Réduisez les recharges de {power} et de {technique} de {n} s."},
    };
    static_assert(sizeof(en)/sizeof(Text)==SchoolRule::Count && sizeof(fr)==sizeof(en));

    return (english?en:fr)[id];
}
