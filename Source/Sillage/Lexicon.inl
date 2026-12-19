// Hover information is a view of combat data. It never mutates a selection or a run.
enum Rune : int { Flame=1,Frost=2,Brand=4,StormBolt=8,Guard=16,Precision=32,Roll=64,
    Recovery=128,LegionSign=256,Spell=512,TechniqueSign=1024,Life=2048,Silenced=4096,BlinkSign=8192,HasteSign=16384,ShrineSign=32768,LastRune=ShrineSign };
int wordFocus=0,tipBits=0;
float tipX=0,tipY=0;
FString tipName,tipLine;
const flight::Run* tipRun=nullptr;
int runeOf(const FString& source)const{
    FString w=source.ToLower();
    while(!w.IsEmpty()&&FCString::Strchr(TEXT(".,;:?!)]»"),w[w.Len()-1]))w.LeftChopInline(1);
    while(!w.IsEmpty()&&FCString::Strchr(TEXT("([«"),w[0]))w.RightChopInline(1);
    auto root=[&](const TCHAR* part){return w.Contains(part,ESearchCase::CaseSensitive);};
    if(root(TEXT("brûl"))||root(TEXT("burn"))||root(TEXT("ignit"))||root(TEXT("embras"))||w==TEXT("feu")||w==TEXT("fire"))return Flame;
    if(root(TEXT("givr"))||root(TEXT("chill"))||root(TEXT("gelé"))||root(TEXT("gèl"))||root(TEXT("glac"))||root(TEXT("frozen")))return Frost;
    if(root(TEXT("marqu"))||(root(TEXT("mark"))&&!root(TEXT("marker"))&&!root(TEXT("market"))))return Brand;
    if(root(TEXT("éclair"))||root(TEXT("foudre"))||root(TEXT("lightning")))return StormBolt;
    if(root(TEXT("shield"))||root(TEXT("bouclier")))return Guard;
    if(root(TEXT("haste"))||root(TEXT("hâte")))return HasteSign;
    if(root(TEXT("shrine"))||root(TEXT("autel")))return ShrineSign;
    if(root(TEXT("criti"))||w==TEXT("crit"))return Precision;
    if(root(TEXT("blink"))||root(TEXT("traversée"))||root(TEXT("téléport"))||root(TEXT("saut")))return BlinkSign;
    if(root(TEXT("esquive"))||root(TEXT("dodg")))return Roll;
    if(root(TEXT("recharge"))||root(TEXT("cooldown")))return Recovery;
    if(root(TEXT("skelet"))||root(TEXT("squelet"))||root(TEXT("ossuai"))||root(TEXT("ossuar"))||root(TEXT("serviteur"))||root(TEXT("servant")))return LegionSign;
    if(root(TEXT("silenc")))return Silenced;
    if((root(TEXT("heal"))&&!root(TEXT("health")))||root(TEXT("soin"))||root(TEXT("soign"))||w==TEXT("hp")||w==TEXT("pv"))return Life;
    if(w==TEXT("shift")||w==TEXT("maj"))return TechniqueSign;
    if(root(TEXT("pouvoir"))||w==TEXT("power"))return Spell;
    return 0;
}
int terms(const FString& text)const{
    int bits=0;TArray<FString> words;text.ParseIntoArrayWS(words);
    for(const auto& w:words)bits|=runeOf(w);
    return bits;
}
int cardTerms(int id)const{
    if(flight::classArt(id)){
        const int art=id-flight::NPerks;
        const int trigger=flight::artAction(r.pilot,art);
        const int key=trigger=='D'?Roll:trigger=='P'?Spell:trigger=='S'?TechniqueSign:0;
        return terms(rankEffect(id))|key;
    }
    if(id>=flight::ArtEnd)return terms(rankEffect(id));
    // Use the actual card id even if a translated synonym is used.
    static constexpr int masks[]={
        0,0,0,0,0,Flame,Frost,StormBolt|Precision,Precision,Brand|Precision,
        0,0,0,0,0,Roll,Roll,Roll|Flame,Roll|Frost,Roll,
        Roll|Recovery,Roll,Roll|Guard,Roll,Roll|Recovery,
        Spell,Spell|Life,Spell|Recovery,Spell|Roll,Spell,
        StormBolt|Spell,Brand|Frost|Spell,Guard|Spell,Spell,Spell,
        Flame,Frost,Frost|Flame,Flame|Brand|StormBolt,Flame|Brand,
        0,Roll,0,0,Life|Guard,Flame,Life,Life,Guard,0,
        Guard,0,0,Precision,Life,0,Recovery,Roll|StormBolt,Life,0};
    static_assert(UE_ARRAY_COUNT(masks)==flight::NPerks);
    return id>=0&&id<flight::NPerks?masks[id]:0;
}
const TCHAR* runeName(int t)const{
    switch(t){
    case Flame:return lang(TEXT("Burn"),TEXT("Brûlure"));
    case Frost:return lang(TEXT("Chill"),TEXT("Givre"));
    case Brand:return lang(TEXT("Mark"),TEXT("Marque"));
    case StormBolt:return lang(TEXT("Lightning"),TEXT("Foudre"));
    case Guard:return lang(TEXT("Shield"),TEXT("Bouclier"));
    case HasteSign:return lang(TEXT("Haste"),TEXT("Hâte"));
    case ShrineSign:return lang(TEXT("Golden shrine"),TEXT("Autel doré"));
    case Precision:return lang(TEXT("Critical hit"),TEXT("Coup critique"));
    case BlinkSign:return lang(TEXT("Blink"),TEXT("Traversée"));
    case Roll:return lang(TEXT("Dodge"),TEXT("Esquive"));
    case Recovery:return lang(TEXT("Cooldown"),TEXT("Recharge"));
    case LegionSign:return lang(TEXT("Skeletons"),TEXT("Squelettes"));
    case Spell:return lang(TEXT("Power"),TEXT("Pouvoir"));
    case TechniqueSign:return lang(TEXT("Class skill"),TEXT("Technique"));
    case Silenced:return lang(TEXT("Silence"),TEXT("Silence"));
    default:return lang(TEXT("Health"),TEXT("Vie"));
    }
}
Color runeTone(int t)const{
    switch(t){
    case Flame:return hex(0xff9966);
    case Frost:return hex(0x81dfff);
    case Brand:return hex(0xf5a5d0);
    case StormBolt:return hex(0xd0b3ff);
    case Guard:return hex(0x95baff);
    case ShrineSign:case Precision:case Spell:return gilding;
    case Silenced:return hex(0xe3a6ff);
    default:return jade;
    }
}
void runeIcon(int t,float x,float y,float z=1){
    Color c=runeTone(t);
    auto stroke=[&](float a,float b,float d,float e){line({x+a*z,y+b*z},{x+d*z,y+e*z},c,2*z);};
    if(t==Flame){
        tri({x-8*z,y+4*z},{x+3*z,y-13*z},{x+8*z,y+4*z},c);
        tri({x-8*z,y+4*z},{x,y+11*z},{x+8*z,y+4*z},c);
        tri({x-3*z,y+6*z},{x,y-2*z},{x+3*z,y+6*z},deep);
    }else if(t==Frost){
        for(int i=0;i<6;++i){const float a=i*UE_PI/3;
            XY d(FMath::Sin(a)*z,FMath::Cos(a)*z),across(d.Y,-d.X),mid(x,y);
            line(mid,mid+d*12,c,2*z);line(mid+d*6,mid+d*9+across*3,c,1.5f*z);line(mid+d*6,mid+d*9-across*3,c,1.5f*z);}
    }else if(t==Brand){ring(x,y,12*z,c,4,0,2*z);diamond(x,y,4*z,c);}
    else if(t==StormBolt){stroke(5,-12,-6,1);stroke(-6,1,5,-1);stroke(5,-1,-6,12);}
    else if(t==Guard){stroke(-8,-8,8,-8);for(int d:{-1,1}){stroke(8*d,-8,7*d,4);stroke(7*d,4,0,11);}}
    else if(t==Roll){arrow(x-5*z,y,1,c,7*z);arrow(x+4*z,y,1,c,7*z);}
    else if(t==HasteSign){for(int i:{-5,4}){stroke(i-6,6,i+1,-6);stroke(i+1,-6,i+4,6);}}
    else if(t==ShrineSign){diamond(x,y,12*z,c);diamond(x,y,8*z,deep);star(x,y,6*z,c);}
    else if(t==Life){box(x-3*z,y-10*z,6*z,20*z,c);box(x-10*z,y-3*z,20*z,6*z,c);}
    else if(t==Silenced)barredBlade(x,y,11*z,c);
    else if(t==LegionSign)weapon(x,y,10*z,8,c);
    else if(t==Recovery){ring(x,y,9*z,c,12,0,2*z);stroke(0,-6,0,0);stroke(0,0,4,3);}
    else {if(t==TechniqueSign)ring(x,y,12*z,c,4,0,2*z);star(x,y,9*z,c);}
}
FString runeText(int t,const flight::Run& a,int id=-1,int next=0)const{
    auto rank=[&](int i){return flight::rankValue(i,i==id&&next?next:a.perks[i]);};
    switch(t){
    case Flame:{
        const float rate=10.5f*(rank(5)>0?rank(5)*.01f:1);
        FString line=measure(rate)+lang(TEXT(" base DPS"),TEXT(" dégâts de base/s"));
        if(rank(39))line+=TEXT(" → ")+measure(rate*rank(39))+lang(TEXT(" if marked"),TEXT(" si marqué"));
        if(id==38||id==17||id==5)line+=TEXT("  •  ")+num(id==17?4:id==5&&a.pilot==4?6:3)+TEXT(" s");
        return line+lang(TEXT(". Only the longest duration applies."),TEXT(". Durée la plus longue, sans cumul."));
    }
    case Frost:return lang(TEXT("Slows enemies by 66% and bosses by 32%. Does not stack."),TEXT("Ralentit de 66 %, ou 32 % sur les boss. Aucun cumul."));
    case Brand:{
        FString v=lang(TEXT("All heroes deal +50% damage to the target"),TEXT("Tous les héros infligent +50 % de dégâts"));
        if(id==38||id==31||id==9)v+=TEXT("  •  ")+measure(rank(id)*(id==9?.1f:1.f))+TEXT(" s");
        return v+TEXT(".");
    }
    case StormBolt:return id==38?lang(TEXT("Only your own lightning triggers Conductor. Try Thunderstorm."),TEXT("Seuls vos éclairs activent Conducteur. Essayez Orage.")):
        lang(TEXT("Jumps up to 15 m from each hit. Conductor adds Burn and Mark."),TEXT("Rebondit sur 15 m par impact. Conducteur ajoute Brûlure et Marque."));
    case Guard:return a.pending==9?lang(TEXT("Your oath prevents all shield gain."),TEXT("Votre serment empêche de gagner du bouclier.")):
        FString(lang(TEXT("Absorbs damage before HP. Current cap "),TEXT("Absorbe les dégâts avant les PV. Plafond actuel ")))+num(int(a.shieldCap()))+TEXT(".");
    case HasteSign:return lang(TEXT("+65% attack speed while active. Reapplying it renews the timer. It does not speed up movement or cooldowns."),TEXT("+65 % de cadence. Une nouvelle application renouvelle la durée. Aucun effet sur la marche ou les recharges."));
    case ShrineSign:return FString(lang(TEXT("Touch the gold crystal for 4 base shards and up to "),TEXT("Touchez le cristal doré pour 4 éclats de base et jusqu’à ")))+num(rank(49)?15:9)+lang(TEXT(" HP. One use for the party."),TEXT(" PV. Un usage pour le groupe."));
    case Precision:return FString(lang(TEXT("Shots ×2.1, melee ×2. Auto "),TEXT("Tirs ×2,1, mêlée ×2. Auto ")))+measure(100*flight::critChance(a,false))+lang(TEXT("%  •  Manual "),TEXT(" %  •  Manuel "))+measure(100*flight::critChance(a,true))+TEXT("%");
    case BlinkSign:return fr(flight::Powers[3].name)+TEXT("  •  ")+bind(Power)+
        lang(TEXT(" teleports the Arcanist toward the cursor. Crossing enemies damages and slows them. Dodge is separate."),TEXT(" téléporte l’Arcaniste vers le curseur. Les ennemis traversés sont blessés et ralentis. L’esquive est distincte."));
    case Roll:return bind(Dash)+TEXT("   •   ")+measure(rank(21)?rank(21)*.01f:.34f)+lang(TEXT(" s of invulnerability. Dodge through bodies and shots."),TEXT(" s d’invulnérabilité. Traversez la horde et les tirs."));
    case Recovery:return lang(TEXT("Time until you can cast again. Each ability has its own timer."),TEXT("Délai avant de relancer. Chaque capacité a son propre délai."));
    case Spell:return fr(flight::Powers[a.pilot].name)+TEXT("  •  ")+bind(Power)+TEXT("  •  ")+measure(flight::powerDelay(a))+lang(TEXT(" s. Power damage applies to this ability only."),TEXT(" s. Les dégâts du pouvoir concernent cette capacité uniquement."));
    case TechniqueSign:return fr(flight::Skills[a.pilot].name)+TEXT("  •  ")+shiftKey()+TEXT("  •  ")+measure(flight::techniqueDelay(a))+lang(TEXT(" s cooldown."),TEXT(" s de recharge."));
    case LegionSign:
        if(a.resonance.has(flight::LastRites))return lang(TEXT("Last Rites makes expiring or sacrificed skeletons explode for 36 damage within 3 m."),TEXT("Derniers rites déclenche 36 dégâts sur 3 m à l’expiration ou au sacrifice d’un squelette."));
        if(a.pilot!=8)return lang(TEXT("Summoned skeletons fight for 4 s. You can command up to five."),TEXT("Les squelettes invoqués combattent 4 s. Vous pouvez en avoir jusqu’à cinq."));
        return shiftKey()+lang(TEXT(" triggers each skeleton’s blast. Summon up to five."),TEXT(" déclenche une onde par squelette. Limite de cinq squelettes."));
    case Silenced:return lang(TEXT("Weapon attacks stop. Your power still works and deals double damage."),TEXT("Arme bloquée. Votre pouvoir reste actif et frappe deux fois plus fort."));
    default:return id==46?lang(TEXT("Regeneration starts below 35% HP and stops at the threshold."),TEXT("Régénération sous 35 % des PV. Elle cesse au seuil.")):
        a.pilot==4&&a.art(0)?lang(TEXT("Overflowing Grace converts your excess healing into shield."),TEXT("Grâce débordante transforme vos soins excédentaires en bouclier.")):
        lang(TEXT("HP is your health. At zero, you need a revival to keep fighting."),TEXT("Les PV représentent votre vie. À zéro, il faut vous ranimer pour continuer."));
    }
}
// A keyword and its miniature carry the same shape on every screen.
void illuminated(const FString& row,float x,float y,float size,float fit,Color co,float align){
    size*=u.access.textScale();
    const float original=width(row,size);
    const float sz=original>fit?size*fit/original:size;
    float left=x-FMath::Min(fit,original)*align;
    TArray<FString> words;row.ParseIntoArrayWS(words);
    int start=0;
    for(const auto& word:words){
        int t=runeOf(word);
        const int end=start+word.Len();
        float w=width(word,sz);
        if(t&&over(left,y-sz*.55f,w,sz*1.13f))wordFocus=t;
        label(word,left,y,sz,t?runeTone(t):co,0,0,false,false);
        if(t)box(left,y+sz*.5f,w,wordFocus==t?2.f:1.f,opacity(runeTone(t),wordFocus==t?1.f:.44f));
        start=end+1;if(start<row.Len())left=x-FMath::Min(fit,original)*align+width(row.Left(start),sz);
    }
}
void inspectArea(float x,float y,float w,float h,const FString& headingText,int bits,const FString& fact=FString(),const flight::Run* active=nullptr){
    if(!over(x,y,w,h)||(!bits&&fact.IsEmpty()))return;
    trim(x+2,y+2,w-4,h-4,jade,21);
    tipBits=bits;tipX=x+w*.5f;tipY=y+h*.5f;tipName=headingText;tipLine=fact;tipRun=active;
}
// Local inspection never changes a selected card or sends network input.
// Return to the full panel after the last term. Moving the mouse always
// hands navigation back to the pointer.
int focusRune(int context,int bits,bool activate=false){
    if(age==0||u.lookupCard!=context||(moved&&!activate)||dx||dy||!(bits&u.lookupRune)){
        u.lookupRune=0;u.lookupCard=context;
    }
    if(activate||u.key==EKeys::F||u.key==EKeys::Gamepad_RightShoulder){
        int t=u.lookupRune?u.lookupRune*2:1;
        while(t<=LastRune&&!(bits&t))t*=2;
        u.lookupRune=t<=LastRune?t:0;
    }
    return u.lookupRune?u.lookupRune:(wordFocus&bits);
}
void showNotes(){
    if(tipName.IsEmpty())return;
    int bits=wordFocus&&(wordFocus&tipBits)?wordFocus:tipBits;
    const auto& a=tipRun?*tipRun:r;
    int count=0;
    for(int t=1;t<=LastRune;t*=2)if(bits&t)++count;
    count=FMath::Min(count,3);
    const float w=430,head=tipLine.IsEmpty()?57:143,h=head+count*109+9;
    const float x=tipX>800?64:1106,y=FMath::Clamp(tipY-h*.5f,70.f,837.f-h);
    tablet(x+4,y+7,w,h,opacity(ink,.54f),ink);
    tablet(x,y,w,h,hex(0x0b1520),brass);
    fade(x+11,y+4,w-22,47,azure,deep);diamond(x+27,y+27,5,jade);
    label(tipName,x+47,y+27,25,gilding,0,w-67);
    if(!tipLine.IsEmpty())cardParagraph(tipLine,x+23,y+73,20,w-46,67,pearl,0,false);
    int j=0;
    for(int t=1;t<=LastRune&&j<count;t*=2)if(bits&t){
        float yy=y+head+109*j++;
        box(x+22,yy,w-44,1,steel);runeIcon(t,x+32,yy+21);
        label(runeName(t),x+55,yy+21,23,runeTone(t));
        cardParagraph(runeText(t,a),x+23,yy+50,20,w-46,56,pearl,0,false);
    }
}
