static void applySchool(Run& r,int event,V at){
    if(r.dead||school(r.talents,event/2)!=1+event%2)return;
    for(int d=0;d<7;++d){
        if(!(r.talents&(1<<(d*3+event/2))))continue;
        const int id=lesson(r.pilot,event,d);
        const float v=lessonMagnitude(id,event,d);
        switch(id){
        case SchoolRule::Plating:{protect(r,v);break;}
        case SchoolRule::Ash:{blaze(r,at,v,3);break;}
        case SchoolRule::Hunt:{markRing(r,at,v,3);break;}
        case SchoolRule::Tide:{rime(r,at,v);break;}
        case SchoolRule::Toll:{decay(r.power.cooldown,v);break;}
        case SchoolRule::Scales:{if(r.shield>0)blaze(r,at,v,3);else protect(r,v);break;}
        case SchoolRule::Mercy:{if(r.hp<.5f*r.maxHp)heal(r,v);else r.frenzy=higher(r.frenzy,1.f);break;}
        case SchoolRule::Grasp:{markRing(r,at,v,0,true);break;}
        case SchoolRule::Snowdrift:{rime(r,at,v);if(r.hp<.5f*r.maxHp)protect(r,v);break;}
        case SchoolRule::FleetFoot:{decay(r.dashCD,v);break;}
        case SchoolRule::Backdraft:{decay(r.skill.cooldown,v);break;}
        case SchoolRule::Hunger:{r.frenzy=higher(r.frenzy,v);break;}
        case SchoolRule::Stoke:{
            int heated=0;
            AreaFusion area{at};
            for(int j=0;j<r.nEnemies;++j){
                auto& f=r.enemies[j];
                if(f.hp>0&&f.burn>0&&len2(f.p-at)<=sq(v)){ignite(r,f,6);++heated;area.consider(r,f);}
            }
            area.resolve(r);
            if(heated)heal(r,float(lower(3,heated)));
            break;
        }
        case SchoolRule::Recoil:pulse(r,at,v,28,false,true);break;
        case SchoolRule::Scourge:
            for(int j=0;j<r.nEnemies;++j){
                auto& f=r.enemies[j];
                if(f.mark>0&&len2(f.p-at)<=sq(v))hit(r,f,36);
            }
            break;
        case SchoolRule::Reveille:{raiseEchoes(r,at,1);for(auto& pet:r.skill.minions)decay(pet.wait,v);break;}
        case SchoolRule::ShieldPulse:{protect(r,v);if(r.shield>0)pulse(r,at,4,r.shield);break;}
        case SchoolRule::Pursuit:{markRing(r,at,v,3);decay(r.dashCD,.5f);break;}
        case SchoolRule::LastStand:{if(r.hp<.5f*r.maxHp){protect(r,v);r.frenzy=higher(r.frenzy,1.f);};break;}
        case SchoolRule::Static:{lightning(r,at,int(v),18);break;}
        case SchoolRule::Pendulum:{decay(r.power.cooldown,v);decay(r.skill.cooldown,v);break;}
        }
    }
}
