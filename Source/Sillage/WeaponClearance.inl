// Clearance for the nine authored rigs. Work in bind-space metres after
// support, before pinning the arrow to the string. These corrections belong
// to the mesh only. Contacts, aim and projectile release stay in Flight.
bool FMovingCast::FModel::BindHands(){
    static_assert(Bones<=64);
    auto descendants=[this](int joint){
        uint64 mask=uint64(1)<<joint;
        for(int i=joint+1;i<count;++i){
            const int parent=bones[i].parent;
            if(parent>=0&&(mask&(uint64(1)<<parent)))mask|=uint64(1)<<i;
        }
        return mask;
    };
    crown=find(TEXT("head"));
    if(crown<0)return false;
    for(int side=0;side<2;++side){
        auto& h=hands[side];
        h.arm=find(side?TEXT("upper_arm.R"):TEXT("upper_arm.L"));
        h.hand=find(side?TEXT("hand.R"):TEXT("hand.L"));
        h.held=find(side?TEXT("weapon.R"):TEXT("weapon.L"));
        h.boot=find(side?TEXT("foot.R"):TEXT("foot.L"));
        h.shin=find(side?TEXT("shin.R"):TEXT("shin.L"));
        h.thigh=find(side?TEXT("thigh.R"):TEXT("thigh.L"));
        if(h.arm<0||h.hand<0||h.held<0||h.boot<0||h.shin<0||h.thigh<0||
           bones[h.held].parent!=h.hand||bones[h.boot].parent!=h.shin||
           bones[h.shin].parent!=h.thigh||!bones[h.arm].upper)return false;
        h.branch=descendants(h.arm);
        h.glove=descendants(h.hand);
        if((h.branch&h.glove)!=h.glove)return false;
    }
    return !(hands[0].branch&hands[1].branch);
}

