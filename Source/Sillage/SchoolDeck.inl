// The simulation and both translations share the exact catalyst, magnitude and effect.
// A lesson may apply statuses, but never calls an attack or triggers its own catalyst.
int lesson(int hero,int event,int depth){
    static constexpr int identity[9][7]={
        {0,2,4,16,17,7,5},{2,3,0,7,19,14,16},{2,9,11,17,14,12,13},
        {10,1,3,20,13,16,19},{1,5,6,12,16,18,7},{11,6,1,18,5,13,16},
        {3,10,8,19,13,14,20},{2,7,9,14,17,19,18},{0,10,2,15,7,17,20}};
    // Rotate the root and the two forks separately so finishers stay deep.
    const int pos=depth==0?0:depth==1?1:depth==4?2:depth<4?depth+1:depth;
    static constexpr int shifts[]={0,2,1,0,2,1};
    int id=identity[hero][pos<3?(pos+shifts[event])%3:3+(pos-3+event)%4];
    if(id==15&&event==0)id=8; // no legion from a critical-hit loop
    return id;
}
const Text& lessonText(int id,bool english){
    static constexpr Text en[]={
        {"Cuirass","Gain {n} shield."},
        {"Ash","Burn within {n} m for 3s."},
        {"Hunt","Mark within {n} m for 3s."},
        {"Tide","Chill within {n} m for 2s."},
        {"Toll","Recover {n} × 0.25s of power cooldown."},
        {"Scales","If shielded, burn within {n} m. Otherwise gain {n} shield."},
        {"Mercy","Below half health, heal {n} HP. Otherwise mark within {n} m."},
        {"Grasp","Pull lesser enemies within {n} m and mark them for 2s."},
        {"Snowdrift","Chill within {n} m. Gain {n} shield below half health."},
        {"Fleet foot","Recover {n} × 0.12s of dodge cooldown."},
        {"Crosswind","Recover {n} × 0.25s of Shift cooldown."},
        {"Hunger","Gain {n} × 0.2s of haste."},
        {"Kindling","Mark burning enemies within {n} m for 4s."},
        {"Fracture","Ignite chilled targets within {n} m for 4s."},
        {"Sentence","Chill marked enemies within {n} m for 3s."},
        {"Reveille","Call a skeleton for 4s. Your summons attack {n} × 0.1s sooner."},
        {"Watchfire","Gain {n} shield and ignite within {n} m."},
        {"Pursuit","Mark within {n} m and recover 0.5s of dodge."},
        {"Last stand","Below half health, gain {n} shield and 1s of haste."},
        {"Icebound","Chill and mark within {n} m for 2s."},
        {"Hourglass","Recover {n} × 0.15s on both Shift and power."},
    };
    static constexpr Text fr[]={
        {"Cuirasse","Gagnez {n} de bouclier."},
        {"Cendre","Embrasez sur {n} m pendant 3 s."},
        {"Traque","Marquez sur {n} m pendant 3 s."},
        {"Marée","Givrez sur {n} m pendant 2 s."},
        {"Glas","Réduisez la recharge du pouvoir de {n} × 0,25 s."},
        {"Écailles","Sous bouclier, embrasez sur {n} m. Sinon, gagnez {n} de bouclier."},
        {"Grâce","Sous la moitié des PV, récupérez {n} PV. Sinon, marquez sur {n} m."},
        {"Étreinte","Attirez les ennemis ordinaires sur {n} m et marquez-les 2 s."},
        {"Congère","Givrez sur {n} m. Sous la moitié des PV, gagnez {n} de bouclier."},
        {"Pied vif","Réduisez la recharge de l’esquive de {n} × 0,12 s."},
        {"Traverse","Réduisez la recharge de Maj de {n} × 0,25 s."},
        {"Faim","Gagnez {n} × 0,2 s de hâte."},
        {"Amadou","Marquez 4 s les cibles en feu sur {n} m."},
        {"Fracture","Enflammez 4 s les cibles givrées sur {n} m."},
        {"Sentence","Givrez 3 s les cibles marquées sur {n} m."},
        {"Réveil","Levez un squelette pour 4 s. Vos invocations attaquent {n} × 0,1 s plus tôt."},
        {"Feu de garde","Gagnez {n} de bouclier et embrasez sur {n} m."},
        {"Poursuite","Marquez sur {n} m et récupérez 0,5 s d’esquive."},
        {"Baroud","Sous la moitié des PV, gagnez {n} de bouclier et 1 s de hâte."},
        {"Banquise","Givrez et marquez sur {n} m pendant 2 s."},
        {"Sablier","Récupérez {n} × 0,15 s sur Maj et le pouvoir."},
    };
    return (english?en:fr)[id];
}
