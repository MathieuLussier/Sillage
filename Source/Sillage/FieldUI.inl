// Presentation-only state. All durations and counters come from the local or replicated arena.
void eventPanel(float cy){
    const int id=r.event;
    if(id<0||id>=flight::NEvents)return;
    const TCHAR* tips[]={
        lang(TEXT("Arena   •   Collect the gold shrines"),TEXT("Arène   •   Rejoignez les autels dorés")),
        lang(TEXT("Marked ground   •   Leave the red circles"),TEXT("Sol ciblé   •   Sortez des cercles rouges")),
        lang(TEXT("Arena edge   •   Keep a path through the rats"),TEXT("Bord de l’arène   •   Tracez un passage entre les rats")),
        lang(TEXT("Arena   •   Dodge twice as often"),TEXT("Arène   •   Esquivez deux fois plus souvent")),
        lang(TEXT("Green pools   •   Stand inside to heal"),TEXT("Zones vertes   •   Entrez pour vous soigner")),
        lang(TEXT("Arena edge   •   Hunt the crowned elites"),TEXT("Bord de l’arène   •   Traquez les élites couronnées")),
        lang(TEXT("Red lanes   •   Step between the beams"),TEXT("Lignes rouges   •   Passez entre les rayons")),
        lang(TEXT("Arena   •   Weave between slowed shots"),TEXT("Arène   •   Traversez les tirs ralentis")),
        lang(TEXT("Violet field   •   Move away from the centre"),TEXT("Champ violet   •   Éloignez-vous du centre")),
        lang(TEXT("Arena edge   •   Keep the ghouls at range"),TEXT("Bord de l’arène   •   Gardez les goules à distance")),
        lang(TEXT("Arena   •   Use your power"),TEXT("Arène   •   Utilisez votre pouvoir")),
        lang(TEXT("Arena   •   Kills launch friendly shots"),TEXT("Arène   •   Chaque élimination libère des tirs alliés")),
        lang(TEXT("Dark circles   •   Leave before they drain HP"),TEXT("Ombres   •   Sortez avant de perdre des PV")),
        lang(TEXT("Arena edge   •   Watch for bouncing shots"),TEXT("Bord de l’arène   •   Attention aux rebonds")),
        lang(TEXT("Arena   •   Defeat enemies for double kill XP"),TEXT("Arène   •   Éliminez les ennemis pour doubler leur XP"))};
    static_assert(UE_ARRAY_COUNT(tips)==flight::NEvents);
    const float duration=r.stage==3?7.9f:flight::EventDuration;
    const bool start=duration-r.eventTime<1.45f;
    Color tone=id==0||id==3||id==4||id==7||id==11||id==14?jade:amber;
    if(r.eventTime<2)tone=ember;
    tablet(487,cy-31,626,93,opacity(ink,.95f),tone);
    fade(499,cy-27,548,44,opacity(tone,start?.18f:.08f),opacity(tone,0));
    if(start)star(519,cy-5,11,tone);else ring(519,cy-5,8,tone,4,0,2);
    FString name=fr(flight::Events[id].name);
    if(id==0)name+=TEXT("    •    ")+num(FMath::Max(0,r.shrines-u.eventStartCount))+lang(TEXT(" collected"),TEXT(" ramassés"));
    if(id==5)name+=TEXT("    •    ")+num(FMath::Max(0,r.eliteKills-u.eventStartCount))+lang(TEXT(" defeated"),TEXT(" vaincues"));
    label(name,547,cy-6,26,tone,0,400);
    label(num(FMath::CeilToInt(r.eventTime))+TEXT(" s"),1083,cy-6,25,tone,1,91);
    label(tips[id],515,cy+25,22,pearl,0,571);
    gauge(509,cy+47,580,4,r.eventTime,duration,tone);
}
void eventTransition(float cy){
    if(u.eventSeed!=r.seed||u.eventWave!=r.wave){
        u.eventSeed=r.seed;u.eventWave=r.wave;u.lastEvent=u.endedEvent=-1;
        u.boneUses=r.skill.uses;u.boneTime=0;
    }
    if(r.event!=u.lastEvent){
        u.endedEvent=u.lastEvent;u.lastEvent=r.event;
        u.eventUntil=u.time+1.65f;
        u.eventStartCount=r.event==0?r.shrines:r.eliteKills;
    }
    if(r.event==-1&&u.endedEvent>=0&&u.endedEvent<flight::NEvents&&u.time<u.eventUntil&&u.endedEvent!=flight::SilenceEvent&&!r.vault.room){
        const float yy=cy+(r.rest>0?54:0);
        tablet(565,yy-20,470,40,opacity(ink,.92f),jade);
        label(fr(flight::Events[u.endedEvent].name)+lang(TEXT("   •   Ended"),TEXT("   •   Terminé")),800,yy,21,jade,.5f,430);
    }
}
void threatCue(XY pos){
    if(r.dead||r.rest>0)return;
    float soon=1.61f;
    bool centreLater6=false;
    for(int i=0;i<r.nZones;++i){
        const auto& z=r.zones[i];
        if(!flight::timedDamage(z)&&z.kind!=flight::Drain)continue;
        const float remaining=z.kind==flight::Drain?FMath::Max(0.f,flight::drainDelay(z)):z.time;
        if(remaining>soon||(remaining==soon&&!centreLater6))continue;
        XY a(z.a.x,z.a.y),seg(z.b.x-z.a.x,z.b.y-z.a.y),at(r.p.x,r.p.y);
        if(z.kind==flight::Beam&&seg.SizeSquared()>.000001)
            a+=seg*FMath::Clamp(XY::DotProduct(at-a,seg)/seg.SizeSquared(),0.,1.);
        if((at-a).SizeSquared()<=FMath::Square(flight::dangerRadius(z))){
            soon=remaining;
            // Until the outer strikes have landed, name the timing of
            // the centre without directing anyone into the active sides.
            centreLater6=z.kind==flight::Beam&&remaining>flight::FuneralDelay&&
                flight::delayedMiddle(flight::chapterGlyph(r.campaign,z.source,z.arcRole),z.total);
        }
    }
    // A single bearing for a charge or an unobstructed physical shot.
    float nearest=1.e9f;
    const flight::Enemy* threat=nullptr;
    for(int i=0;i<r.nEnemies;++i){
        const auto& e=r.enemies[i];
        if(e.warn<=0||e.hp<=0)continue;
        const int rays=flight::drawnBows(r.act,e);
        if(!rays&&e.rush<=0)continue;
        XY delta(r.p.x-e.p.x,r.p.y-e.p.y);
        double distance=1.e9;
        for(int ray=0;ray<(rays?rays:1);++ray){
            const auto lane=rays?flight::arrowPath(r.act,e,ray):flight::ArrowPath{{},e.dir,e.rush*flight::rushSpeed(e.type,r.act.active)};
            const XY axis(lane.axis.x,lane.axis.y);
            const double along=XY::DotProduct(delta,axis);
            const float radius=(rays?.18f:e.r)+.34f;
            if(along<=0||along>=distance||along>lane.distance+radius)continue;
            if((delta-axis*along).SizeSquared()<=FMath::Square(radius))distance=along;
        }
        if(distance>=nearest)continue;
        const FVector point=hud.Project(FVector(100*e.p.x,100*e.p.y,0));
        const XY here(point.X/scale-x0,point.Y/scale-y0);
        if(here.X>=-x0&&here.X<=1600+x0&&here.Y>=-y0&&here.Y<=900+y0)continue;
        nearest=float(distance);threat=&e;
    }
    const auto redFlag=hex(u.access.dangerColor());
    const auto immediate=hex(u.access.warningColor());
    if(threat)bearing(threat->p,redFlag);
    if(soon>1.6f)return;
    const float tx=FMath::Clamp(float(pos.X),110.f,1490.f);
    const float ty=FMath::Clamp(float(pos.Y)+45.f,185.f,742.f);
    const auto rim=soon<=.24f?immediate:redFlag;
    tablet(tx-88,ty-16,176,33,hex(0x381525),rim);
    const float extent=80.f*(1.f-FMath::Clamp(soon/1.6f,0.f,1.f));
    for(float sign:{-1.f,1.f})box(tx+(sign<0?-80.f:80.f-extent),ty+12,extent,3,rim);
    const auto action6=centreLater6?lang(TEXT("Center   "),TEXT("Centre   ")):lang(TEXT("Move   "),TEXT("Bougez   "));
    label(soon<=0?FString(lang(TEXT("Move now"),TEXT("Sortez vite"))):
          FString(action6)+decimal(FMath::Max(.1f,soon))+TEXT(" s"),tx,ty,21,pearl,.5f,151);
}
void skillHints(float x,float b){
    const auto& a=r;
    int slot=over(x-7,b-82,424,96)?int((mx-x+7)/106):-1;
    if(slot>3)slot=-1;
    if(slot!=u.hoverSkill){u.hoverSkill=slot;u.hoverSince=u.time;}
    if(slot<0||u.time-u.hoverSince<.38f||u.aiming||r.dead)return;
    const float xx=x-7+slot*106;
    const float w=106;
    const auto info=explain(a,flight::powerStats(a));
    if(slot==0){
        FString fact=measure(flight::attackRate(a))+TEXT(" / s. ")+info.weaponRule;
        if(r.event==flight::SilenceEvent)
            fact+=lang(TEXT(" Silence stops it."),TEXT(" Le silence l’arrête."));
        inspectArea(xx,b-82,w,96,lang(TEXT("Auto-attack"),TEXT("Attaque automatique")),
            terms(fact,a.pilot)&~WeaponSign,fact,&a);
        tipX=x+44;tipY=b-324;
        return;
    }
    const int keyed=slot-1;
    const auto& lesson=keyed==2?info.shift:info.primary;
    const int bits=keyed?terms(lesson.effect):Roll;
    const FString name=keyed==0?FString(lang(TEXT("Dodge"),TEXT("Esquive"))):fr(keyed==1?flight::Powers[a.pilot].name:flight::Skills[a.pilot].name);
    inspectArea(xx,b-82,w,96,name,bits,keyed?lesson.effect:bind(Dash));
    tipX=x+215;tipY=b-324;
}
float ossuaryPanel(float x,float b){
    constexpr float width=225;
    const auto rule=flight::legion(r);
    const auto formation=flight::legionStatus(r);
    const int count=formation.active,bones=formation.bones;
    const float life=formation.expires;
    if(u.boneUses!=r.skill.uses){
        u.boneUses=r.skill.uses;u.boneTime=u.time+1.35f;u.boneBefore=u.boneCount;
    }
    u.boneCount=count;
    const bool recent=u.time<u.boneTime,ready=r.skill.cooldown<=0;
    const Color tone=recent?gilding:count&&life<=2?ember:count?jade:fog;
    FString info;
    if(recent){
        if(u.boneBefore>0)info=FString(rule.keep?lang(TEXT("Kept   "),TEXT("Conservés   ")):lang(TEXT("Sacrificed   "),TEXT("Sacrifiés   ")))+num(u.boneBefore);
        else info=lang(TEXT("Solo pulse"),TEXT("Onde solo"));
    }else{
        info=num(count)+TEXT(" / 5");
        if(count)info+=TEXT("   •   ")+decimal(life)+TEXT(" s");
        else info+=lang(TEXT("   •   Pulse"),TEXT("   •   Onde"));
    }
    const bool collect=bones&&r.art(0)&&r.pending!=9&&r.shield<r.shieldCap();
    const bool detonate=bones&&r.art(1)&&ready&&!collect;
    if(bones){
        const FString names=num(bones)+(bones==1?lang(TEXT(" Bone"),TEXT(" Os")):lang(TEXT(" Bones"),TEXT(" Os")));
        FString cue=names;
        if(collect)cue+=lang(TEXT(" • Collect"),TEXT(" • Ramasser"));
        else if(detonate)cue=shiftKey()+lang(TEXT(" • Detonate "),TEXT(" • Détoner "))+names;
        else if(!r.art(1))cue+=r.pending==9?lang(TEXT(" • Shield blocked"),TEXT(" • Bouclier bloqué")):
            lang(TEXT(" • Shield full"),TEXT(" • Bouclier plein"));
        tablet(x,b-72,width,36,ink,collect?jade:brass);
        label(cue,x+112,b-54,19,collect?jade:amber,.5f,205);
        if(over(x,b-72,width,36)){
            const FString detail=collect?FString(lang(TEXT("Walk over a Bone to collect it."),TEXT("Marchez sur un Os pour le ramasser."))):
                r.art(1)?fr(flight::Skills[8].name)+lang(TEXT(" detonates your Bones."),TEXT(" fait exploser vos Os.")):
                FString(lang(TEXT("You need room for Shield to collect Bones."),TEXT("Il faut de la place dans le Bouclier pour ramasser des Os.")));
            inspectArea(x,b-72,width,36,names,BoneSign,detail);
            tipX=1100;tipY=b-320;
        }
    }
    tablet(x,b-117,width,40,opacity(ink,.96f),tone);
    runeIcon(LegionSign,x+26,b-97,1.16f);
    label(info,x+124,b-97,21,tone,.5f,162);
    if(over(x,b-117,width,40)){
        FString note=measure(count?rule.blast:rule.empty)+lang(TEXT(" base damage per blast   •   "),TEXT(" dégâts de base par onde   •   "))+measure(rule.radius)+TEXT(" m");
        if(count)note+=rule.keep?lang(TEXT(". Keep your Skeletons."),TEXT(". Vos Squelettes survivent.")):
            FString(lang(TEXT(". Heal up to "),TEXT(". Soin maximal de ")))+measure(count*rule.hp)+lang(TEXT(" HP."),TEXT(" PV."));
        if(count)note+=FString(lang(TEXT(" Next expiry in "),TEXT(" Prochain départ dans ")))+decimal(life)+TEXT(" s.");
        inspectArea(x,b-117,width,40,fr(flight::Skills[8].name),LegionSign,note);
        tipX=1100;tipY=b-320;
    }
    if(ready&&count&&life<2&&!recent&&!detonate){
        label(shiftKey()+TEXT("   •   ")+fr(flight::Skills[8].name),x+111,b-139,20,amber,.5f,214);
    }
    return x+width;
}

