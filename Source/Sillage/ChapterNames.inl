// Generated from the bilingual workshop. The caller controls discovery.
const TCHAR* arcGuardian(int code)const{
    switch(code){
    case 0:return lang(TEXT("Lich King"),TEXT("Roi-liche"));
    case 1:return lang(TEXT("Tolling Heron"),TEXT("Échassière des glas"));
    case 2:return lang(TEXT("King of Antlers"),TEXT("Roi des ramures"));
    case 3:return lang(TEXT("Crownless King"),TEXT("Roi sans couronne"));
    case 4:return lang(TEXT("Judge of Breaches"),TEXT("Juge des brèches"));
    case 5:return lang(TEXT("Lady of a Hundred Banners"),TEXT("Dame aux cent bannières"));
    case 6:return lang(TEXT("Ancient Frost Dragon"),TEXT("Dragon ancestral de givre"));
    case 7:return lang(TEXT("Hammer of the Deep"),TEXT("Marteau des profondeurs"));
    case 8:return lang(TEXT("Glasswing Serac"),TEXT("Sérac aux ailes de verre"));
    case 9:return lang(TEXT("Two-Faced Salamander"),TEXT("Salamandre biface"));
    case 10:return lang(TEXT("Brazen Organ"),TEXT("Orgue d’airain"));
    case 11:return lang(TEXT("Arbiter of the Last Reflection"),TEXT("L’Arbitre du dernier reflet"));
    default:return TEXT("");
    }
}
const TCHAR* arcCreature(int code)const{
    switch(code){
    case 0:return lang(TEXT("Peat Stag"),TEXT("Cerf de tourbe"));
    case 1:return lang(TEXT("Isle Watcher"),TEXT("Guetteur des îlots"));
    case 2:return lang(TEXT("Key Bearer"),TEXT("Porte-clefs"));
    case 3:return lang(TEXT("Mill Falconer"),TEXT("Fauconnier de la meule"));
    case 4:return lang(TEXT("Belfry Sapper"),TEXT("Sapeur du beffroi"));
    case 5:return lang(TEXT("Widow of the Stelae"),TEXT("Veuve des stèles"));
    case 6:return lang(TEXT("Snow Wolf"),TEXT("Loup des neiges"));
    case 7:return lang(TEXT("Faceless Foreman"),TEXT("Contremaître sans visage"));
    case 8:return lang(TEXT("Prism Bellringer"),TEXT("Sonneresse prismatique"));
    case 9:return lang(TEXT("Ember Spitter"),TEXT("Crache-braise"));
    case 10:return lang(TEXT("Anvil Centurion"),TEXT("Centurion d’enclume"));
    case 11:return lang(TEXT("Shadowless Remnant"),TEXT("Vestige sans ombre"));
    default:return TEXT("");
    }
}
const TCHAR* arcLieutenant(int code)const{
    switch(code){
    case 0:return lang(TEXT("Cedar Pilgrim"),TEXT("Le Pèlerin des cèdres"));
    case 1:return lang(TEXT("Ford Weaver"),TEXT("La Tisseuse des gués"));
    case 2:return lang(TEXT("Grave Marshal"),TEXT("Le Prévôt des tombes"));
    case 3:return lang(TEXT("Sheaf Hart"),TEXT("Le Cerf des gerbes"));
    case 4:return lang(TEXT("Vaultbreaker"),TEXT("Le Brise-voûte"));
    case 5:return lang(TEXT("Weigher of the Dead"),TEXT("Le Peseur des morts"));
    case 6:return lang(TEXT("The Ice Fisher"),TEXT("Le Grand Pêcheur"));
    case 7:return lang(TEXT("Fuse Master"),TEXT("Le Maître des mèches"));
    case 8:return lang(TEXT("Shard Husk"),TEXT("La Mue coupante"));
    case 9:return lang(TEXT("Fault Warden"),TEXT("Le Veilleur des failles"));
    case 10:return lang(TEXT("The Standard Bearer"),TEXT("La Porte-enseigne"));
    case 11:return lang(TEXT("The Glassmaker"),TEXT("Le Miroitier"));
    default:return TEXT("");
    }
}
const TCHAR* arcRegion(int code)const{
    switch(code){
    case 0:return lang(TEXT("Cedar Grove"),TEXT("Cédraie"));
    case 1:return lang(TEXT("Fords"),TEXT("Gués"));
    case 2:return lang(TEXT("Hamlets"),TEXT("Hameaux"));
    case 3:return lang(TEXT("Autumn Lands"),TEXT("Terres d’automne"));
    case 4:return lang(TEXT("Besieged Capital"),TEXT("Capitale assiégée"));
    case 5:return lang(TEXT("Royal Necropolis"),TEXT("Nécropole royale"));
    case 6:return lang(TEXT("Blizzard Valley"),TEXT("Vallée du blizzard"));
    case 7:return lang(TEXT("Dwarven Realms"),TEXT("Royaumes nains"));
    case 8:return lang(TEXT("Amethyst Caverns"),TEXT("Cavernes d’améthyste"));
    case 9:return lang(TEXT("Cataclysm Wastes"),TEXT("Terres du cataclysme"));
    case 10:return lang(TEXT("Infernal Citadel"),TEXT("Citadelle infernale"));
    case 11:return lang(TEXT("The Void Rift"),TEXT("Fracture du néant"));
    default:return TEXT("");
    }
}
const TCHAR* arcVault(int code)const{
    switch(code){
    case 0:return lang(TEXT("Root Vault"),TEXT("Caveau des racines"));
    case 1:return lang(TEXT("Drowned Lock"),TEXT("Écluse noyée"));
    case 2:return lang(TEXT("Marshal’s Undercroft"),TEXT("Souterrain du prévôt"));
    case 3:return lang(TEXT("Harvest Silo"),TEXT("Silo des moissons"));
    case 4:return lang(TEXT("Portcullis Magazine"),TEXT("Poudrière sous la herse"));
    case 5:return lang(TEXT("Bridal Crypt"),TEXT("Crypte des épouses"));
    case 6:return lang(TEXT("Lake Crevasse"),TEXT("Fissure du lac"));
    case 7:return lang(TEXT("Counterweight Shaft"),TEXT("Puits des contrepoids"));
    case 8:return lang(TEXT("Prism Choir"),TEXT("Chœur des prismes"));
    case 9:return lang(TEXT("Basalt Siphon"),TEXT("Siphon de basalte"));
    case 10:return lang(TEXT("Winch Dungeon"),TEXT("Cachot des treuils"));
    case 11:return lang(TEXT("Inverted Chapel"),TEXT("Chapelle inversée"));
    default:return TEXT("");
    }
}
const TCHAR* arcAvoid(int code)const{
    switch(code){
    case 0:return lang(TEXT("Roots rise in sequence. Step out of the row."),TEXT("Les racines percent à la suite. Sortez de la rangée."));
    case 1:return lang(TEXT("Leave the cloudy patch before it starts to churn."),TEXT("Quittez l’eau qui se trouble avant le premier remous."));
    case 2:return lang(TEXT("Cross the split, then go around the raised slab."),TEXT("Franchissez la fente puis contournez la dalle levée."));
    case 3:return lang(TEXT("Three blades fan out. Slip between two edges."),TEXT("Trois lames s’ouvrent. Passez entre deux tranchants."));
    case 4:return lang(TEXT("Step off the furrow. Avoid the charge behind you."),TEXT("Sortez du sillon sans reculer vers la charge."));
    case 5:return lang(TEXT("One grave per cluster. Move away from the stelae."),TEXT("Une tombe par groupe. Écartez-vous des stèles."));
    case 6:return lang(TEXT("Leave the row of spikes before the ice breaks."),TEXT("Sortez de la file de pieux avant la rupture de la glace."));
    case 7:return lang(TEXT("Stay between the chains, then leave the middle."),TEXT("Restez entre les chaînes puis quittez le milieu."));
    case 8:return lang(TEXT("Find the gap in the ring of prisms."),TEXT("Cherchez la brèche dans le cercle des prismes."));
    case 9:return lang(TEXT("Leave all three vents behind you."),TEXT("Laissez les trois bouches derrière vous."));
    case 10:return lang(TEXT("Slip behind the first jaw as it closes."),TEXT("Passez derrière la première mâchoire refermée."));
    case 11:return lang(TEXT("Cross the first reflection, then avoid the second."),TEXT("Traversez le premier reflet puis évitez le second."));
    default:return TEXT("");
    }
}
const TCHAR* arcEvent(int code)const{
    switch(code){
    case 0:return lang(TEXT("Falling Timbers"),TEXT("Chute des vieux bois"));
    case 1:return lang(TEXT("Returning Flood"),TEXT("Retour de la crue"));
    case 2:return lang(TEXT("Belfry Volley"),TEXT("Volée du clocher"));
    case 3:return lang(TEXT("Wagon Rout"),TEXT("Déroute des chariots"));
    case 4:return lang(TEXT("Belfry Breach"),TEXT("Brèche du beffroi"));
    case 5:return lang(TEXT("Second Burial"),TEXT("Seconde inhumation"));
    case 6:return lang(TEXT("Storm Eye"),TEXT("Œil de la tourmente"));
    case 7:return lang(TEXT("The Floodgates"),TEXT("Levée des vannes"));
    case 8:return lang(TEXT("Resounding Vaults"),TEXT("Résonance des voûtes"));
    case 9:return lang(TEXT("Broken Flow"),TEXT("Rupture de la coulée"));
    case 10:return lang(TEXT("Legion Ram"),TEXT("Bélier des légions"));
    case 11:return lang(TEXT("Phase Shift"),TEXT("Déphasage"));
    default:return TEXT("");
    }
}
const TCHAR* arcCache(int code)const{
    switch(code){
    case 0:return lang(TEXT("Amber Seed"),TEXT("Graine d’ambre"));
    case 1:return lang(TEXT("Nacre Egg"),TEXT("Œuf de nacre"));
    case 2:return lang(TEXT("Well Key"),TEXT("Clef du puits"));
    case 3:return lang(TEXT("Golden Sheaf"),TEXT("Gerbe d’or"));
    case 4:return lang(TEXT("Postern Seal"),TEXT("Sceau de la poterne"));
    case 5:return lang(TEXT("Marble Tear"),TEXT("Larme de marbre"));
    case 6:return lang(TEXT("Frost Needle"),TEXT("Aiguille de gel"));
    case 7:return lang(TEXT("Foundry Medal"),TEXT("Médaille du fondeur"));
    case 8:return lang(TEXT("Captive Light"),TEXT("Lumière captive"));
    case 9:return lang(TEXT("Slag Bloom"),TEXT("Fleur de scorie"));
    case 10:return lang(TEXT("Free Link"),TEXT("Maillon libre"));
    case 11:return lang(TEXT("Sealed Moment"),TEXT("Instant scellé"));
    default:return TEXT("");
    }
}
const TCHAR* arcRing(int code)const{
    switch(code){
    case 0:return lang(TEXT("The Broken Crown"),TEXT("La Couronne brisée"));
    case 1:return lang(TEXT("Crown of the Fords"),TEXT("La Couronne des gués"));
    case 2:return lang(TEXT("Funeral Crown"),TEXT("La Couronne funèbre"));
    case 3:return lang(TEXT("Harvest Crown"),TEXT("La Couronne des gerbes"));
    case 4:return lang(TEXT("Besieged Crown"),TEXT("La Couronne assiégée"));
    case 5:return lang(TEXT("Crown of Stone"),TEXT("La Couronne de pierre"));
    case 6:return lang(TEXT("Crown of Wind"),TEXT("La Couronne du vent"));
    case 7:return lang(TEXT("Forged Crown"),TEXT("La Couronne forgée"));
    case 8:return lang(TEXT("Crystal Crown"),TEXT("La Couronne de cristal"));
    case 9:return lang(TEXT("Split Crown"),TEXT("La Couronne fendue"));
    case 10:return lang(TEXT("Shackled Crown"),TEXT("La Couronne enchaînée"));
    case 11:return lang(TEXT("The Missing Crown"),TEXT("La Couronne absente"));
    default:return TEXT("");
    }
}
const TCHAR* arcOmen(int code)const{
    switch(code){
    case 0:return lang(TEXT("Two flanks rise. Leave the middle when they fall."),TEXT("Deux flancs se lèvent. Quittez le centre après leur chute."));
    case 1:return lang(TEXT("The beak cuts a hook. Step out on the open side."),TEXT("Le bec creuse un crochet. Sortez par le côté ouvert."));
    case 2:return lang(TEXT("A groove in the moss. Move off its path."),TEXT("Un sillon dans la mousse. Écartez-vous de son axe."));
    case 3:return lang(TEXT("A blade splits the ground. Sidestep before it returns."),TEXT("Une lame fend le sol. Passez de côté avant le retour."));
    case 4:return lang(TEXT("The stone yields underfoot. Move away from the judge."),TEXT("La pierre cède sous vos pas. Éloignez-vous du juge."));
    case 5:return lang(TEXT("The poles turn. Find a gap between two banners."),TEXT("Les hampes tournent. Cherchez un jour entre deux pans."));
    case 6:return lang(TEXT("One breath, then two wings. Leave the arc."),TEXT("Un souffle droit, puis deux ailes. Sortez de leur angle."));
    case 7:return lang(TEXT("The slabs rise in sequence. Step out of line."),TEXT("Les dalles se lèvent à la suite. Sortez de la rangée."));
    case 8:return lang(TEXT("Three shards fan out. Stay between two shards."),TEXT("Trois éclats en éventail. Restez entre deux éclats."));
    case 9:return lang(TEXT("Two banks split open. Cross after the first wave."),TEXT("Deux berges s’ouvrent. Traversez après la première vague."));
    case 10:return lang(TEXT("Two jaws close. Slip behind the first."),TEXT("Deux mâchoires se ferment. Passez derrière la première."));
    case 11:return lang(TEXT("One cut brings another from the opposite side."),TEXT("Une entaille en appelle une autre dans le sens opposé."));
    default:return TEXT("");
    }
}
