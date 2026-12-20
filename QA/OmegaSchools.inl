// Isolated nodes exercise both sides of each condition. Legal full trees and
// purchases are covered separately by Disciplines and ActTour.
static bool similar(float a,float b){return std::abs(a-b)<.003f;}
static void lessons(){
    int count=0,types[21]={};
    for(int hero=0;hero<NPilots;++hero)for(int event=0;event<6;++event)for(int d=0;d<7;++d){
        const int id=lesson(hero,event,d);
        CHECK(id>=0&&id<=20&&(id!=15||(hero==8&&event!=0)));
        const int units[]={2,3,5,5,3,5,5};
        const int base=units[d]-(event==0)+(event>=4);
        const float v=base*(id==4||id==10?.25f:id==9?.12f:id==11?.2f:id==15?.1f:id==20?.15f:1.f);
        CHECK(similar(lessonMagnitude(id,event,d),v));
        ++types[id];++count;
        for(int state=0;state<2;++state){
            auto& r=fresh(hero);
            const int lane=event/2;
            r.talents=schoolBits(lane,event%2+1)|(1<<(d*3+lane));
            r.power.cooldown=r.skill.cooldown=r.dashCD=20;
            r.hp=r.maxHp*(state?.5f:.4f);r.shield=state?3.f:0.f;
            const float hp=r.hp,shield=r.shield;
            const float radius=id==16?4.f:v;
            auto& first=dummy(radius-.2f);
            auto& out=dummy(id==19?30.f:radius+.6f);
            if(id==7||id==13)dummy(0,.5f).type=15;
            if(id==12){
                first.burn=8;out.burn=1;
                if(!state)for(int i=0;i<4;++i)dummy(0,.15f*i).burn=1;
                else first.burn=0;
            }
            if(id==14){first.mark=state?0.f:1.f;out.mark=1;}
            if(id==15)r.skill.minions[0]={r.p,{1,0},7,1};
            if(id==19)for(int i=1;i<base;++i)dummy(0,.2f*i);
            applySchool(r,event^1,r.p); // other school on the very same lane
            CHECK(!r.nFx&&r.hp==hp&&r.shield==shield&&r.power.cooldown==20&&
                r.skill.cooldown==20&&r.dashCD==20&&r.frenzy==0&&active(r)==(id==15));
            applySchool(r,event,r.p);
            CHECK(out.hp==out.maxHp&&len2(out.vel)==0&&out.chill==0&&
                out.mark==(id==14?1.f:0.f)&&out.burn==(id==12?1.f:0.f));
            switch(id){
            case 0:CHECK(r.shield==shield+v);break;
            case 1:CHECK(first.burn==3);break;
            case 2:CHECK(first.mark==3);break;
            case 3:CHECK(first.chill==2);break;
            case 4:CHECK(similar(20-r.power.cooldown,v));break;
            case 5:CHECK(first.burn==(state?3:0)&&r.shield==(state?shield:v));break;
            case 6:CHECK(similar(r.hp-hp,state?0.f:v)&&r.frenzy==state);break;
            case 7:CHECK(first.vel.x<0&&len2(r.enemies[2].vel)==0&&first.mark==0);break;
            case 8:CHECK(first.chill==2&&r.shield==(state?shield:v));break;
            case 9:CHECK(similar(20-r.dashCD,v));break;
            case 10:CHECK(similar(20-r.skill.cooldown,v));break;
            case 11:CHECK(similar(r.frenzy,v));break;
            case 12:
                CHECK(similar(r.hp-hp,state?0.f:3.f)&&first.burn==(state?0:8));
                if(!state)CHECK(r.enemies[4].burn==6);
                break;
            case 13:CHECK(first.vel.x>0&&len2(r.enemies[2].vel)==0&&first.maxHp-first.hp==28);break;
            case 14:CHECK(first.maxHp-first.hp==(state?0:54));break;
            case 15:CHECK(active(r)==2&&r.skill.minions[1].life==4&&similar(r.skill.minions[0].wait,1-v));break;
            case 16:CHECK(r.shield==shield+v&&first.maxHp-first.hp==r.shield);break;
            case 17:CHECK(first.mark==3&&r.dashCD==19.5f);break;
            case 18:CHECK(r.frenzy==1-state&&r.shield==(state?shield:v));break;
            case 19:{
                int chains=0;
                for(int i=0;i<r.nFx;++i)chains+=r.fx[i].kind==Chain;
                CHECK(chains==base&&similar(r.dealt,base*18.f));break;
            }
            case 20:CHECK(similar(20-r.skill.cooldown,v)&&similar(20-r.power.cooldown,v));break;
            }
        }
    }
    CHECK(count==378);for(int uses:types)CHECK(uses>0);
    std::puts("PASS 378 school assignments x 2 states, sibling exclusions, 21 distinct effects");
}
// Exercise a legal path as a whole. A diagnostic copy omits one node
// without reallocating its point. Compare final state, never animation count.
static std::array<float,32> course(int hero,int event,int tree,int state){
    auto& r=fresh(hero);
    r.talents=tree;
    r.hp=r.maxHp*((state&1)?.35f:.85f);
    r.shield=(state&2)?7.f:0.f;
    r.power.cooldown=r.skill.cooldown=r.dashCD=12;
    const float anchor=event<2?7.f:0.f;
    for(float offset:{.4f,2.3f,4.4f,5.8f}){
        auto& foe=dummy(anchor+offset);
        if(state&4)foe.mark=2;
        if(state&8)foe.burn=2;
    }
    applySchool(r,event,r.p+V{anchor,0});
    std::array<float,32> result{r.hp,r.shield,r.frenzy,r.dashCD,r.power.cooldown,r.skill.cooldown,float(active(r)),r.dealt};
    int j=8;
    for(int i=0;i<4;++i){
        const auto& foe=r.enemies[i];
        for(float x:{foe.hp,foe.mark,foe.burn,foe.chill,foe.vel.x,foe.vel.y})result[j++]=x;
    }
    return result;
}
static void pathsOfStudy(){
    int missing=0,paths=0,repeated=0;
    for(int hero=0;hero<NPilots;++hero)for(int event=0;event<6;++event){
        const int lane=event/2;
        int seen=0;
        for(int d=0;d<7;++d){
            const int id=lesson(hero,event,d);
            CHECK(id>=0&&id<21&&!(seen&(1<<id)));
            seen|=1<<id;
            CHECK((id!=15||(hero==8&&event!=0&&event!=4))&&(id!=19||hero==3));
            CHECK((id!=1&&id!=5&&id!=12)||hero==4);
            CHECK((id!=3&&id!=8)||hero==6);
            CHECK((id!=2&&id!=14&&id!=17)||hero==2||hero==7);
        }
        for(int end:{2,3,5,6}){
            const int parent=end<4?1:4;
            int mask=schoolBits(lane,1+event%2);
            for(int d:{0,parent,end})mask|=1<<(3*d+lane);
            CHECK(legalTree(mask)&&traitSpent(mask)<=MaxTraining);
            const int adjacent=rival(end*3+lane);
            const int other=mask^(1<<(3*end+lane))^(1<<adjacent);
            CHECK(legalTree(other)&&traitSpent(other)==traitSpent(mask));
            int visible=0;
            bool distinct=false;
            for(int state=0;state<16;++state){
                const auto full=course(hero,event,mask,state);
                if(full!=course(hero,event,other,state))distinct=true;
                for(int d:{0,parent,end}){
                    const int cut=mask^(1<<(3*d+lane));
                    if(full!=course(hero,event,cut,state))visible|=1<<d;
                }
            }
            for(int d:{0,parent,end})if(!(visible&(1<<d))){
                std::printf("INVISIBLE %d %d %d %d %d %d %d\n",hero,event,end,d,
                    lesson(hero,event,0),lesson(hero,event,parent),lesson(hero,event,end));
                ++missing;
            }
            if(!distinct)++repeated;
            ++paths;
        }
    }
    std::printf("Schools: %d paths, %d contributions, %d invisible, %d indistinguishable endings\n",
        paths,paths*3,missing,repeated);
    CHECK(paths==216&&!missing&&!repeated);
}