// The compact chart faces the same way as the field camera: +X up, +Y right.
// Read coordinates and objective flags from the same snapshot as the world.
const TCHAR* landmark(int site)const{
    if(flight::wideFen(r.act)&&flight::dungeon(r.act,site))return hallTitle(site);
    if(localProvince()>=0){
        if(site==4)return arcRing(localProvince());
        if(site==5)return arcLieutenant(localProvince());
        if(site==8)return arcEvent(localProvince());
    }
    const TCHAR* names[]={
        lang(TEXT("Dawn Quay"),TEXT("Port de l’Aube")),
        lang(TEXT("The Watch"),TEXT("Le Guet")),
        lang(TEXT("The Crossroads"),TEXT("Le Carrefour")),
        lang(TEXT("The Ramparts"),TEXT("Les Remparts")),
        lang(TEXT("The Broken Crown"),TEXT("La Couronne brisée")),
        lang(TEXT("Red Orchard"),TEXT("Le Verger rouge")),
        lang(TEXT("The Reliquary"),TEXT("Le Reliquaire")),
        lang(TEXT("The Sunken Crypt"),TEXT("La Crypte engloutie")),
        lang(TEXT("The Spears"),TEXT("Les Lances"))};
    static_assert(UE_ARRAY_COUNT(names)==flight::SiteCount);
    if(site==6&&flight::drownedVault(r.act))return lang(TEXT("Drowned Ossuary"),TEXT("Ossuaire noyé"));
    return names[site];
}
float marchDistance(flight::V at)const{
    return FMath::Sqrt(FMath::Square(r.p.x-at.x)+FMath::Square(r.p.y-at.y));
}
void marchChart(float x,float y,int goal,bool large=false){
    const auto& a=r.act;
    const float w=large?650:198,h=large?500:272;
    const bool hot=over(x,y,w,h);
    tablet(x,y,w,h,hex(0x040910),opacity(brass,hot?.94f:.64f));
    const float cx=x+w*.5f,cy=y+h*.5f;
    const auto& chart=flight::land(a);
    const bool wild=flight::wildFen(a);
    // The minimap follows the hero with a fixed metres-to-pixels ratio.
    // Only contacts (never terrain or unrevealed sites) can point off-map.
    const bool local=wild&&!large;
    auto place=[cx,cy,wild,large,here=r.p,local,wide=flight::wideFen(a),basin=flight::windingFen(a)](flight::V p){
        if(local)return XY(cx+2.25f*(p.y-here.y),cy-2.25f*(p.x-here.x));
        if(large||wide||wild||basin){
            // Preserve the full territory and all marker sizes. Only metres
            // per pixel change in the large chart. The minimap is unchanged.
            const float zoom=(basin?1.68f:1.88f)*(large?.88f:1.f);
            return XY(cx+zoom*p.y,cy-zoom*(p.x+54.f));
        }
        return XY(cx+1.99f*p.y,cy-1.76f*p.x);
    };
    auto inside=[&](XY pos,float padding){
        return FMath::Abs(pos.X-cx)<=w*.5-padding&&FMath::Abs(pos.Y-cy)<=h*.5-padding;
    };
    auto pin=[&](XY pos,Color tone){
        XY d=pos-XY(cx,cy);
        const double span=FMath::Max(FMath::Abs(d.X)/(w*.5-17),FMath::Abs(d.Y)/(h*.5-17));
        if(span<=1.)return pos;
        const auto rim=XY(cx,cy)+d/span;
        const auto dir=d.GetSafeNormal();
        const XY perp(-dir.Y,dir.X);
        tri(rim+dir*14,rim+dir*7+perp*5,rim+dir*7-perp*5,tone);
        return rim;
    };
    const float pulse=.5f+.5f*FMath::Cos(3*u.time);
    if(wild){
        // Shaded banks stop exactly where the personal survey stops.
        for(int j=1;j<5;++j){
            line({x+j*w/5,y+6},{x+j*w/5,y+h-6},opacity(steel,.16f));
            line({x+6,y+j*h/5},{x+w-6,y+j*h/5},opacity(steel,.16f));
        }
        if(flight::crossing(a)){
            // Fog covers the whole territory. Reveal only surveyed cells,
            // then sample the actual shoreline within each one.
            const float resolution=large?1.4784f:2.25f;
            for(int word=0;word<70;++word){
                uint32 seen=r.survey.bits[word];
                while(seen){
                    const int cell=32*word+FMath::CountTrailingZeros(seen);
                    seen&=seen-1;
                    const float px=(cell/56)*8-208,py=(cell%56)*8-224;
                    if(local&&(FMath::Abs(px+4-r.p.x)>49||FMath::Abs(py+4-r.p.y)>66))continue;
                    for(int i=0;i<4;++i)for(int j=0;j<4;++j){
                        const flight::V samplePoint{px+1+2*i,py+1+2*j};
                        const auto pos=place(samplePoint);
                        if(!inside(pos,resolution+1))continue;
                        const float bank=flight::crossingDepth(a,samplePoint);
                        const Color tint=hex(bank<0?0x24536c:bank<1.55f?0x9f9563:bank<5?0x627852:0x425b45);
                        box(pos.X-resolution,pos.Y-resolution,2*resolution+.15f,2*resolution+.15f,tint);
                    }
                }
            }
            for(const auto& item:flight::groveObjects(a)){
                const auto pos=place(item.box.p);
                if(!inside(pos,5)||!r.survey.knows(item.box.p))continue;
                const bool house=item.kind==flight::GroveKind::Lodge;
                if(house)box(pos.X-4,pos.Y-4,8,8,hex(0xdab77c));
                else diamond(pos.X,pos.Y,large?1.8f:2.6f,hex(0x1e382e));
            }
        }else for(int pass=0;pass<2;++pass)for(int k=0;k<chart.spanCount;++k){
            auto& e=chart.spans[k];
            if(!flight::windingFen(a)&&((k>=27&&k<32)||(k>=21&&k<24&&chart.paths[7].a==6))&&!flight::drownedVault(a)&&!((a.taken|a.started)&64))continue;
            const auto start=chart.node[e.a];
            const bool main=k<12||(k>=34&&k<38);
            const Color hue=main?amber:jade;
            const int n=FMath::Max(2,FMath::CeilToInt(1.f/FMath::Sqrt(e.inverse)/3.f));
            auto sample=[&](int j){return flight::V{start.x+e.axis.x*j/n,start.y+e.axis.y*j/n};};
            for(int j=0;j<n;++j){
                auto prev=sample(j),q=sample(j+1);
                if(!r.survey.knows(prev)||!r.survey.knows(q))continue;
                auto from=place(prev),to=place(q);
                const auto mid=(from+to)*.5;
                const float radius=FMath::Min(large?17.f:11.f,FMath::Max(2.f,e.radius*(large?1.3464f:1.65f)));
                if(!inside(from,radius+2)||!inside(to,radius+2))continue;
                if(!pass){
                    const auto bank=main?hex(0x4b4431):hex(0x194546);
                    line(from,to,bank,radius*2);disc(mid.X,mid.Y,radius,bank);
                    if(j%4==0)diamond(mid.X,mid.Y,large?3:1.4f,hue);
                }
                else if(main)line(from,to,opacity(hue,.92f),large?3.f:2.3f);
                else line(from,from+(to-from)*.6,opacity(hue,.95f),large?2.7f:2.f);
            }
        }
        for(int i=0;i<r.nEnemies;++i){
            const auto& foe=r.enemies[i];
            if((foe.type<15&&foe.elite<0)||foe.hp<=0||!r.survey.knows(foe.p)||FMath::Square(foe.p.x-r.p.x)+FMath::Square(foe.p.y-r.p.y)>324)continue;
            const auto pos=place(foe.p);
            if(!inside(pos,9))continue;
            ring(pos.X,pos.Y,large?7:4,ember,4,0,2);
        }
    }else for(const auto& path:chart.paths){
        const auto from=place(flight::land(r.act).sites[path.a].p),to=place(flight::land(r.act).sites[path.b].p);
        const bool main=path.b<=4;
        line(from,to,opacity(main?amber:jade,main?.32f:.18f),main?9:5);
        if(main)line(from,to,opacity(amber,path.b<=goal?.94f:.46f),2);
        else for(int i=0;i<8;++i)line(from+(to-from)*(i/8.),from+(to-from)*((i+.55)/8.),opacity(jade,.79f),1.35f);
    }
    int hover=-1;
    for(int i=0;i<flight::SiteCount;++i){
        if(i==6&&!(wild&&flight::drownedVault(a))&&!((a.taken|a.started)&64))continue;
        const auto gate=flight::dungeon(a,i)?flight::chamber(a,i,0):chart.sites[i].p;
        const auto active=flight::dungeon(a,i)?flight::chamber(a,i,flight::hallStep(a,i)):gate;
        const auto target=(a.loot&(1<<i))?a.cache[i]:r.survey.knows(active)?active:gate;
        if(wild&&!r.survey.knows(target))continue;
        if(!inside(place(target),16)&&i!=goal)continue;
        const auto point=pin(place(target),amber);
        const float xx=point.X,yy=point.Y;
        const bool clear=i==0||(a.done&(1<<i));
        const bool loot=a.loot&(1<<i);
        const bool selectedSite=over(xx-13,yy-13,26,26);
        const Color tone=selectedSite?pearl:loot?rarityColor(a.quality[i]):clear?jade:i>4?jade:i==goal?gilding:brass;
        if(i==goal)ring(xx,yy,14+2*pulse,opacity(amber,.5f+.45f*pulse),28,0,1.5f);
        if(selectedSite)hover=i;
        diamond(xx,yy,12,ink);
        if(loot||(i==6&&!clear&&!flight::drownedVault(a))){
            box(xx-7,yy-4,14,10,tone);box(xx-5,yy-2,10,6,ink);box(xx-7,yy-7,14,2,tone);diamond(xx,yy,2.6f,tone);
        }else if(clear){
            diamond(xx,yy,8,azure);
            line({xx-5,yy},{xx-1,yy+4},tone,2.3f);line({xx-1,yy+4},{xx+5,yy-4},tone,2.3f);
        }else if(i==4)crest(xx,yy,11,tone);
        else if(i==7||i==6){
            box(xx-7,yy,14,7,tone);box(xx-4,yy-2,8,10,ink);
            line({xx-7,yy},{xx,yy-8},tone,3);line({xx,yy-8},{xx+7,yy},tone,3);
            diamond(xx,yy-7,2.8f,pearl);
        }
        else if(i>4){
            line({xx-6,yy-6},{xx+6,yy+6},tone,2.4f);line({xx+6,yy-6},{xx-6,yy+6},tone,2.4f);
        }else{
            ring(xx,yy,9,tone,4,0,2);
            if(a.started&(1<<i))diamond(xx,yy,4,tone);
        }
    }
    for(int site=1;site<flight::SiteCount;++site)if(r.loot.dropped&(1<<site)){
        const auto mark=place(r.loot.ground[site-1]);
        if(!inside(mark,9))continue;
        const auto hue=rarityColor(a.quality[site]);
        ring(mark.X,mark.Y,7,ink,16,0,4);
        ring(mark.X,mark.Y,7,hue,16,0,2);
        diamond(mark.X,mark.Y,3,hue);
    }
    // Only reveal a shared encounter after someone has started it. Personal
    // receipts immediately remove its reward pin on the collecting client.
    int taskHover=-1;
    if(!(a.started&16))for(int slot=0;slot<flight::encounterCount(a);++slot){
        const int phase=flight::encounterStage(a,slot);
        if(!phase||phase==7||(a.beat[0]&flight::encounterFlag(slot)))continue;
        if(!r.survey.knows(phase==6?flight::encounterPoint(a,slot):flight::encounterGoal(a,slot)))continue;
        const auto point=place(phase==6?flight::encounterPoint(a,slot):flight::encounterGoal(a,slot));
        if(!inside(point,11))continue;
        diamond(point.X,point.Y,7,ink);
        if(phase==6)star(point.X,point.Y,6,gilding);
        else{diamond(point.X,point.Y,4,jade);ring(point.X,point.Y,7+2*pulse,jade,12,0,1.3f);}
        if(over(point.X-8,point.Y-8,16,16))taskHover=slot;
    }
    auto& c=u.lobby;
    XY partyPins[4]={place(r.p)};
    int pinCount=1;
    if(c.playing)for(int i=0;i<4;++i)if(i!=c.seat&&(c.mask&(1<<i))){
        const auto& hero=c.party[i].pose;
        const Color ally=hero.hp<=0?ember:seatTint(i);
        auto point=pin(place(hero.p),ally);
        // A tight cluster must not cover the local position.
        auto freePin=[&](XY at){
            if(!inside(at,13))return false;
            for(int k=0;k<pinCount;++k)if((partyPins[k]-at).SizeSquared()<625.)return false;
            return true;
        };
        if(!freePin(point)){
            const auto start=point;
            for(int k=0;k<24;++k){
                const float offsetAngle=i*UE_PI*.5f+k*UE_PI/6;
                const auto next=start+XY(FMath::Cos(offsetAngle),FMath::Sin(offsetAngle))*(k<12?26.:51.);
                if(freePin(next)){point=next;break;}
            }
            line(start,point,opacity(ally,.72f),1.3f);
        }
        partyPins[pinCount++]=point;
        disc(point.X,point.Y,13,ink);
        seatMark(i,point.X,point.Y,i==1?14:12,ally);
        label(num(i+1),point.X,point.Y+(i==1?2:0),13,ally,.5f,10);
        const bool hovered=over(point.X-12,point.Y-12,24,24);
        if(large||hovered){
            const float left=large?x+w+57:x-219;
            const float top=large?y+118+82*i:float(point.Y)-28;
            tablet(left,top,205,62,opacity(ink,.95f),ally);
            label(num(i+1)+TEXT("    ")+c.party[i].name,left+15,top+18,20,ally,0,174);
            const FString state=hero.hp<=0?FString(lang(TEXT("Down"),TEXT("À terre"))):num(FMath::CeilToInt(hero.hp))+lang(TEXT(" HP"),TEXT(" PV"));
            label(state+TEXT("    •    ")+num(FMath::RoundToInt(marchDistance(hero.p)))+TEXT(" m"),left+15,top+43,18,pearl,0,174);
        }
    }
    if(c.playing&&(u.networkPrefs&2)&&c.pingTime>0&&c.pingOwner>=0){
        const auto point=pin(place(c.marker),jade);
        star(point.X,point.Y,8,jade);ring(point.X,point.Y,10+4*pulse,jade,16,0,1.25f);
    }
    const auto player=place(r.p);
    const auto facing=XY(r.dir.y,-r.dir.x).GetSafeNormal();
    const XY ortho(-facing.Y,facing.X);
    disc(player.X,player.Y,9,ink);
    if(c.playing)seatMark(c.seat,player.X,player.Y,13,seatTint(c.seat));
    else ring(player.X,player.Y,9,pearl,20,0,1.7f);
    tri(player+facing*14,player-facing*5+ortho*5,player-facing*5-ortho*5,pearl);
    const float hoverLeft=large?x:x-63,hoverWidth=large?w:w+63;
    const float hoverTop=y+h+(large?5.f:9.f);
    if(taskHover>=0){
        const bool paid=flight::encounterStage(a,taskHover)==6;
        const auto at=paid?flight::encounterPoint(a,taskHover):flight::encounterGoal(a,taskHover);
        const auto* hint=paid?lang(TEXT("Claim your reward"),TEXT("Récompense à prendre")):
            lang(TEXT("Encounter in progress"),TEXT("Rencontre en cours"));
        tablet(hoverLeft,hoverTop,hoverWidth,44,opacity(ink,.96f),brass);
        label(FString(hint)+TEXT("   •   ")+num(FMath::RoundToInt(marchDistance(at)))+TEXT(" m"),
              x+w-15,hoverTop+22,20,paid?gilding:jade,1,hoverWidth-29);
    }else if(hover>=0){
        const int bit=1<<hover;
        const bool bonus=!(a.taken&bit)&&flight::awaitsDiscovery(a,flight::siteDiscovery(a,hover));
        const auto* hint=bonus?lang(TEXT("Gear + skill"),TEXT("Butin + compétence")):(a.loot&bit)?lang(TEXT("Unclaimed gear"),TEXT("Butin à ramasser")):
            (!hover||(a.done&bit))?lang(TEXT("Cleared"),TEXT("Terminé")):
            hover==4?lang(TEXT("Guardian"),TEXT("Gardien")):
            hover==6&&flight::drownedVault(a)?lang(TEXT("Dungeon"),TEXT("Donjon")):
            hover==6&&flight::twinsDen(a)?lang(TEXT("Pact"),TEXT("Pacte")):
            hover==6?lang(TEXT("Chest"),TEXT("Coffre")):
            hover==7&&flight::cryptKeeper(a)&&flight::wideFen(a)?lang(TEXT("Guarded dungeon"),TEXT("Donjon gardé")):
            hover==7&&flight::cryptKeeper(a)?lang(TEXT("Guarded crypt"),TEXT("Crypte gardée")):
            hover==7?lang(TEXT("Dungeon"),TEXT("Donjon")):
            hover>4?lang(TEXT("Mini-boss"),TEXT("Mini-boss")):lang(TEXT("Beacon"),TEXT("Relais"));
        tablet(hoverLeft,hoverTop,hoverWidth,69,opacity(ink,.96f),brass);
        label(landmark(hover),x+w-15,hoverTop+21,22,pearl,1,hoverWidth-29);
        label(FString(hint)+TEXT("   •   ")+num(FMath::RoundToInt(marchDistance(flight::land(r.act).sites[hover].p)))+TEXT(" m"),
              x+w-15,hoverTop+48,20,hover>4?jade:amber,1,hoverWidth-29);
    }
}
void actNavigation(float t,float y,float b,bool showingBoss6){
    const auto& a=r.act;
    const int goal=flight::nearestObjective(a,r.p);
    const bool fork=flight::windingFen(a)&&!(a.done&6);
    int site=goal;
    float nearest=17;
    for(int i=5;i<flight::SiteCount;++i){
        if(i==6&&!flight::drownedVault(a))continue;
        float d=marchDistance(flight::land(r.act).sites[i].p);
        if((a.done&(1<<i))||d>=nearest||d>flight::fenRadius(a,i)+3.f)continue;
        site=i;nearest=d;
    }
    // Stay with the optional route once the player enters either gallery.
    for(int id:{6,7})if(flight::dungeon(a,id)&&(!(a.done&(1<<id))||(a.loot&(1<<id)))){
        for(int hall=0;hall<=2;++hall)
            if(marchDistance(flight::chamber(a,id,hall))<(hall==2?17.f:12.f))site=id;
    }
    const float elapsed=u.time-u.completionAt;
    if(!showingBoss6&&u.completedSite>0&&elapsed>=0&&elapsed<3.35f){
        const float glow=FMath::SmoothStep(0.f,.15f,elapsed)*(1-FMath::SmoothStep(2.85f,3.35f,elapsed));
        const float cy=56-y0+9*glow;
        tablet(536,cy-40,528,80,opacity(ink,.95f*glow),opacity(jade,glow));
        ring(579,cy,22,opacity(jade,glow),32,0,2);
        line({568,cy},{576,cy+8},opacity(jade,glow),3);
        line({576,cy+8},{590,cy-9},opacity(jade,glow),3);
        label(FString(lang(TEXT("Complete   •   "),TEXT("Terminé   •   ")))+landmark(u.completedSite),
            614,cy-14,23,opacity(jade,glow),0,431);
        const float gained=flight::objectiveXP(a,u.completedSite);
        const FString benefit=u.completedSite<=3?lang(TEXT("   •   Recovery"),TEXT("   •   Soin")):TEXT("");
        const FString paid=gained>0?TEXT("+")+decimal(gained)+TEXT(" XP")+benefit+TEXT("    |    "):FString();
        label(paid+lang(TEXT("Next   ›   "),TEXT("Suite   ›   "))+landmark(goal),614,cy+15,20,opacity(gilding,glow),0,433);
    }
    const float x=t-386;
    const int hall=flight::hallStep(a,site);
    const bool relic=flight::dungeon(a,site)&&(a.loot&(1<<site));
    const auto focus=relic?a.cache[site]:flight::chamber(a,site,hall);
    const float dist=marchDistance(focus);
    const bool optional=site>4;
    const bool started=a.started&(1<<site);
    const bool holding=site<4||site==7;
    const Color tone=optional?jade:amber;
    const float percent=FMath::Clamp(a.progress[site],0.f,1.f);
    tablet(x,y-10,398,129,opacity(ink,.89f),opacity(tone,.85f));
    fade(x+10,y-5,329,36,opacity(tone,.12f),opacity(tone,0));
    label(r.campaign.chapter?chapterText(r.campaign.chapter):flight::crossing(a)?studyTitle(flight::crossing(a)):flight::dungeon(a,site)?lang(TEXT("DUNGEON"),TEXT("DONJON")):optional?lang(TEXT("DETOUR"),TEXT("DÉTOUR")):modeName(true),x+19,y+13,19,tone,0,114);
    label(FString(lang(TEXT("Run  "),TEXT("Durée  ")))+clockLabel(r.seconds),t-9,y+13,19,fog,1,133);
    for(int j=1;j<=3;++j){
        const float px=x+125+j*24;
        if(j>1)line({px-18,y+13},{px-6,y+13},brass);
        diamond(px,y+13,6,(a.done&(1<<j))?jade:j==goal?amber:brass);
        if(!(a.done&(1<<j)))diamond(px,y+13,3,ink);
    }
    crest(x+226,y+13,10,goal==4?amber:brass);
    const bool atFork=fork&&site==goal&&!started&&marchDistance(flight::land(a).sites[0].p)<22.f;
    label(atFork?lang(TEXT("Two crossings"),TEXT("Les deux rives")):landmark(site),x+19,y+47,25,pearl,0,287);
    const bool localFight=started&&site>=1&&site<=3&&dist<=flight::marchReach(a,site)&&a.live[site]>0&&percent<1.f;
    if(!atFork)label(num(FMath::RoundToInt(dist))+TEXT(" m"),t-9,y+47,22,tone,1,67);
    FString task;
    if(atFork)task=lang(TEXT("Watch or Crossroads   •   Either order"),TEXT("Guet et Carrefour   •   Ordre libre"));
    else if(relic)task=lang(TEXT("Open your treasure chest"),TEXT("Ouvrez votre coffre de butin"));
    else if(hall<2)task=hall?lang(TEXT("Light the gallery brazier   2/2"),TEXT("Allumez le brasier de la galerie   2/2")):
        lang(TEXT("Light the entrance brazier   1/2"),TEXT("Allumez le brasier de l’entrée   1/2"));
    else if(flight::wideFen(a)&&!started&&flight::dungeon(a,site)&&a.live[site]>0){
        task=FString(lang(TEXT("Defeat the guards   •   "),TEXT("Vainquez les gardes   •   ")))+num(a.live[site]);
        for(int j=0;j<r.nEnemies;++j)if(a.origins[j]==site)bearing(r.enemies[j].p,amber);
    }else if(site==6){
        task=FString(lang(TEXT("Break the locks   •   "),TEXT("Brisez les verrous   •   ")))+num(FMath::Max(0,a.beat[6]-int(a.live[6]>0)))+TEXT("/3");
    }else if(holding){
        if(!started||dist>flight::marchReach(a,site)){
            task=site==7&&flight::wideFen(a)?lang(TEXT("Enter the dungeon   •   +24 HP"),TEXT("Entrez au donjon   •   +24 PV")):
                site==7?lang(TEXT("Enter the crypt   •   +24 HP"),TEXT("Entrez dans la crypte   •   +24 PV")):
                site==1?lang(TEXT("Rally at the Watch"),TEXT("Rejoignez le Guet")):
                site==2?lang(TEXT("Reach the Crossroads"),TEXT("Rejoignez le Carrefour")):
                lang(TEXT("Reach the barred gate"),TEXT("Rejoignez la herse"));
        }else if(site==7&&flight::cryptKeeper(a)&&!a.beat[7]&&a.live[7]){
            task=lang(TEXT("Slay the Banshee"),TEXT("Vainquez la Banshee"));
        }else if(site==7&&percent<1.f){
            task=FString(lang(TEXT("Hold the seal   •   "),TEXT("Tenez le sceau   •   ")))+
                num(FMath::CeilToInt((1-percent)*12))+lang(TEXT(" s to unlock"),TEXT(" s avant ouverture"));
        }else if(percent>=1.f){
            task=FString(lang(TEXT("Clear the area   •   "),TEXT("Nettoyez la zone   •   ")))+num(a.live[site]);
            for(int j=0;j<r.nEnemies;++j)if(a.origins[j]==site)bearing(r.enemies[j].p,amber);
        }else{
            bool leader=false;
            for(int j=0;j<r.nEnemies;++j)if(a.origins[j]==site&&flight::watchLeader(site,r.enemies[j].type)){
                leader=true;bearing(r.enemies[j].p,jade);
            }
            const auto* action=site==1?lang(TEXT("Survive the assaults"),TEXT("Repoussez les assauts")):
                site==2&&leader?lang(TEXT("Slay the warden"),TEXT("Tuez la sentinelle")):
                site==3&&leader?lang(TEXT("Slay the captain"),TEXT("Terrassez le capitaine")):
                site==2?lang(TEXT("Clear the crossing"),TEXT("Libérez le Carrefour")):
                lang(TEXT("Repel the siege"),TEXT("Repoussez le siège"));
            task=FString(action)+lang(TEXT("   •   Wave "),TEXT("   •   Vague "))+num(FMath::Clamp(1+(a.beat[site]-1)/6,1,3))+TEXT("/3");
            for(int wave=0;wave<3;++wave)gauge(x+18+wave*121,y+100,114,5,FMath::Clamp(a.beat[site]-wave*6,0,6),6,wave==2?amber:jade);
        }
    }else if(site==4)task=started?lang(TEXT("Defeat the guardian"),TEXT("Terrassez le gardien")):
        lang(TEXT("Approach the crown"),TEXT("Rejoignez la couronne"));
    else if((site==8||(site==5&&flight::expedition(a)))&&flight::wideFen(a)&&a.progress[site]>=1&&a.live[site]){
        task=FString(lang(TEXT("Defeat the guards   •   "),TEXT("Éliminez les gardes   •   ")))+num(a.live[site]);
        for(int j=0;j<r.nEnemies;++j)if(a.origins[j]==site)bearing(r.enemies[j].p,amber);
    }else if((site==5||site==8)&&started&&flight::expedition(a))task=lang(TEXT("Kill the leader to stop reinforcements"),TEXT("Tuez le chef pour stopper les renforts"));
    else task=lang(TEXT("Mini-boss   •   14 s haste"),TEXT("Mini-boss   •   14 s de hâte"));
    label(task,x+19,y+81,21,tone,0,localFight?246:350);
    if(localFight){
        const int living=a.live[site];
        label(num(living)+(living==1?lang(TEXT(" enemy"),TEXT(" ennemi")):lang(TEXT(" enemies"),TEXT(" ennemis"))),
            t-9,y+81,19,pearl,1,94);
    }
    if(flight::dungeon(a,site)){
        for(int k=0;k<3;++k)gauge(x+19+k*120,y+101,113,5,k<2?float(hall>k):percent,1,k<2?amber:jade);
    }else if(started&&site>=1&&site<=3&&percent<1.f&&!relic){}
    else if(holding||site==6)gauge(x+20,y+101,355,4,percent,1,tone);
    else flourish(x+198,y+100,125,opacity(tone,.79f));
    const float mapX=t-186,mapY=y+162;
    bool mapKey=true;
    for(int i=0;i<BindCount;++i)if(s.key(i)==EKeys::M)mapKey=false;
    if((mapKey&&u.key==EKeys::M)||(!u.pickOpen&&(hit(mapX,y+127,198,30)||(!u.actChart&&hit(mapX,mapY,198,272))))){
        u.actChart=!u.actChart;u.termsOpen=u.trialPanel=false;u.sound=1;
    }
    const Color mapTint=over(mapX,y+127,198,30)?jade:fog;
    tablet(mapX,y+127,198,30,opacity(ink,.83f),steel);
    label((mapKey?FString(TEXT("M    ")):FString())+lang(TEXT("Map"),TEXT("Carte")),mapX+16,y+142,19,mapTint,0,138);
    arrow(t-8,y+142,u.actChart?1:-1,mapTint,6);
    if(!u.actChart)marchChart(mapX,mapY,goal);
    // Use a ground-plane vector for distant targets that may be behind the camera.
    if(atFork){
        for(int bankId:{1,2}){
            const auto target=flight::crossing(a)?flight::land(a).sites[bankId].p:flight::marchWaypoint(a,r.p,bankId);
            const auto dir=XY(target.y-r.p.y,r.p.x-target.x).GetSafeNormal();
            const XY edge(-dir.Y,dir.X);
            const bool trail6=flight::chapterActive(r.campaign.ruler());
            const float pulse6=3.f*FMath::Sin(u.time*3);
            const auto pin6=FirstSteps::forkSign(float(dir.X),float(dir.Y),pulse6,u.access.reducedMotion!=0);
            const auto tip=trail6?XY(pin6.x,pin6.y):XY(800,450)+dir*(215+pulse6);
            const auto color=bankId==1?amber:jade;
            ring(tip.X,tip.Y,17,ink,24,0,4);
            ring(tip.X,tip.Y,17,color,24,0,1.7f);
            tri(tip+dir*10,tip-dir*5+edge*7,tip-dir*5-edge*7,color);
            const auto caption=trail6?XY(pin6.x,pin6.captionY):tip+XY(0,36);
            tablet(caption.X-78,caption.Y-14,156,28,opacity(ink,.91f),steel);
            label(landmark(bankId),caption.X,caption.Y,19,color,.5f,141);
        }
    }else if(dist>(relic?8.f:hall<2?5.3f:started?flight::marchReach(a,site):flight::fenRadius(a,site))){
        const auto destination=relic||hall<2||flight::crossing(a)?focus:flight::marchWaypoint(a,r.p,site);
        const XY vector(destination.y-r.p.y,r.p.x-destination.x);
        const auto dir=vector.GetSafeNormal();
        const XY perp(-dir.Y,dir.X);
        const auto at=XY(800,450)+dir*(231+4*FMath::Sin(4*u.time));
        ring(at.X,at.Y,20,ink,32,0,4);
        ring(at.X,at.Y,20,tone,32,0,1.7f);
        tri(at+dir*14,at-dir*8+perp*12,at-dir*8-perp*12,ink);
        tri(at+dir*10,at-dir*5+perp*8,at-dir*5-perp*8,tone);
        diamond(at.X-dir.X*13,at.Y-dir.Y*13,3.5f,tone);
    }
    if(!optional&&s.hints&&r.seconds<8&&!a.started&&u.noticeUntil<=u.time&&u.callTime<=0){
        tablet(557,b-206,486,65,opacity(ink,.88f),brass);
        label(actTitle(),800,b-186,22,amber,.5f,456);
        label(flight::crossing(a)?lang(TEXT("M   •   Reveal the map as you explore"),TEXT("M   •   La carte se dévoile en explorant")):fork?lang(TEXT("Choose a bank or split up"),TEXT("Choisissez une rive ou séparez-vous")):lang(TEXT("Follow the lanterns to the Watch"),TEXT("Suivez les lanternes jusqu’au Guet")),
            800,b-159,20,pearl,.5f,456);
    }
}

