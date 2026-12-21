// The echo of a landmark is passable. Keep the solid silhouettes small,
// the interaction radius exact and gameplay cues on every quality level.
{
    const auto& wetland=r.act;
    const auto atFeet=pt(r.p);
    // Keep the creature visible if the party drags it into another fight.
    // The coffer faces -X in the source mesh. Both jaws rotate around
    // the back hinge in world space, in sync with the actual rush warning.
    if(mimicAwake(wetland))for(int j=0;j<r.nEnemies;++j){
        const auto& foe=r.enemies[j];
        if(foe.type!=12||(foe.uid&0xffffff)!=encounterTarget(wetland))continue;
        const float gape=foe.warn>0?1.f-FMath::Clamp(foe.warn/.72f,0.f,1.f):
            foe.rush>0?.91f:.24f+.13f*FMath::Sin(foe.age*7);
        const float heading=deg(foe.dir);
        const auto lowerJaw=spin(heading+180);
        const FRotator lid(-42*gape,heading+180,0);
        const auto seat=pt(foe.p,.12f+.046f*FMath::Abs(FMath::Sin(foe.age*9)));
        const auto hinge=seat+lowerJaw.RotateVector(FVector(.44,0,.32));
        const auto cap=hinge+lid.RotateVector(FVector(-.44,0,.02));
        const auto hot=ink(0xff4932,1.85f);
        const auto tint=foe.chill>0?ice:silk;
        const auto glow=foe.flash>0?gold*.45f:foe.burn>0?hot*.32f:black;
        TGuardValue<bool> contour(outliningFoe,foe.mark>0&&foe.hp>0);
        Show(Coffer,seat,FVector(1.16,1.14,.36),tint,glow,lowerJaw);
        Show(Coffer,cap,FVector(1.16,1.14,.74),tint,glow,lid);
        Show(Bolt,seat+lowerJaw.RotateVector(FVector(-.24,0,.29)),FVector(.43,.67,.12),ink(0x761335),black,lowerJaw);
        for(int k=-2;k<=2;++k){
            Show(Bolt,cap+lid.RotateVector(FVector(-.49,k*.25,-.068)),FVector(.089,.078,.19),ink(0xffe2ae),black,lid);
            Show(Bolt,seat+lowerJaw.RotateVector(FVector(-.49,k*.25,.34)),FVector(.071,.063,.14),ink(0xffe2ae),black,lowerJaw);
        }
        for(int sign:{-1,1}){
            const auto eye=cap+lid.RotateVector(FVector(-.52,sign*.32,.38));
            Show(Bolt,eye,FVector(.068,.153,.067),hot,hot*.36f,lid);
            Show(Glimmer,eye,.55,hot*.56f);
        }
        break;
    }
    for(int slot=0;slot<encounterCount(wetland);++slot){
        const auto& card=invitation(wetland,slot);
        const int kind=card.kind,step=encounterStage(wetland,slot);
        if((wetland.beat[0]&encounterFlag(slot))||step==7)continue;
        if((wetland.started&16)&&step!=6)continue;
        const float phase=time*2.4f+slot*.61f;
        const float breath=FMath::Sin(phase);
        const auto base=pt(card.centre,.075f);
        const auto focus=pt(encounterGoal(wetland,slot),.082f);
        const bool chase=quarryReleased(kind,step);
        if(chase){
            for(int j=0;j<r.nEnemies;++j){
                const auto& foe=r.enemies[j];
                if(foe.hp<=0||(foe.uid&0xffffff)!=encounterTarget(wetland))continue;
                const auto mark=pt(foe.p,3.f+.13f*breath);
                if((mark-atFeet).SizeSquared()<24.*24.){
                    Show(Diadem,mark,.71,silk,gold*.31f,spin(36*time));
                    Show(Glimmer,mark,1.33,gold*.29f);
                }
                break;
            }
        }
        if((base-atFeet).SizeSquared()>26.*26.)continue;
        const C accent=step==6?gold:step?ice:kind==BloodAltar?ink(0xff8c64,1.4f):
            kind==FalseNight||kind==CursedChest?ink(0xe5a2ff,1.65f):ink(0xffda86,1.5f);
        const auto lantern=base+up*(1.68+.12*breath);
        const auto turn=spin(deg(card.axis));
        if(step==6){
            Show(Glimmer,base,2.2,accent*.53f);
            Show(Reliquary,base+up*(.85+.18*breath),1.27,silk,accent*.37f,spin(time*57));
            Show(Edge,base,2.65,accent*.8f);
            continue;
        }
        switch(kind){
            case DrownedBell:
                Show(FenBell,base,.86,silk,accent*.06f,FRotator(0,138,(step?10:3)*breath));
                if(quality)Show(Arc,base+up*.02,.8+1.55*FMath::Frac(time*.57f),accent*.47f,black,spin(time*55));
                break;
            case BloodAltar:
                Show(Cairn,base-up*.32,.74,ink(0xd18a79),black,turn);
                Show(Gem,lantern,2.02,ink(0xff693e,1.72f),black,spin(time*44));
                for(int side:{-1,1})Show(Needle,pt(card.at(.02f,.83f*side),.08f),FVector(.71,.14,1),accent,black,turn);
                break;
            case WispTrail:
                Show(MarshOrchid,base,.86,silk,accent*.09f,turn);
                for(int j=0;j<3;++j)Show(SoulRibbon,focus+up*(.49+.17*breath)+radial(phase+j*2.0944f,.29f),
                    FVector(.26,.29,.65),ice,ice*.15f,spin(phase*40+120*j));
                break;
            case LastSurvivors:
                for(int sign:{-1,1}){
                    const auto camp=pt(card.at(.29f,1.34f*sign));
                    const auto face=spin(deg(card.axis)+sign*84+11*breath);
                    const auto ghost=camp+up*(.91+.063*breath*sign);
                    Show(CrestHelm,ghost,.92,silk,ice*.19f,face);
                    Show(Bolt,ghost-up*.39,FVector(.31,.29,.48),ink(0x406883),ice*.09f,face);
                    Show(SoulRibbon,camp,FVector(.68,.64,1.05),ice*.66f,black,spin(sign*37));
                    Show(Glimmer,camp+up*.52,.95,ice*.27f);
                }
                // A cached brazier would remain after the reward was collected.
                Show(MarshLantern,base,.83,silk,accent*.18f);
                Show(Glimmer,base+up*.64,1.5+.22*breath,accent*.44f);
                if(!step)Show(Edge,base,2.65,accent*.64f);
                if(step)Show(Ring,base,3,gold*.74f);
                break;
            case LostCemetery:
                for(int k:{-1,1,0}){
                    const auto grave=pt(card.at(k?2.f:6.f,k*3.f));
                    Show(FenGrave,grave-up*.21,.62,ink(0xb1b9c5),black,FRotator(-8,140+k*30,8));
                }
                Show(WardenMask,lantern,.87,silk,accent*.17f,spin(180));
                break;
            case ForbiddenRite:
                Show(Seal,base,1.44,ink(0xc671e3,1.29f),black,spin(time*12));
                for(int j=0;j<3;++j)Show(RimeSpire,base+radial(j*2.0944f,.82f),
                    FVector(.35,.33,.73),ink(0xec91ff),accent*.21f,FRotator(16.f,120*j,11));
                break;
            case ElderHeart:
                Show(MarshRoot,base,.94,silk,black,turn);
                Show(MarshRoot,pt(card.at(3,1.7f)),.64,silk,black,spin(deg(card.axis)+180));
                Show(MarshOrchid,base+up*.5,.75,ink(0xbced8f),accent*.17f,turn);
                break;
            case GreatHunt:
                for(int sign:{-1,1}){
                    const auto paw=focus+turn.RotateVector(FVector(sign*.29,sign*.25,0));
                    Show(Disc,paw,.19,accent);
                    for(int j=-1;j<=1;++j)Show(Disc,paw+turn.RotateVector(FVector(.21,.145*j,0)),.072,accent);
                }
                Show(Briar,base+up*.15,.39,silk,black,turn);
                break;
            case CursedChest:
                if(!chase){
                    Show(Coffer,base,.95,silk,accent*.11f,FRotator(0,0,mimicChest(wetland,slot)?(step*3+1)*breath:0));
                    Show(WardenMask,lantern,.84,silk,accent*.41f,spin(180+breath*11));
                }
                break;
            case SilentHome:
                Show(Brazier,base,.72,ink(0x8592a2),black,turn);
                for(int sign:{-1,1})Show(MarshLantern,pt(card.at(sign<0?2.f:5.f,sign*2.f)),.66,silk,ice*.14f,turn);
                break;
            case FalseNight:
                Show(Disc,lantern,.91,ink(0x110924));
                Show(Edge,lantern,.92,ink(0xcea4ff,2));
                Show(Arc,lantern+up*.022,1.16,accent,black,spin(time*32));
                if(step)for(int j=0;j<6;++j)
                    Show(SoulRibbon,base+radial(phase*.24f+j*1.0472f,5.83f),.7,ink(0xcb99ff),black,spin(60*j));
                break;
            case FallenChampion:
                Show(GreatBlade,base+up*1.64,1.8,silk,black,FRotator(165,55,9));
                if(!chase)Show(Diadem,lantern,.74,silk,gold*.3f,spin(time*21));
                break;
        }
        if(chase)continue;
        Show(Edge,focus,step?encounterRange(kind):2.65f,accent*(step?.83f:.46f));
        Show(Glimmer,focus+up*.13,1.88+.15*breath,accent*(step?.56f:.29f));
        if(step){
            if((focus-base).SizeSquared()>.64){
                Show(Gem,focus+up*(1.12+.19*breath),1.77,accent,black,spin(time*45));
                if(quality)for(int dot=1;dot<=3;++dot){
                    const float t=FMath::Frac(.42f*time+dot/3.f);
                    Show(Gem,base+(focus-base)*t+up*(.16+.38*FMath::Sin(t*UE_PI)),.39,accent);
                }
            }
        }else{
            Show(Reliquary,lantern+up*.87,.58,accent,black,spin(time*41));
            if(quality&&effects>.14f)for(int j=0;j<3;++j){
                const float t=FMath::Frac(.37f*time+j/3.f);
                Show(Gem,base+radial(j*2.0944f+phase*.46f,.94f)+up*(.14+1.67*t),.29,accent);
            }
        }
    }
    // Soft glints lead out of the second chamber. Only raise the amber
    // reliquary once the party has lit both braziers.
    for(int site:{6,7})if(secretHall(wetland,site)&&!(wetland.beat[0]&chamberFlag(site))){
        const auto end=pt(hiddenRoom(wetland,site),.073f);
        if((end-atFeet).SizeSquared()>25.*25.)continue;
        const auto start=pt(chamber(wetland,site,1),.073f);
        const bool open=hallStep(wetland,site)==2;
        for(int j=0;j<4;++j){
            const auto mote=start+(end-start)*(.37+.134*j);
            Show(Glimmer,mote,.74,ice*(.24f+.11f*FMath::Sin(time*2-j)));
            Show(Gem,mote+up*.19,.27,ice*.68f);
        }
        if(open&&site==7&&AvailableLand(terrainStudy(r)))continue;
        Show(Cairn,end-up*.32,.64,ink(0x889194));
        if(open){
            Show(Reliquary,end+up*(1.42+.12*FMath::Sin(time*2)),1.04,silk,gold*.34f,spin(37*time));
            Show(Edge,end,1.9,gold*.72f);
        }
    }
}
