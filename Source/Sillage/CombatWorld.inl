// All geometry below uses instanced, faceted meshes in metres. Foot locks are
// world-space presentation state, never fed back into combat or a checkpoint.
void FWindStage::Skeleton(const sail::Avatar& hero,Walker& pose,int slot,float dt)
{
    const auto& pet=hero.skill.minions[slot];
    const FVector p=pt(pet.p);
    const auto up=FVector::UpVector;
    const auto travel=p-pose.last;
    const float dist=float(travel.Size());
    const bool reset=pose.life==0||pet.life>pose.life+.05f||dist>1.85f;
    if(reset){pose={};pose.yaw=deg(pet.dir);}
    pose.life=pet.life;pose.last=p;
    pose.yaw=FMath::UnwindDegrees(pose.yaw+FMath::FindDeltaAngleDegrees(pose.yaw,deg(pet.dir))*FMath::Min(1.f,dt*20));
    const auto face=spin(pose.yaw).Vector(),right=FVector::CrossProduct(up,face);
    pose.speed=FMath::FInterpTo(pose.speed,reset||dt<=0?0.f:FMath::Min(1.f,dist/(dt*9)),dt,20);
    const auto green=hero.blessed>0?gold:ink(0x47ffae,1.85f);
    auto ivory=ink(0xf1e4c9,1.12f);
    auto joint=[&](FVector a,FVector b,double w,C c){
        auto axis=b-a;
        Show(Bolt,(a+b)*.5,FVector(w,w,.57*axis.Size()),c,black,FRotationMatrix::MakeFromZ(axis).Rotator());
    };
    if(reset)for(int i=0;i<2;++i){pose.feet[i]=p+right*(i?.16:-.16)+up*.12;pose.toes[i]=face;}
    // Move along measured ground travel, including sideways corrections in coop.
    if(!reset&&dist>.002f)pose.travel=travel.GetSafeNormal();
    if(pose.phase>=1){
        int freeLeg=1-pose.leg;
        auto error=[&](int i){
            auto delta=p+right*(i?.16:-.16)+up*.12-pose.feet[i];
            return delta.SizeSquared()+.015*(1-FVector::DotProduct(pose.toes[i],face));
        };
        if(error(pose.leg)>error(freeLeg)+.085)freeLeg=pose.leg;
        if(error(freeLeg)>.015){
            pose.leg=freeLeg;pose.takeoff=pose.feet[freeLeg];pose.startToe=pose.toes[freeLeg];pose.phase=0;
            pose.stepSize=FMath::Clamp(float(FMath::Sqrt(error(freeLeg)))*2.7f,.32f,1.f);
        }
    }
    // Only move the swing foot. Distance sets cadence. Settle the last step on stopping.
    if(pose.phase<1){
        pose.phase=FMath::Min(1.f,pose.phase+FMath::Max(dt*7.3f,dist/.49f));
        if(pose.phase>=1&&!reset&&pose.speed>.15f)cueAt(35,p,9,1.19f,mix*.91f);
        float t=pose.phase;
        auto goal=p+right*(pose.leg?.16:-.16)+up*.12+pose.travel*(.26*pose.speed);
        float smooth=t*t*(3-2*t);
        pose.feet[pose.leg]=pose.takeoff+(goal-pose.takeoff)*smooth+up*(t*(1-t)*.77*pose.stepSize);
        pose.toes[pose.leg]=spin(deg({float(pose.startToe.X),float(pose.startToe.Y)})+
            FMath::FindDeltaAngleDegrees(float(pose.startToe.Rotation().Yaw),pose.yaw)*smooth).Vector();
    }
    const float swing=FMath::Sin(pose.phase*UE_PI)*pose.stepSize;
    const float recoil=FMath::Clamp((pet.wait-.46f)/.29f,0.f,1.f);
    const float wind=pet.wait>0?FMath::Clamp(1-pet.wait/.23f,0.f,1.f):0;
    const auto hips=p+up*(.62+.043*swing)+face*(.09*recoil)+right*((pose.leg?-1:1)*swing*.049);
    const auto neck=hips+up*(.52+.03*FMath::Sin(time*4+slot))+face*(.07+.18*recoil-.10*wind+.09*pose.speed);
    Show(Ring,p+up*.08,.48,green*.74f);
    if(hero.blessed>0)Show(Ring,neck+up*.56,.35,gold);
    joint(hips,neck,.115,ivory);
    for(int j=0;j<3;++j){
        auto rib=neck-up*(.09+.105*j);
        joint(rib-right*(.31-.04*j),rib+right*(.31-.04*j),.071,j==1?green:ivory);
    }
    for(int i=0;i<2;++i){
        double sign=i?1:-1;
        auto foot=pose.feet[i],hip=hips+right*(sign*.13);
        auto knee=(hip+foot)*.5+face*FMath::Sqrt(FMath::Max(.004,.14-.25*(hip-foot).SizeSquared()));
        joint(hip,knee,.087,ivory);joint(knee,foot,.079,ivory);
        auto tip=foot+pose.toes[i]*.21;
        joint(foot-pose.toes[i]*.1,tip,.105,ink(0x74968c));
        if(measure){
            if(!reset&&i!=pose.leg&&pose.phase<1)allied.sample(pose.contact[i],tip,dt);
            pose.contact[i]=tip;
        }
        auto shoulder=neck+right*(sign*.27);
        auto hand=shoulder+right*(sign*.14)+face*(.17+sign*.21*pose.speed*FMath::Sin(pose.phase*UE_PI)*(pose.leg?1:-1)+(i?.48*recoil:0))
            +up*(-.36+(i?.64*wind+.20*recoil:0));
        auto elbow=(shoulder+hand)*.5+right*(sign*.095)-face*.14;
        joint(shoulder,elbow,.091,ivory);joint(elbow,hand,.081,ivory);
        if(i){
            joint(hand-right*.15,hand+right*.15,.052,gold);
            joint(hand,hand+face*(.37+.5*recoil-.58*wind)+up*(.55+.27*wind-.55*recoil),.103,green);
        }else Show(Bolt,hand,FVector(.11,.26,.31),ink(0x234653),green*.12f,spin(pose.yaw));
    }
    auto skull=neck+up*.21+face*.048;
    Show(Bolt,skull,FVector(.23,.247,.269),ivory,black,spin(pose.yaw));
    Show(Bolt,skull+face*.118-up*.13,FVector(.128,.15,.132),ivory,black,spin(pose.yaw));
    for(int i:{-1,1}){
        auto eye=skull+face*.147+right*(.09*i)+up*.07;
        Show(Bolt,eye,.091,ash);
        Show(Bolt,eye+face*.047+up*.026,.044,green);
    }
}