static void lessonPairs(){
    int same[6]={},repeated=0;
    for(int h=0;h<9;++h)for(int event=0;event<6;++event)for(int d:{2,5}){
        const int book=1+event%2,node=d*3+event/2;
        const auto left=sampleSchool(run,h,node,book);
        CHECK(run.talents==int(schoolBits(event/2,book)|(1<<(event/2))|(1<<prerequisite(node))|(1<<node)));
        CHECK(!run.kills&&run.nEnemies==3&&!run.casts&&!run.skill.uses);
        const V centre=run.enemies[0].p-V{.75f,0};
        for(int i=0;i<3;++i){
            const auto& e=run.enemies[i];
            CHECK(!buried(run,e));
            for(int j=-1;j<i;++j){
                const auto from=j<0?centre:run.enemies[j].p;
                CHECK(!crossesWall(run.act,from,e.p,.05f));
            }
        }
        CHECK(left.damage==int(run.dealt+.5f)&&left.shield==int(run.shield)-4&&left.raised==active(run));
        const auto right=sampleSchool(run,h,rival(node),book);
        CHECK(left==sampleSchool(run,h,node,book)&&left!=SchoolSample{}&&right!=SchoolSample{});
        if(left==right){
            std::printf("IDENTICAL H%d event %d depth %d rules %d/%d\n",h,event,d,lesson(h,event,d),lesson(h,event,d+1));
            ++repeated;
        }
        const auto a=study(run,h,node,book),b=study(run,h,node+3,book);
        if(a.damage==b.damage&&a.shield==b.shield&&a.heal==b.heal&&a.marks==b.marks&&a.chill==b.chill&&a.fire==b.fire)++same[event];
    }
    std::printf("Training dummy: %d criticals, %d kills, %d dodges, %d hits, %d powers, %d techniques give identical results out of 18 pairs each.\n",same[0],same[1],same[2],same[3],same[4],same[5]);
    std::printf("School samples: %d identical outcomes out of 108 pairs.\n",repeated);
    CHECK(!repeated);
}

