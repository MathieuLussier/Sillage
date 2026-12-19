// The talent mask follows the active seat. No saved skill replaces another.
void wardCircle(Run& r,float shield,float hp){
    for(int i=0;i<(group?4:1);++i){
        if(group&&!(group->connected&(1<<i)))continue;
        Run& h=group&&i!=group->current?group->heroes[i]:r;
        if(h.dead||len2(h.p-r.p)>25)continue;
        if(shield>0){protect(h,shield);emit(r,Spark,h.p,1);}
        if(hp<=0)continue;
        if(&h==&r)heal(r,hp);
        else{
            float gain=lower(hp,h.maxHp-h.hp);
            h.hp+=gain;
            group->scores[group->current].heals+=gain;
            emit(r,Heal,h.p,gain,{},{},i);
        }
    }
}
void dashDisciplines(Run& r){
    if(!r.talents)return;
    switch(r.pilot){
    case 0:
        if(r.talent(1)&&r.shield>0)decay(r.skill.cooldown,.6f);
        if(r.talent(10)&&r.shield<=0)heal(r,5);
        break;
    case 1:
        if(r.talent(10)&&r.shield>=10)decay(r.dashCD,.5f);
        break;
    case 2:
        if(r.talent(1))r.frenzy=higher(r.frenzy,.6f);
        if(r.talent(7))rime(r,r.p,4);
        if(r.talent(10))for(int i=-1;i<=1;++i)shoot(r,r.p,rot(r.dashDir,.2f*i)*-36,32,1.1f);
        break;
    case 3:if(r.talent(1))decay(r.power.cooldown,.4f);break;
    case 4:
        if(r.power.ticks&&r.talent(1))protect(r,4);
        if(r.power.ticks&&r.talent(10))wardCircle(r,0,4);
        break;
    case 5:if(r.talent(1)&&r.hp<r.maxHp*.5f)protect(r,3);break;
    case 6:
        if(r.talent(1)){
            emit(r,PowerWave,r.p,3);
            for(int i=0;i<r.nEnemies;++i){
                auto& e=r.enemies[i];
                if(e.hp<=0||len2(e.p-r.p)>9)continue;
                e.chill=higher(e.chill,1.5f);fuse(r,e);
            }
        }
        break;
    case 7:
        if(r.talent(1))markRing(r,r.p,3,2);
        if(r.talent(4)){
            int reaped=0;
            for(int j=0;j<r.nEnemies&&reaped<3;++j){
                const auto& e=r.enemies[j];
                if(e.hp>0&&e.mark>0&&len2(e.p-r.p)<=9)++reaped;
            }
            protect(r,2.f*reaped);
        }
        break;
    case 8:
        for(auto& pet:r.skill.minions)if(pet.life>0){
            if(r.talent(1))protect(r,1);
            if(r.talent(4))decay(pet.wait,.4f);
        }
        break;
    }
}
void castDiscipline(Run& r,V target){
    const int k=r.pilot;
    if(!r.talents)return;
    if(k==0){
        if(r.talent(2))protect(r,5);
        if(r.talent(8))lightning(r,r.p,3,32);
    }
    if(k>=2&&r.talent(2)){
        if(k==5)r.frenzy=higher(r.frenzy,1.f);
        else decay(r.skill.cooldown,(k==2||k==8)?1.2f:1.f);
    }
    if(k==3){
        if(r.talent(7))markRing(r,r.p,4,3);
        if(r.talent(10))r.dashCD=0;
        if(r.talent(11))lightning(r,target,4,50);
    }
    if(k==5&&r.talent(5))decay(r.skill.cooldown,1);
    if(k==6&&r.talent(10)){protect(r,10);r.dashCD=0;}
}
float powerBonus(const Run& r,const Enemy& e,int t){
    switch(r.pilot){
    case 0:return r.talent(11)&&e.mark>0?24.f:0;
    case 1:return r.talent(11)&&t==40?40.f:0;
    case 2:return r.talent(11)&&e.mark>0?20.f:0;
    case 4:return r.talent(11)&&t==240?85.f:0;
    case 5:return r.talent(8)&&e.burn>0?18.f:0;
    case 6:return r.talent(11)&&e.mark>0?25.f:0;
    case 7:return r.talent(8)&&e.mark>0?14.f:0;
    default:return 0;
    }
}
void afterPower(Run& r,Enemy& e,V center,int t){
    switch(r.pilot){
    case 1:
        if(r.talent(2))e.mark=higher(e.mark,1.2f);
        if(t<40&&r.talent(8)&&e.type<15&&e.elite<0)e.vel=normal(center-e.p)*18;
        if(t==40&&r.talent(11))ignite(r,e,5);
        break;
    case 2:if(r.talent(8))e.chill=higher(e.chill,2.f);break;
    case 4:if(!t&&r.talent(8))e.mark=higher(e.mark,4.f);break;
    case 6:if(!t&&r.talent(5))e.mark=higher(e.mark,1.6f);break;
    case 7:if(!t&&r.talent(5))e.chill=higher(e.chill,2.f);break;
    }
    fuse(r,e);
}
