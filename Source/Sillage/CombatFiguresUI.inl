// Screen-space reactions. These projections consume damage, they never cause it.
void figureMark(const flight::CombatFigure& f,float x,float y,float rad,Color tone,float alpha){
    using Kind=flight::NoticeKind;
    const auto dark=opacity(ink,alpha);
    if(f.crit){star(x,y,rad+2,dark);star(x,y,rad,tone);return;}
    if(f.kind==Kind::Absorb||f.kind==Kind::Shield||f.resisted){
        for(int side:{-1,1}){
            const float end=x+side*rad*.78f;
            quad({x,y-rad*.9f},{end,y-rad*.6f},{end-side*rad*.12f,y+rad*.42f},{x,y+rad},tone);
        }
        diamond(x,y,rad*.57f,dark);
        if(f.kind==Kind::Absorb)line({x-4,y+1},{x+4,y+1},tone,1.6f);
        return;
    }
    if(f.source==flight::MinionHit){
        disc(x,y-rad*.18f,rad*.83f,tone);
        box(x-rad*.49f,y+rad*.22f,rad*.98f,rad*.61f,tone);
        for(int k:{-1,1})diamond(x+k*rad*.35f,y-rad*.12f,rad*.25f,dark);
        line({x,y+rad*.52f},{x,y+rad*.83f},dark,1.4f);
    }else if(f.source==flight::FlameHit||f.source==flight::WoundHit){
        const XY centre(x,y);
        tri({x-rad*.73f,y+rad*.16f},{x+rad*.2f,y-rad*1.15f},{x+rad*.77f,y+rad*.14f},tone);
        tri({x-rad*.73f,y+rad*.15f},{x,y+rad*.92f},{x+rad*.77f,y+rad*.13f},tone);
        if(f.source==flight::FlameHit){
            tri({x-rad*.73f,y+rad*.16f},{x-rad*.83f,y-rad*.6f},centre,tone);
            diamond(x,y+rad*.35f,rad*.28f,dark);
        }else line({x-rad*.32f,y+rad*.18f},{x+rad*.32f,y+rad*.18f},dark,1.5f);
    }else if(f.source==flight::FrostHit){
        diamond(x,y,rad,tone);diamond(x,y,rad*.55f,dark);
        line({x-rad,y},{x+rad,y},tone,1.8f);
    }else if(f.source==flight::ArcHit){
        tri({x+rad*.47f,y-rad},{x-rad*.72f,y},{x+1,y+rad*.22f},tone);
        tri({x-rad*.47f,y+rad},{x+rad*.72f,y},{x-1,y-rad*.22f},tone);
    }else if(f.source==flight::FusionHit){
        for(float sign:{-1.f,1.f})ring(x+sign*rad*.31f,y,rad*.67f,tone,4,0,1.8f);
    }
}
void drawFigure(flight::FigureLayout& space,flight::CombatFigure& f,XY anchor,int style){
    using Kind=flight::NoticeKind;
    const auto& opt=u.access;
    const bool personal=f.kind!=Kind::Strike;
    const bool left=f.kind==Kind::Loss||f.kind==Kind::Absorb;
    const bool shield=f.kind==Kind::Shield||f.kind==Kind::Absorb;
    const bool mark=shield||f.crit||f.resisted||f.source==flight::FlameHit||
        f.source==flight::FrostHit||f.source==flight::MinionHit||f.source==flight::WoundHit||
        f.source==flight::ArcHit||f.source==flight::FusionHit;
    const float t=FMath::Clamp((u.time-f.at)/f.life(),0.f,1.f);
    const float magnify=opt.numberScale()*(f.ally?.85f:1.f);
    const float steady=(f.crit?29.f:personal?25.f:22.f)*magnify;
    const float size=steady*(1.f+(opt.reducedMotion?0.f:.09f*(1-FMath::SmoothStep(0.f,.15f,t))));
    const float maxSize=steady*1.1f;
    const float alpha=(1-FMath::SmoothStep(.66f,1.f,t))*(f.ally?.85f:1.f);
    const float rise=opt.reducedMotion?0:personal?7.f:12.f;
    const float lift=rise*FMath::SmoothStep(0.f,.43f,t);
    // Never round a fresh fraction of a burn up to a whole point.
    if(f.amount<.5f&&!personal)return;
    FString text=f.amount<.5f?FString(TEXT("<1")):num(FMath::RoundToInt(f.amount));
    if(f.kind==Kind::Loss)text=TEXT("−")+text;
    if(f.kind==Kind::Shield||f.kind==Kind::Heal)text=TEXT("+")+text;
    FString suffix;
    if(!personal&&!f.periodic()&&f.count>1&&style!=1){
        suffix=style==2?FString(TEXT(" · "))+num(f.count)+lang(TEXT(" hits"),TEXT(" coups")):
                       FString(TEXT(" ("))+num(f.count)+TEXT(")");
    }
    const float tail=steady*.68f;
    const float extra=suffix.IsEmpty()?0.f:width(suffix,tail);
    // Even an ally's critical or elemental hit keeps its seat shape.
    const float badge=f.ally?steady*.87f:0.f;
    const float symbol=badge+(mark?steady*.96f:0.f);
    const float pad=style==1?4.f:8.f;
    const float half=(width(text,maxSize)+extra+symbol)*.5f+pad;
    const float halfH=maxSize*.55f+3.f;
    float x=0,y=0;
    int chosen=-1;
    for(int j=0;j<(personal?6:4);++j){
        // Pick one side for the lifetime of a figure. A new warning can
        // retire an old figure; it cannot throw the number to another foe.
        if(f.slot>=0&&f.slot!=j)continue;
        x=float(anchor.X);y=float(anchor.Y);
        if(personal){
            // The two outer positions also clear the reserved ground at the hero's feet.
            const float inset=j>=4?103.f:j==3?78.f:48.f;
            x+=(left?-1:1)*(half+inset);
            // Wounds at the upper left, recovery at the lower right.
            // Shield changes take the free lane on their respective side.
            y+=left?-(halfH+7.f):halfH+22.f;
            y+=(j==1?-1:j==2||j==5?1:0)*(halfH*2+12.f);
        }else{
            y-=halfH+9;
            if(j==1||j==2){x+=(j==1?1:-1)*(half+11);y-=halfH*.75f;}
            if(j==3)y-=halfH*2+rise+5;
        }
        const flight::FigureRect rect{x-half-2,y-halfH-rise-2,x+half+2,y+halfH+2};
        if(!space.free(rect))continue;
        space.reserve(rect);
        chosen=j;
        break;
    }
    if(chosen<0){if(f.slot>=0)f.hidden=true;return;}
    f.slot=chosen;
    y-=lift;
    const auto tint=f.kind==Kind::Loss?hex(opt.palette?opt.dangerColor():0xff8068):f.kind==Kind::Heal?hex(0x7effc5):
        shield?hex(0x84e5ff):f.crit?hex(0xffdb6a):f.resisted?fog:f.ally?seatTint(f.seat):
        f.source==flight::MinionHit?hex(0xd5adff):f.source==flight::FlameHit?hex(0xff9d60):
        f.source==flight::FrostHit?hex(0x93e6ff):f.source==flight::WoundHit?hex(0xff98bf):
        f.source==flight::ArcHit?hex(0xe5ccff):f.source==flight::FusionHit?amber:pearl;
    const Color tone=opacity(tint,alpha),dark=opacity(ink,alpha);
    if(style==2){
        box(x-half,y-halfH,2*half,2*halfH,opacity(ink,.90f*alpha));
        box(x-half,y+halfH-1,2*half,1,opacity(tone,.52f));
    }else if(style==3){
        fade(x-half,y-halfH,2*half,2*halfH,opacity(ink,.93f*alpha),opacity(ink,.43f*alpha));
        box(x-half,y-halfH,3,2*halfH,tone);
    }
    if(f.ally){
        const float centre=x-half+pad+badge*.43f;
        disc(centre,y,badge*.47f,dark);
        seatMark(f.seat,centre,y,badge*.36f,opacity(seatTint(f.seat),alpha));
    }
    if(mark)figureMark(f,x-half+pad+badge+steady*.42f,y,steady*.42f,tone,alpha);
    const float mid=x+(symbol-extra)*.5f;
    auto print=[&](const FString& word,float px,float py,float points){
        label(word,px,py,points,dark,.5f,0,false,false);
    };
    if(style==1&&!opt.contrast){
        const float step=FMath::Max(1.5f,1.4f/scale);
        print(text,mid-step,y,size);print(text,mid+step,y,size);print(text,mid,y-step,size);print(text,mid,y+step,size);
    }else if(!opt.contrast)print(text,mid+1,y+2,size);
    label(text,mid,y,size,tone,.5f,0,false,false);
    if(!suffix.IsEmpty())label(suffix,x+half-pad,y+1,tail,tone,1,extra,false,false);
}
template<class Projection>
void combatFigures(const Projection& project){
    using flight::V;
    using Book=flight::FigureStream;
    auto& stream=u.figures;
    const auto& opt=u.access;
    const bool testCaptions=u.lobby.playing&&opt.names&&(u.lobby.mask&~(1<<u.lobby.seat));
    if(!opt.numbers&&!opt.vitalNumbers&&!testCaptions)return;
    if(u.termsOpen||u.actChart||u.trialPanel)return;
    int ranked[Book::Offensive+4]{};
    float scores[Book::Offensive+4]{};
    int live=0;
    for(int i=0;i<Book::Offensive+4;++i){
        const auto& f=stream.entries[i];
        if(!f.active(u.time))continue;
        const bool personal=i>=Book::Offensive;
        if(!personal&&(!opt.numbers||(f.ally&&!opt.allyNumbers)))continue;
        if(personal&&(f.kind==flight::NoticeKind::Loss?!opt.numbers:!opt.vitalNumbers))continue;
        const float dist=FMath::Square(f.p.x-r.p.x)+FMath::Square(f.p.y-r.p.y);
        const float score=personal?20.f:float(f.priority())+(f.slot>=0?1.5f:0.f)+1.f/(1+dist*.02f);
        int j=live++;
        while(j&&scores[j-1]<score){scores[j]=scores[j-1];ranked[j]=ranked[j-1];--j;}
        scores[j]=score;ranked[j]=i;
    }
    if(!live&&!testCaptions)return;
    flight::FigureLayout space;
    const XY feet=project(r.p);
    const XY head=project(r.p,2.65f);
    space.reserve({float(feet.X)-41,float(head.Y)-19,float(feet.X)+41,float(feet.Y)+30});
    space.reserve({float(feet.X)-94,float(feet.Y)+30,float(feet.X)+94,float(feet.Y)+65});
    space.reserve({0,0,495,192});
    space.reserve({1250,0,1600,495});
    space.reserve({0,680,430,900});
    space.reserve({1190,690,1600,900});
    if(u.callTime>0)space.reserve({530,650,1070,745});
    if(r.event==flight::SilenceEvent||u.silenceLifted>0)
        space.reserve({float(head.X)-116,float(head.Y)-98,float(head.X)+116,float(head.Y)+8});
    if(u.lobby.playing){
        space.reserve({0,140,446,395});
    }
    if(u.hasCursor){
        const float cursor=35.f*opt.cursorScale();
        space.reserve({mx-cursor,my-cursor,mx+cursor,my+cursor});
    }
    if(u.aiming){
        const XY origin=project(r.p,.9f);
        space.protect({float(origin.X),float(origin.Y)},{mx,my},6);
    }
    auto xy=[](XY pt){return V{float(pt.X),float(pt.Y)};};
    // Use the live camera basis, including zoom. Include both endpoints of a
    // beam. Enlarge only the exclusion, never its drawn or simulated radius.
    const XY forwardBasis=project({r.p.x+1,r.p.y})-feet;
    const XY sideBasis=project({r.p.x,r.p.y+1})-feet;
    const float unit=FMath::Max(float(forwardBasis.Size()),float(sideBasis.Size()));
    const float depthUnit=float(XY(forwardBasis.Y,sideBasis.Y).Size());
    for(int i=0;i<r.nZones;++i){
        const auto& z=r.zones[i];
        if(!flight::timedDamage(z)&&z.kind!=flight::Drain)continue;
        const V first=xy(project(z.a));
        space.protect(first,z.kind==flight::Beam?xy(project(z.b)):first,unit*flight::dangerRadius(z)+7.f);
    }
    for(int i=0;i<r.nShots;++i){
        const auto& shot=r.shots[i];
        if(!shot.hostile||FMath::Square(shot.p.x-r.p.x)+FMath::Square(shot.p.y-r.p.y)>35*35)continue;
        const V at=xy(project(shot.p,.8f));
        if(at.x< -90||at.x>1690||at.y<0||at.y>970)continue;
        const V tip=xy(project({shot.p.x+.08f*shot.vel.x,shot.p.y+.08f*shot.vel.y},.8f));
        space.protect(at,tip,unit*shot.r+6.f);
    }
    int neighbours=0;
    for(int i=0;i<r.nEnemies;++i){
        const auto& e=r.enemies[i];
        if(e.hp<=0)continue;
        const float d2=FMath::Square(e.p.x-r.p.x)+FMath::Square(e.p.y-r.p.y);
        if(d2>38*38)continue;
        if(d2<10*10)++neighbours;
        const XY at=project(e.p,2.46f*e.r+.82f);
        const float reach=FMath::Max(22.f,e.r*unit);
        const bool casting=e.type>=15||e.warn>0||e.rush>0;
        // WindStage draws the bite directly, without a timed damage zone.
        // Protect the whole projected ring, even in the ally-caption pass.
        if(e.type==0&&d2<12&&FMath::SmoothStep(0.f,.54f,.54f-e.clock)>.08f){
            const V centre=xy(project(e.p,.07f));
            const float wide=unit*(e.r+1.12f)+3.f,high=depthUnit*(e.r+1.12f)+3.f;
            space.reserve({centre.x-wide,centre.y-high,centre.x+wide,centre.y+high});
        }
        if(casting||opt.bars==2||(opt.bars&&e.hp<e.maxHp)||e.mark>0){
            const float half=casting?reach+5:e.elite>=0?29.f:20.f;
            space.reserve({float(at.X)-half,float(at.Y)-6,float(at.X)+half,
                casting?float(project(e.p).Y)+9:float(at.Y)+13});
        }
        if(e.warn>0){
            const V start=xy(project(e.p));
            if(const int bows=flight::drawnBows(r.act,e)){
                for(int j=0;j<bows;++j)space.protect(start,xy(project(flight::arrowPath(r.act,e,j).end)),9.f);
            }else if(e.rush>0){
                const float length=e.rush*flight::rushSpeed(e.type,r.act.active);
                space.protect(start,xy(project({e.p.x+length*e.dir.x,e.p.y+length*e.dir.y})),reach);
            }
        }
    }
    // The same exclusion map protects names when damage numbers are off.
    // Test before reserving party bodies so each name may sit over its owner.
    if(testCaptions)checkAllyCaptions(space,project);
    if(!live)return;
    if(u.lobby.playing){
        for(int i=0;i<4;++i)if((u.lobby.mask&(1<<i))&&u.lobby.seat!=i){
            const auto& pose=u.lobby.party[i].pose;
            const XY foot=project(pose.p),top=project(pose.p,2.6f);
            const float half=pose.hp<=0?96.f:captionAllowed[i]?83.f:33.f;
            space.reserve({float(top.X)-half,float(top.Y)-36,float(top.X)+half,float(foot.Y)+20});
        }
    }
    int printed=0,ids[18]{};
    const int maxVisible=opt.numbers==1?4:opt.numbers==2?12:18;
    for(int j=0;j<live;++j){
        const int i=ranked[j];auto& f=stream.entries[i];
        if(i>=Book::Offensive){
            drawFigure(space,f,feet+(head-feet)*.69,opt.figureStyle+1);
            continue;
        }
        if(printed>=maxVisible)break;
        int same=0;
        for(int k=0;k<printed;++k)if(f.uid>0&&ids[k]==f.uid)++same;
        if(same>=(opt.numbers==1?1:2))continue;
        if(f.uid>0)for(int q=0;q<r.nEnemies;++q){
            const auto& e=r.enemies[q];
            if(e.uid==f.uid&&e.hp>0){
                f.p=e.p;
                f.height=2.46f*e.r+.82f;
                break;
            }
        }
        const XY at=project(f.p,f.height);
        if(at.X<0||at.X>1600||at.Y<0||at.Y>895)continue;
        const bool important=f.crit||f.resisted||f.source==flight::FusionHit;
        if(opt.numbers==1&&!important&&f.amount<10)continue;
        if(neighbours>=12&&!important&&f.amount<5&&(at-feet).SizeSquared()>300*300)continue;
        drawFigure(space,f,at,opt.figureStyle+1);
        if(!f.hidden&&f.slot>=0)ids[printed++]=f.uid;
    }
}
// Local feet live in screen space even if scenery, allies or a full horde
// momentarily cover the model. The small forward point is the attack facing.
template<class Projection>
void heroReadback(const Projection& project,XY head){
    if(r.dead||r.rest>0||flight::guardianShot(r)>=0)return;
    const auto& opt=u.access;
    const auto& feedback=u.figures;
    const XY feet=project(r.p);
    const auto toward=[&](flight::V direction){
        return (project({r.p.x+direction.x,r.p.y+direction.y})-feet).GetSafeNormal();
    };
    const int seat=u.lobby.playing?u.lobby.seat:0;
    const auto self=seatTint(seat);
    const XY facing=toward(r.dir),across(-facing.Y,facing.X);
    const float radius=FMath::Clamp(float((project({r.p.x,r.p.y+.88f})-feet).Size()),24.f,47.f);
    int close=0;
    for(int i=0;i<r.nEnemies;++i){
        const auto& e=r.enemies[i];
        if(e.hp>0&&FMath::Square(e.p.x-r.p.x)+FMath::Square(e.p.y-r.p.y)<16)++close;
    }
    bool overlap=false;
    if(u.lobby.playing)for(int i=0;i<4;++i)if(i!=seat&&(u.lobby.mask&(1<<i))){
        const auto& point=u.lobby.party[i].pose.p;
        if(FMath::Square(point.x-r.p.x)+FMath::Square(point.y-r.p.y)<4)overlap=true;
    }
    const bool dodge=u.time-feedback.dashAt<.62f;
    const bool beacon=close>=3||overlap||dodge||opt.contrast;
    const float strength=beacon?1.f:.7f;
    const auto rim=opacity(dodge?pearl:self,strength);
    if(beacon){
        // Short rim segments rather than an opaque circle across the escape route.
        const XY centre=feet+(head-feet)*.26;
        for(int sign:{-1,1}){
            XY previous=centre+XY(sign*radius*.73,radius*.68);
            for(int j=1;j<=6;++j){
                const float angle=.78f-j*.26f;
                const XY next=centre+XY(sign*radius*FMath::Cos(angle),radius*FMath::Sin(angle));
                line(previous,next,opacity(ink,.88f),4.8f);
                line(previous,next,rim,2.2f);
                previous=next;
            }
        }
    }
    const XY pointer=feet+facing*radius;
    tri(pointer+facing*9,pointer-facing*4+across*9,pointer-facing*4-across*9,ink);
    tri(pointer+facing*6,pointer-facing*2+across*6,pointer-facing*2-across*6,rim);
    const float recent=u.time-feedback.incomingAt;
    if(recent>=0&&recent<.45f){
        const XY direction=toward(feedback.direction);
        const XY side(-direction.Y,direction.X);
        const XY mid=feet+XY(0,-17)+direction*(radius+22);
        const float visible=1.f-FMath::SmoothStep(.22f,.45f,recent);
        const auto warn=opacity(hex(opt.dangerColor()),visible);
        if(!direction.IsNearlyZero()){
            for(int sign:{-1,1}){
                const XY from=mid+side*(14*sign);
                line(from,mid-direction*9,opacity(ink,visible),7);
                line(from,mid-direction*9,warn,4);
            }
        }
        if(feedback.shattered){
            // Broken halves flank the hero. Leave the foot and aiming point free.
            for(int sign:{-1,1}){
                const auto shade=opacity(hex(0x99edff),visible);
                const auto at=feet+XY(0,-20);
                auto piece=[&](float x,float y){return at+XY(sign*(radius+x),y);};
                line(piece(0,-11),piece(10,-7),shade,3);
                line(piece(10,-7),piece(7,5),shade,3);
                line(piece(7,5),piece(0,11),shade,3);
            }
        }
    }
    // The biting swarm has no directional cone. This crescent follows the
    // actual radial reach, and only the imminent side facing us is highlighted.
    const flight::Enemy* bite=nullptr;
    for(int i=0;i<r.nEnemies;++i){
        const auto& e=r.enemies[i];
        if(e.hp<=0||e.type!=0||e.breed||e.warn>0||e.age<.9f||e.clock<=0||e.clock>.43f||
           (e.phase&&e.r>.75f)||(bite&&bite->clock<=e.clock))continue;
        if(FMath::Square(e.p.x-r.p.x)+FMath::Square(e.p.y-r.p.y)<FMath::Square(e.r+2.5f))bite=&e;
    }
    if(bite){
        const auto& e=*bite;
        const float facingHero=FMath::Atan2(r.p.y-e.p.y,r.p.x-e.p.x);
        auto edge=[&](float angle){
            return project({e.p.x+(e.r+1.12f)*FMath::Cos(angle),e.p.y+(e.r+1.12f)*FMath::Sin(angle)});
        };
        const auto hue=hex(e.clock<.18f?opt.warningColor():opt.dangerColor());
        XY last=edge(facingHero-.72f);
        for(int k=1;k<=8;++k){
            const XY next=edge(facingHero-.72f+.18f*k);
            line(last,next,ink,5);line(last,next,hue,2.6f);
            last=next;
        }
    }
}
