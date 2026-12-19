static void applySchool(Run& r,int event,V at){
    if(r.dead||school(r.talents,event/2)!=1+event%2)return;
    for(int d=0;d<7;++d){
        if(!(r.talents&(1<<(d*3+event/2))))continue;
        const float v=float(lessonSize(event,d));
        switch(lesson(r.pilot,event,d)){
        case 0:{protect(r,v);break;}
        case 1:{blaze(r,at,v,3);break;}
        case 2:{markRing(r,at,v,3);break;}
        case 3:{rime(r,at,v);break;}
        case 4:{decay(r.power.cooldown,v*.25f);break;}
        case 5:{if(r.shield>0)blaze(r,at,v,3);else protect(r,v);break;}
        case 6:{if(r.hp<.5f*r.maxHp)heal(r,v);else markRing(r,at,v,3);break;}
        case 7:{markRing(r,at,v,2,true);break;}
        case 8:{rime(r,at,v);if(r.hp<.5f*r.maxHp)protect(r,v);break;}
        case 9:{decay(r.dashCD,v*.12f);break;}
        case 10:{decay(r.skill.cooldown,v*.25f);break;}
        case 11:{r.frenzy=higher(r.frenzy,v*.2f);break;}
        case 12:{for(int j=0;j<r.nEnemies;++j){auto& f=r.enemies[j];if(f.hp>0&&f.burn>0&&len2(f.p-at)<=sq(v)){f.mark=higher(f.mark,4.f);fuse(r,f);}};break;}
        case 13:{for(int j=0;j<r.nEnemies;++j){auto& f=r.enemies[j];if(f.hp>0&&f.chill>0&&len2(f.p-at)<=sq(v)){ignite(r,f,4);fuse(r,f);}};break;}
        case 14:{for(int j=0;j<r.nEnemies;++j){auto& f=r.enemies[j];if(f.hp>0&&f.mark>0&&len2(f.p-at)<=sq(v)){f.chill=higher(f.chill,3.f);fuse(r,f);}};break;}
        case 15:{raiseEchoes(r,at,1);for(auto& pet:r.skill.minions)decay(pet.wait,.1f*v);break;}
        case 16:{protect(r,v);blaze(r,at,v,3);break;}
        case 17:{markRing(r,at,v,3);decay(r.dashCD,.5f);break;}
        case 18:{if(r.hp<.5f*r.maxHp){protect(r,v);r.frenzy=higher(r.frenzy,1.f);};break;}
        case 19:{rime(r,at,v);markRing(r,at,v,2);break;}
        case 20:{decay(r.power.cooldown,v*.15f);decay(r.skill.cooldown,v*.15f);break;}
        }
    }
}
