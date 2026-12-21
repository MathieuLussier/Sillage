// Embedded in the enemy pass. The silhouette, target and hostile footprint
// remain visible at minimum quality. Extra skin detail alone is optional.
        if(wideFen(r.act)&&!e.type&&e.phase&&e.age<.88f+.29f*(e.uid%3)){
            const float wake=e.age-.29f*(e.uid%3);
            const float rise=FMath::SmoothStep(.05f,.83f,wake);
            const C burial=ink(0x86dfd0,1.55f);
            Show(Disc,p+FVector(0,0,.04),FVector(.72,.51,1),ink(0x241426));
            Show(Arc,p+FVector(0,0,.1),.63,burial,black,spin(e.uid*27+rise*167));
            if(wake>.04f){
                FMovingCast::FInput summon;summon.rise=rise;
                if(!castRig->Draw(FMovingCast::Foe,sillage::probe::Foe(e.uid),p+FVector(0,0,(rise-1)*1.56),deg(e.dir),size,ink(0xd4ebca),burial*.08f,summon))
                    Show(Foe,p+FVector(0,0,(rise-1)*1.56),size,ink(0xd4ebca),burial*.08f,
                    FRotator(57*(1-rise),deg(e.dir),0));
                if(quality)for(int bit=0;bit<3;++bit)
                    Show(Bolt,p+radial(bit*2.094f+e.uid,.46f+rise*.35f)+FVector(0,0,.14+1.7*rise*(1-rise)),
                        FVector(.12,.15,.19)*(1.1-rise),ink(0x835e45),black,spin(bit*41));
            }
            continue;
        }
        if(wideFen(r.act)&&e.type>=16&&e.type<=18&&e.age<6.5f&&e.hp<e.maxHp*(.89f-.137f*e.age)){
            const auto hue=ink(0xd3e7ff,1.46f);
            Show(Arc,pt(e.p,.15f),1.41*e.r,hue,black,spin(-81*e.age));
            for(int shell=0;shell<4;++shell){
                float az=shell*1.5708f-1.45f*e.age;
                Show(Bolt,p+radial(az,e.r*1.27f)+FVector(0,0,.88+.12*sway),
                    FVector(.102,.35,.62),hue,bias,spin(az*57.3f));
            }
        }
        if(e.ward){
            for(int plate=0;plate<3;++plate){
                const float az=e.age*2.4f+plate*2.0944f;
                const auto rib=p+radial(az,e.r+.19f)+FVector(0,0,e.r+.1*sway);
                Show(Bolt,rib,FVector(.094,.23,.47),ink(0xbdf7fc,1.37f),bias,spin(az*57.2958f));
            }
            Show(Arc,pt(e.p,.137f),e.r+.2f,ink(0x7deff6,1.5f),black,spin(e.age*127));
        }
        if(wideFen(r.act)&&e.elite>=0&&e.elite<6){
            // Six distinct overhead cutouts. No dependence on hue or bloom.
            static constexpr int glazes[]={0xff782a,0xef3352,0xb7cd63,0x95d7ff,0xffd36b,0x97ea42};
            const C enamel=ink(glazes[e.elite],1.95f);
            const auto top=p+FVector(0,0,e.r*2.35+.5+.05*sway);
            const auto disc=FVector(.10,.10,.28);
            switch(e.elite){
            case 0:for(int j=0;j<4;++j)Show(Bolt,top,disc,enamel,black,FRotator(0,0,45*j));break;
            case 1:for(int j:{-1,1})Show(Bolt,top+FVector(0,j*.155,0),disc,enamel,black,FRotator(0,0,-j*20));break;
            case 2:Show(Sedge,top-FVector(0,0,.34),.81,silk,enamel*.36f);break;
            case 3:
                Show(WardenMask,top,.75,silk,enamel*.3f,spin(180));
                if(e.warn>0&&!e.rush){
                    V port{e.p.x+e.dir.x*e.clock,e.p.y+e.dir.y*e.clock};
                    Show(Ring,pt(port,.125f),e.r*1.32,enamel);
                    Line(e.p,port,.047f,.12f,enamel);
                    Show(WardenMask,pt(port,.75f),1.3,silk,enamel*.34f,spin(deg(e.dir)));
                }
                break;
            case 4:Show(Diadem,top,.37,silk,enamel*.16f,spin(e.age*64));break;
            case 5:for(int j=0;j<3;++j)Show(Bolt,top+radial(j*2.0944f,.175f),.16,enamel);break;
            }
        }
        if(wideFen(r.act)&&e.type==6&&e.phase){
            // Tattered saffron cowl, iron face and a suspended coal which
            // rises before the slow missile leaves the lantern.
            auto& gait=pose;
            const float yaw=deg(e.dir);
            gait.advance(pt(e.p),yaw,dt,.52f,.18f,false);
            const float pull=FMath::Clamp(1-e.clock/.59f,0.f,1.f);
            if(pull>0&&!gait.warning)cueAt(sillage::bestiary::warning(e.type,e.breed),pt(e.p),14);
            gait.warning=pull>0;
            FMovingCast::FInput special;
            special.prepare=pull;
            if(gait.action>=0&&gait.action<e.action){
                gait.release=1;if(sillage::probe::active)sillage::probe::Gesture(sillage::probe::Foe(e.uid),4);
            }
            gait.action=e.action;gait.release=FMath::Max(0.f,gait.release-2.5f*dt);
            special.attack=gait.release;special.bend=bendAt(yaw,pull,gait.release);
            if(castRig->Draw(FMovingCast::Iron,sillage::probe::Foe(e.uid),pt(e.p),yaw,1,tint,bias,special)){
                if(pull>0)Show(Arc,pt(e.p,.154f),.67,red,black,spin(135*e.age));
                continue;
            }
            const float h=1.14f+.055f*sway+.15f*pull;
            const auto cowl=spin(yaw)+special.bend;
            const auto chest=p+FVector(0,0,h-.42);
            Show(Bolt,chest,FVector(.39,.41,.81),ink(0x41203c)*tint,bias,cowl);
            Show(Bolt,chest+FVector(0,0,.36),FVector(.39,.56,.29),ink(0xcb6929)*tint,bias,cowl);
            Show(Bolt,chest+FVector(0,0,.63),FVector(.41,.41,.56),ink(0x982f26)*tint,bias,cowl);
            Show(WardenMask,chest+cowl.RotateVector(FVector(.23,0,.49)),.84,tint,bias,cowl);
            const auto pole=p+cowl.RotateVector(FVector(.23,.5,.83+.24*pull));
            Show(Bolt,pole,FVector(.065,.066,.89),ink(0x8f4b36),bias);
            Show(Bolt,pole+FVector(0,0,.76),FVector(.16,.16,.28)*(1+pull*.68),pull>.7f?red:gold);
            for(int foot=0;foot<2;++foot)
                Show(Bolt,gait.ground[foot]+FVector(0,0,.14),FVector(.27,.17,.21),ink(0x39293b),bias,spin(yaw));
            if(pull>0)Show(Arc,pt(e.p,.154f),.67,red,black,spin(135*e.age));
            continue;
        }
        if(e.breed>=9){
            // Distinguish both variants even when a special is on cooldown.
            const bool briar=e.breed==9;
            const C crest=briar?ink(0xec9d45):ink(0x76dfdd);
            tint*=briar?ink(0xffc27e):ink(0x97dbfc);
            const auto saddle=pt(e.p,(e.type==18?1.35f:1.85f)+.05f*sway);
            const auto crown=spin(deg(e.dir));
            for(int hand:{-1,1}){
                const auto stem=saddle+crown.RotateVector(FVector(-.32,.54*hand,.15));
                if(briar){
                    Show(MarshRoot,stem,FVector(.43,.56,.65),silk,crest*.11f,
                        FRotator(-51,deg(e.dir)+hand*24,hand*23));
                    Show(MarshOrchid,stem+FVector(0,0,.43),.6,silk,crest*.18f);
                }else{
                    Show(RimeSpire,stem,FVector(.32,.26,1.42),silk,crest*.41f,
                        FRotator(-24,deg(e.dir),-hand*30));
                    Show(Bolt,stem+FVector(0,0,.41),FVector(.13,.12,.55),crest*2);
                }
            }
        }
        if(e.breed>=1&&e.breed<=8){
            auto& gait=pose;
            float bearing=deg(e.dir);
            const bool winding=e.warn>0,surging=!winding&&e.rush>0;
            if(gait.planted&&!winding&&!surging)
                bearing=gait.yaw+FMath::FindDeltaAngleDegrees(gait.yaw,bearing)*FMath::Min(1.f,dt*21);
            gait.advance(pt(e.p),bearing,dt,e.breed==4?.77f:.44f,e.r*.6f,surging);
            if(winding&&!gait.warning)cueAt(sillage::bestiary::warning(e.type,e.breed),pt(e.p),18);
            gait.warning=winding;
            if(gait.action>=0&&gait.action<e.action){gait.release=1;if(sillage::probe::active)sillage::probe::Gesture(sillage::probe::Foe(e.uid),4);}
            gait.action=e.action;
            gait.release=FMath::Max(0.f,gait.release-2.25f*dt);
            const float lash=gait.release*gait.release;
            const float stride=(gait.moving?-1.f:1.f)*FMath::Sin(gait.phase*UE_PI)*gait.weight;
            const float braceUp=winding?1-.56f*FMath::Clamp(e.warn,0.f,1.f):0;
            const float tremor=FMath::Sin(e.age*4.35f+e.uid);
            const FRotator gaze=spin(bearing);
            const auto flex=bendAt(bearing,braceUp,gait.release);
            const auto lean=(gaze+flex).RotateVector(FVector::UpVector)-FVector::UpVector;
            const auto local=[&](double x,double y,double z){
                // Upper body only. The gait's ground points and the charge
                // footprint use the unmodified bearing.
                return pt(e.p)+gaze.RotateVector(FVector(x,y,z))+lean*FMath::Max(0.,z-e.r*.72);
            };
            const auto joint=[&](FVector a,FVector b,double width,C colour){
                const auto length=b-a;
                if(length.SizeSquared()<.0001)return;
                Show(Bolt,(a+b)*.5,FVector(width,width,.64*length.Size()),colour*tint,bias,
                     FRotationMatrix::MakeFromZ(length).Rotator());
            };
            const auto shell=[&](FVector centre,double x,double y,double z,C colour){
                Show(Bolt,centre,FVector(x,y,z),colour*tint,bias,gaze);
            };
            const C ivory=ink(0xead69b),dark=ink(0x302637);
            const C danger=e.warn<.22f?ink(0xffe1a2,2.7f):hazardHue;
            const V goal{e.p.x+e.dir.x*e.clock,e.p.y+e.dir.y*e.clock};
            if(winding){
                if((e.breed==1||e.breed==2||e.breed==3||e.breed>=7)&&
                   (pt(r.p)-p).SizeSquared()<256.)foregroundWarning=true;
                if(!sculpted)switch(e.breed){
                case 1:{
                    const auto burgundy=ink(0x701c39);
                    Line(e.p,goal,1.08f,.117f,burgundy);
                    for(V end:{e.p,goal}){
                        Show(Disc,pt(end,.115f),.54,burgundy);
                        Show(Ring,pt(end,.185f),.54,danger);
                    }
                    for(int edge:{-1,1}){
                        V end{goal.x+edge*e.dir.y*.54f,goal.y-edge*e.dir.x*.54f};
                        Line({e.p.x+edge*e.dir.y*.54f,e.p.y-edge*e.dir.x*.54f},end,.077f,.13f,danger);
                    }
                    const float travel=FMath::Clamp(1-e.warn/1.04f,.01f,1.f);
                    const V knot{e.p.x+e.dir.x*e.clock*travel,e.p.y+e.dir.y*e.clock*travel};
                    Line(e.p,knot,.087f,.26f,ink(0xffc36b,2.f));
                    Show(Bolt,pt(knot,.27f),.12,ivory);
                    break;
                }
                case 3:case 7:{
                    const auto shadowAt=pt(goal,.15f);
                    const double boundary=e.breed==7?2.25:2.2;
                    const float filled=FMath::Clamp(1-e.warn/(e.breed==7?1.04f:.94f),.01f,1.f);
                    Show(Warning,shadowAt,boundary,danger*.32f);
                    Show(Ring,shadowAt+FVector(0,0,.021),boundary*1.033,ink(0x2b0719));
                    Show(Ring,shadowAt+FVector(0,0,.03),boundary,danger);
                    Show(Edge,shadowAt+FVector(0,0,.036),boundary*.95,ink(0xffe7af,2.04f));
                    Show(Ring,shadowAt+FVector(0,0,.043),boundary*filled,danger);
                    break;
                }
                case 5:case 6:Show(Arc,pt(e.p,.15f),6.,ink(0xb1edfc,.73f),black,spin(28*e.age));break;
                }
            }
            FMovingCast::FInput breedPose;
            breedPose.attack=gait.release;breedPose.prepare=braceUp;
            breedPose.bend=flex;
            breedPose.spell=e.breed==5||e.breed==6;
            const float vault=e.breed==7&&surging?FMath::Min(1.55f,38.f*(1-gait.release)*e.rush*.41f):0.f;
            breedPose.flying=surging;
            if(e.breed!=3&&castRig->Draw(FMovingCast::Breed+e.breed-1,sillage::probe::Foe(e.uid),pt(e.p)+FVector(0,0,vault),bearing,1,tint,bias,breedPose)){
                if(e.breed==1){
                    const double h=.45+.048*stride-.12*braceUp+.16*lash;
                    Show(Ring,local(-.13,0,h+.41),.31,ivory);
                    Show(Arc,local(-.13,0,h+.43),.22,gold,black,spin(640*e.age*(winding?.29f:1.f)));
                }
                if(e.breed==2&&winding)Show(Arc,pt(e.p,.17f),1.3+e.warn,ice,black,spin(e.age*90));
                if(e.breed==4&&castRig->pose.landed)cueAt(46,p,12,.69f,.51f);
                if(breedPose.spell&&winding)Show(Arc,local(0,0,1.42+.12*tremor+.2*braceUp-.12*lash),.83+.11*sway,ice,black,spin(101*e.age));
                continue;
            }
            // Fiddler with a ratcheting spool and asymmetric pincers.
            if(e.breed==1){
                const C rust=ink(0xb24627),copper=ink(0xe07b33);
                const double h=.45+.048*stride-.12*braceUp+.16*lash;
                shell(local(0,0,h),.61,.76,.37,rust);
                shell(local(-.14,0,h+.2),.45,.58,.26,copper);
                Show(Ring,local(-.13,0,h+.41),.31,ivory);
                Show(Arc,local(-.13,0,h+.43),.22,gold,black,spin(640*e.age*(winding?.29f:1.f)));
                for(int hand:{-1,1}){
                    const double pinch=hand>0?.33:.23;
                    const auto claw=local(.52+.32*lash-.2*braceUp,.69*hand,h+.14+.39*braceUp);
                    joint(local(.08,.36*hand,h),claw,.15,rust);
                    shell(claw,pinch*1.2,pinch,pinch,copper);
                    for(int tooth:{-1,1})joint(claw,claw+gaze.RotateVector(FVector(.41,tooth*(.13+.13*braceUp),.12)),.094,ivory);
                    const auto stalk=local(.26,.26*hand,h+.36);
                    joint(local(.2,.22*hand,h),stalk,.082,dark);
                    shell(stalk,.087,.073,.084,winding?danger:gold);
                    for(int limb:{-1,1}){
                        auto ankle=gait.ground[hand*limb>0]+gaze.RotateVector(FVector(limb*.38,hand*(limb>0?.33:1.14),0));
                        const auto knee=local(limb*.27,hand*.71,h+.1);
                        joint(local(0,.39*hand,h),knee,.14,rust);
                        joint(knee,ankle,.088,dark);
                    }
                }
            }
            // A flat-backed river maw and a lean hunter share a four-beat run.
            if(e.breed==2||e.breed==8){
                const bool maw=e.breed==2;
                const C hide=ink(maw?0x327665:0x403451),ridge=ink(maw?0x85ad5b:0xab6894);
                const double h=maw?.32-.18*braceUp+.045*stride:.58-.21*braceUp+.12*stride*stride;
                const auto neck=local(.36+.16*lash,0,h+(maw?.09:.25));
                shell(local(-.11,0,h),maw?.99:.76,maw?.48:.32,maw?.29:.38,hide);
                shell(neck,.51,.37,.39,ridge);
                const auto jaws=neck+gaze.RotateVector(FVector(.33,0,.04));
                shell(jaws,maw?.63:.37,maw?.34:.26,.2,hide);
                shell(jaws+FVector(0,0,-.13-.2*braceUp),maw?.49:.29,.235,.12,ivory);
                for(int hand:{-1,1}){
                    shell(neck+gaze.RotateVector(FVector(.24,.215*hand,.16)),.10,.073,.077,winding?danger:gold);
                    if(!maw)joint(neck,neck+gaze.RotateVector(FVector(-.18,.29*hand,.52)),.15,hide);
                    if(maw)for(int tooth=0;tooth<3;++tooth)
                        shell(jaws+gaze.RotateVector(FVector(tooth*.19,.21*hand,-.097)),.048,.045,.11,ivory);
                    for(int limb:{-1,1}){
                        const auto hipAt=local(limb*.38,.19*hand,h);
                        const auto ankle=surging?local(limb*.75,.325*hand,.21):
                            gait.ground[limb>0?hand>0:hand<0]+gaze.RotateVector(FVector(limb*.47,limb<0?1.2*hand*e.r:0,0));
                        const auto knee=(hipAt+ankle)*.5+gaze.RotateVector(FVector(.15*limb,.16*hand,maw?.17:.04));
                        joint(hipAt,knee,.164,hide);
                        joint(knee,ankle,.112,ridge);
                    }
                }
                const auto whip=local(-.95,.12*sway,h+.14);
                joint(local(-.25,0,h),whip,.25,hide);
                joint(whip,local(-1.43,.36*tremor,h+(maw?-.11:.41)),.14,ridge);
                if(maw){
                    for(int spike=0;spike<4;++spike)shell(local(-.25*spike,0,h+.21),.13,.17,.22,ridge);
                    if(winding)Show(Arc,pt(e.p,.17f),1.3+e.warn,ice,black,spin(e.age*90));
                }
            }
            // A moving silhouette composed of beating individual wings.
            if(e.breed==3){
                const int flock=quality?6:4;
                const float width=e.mark>0?1.3f:.48f-.2f*braceUp;
                for(int bug=0;bug<flock;++bug){
                    const float az=bug*2.4f+e.age*4.7f;
                    const float flightTime=winding&&bug%2?FMath::Clamp(1-e.warn/.94f,0.f,1.f):0.f;
                    const auto back=p+(pt(goal)-p)*flightTime+radial(az,width)+FVector(0,0,.85+.42*FMath::Sin(az+e.age));
                    breedPose.cycle=(az+e.age*39)/UE_TWO_PI;
                    breedPose.bend=bendAt(az*57.3f,braceUp,gait.release);
                    const uint64 bugKey=bug?0x500000000ull+(uint64(e.uid)<<3)+bug:sillage::probe::Foe(e.uid);
                    if(castRig->Draw(FMovingCast::Breed+2,bugKey,back,az*57.3f,1,tint,bias,breedPose)){
                        if(winding)Show(Bolt,back+FVector(0,0,.12),.1,danger);
                        continue;
                    }
                    shell(back,.23,.16,.15,ink(0x512544));
                    Show(Bolt,back+FVector(0,0,.12),.098,winding?danger:gold);
                    const float beat=52*FMath::Sin(az+e.age*39);
                    for(int hand:{-1,1})Show(FenMoth,back,1.25,silk,bias,FRotator(0,az*57.3f+(hand<0?180:0),beat));
                }
                if(quality)Show(Glimmer,p+FVector(0,0,.72),1.13,ink(0xf2b754,.33f));
            }
            // A crowned bog oak. The same feet stay planted through each slam.
            if(e.breed==4){
                const C oak=ink(0x634233),leaf=ink(0x81914c);
                const double h=1.34+.08*stride+.21*braceUp-.34*lash;
                shell(local(0,0,h),.72,.78,.96,oak);
                Show(MarshRoot,local(-.15,0,h+.26),FVector(.59,.67,.77),tint,bias,spin(bearing+90));
                Show(Sedge,local(-.12,0,h+.81),.96,tint,bias,gaze);
                Show(WardenMask,local(.55,0,h+.23),1.31,tint,bias,gaze);
                Show(MarshOrchid,local(-.03,.16,h+.83),.69,tint,bias);
                for(int hand:{-1,1}){
                    const auto ankle=gait.ground[hand>0]+FVector(0,0,.18);
                    joint(local(0,.25*hand,h),ankle,.39,oak);
                    shell(ankle,.43,.31,.25,leaf);
                    const auto shoulder=local(0,.68*hand,h+.31);
                    const auto fist=local(.32+.48*lash,hand*1.,.49+1.61*braceUp+.16*hand*stride);
                    shell(shoulder,.53,.42,.45,leaf);
                    joint(shoulder,fist,.28,oak);
                    shell(fist,.35,.37,.43,oak);
                    Show(Sedge,shoulder+FVector(0,0,.17),.58,tint,bias,gaze);
                }
                if(gait.landed&&gait.weight>.31f)cueAt(46,p,12,.69f,.51f);
            }
            // Bell singer and bone stitcher. The latter visibly carries
            // recovered ribs until struck or until the next transfusion.
            if(e.breed==5||e.breed==6){
                const bool singer=e.breed==5;
                const C cloth=ink(singer?0x603078:0x235769),trim=ink(singer?0xd069a4:0xbcaf78);
                const double h=1.11+.12*tremor+.2*braceUp-.12*lash;
                shell(local(0,0,h-.27),.41,.51,.75,cloth);
                shell(local(.06,0,h+.26),.46,.43,.49,cloth);
                Show(WardenMask,local(.285,0,h+.26),.93,tint,bias,gaze);
                if(singer){
                    shell(local(0,0,h+.53),.74,.78,.18,trim);
                    joint(local(0,0,h+.44),local(-.41,0,h+1.16),.44,cloth);
                    Show(MarshLantern,local(.16,.55,.04+.49*braceUp),.91,tint,bias,gaze);
                }else{
                    Show(MarshCap,local(-.28,0,h+.27),.7,tint,bias,gaze);
                    for(int rib=0;rib<3;++rib)shell(local(-.12,0,h-.15*rib),.46,.53,.063,ivory);
                }
                for(int hand:{-1,1}){
                    const auto arm=local(.25+.36*lash,.59*hand,h-.28+.62*braceUp);
                    joint(local(0,.19*hand,h+.04),arm,.18,cloth);
                    shell(arm,.13,.12,.13,winding?ice:trim);
                    joint(local(-.05,.19*hand,h-.17),local(-.42-.12*tremor,.4*hand,.15),.26,cloth);
                }
                if(winding)Show(Arc,local(0,0,h+.31),.83+.11*sway,ice,black,spin(101*e.age));
            }
            if(e.breed==7){
                const C skin=ink(0x658632),patch=ink(0xcabd4d);
                const double leap=surging?FMath::Min(1.55f,38.f*(1-gait.release)*e.rush*.41f):0.;
                const double h=.39-.18*braceUp+leap;
                shell(local(0,0,h),.7,.63,.42,skin);
                shell(local(.32,0,h+.13),.47,.58,.34,skin);
                shell(local(.33,0,h-.03),.49,.56,.11,dark);
                shell(local(.35,0,h-.13),.47,.46,.17+.17*braceUp,patch);
                for(int hand:{-1,1}){
                    const auto eye=local(.38,.32*hand,h+.39);
                    shell(eye,.2,.21,.21,patch);
                    shell(eye+gaze.RotateVector(FVector(.11,0,.07)),.14,.1,.11,dark);
                    shell(eye+gaze.RotateVector(FVector(.14,0,.16)),.058,.052,.063,ice);
                    const auto haunch=local(-.42,.51*hand,h-.03);
                    shell(haunch,.44,.31,.34,skin);
                    joint(haunch,local(surging?-1.16:-.25,.69*hand,.12+leap*.72),.145,patch);
                    joint(local(.21,.28*hand,h),local(.54,.53*hand,.1+leap),.123,skin);
                }
                Show(MarshCap,local(-.28,0,h+.28),.53,tint,bias,gaze);
            }
            continue;
        }
