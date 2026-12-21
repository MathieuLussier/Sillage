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
        cardParagraph(lesson.shift.effect,353,537,23,463,143,pearl,.5f,true);
        if(over(88,240,530,526))inspectArea(88,240,530,526,fr(flight::Skills[k].name),terms(lesson.shift.effect)|Recovery,lesson.shift.fact,&run);
        if(over(649,234,868,293))inspectArea(649,234,868,293,fr(flight::Powers[k].name),terms(lesson.primary.effect)|Recovery,lesson.primary.fact,&run);
        label(lesson.shift.fact,353,716,23,jade,.5f,462);
        label(bind(Power)+TEXT("     /     ")+fr(flight::Powers[k].name),666,254,26,amber,0,800);
        auto item=[&](int i,const FString& name,const FString& value){
            brief(i%2?1118:666,307+(i/2)*55,388,name,value,i<4?jade:pearl);
        };
        if(k==8){
            const int active=flight::legionStatus(run).active;
            item(0,SKY_TEXT("Dégâts par impact"),measure(v.damage));
            item(1,lang(TEXT("Active Skeletons"),TEXT("Squelettes actifs")),num(active)+TEXT(" / 5"));
            item(2,lang(TEXT("Attack reach"),TEXT("Portée d’attaque")),measure(1.1f*(1+.01f*run.rankValue(25)))+TEXT(" m"));
            item(3,fr(flight::Skills[4].name),measure(run.blessed)+sec);
            minionCount(run);
        }else{
            item(0,SKY_TEXT("Dégâts par impact"),measure(v.damage));
            item(1,SKY_TEXT("Dernier impact"),measure(v.finish));
            item(2,SKY_TEXT("Nombre d’impacts"),num(v.beats));
            item(3,SKY_TEXT("Cumul théorique"),measure(v.damage*(v.beats-1)+v.finish));
            item(6,SKY_TEXT("Rayon d’action"),measure(v.radius)+TEXT(" m"));
        }
        item(4,SKY_TEXT("Durée"),measure(v.ticks*flight::Dt)+sec);
        item(5,SKY_TEXT("Recharge"),measure(v.delay)+sec);
        if(k==3)item(7,SKY_TEXT("Portée"),measure(flight::blinkRange(run))+TEXT(" m"));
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
            if(k==8)item(7,SKY_TEXT("Intervalle"),measure(flight::skeletonInterval(run))+sec);
            if(v.heal>0||v.shield>0)extraBenefits(k,v);
        }else label(k==0?SKY_TEXT("Renvoi des tirs pendant toute la danse."):
            k==1?SKY_TEXT("Chaque éruption dissipe les tirs dans son rayon."):
            SKY_TEXT("Chaque volée dissipe les tirs dans sa zone."),666,522,23,jade,0,805);
        if(run.path){
            const auto& trait=flight::Paths[k][run.path-1];
            title(fr(trait.name),666,595,31,amber,0,790);
            cardParagraph(fr(trait.desc),666,633,23,825,61,pearl);
        }else{
            label(SKY_TEXT("ÉVOLUTION"),666,589,22,amber);
            label(lang(TEXT("Choose an evolution at level 9."),TEXT("Choisissez une évolution au niveau 9.")),666,633,24,pearl,0,820);
        }
        if(k==8)cardParagraph(lang(TEXT("Skeletons pursue your orders for 2 s. Travel and new orders change the interval between hits."),TEXT("Les Squelettes suivent vos ordres pendant 2 s. Le trajet et les nouveaux ordres modifient le temps entre les coups.")),666,711,21,824,57,fog);
        else paragraph(SKY_TEXT("Le cumul suppose que tous les impacts touchent une cible, avant effets secondaires, marques et défenses."),666,711,21,824,fog);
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
    #include "RunSheet.inl"
    void statistics()
    {
        if(link(651,123,303,shortcut(TEXT("D"),TEXT("Y"),u.statDetails?
            lang(TEXT("Overview"),TEXT("Aperçu")):lang(TEXT("Details"),TEXT("Détails"))))||u.key==EKeys::D||u.key==EKeys::Gamepad_FaceButton_Top){
            u.statDetails=!u.statDetails;u.sound=1;
        }
        if(u.statDetails){liveBenefits();return;}
        title(SKY_TEXT("Offensive"),93,274,34,amber);
        title(SKY_TEXT("Défense"),583,274,34,amber);
        title(r.act.active?lang(TEXT("Next attack"),TEXT("Prochaine attaque")):SKY_TEXT("Équipement"),1070,274,34,amber);
        auto pct=[&](float v){return decimal(v*100)+TEXT(" %");};
        auto item=[&](int i,const FString& name,const FString& value){
            brief(i<7?93:583,342+61*(i%7),427,name,value);
        };
        item(0,SKY_TEXT("Dégâts infligés"),decimal(r.dealt,0));
        item(1,SKY_TEXT("Dont pouvoir direct"),decimal(r.powerDamage,0));
        item(2,SKY_TEXT("Meilleur coup"),decimal(r.bestHit));
        item(3,SKY_TEXT("Coups critiques"),num(r.criticals));
        item(4,SKY_TEXT("Coup critique · auto"),pct(flight::critChance(r,false)));
        item(5,SKY_TEXT("Coup critique · manuel"),pct(flight::critChance(r,true)));
        item(6,SKY_TEXT("Attaques/s · moyenne"),decimal(flight::attackRate(r),2));
        item(7,SKY_TEXT("PV"),measure(r.hp)+TEXT(" / ")+measure(r.maxHp));
        item(8,SKY_TEXT("Bouclier"),measure(r.shield)+TEXT(" / ")+measure(r.shieldCap()));
        item(9,SKY_TEXT("Résistance"),pct(flight::resistance(r)));
        item(10,SKY_TEXT("Dégâts absorbés"),decimal(r.blocked));
        item(11,SKY_TEXT("Soins reçus"),decimal(r.healing));
        item(12,SKY_TEXT("Vitesse de déplacement"),decimal(flight::stride(r))+TEXT(" m/s"));
        item(13,SKY_TEXT("Recharge d’Esquive"),measure(flight::dodgeDelay(r))+SKY_TEXT(" s"));
        if(r.act.active){weaponReading();return;}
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
            const FString panelCaption=u.padHints?
                (u.panel?lang(TEXT("LB   Statistics"),TEXT("LB   Statistiques")):lang(TEXT("LB   Power"),TEXT("LB   Pouvoir"))):
                (u.panel?SKY_TEXT("P   Statistiques"):SKY_TEXT("P   Pouvoir"));
            if(link(977,123,248,panelCaption) || u.key==EKeys::P || u.key==EKeys::Gamepad_LeftShoulder)
                {u.panel=1-u.panel;u.powerNumbers=false;u.statDetails=false;u.showArts=false;u.sound=1;}
            if(link(1240,123,265,(u.padHints?FString(TEXT("RT   ")):FString())+SKY_TEXT("Mes cartes"))||u.key==EKeys::Gamepad_RightTrigger){u.returnTo=u.back;u.back=Page::Sheet;set(Page::Inventory);}
        }
        if(preview)powerPreview(u.pilot,false);
        else if(u.panel)powerPage(r);
        else statistics();
        label(fr(flight::Pilots[preview?u.pilot:r.pilot].name)+TEXT("    /    ")+SKY_TEXT("Niv. ")+num(preview?1:r.level),1504,70,24,jade,1);
        if(back() || u.key==EKeys::Gamepad_FaceButton_Right || (preview?u.key==EKeys::P:u.key==EKeys::Tab))set(u.back);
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
        u.comparing=-1;set(Page::Tree);
    }
    FString schoolResult(int hero,const flight::SchoolSample& sample) const
    {
        TArray<FString> parts;
        if(sample.damage)parts.Add(num(sample.damage)+lang(TEXT(" damage"),TEXT(" dégâts")));
        if(sample.shield)parts.Add(TEXT("+")+num(sample.shield)+lang(TEXT(" Shield"),TEXT(" Bouclier")));
        if(sample.heal)parts.Add(TEXT("+")+num(sample.heal)+lang(TEXT(" HP"),TEXT(" PV")));
        if(sample.haste)parts.Add(lang(TEXT("Haste "),TEXT("Hâte "))+measure(sample.haste*.01f)+TEXT(" s"));
        auto count=[&](const TCHAR* what,int amount){
            if(!amount)return;
            parts.Add(FString(what)+lang(TEXT(" on "),TEXT(" sur "))+num(amount)+
                (amount==1?lang(TEXT(" target"),TEXT(" cible")):lang(TEXT(" targets"),TEXT(" cibles"))));
        };
        count(lang(TEXT("Pull"),TEXT("Attraction")),sample.pulled);
        count(lang(TEXT("Knockback"),TEXT("Recul")),sample.pushed);
        count(lang(TEXT("Mark"),TEXT("Marque")),sample.marked);
        count(lang(TEXT("Chill"),TEXT("Givre")),sample.chilled);
        count(lang(TEXT("Burn"),TEXT("Brûlure")),sample.burning);
        if(sample.raised)parts.Add(TEXT("+")+num(sample.raised)+lang(TEXT(" Skeleton"),TEXT(" Squelette")));
        auto cut=[&](const FString& action,int amount){
            if(amount)parts.Add(action+TEXT(" −")+measure(amount*.01f)+TEXT(" s"));
        };
        cut(lang(TEXT("Dodge"),TEXT("Esquive")),sample.dodge);
        cut(fr(flight::Powers[hero].name),sample.power);
        cut(fr(flight::Skills[hero].name),sample.skill);
        return FString::Join(parts,TEXT(" • "));
    }
    void studyText(const FString& text,int node,int part,float x,float y,float size,float fit,float room,Color tint)
    {
        float actual=0;
        cardParagraph(text,x,y,size,fit,room,tint,0,true,99,u.treeHero,&actual);
        if(!u.measureSchools)return;
        TArray<FString> words;
        text.ParseIntoArrayWS(words);
        WordRunes codes;
        const int underlined=identify(words,codes,u.treeHero);
        TextRows rows;
        wrapLines(words,codes,rows,actual,fit);
        float widest=0;
        for(const auto& row:rows)widest=FMath::Max(widest,width(row,actual));
        FString trace=FString::Printf(TEXT("%d\t%d\t%d\t%d\t%d\t%.2f\t%.2f\t%.2f\t%.2f\t%s"),
            u.treeHero,u.studyBook,node,part,int(u.access.text),actual,fit,room,widest,*text);
        trace+=FString::Printf(TEXT("\t%d\t%d"),underlined,terms(text,u.treeHero));
        for(const auto& row:rows){trace+=TEXT("\t");trace+=row;}
        u.measuredSchools.Add(MoveTemp(trace));
    }
    // Keep both endings and their outcomes visible. While selected,
    // a definition uses the footer of the current view.
    bool studyTerms(int context,int mask)
    {
        const bool compare=u.comparing>=0;
        const float x=compare?615.f:1413.f,y=compare?68.f:411.f;
        const bool hot=over(x-73,y-19,146,38);
        const int term=focusRune(300000+(u.treeHero*3+u.studyBook)*100+context,mask,hot&&click);
        if(!mask)return false;
        label(shortcut(TEXT("L"),TEXT("RT"),lang(TEXT("Terms"),TEXT("Lexique"))),x,y,20,hot||term?gilding:jade,.5f,143);
        if(!term)return false;
        const int k=u.treeHero;
        const auto& kit=previewRun(k,false);
        const float left=compare?727.f:311.f;
        const auto tint=runeTone(term);
        tablet(left,780,778,103,ink,brass);
        runeIcon(term,left+31,804,1,k);
        label(runeName(term),left+52,804,22,tint,0,445);
        label(fr(flight::Pilots[k].name),left+754,804,19,fog,1,243);
        cardParagraph(runeText(term,kit),left+24,834,21,730,46,pearl,0,false,2);
        return true;
    }
    // Tab through the same apply/save pairs as the pointer, then the free
    // reset if any points are spent. Keep the selected talent underneath.
    void navigateBuilds(bool open,int all)
    {
        if(!open||u.comparing>=0){u.buildKey=-1;return;}
        const bool toggle=u.key==EKeys::V||u.key==EKeys::Gamepad_LeftThumbstick;
        if(toggle){
            u.buildKey=u.buildKey<0?0:-1;
            u.lookupRune=0;u.overwriteBuild=-1;u.studying=false;
        }else if(u.buildKey>=0){
            if(esc||dy){
                u.buildKey=-1;u.overwriteBuild=-1;esc=false;dy=0;
            }else if(dx){
                const int end=2*flight::TalentBuilds::Count+int(all!=0);
                u.buildKey=(u.buildKey+dx+end)%end;
                u.overwriteBuild=-1;dx=0;
            }else if((moved&&!u.key.IsGamepadKey())||(u.key.IsValid()&&!accept)){
                u.buildKey=-1;u.overwriteBuild=-1;
            }
        }
    }
    void tree()
    {
        backdrop();
        // Browsing a talent tree must not change the selected or suspended hero.
        int next=u.treeHero;
        if(u.key==EKeys::Tab||u.key==EKeys::Gamepad_FaceButton_Left)next=(next+1)%flight::NPilots;
        for(int i=0;i<flight::NPilots;++i)
            if(hit(864+72*i,110,64,78))next=i;
        if(u.back==Page::Halt)next=r.pilot;
        if(next!=u.treeHero){u.comparing=-1;u.studyLane=-1;u.treeHero=next;u.focus=0;u.sound=1;u.overwriteBuild=-1;}
        const int k=u.treeHero,all=p.talents[k],free=flight::points(p,k);
        if(age==0){u.heroSeals=false;u.comparing=-1;u.studyLane=-1;u.studying=false;u.studyBook=0;u.overwriteBuild=-1;u.buildKey=-1;}
        if(u.focus<0||u.focus>=flight::TraitCount)focus(0);
        const bool open=flight::canTrain(p,k);
        top(SKY_TEXT("Talents"),false);
        label(fr(flight::Pilots[k].name),446,155,36,pearl,0,388);
        if(u.back==Page::Halt){if(link(857,42,301,buildLabel()))openJournal();}
        else label(u.padHints?lang(TEXT("X    Change hero"),TEXT("X    Changer de héros")):SKY_TEXT("Tab    Changer de héros"),864,68,23,fog);
        label(open?SKY_TEXT("Points disponibles")+FString(TEXT("    "))+num(free):FString(SKY_TEXT("Héros verrouillé")),1500,68,25,open?jade:amber,1);
        for(int i=0;i<flight::NPilots;++i){
            const int x=864+72*i;
            const bool unlocked=flight::canTrain(p,i),on=i==k;
            const int available=flight::points(p,i);
            tablet(x,110,64,78,on?azure:deep,on||over(x,110,64,78)?amber:brass);
            atelierArt(i,x+3,120,58,58,.19f,.15f,.62f,.62f,unlocked?1.f:.52f);
            if(!unlocked){
                ring(x+50,165,5,amber,10,0,2);
                box(x+43,165,14,11,amber);
            }else if(available>0){
                diamond(x+52,120,15,jade);
                label(num(available),x+52,120,18,ink,.5f);
            }
            if(on)diamond(x+32,192,6,amber);
        }
        #include "HeroSeals.inl"
        if(open)label(lang(TEXT("10 points per hero   •   Pick a path in each branch   •   Final talents cost 2"),TEXT("10 points par héros   •   Une voie par branche   •   Talents finaux à 2 points")),91,261,24,pearl,0,1010);
        else label(fr(flight::Unlock[k])+SKY_TEXT("   •   Ou 80 éliminations en coop pour apprendre."),91,261,24,amber,0,1010);
        int target=flight::Ranks[9];
        for(int goal:flight::Ranks)if(p.mastery[k]<goal){target=goal;break;}
        label(num(p.mastery[k])+TEXT("   /   ")+num(target),1503,255,24,pearl,1);
        gauge(1160,281,343,5,FMath::Min(target,p.mastery[k]),target,jade);
        // A switch from the comparison starts the next hero on their
        // own school. Resolve the lane before using it in a bit mask.
        if(u.comparing>=0&&(u.studyLane<0||k!=(u.comparing/3)%flight::NPilots))u.comparing=-1;
        navigateBuilds(open,all);
        const bool presets=u.buildKey>=0;
        const bool commitBuild=presets&&accept;
        if(presets)accept=false;
        if(u.comparing<0){
            for(int lane=0;lane<3;++lane){
                const auto key=lane==0?EKeys::One:lane==1?EKeys::Two:EKeys::Three;
                if(hit(78,342+lane*128,216,104)||u.key==key)focus(lane);
            }
            if(dx&&u.focus<3)focus((u.focus+dx+3)%3);
            if(u.studyLane!=u.focus%3){u.studyLane=u.focus%3;u.studyBook=flight::school(all,u.studyLane);}
            if(click&&over(310,363,751,415)){u.studying=true;u.studyX=mx;u.studyPressed=-1;}
            if(u.studying&&FMath::Abs(mx-u.studyX)>58){
                u.studyBook=(u.studyBook+(mx>u.studyX?2:1))%3;u.studying=false;u.sound=1;
            }
            const bool prior=u.key==EKeys::Q||u.key==EKeys::Gamepad_LeftShoulder;
            if(prior||u.key==EKeys::E||u.key==EKeys::Gamepad_RightShoulder)u.studyBook=(u.studyBook+(prior?2:1))%3;
            const TCHAR* books[]={lang(TEXT("I    Origins"),TEXT("I    Origines")),lang(TEXT("II    Dawn"),TEXT("II    Aube")),lang(TEXT("III    Dusk"),TEXT("III    Crépuscule"))};
            for(int i=0;i<3;++i){
                const float x=318+245*i;
                if(hit(x,298,234,46))u.studyBook=i;
                const bool current=u.studyBook==i;
                tablet(x,298,234,46,current?azure:deep,current?amber:over(x,298,234,46)?jade:brass);
                label(books[i],x+117,320,22,current?amber:pearl,.5f,196);
                if((all&(1<<u.studyLane))&&i==flight::school(all,u.studyLane))diamond(x+15,321,5,jade);
            }
        }
        const int book=u.studyBook;
        const bool elsewhere=(all&(1<<u.studyLane))&&book!=flight::school(all,u.studyLane);
        const int mask=elsewhere?all&~(flight::branchBits(u.studyLane)|flight::schoolBits(u.studyLane,3)):all;
        auto node=[&](int id)->const flight::Text&{
            if(!book)return flight::traitText(k,id);
            return flight::lessonText(flight::lesson(k,flight::catalyst(id%3,book),id/3),useEnglish);
        };
        auto nameOf=[&](int id){return book?FString(UTF8_TO_TCHAR(node(id).name)):fr(node(id).name);};
        auto description=[&](int id){
            if(book){
                const FString triggers[]={lang(TEXT("Weapon Critical Strike"),TEXT("Coup critique d’arme")),
                    lang(TEXT("Every 6th kill"),TEXT("Chaque 6e élimination")),lang(TEXT("Dodge"),TEXT("Esquive")),
                    lang(TEXT("When hit"),TEXT("Coup subi")),fr(flight::Powers[k].name),fr(flight::Skills[k].name)};
                const int event=flight::catalyst(id%3,book),rule=flight::lesson(k,event,id/3);
                FString text=UTF8_TO_TCHAR(node(id).desc);
                text.ReplaceInline(TEXT("{n}"),*measure(flight::lessonMagnitude(rule,event,id/3)));
                text=bindActions(text,k);
                FString trigger=triggers[event];
                if(flight::SchoolRule::area(rule)){
                    trigger+=event==0?lang(TEXT(" · around the target"),TEXT(" · autour de la cible")):
                        event==1?lang(TEXT(" · around the slain enemy"),TEXT(" · autour de la victime")):
                                 lang(TEXT(" · around you"),TEXT(" · autour de vous"));
                }
                return trigger+TEXT("   •   ")+text;
            }
            if(id<12)return fr(node(id).desc);
            return FString(lang(TEXT("Start at rank I. "),TEXT("Départ au rang I. ")))+artDescription(k,flight::seedArt(id),1);
        };
        if(u.comparing>=0){
            int branch=u.comparing%3;
            if(book){
                FString test=lang(TEXT("One trigger   •   40% HP   •   4 Shield   •   Cooldowns running   •   3 enemies"),
                                  TEXT("Un déclenchement   •   40 % de PV   •   4 de Bouclier   •   Recharges en cours   •   3 ennemis"));
                if(k==2||k==7)test+=lang(TEXT(", one marked"),TEXT(" dont un marqué"));
                if(k==4)test+=lang(TEXT(", one burning"),TEXT(" dont un en feu"));
                label(test,800,321,24,jade,.5f,1402);
            }else label(lang(TEXT("Training dummy   •   6 s   •   40% health   •   no gear"),TEXT("Mannequin   •   6 s   •   40 % de vie   •   sans équipement")),800,321,24,jade,.5f,1190);
            int symbols[2]{};
            for(int i=0;i<2;++i){
                const float x=91+i*722;
                const int leaf=branch+(u.comparing>=3*flight::NPilots?15:6)+i*3;
                const auto& t=u.testPaths[i];
                const Color co=i?jade:amber;
                tablet(x,356,696,412,deep,co);
                label(nameOf(branch)+TEXT("   /   ")+nameOf(flight::prerequisite(leaf)),x+40,398,23,fog,0,614);
                choiceSeal(x+74,466,32,talentMark(k,book,leaf),k,co);
                title(nameOf(leaf),x+132,463,36,co,0,526);
                const FString rule=description(leaf);
                symbols[i]=terms(rule,k);
                studyText(rule,leaf,1,x+39,520,23,614,88,pearl);
                line({x+40,616},{x+654,616},brass,1);
                if(book){
                    label(lang(TEXT("All three talents"),TEXT("Total des trois talents")),x+39,643,19,fog,0,614);
                    const FString outputText=schoolResult(k,u.samples[i]);
                    symbols[i]|=terms(outputText,k);
                    studyText(outputText,leaf,2,x+39,678,24,614,77,co);
                    continue;
                }
                label(num(t.damage)+lang(TEXT(" damage"),TEXT(" dégâts")),x+39,651,28,co,0,266);
                label(num(t.heal)+lang(TEXT(" HP"),TEXT(" PV")),x+339,651,24,pearl,0,130);
                label(num(t.shield)+lang(TEXT(" shield"),TEXT(" bouclier")),x+650,651,24,pearl,1,185);
                label(lang(TEXT("Burn  "),TEXT("Brûlure  "))+decimal(t.fire/60.f)+TEXT(" s     •     ")+lang(TEXT("Chill  "),TEXT("Givre  "))+decimal(t.chill/60.f)+TEXT(" s     •     ")+lang(TEXT("Mark  "),TEXT("Marque  "))+decimal(t.marks/60.f)+TEXT(" s"),x+39,718,22,fog,0,618);
            }
            const bool definition=studyTerms(30+u.comparing,symbols[0]|symbols[1]);
            if(!definition&&book)label(lang(TEXT("Targets at 0.75, 2.5 and 4.5 m from the centre"),
                               TEXT("Cibles à 0,75, 2,5 et 4,5 m du centre")),1110,833,21,fog,.5f,756);
            else if(!definition)label(lang(TEXT("Trial only. Multi-target and team bonuses vary in combat."),TEXT("Essai gratuit. Les effets de groupe et de zone varient en combat.")),1110,833,21,fog,.5f,756);
            if(link(324,810,385,shortcut(TEXT("F"),TEXT("Y"),lang(TEXT("Return to talents"),TEXT("Revoir les talents"))))||back()||u.key==EKeys::F||u.key==EKeys::Gamepad_FaceButton_Top)u.comparing=-1;
            return;
        }
        // One full tree at a time. Moving down follows a prerequisite;
        // horizontal navigation always compares peers at the same depth.
        if(u.focus<0||u.focus>=flight::TraitCount)focus(0);
        const int order[]={0,3,12,6,9,15,18};
        auto row=[&](){int i=0;while(i<6&&order[i]!=u.focus-u.focus%3)++i;return i;};
        if(dx){
            const int n=row();
            if(n){
                const int start=n<3?1:3,len=n<3?2:4;
                focus(order[start+(n-start+dx+len)%len]+u.focus%3);
            }
        }
        if(dy<0&&u.focus>=3)focus(flight::prerequisite(u.focus));
        if(dy>0&&!flight::finalTrait(u.focus)){
            const int left=u.focus+3;
            const int right=flight::rival(left);
            focus(mask&(1<<right)?right:left);
        }
        auto ready=[&](int i){return open&&!elsewhere&&free>=flight::traitCost(i)&&!(mask&(1<<i))&&flight::legalTree(mask|(1<<i));};
        const int branch=u.focus%3;
        for(int i=0;i<3;++i){
            const float y=342+i*128;
            const bool on=branch==i;
            const Color hue=on?gilding:over(78,y,216,104)?pearl:fog;
            tablet(78,y,216,104,on?azure:deep,on?amber:brass);
            label(num(i+1),103,y+24,17,hue,.5f);
            if(i==0)weapon(186,y+33,19,k,hue);
            else if(i==1)crest(186,y+33,19,hue);
            else star(186,y+33,18,hue);
            label(i==0?lang(TEXT("Weapon"),TEXT("Arme")):i==1?lang(TEXT("Survival"),TEXT("Survie")):lang(TEXT("Power"),TEXT("Pouvoir")),186,y+65,23,hue,.5f,190);
            int paid=0;
            for(int off:order)if(all&(1<<(off+i)))paid+=flight::traitCost(off+i);
            for(int j=0;j<4;++j)diamond(159+j*18,y+88,4.5f,j<paid?jade:steel);
            if(flight::sealedBranch(all,i))star(237,y+87,8,amber);
            if(on)diamond(294,y+52,7,gilding);
        }
        auto spot=[](int n){
            if(!n)return FVector2D(681,403);
            if(n<3)return FVector2D(n==1?490:872,535);
            return FVector2D(396+(n-3)*178+(n>4?36:0),691);
        };
        auto width=[](int n){return !n?290.f:n<3?264.f:166.f;};
        for(int n=1;n<7;++n){
            const auto a=spot(n<3?0:n<5?1:2),b=spot(n);
            const float y=(a.Y+b.Y)*.5f;
            const int i=order[n]+branch;
            const bool lit=mask&(1<<i);
            const auto col=lit?jade:ready(i)?amber:steel;
            line(a,{a.X,y},col,lit?3:1.5f);
            line({a.X,y},{b.X,y},col,lit?3:1.5f);
            line({b.X,y},b,col,lit?3:1.5f);
            diamond(b.X,y,5,col);
        }
        for(int n=0;n<3;++n){
            const auto a=spot(n);
            const float y=(a.Y+spot(!n?1:n==1?3:5).Y)*.5f;
            tablet(a.X-26,y-15,52,30,deep,brass);
            label(lang(TEXT("OR"),TEXT("OU")),a.X,y,16,amber,.5f);
        }
        for(int n=0;n<7;++n){
            const int i=order[n]+branch;
            const auto xy=spot(n);
            const float x=xy.X,y=xy.Y,w=width(n),h=n>=3?132.f:88.f;
            const bool owned=(mask&(1<<i))!=0;
            if((moved||click)&&over(x-w*.5f,y-h*.5f,w,h))focus(i);
            const bool on=u.focus==i;
            const int parent=flight::prerequisite(i);
            const bool rival=n&&((mask&(1<<flight::rival(i)))||
                (parent>=3&&(mask&(1<<flight::rival(parent)))));
            Color co=owned?jade:ready(i)?gilding:rival?opacity(fog,.66f):fog;
            tablet(x-w*.5f,y-h*.5f,w,h,on||owned?azure:deep,on?gilding:owned?jade:rival?steel:brass);
            if(on)diamond(x,y-h*.5f,6,gilding);
            if(n>=3){
                choiceSeal(x,y-31,19,talentMark(k,book,i),k,co);
                const auto name=nameOf(i);
                int space=-1;
                if(name.Len()>12)name.FindChar(' ',space);
                if(space>0){
                    label(name.Left(space),x,y+4,20,co,.5f,w-13);
                    label(name.Mid(space+1),x,y+25,20,co,.5f,w-13);
                }else label(name,x,y+12,21,co,.5f,w-14);
                for(int side:{-1,1})diamond(x+side*8,y+49,5,co);
            }else{
                if(n||book)choiceSeal(x,y-15,19,talentMark(k,book,i),k,co);
                else if(branch==1)crest(x,y-16,21,co);
                else if(branch==2)star(x,y-16,20,co);
                else weapon(x,y-16,21,k,co);
                label(nameOf(i),x,y+21,22,co,.5f,w-18);
            }
            if(owned){
                const float ax=x+w*.5f-19,ay=y-h*.5f+19;
                line({ax-7,ay},{ax-2,ay+5},jade,2.5f);
                line({ax-2,ay+5},{ax+7,ay-5},jade,2.5f);
            }
            if(hit(x-w*.5f,y-h*.5f,w,h))u.studyPressed=i;
            if(on&&(accept||(u.studying&&!u.heldMouse&&!click&&u.studyPressed==i&&over(x-w*.5f,y-h*.5f,w,h)))){
                if(ready(i))request(Action::Train,book*32+i);else u.sound=3;
            }
        }
        if(!u.heldMouse&&!click)u.studying=false;
        label(shortcut(TEXT("Q / E"),TEXT("LB / RB"),lang(TEXT("Browse schools"),TEXT("Changer d’école"))),615,68,20,fog,.5f,405);
        if(open&&(all&(1<<branch))&&(link(78,718,216,u.padHints?lang(TEXT("LT   Refund branch"),TEXT("LT   Rendre les points")):
            lang(TEXT("Refund branch"),TEXT("Rendre les points")))||u.key==EKeys::BackSpace||u.key==EKeys::Gamepad_LeftTrigger))request(Action::Train,96+branch);
        const int id=u.focus,prev=flight::prerequisite(id),other=flight::rival(id);
        const int pathRival=prev>=3?flight::rival(prev):-1;
        const int lockedBy=pathRival>=0&&(mask&(1<<pathRival))?pathRival:other;
        const bool acquired=mask&(1<<id),exclusive=lockedBy>=0&&(mask&(1<<lockedBy)),missing=prev>=0&&!(mask&(1<<prev));
        const Color accent=acquired?jade:amber;
        tablet(1080,310,425,464,deep,brass);
        title(nameOf(id),1292,358,34,accent,.5f,365);
        const FString detail=description(id);
        const int tags=terms(detail,k);
        label(id<3?lang(TEXT("First talent"),TEXT("Premier talent")):!flight::finalTrait(id)?lang(TEXT("Path   •   1 point"),TEXT("Voie   •   1 point")):lang(TEXT("Final choice   •   2 points"),TEXT("Choix final   •   2 points")),
            tags?1106:1292,411,21,fog,tags?0.f:.5f,tags?220:375);
        studyText(detail,id,0,1110,450,22,362,101,pearl);
        FString extra;
        if(id>=3)extra=exclusive?lang(TEXT("Already chose  "),TEXT("Déjà choisi   "))+nameOf(lockedBy):
            lang(TEXT("Requires  "),TEXT("Requiert  "))+nameOf(prev);
        const bool definedTerm=!presets&&studyTerms(id,tags);
        FString keys;
        if(tags&Roll)keys+=bind(Dash)+lang(TEXT("  Dodge   "),TEXT("  Esquive   "));
        if((tags&TechniqueSign)||detail.Contains(fr(flight::Skills[k].name)))keys+=shiftKey()+TEXT("  ")+fr(flight::Skills[k].name);
        else if((tags&Spell)||detail.Contains(fr(flight::Powers[k].name))||(k==3&&(tags&BlinkSign)))keys+=bind(Power)+TEXT("  ")+fr(flight::Powers[k].name);
        if(!keys.IsEmpty())label(keys,1292,571,18,jade,.5f,368);
        label(extra,1292,617,22,fog,.5f,370);
        FString status;
        if(!open)status=SKY_TEXT("Héros verrouillé");
        else if(elsewhere||exclusive)status=lang(TEXT("Refund this branch to switch"),TEXT("Remboursez cette branche"));
        else if(acquired)status=SKY_TEXT("Acquis");
        else if(!missing){
            if(flight::finalTrait(id))status=ready(id)?lang(TEXT("Learn   •   2 points"),TEXT("Apprendre   •   2 points")):
                lang(TEXT("2 points needed"),TEXT("2 points requis"));
            else status=ready(id)?SKY_TEXT("Apprendre   •   1 point"):SKY_TEXT("1 point requis");
        }
        label((!presets&&u.padHints&&ready(id)?FString(TEXT("A   ")):FString())+status,1292,667,22,accent,.5f,370);
        if(link(1102,701,381,shortcut(TEXT("F"),TEXT("Y"),lang(TEXT("Compare both endings"),TEXT("Comparer les deux fins"))))||u.key==EKeys::F||u.key==EKeys::Gamepad_FaceButton_Top){
            auto scratch=MakeUnique<flight::Run>();
            u.comparing=k*3+id%3+(id>=12?3*flight::NPilots:0);
            for(int i=0;i<2;++i){
                const int leaf=(id>=12?15:6)+id%3+3*i;
                if(book)u.samples[i]=flight::sampleSchool(*scratch,k,leaf,book);
                else u.testPaths[i]=flight::study(*scratch,k,leaf);
            }
        }
        if(u.time>u.overwriteUntil)u.overwriteBuild=-1;
        if(open)label(shortcut(TEXT("V"),TEXT("LS"),lang(TEXT("Presets"),TEXT("Favoris"))),
            186,787,20,presets?gilding:jade,.5f,210);
        if(!definedTerm){
            int previewBuild=-1;
            for(int i=0;i<flight::TalentBuilds::Count;++i){
                const float x=311+i*269.f;
                const int treeMask=u.builds.mask[k][i];
                const bool active=treeMask&&all==treeMask;
                const bool available=u.builds.available(p,k,i);
                const bool replace=u.overwriteBuild==i;
                const bool hot=over(x,810,150,49);
                const bool apply=u.buildKey==2*i,store=u.buildKey==2*i+1;
                if(treeMask&&(presets?(apply||store):hot))previewBuild=i;
                const TCHAR* name=active?lang(TEXT("Active"),TEXT("Actif")):available?lang(TEXT("Apply"),TEXT("Appliquer")):
                    treeMask?lang(TEXT("Locked"),TEXT("Bloqué")):lang(TEXT("Empty"),TEXT("Vide"));
                tablet(x,810,150,49,active?azure:deep,apply?gilding:active?jade:available&&hot?amber:brass);
                if(apply)diamond(x+75,859,6,gilding);
                label(num(i+1)+TEXT("    ")+name,x+75,834,20,active?jade:available?pearl:fog,.5f,136);
                if(((hot&&click)||(commitBuild&&apply))&&available&&!active){
                    request(Action::Train,103+i);
                    u.studyLane=-1;u.overwriteBuild=-1;
                }
                const bool writable=open&&all&&!active;
                tablet(x+150,810,106,49,deep,store?gilding:replace?amber:writable&&over(x+150,810,106,49)?jade:brass);
                if(store)diamond(x+203,859,6,gilding);
                label(replace?lang(TEXT("Replace?"),TEXT("Écraser ?")):lang(TEXT("Save"),TEXT("Sauver")),x+203,834,20,replace?amber:writable?pearl:fog,.5f,96);
                if(writable&&(hit(x+150,810,106,49)||(commitBuild&&store))){
                    if(treeMask&&!replace){u.overwriteBuild=i;u.overwriteUntil=u.time+4;}
                    else{request(Action::Train,100+i);u.overwriteBuild=-1;}
                }
            }
            if(presets)label(u.padHints?
                lang(TEXT("← / →   Browse    •    A   Select"),TEXT("← / →   Parcourir    •    A   Valider")):
                lang(TEXT("← / →   Browse    •    Enter   Select"),TEXT("← / →   Parcourir    •    Entrée   Valider")),
                709,882,19,gilding,.5f,756);
            if(previewBuild>=0){
                const int saved=u.builds.mask[k][previewBuild];
                FString caption=num(flight::traitSpent(saved))+TEXT(" / ")+num(flight::traitSpent(all)+free)+lang(TEXT(" points    •    Schools"),TEXT(" points    •    Écoles"));
                for(int lane=0;lane<3;++lane){
                    const TCHAR* codes[]={lang(TEXT("Origins"),TEXT("Origines")),lang(TEXT("Dawn"),TEXT("Aube")),lang(TEXT("Dusk"),TEXT("Crépuscule"))};
                    caption+=TEXT("    ");caption+=(saved&(1<<lane))?codes[flight::school(saved,lane)]:TEXT("–");
                }
                label(caption,717,785,19,jade,.5f,777);
            }else if(u.back==Page::Lobby||u.back==Page::Company)preparationNote();
            else label(SKY_TEXT("Nouvelles parties solo et coop. Talents conservés à la reprise."),711,785,19,fog,.5f,773);
        }
        if(open&&all){
            const bool reset=u.buildKey==2*flight::TalentBuilds::Count;
            const auto caption=u.padHints?lang(TEXT("Reset all for free"),TEXT("Tout redistribuer gratuitement")):SKY_TEXT("R   Redistribuer gratuitement");
            actionFace(1124,810,385,49,caption,reset||over(1124,810,385,49),jade);
            if(reset)diamond(1316,859,6,gilding);
            if(hit(1124,810,385,49)||u.key==EKeys::R||(reset&&commitBuild)){
                u.buildKey=-1;u.overwriteBuild=-1;
                request(Action::Train,flight::RefundTraits);
            }
        }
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
