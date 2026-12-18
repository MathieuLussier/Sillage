// FOrchestre. A listener observes transitions, never triggers a game event.
    int fenCursor[2]{},heardStage[5]{},heardPlan=-1;
    uint32 heardSeed=0;
    float fenGoal[3]{},fenLevel[3]{},wildlifeDelay=3;
    bool thunder=false;
    void FenListen(const flight::Run& r,bool on,float dt){
        for(float& goal:fenGoal)goal=0;
        if(!on){heardPlan=-1;return;}
        const auto& a=r.act;
        const bool start=heardPlan!=a.plan||heardSeed!=r.seed;
        heardPlan=a.plan;heardSeed=r.seed;
        const int sector=flight::fenSector(r),sky=flight::fenWeather(r);
        const bool strike=flight::fenThunder(r)>.7f;
        if(!start&&strike&&!thunder)Fire(69,.95f,sector==flight::Abbey?.42f:.87f,.21f);
        thunder=strike;
        int nearby=0;
        bool duel=false;
        for(int i=0;i<r.nEnemies;++i){
            const auto& e=r.enemies[i];
            if(FMath::Square(e.p.x-r.p.x)+FMath::Square(e.p.y-r.p.y)<196){
                nearby++;
                if(e.type>=15)duel=true;
            }
        }
        for(int j=0;j<flight::encounterCount(a);++j){
            const int stage=flight::encounterStage(a,j);
            if(!start&&stage&&stage!=heardStage[j]){
                const auto p=flight::encounterPoint(a,j);
                const float d=FMath::Sqrt(FMath::Square(p.x-r.p.x)+FMath::Square(p.y-r.p.y));
                const float gain=1-FMath::SmoothStep(7.f,29.f,d);
                const int kind=flight::encounterKind(a,j);
                if(stage>=6||!heardStage[j]||kind==flight::DrownedBell)Fire(stage==6?77:stage==7?78:kind==flight::DrownedBell?75:76,1,gain,(p.y-r.p.y)/15);
            }
            heardStage[j]=stage;
        }
        const float veil=sector==flight::Abbey?.23f:duel?.57f:1.f;
        fenGoal[0]=(sky==flight::Tempest?.28f:sky==flight::Drizzle?.149f:0)*veil;
        fenGoal[1]=(sector==flight::Weald?.18f:sector==flight::Peat?.135f:.064f)*veil*(sky==flight::Tempest?.22f:1.f);
        fenGoal[2]=duel?.37f:nearby>=8?.25f:nearby>=4?.13f:0;
        if(start)wildlifeDelay=3.f;
        if((wildlifeDelay-=dt)<=0){
            constexpr int calls[]={73,72,70,71,73,76};
            const auto stamp=uint32(r.seconds)*397u+r.seed;
            wildlifeDelay=5.2f+(stamp%41)*.13f;
            const float pan=(int((stamp>>8)%17)-8)*.08f;
            if(nearby<4&&!duel)Fire(calls[sector],.92f+.019f*(stamp%9),.77f,pan);
        }
    }
    void FenMix(float& l,float& rr,float fx,float music,const int16* const* pcm,const int* lengths,const int* active,int count){
        for(int k=0;k<3;++k)fenLevel[k]+=(fenGoal[k]-fenLevel[k])*.000083f;
        for(int k=0;k<2;++k)if(fenLevel[k]>.0001f){
            int& pos=fenCursor[k];
            const float gain=fx*fenLevel[k]*FusionGain;
            l+=pcm[79+k][pos*2]*gain;rr+=pcm[79+k][pos*2+1]*gain;
            if(++pos==lengths[79+k])pos=0;
        }
        // Derive drum phase from each track during crossfades and backtracking.
        constexpr int bpm[]={86,112,103,124,136,96,78,75,128};
        static_assert(UE_ARRAY_COUNT(bpm)==FActMusic::Finale);
        if(fenLevel[2]>.0001f)for(int j=0;j<count;++j){
            const int k=active[j];
            if(k>=FActMusic::Finale)continue;
            const int pos=int((int64(score.cursor[k])*bpm[k]/120)%lengths[81])*2;
            const float gain=music*fenLevel[2]*score.weight[k]*FusionGain;
            l+=pcm[81][pos]*gain;rr+=pcm[81][pos+1]*gain;
        }
    }