// Keep the common discount on the Power, then require the hero's own
// action to advance the Technique. Isolate casts from regular decay.
static void firstPower(){
    int tests=0,errors=0;
    auto expect=[&](int hero,float expected,const char* situation){
        const float actual=10-run.skill.cooldown;
        if(!similar(actual,expected)){
            std::printf("TECHNIQUE H%d %s %.2f instead of %.2f\n",hero,situation,actual,expected);
            ++errors;
        }
        ++tests;
    };
    for(int enabled=0;enabled<2;++enabled){
        const float flag=float(enabled);
        auto prepare=[&](int hero){
            auto& r=fresh(hero);r.talents=enabled<<2;
            r.skill.cooldown=10;r.power.cooldown=0;
            CHECK(similar(powerDelay(r),Powers[hero].cooldown*(enabled?.92f:1.f)));
        };
        auto cast=[&](float distance=0){
            Input in{};in.hasTarget=true;in.target=run.p+V{distance,0};
            beginPower(run,in);
            CHECK(run.casts==1&&run.power.ticks==Powers[run.pilot].ticks);
        };
        auto beat=[&](int t){
            run.power.ticks=uint16_t(Powers[run.pilot].ticks-t);
            advancePower(run);
        };
        // Targets seen on an earlier volley count once, even across a miss.
        prepare(2);dummy(.5f);dummy(1);cast();
        beat(0);expect(2,0,"first");
        beat(24);expect(2,.3f*flag,"two repeats");
        run.enemies[0].p.x+=11;run.enemies[1].p.x+=11;dummy(1.5f);
        beat(48);expect(2,.3f*flag,"only new");
        run.enemies[0].p.x-=11;
        beat(72);beat(96);expect(2,.9f*flag,"three paid volleys");
        // Even a large cursor displacement can stop short at a wall.
        for(float range:{0.f,3.9f,4.f,5.f}){
            prepare(3);cast(range);
            CHECK(similar(std::sqrt(len2(run.p-run.power.focus)),range));
            expect(3,range>=4?1.5f*flag:0,"blink distance");
        }
        for(int mobile:{0,1}){
            prepare(4);run.path=mobile;cast();expect(4,0,"no pulse");
            beat(0);expect(4,.25f*flag,"inside");
            run.p.x+=9;beat(60);
            expect(4,(mobile?.5f:.25f)*flag,"outside or mobile");
            run.p.x-=9;
            for(int i:{120,180,240})beat(i);
            expect(4,(mobile?1.25f:1.f)*flag,"closing pulse");
        }
        auto arrow=[](V at,bool hostile=true){
            auto& s=run.shots[run.nShots++];s={};s.life=2;s.r=.15f;s.p=at;s.hostile=hostile;
        };
        prepare(6);cast();arrow(run.p,false);beat(0);expect(6,0,"friendly");
        arrow(run.p);arrow(run.p);beat(1);expect(6,0,"between waves");
        beat(45);expect(6,.5f*flag,"two interceptions");
        beat(90);expect(6,.5f*flag,"no interceptions");
        arrow(run.p);beat(135);expect(6,1.f*flag,"last wave");
        prepare(6);run.meta[18]=1;cast(7);arrow(run.p-V{2,0});beat(0);
        CHECK(!run.nShots);expect(6,0,"forge only");
        for(int marks=0;marks<=6;++marks){
            prepare(7);dummy(.3f);dummy(powerRadius(run)+1).mark=2;
            for(int i=0;i<marks;++i)dummy(.7f+.7f*i).mark=1;
            cast();beat(0);expect(7,.5f*lower(4,marks)*flag,"prior marks");
            beat(27);expect(7,.5f*lower(4,marks)*flag,"later pulse");
        }
        prepare(7);run.path=4;dummy(.2f);cast();beat(0);
        CHECK(run.enemies[0].mark>0);expect(7,0,"new Mark on cast");
        for(int bonus=0;bonus<2;++bonus)for(int alive=0;alive<=5;++alive){
            prepare(8);run.spec=bonus;
            const int count=bonus?5:3;
            for(int j=0;j<alive;++j)run.skill.minions[j].life=1;
            cast();CHECK(active(run)==higher(count,alive));
            expect(8,.4f*higher(0,count-alive)*flag,"raise vs refresh");
        }
    }
    std::printf("Six Power talents: %d checks, %d mismatches\n",tests,errors);
    CHECK(!errors);
}

