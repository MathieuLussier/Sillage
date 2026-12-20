// A legendary pair of models shares a signature. Gestures rather than
// secondary hits activate them, preventing recursion and off-seat procs.
void starfall(Run& r,int gesture,V point){
    if(!r.imprint.schema)return;
    for(int slot=gesture;slot<6;slot+=3){
        if(!legendary(r.gear,slot))continue;
        switch(slot*3+(design(r.gear.pieces[slot])-1)%3){
        case 0:blaze(r,point,3,3);break;
        case 1:markRing(r,point,4,2);break;
        case 2:pulse(r,point,3,32,true);break;
        case 3:if(auto* foe=nearest(r,r.p,-1,12))markRing(r,foe->p,3,3);break;
        case 4:chillRing(r,r.p,5);break;
        case 5:if(r.shield>=5){r.shield-=5;pulse(r,r.p,5,60,false,true);}break;
        case 6:if(r.hp<r.maxHp*.5f)protect(r,6);break;
        case 7:if(r.shield>=4){r.shield-=4;heal(r,3);}break;
        case 8:if(group){for(int i=0;i<4;++i)if(i!=group->current&&(group->connected&(1<<i))&&!group->heroes[i].dead&&len2(group->heroes[i].p-r.p)<64)protect(group->heroes[i],3);}
            else protect(r,2);break;
        case 9:markRing(r,r.p,5,1.5f,true);break;
        case 10:pulse(r,r.p,4,22,false,true);break;
        case 11:if(r.hp>=r.maxHp)decay(r.dashCD,.6f);else heal(r,5);break;
        case 12:blaze(r,r.p,4,2);break;
        case 13:if(!r.shield)protect(r,9);else decay(r.power.cooldown,1);break;
        case 14:
            if(r.pilot==8){
                for(auto& pet:r.skill.minions)if(pet.life>0){
                    pulse(r,pet.p,3,24,false,false,BoneBurst);break;
                }
            }else if(auto* foe=nearest(r,r.p,-1,10))pulse(r,foe->p,3,24);
            break;
        case 15:chillRing(r,r.p,2.5f);break;
        case 16:if(auto* foe=nearest(r,r.p,-1,7))ignite(r,*foe,3);break;
        case 17:if(r.hp<r.maxHp*.5f)decay(r.skill.cooldown,.7f);else decay(r.power.cooldown,.35f);break;
        }
    }
}
