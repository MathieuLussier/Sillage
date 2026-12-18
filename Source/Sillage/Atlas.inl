FString decimal(float value,int precision=1) const
    {
        FString result=FString::Printf(TEXT("%.*f"),precision,value);
        if(!useEnglish)result.ReplaceInline(TEXT("."),TEXT(","));
        return result;
    }
    bool link(float x,float y,float w,const FString& name)
    {
        bool hot=over(x,y,w,49);
        actionFace(x,y,w,49,name,hot,jade);
        return click&&hot;
    }
    void openSheet(Page from,int tab)
    {
        u.back=from;u.panel=tab;u.powerNumbers=false;u.showArts=false;set(Page::Sheet);
    }
    #include "PowerGuideUI.inl"
    void powerBreakdown(const flight::Run& run,const flight::PowerStats& v,const Lesson& lesson)
    {
        const int k=run.pilot;
        const auto sec=SKY_TEXT(" s");
        tablet(88,240,530,526,opacity(deep,.93f),brass);
        label(shiftKey(),353,286,24,jade,.5f);
        title(fr(flight::Skills[k].name),353,345,39,pearl,.5f,470);
        label(FString(SKY_TEXT("Recharge"))+TEXT("    ")+measure(flight::techniqueDelay(run))+sec,353,403,25,jade,.5f);
        box(123,445,460,1,brass);
        label(lesson.shift.aim,353,489,23,amber,.5f,462);
        paragraph(lesson.shift.effect,353,543,23,463,pearl,.5f,true);
        if(over(88,240,530,526))inspectArea(88,240,530,526,fr(flight::Skills[k].name),terms(lesson.shift.effect)|Recovery,lesson.shift.fact,&run);
        if(over(649,234,868,293))inspectArea(649,234,868,293,fr(flight::Powers[k].name),terms(lesson.primary.effect)|Recovery,lesson.primary.fact,&run);
        label(lesson.shift.fact,353,716,23,jade,.5f,462);
        label(bind(Power)+TEXT("     /     ")+fr(flight::Powers[k].name),666,254,26,amber,0,800);
        auto item=[&](int i,const FString& name,const FString& value){
            brief(i%2?1118:666,307+(i/2)*55,388,name,value,i<4?jade:pearl);
        };
        item(0,SKY_TEXT("Dégâts par impact"),decimal(v.damage));
        item(1,SKY_TEXT("Dernier impact"),decimal(v.finish));
        const int impacts=k==8?flight::legion(run).size*((v.ticks+44)/45):v.beats;
        item(2,SKY_TEXT("Nombre d’impacts"),num(impacts));
        item(3,SKY_TEXT("Cumul théorique"),decimal(v.damage*(impacts-1)+v.finish));
        item(4,SKY_TEXT("Durée"),decimal(v.ticks*flight::Dt,2)+sec);
        item(5,SKY_TEXT("Recharge"),decimal(v.delay,2)+sec);
        if(k!=8)item(6,SKY_TEXT("Rayon d’action"),decimal(v.radius,2)+TEXT(" m"));
        else minionCount(run);
        if(k==3)item(7,SKY_TEXT("Portée"),num(run.talent(5)?15:11)+TEXT(" m"));
        else if(k==4)item(7,SKY_TEXT("Brûlure"),num(run.perks[5]?6:3)+sec);
        else if(k==1)item(7,SKY_TEXT("Rayon final"),decimal(v.radius*1.52f,2)+TEXT(" m"));
        else if(k!=8)item(7,SKY_TEXT("Intervalle"),decimal(v.ticks*flight::Dt/v.beats,2)+sec);
        if(k==4){
            item(8,SKY_TEXT("Soin par seconde"),num(int(v.heal)));
            item(9,SKY_TEXT("Bouclier par seconde"),num(int(v.shield)));
        }else if(k==3){
            item(8,SKY_TEXT("Immunité"),decimal(run.path==3?1.f:.54f,2)+sec);
            item(9,SKY_TEXT("Soin et bouclier"),num(int(v.heal))+TEXT(" / ")+num(int(v.shield)));
        }else if(k>=5){
            if(k==8)item(7,SKY_TEXT("Intervalle"),decimal(.75f,2)+sec);
            if(v.heal>0||v.shield>0)extraBenefits(k,v);
        }else label(k==0?SKY_TEXT("Renvoi des tirs pendant toute la danse."):
            k==1?SKY_TEXT("Chaque éruption dissipe les tirs dans son rayon."):
            SKY_TEXT("Chaque volée dissipe les tirs dans sa zone."),666,522,23,jade,0,805);
        if(run.path){
            const auto& trait=flight::Paths[k][run.path-1];
            title(fr(trait.name),666,595,31,amber,0,790);
            paragraph(fr(trait.desc),666,638,23,825,pearl);
        }else{
            label(SKY_TEXT("ÉVOLUTION"),666,589,22,amber);
            label(lang(TEXT("Choose an evolution at level 9."),TEXT("Choisissez une évolution au niveau 9.")),666,633,24,pearl,0,820);
        }
        paragraph(SKY_TEXT("Le cumul suppose que tous les impacts touchent une cible, avant effets secondaires, marques et défenses."),666,711,21,824,fog);
    }
    void relic(float x,float y,float size,int id,Color col)
    {
        using namespace flight;
        auto v=[&](float a,float b){return XY(x+a*size,y+b*size);};
        auto mark=[&](float a,float b,float c,float d){line(v(a,b),v(c,d),col,size*.09f);};
        ring(x,y,size,opacity(col,.46f),32,0,1.4f);
        if(id==Mend||id==Emberbrand){
            for(int sign:{-1,1}){
                if(id==Mend)mark(-.56f,sign*.63f,.56f,sign*.29f);
                tri(v(0,.28f),v(.52f*sign,.09f),v(.39f*sign,-.51f),col);
            }
            tri(v(-.39f,0),v(.36f,0),v(0,-.89f),col);
            diamond(x,y,size*.22f,ink);
            if(id==Emberbrand)mark(0,.18f,0,.87f);
        }else if(id==Comet){
            star(x-size*.28f,y+size*.23f,size*.5f,col);
            for(int i=-1;i<=1;++i)mark(i*.14f,i*.14f,.59f+i*.17f,-.59f+i*.17f);
        }else if(id==Hourglass){
            for(int sign:{-1,1}){
                mark(-.57f,.66f*sign,.57f,.66f*sign);
                tri(v(-.4f,.53f*sign),v(.4f,.53f*sign),v(0,0),col);
            }
        }else if(id==Chalice){
            tri(v(-.61f,-.53f),v(.61f,-.53f),v(0,.23f),col);
            mark(0,0,0,.7f);mark(-.45f,.7f,.45f,.7f);
            diamond(x,y-.36f*size,size*.14f,ink);
        }else if(id==Wings){
            for(int sign:{-1,1})for(int j=0;j<3;++j)
                tri(v(0,.64f-j*.21f),v(.12f*sign,.09f-j*.21f),v((.6f+j*.12f)*sign,-.04f-j*.28f),col);
        }else if(id==Frostmail||id==Briars){
            for(int i=0;i<6;++i){
                const XY mid(x,y),a(FMath::Cos(i*PI/3),FMath::Sin(i*PI/3)),b(-a.Y,a.X);
                line(mid,mid+a*size*.78f,col,size*.085f);
                for(int sign:{-1,1})line(mid+a*size*.37f,mid+(a*(id==Briars?.21f:.59f)+b*(sign*.19f))*size,col,size*.078f);
            }
        }else if(id==Fang){
            tri(v(.16f,-.7f),v(.65f,-.37f),v(.26f,.32f),col);
            tri(v(.16f,-.7f),v(.26f,.32f),v(-.6f,.73f),col);
            diamond(x+.16f*size,y-.3f*size,.1f*size,ink);
        }else if(id==None)diamond(x,y,size*.16f,fog);
        else weapon(x,y,size*.78f,id==Aegis?0:2,col);
    }
    void statistics()
    {
        title(SKY_TEXT("Offensive"),93,274,34,amber);
        title(SKY_TEXT("Défense"),583,274,34,amber);
        title(SKY_TEXT("Équipement"),1070,274,34,amber);
        auto pct=[&](float v){return decimal(v*100)+TEXT(" %");};
        auto item=[&](int i,const FString& name,const FString& value){
            brief(i<7?93:583,342+61*(i%7),427,name,value);
        };
        item(0,SKY_TEXT("Dégâts infligés"),decimal(r.dealt,0));
        item(1,SKY_TEXT("Dont pouvoir direct"),decimal(r.powerDamage,0));
        item(2,SKY_TEXT("Meilleur coup"),decimal(r.bestHit));
        item(3,SKY_TEXT("Coups critiques"),num(r.criticals));
        item(4,SKY_TEXT("Critique automatique"),pct(flight::critChance(r,false)));
        item(5,SKY_TEXT("Critique manuel"),pct(flight::critChance(r,true)));
        item(6,SKY_TEXT("Attaques par seconde"),decimal(flight::attackRate(r),2));
        item(7,SKY_TEXT("Vie"),num(int(r.hp))+TEXT(" / ")+num(int(r.maxHp)));
        item(8,SKY_TEXT("Bouclier"),decimal(r.shield));
        item(9,SKY_TEXT("Résistance"),pct(flight::resistance(r)));
        item(10,SKY_TEXT("Dégâts absorbés"),decimal(r.blocked));
        item(11,SKY_TEXT("Soins reçus"),decimal(r.healing));
        item(12,SKY_TEXT("Vitesse"),decimal(flight::stride(r))+TEXT(" m/s"));
        item(13,SKY_TEXT("Recharge d’esquive"),decimal(r.dashMax,2)+SKY_TEXT(" s"));
        for(int j=0;j<2;++j){
            int id=j?r.armour:r.weapon;
            float y=326+151.f*j;
            relic(1101,y+26,30,id,j?jade:amber);
            label(j?SKY_TEXT("Armure"):SKY_TEXT("Arme"),1152,y+6,20,fog);
            title(fr(flight::Gear[id].name),1152,y+39,28,pearl,0,339);
            paragraph(fr(flight::Gear[id].desc),1070,y+80,21,432,fog);
        }
        const auto& site=flight::Sites[r.biome];
        label(fr(site.name)+TEXT("    /    ")+decimal(r.attune)+SKY_TEXT(" s"),1070,634,23,jade,0,435);
        paragraph(fr(site.desc),1070,675,22,433,pearl);
        paragraph(SKY_TEXT("Les quatre abris bloquent les tirs ennemis. Bonus partagé toutes les 12 s."),1070,742,20,439,fog);
    }
    void sheet()
    {
        const bool preview=u.back==Page::Pilots;
        backdrop();
        top(u.panel?SKY_TEXT("Fiche des pouvoirs"):SKY_TEXT("Statistiques"),false);
        if(!preview){
            if(link(977,123,248,u.panel?SKY_TEXT("P   Statistiques"):SKY_TEXT("P   Pouvoir")) || u.key==EKeys::P)
                {u.panel=1-u.panel;u.powerNumbers=false;u.showArts=false;u.sound=1;}
            if(link(1240,123,265,SKY_TEXT("Mes sorts"))){u.returnTo=u.back;u.back=Page::Sheet;set(Page::Inventory);}
        }
        if(preview)powerPreview(u.pilot,false);
        else if(u.panel)powerPage(r);
        else statistics();
        label(fr(flight::Pilots[u.pilot].name)+TEXT("    /    ")+SKY_TEXT("Niv. ")+num(preview?1:r.level),1504,70,24,jade,1);
        if(back() || (preview?u.key==EKeys::P:u.key==EKeys::Tab))set(u.back);
    }
    void openTalents(Page from)
    {
        u.back=from;
        u.treeHero=u.pilot;
        if(from==Page::Home && flight::points(p,u.treeHero)==0){
            for(int i=0;i<flight::NPilots;++i)if(flight::canTrain(p,i)&&flight::points(p,i)>0){
                u.treeHero=i;break;
            }
        }
        set(Page::Tree);
    }
    void tree()
    {
        backdrop();
        // Browsing a talent tree must not change the selected or suspended hero.
        int next=u.treeHero;
        if(u.key==EKeys::Tab)next=(next+1)%flight::NPilots;
        for(int i=0;i<flight::NPilots;++i)
            if(hit(864+72*i,110,64,78))next=i;
        if(next!=u.treeHero){u.treeHero=next;u.focus=0;u.sound=1;}
        const int k=u.treeHero,mask=p.talents[k],free=flight::points(p,k);
        const bool open=flight::canTrain(p,k);
        top(SKY_TEXT("Talents"),false);
        label(fr(flight::Pilots[k].name),446,155,36,pearl,0,388);
        label(SKY_TEXT("Tab    Changer de héros"),864,68,23,fog);
        label(open?SKY_TEXT("Points disponibles")+FString(TEXT("    "))+num(free):FString(SKY_TEXT("Héros verrouillé")),1500,68,25,open?jade:amber,1);
        for(int i=0;i<flight::NPilots;++i){
            const int x=864+72*i;
            const bool unlocked=flight::canTrain(p,i),on=i==k;
            const int available=flight::points(p,i);
            tablet(x,110,64,78,on?azure:deep,on||over(x,110,64,78)?amber:brass);
            weapon(x+32,148,21,i,on?amber:unlocked?jade:opacity(fog,.5f));
            if(!unlocked){
                ring(x+50,165,5,amber,10,0,2);
                box(x+43,165,14,11,amber);
            }else if(available>0){
                diamond(x+52,120,15,jade);
                label(num(available),x+52,120,18,ink,.5f);
            }
            if(on)diamond(x+32,192,6,amber);
        }
        if(open)label(SKY_TEXT("Un point à 80, 400, 1 200 et 3 000 éliminations avec ce héros."),91,261,24,pearl,0,1010);
        else label(fr(flight::Unlock[k])+SKY_TEXT("   •   Ou 80 éliminations en coop pour apprendre."),91,261,24,amber,0,1010);
        int target=flight::Ranks[3];
        for(int goal:flight::Ranks)if(p.mastery[k]<goal){target=goal;break;}
        label(num(p.mastery[k])+TEXT("   /   ")+num(target),1503,255,24,pearl,1);
        gauge(1160,281,343,5,FMath::Min(target,p.mastery[k]),target,jade);
        nav(6,3);
        for(int i=0;i<6;++i){
            const auto& node=i<3?flight::Roots[i]:flight::Crowns[k][i-3];
            const float x=90+(i%3)*482,y=i<3?321:550;
            const bool owned=(mask&(1<<i))!=0, unlocked=i<3 || (mask&(1<<(i-3)))!=0;
            const bool ready=open && unlocked && free>0 && !owned;
            const bool on=selected(i,x,y,454,184);
            Color co=owned?jade:ready?amber:fog;
            if(i>=3){
                line({x+227,505},{x+227,550},unlocked?jade:brass,2);
                diamond(x+227,528,7,unlocked?jade:brass);
            }
            tablet(x,y,454,184,on?azure:deep,on?gilding:owned?jade:brass);
            emblem(x+52,y+49,28,k*6+i,co);
            title(fr(node.name),x+103,y+48,30,co,0,328);
            paragraph(fr(node.desc),x+26,y+95,22,401,pearl);
            label(!open?SKY_TEXT("Héros verrouillé"):owned?SKY_TEXT("Acquis"):!unlocked?SKY_TEXT("Requiert le talent au-dessus"):ready?SKY_TEXT("Apprendre   •   1 point"):SKY_TEXT("1 point requis"),x+427,y+156,19,co,1);
            if(on && (accept || hit(x,y,454,184))){
                if(ready)request(Action::Train,i);else u.sound=3;
            }
        }
        preparationNote();
        if(u.back!=Page::Lobby&&u.back!=Page::Company)
            label(SKY_TEXT("Nouvelles parties solo et coop. Talents conservés à la reprise."),711,837,22,fog,.5f,773);
        if(open && mask && (link(1124,810,385,SKY_TEXT("R   Redistribuer gratuitement"))||u.key==EKeys::R))request(Action::Train,6);
        if(back() || u.key==EKeys::T)set(u.back);
    }
    void bestiary()
    {
        backdrop(true);
        label(SKY_TEXT("BESTIAIRE"),98,106,26,jade);
        const int id=u.beast;
        const auto& entry=flight::Creatures[id];
        title(fr(flight::Types[id]),94,196,61,pearl,0,573);
        label(id>=20 ? SKY_TEXT("Gardien majeur") : id>=15 ? SKY_TEXT("Sentinelle") : SKY_TEXT("Adversaire"),101,257,26,amber);
        flourish(346,309,220,brass);
        brief(100,349,517,SKY_TEXT("Vie de base"),num(int(flight::enemyLife(id,1))));
        brief(100,408,517,SKY_TEXT("Contact de base"),num(id>=15?20:12));
        brief(100,467,517,SKY_TEXT("Vaincus"),num(p.slain[id]));
        title(fr(entry.name),96,548,36,jade,0,543);
        paragraph(fr(entry.desc),101,615,26,532,pearl);
        label(lang(TEXT("Health scales with progress and party size."),TEXT("Les PV suivent votre progression et la taille du groupe.")),101,734,21,fog);
        int delta=dx+dy;
        if(link(906,792,222,SKY_TEXT("Précédent")))delta=-1;
        if(link(1140,792,222,SKY_TEXT("Suivant")))delta=1;
        if(delta)for(int n=1;n<=flight::NTypes;++n){
            int next=(id+flight::NTypes+(delta<0?-n:n))%flight::NTypes;
            if(p.seenEnemies&(1u<<next)){u.beast=next;u.sound=1;break;}
        }
        if(back())set(Page::Log);
    }