// The second wave follows the new segment, including both endpoints.
static void afterimage(){
    for(int path=0;path<=1;++path){
        auto& r=fresh(3);r.path=path;
        const V origin=r.p;
        auto& startPoint=dummy(.2f);
        auto& firstHalf=dummy(4);
        auto& landing=dummy(8);
        auto& nextHalf=dummy(0,4);
        auto& moved=dummy(0,8);
        const int count=powerStats(r).beats;
        CHECK(count==1+path);
        const float damage=powerStats(r).damage;
        Input aim{};aim.hasTarget=true;aim.target=origin+V{8,0};
        beginPower(r,aim);
        CHECK(len2(r.p-aim.target)<.01f);
        advancePower(r);
        auto strikes=[&](const Enemy& e,int times){return similar(e.maxHp-e.hp,damage*times);};
        CHECK(strikes(startPoint,1)&&strikes(firstHalf,1)&&strikes(landing,1)&&strikes(moved,0)&&strikes(nextHalf,0));
        r.p=origin+V{0,8};
        for(int frame=1;frame<26;++frame)advancePower(r);
        CHECK(r.power.ticks==1&&strikes(startPoint,1)&&strikes(moved,0));
        advancePower(r);
        CHECK(!r.power.ticks&&strikes(startPoint,count)&&strikes(firstHalf,1)&&strikes(landing,1));
        CHECK(strikes(nextHalf,path)&&strikes(moved,path));
    }
    std::puts("PASS Astral Step and Afterimage, 27 ticks, both endpoints and the changing path");
}

static void powerReadouts(){
    for(int rank=0;rank<=3;++rank)for(int path=0;path<=4;++path)for(int talent=0;talent<=1;++talent){
        auto& r=fresh(1);
        r.path=path;r.talents=talent<<11;
        r.artRank(1)=uint8_t(rank);r.shield=rank*6.f;
        const float preview=powerStats(r).finish;
        Input aim{};aim.hasTarget=true;aim.target=r.p+V{6,0};
        beginPower(r,aim);
        CHECK(r.shield==(rank==3?6:0)+(path==4?20:0));
        r.shield=28; // receiving Shield after the cast cannot change what was spent
        CHECK(similar(powerStats(r).finish,preview));
        auto& foe=dummy(.1f);
        r.power.yaw=0;r.power.focus=r.p-V{14.55f,0};
        r.power.ticks=uint16_t(Powers[1].ticks-40);advancePower(r);
        // Ice path + final fire talent yields a distinct, separately owned fusion.
        const bool steam=path==1&&talent;
        CHECK(similar(r.powerDamage,preview)&&similar(foe.maxHp-foe.hp,preview+(steam?48:0)));
        CHECK(r.resonance.lock==(steam?96:0));
        fresh(4);r.path=path;r.talents=talent<<11;
        const auto paladin=powerStats(r);
        auto& other=dummy(.2f);
        beginPower(r,aim);r.power.ticks=uint16_t(Powers[4].ticks-240);
        advancePower(r);CHECK(similar(other.maxHp-other.hp,paladin.finish));
        fresh(8);r.path=path;r.blessed=talent?4.f:0.f;
        auto& target=dummy(.3f);
        r.skill.minions[0]={r.p,{1,0},4,0};
        const auto necro=powerStats(r);
        technique(r,{});CHECK(similar(target.maxHp-target.hp,necro.damage));
        r.blessed=0;
        CHECK(similar(necro.damage,powerStats(r).damage*(talent?1.6f:1.f)));
    }
    std::puts("PASS actual power hits vs preview, Shield at cast, final talents and blessed Skeletons");
}