bool FWindStage::Signature(const FWavelet& piece,float effects)
{
    using namespace flight;
    const auto& f=piece.fx;
    const float t=piece.t,x=t/piece.life,y=1-x;
    const float glow=.58f+.53f*effects;
    const FVector p=pt(f.p,.135f);
    const auto up=FVector::UpVector;
    if(f.kind==FrostBreak){
        // Scatter along the recorded incoming heading. No persistent hazard ring.
        if(f.c.y<0)Show(Bolt,p+up*.7,FVector(.25,.25,f.value)*y,ice*glow,black,spin(x*130));
        const float heading=FMath::Atan2(f.b.y,f.b.x);
        for(int j=0;j<(effects>.22f?8:3);++j){
            const float a=heading+((j*5)%9-4)*.34f;
            const float reach=(1-y*y)*(.49f+.26f*(j%4));
            const float high=FMath::Max(0.f,.57f+x*(1.49f+.39f*(j%3))-x*x*4.4f);
            if(high>0)Show(Bolt,p+radial(a,reach)+up*high,FVector(.048,.06,.22)*y,
                j%2?ink(0x8feaff,1.7f):silk*2,black,FRotator(167*x+j*53,a*57.3,18));
            if(j<4&&effects>.1f)Show(Needle,p+radial(a,reach*1.27f),FVector(.39,.115,1)*y,
                ink(0xaad9f1,.77f)*y,black,spin(a*57.3f));
        }
        return true;
    }
    if(f.kind==Chain&&f.value>0){
        // Preserve the actual ordered hit list. A new head leaves the last
        // impact as the previous ribbon fades. Never find a new visual target.
        const float age=t-.083f*FMath::Clamp(f.c.x,0.f,11.f);
        if(age<0)return true;
        const float reach=FMath::Clamp(age/.083f,0.f,1.f);
        const float fade=glow*FMath::Min(1.f,(.29f-age)*6);
        auto light=ink(0xa050ff,3.2f)*fade;
        auto spark=ink(0xfffbab,2.4f)*fade;
        float dx=f.b.x-f.p.x,dy=f.b.y-f.p.y;
        float k=FMath::Min(.075f,.4f/FMath::Max(.1f,FMath::Sqrt(dx*dx+dy*dy)));
        V last=f.p;
        Show(Bolt,pt(f.p,.83f),.21*fade,spark);
        for(int i=1;i<=6;++i){
            float a=i/6.f;
            float offset=i==6?0:(i%2?1:-1)*k*(.7f+.3f*FMath::Sin(i+f.p.x));
            V end{f.p.x+dx*a-dy*offset,f.p.y+dy*a+dx*offset};
            float h=FMath::Clamp(reach*6+1-i,0.f,1.f);
            V tip{last.x+(end.x-last.x)*h,last.y+(end.y-last.y)*h};
            Line(last,tip,.19f,.85f,light);Line(last,tip,.065f,.88f,spark);
            last=tip;
            if(h<1)break;
        }
        Show(Bolt,pt(last,.92f),FVector(.30,.30,.52),spark);
        if(reach>=1)for(int j=0;j<4;++j){
            float a=.39f+j*UE_PI*.5f;
            Show(Needle,pt(f.b,.86f)+radial(a,age*3),FVector(.46*fade,.11,1),spark,black,spin(a*57.296f));
        }
        return true;
    }
    if(f.kind==PetStrike){
        Show(Slash,pt(f.p,.83f),1.55,ink(0x88ffb9,2)*y,black,spin(deg({f.b.x-f.p.x,f.b.y-f.p.y})+132*x-49));
        Show(Bolt,pt(f.b,.8f),.39*y,gold);
        return true;
    }
    if(f.kind==PetEnd||f.kind==BoneBurst||f.kind==EmberPulse||f.kind==Detonate){
        bool bones=f.kind==PetEnd||f.kind==BoneBurst;
        bool crumble=f.kind==PetEnd;
        const C tint=(bones?(f.c.x==1?ink(0xc883ff,2.15f):ink(0x41ffa8,2.35f)):ink(0xff5718,2.65f))*glow;
        const float outer=crumble?.48f:f.value;
        float d=outer*(1-y*y*y*y);
        if(!crumble){
            Show(Edge,p,outer,tint*y);
            Show(Arc,p,d,tint*y*.48f);
            Show(Arc,p+up*.11,d*.86,tint*y,black,spin(x*(bones?160:-90)));
            if(bones){
                // The rune sits at the actual blast limit, distinct from a minion fading out.
                Show(Ring,p+up*.08,outer,tint*y*.83f);
                if(quality>0)for(int j=0;j<6;++j){
                    float a=j*UE_PI/3+.19f;
                    Show(Needle,p+up*.15+radial(a,outer*.84),FVector(outer*.32,.19*y,1),tint*y,black,spin(a*57.296f));
                }
                const auto skull=p+up*(1.1+x*1.7);
                Show(Bolt,skull,FVector(.77*y,.9*y,.96*y),ink(0xe2ffed)*y);
                Show(Bolt,skull-up*(.23*y)+FVector(-.35*y,0,0),FVector(.24*y,.37*y,.34*y),tint*y);
                for(int side:{-1,1})Show(Bolt,skull+FVector(.46*y,side*.30*y,.18*y),.222*y,ash,tint*.076f);
            }else Show(Bolt,p+up*(.48*y),FVector(.88*y,.88*y,1.8*y),tint*y);
        }
        for(int j=0;j<(crumble?7:bones?12+4*quality:8);++j){
            float a=j*2.4f+.5f*piece.number;
            auto at=p+radial(a,d*(.42+.16*(j%4)));
            float height=crumble?1.24f*(1-x*x):x*y*(j%2?5.f:2.8f);
            Show(Bolt,at+up*height,FVector(.104*y,.101*y,.56*y),j%2?tint:(bones?silk:gold),black,FRotator(bones?460*x:16,a*57,0));
            if(!crumble&&j%2==0)Show(Needle,p+radial(a,d*.59),FVector(d*.39,.12*y,1),tint*y,black,spin(a*57.296f));
        }
        return true;
    }
    if(f.kind!=PowerWave)return false;
    int source=int(f.c.x)-1;
    float radius=f.value;
    const auto accent=(source==0?ice:source==4?gold:source==5?red:source==7?ink(0xba6eff,2.2f):ink(0x6bffbb,2))*glow;
    // The full-size outline is the simulation footprint. Only interior accents move.
    if(radius>0)Show(Edge,p,radius,accent*(.22f+.78f*y));
    if(f.c.y<0){
        // Shift, never the sustained right-click blizzard. Shards at actual
        // contact positions arrive as separate FrostBreak events from the host.
        auto tone=(source==6?ice:source==1?gold:accent)*glow;
        if(radius>0){
            float front=radius*(1-y*y*y*y);
            for(int j=0;j<8;++j){
                const float a=j*UE_PI*.25f;
                auto at=p+radial(a,front*.91f)+up*(.06f+x*y*.38f);
                Show(Needle,at,FVector(radius*.14f,.105f*y,1),tone*y,black,spin(57.296f*a));
                if(source==6){
                    const float rise=y*FMath::Min(1.f,.6f+x*9);
                    const auto foot=p+radial(a,front*.65f);
                    Show(Bolt,foot+up*(.66*rise),FVector(.28,.21,1.28)*rise,ice*glow,black,FRotator(29,a*57.296,0));
                    Show(Bolt,at+up*(.4*rise),FVector(.19,.15,.93)*rise,silk*glow,black,FRotator(53,a*57.296,0));
                    if(quality)Show(Glimmer,at,2.1*rise,tone*(.3f*y));
                }
            }
        }
        Show(Arc,p+up*(.48+x),.94f*y,tone*y,black,spin(230*x));
        return true;
    }
    if(source==6){
        // Front-load the first frame at the exact damage centre. The lower
        // half of each faceted crystal is buried under the floor.
        float rise=FMath::Min(1.f,.48f+7*x)*FMath::Min(1.f,y*2.6f);
        Show(Arc,p,radius*.93f,ice*y*.51f,black,spin(35*x));
        for(int i=0;i<7+quality;++i){
            float a=i*2.4f+piece.number;
            auto root=p+radial(a,i?radius*(.3+.13*(i%4)):0);
            float h=rise*(i?1.05f+.36f*(i%3):3.25f);
            float w=h*.268f;
            root+=up*(.22*h);
            Show(Needle,p+radial(a,radius*.52f),FVector(radius*.65,.10*y,1),ink(0x79cdff)*y,black,spin(a*57.296f));
            auto tilt=FRotator(i?32:18,a*57.296,0);
            Show(Bolt,root,FVector(w,w,h),ink(0x4ca0ec,1.83f)*glow,black,tilt);
            Show(Bolt,root+up*(.17*h)+radial(a+1.4,w*.31),FVector(.45*w,.47*w,h*.81),ink(0xb8faff,2.21f)*glow,black,tilt);
            Show(Bolt,root+up*(x*y*6)+radial(a,x*1.76),FVector(.14*y,.14*y,.53*y),silk*glow,black,FRotator(240*x,57*a,0));
        }
        return true;
    }
    if(source==5||source==7){
        for(float j:{-1.f,1.f}){
            Show(Slash,p+up*(.49+j*.24),radius*(source==7?y:.55+.49*x),accent*y,black,spin(j*(35+260*x)));
        }
        if(source==7)Show(Bolt,p,FVector(.8*y,.8*y,3*x*y),ash,accent*.21f);
        return true;
    }
    if(source==0||source==4||source==8){
        const int count=source==8?5:source==4?12:8;
        Show(Seal,p,radius,accent*y,black,spin(70*x));
        for(int i=0;i<count;++i){
            float a=i*2*UE_PI/count;
            auto at=p+radial(a,radius*(source==4?.55:1)*(.7+.3*x));
            if(source==4)Show(Needle,at,FVector(.44*radius,.093*y,1),accent*y,black,spin(a*57.296));
            else Show(Bolt,at+up*(x*y*3),FVector(.12,.29,1.4*y),accent*y,black,spin(a*57.296));
        }
        return true;
    }
    return false;
}