// Show a piece's exact roll and effect without mutating the profile.
// The item's key is the encounter id, not its position in the pickup list.
uint16 marchFind(int site,int& index)const{
    return flight::expeditionPiece(r,site,index);
}
void inspectFind(int site,float cx,float bottom,bool resultsPage=false){
    int index=0;
    const auto piece=marchFind(site,index);
    const int grade=flight::grade(piece),slot=flight::gearSlotOf(index);
    const Color hue=rarityColor(grade);
    const bool carried=(r.loot.held(r.act)&(1<<site))!=0;
    const bool dropped=(r.loot.dropped&(1<<site))!=0;
    const bool selected=u.lootFocus==site;
    const auto* state=resultsPage&&r.campaign.final()&&u.receivedSerial[site]?findDestination(site):
        resultsPage?(r.act.won()?lang(TEXT("Secured"),TEXT("Acquis")):lang(TEXT("Lost"),TEXT("Perdu"))):
        dropped&&!flight::canRetrieve(r,r.act,site)?lang(TEXT("Move closer to pick it up"),TEXT("Approchez pour le reprendre")):
        (carried||dropped)&&r.reward?lang(TEXT("Choose your card first"),TEXT("Choisissez d’abord votre carte")):
        dropped?(u.padHints?lang(TEXT("D-pad up   •   Pick up"),TEXT("Croix haut   •   Reprendre")):
            lang(TEXT("Click or Enter   •   Pick up"),TEXT("Clic ou Entrée   •   Reprendre"))):
        carried&&selected?(u.padHints?lang(TEXT("D-pad up   •   Drop for yourself"),TEXT("Croix haut   •   Déposer pour soi")):
            lang(TEXT("Click again or Enter   •   Drop for yourself"),TEXT("Recliquez ou Entrée   •   Déposer pour soi"))):
        carried?lang(TEXT("Click to select   •   Only you see your drops"),TEXT("Clic pour choisir   •   Dépôt visible par vous seul")):
            lang(TEXT("Move closer to collect"),TEXT("Approchez pour le ramasser"));
    const float x=cx-244,y=bottom-183;
    tablet(x,y,488,183,opacity(ink,.98f),hue);
    fade(x+10,y+6,442,55,opacity(hue,.12f),opacity(hue,0));
    slotBadge(x+38,y+36,19,slot,hue);
    label(pieceName(index),x+72,y+24,24,hue,0,234);
    label(rarity(grade),x+463,y+24,20,hue,1,147);
    label(FString(gearSlot(slot))+TEXT("    •    ")+gearBonus(slot,flight::roll(piece)),x+72,y+54,21,pearl,0,392);
    box(x+22,y+75,444,1,opacity(hue,.43f));
    cardParagraph(pieceEffect(index,grade==4,r.pilot),x+23,y+93,20,445,65,pearl);
    label(state,cx,y+158,20,resultsPage&&!r.act.won()?ember:amber,.5f,444);
}
void actPouch(float b,float x,bool showingBoss6){
    const auto& a=r.act;
    const float y=b-53;
    tablet(x,y,492,63,opacity(ink,.87f),opacity(brass,.88f));
    // Two hexagons are temporary passives. The eight circles are the satchel.
    int hoveredPassive=0;
    for(int i=0;i<2;++i){
        const float px=x+34+i*47;
        const int id=r.resonance.passives[i];
        const auto tone=id?jade:steel;
        ring(px,y+32,19,tone,6,PI/6,1.7f);
        if(id){
            if(id<=6)star(px,y+32,12,jade);
            else {
                const int tier=flight::powerRarity(flight::Attunement,id);
                const auto hue=rarityColor(tier);
                ring(px,y+32,10,hue,3+(id-7)%4,(id-7)*.43f,2);
                if(id&1)diamond(px,y+32,5,hue);else star(px,y+32,7,hue);
            }
            for(int n=0;n<(id-1)%6+1;++n){
                const float theta=UE_TWO_PI*n/6;
                diamond(px+15*FMath::Cos(theta),y+32+15*FMath::Sin(theta),1.9f,pearl);
            }
            if(over(px-22,y+8,44,48))hoveredPassive=id;
        }
    }
    box(x+117,y+9,1,45,brass);
    const int carried=r.loot.held(a);
    const bool available=!r.reward&&!r.dead&&!a.won()&&!u.termsOpen&&!u.actChart&&!u.trialPanel&&
        !u.lobby.stale&&flight::guardianShot(r)<0;
    if(!available||u.time>=u.lootUntil||u.actSeed!=r.seed||!(a.taken&(1<<u.lootFocus)))u.lootFocus=0;
    bool freeKey=true;
    for(int j=0;j<BindCount;++j)if(s.key(j)==u.key)freeKey=false;
    if(available&&freeKey&&(u.key==EKeys::I||u.key==EKeys::Gamepad_DPad_Down)){
        int next=u.lootFocus;
        do{
            next=(next+1)%flight::SiteCount;
        }while(next&&!(carried&(1<<next))&&!flight::canRetrieve(r,a,next));
        u.lootFocus=next;u.lootUntil=u.time+5;
    }
    int hovered=0,count=0;
    for(int i=1;i<flight::SiteCount;++i){
        if(!(carried&(1<<i)))continue;
        const float px=x+147+45*count++;
        int index=0;
        const auto piece=marchFind(i,index);
        const Color hue=rarityColor(flight::grade(piece));
        if(i==u.lootFocus)ring(px,y+30,21,pearl,24,0,2);
        slotBadge(px,y+30,17,flight::gearSlotOf(index),hue);
        for(int j=0;j<=flight::grade(piece);++j)diamond(px+6*(j-flight::grade(piece)*.5f),y+53,2,hue);
        if(over(px-21,y+3,42,57))hovered=i;
    }
    for(int i=count;i<8;++i)ring(x+147+45*i,y+30,13,steel,20,0,1.25f);
    if(over(x+117,y,375,63)&&!hovered)
        label(FString(lang(TEXT("BAG   "),TEXT("SAC   ")))+num(count)+TEXT(" / 8"),x+307,y-17,22,gilding,.5f);
    if(u.actSeed!=r.seed){
        u.actSeen=0;u.actSeed=r.seed;u.actFindUntil=0;
    }
    const int added=carried&~u.actSeen;
    u.actSeen=carried;
    if(!(carried&(1<<u.actFind)))u.actFindUntil=0;
    if(added){
        for(int i=1;i<flight::SiteCount;++i)if(added&(1<<i))u.actFind=i;
        u.actFindUntil=u.time+3.8f;
    }
    int nearby=0;
    float nearest=13;
    for(int i=5;i<flight::SiteCount;++i)if(a.loot&(1<<i)){
        const auto point=a.cache[i];
        if(i==6&&marchDistance(point)>8.f)continue;
        const float d=marchDistance(point);
        if(d<nearest){nearest=d;nearby=i;}
        if(d<19){
            const auto mark=hud.Project(FVector(point.x*100,point.y*100,308));
            const float left=float(mark.X/scale-x0)-78,topY=float(mark.Y/scale-y0)-14;
            if(left<25||left>1410||topY<121||topY>695)continue;
            const auto tone=rarityColor(a.quality[i]);
            tablet(left,topY,156,31,opacity(ink,.88f),tone);
            label(rarity(a.quality[i]),left+78,topY+16,20,tone,.5f,138);
            if(over(left,topY,156,31))hovered=i;
        }
    }
    // Use the owner's view. A second player can still have an unclaimed
    // cache for this site at an entirely different position.
    float closest=22*22;
    for(int i=1;i<flight::SiteCount;++i)if(r.loot.dropped&(1<<i)){
        const auto point=r.loot.ground[i-1];
        if(marchDistance(point)>17)continue;
        const auto mark=hud.Project(FVector(point.x*100,point.y*100,112));
        const float px=float(mark.X/scale-x0),py=float(mark.Y/scale-y0);
        if(px<30||px>1570||py<121||py>695)continue;
        int index=0;
        const auto piece=marchFind(i,index);
        slotBadge(px,py,15,flight::gearSlotOf(index),rarityColor(flight::grade(piece)));
        if(i==u.lootFocus)ring(px,py,20,pearl,24,0,2);
        const float distance=FMath::Square(mx-px)+FMath::Square(my-py);
        if(distance<closest){hovered=i;closest=distance;}
    }
    if(available){
        const bool hot=hovered&&(a.taken&(1<<hovered));
        if(hot)u.pickHover=true;
        int action=0;
        if(click){
            if(hot&&(u.lootFocus==hovered||(r.loot.dropped&(1<<hovered))))action=hovered;
            u.lootFocus=hot?hovered:0;u.lootUntil=u.time+5;
        }else if(freeKey&&(u.key==EKeys::Enter||u.key==EKeys::Gamepad_DPad_Up)){
            action=u.lootFocus;
            if(u.key==EKeys::Enter&&hot&&hovered!=action)
                action=(r.loot.dropped&(1<<hovered))?hovered:0;
        }
        if(action){
            const bool retrieve=(r.loot.dropped&(1<<action))!=0;
            if(!retrieve||flight::canRetrieve(r,a,action)){
                const uint32 retry=(u.lobby.lootOrder^0x80000000u)&0x80000000u;
                u.lobby.lootOrder=r.loot.order(action,retrieve)|retry;
                u.lootFocus=0;
            }
        }
        if(u.lootFocus&&!click&&(u.padHints||(!hovered&&!hoveredPassive)))hovered=u.lootFocus;
    }
    if(hovered)inspectFind(hovered,x+246,y-53);
    else if(hoveredPassive){
        tablet(x,y-129,492,117,opacity(ink,.96f),jade);
        label(passiveName(hoveredPassive),x+23,y-104,23,jade,0,444);
        paragraph(passiveEffect(hoveredPassive),x+23,y-70,20,444,pearl);
    }else if(over(x,y,492,63)){
        tablet(x,y-85,492,74,opacity(ink,.96f),brass);
        label(u.padHints?lang(TEXT("D-pad down to select   •   Up to confirm"),TEXT("Croix bas pour choisir   •   Haut pour valider")):
            lang(TEXT("I to select   •   Enter to drop or pick up"),TEXT("I pour choisir   •   Entrée pour déposer ou reprendre")),x+246,y-62,22,jade,.5f,450);
        label(lang(TEXT("Finish the act to keep your finds"),TEXT("Terminez l’acte pour garder vos trouvailles")),x+246,y-32,20,amber,.5f,450);
    }else if(!showingBoss6&&(nearby||u.time<u.actFindUntil)&&!u.aiming&&u.noticeUntil<=u.time&&u.callTime<=0){
        const int site=nearby?nearby:u.actFind;
        int index=0;
        auto piece=marchFind(site,index);
        const auto tone=rarityColor(flight::grade(piece));
        const float banner=y-40;
        tablet(x,banner-83,492,73,opacity(ink,.94f),tone);
        slotBadge(x+37,banner-47,20,flight::gearSlotOf(index),tone);
        label(pieceName(index),x+76,banner-61,23,tone,0,242);
        label(rarity(flight::grade(piece)),x+471,banner-61,20,tone,1,143);
        const FString hint=nearby?FString(lang(TEXT("Walk to the chest   •   "),TEXT("Rejoignez le coffre   •   ")))+num(FMath::RoundToInt(nearest))+TEXT(" m"):
            FString(lang(TEXT("Pending   •   Finish the act to keep it"),TEXT("En attente   •   Terminez l’acte pour la garder")));
        label(hint,x+76,banner-31,20,pearl,0,395);
    }
}
