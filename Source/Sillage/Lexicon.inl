// Hover information is a view of combat data. It never mutates a selection or a run.
#include "Words.inl"
int wordFocus=0,tipBits=0;
float tipX=0,tipY=0;
FString tipName,tipLine;
const flight::Run* tipRun=nullptr;
int runeOf(const FString& source)const{
    FString w=source.ToLower();
    while(!w.IsEmpty()&&FCString::Strchr(TEXT(".,;:?!)]»"),w[w.Len()-1]))w.LeftChopInline(1);
    while(!w.IsEmpty()&&FCString::Strchr(TEXT("([«"),w[0]))w.RightChopInline(1);
    if(w.StartsWith(TEXT("d’"))||w.StartsWith(TEXT("l’")))w.RightChopInline(FString(TEXT("d’")).Len());
    else if(w.StartsWith(TEXT("d'"))||w.StartsWith(TEXT("l'")))w.RightChopInline(2);
    return runeToken(w);
}
// Match the whole title, including on a line break. Do not classify a
// word inside the title as a separate trigger (e.g. Foudre vive).
// Unreal and the offline catalogue both feed the same token matcher.
#if defined(WITH_ENGINE) && WITH_ENGINE
using WordRunes=TArray<int,TInlineAllocator<48>>;
static int tokenCount(const TArray<FString>& a){return a.Num();}
static int tokenPosition(const FString& word,const FString& term){return word.Find(term,ESearchCase::CaseSensitive);}
int inspectedHero()const{
    if(u.page==Page::Sheet&&u.back==Page::Pilots)return u.pilot;
    return (u.page==Page::Play||u.page==Page::Draft||u.page==Page::Sheet||u.page==Page::Inventory||u.page==Page::Pause)?r.pilot:u.menuPilot();
}
#else
using WordRunes=TArray<int>;
static int tokenCount(const TArray<FString>& a){return int(a.size());}
static int tokenPosition(const FString& word,const FString& term){
    const auto pos=word.find(term);
    return pos==FString::npos?-1:int(pos);
}
int inspectedHero()const{return r.pilot;}
#endif
int identify(const TArray<FString>& words,WordRunes& codes,int hero)const{
    if(hero<0)hero=inspectedHero();
    const int count=tokenCount(words);
#if defined(WITH_ENGINE) && WITH_ENGINE
    codes.Init(0,count);
#else
    codes.assign(count,0);
#endif
    for(int j=0;j<count;++j)codes[j]=runeOf(words[j]);
    auto titleInText=[&](const FString& phrase,int code){
        TArray<FString> parts;phrase.ParseIntoArrayWS(parts);
        const int length=tokenCount(parts);
        if(!length)return;
        for(int j=0;j+length<=count;++j){
            bool match=true;
            for(int k=0;k<length;++k){
                const auto& word=words[j+k];
                const auto& part=parts[k];
                // Leading quotation marks or an elision, trailing punctuation.
                const int at=tokenPosition(word,part);
                if(at<0||(at>0&&!FCString::Strchr(TEXT("«(’'"),word[at-1]))||
                    (word.Len()>at+part.Len()&&!FCString::Strchr(TEXT(".,;:?!)]»"),word[at+part.Len()]))){
                    match=false;break;
                }
            }
            if(match)for(int k=0;k<length;++k)codes[j+k]=code;
        }
    };
    titleInText(runeName(Precision),Precision);
    titleInText(lang(TEXT("Critical Strikes"),TEXT("Coups critiques")),Precision);
    titleInText(runeName(LifestealSign),LifestealSign);
    titleInText(runeName(ExtraSign),ExtraSign);
    titleInText(lang(TEXT("Secondary shots"),TEXT("Tirs secondaires")),ExtraSign);
    titleInText(runeName(WeaponSign),WeaponSign);
    titleInText(lang(TEXT("auto-attack"),TEXT("attaque automatique")),WeaponSign);
    titleInText(runeName(FocusSign),FocusSign);
    titleInText(fr(flight::Powers[hero].name),Spell);
    titleInText(fr(flight::Skills[hero].name),TechniqueSign);
    int bits=0;
    for(int code:codes)bits|=code;
    return bits;
}
int terms(const FString& text,int hero=-1)const{
    TArray<FString> words;text.ParseIntoArrayWS(words);
    WordRunes codes;
    int bits=identify(words,codes,hero);
    if(text.Contains(TEXT("vol de vie")))bits|=LifestealSign;
    if(text.Contains(TEXT("Secondary shot"))||text.Contains(TEXT("tir secondaire")))bits|=ExtraSign;
    return bits;
}
int cardTerms(int id)const{return effectTerms(r.pilot,id,rankEffect(id));}
int effectTerms(int hero,int id,const FString& description)const{
    if(flight::classArt(id)){
        const int art=id-flight::NPerks;
        const int trigger=flight::artAction(hero,art);
        const int key=trigger=='D'?Roll:trigger=='P'?Spell:trigger=='S'?TechniqueSign:0;
        return terms(description,hero)|key;
    }
    int mask=terms(description,hero);
    if((id>=25&&id<=34)||id==56)mask|=Spell|FocusSign;
    if(id==24||id==flight::QuickReprieve)mask|=Spell;
    return mask;
}
Color runeTone(int t)const{
    switch(t){
    case Flame:return hex(0xff9966);
    case Frost:return hex(0x81dfff);
    case BleedSign:return hex(0xff8189);
    case Brand:return hex(0xc28ee3);
    case StormBolt:return hex(0xd0b3ff);
    case Guard:return hex(0x95baff);
    case ShrineSign:case Precision:case Spell:return gilding;
    case Silenced:return hex(0xe3a6ff);
    default:return jade;
    }
}
void runeIcon(int t,float x,float y,float z=1,int hero=-1){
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
    else if(t==BleedSign){
        for(int i:{-5,0,5})stroke(i+3,-9,i-3,8);
    }else if(t==StackSign){for(int i:{-6,0,6})stroke(-8,i,8,i);}
    else if(t==CrystalSign){ring(x,y,12*z,c,4,0,2*z);stroke(0,-10,0,10);}
    else if(t==BoneSign){
        stroke(-7,7,7,-7);for(int d:{-1,1}){diamond(x+d*5*z,y-d*9*z,3*z,c);diamond(x+d*9*z,y-d*5*z,3*z,c);}
    }else if(t==LifestealSign||t==OverhealSign){
        ring(x,y,11*z,c,16,0,2*z);stroke(0,-6,0,6);stroke(-6,0,6,0);
    }else if(t==InvulnerabilitySign){ring(x,y,10*z,c,10,0,2*z);stroke(-6,6,6,-6);}
    else if(t==WeaponSign)weapon(x,y,10*z,hero<0?inspectedHero():hero,c);
    else if(t==Silenced)barredBlade(x,y,11*z,c);
    else if(t==LegionSign)weapon(x,y,10*z,8,c);
    else if(t==Recovery){ring(x,y,9*z,c,12,0,2*z);stroke(0,-6,0,0);stroke(0,0,4,3);}
    else {if(t==TechniqueSign)ring(x,y,12*z,c,4,0,2*z);star(x,y,9*z,c);}
}
FString runeText(int t,const flight::Run& a,int id=-1,int next=0)const{
    const auto rank=[&](int i){return flight::rankValue(i,i==id&&next?next:a.perks[i]);};
    FString rule=runeRule(t);
    const auto fill=[&](const TCHAR* key,const FString& value){rule.ReplaceInline(key,*value);};
    const auto amount=[&](const TCHAR* key,float value){fill(key,measure(value));};
    switch(t){
    case Flame:{
        const float rate=10.5f*(rank(5)?rank(5)*.01f:1);
        amount(TEXT("{dps}"),rate);
        if(rank(39))rule+=FString(lang(TEXT(" Against Mark, ×"),TEXT(" Sous Marque, ×")))+num(rank(39))+TEXT(".");
        break;
    }
    case Guard:
        if(a.pending==9)return lang(TEXT("Your oath prevents all Shield gain."),TEXT("Votre serment bloque les gains de Bouclier."));
        amount(TEXT("{cap}"),a.shieldCap());
        break;
    case ShrineSign:amount(TEXT("{hp}"),rank(49)?15.f:9.f);break;
    case Precision:
        amount(TEXT("{auto}"),100*flight::critChance(a,false));
        amount(TEXT("{manual}"),100*flight::critChance(a,true));
        break;
    case BlinkSign:
        fill(TEXT("{power3}"),fr(flight::Powers[3].name));
        amount(TEXT("{range}"),flight::blinkRange(a));
        break;
    case Roll:
        fill(TEXT("{key}"),bind(Dash));
        amount(TEXT("{time}"),rank(21)?rank(21)*.01f:.34f);
        break;
    case Spell:
        fill(TEXT("{power}"),fr(flight::Powers[a.pilot].name));
        fill(TEXT("{key}"),bind(Power));
        amount(TEXT("{time}"),flight::powerDelay(a));
        break;
    case TechniqueSign:
        fill(TEXT("{technique}"),fr(flight::Skills[a.pilot].name));
        fill(TEXT("{key}"),shiftKey());
        amount(TEXT("{time}"),flight::techniqueDelay(a));
        break;
    case LegionSign:fill(TEXT("{power8}"),fr(flight::Powers[8].name));break;
    case CrystalSign:fill(TEXT("{technique6}"),fr(flight::Skills[6].name));break;
    case FocusSign:amount(TEXT("{damage}"),flight::wildFen(a.act)?8.5f:11.5f);break;
    }
    return rule;
}
// A keyword and its miniature carry the same shape on every screen.
void illuminated(const FString& row,float x,float y,float size,float fit,Color co,float align,const WordRunes& codes,int& cursor){
    const float original=width(row,size);
    const float sz=original>fit?size*fit/original:size;
    float left=x-FMath::Min(fit,original)*align;
    TArray<FString> words;row.ParseIntoArrayWS(words);
    int start=0;
    for(const auto& word:words){
        const int t=codes[cursor++];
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
    // In the tree F compares the two endings and RB changes schools.
    const bool cycle=u.page==Page::Tree?(u.key==EKeys::L||u.key==EKeys::Gamepad_RightTrigger):
        (u.key==EKeys::F||u.key==EKeys::Gamepad_RightShoulder);
    if(activate||cycle){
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
    const float w=430;
    const float head=tipLine.IsEmpty()?57:tipLine.Len()<=112?143:tipLine.Len()<=196?190:266;
    const float h=head+count*109+9;
    const float x=tipX>800?64:1106,y=FMath::Clamp(tipY-h*.5f,70.f,837.f-h);
    tablet(x+4,y+7,w,h,opacity(ink,.54f),ink);
    tablet(x,y,w,h,hex(0x0b1520),brass);
    fade(x+11,y+4,w-22,47,azure,deep);diamond(x+27,y+27,5,jade);
    label(tipName,x+47,y+27,25,gilding,0,w-67);
    if(!tipLine.IsEmpty())cardParagraph(tipLine,x+23,y+73,20,w-46,head-77,pearl,0,false);
    int j=0;
    for(int t=1;t<=LastRune&&j<count;t*=2)if(bits&t){
        float yy=y+head+109*j++;
        box(x+22,yy,w-44,1,steel);runeIcon(t,x+32,yy+21,1,a.pilot);
        label(runeName(t),x+55,yy+21,23,runeTone(t));
        cardParagraph(runeText(t,a),x+23,yy+50,20,w-46,56,pearl,0,false);
    }
}