void FMovingCast::ClearHands(const FModel& model,int index,const FInput& input){
    const auto& left=model.hands[0];
    const auto& right=model.hands[1];
    auto point=[&](int i,FVector3f p){return pose.delta[i].TransformPosition(p);};
    auto anchor=[&](int i){return point(i,model.bones[i].pivot);};
    auto ease=[](float x,float band){
        if(x>=band)return x;
        return FMath::Square(FMath::Max(0.f,x+band))*(.25f/band);
    };
    // Rigid rotation about the pivot, including fingers, extra wrist and
    // sockets. A common shoulder axis also preserves a two-handed grip.
    auto turn=[&](uint64 branch,int start,FVector3f axis,float radians){
        if(radians<=.000001f||axis.IsNearlyZero())return;
        const auto about=anchor(start);
        const FQuat4f q(axis,radians);
        const FTransform3f delta(q,about-q.RotateVector(about));
        for(int i=0;branch;++i,branch>>=1)
            if(branch&1)pose.delta[i]=pose.delta[i]*delta;
    };
    struct FTarget {int bone;float radius;FVector3f at;};
    using FTargets=std::initializer_list<FTarget>;
    auto room=[&](int held,std::initializer_list<FVector3f> markers,FTargets targets){
        float reach=-1.f;
        for(const auto& marker:markers){
            const auto here=point(held,marker);
            for(const auto& t:targets)
                reach=FMath::Max(reach,t.radius-(here-point(t.bone,t.at)).Size());
        }
        return reach;
    };
    auto lift=[&](const FHold& h,float reach,FVector3f axis,float limit,float rate,float band){
        turn(h.branch,h.arm,axis,FMath::Min(limit,ease(reach,band)*rate));
    };
    switch(index){
    case 0:{ // Knight. Clear the raised knee and the shield rim independently.
        lift(right,room(right.held,{{.357f,.493f,.852f}},{{right.shin,.23f,{.08f,.21f,.49f}}}),
             {0,-1,0},.29f,2.35f,.04f);
        lift(left,room(left.held,{{.55f,-.493f,.402f}},{{left.boot,.285f,{.1f,-.18f,.114f}}}),
             {-1,0,0},.18f,1.5f,.045f);
        break;
    }
    case 1:{ // Ironbreaker. Open the wrist before the haft meets the bracer.
        const auto forearm=(anchor(right.hand)-anchor(model.bones[right.hand].parent)).GetSafeNormal();
        const auto haft=pose.delta[right.held].TransformVectorNoScale(FVector3f(-.01f,.145f,.99f)).GetSafeNormal();
        const float dot=FVector3f::DotProduct(forearm,haft);
        if(dot>.47f)turn(right.glove,right.hand,FVector3f::CrossProduct(forearm,haft).GetSafeNormal(),
                        ease(.98f-FMath::Acos(dot),.09f));
        lift(right,room(right.held,{{.357f,.476f,.35f}},{
            {right.boot,.292f,{.22f,.272f,.115f}},{right.boot,.27f,{.024f,.221f,.115f}},
            {right.shin,.265f,{.08f,.232f,.347f}}}),{.6f,-.8f,0},.237f,1.55f,.031f);
        lift(right,room(right.held,{{.732f,.66f,1.278f}},{{left.shin,.27f,{.08f,-.232f,.347f}}}),
             {-.6f,-.8f,0},.19f,1.8f,.055f);
        break;
    }
    case 2:{ // Ranger. Sweep both lower segments, including the stretched string.
        const auto tip=point(left.hand,{.27f,-.092f,.104f});
        const auto grip=point(left.hand,{.371f,-.209f,.289f});
        const auto knot=!input.attack&&input.prepare>=.75f?point(model.arrow,model.nock):point(model.cord,model.knot);
        auto distance=[tip](FVector3f to,FVector3f target){
            const auto span=to-tip;
            const float along=FVector3f::DotProduct(target-tip,span)/FMath::Max(1.e-8f,span.SizeSquared());
            return (tip+span*FMath::Clamp(along,0.f,1.f)-target).Size();
        };
        auto risk=[&](const FHold& h,float y){
            float reach=-1.f;
            for(const auto& t:FTargets{{h.boot,.217f,{.153f,.198f*y,.116f}},{h.boot,.206f,{-.043f,.198f*y,.117f}},
                                       {h.shin,.232f,{.076f,.2f*y,.283f}},{h.shin,.234f,{.089f,.212f*y,.5f}}}){
                const auto centre=point(t.bone,t.at);
                reach=FMath::Max3(reach,t.radius-distance(knot,centre),t.radius+.035f-distance(grip,centre));
            }
            return reach;
        };
        const float outside=FMath::Min(.34f,ease(risk(left,-1),.047f)*1.95f);
        const float forward=FMath::Min(.24f,ease(risk(right,1),.047f)*1.85f);
        // Take the lateral correction at the shoulder so the upper
        // string moves away with the bow and clears the left pauldron.
        turn(left.branch,left.arm,{-.8f,-.6f,0},outside*.69f);
        turn(left.glove,left.hand,{0,-1,0},forward);
        turn(left.branch,left.arm,{0,-1,0},FMath::Min(.132f,ease(outside-.118f,.05f)*.676f));
        break;
    }
    case 3:{ // Arcanist. Staff ferrule.
        lift(right,room(right.held,{{.452f,.584f,.052f},{.452f,.584f,.235f}},{
            {right.boot,.266f,{.133f,.2f,.116f}},{right.boot,.236f,{-.06f,.2f,.104f}},
            {right.shin,.26f,{.08f,.214f,.307f}}}),{.8f,-.6f,0},.19f,1.31f,.05f);
        break;
    }
    case 4:{ // Paladin. Hammer butt.
        lift(right,room(right.held,{{.357f,.493f,.678f},{.357f,.493f,.755f}},
             {{right.shin,.25f,{.08f,.21f,.49f}}}),{.6f,-.8f,0},.28f,2.15f,.04f);
        break;
    }
    case 5:{ // Blood Berserker. Each axe tracks its own knee.
        for(const auto& h:model.hands){
            const float y=h.held==left.held?-1.f:1.f;
            lift(h,room(h.held,{{.312f,.377f*y,.637f},{.316f,.389f*y,.737f}},{
                {h.shin,.251f,{.08f,.214f*y,.49f}},{h.thigh,.224f,{.105f,.253f*y,.54f}}}),
                {y,0,0},.26f,1.78f,.045f);
        }
        break;
    }
    case 6:{ // Frost Oracle. Long trident, separate floating focus.
        lift(right,room(right.held,{{.445f,.507f,.02f},{.445f,.507f,.224f},{.445f,.507f,.448f}},{
            {right.boot,.249f,{.143f,.264f,.116f}},{right.boot,.236f,{-.046f,.264f,.104f}},
            {right.shin,.251f,{.077f,.267f,.305f}},{right.shin,.232f,{.077f,.267f,.493f}}}),
            {1,0,0},.31f,1.94f,.05f);
        break;
    }
    case 7:{ // Veil Reaper. Both palms remain on the same shaft.
        const float reach=room(right.held,{{.469f,.355f,.222f},{.469f,.355f,.43f},
                                         {.469f,.355f,.625f},{.469f,.355f,.831f}},{
            {right.boot,.254f,{.117f,.236f,.115f}},{right.shin,.255f,{.08f,.232f,.287f}},
            {right.shin,.253f,{.086f,.228f,.487f}}});
        const auto axis=(anchor(left.arm)-anchor(right.arm)).GetSafeNormal();
        turn(left.branch|right.branch,right.arm,axis,FMath::Min(.37f,ease(reach,.04f)*2.4f));
        break;
    }
    case 8:{ // Necromancer. Check both ends of the sceptre, foot first.
        lift(right,room(right.held,{{.391f,.524f,.059f},{.391f,.524f,.202f}},{
            {right.boot,.184f,{.177f,.255f,.070f}},{right.boot,.173f,{.017f,.194f,.11f}},
            {right.shin,.172f,{.024f,.194f,.286f}}}),{.6f,-.8f,0},.217f,1.48f,.04f);
        lift(right,room(right.held,{{.380f,.376f,1.832f},{.391f,.372f,1.991f}},
             {{model.crown,.149f,{.202f,.245f,1.644f}}}),{-.6f,.8f,0},.16f,1.22f,.019f);
        break;
    }
    }
}
