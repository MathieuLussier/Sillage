#include "FlightUI.h"
#include "CanvasItem.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "Engine/Canvas.h"
#include "GameFramework/HUD.h"
#include "GlobalRenderResources.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include <cmath>

namespace sail
{
namespace
{
using Color = FLinearColor;
using XY = FVector2D;
Color hex(uint32 n) { return Color::FromSRGBColor(FColor(uint8(n>>16),uint8(n>>8),uint8(n))); }
Color opacity(Color c, float a) { c.A *= a; return c; }
const Color
    ink = hex(0x080D16), deep = hex(0x131F2B), azure = hex(0x1B3B44), pearl = hex(0xFFF0D5),
    jade = hex(0x84D7CA), amber = hex(0xEEC57D), fog = hex(0xD0C9B7), ember = hex(0xFF9371),
    brass = hex(0xA17640), steel = hex(0x344350), gilding = hex(0xFFE8A9), crimson = hex(0x982E28);

// Source keys include deliberate spaces. The two locales share flow and layout.
bool useEnglish=true;
// Unreal's default string equality folds case. Titles and inline names must
// remain distinct even when their spelling is otherwise identical.
struct FExactLabel : TDefaultMapKeyFuncs<FString,FString,false>
{
    static bool Matches(KeyInitType a,KeyInitType b){return a.Equals(b,ESearchCase::CaseSensitive);}
};
using FDictionary=TMap<FString,FString,FDefaultSetAllocator,FExactLabel>;
FDictionary readEnglish()
{
    FDictionary table;
    TArray<FString> lines;
    FString path=FPaths::ProjectContentDir()/TEXT("Locale")/TEXT("en.tsv");
    if (FFileHelper::LoadFileToStringArray(lines,*path))
        for (const FString& row:lines)
        {
            FString key,value;
            if (row.Split(TEXT("\t"),&key,&value) && !value.IsEmpty()) table.Add(key,value.Replace(TEXT("\\s"),TEXT(" ")));
        }
    return table;
}
const TCHAR* localized(const TCHAR* source)
{
    if(!useEnglish) return source;
    static const auto table=readEnglish();
    if (!table.IsEmpty())
        if (const auto* text=table.Find(FString(source))) return **text;
    return source;
}
#define SKY_TEXT(Source) localized(TEXT(Source))
FString fr(const char* utf) { return FString(localized(UTF8_TO_TCHAR(utf))); }
FString num(int i) { return FString::FromInt(i); }
FString clockLabel(int s)
{
    if (s>=3600) return FString::Printf(TEXT("%d h %02d : %02d"),s/3600,(s/60)%60,s%60);
    return FString::Printf(TEXT("%02d : %02d"),s/60,s%60);
}
FString keyName(FKey k)
{
    if (k==EKeys::RightMouseButton) return SKY_TEXT("Clic droit");
    if (k==EKeys::LeftMouseButton) return SKY_TEXT("Clic gauche");
    if (k==EKeys::MiddleMouseButton) return SKY_TEXT("Clic molette");
    if (k==EKeys::SpaceBar) return SKY_TEXT("Espace");
    if (k==EKeys::LeftShift) return SKY_TEXT("Maj. gauche");
    if (k==EKeys::RightShift) return SKY_TEXT("Maj. droite");
    if (k==EKeys::LeftControl) return SKY_TEXT("Ctrl gauche");
    return k.GetDisplayName().ToString();
}
int digit(FKey k)
{
    static const FKey digits[]{EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
        EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,
        EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,
        EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
    for (int i=0;i<20;++i) if (k==digits[i]) return i%10;
    return -1;
}

// Coordinates are in a 1600 x 900 artboard. Edges may go beyond it on wider displays.
struct Grimoire
{
    AHUD& hud;
    UCanvas& canvas;
    UI& u;
    const flight::Run& r;
    const flight::Profile& p;
    Settings& s;
    UFont* heading;
    UFont* body;
    float scale, x0, y0, mx, my, age;
    bool moved, click, accept, esc;
    int dx, dy;
    TArray<FCanvasUVTri> tris{};

    void begin()
    {
        if (u.last!=u.page)
        {
            const bool restore=u.last==Page::Beast && u.page==Page::Log;
            u.inspectPowers=false;u.inspectStats=false;u.statDetails=false;u.powerNumbers=false;u.showArts=false;u.partyGuide=false;u.journalOpen=false;
            if(u.page==Page::Log){u.guideHero=u.pilot;u.guideRank=1;}
            if(u.page==Page::Guide){u.guideHero=u.back==Page::Pause?r.pilot:u.pilot;u.guideSection=0;}
            u.accessOpen=false;
            if(u.page==Page::Armory&&u.back!=Page::Halt)u.newFinds=0;
            u.showHistory=false;u.tips.review=-1;u.tips.hide();
            u.last=u.page;
            u.entered=u.time;
            u.focus=u.page==Page::Abilities?u.pilot:0;
            u.binding=-1;
            u.section=restore?2:0;
            if(restore)u.focus=u.beast;
        }
        scale=FMath::Min(canvas.ClipX/1600.f,canvas.ClipY/900.f);
        x0=(canvas.ClipX/scale-1600)*.5f;
        y0=(canvas.ClipY/scale-900)*.5f;
        mx=float(u.mouse.X)/scale-x0;
        my=float(u.mouse.Y)/scale-y0;
        age=u.time-u.entered;
        click=u.key==EKeys::LeftMouseButton;
        moved=click || (u.mouse-u.previous).SizeSquared()>.01;
        if(moved&&!u.key.IsGamepadKey())u.padHints=false;
        u.previous=u.mouse;
        accept=u.key==EKeys::Enter || u.key==EKeys::SpaceBar;
        if(u.page!=Page::Play||!r.act.active||r.dead)u.termsOpen=u.actChart=u.trialPanel=false;
        esc=u.key==EKeys::Escape;
        dx=int(u.key==EKeys::Right)-int(u.key==EKeys::Left);
        dy=int(u.key==EKeys::Down || u.key==EKeys::MouseScrollDown)-int(u.key==EKeys::Up || u.key==EKeys::MouseScrollUp);
        if(u.readingBuild||u.page==Page::Halt||u.page==Page::Tree||u.page==Page::Log||u.page==Page::Inventory||u.page==Page::Beast||u.page==Page::Pause||u.page==Page::Guide||u.page==Page::Options||u.page==Page::Keys||u.page==Page::Pilots||u.page==Page::Browser||u.page==Page::Lobby||u.page==Page::Company){
            dx+=int(u.key==EKeys::Gamepad_DPad_Right)-int(u.key==EKeys::Gamepad_DPad_Left);
            dy+=int(u.key==EKeys::Gamepad_DPad_Down)-int(u.key==EKeys::Gamepad_DPad_Up);
            accept|=u.key==EKeys::Gamepad_FaceButton_Bottom;
            esc|=u.key==EKeys::Gamepad_FaceButton_Right;
        }
    }

    XY pixel(XY a) const { return (a+XY(x0,y0))*scale; }
    void flush()
    {
        if (tris.IsEmpty()) return;
        FCanvasTriangleItem item(XY::ZeroVector,XY::ZeroVector,XY::ZeroVector,GWhiteTexture);
        item.BlendMode=SE_BLEND_Translucent;
        item.TriangleList=MoveTemp(tris);
        canvas.DrawItem(item);
        tris=MoveTemp(item.TriangleList);
        tris.Reset();
    }
    void tri(XY a,XY b,XY c, Color ca,Color cb,Color cc)
    {
        FCanvasUVTri& t=tris.AddDefaulted_GetRef();
        t.V0_Pos=pixel(a); t.V1_Pos=pixel(b); t.V2_Pos=pixel(c);
        t.V0_UV=t.V1_UV=t.V2_UV=XY::ZeroVector;
        t.V0_Color=ca; t.V1_Color=cb; t.V2_Color=cc;
    }
    void tri(XY a,XY b,XY c,Color co) { tri(a,b,c,co,co,co); }
    void quad(XY a,XY b,XY c,XY d,Color co) { tri(a,b,c,co); tri(c,d,a,co); }
    void box(float x,float y,float w,float h,Color c)
    {
        if (w>0 && h>0) quad({x,y},{x+w,y},{x+w,y+h},{x,y+h},c);
    }
    void fade(float x,float y,float w,float h,Color l,Color rr,bool vertical=false)
    {
        Color b=vertical ? l : rr, d=vertical ? rr : l;
        tri({x,y},{x+w,y},{x+w,y+h},l,b,rr);
        tri({x+w,y+h},{x,y+h},{x,y},rr,d,l);
    }
    void line(XY a,XY b,Color c,float t=1)
    {
        XY dir=(b-a).GetSafeNormal();
        // Fade the outer pixel on each side of the stroke so moving compass
        // marks stay stable even at the lowest available resolution.
        float px=1.f/scale, density=FMath::Max(t,px);
        XY normal(dir.Y,-dir.X);
        XY inside=normal*(.5f*(density-px)), outside=normal*(.5f*(density+px));
        if (density>px) quad(a+inside,b+inside,b-inside,a-inside,c);
        Color clear=opacity(c,0);
        for (int side : {-1,1})
        {
            XY n=inside*side, f=outside*side;
            tri(a+n,b+n,b+f,c,c,clear);
            tri(a+n,b+f,a+f,c,clear,clear);
        }
    }
    void diamond(float x,float y,float radius,Color c)
    {
        quad({x,y-radius},{x+radius,y},{x,y+radius},{x-radius,y},c);
    }
    void star(float x,float y,float rad,Color c)
    {
        for (int j=0;j<4;++j)
        {
            XY dir=XY(FMath::Cos(j*HALF_PI),FMath::Sin(j*HALF_PI)), side(-dir.Y,dir.X);
            XY center(x,y);
            tri(center+(dir+side)*rad*.19,center+dir*rad,center+(dir-side)*rad*.19,c);
        }
        box(x-rad*.19f,y-rad*.19f,rad*.38f,rad*.38f,c);
    }
    void ring(float x,float y,float radius,Color c,int n=48,float phase=0,float t=1)
    {
        XY prev(x+radius*FMath::Cos(phase),y+radius*FMath::Sin(phase));
        for (int i=1;i<=n;++i)
        {
            float a=phase+2*PI*i/n;
            XY next(x+radius*FMath::Cos(a),y+radius*FMath::Sin(a));
            line(prev,next,c,t); prev=next;
        }
    }
    void arrow(float x,float y,int d,Color c,float size=8)
    {
        line({x-size*.48*d,y-size},{x+size*.48*d,y},c,2.5f);
        line({x+size*.48*d,y},{x-size*.48*d,y+size},c,2.5f);
    }
    // A single heraldic vocabulary for the menus, class badges and the HUD.
    void crest(float x,float y,float size,Color co)
    {
        auto v=[&](float a,float b) { return XY(x+size*a,y+size*b); };
        for (float d : {-1.f,1.f})
        {
            Color face=d<0 ? co : opacity(co,.62f);
            tri(v(0,-.39f),v(.155f*d,.21f),v(0,.98f),face);
            tri(v(.06f*d,-.32f),v(.47f*d,-.19f),v(.57f*d,-.39f),co);
            diamond(x+.56f*size*d,y-.4f*size,size*.073f,co);
            XY last=v(d*.21f,.65f);
            for (int j=0;j<4;++j)
            {
                float angle=.42f+.34f*j;
                XY next=v(FMath::Sin(angle)*.82f*d,FMath::Cos(angle)*.74f-.11f);
                line(last,next,co,size*.033f);
                tri(last,next,next+v(.16f*d,.075f)-v(0,0),face);
                tri(last,next,next+v(-.17f*d,-.16f)-v(0,0),face);
                last=next;
            }
        }
        line(v(0,-.85f),v(0,-.32f),co,size*.1f);
        diamond(x,y-size*.89f,size*.12f,co);
        diamond(x,y-size*.3f,size*.16f,co);
        diamond(x,y-size*.3f,size*.07f,ink);
    }
    void weapon(float x,float y,float size,int pilot,Color co)
    {
        auto v=[&](float a,float b) { return XY(x+size*a,y+size*b); };
        auto stroke=[&](float x1,float y1,float x2,float y2,float t)
        { line(v(x1,y1),v(x2,y2),co,size*t); };
        if(pilot>=5){
            if(pilot==5)for(float d:{-1.f,1.f}){
                stroke(-.62f*d,.87f,.57f*d,-.73f,.12f);
                tri(v(.1f*d,-.56f),v(.86f*d,-.79f),v(.88f*d,-.14f),co);
            }
            if(pilot==6)for(int a=-1;a<=1;++a){
                stroke(0,.85f,a*.61f,-.72f,.088f);
                diamond(x+a*.61f*size,y-.67f*size,.19f*size,co);
            }
            if(pilot==7){
                stroke(-.49f,.91f,-.38f,-.85f,.11f);
                tri(v(-.64f,-.84f),v(.54f,-.56f),v(.82f,.09f),co);
                stroke(-.41f,-.52f,.32f,-.41f,.19f);
            }
            if(pilot==8){
                ring(x,y-size*.2f,size*.62f,co,10,0,size*.12f);
                for(float d:{-1.f,1.f}){
                    diamond(x+.24f*d*size,y-.18f*size,.155f*size,co);
                    stroke(.21f*d,.38f,.23f*d,.8f,.11f);
                    stroke(.45f*d,-.57f,.79f*d,-.92f,.13f);
                }
            }
        }
        else if (pilot==0)
        {
            // Knight's heater shield and a raised longsword.
            for (float d:{-1.f,1.f})
            {
                quad(v(0,-.65f),v(d*.72f,-.43f),v(d*.56f,.36f),v(0,.88f),opacity(co,.24f));
                stroke(0,-.65f,d*.72f,-.43f,.08f);
                stroke(d*.72f,-.43f,d*.56f,.36f,.08f);
                stroke(d*.56f,.36f,0,.88f,.08f);
            }
            tri(v(0,-.96f),v(-.15f,.21f),v(.15f,.21f),co);
            stroke(-.35f,.15f,.35f,.15f,.1f);
            stroke(0,.15f,0,.54f,.12f);
        }
        else if (pilot==1)
        {
            stroke(.51f,-.75f,-.56f,.85f,.13f);
            for (float d:{-1.f,1.f})
            {
                XY head=v(.24f,-.38f), tang(size*.48,-size*.73), side(size*.81*d,size*.52*d);
                tri(head+tang*.15,head+side*.72+tang*.49,head+side*.72-tang*.57,co);
                tri(head+side*.72+tang*.49,head+side*.85,head+side*.72-tang*.57,co);
            }
            diamond(x-size*.56f,y+size*.84f,size*.13f,co);
        }
        else if (pilot==2)
        {
            for (float d:{-1.f,1.f})
            {
                stroke(-.38f,d*.83f,.16f,d*.52f,.095f);
                stroke(.16f,d*.52f,.4f,0,.095f);
                stroke(-.38f,d*.83f,-.72f,0,.052f);
            }
            stroke(-.9f,0,.8f,0,.07f);
            tri(v(.97f,0),v(.61f,-.17f),v(.61f,.17f),co);
        }
        else if (pilot==3)
        {
            stroke(0,0,0,.97f,.12f);
            for (float d:{-1.f,1.f})
            {
                stroke(0,.19f,.53f*d,-.25f,.09f);
                stroke(.53f*d,-.25f,.4f*d,-.73f,.09f);
            }
            star(x,y-size*.43f,size*.44f,co);
            diamond(x,y+size*.8f,size*.14f,co);
        }
        else
        {
            stroke(0,-.72f,0,.95f,.15f);
            quad(v(-.55f,-.62f),v(.55f,-.62f),v(.55f,-.13f),v(-.55f,-.13f),co);
            for (float d:{-1.f,1.f})
            {
                tri(v(.66f*d,-.57f),v(.75f*d,-.93f),v(.84f*d,-.04f),co);
                tri(v(.66f*d,-.57f),v(.84f*d,-.04f),v(.65f*d,-.04f),co);
            }
            diamond(x,y-size*.38f,size*.18f,ink);
            diamond(x,y+size*.82f,size*.16f,co);
        }
    }
    void flourish(float x,float y,float w,Color co)
    {
        diamond(x,y,6,co);
        for (int d:{-1,1})
        {
            float span=d*w*.5f;
            line({x+12*d,y},{x+span,y},opacity(co,.69f));
            tri({x+12*d,y-3},{x+12*d,y+3},{x+span*.49,y},co);
            diamond(x+span,y,2.7f,co);
        }
    }
    void trim(float x,float y,float w,float h,Color co,float len=14)
    {
        for (int ax : {-1,1}) for (int ay : {-1,1})
        {
            XY corner(x+(ax<0 ? w:0),y+(ay<0 ? h:0));
            XY along(ax*len,0), down(0,ay*len);
            line(corner+along*.34,corner+along,co);
            line(corner+down*.34,corner+down,co);
            line(corner+along*.34,corner+down*.34,co);
            tri(corner+along*.47,corner+down*.47,corner+(along+down)*.35,co);
        }
    }
    void tablet(float x,float y,float w,float h,Color fill,Color edge)
    {
        float bevel=FMath::Min(10.f,h*.2f);
        if(h>=42&&w>=120){
            box(x+bevel,y+h,w-2*bevel,3,opacity(ink,.34f*fill.A));
            line({x,y+bevel},{x,y+h-bevel},opacity(edge,.36f));
            line({x+w,y+bevel},{x+w,y+h-bevel},opacity(edge,.36f));
        }
        box(x+bevel,y,w-2*bevel,h,fill);
        for (int d:{-1,1})
        {
            float edgeX=x+(d<0 ? 0 : w),inner=edgeX-d*bevel;
            quad({inner,y},{edgeX,y+bevel},{edgeX,y+h-bevel},{inner,y+h},fill);
        }
        line({x+bevel,y},{x+w-bevel,y},opacity(edge,.52f));
        line({x+bevel,y+h},{x+w-bevel,y+h},opacity(edge,.52f));
        trim(x+3,y+3,w-6,h-6,edge,bevel*1.6f);
    }
    void emblem(float x,float y,float radius,int id,Color co)
    {
        // Achievement and bestiary badges. The workshop also extracts the historical family badges.
        float drift=u.time*.14f;
        ring(x,y,radius,opacity(co,.61f),60);
        ring(x,y,radius*.89f,opacity(co,.37f),60);
        int n=3+id%5;
        for (int j=0;j<n;++j)
        {
            float a=drift+2*PI*j/n;
            XY dir(FMath::Cos(a),FMath::Sin(a)), normal(-dir.Y,dir.X), pos(x,y);
            XY center=pos+dir*radius*.91;
            float ray=radius*(.16f+((id/5)%3)*.045f);
            tri(center-normal*radius*.07,center-dir*ray,center+normal*radius*.07,co);
            diamond(float(center.X),float(center.Y),radius*.062f,co);
        }
        float scaleR=radius*.54f;
        if (id>=100)
        {
            // Engraved steel and gold for trinkets and achievements.
            if (id%6==0) crest(x,y,scaleR,co);
            else weapon(x,y,scaleR,id%5,co);
        }
        else if (id<15)
        {
            if (id<5 || id==10) weapon(x,y,scaleR,2,co);
            else if (id<10) weapon(x,y,scaleR,3,co);
            else weapon(x,y,scaleR,1,co);
        }
        else if (id<25)
        {
            arrow(x-.28f*scaleR,y,1,co,scaleR*.77f);
            arrow(x+.28f*scaleR,y,1,co,scaleR*.77f);
        }
        else if (id<35) weapon(x,y,scaleR,id%5,co);
        else if (id<45)
        {
            ring(x,y,scaleR*.83f,co,4,PI/4,2.f);
            star(x,y,scaleR*1.04f,co);
            diamond(x,y,scaleR*.16f,ink);
        }
        else if (id<55) weapon(x,y,scaleR,0,co);
        else crest(x,y,scaleR,co);
    }
    bool menuType()const{
        return u.page==Page::Armory||u.page==Page::Home||u.page==Page::Options||u.page==Page::Lobby||
            u.page==Page::Company||u.page==Page::Browser||u.page==Page::Pilots;
    }
    float width(const FString& str,float size)
    {
        float w=0,h=0;
        hud.GetTextSize(str,w,h,body);
        return w*size*(menuType()?1.115f:1.085f)/FMath::Max(1.f,h);
    }
    // One type scale across menus, the HUD and the draft. Only display
    // headings use the serif face. Buttons share the same casing and inset.
    struct Type {
        static constexpr float page=60,card=35,action=25,bodyText=23,value=25,key=20;
    };
    void actionFace(float x,float y,float w,float h,const FString& name,bool lit,Color tint){
        tablet(x,y,w,h,lit?tint:opacity(deep,.91f),lit?gilding:brass);
        if(lit){
            arrow(x+19,y+h*.5f,1,ink,7);arrow(x+w-19,y+h*.5f,-1,ink,7);
            box(x+14,y+3,w-28,2,opacity(pearl,.55f));
        }else for(float xx:{x+20,x+w-20})ring(xx,y+h*.5f,4,amber,4);
        label(name,x+w*.5f,y+h*.5f,Type::action,lit?ink:pearl,.5f,w-62);
    }
    // Position is the text's optical centre line. Alignment ranges from start to end.
    void label(const FString& str,float x,float y,float size,Color co,float align=0,float fit=0,bool title=false,bool enlarge=true)
    {
        if (str.IsEmpty()) return;
        flush();
        float w=0,h=0;
        UFont* font=title ? heading : body;
        hud.GetTextSize(str,w,h,font);
        // Never rescale hit numbers or counters twice. Width-limited labels are fit after scaling.
        if(enlarge&&!title&&size<=34)size*=u.access.textScale();
        // Match the optical weight of the workshop lettering without changing combat text.
        const bool atelier=menuType();
        float factor=size*(title ? 1.f : atelier?1.115f:1.085f)/FMath::Max(1.f,h);
        if (fit>0 && w*factor>fit) factor=fit/w;
        XY pos=pixel({x-align*w*factor,y-h*factor*.5f});
        const float left=FMath::RoundToFloat(pos.X),topY=FMath::RoundToFloat(pos.Y);
        if(u.access.contrast&&co.GetLuminance()>.12f){
            const auto border=opacity(ink,.96f*co.A);
            for(float d:{-1.f,1.f}){
                hud.DrawText(str,border,left+d,topY,font,factor*scale);
                hud.DrawText(str,border,left,topY+d,font,factor*scale);
            }
        }
        if(atelier&&!title&&!u.access.contrast)hud.DrawText(str,opacity(co,.42f*co.A),left+FMath::Max(1.f,scale*.65f),topY,font,factor*scale);
        hud.DrawText(str,co,left,topY,font,factor*scale);
    }
    void title(const FString& str,float x,float y,float size,Color co=pearl,float align=0,float fit=0)
    {
        label(str.ToUpper(),x,y,size,co,align,fit,true);
    }
    #include "Lexicon.inl"
    #include "ChoiceIcons.inl"
    // Keep the original tokens for glossary hit testing. Only line breaks
    // change, so a number and its unit stay together in either language.
    using TextRows=TArray<FString,TInlineAllocator<6>>;
    static bool joinedWords(const TArray<FString>& words,const WordRunes& codes,int index){
        const FString& left=words[index];
        const FString& right=words[index+1];
        if(left.IsEmpty()||right.IsEmpty())return false;
        // One highlighted name (including all the words of a Power).
        if(codes.Num()&&codes[index]&&codes[index]==codes[index+1])return true;
        const TCHAR last=left[left.Len()-1];
        if(last==TCHAR('%')&&right==TEXT("de")&&index+2<words.Num()&&words[index+2].StartsWith(TEXT("PV")))return true;
        if(left==TEXT("de")&&(right.StartsWith(TEXT("PV"))||(codes.Num()&&codes[index+1]==Guard)))return true;
        if(last==TCHAR('%'))return right.StartsWith(TEXT("HP"));
        // Include the counted noun as well as time, range and health.
        return FChar::IsDigit(last)&&(right[0]==TCHAR('%')||FChar::IsAlpha(right[0]));
    }
    // A lone word or a measurement at the very bottom is hard to scan.
    // Break after a sentence when possible, without adding a line or
    // reducing the type size. Only the final two rows can change.
    void balanceTail(const TArray<FString>& words,const WordRunes& codes,TextRows& rows,int start,float size,float fit){
        if(rows.Num()<2)return;
        FString& prev=rows.Last(1);
        FString& last=rows.Last();
        if(last.Len()*3>=prev.Len()&&last.Contains(TEXT(" ")))return;
        int cut=prev.Len(),pos=cut;
        for(int j=start-1;j>0;--j){
            pos-=words[j].Len();
            if(pos<2||pos*2<prev.Len())break;
            const int gap=pos--;
            if(joinedWords(words,codes,j-1))continue;
            cut=gap;
            const int count=last.Len()+prev.Len()-cut;
            if(prev[cut-2]==TCHAR('.')||count*5>=prev.Len()*2)break;
        }
        if(cut==prev.Len())return;
        FString next=prev.Mid(cut)+TEXT(" ")+last;
        if(width(next,size)>fit)return;
        prev.LeftInline(cut-1,EAllowShrinking::No);
        last=MoveTemp(next);
    }
    void wrapLines(const TArray<FString>& words,const WordRunes& codes,TextRows& rows,float size,float fit){
        rows.Reset();
        int start=0;
        FString row;
        for(int i=0;i<words.Num();++i){
            const int first=i;
            FString part=words[i];
            while(i+1<words.Num()&&joinedWords(words,codes,i)){
                part+=TEXT(" ");part+=words[++i];
            }
            if(row.IsEmpty()){row=MoveTemp(part);continue;}
            FString next=row+TEXT(" ")+part;
            if(width(next,size)>fit){
                rows.Add(MoveTemp(row));
                start=first;
                row=MoveTemp(part);
            }else row=MoveTemp(next);
        }
        rows.Add(MoveTemp(row));
        balanceTail(words,codes,rows,start,size,fit);
    }
    float fitRows(const TArray<FString>& words,const WordRunes& codes,TextRows& rows,float size,float fit,float room,int maximum){
        // Use the final lines for drawing too. A second scale pass could
        // otherwise wrap at different points and overlap the next control.
        size=FMath::RoundToFloat(size*u.access.textScale());
        for(;;size-=1){
            wrapLines(words,codes,rows,size,fit);
            if(size<=14||(rows.Num()<=maximum&&((rows.Num()-1)*1.22f+.64f)*size<=room))return size;
        }
    }
    int drawRows(const WordRunes& codes,const TextRows& rows,float x,float y,float size,float fit,Color co,float align,bool rich,bool fitted){
        int cursor=0;
        for(const FString& row:rows){
            if(rich)illuminated(row,x,y,size,fit,co,align,codes,cursor);
            else label(row,x,y,size,co,align,fit,false,!fitted);
            y+=size*1.22f;
        }
        return rows.Num();
    }
    int paragraph(const FString& str,float x,float y,float size,float fit,Color co,float align=0,bool rich=false,bool fitted=false,int hero=-1)
    {
        TArray<FString> words;
        str.ParseIntoArrayWS(words);
        if(rich&&!fitted)size*=u.access.textScale();
        TextRows rows;
        WordRunes codes;
        if(rich)identify(words,codes,hero);
        wrapLines(words,codes,rows,size,fit);
        return drawRows(codes,rows,x,y,size,fit,co,align,rich,fitted);
    }
    void set(Page page)
    {
        if (u.page==page) return;
        if (page==Page::Company&&u.page==Page::Home) {u.lobby.wantPublic=true;u.lobby.resume=false;}
        u.page=page;
        u.sound=2;
    }
    void request(Action a,int i=0) { u.action=a; u.index=i; u.sound=2; }
    void focus(int index)
    {
        if (index!=u.focus)
        {
            if (!u.sound && age>.05f) u.sound=1;
            u.focus=index;
        }
    }
    void nav(int count,int step=1)
    {
        int delta=step==1 ? dy : dy*step+dx;
        if (delta) focus(((u.focus+delta)%count+count)%count);
    }
    bool over(float x,float y,float w,float h) const
    {
        return mx>=x && mx<x+w && my>=y && my<y+h;
    }
    bool hit(float x,float y,float w,float h) const { return click && over(x,y,w,h); }
    bool selected(int i,float x,float y,float w,float h)
    {
        if (moved && over(x,y,w,h)) focus(i);
        return u.focus==i;
    }
    bool button(int i,const FString& str,float x,float y,float w,float h=58,bool available=true,Color accent=amber)
    {
        bool on=selected(i,x,y,w,h);
        bool active=on && available;
        float mid=y+h*.5f;
        actionFace(x,mid-h*.5f,w,h,str,active,accent);
        if(!available){
            box(x,y,w,h,opacity(ink,.52f));
            line({x+14,mid+6},{x+26,mid-6},fog,2);
            line({x+w-26,mid+6},{x+w-14,mid-6},fog,2);
        }
        return on && (accept || hit(x,y,w,h));
    }
    void arch()
    {
        // The archivolt follows the three-dimensional hero in the central bay.
        float x=1136.f;
        const float radius=330;
        float apex=62, shoulder=apex+radius*1.73205f;
        for (float d:{-1.f,1.f})
        {
            for (float inset : {0.f,13.f})
            {
                float rad=radius-inset;
                auto at=[&](float f)
                {
                    float a=PI*f/3;
                    return XY(x+d*rad*(2*FMath::Cos(a)-1),shoulder-2*rad*FMath::Sin(a));
                };
                Color glint=opacity(amber,inset==0 ? .5f : .24f);
                for (int i=0;i<84;++i)
                {
                    XY a=at(i/84.f),b=at((i+1)/84.f);
                    line(a,b,glint,inset==0 ? 1.65f : 1.f);
                    if (inset==0 && i%14==0)
                    {
                        XY jewel=at(i/84.f);
                        diamond(float(jewel.X),float(jewel.Y),4.5f,amber);
                    }
                }
                float px=x+d*rad;
                line({px,shoulder},{px,749},glint);
                if (inset==0)
                {
                    star(px,shoulder,15,amber);
                    diamond(px,749,6,brass);
                }
            }
            line({x+radius*d,749},{x+radius*d-48*d,782},opacity(amber,.48f));
            line({x+radius*d-48*d,782},{x+radius*d-142*d,782},opacity(amber,.48f));
        }
        star(x,apex,27,amber);
        diamond(x,apex+34,4,amber);
        // Cinders drift towards the arch. No animation affects input coordinates.
        if(u.access.reducedMotion)return;
        for (int i=0;i<46;++i)
        {
            float k=FMath::Fmod(i*.627f+u.time*(.026f+.006f*(i%4)),1.f);
            float px=x+FMath::Sin(i*4.13f)*415+FMath::Sin(i+u.time*.73f)*25;
            float py=790-k*715;
            float alpha=FMath::Sin(k*PI)*(.51f+.32f*FMath::Sin(i+u.time*3));
            if (i%6==0) star(px,py,4.3f,opacity(gilding,alpha));
            else diamond(px,py,1.3f+(i%3)*.45f,opacity(amber,alpha));
        }
    }
    void cloth()
    {
        constexpr float center=360;
        float top=-y0;
        box(55,top,610,827-top,opacity(ink,.82f));
        tri({55,827},{665,827},{center,910},opacity(ink,.82f));
        for (float d : {-1.f,1.f})
        {
            float x=center+305*d;
            XY end(x,827);
            line({x,top},end,opacity(brass,.73f),2.5f);
            line(end,{center,910},opacity(brass,.73f),2.5f);
            line({x-d*11,top},{x-d*11,818},opacity(amber,.57f));
            line({x-d*11,818},{center,898},opacity(amber,.57f));
            for (int j=0;j<4;++j)
            {
                float band=26.f+j*14;
                float startX=x-d*(band+14);
                tri({startX,top},{startX+d*26,top},{startX,798-j*90.f},
                    opacity(steel,.16f),opacity(steel,.03f),opacity(steel,0));
            }
            for (int i=0;i<6;++i)
            {
                float y=28+i*151.f;
                diamond(x-d*5.5f,y,4.25f,brass);
            }
            star(x-d*12,817,14,amber);
        }
    }
    void backdrop(bool hero=false)
    {
        float h=900+2*y0,w=1600+2*x0;
        if (hero)
        {
            fade(-x0,-y0,x0+474,h,opacity(ink,.97f),opacity(ink,.88f));
            fade(474,-y0,x0+486,h,opacity(ink,.88f),opacity(ink,0));
            fade(-x0,686+y0,w,214,opacity(ink,0),opacity(ink,.88f),true);
            fade(-x0,-y0,w,140,opacity(ink,.57f),opacity(ink,0),true);
            arch();
            if (u.page==Page::Home) cloth();
        }
        else
        {
            box(-x0,-y0,w,h,opacity(ink,.8f));
            fade(-x0,-y0,w,h,opacity(ink,.08f),opacity(ink,.56f),true);
            trim(30-x0,30-y0,w-60,h-60,opacity(amber,.55f),61);
        }
    }
    // The same off-centre tips and cleavage plane as the pickup in the field.
    void shardIcon(float x,float y,float h)
    {
        auto at=[=](float a,float b){return XY(x+a*h,y+b*h);};
        const XY tip=at(.49f,-1),cap=at(.34f,-.57f),left=at(-.33f,-.42f),
            side=at(-.46f,-.05f),ridge=at(-.08f,.01f),edge=at(.38f,-.09f),
            low=at(.15f,.61f),base=at(-.42f,1);
        const Color sun=hex(0xfff0b0),lit=hex(0xffd56a),ore=hex(0xe8ac32),
            shade=hex(0xb87316),dark=hex(0x79400d);
        tri(tip,cap,left,sun);
        tri(tip,edge,cap,ore);
        tri(left,cap,ridge,lit,lit,sun);
        tri(cap,edge,ridge,lit,ore,lit);
        tri(left,ridge,side,ore);
        tri(side,ridge,base,shade,lit,ore);
        tri(ridge,edge,low,shade,dark,shade);
        tri(ridge,low,base,shade,ore,lit);
    }
    void bank()
    {
        float tx=1510;
        const bool singular=useEnglish?p.coins==1:p.coins<2;
        FString text=num(p.coins)+(singular ? SKY_TEXT("  éclat") : SKY_TEXT("  éclats"));
        float w=width(text,25*u.access.textScale());
        if (u.page==Page::Home) {
            tx=1540;
            // Feather both edges so the sun remains continuous beneath the counter.
            tri({1215,0},{1600,0},{1600,210},opacity(ink,0),opacity(ink,.57f),opacity(ink,0));
        }
        if (u.page==Page::Pilots)
            tablet(tx-w-63,41,w+93,58,opacity(ink,.86f),opacity(brass,.86f));
        shardIcon(tx-w-24,70,18);
        label(text,tx,70,25,amber,1);
    }
    void top(const FString& str,bool showBank=true,bool divider=true)
    {
        crest(111,70,27,amber);
        label(SKY_TEXT("S I L L A G E"),158,70,22,amber);
        if (showBank) bank();
        title(str,84,156,Type::page,pearl,0,1250);
        if(!divider)return;
        fade(85,195,1200,20,opacity(brass,.06f),opacity(ink,0));
        line({86,215},{1510,215},opacity(brass,.69f));
        line({86,215},{240,215},amber,2);
        diamond(86,215,5,amber);
        diamond(240,215,4,amber);
        diamond(1510,215,5,amber);ring(1491,215,6,brass,4);diamond(1476,215,3,brass);
    }
    FString shortcut(const TCHAR* keyboard,const TCHAR* controller,const FString& caption)const
    {
        return FString(u.padHints?controller:keyboard)+TEXT("   ")+caption;
    }
    bool back()
    {
        bool hot=over(68,806,236,62);
        Color c=hot ? amber : fog;
        arrow(95,838,-1,c);
        const bool padBack=u.padHints&&(u.page==Page::Tree||u.page==Page::Log||u.page==Page::Inventory||
            u.page==Page::Sheet||u.page==Page::Beast||u.inspectPowers);
        label(padBack?lang(TEXT("B    Back"),TEXT("B    Retour")):SKY_TEXT("Échap    Retour"),122,838,24,c);
        return esc || (click && hot);
    }
    #include "BannerUI.inl"
    #include "Atlas.inl"
    #include "FirstRunUI.inl"
    #include "FamiliarUI.inl"
    #include "ChosenMenus.inl"

    FString bind(Binding b) const { return keyName(s.key(int(b))); }
    FString movement() const { return bind(Up)+TEXT(" ")+bind(Left)+TEXT(" ")+bind(Down)+TEXT(" ")+bind(Right); }
    void gauge(float x,float y,float w,float h,float value,float maxValue,Color c)
    {
        float fill=FMath::Clamp(value/FMath::Max(.001f,maxValue),0.f,1.f);
        box(x,y,w,h,opacity(fog,.23f));
        box(x,y,w*fill,h,c);
        if (fill>.01f) box(x+w*fill-2,y,2,h,pearl);
    }
    void bearing(flight::V world,Color co)
    {
        FVector v=hud.Project(FVector(world.x*100,world.y*100,0));
        XY d(v.X/scale-x0-800,v.Y/scale-y0-450);
        double f=FMath::Max(FMath::Abs(d.X)/(775+x0),FMath::Abs(d.Y)/(428+y0));
        if (f<=1) return;
        XY q=XY(800,450)+d/f;
        XY dir=d.GetSafeNormal(), n(-dir.Y,dir.X);
        tri(q+dir*11,q-dir*7+n*10,q-dir*7-n*10,ink);
        tri(q+dir*8,q-dir*5+n*7,q-dir*5-n*7,co);
    }
    // Keep the blocked-weapon symbol recognizable without color or motion.
    void barredBlade(float x,float y,float radius,Color edge)
    {
        const Color ground=hex(0x21112f);
        auto at=[=](float u,float v){return XY(x+u*radius,y+v*radius);};
        for(int j=0;j<24;++j)
        {
            const float a=UE_TWO_PI*j/24, b=UE_TWO_PI*(j+1)/24;
            tri({x,y},at(FMath::Cos(a),FMath::Sin(a)),at(FMath::Cos(b),FMath::Sin(b)),ground);
        }
        ring(x,y,radius,ink,32,0,5);
        ring(x,y,radius,edge,32,0,2.5f);
        quad(at(-.28f,.08f),at(.31f,-.52f),at(.61f,-.61f),at(.52f,-.31f),pearl);
        tri(at(-.28f,.08f),at(.52f,-.31f),at(-.08f,.28f),pearl);
        line(at(-.6f,.6f),at(-.15f,.15f),pearl,radius*.14f);
        line(at(-.52f,-.07f),at(.07f,.52f),pearl,radius*.14f);
        diamond(x-radius*.58f,y+radius*.58f,radius*.13f,pearl);
        line(at(-.65f,-.65f),at(.65f,.65f),ground,radius*.36f);
        line(at(-.72f,-.72f),at(.72f,.72f),edge,radius*.17f);
    }
    void silenceBanner(float cy,Color lilac)
    {
        const float top=cy-32;
        tablet(478,top,644,92,opacity(hex(0x1c0c2c),.97f),lilac);
        fade(489,top+1,302,89,opacity(hex(0x8037b4),.54f),opacity(ink,0));
        barredBlade(525,top+43,28,lilac);
        title(SKY_TEXT("Silence   •   Arme bloquée"),573,top+27,33,pearl,0,410);
        label(bind(Power)+TEXT("    •    ")+SKY_TEXT("Dégâts du pouvoir ×2"),573,top+59,24,gilding,0,410);
        line({1003,top+16},{1003,top+66},opacity(lilac,.62f),1.5f);
        label(num(FMath::CeilToInt(r.eventTime))+SKY_TEXT(" s"),1060,top+41,42,lilac,.5f,86);
        gauge(496,top+81,608,5,r.eventTime,flight::EventDuration,lilac);
    }
    void combatCursor()
    {
        // Leave the native precision cross and the target visible through the centre.
        const XY center(mx,my);
        if(u.pickHover){
            ring(mx,my,7,ink,18,0,4);ring(mx,my,7,pearl,18,0,1.6f);diamond(mx,my,2,jade);return;
        }
        const float flare=u.cursorFlare;
        const float radius=(u.aiming?18.f:22.f)*u.access.cursorScale()+7.f*flare;
        const Color gold=hex(u.access.cursorContrast?0xffffff:0xffed30), light=hex(0xfffff6);
        // Joined bands avoid gaps between the short strokes of a segmented ring.
        constexpr int segments=48;
        const float aa=.5f/scale;
        const Color glow=opacity(gold,u.access.reducedFlash?.08f:.18f+.23f*flare);
        if(u.access.cursorContrast)ring(mx,my,radius,ink,segments,0,14);
        XY prev(1,0);
        for(int i=1;i<=segments;++i)
        {
            const float angle=i*(2.f*PI/segments);
            const XY next=i==segments?XY(1,0):XY(FMath::Cos(angle),FMath::Sin(angle));
            auto band=[&](float inner,float outer,Color from,Color to)
            {
                const XY a=center+prev*(radius+inner),b=center+next*(radius+inner);
                const XY c=center+next*(radius+outer),d=center+prev*(radius+outer);
                tri(a,b,c,from,from,to);
                tri(c,d,a,to,to,from);
            };
            band(-4-aa,-4+aa,opacity(ink,0),ink);
            band(-4+aa,-1.75f-aa,ink,ink);
            band(-1.75f-aa,-1.75f+aa,ink,gold);
            band(-1.75f+aa,1.75f-aa,gold,gold);
            band(1.75f-aa,1.75f+aa,gold,ink);
            band(1.75f+aa,4-aa,ink,ink);
            band(4-aa,4+aa,ink,glow);
            band(4+aa,13+8*flare,glow,opacity(gold,0));
            prev=next;
        }
        for(XY axis : {XY(0,-1),XY(1,0),XY(0,1),XY(-1,0)})
        {
            const XY mid=center+axis*radius, side(-axis.Y,axis.X);
            quad(mid-axis*11,mid+side*8,mid+axis*15,mid-side*8,ink);
            tri(mid-axis*7,mid+side*5,mid-side*5,light);
            tri(mid+axis*10,mid+side*5,mid-side*5,u.aiming?gold:light);
        }
    }

    #include "EncounterUI.inl"
    #include "SkillPortraits.inl"
    #include "ChapterNames.inl"
    #include "ChapterUI.inl"
    #include "FieldUI.inl"
    #include "CombatFiguresUI.inl"
    void play()
    {
        if (esc && !u.lobby.playing) set(Page::Pause);
        float w=1600+x0*2,h=900+y0*2;
        // Keep the player's position and power target legible in a crowd.
        auto project=[this](flight::V p,float z=0.f)
        {
            const FVector screen=hud.Project(FVector(p.x*100,p.y*100,z*100));
            return XY(screen.X/scale-x0,screen.Y/scale-y0);
        };
        if(r.act.active&&flight::guardianShot(r)<0&&!(r.reward&&u.pickOpen)&&!u.lobby.help){
            // Reveal wounds, not an opaque wall of bars above a fresh pack.
            for(int i=0;i<r.nEnemies;++i){
                const auto& foe=r.enemies[i];
                if(!u.access.bars||foe.type>=15||foe.hp<=0||(u.access.bars==1&&foe.hp>=foe.maxHp))continue;
                const XY at=project(foe.p,2.46f*foe.r+.82f);
                if(at.X<24||at.X>1576||at.Y<106||at.Y>801)continue;
                const float length=foe.elite>=0?52.f:33.f;
                const auto tone=foe.chill>0?hex(0x8be1fc):foe.elite>=0?amber:hex(0xf68168);
                box(at.X-length*.5f-2,at.Y-3,length+4,7,opacity(ink,.9f));
                box(at.X-length*.5f,at.Y-1,length*foe.hp/foe.maxHp,3,tone);
            }
            combatFigures(project);
        }
        const float remaining=FMath::Max(r.power.cooldown,r.power.ticks*flight::Dt);
        const bool charged=remaining<=0;
        if (charged && u.combatCursor() && u.hasCursor && ((r.pilot>=1 && r.pilot<=3)||r.pilot==6||r.pilot==7))
        {
            auto target=flight::powerTarget(r,u.cursorWorld);
            if (r.pilot==1)
            {
                auto a=project(r.p),b=project(target);
                XY axis=(b-a).GetSafeNormal(), perp(-axis.Y,axis.X);
                for (int k=0;k<2;++k)
                {
                    XY end=a+axis*(76+k*17);
                    line(end-axis*8+perp*7,end,amber,2);
                    line(end-axis*8-perp*7,end,amber,2);
                }
                if(!r.act.active){
                    float d=FMath::Max(1.f,FMath::Sqrt(target.x*target.x+target.y*target.y)/19.7f);
                    target.x/=d;target.y/=d;
                }
            }
            auto point=project(target);
            ring(point.X,point.Y,11,opacity(ink,.82f),4,0,4.f);
            ring(point.X,point.Y,11,amber,4,0,1.8f);
        }
        auto hero=project(r.p,r.pilot==1?2.12f:2.59f);
        const bool silent=r.event==flight::SilenceEvent;
        const Color lilac=hex(0xe3a6ff);
        if(silent)
        {
            const float elapsed=flight::EventDuration-r.eventTime;
            const float intro=FMath::Clamp(1.f-elapsed/1.9f,0.f,1.f);
            const float fx=s.intensity*.01f;
            const float wave=.5f+.5f*FMath::Cos(elapsed*4.f);
            if(fx>0)
            {
                // A slow violet edge tint, leaving the existing red damage cue on top.
                const Color glow=opacity(hex(0x9c43e1),fx*(.18f+.28f*intro+.065f*wave));
                const Color clear=opacity(glow,0);
                const float span=70+70*intro;
                fade(-x0,-y0,span,h,glow,clear);
                fade(1600+x0-span,-y0,span,h,clear,glow);
            }
            const float radius=19.f+fx*(6*intro+1.5f*wave);
            const float cx=hero.X,cy=hero.Y-radius-9;
            tri({cx-6,hero.Y-7},{cx+6,hero.Y-7},{cx,hero.Y+1},lilac);
            barredBlade(cx,cy,radius,lilac);
            if(intro>0)
            {
                const float alpha=FMath::Min(1.f,intro*4);
                const float caption=cy-radius-23;
                tablet(cx-108,caption-17,216,34,opacity(hex(0x21112f),alpha*.95f),opacity(lilac,alpha));
                label(SKY_TEXT("Arme bloquée"),cx,caption,23,opacity(pearl,alpha),.5f,193);
            }
        }
        else if(u.silenceLifted>0)
        {
            const float a=FMath::Min(1.f,u.silenceLifted*3);
            const float cy=hero.Y-32-(1.f-a)*10;
            tablet(hero.X-105,cy-18,210,36,opacity(ink,.94f*a),opacity(jade,a));
            label(SKY_TEXT("Silence dissipé"),hero.X,cy,23,opacity(jade,a),.5f,186);
            diamond(hero.X,hero.Y-6,6,opacity(jade,a));
        }
        else if(!r.dead&&r.rest<=0)
        {
            tri(hero+XY(-12,-8),hero+XY(12,-8),hero+XY(0,5),ink);
            const int mySeat=u.lobby.playing?u.lobby.seat:0;
            tri(hero+XY(-8,-7),hero+XY(8,-7),hero+XY(0,2),seatTint(mySeat));
            if(u.lobby.playing){
                disc(hero.X,hero.Y-15,8,ink);seatMark(mySeat,hero.X,hero.Y-15,6,seatTint(mySeat));
            }else diamond(hero.X,hero.Y-11,4,pearl);
        }
        if(r.act.active&&!u.lobby.help&&!u.pickOpen)heroReadback(project,hero);
        threatCue(project(r.p));
        if(u.aiming)
        {
            XY origin=project(r.p,.9f);
            XY pointer(mx,my);
            XY d=(pointer-origin).GetSafeNormal();
            for(int j=0;j<4 && (origin-pointer).Size()>65+j*14;++j)
                line(origin+d*(43+j*14),origin+d*(51+j*14),opacity(jade,.87f),2);
        }
        if (u.callTime>0&&u.noticeUntil<=u.time)
        {
            float a=FMath::Min(1.f,u.callTime*4);
            float cy=700+FMath::Min(.33f,u.callTime-.22f)*28;
            float half=FMath::Clamp(width(localized(*u.call),25)*.5f+32,90.f,240.f);
            fade(800-half,cy-19,half,39,opacity(ink,0),opacity(ink,.8f*a));
            fade(800,cy-19,half,39,opacity(ink,.8f*a),opacity(ink,0));
            label(localized(*u.call),800,cy,25,opacity(amber,a),.5f,half*2-22);
        }
        float damage=FMath::Clamp(r.flash*5,0.f,1.f)*s.intensity*(u.access.reducedFlash?.002f:.01f);
        if (damage>.001f)
        {
            Color glow=opacity(ember,.55f*damage), clean=opacity(ember,0);
            fade(-x0,-y0,94,h,glow,clean);
            fade(1506+x0,-y0,94,h,clean,glow);
            fade(-x0,-y0,w,94,glow,clean,true);
            fade(-x0,806+y0,w,94,clean,glow,true);
        }
        float x=32-x0,y=30-y0,b=870+y0,t=1568+x0;
        fade(-x0,-y0,w,141,opacity(ink,.56f),opacity(ink,0),true);
        fade(-x0,b-78,w,108,opacity(ink,0),opacity(ink,.57f),true);
        {
        // Zoom only the two left corner panels, never hit boxes in world space.
        const float hZoom=u.access.hudScale();
        TGuardValue<float> scaleHud(scale,scale*hZoom);
        TGuardValue<float> offsetX(x0,(x0+x)/hZoom-x);
        TGuardValue<float> offsetY(y0,(y0+y)/hZoom-y);
        tablet(x-12,y-10,410,91,opacity(ink,.76f),opacity(amber,.67f));
        float low=r.hp<r.maxHp*.33f ? (u.access.reducedFlash?.65f:.5f+.5f*FMath::Sin(u.time*7)) : 0.f;
        Color hp=Color::LerpUsingHSV(hex(0xDC5248),ember,low);
        menuFace(r.pilot,x+3,y+4,62);
        gauge(x+84,y+12,286,14,r.hp,r.maxHp,hp);
        box(x+84,y+12,286*FMath::Clamp(r.hp/r.maxHp,0.f,1.f),4,opacity(gilding,.26f));
        for (int j=1;j<4;++j) box(x+84+j*71.5f,y+12,1.5f,14,opacity(ink,.57f));
        // A notch stays on the precise threshold, even on a visually
        // rounded HP number. Fill the guard only when a hit can pay.
        if(r.pilot==5&&r.art(0)&&r.pending!=9){
            const bool ready=r.hp>0&&r.hp<r.maxHp*.5f&&r.line.guard<=0&&r.shield<r.shieldCap();
            const float threshold=x+227;
            box(threshold-2,y+11,4,16,ink);
            box(threshold-1,y+12,2,14,pearl);
            diamond(threshold,y+27,6,ink);
            diamond(threshold,y+27,4.5f,ready?jade:pearl);
            if(!ready)diamond(threshold,y+27,2.8f,ink);
        }
        diamond(x+81,y+19,4.5f,amber); diamond(x+373,y+19,4.5f,amber);
        gauge(x+84,y+32,286,4,r.xp,r.need,jade);
        if (r.shield>.1f) gauge(x+84,y+5,286,4,r.shield,r.shieldCap(),pearl);
        const bool inspect6=r.campaign.chapter&&u.page==Page::Play&&!r.reward&&!u.lobby.help&&!u.actChart&&!u.termsOpen&&!u.trialPanel;
        const bool here6=inspect6&&over(x+82,y+31,102,43);
        label(here6?buildLabel():SKY_TEXT("Niv. ")+num(r.level),x+84,y+54,22,here6?amber:jade,0,97);
        if(inspect6&&here6&&click)openJournal();
        FString hpStr=num(FMath::CeilToInt(r.hp))+TEXT(" / ")+num(FMath::CeilToInt(r.maxHp))+SKY_TEXT(" PV");
        if (r.shield>.1f) hpStr+=lang(TEXT("   Shield "),TEXT("   Bouclier "))+num(FMath::CeilToInt(r.shield));
        label(hpStr,x+370,y+54,22,low>0?ember:pearl,1,214);
        if(!r.pilot){
            for(int j=0;j<3;++j){
                const float px=x+18+16*j;
                const bool next=r.signature.strikes==j;
                diamond(px,y+72,next?6.f:4.f,next?(j==2?gilding:pearl):steel);
                if(!next)diamond(px,y+72,2,ink);
            }
        }
        if(r.pilot==1&&r.signature.strikes==1){
            diamond(x+34,y+70,7,gilding);
            diamond(x+34,y+70,4,ink);
            box(x+31,y+69,6,2,pearl);
        }
        if(!r.pilot&&r.art(3)&&r.line.ember>0){
            ring(x+34,y+35,36,jade,8,PI/8,2.5f);
            star(x+62,y+10,9,gilding);
        }
        if(flight::wideFen(r.act)&&r.pilot==5&&r.art(1)){
            // The second pip opens the retreat burst. Keep the last second
            // legible without adding another card over the battlefield.
            for(int j=0;j<3;++j)diamond(x+18+16*j,y+72,5,j>=r.line.streak?steel:r.line.streak<2?amber:jade);
            if(r.line.ember>0)gauge(x+9,y+78,50,3,r.line.ember,2,r.line.streak>=2?jade:amber);
        }
        if(flight::wideFen(r.act)&&r.pilot==3){
            // The two hits can be delivered together. Let a completed pair
            // read as a joined shape even when no half-pair was ever drawn.
            const bool together=u.time>=u.orbPairAt&&u.time-u.orbPairAt<.24f;
            const auto tone=hex(0xd5a6ff);
            if(together)box(x+24,y+71,20,2,tone);
            for(int j=0;j<2;++j){
                const float px=x+24+j*20;
                const bool lit=together||(!j&&r.line.guard>0);
                ring(px,y+72,5,lit?tone:steel,10,0,1.5f);
                if(lit)diamond(px,y+72,3.5f,pearl);
            }
            if(r.art(2)&&r.line.ember>0&&!r.signature.lock)gauge(x+9,y+78,50,3,r.line.ember,4,jade);
        }
        if((r.pilot==8&&(r.art(0)||r.art(1)))||(flight::wideFen(r.act)&&r.pilot==6&&(r.art(0)||r.art(3)))){
            for(int j=0;j<4;++j){
                const float life=r.line.nodes[j].life;
                diamond(x+12+15*j,y+72,5,!life?steel:life<(r.pilot==6?.25f:1.5f)?amber:jade);
            }
        }
        const bool danger=r.hp<=r.maxHp*.33f;
        if(danger||u.lobby.playing){
            FString status=u.lobby.playing?FString(lang(TEXT("You   "),TEXT("Vous   ")))+u.lobby.party[u.lobby.seat].name:fr(flight::Pilots[r.pilot].name);
            if(danger)status+=r.dead?lang(TEXT("   •   Down"),TEXT("   •   À terre")):lang(TEXT("   •   Low HP"),TEXT("   •   PV faibles"));
            box(x-6,y+84,399,30,opacity(ink,.88f));
            if(u.lobby.playing)seatMark(u.lobby.seat,x+13,y+99,9,seatTint(u.lobby.seat));
            label(status,x+(u.lobby.playing?32:8),y+99,Type::key,danger?ember:jade,0,351);
        }
        }
        if(r.act.active&&flight::guardianShot(r)<0){
            const int activeEffects=int(silent)+int(r.frenzy>0)+int(r.blessed>0)+int(r.skill.active>0);
            float px=800.f-activeEffects*39.f;
            const float py=b-76;
            auto badge=[&](int icon,float seconds,Color color){
                if(seconds<=0)return;
                tablet(px,py-16,74,32,opacity(ink,.94f),opacity(color,.8f));
                if(u.page==Page::Play&&!u.pickOpen&&!u.actChart&&!u.termsOpen&&!u.trialPanel)
                    inspectArea(px,py-16,74,32,runeName(icon),icon);
                runeIcon(icon,px+15,py,.68f);
                label(num(FMath::CeilToInt(seconds))+TEXT("s"),px+64,py+1,17,color,1,33);
                px+=78;
            };
            badge(Silenced,silent?r.eventTime:0,lilac);
            badge(HasteSign,r.frenzy,jade);
            badge(LegionSign,r.blessed,gilding);
            badge(TechniqueSign,r.skill.active,pearl);
            if(u.access.dps){
                box(x-6,y+117,100,27,opacity(ink,.9f));
                label(num(FMath::RoundToInt(u.dps))+lang(TEXT(" DPS"),TEXT(" DPS")),x+44,y+131,18,amber,.5f,87);
            }
        }
        const flight::Enemy* boss=nullptr;
        for (int i=0;i<r.nEnemies;++i)
        {
            const auto& e=r.enemies[i];
            if(e.hp<=0||(e.type<15&&!(r.act.active&&flight::watchLeader(r.act.origins[i],e.type))))continue;
            if(r.act.active&&FMath::Square(e.p.x-r.p.x)+FMath::Square(e.p.y-r.p.y)>24.f*24.f)continue;
            if(!boss||e.type>boss->type)boss=&e;
        }
        const bool showingBoss6=boss&&r.vault.entrance<=0;
        if(r.act.active){
            if(u.page==Page::Play){actNavigation(t,y,b,showingBoss6);if(flight::wideFen(r.act))encounterPrompt();}
        }else{
        tablet(t-349,y-10,362,91,opacity(ink,.75f),opacity(amber,.67f));
        label(clockLabel(r.seconds),t-322,y+17,24,fog,0,121);
        title(SKY_TEXT("Vague  ")+num(r.wave),t-14,y+17,30,pearl,1,173);
        const int remainingFoes=r.nEnemies+r.waiting;
        const int totalFoes=FMath::Max(flight::waveSize(r),remainingFoes);
        gauge(t-322,y+33,307,3,totalFoes-remainingFoes,totalFoes,jade);
        label(SKY_TEXT("Restants  ")+num(remainingFoes)+TEXT("/")+num(totalFoes),t-322,y+55,21,jade,0,140);
        label(fr(flight::Regions[r.biome]),t-14,y+55,21,amber,1,160);
        if(!r.waiting && r.nEnemies<=5)
            for(int i=0;i<r.nEnemies;++i)
                if(r.enemies[i].type<15) bearing(r.enemies[i].p,ember);
        }
        float centerY=y+23;
        if (showingBoss6)
        {
            bearing(boss->p,ember);
            tablet(550,y-9,500,71,opacity(ink,.83f),amber);
            FString name=arcCause(boss->type,boss->type==20?r.campaign.ruler():boss->arcRole?r.campaign.place():-1);
            if(boss->breed>=9&&boss->type>=16&&boss->type<=18){
                const TCHAR* variants[]={
                    lang(TEXT("Thorn Warden"),TEXT("Gardien des ronces")),lang(TEXT("Glassbreaker"),TEXT("Brise-verre")),
                    lang(TEXT("Root Cantor"),TEXT("Chantre des racines")),lang(TEXT("Frost Cantor"),TEXT("Chantre du givre")),
                    lang(TEXT("Burrow King"),TEXT("Roi des terriers")),lang(TEXT("Mirror King"),TEXT("Roi des miroirs"))};
                name=variants[(boss->type-16)*2+(boss->breed==10?1:0)];
            }
            if (boss->elite>=0) name+=TEXT("   •   ")+fr(flight::Elites[boss->elite]);
            if(r.act.active){
                const int site=r.act.origins[boss-r.enemies];
                if(flight::watchLeader(site,boss->type)){
                    const int watch=FMath::Clamp((int(r.act.beat[site])+5)/6,1,3);
                    name=FString(site==2?lang(TEXT("Warden "),TEXT("Sentinelle ")):lang(TEXT("Captain "),TEXT("Capitaine ")))+
                        num(watch)+TEXT("/3   •   ")+name;
                }else if(boss->type>=16&&boss->type<=18)name=FString(lang(TEXT("Mini-boss   •   "),TEXT("Mini-boss   •   ")))+name;
            }
            bool changing=boss->type>=20 && boss->phase && boss->action==0;
            if(changing){
                name=SKY_TEXT("SECONDE PHASE");
                const float span6=flight::changeDuration(r.campaign);
                gauge(585,y+57,430,3,span6-boss->clock,span6,amber);
            }
            label(name,800,y+15,28,changing?ember:pearl,.5f,435);
            gauge(585,y+42,430,8,boss->hp,boss->maxHp,ember);
            diamond(573,y+46,5,amber); diamond(1027,y+46,5,amber);
            diamond(800,y+46,boss->phase?7:4,boss->phase?amber:ink);
            centerY+=83;
        }
        eventTransition(centerY);
        if (!r.act.active&&r.rest>0)
        {
            tablet(620,centerY-20,360,43,opacity(ink,.78f),brass);
            label(SKY_TEXT("Accalmie    •    ")+num(FMath::CeilToInt(r.rest))+SKY_TEXT(" s"),800,centerY,27,jade,.5f);
            if (!r.act.active&&!r.route.active&&(r.wave%5==0 || r.wave%5==4))
            {
                const bool crossing=r.wave%5==0;
                float a=FMath::Clamp(FMath::Min(4.f-r.rest,r.rest)*2.8f,0.f,1.f);
                float yTitle=238+8*(1-a);
                fade(310,yTitle-57,490,116,opacity(ink,0),opacity(ink,.84f*a));
                fade(800,yTitle-57,490,116,opacity(ink,.84f*a),opacity(ink,0));
                label(crossing?SKY_TEXT("P R O C H A I N E   T E R R E"):SKY_TEXT("L E   G A R D I E N   A P P R O C H E"),800,yTitle-26,20,opacity(amber,a),.5f,616);
                title(crossing?fr(flight::Regions[(r.biome+1)%5]):fr(flight::Types[20+r.biome]),800,yTitle+15,47,opacity(pearl,a),.5f,720);
                diamond(415,yTitle+14,6,opacity(amber,a));
                diamond(1185,yTitle+14,6,opacity(amber,a));
            }
        }
        else if (silent) silenceBanner(centerY,lilac);
        else if(r.event>=0)eventPanel(centerY);
        if(!r.act.active)vaultHUD(centerY,b,silent);
        const int mix=r.resonance.fusion;
        if(mix&&r.resonance.lock>30&&!silent&&!r.reward&&s.hints&&u.page==Page::Play){
            const float a=FMath::Clamp((r.resonance.lock-30)/18.f,0.f,1.f);
            const auto tint=mix==1?jade:mix==2?lilac:amber;
            const auto* name=mix==1?lang(TEXT("Steam burst"),TEXT("Choc thermique")):mix==2?
                lang(TEXT("Star prison"),TEXT("Prison astrale")):lang(TEXT("Soul fire"),TEXT("Feu des âmes"));
            tablet(t-298,b-112,312,44,opacity(ink,.82f*a),opacity(tint,.73f*a));
            star(t-266,b-90,11,opacity(tint,a));
            label(name,t-240,b-90,22,opacity(tint,a),0,238);
        }
        for (int i=0;i<r.nZones;++i) if (r.zones[i].kind==flight::Shrine) bearing(r.zones[i].a,amber);

        float pouchLeft=554;
        // Keep key hints in the same place as the timer. Only a ready ability has a full rim.
        {
        const float hZoom=u.access.hudScale();
        TGuardValue<float> scaleHud(scale,scale*hZoom);
        TGuardValue<float> offsetX(x0,(x0+x)/hZoom-x);
        TGuardValue<float> offsetY(y0,(y0+b)/hZoom-b);
        TGuardValue<float> mouseX(mx,(mx-x)/hZoom+x);
        TGuardValue<float> mouseY(my,(my-b)/hZoom+b);
        auto dial=[&](int place,int cast,float left,float period,const FString& shortcut,bool active,bool numbered=true){
            const float cx=x+44+106*place,cy=b-40;
            const bool ready=left<=0;
            Color hue=ready?jade:active?gilding:fog;
            disc(cx,cy,42,opacity(ink,.91f));
            ring(cx,cy,40,brass,40,0,2);
            float fill=FMath::Clamp(1-left/FMath::Max(.1f,period),0.f,1.f);
            auto point=[&](int j){const float a=(j-10)*UE_PI/20;return XY(cx+38*FMath::Cos(a),cy+38*FMath::Sin(a));};
            for(int j=0;j<int(40*fill);++j)line(point(j),point(j+1),ready?jade:amber,3);
            skillPortrait(cx,cy-5,cast,r.pilot,hue,ready||active);
            // The ready flash only tracks the three keyed abilities.
            const float reset=cast<3?u.time-u.figures.ready[cast]:10.f;
            if(ready&&reset>=0&&reset<.55f){
                const float alpha=u.access.reducedFlash?.68f:1-FMath::SmoothStep(.26f,.55f,reset);
                ring(cx,cy,43+(u.access.reducedMotion?0:6*reset),opacity(gilding,alpha),32,0,2);
                star(cx,cy-41,7,opacity(pearl,alpha));
            }
            if(cast<3&&r.act.active&&u.page==Page::Play&&!u.pickOpen&&!u.actChart&&!u.termsOpen&&!u.trialPanel){
                const int symbol=cast==0?Roll:cast==1?Spell:TechniqueSign;
                inspectArea(cx-40,cy-40,80,80,runeName(symbol),symbol);
            }
            if(!ready&&numbered){
                disc(cx,cy-5,27,opacity(ink,.77f));
                label(decimal(FMath::Max(.1f,left)),cx,cy-5,25,pearl,.5f,53);
            }
            tablet(cx-42,cy+24,84,30,deep,ready?jade:brass);
            label(shortcut,cx,cy+39,18,hue,.5f,73);
        };
        const float swingWait=FMath::Max(0.f,r.fire);
        const float swingPeriod=FMath::Max(.1f,flight::attackInterval(r,r.signature.strikes));
        // A chapter opening can hold fire for a minute. That is not the swing.
        const bool swing=!silent&&swingWait>0&&swingWait<=swingPeriod+.35f;
        dial(0,3,swing?swingWait:silent||swingWait>0?swingPeriod:0.f,swingPeriod,
            lang(TEXT("Auto"),TEXT("Auto")),!silent&&swingWait<=0,swing);
        dial(1,0,r.dashCD,r.dashMax,bind(Dash),false);
        dial(2,1,charged?0:remaining,flight::powerDelay(r),bind(Power),r.power.ticks!=0);
        dial(3,2,r.skill.cooldown,flight::techniqueDelay(r),shiftKey(),r.skill.active>0);
        if(silent)label(SKY_TEXT("Dégâts du pouvoir ×2"),x+150,b-101,20,gilding,.5f,222);
        if(r.pilot==8){
            const float edge=ossuaryPanel(x+425,b+35);
            // The satchel is unscaled. Reserve space using the same pivot
            // as the dials and keep the panel clear even at 110% HUD.
            pouchLeft=FMath::Max(pouchLeft,x+(edge-x)*hZoom+12);
        }
        skillHints(x,b);
        }
        tablet(t-298,b-52,312,62,opacity(ink,.74f),opacity(amber,.64f));
        label(num(r.kills)+(r.kills<2 ? SKY_TEXT(" vaincu") : SKY_TEXT(" vaincus")),t-284,b-21,23,pearl,0,130);
        shardIcon(t-138,b-22,14);
        if(r.campaign.chapter){
            // This is gross run income, even after a purchase at the last halt.
            label(SKY_TEXT("Éclats récoltés"),t-69,b-34,18,pearl,.5f,114);
            label(FString(TEXT("+ "))+num(r.coins),t-69,b-10,22,amber,.5f,110);
        }else label(num(r.coins)+((useEnglish?r.coins==1:r.coins<2)?SKY_TEXT("  éclat"):SKY_TEXT("  éclats")),t-14,b-21,Type::bodyText,amber,1,110);
        if(r.act.active&&u.page==Page::Play)actPouch(b,pouchLeft,showingBoss6);
        if (r.pending>0&&!(r.act.active&&r.reward))
        {
            fade(t-280,b-100,293,43,opacity(ink,.09f),opacity(ink,.78f));
            label(fr(flight::stance(r).name),t,b-79,23,amber,1,243);
        }
        if(!r.act.active&&s.hints && r.rest<=0 && !silent && r.attune>10.f){
            tablet(672,b-123,490,44,opacity(ink,.9f),jade);
            label(fr(flight::Sites[r.biome].name)+TEXT("    /    ")+fr(flight::Sites[r.biome].desc),917,b-101,22,jade,.5f,458);
        }else if(!r.act.active&&s.hints && r.rest>0 && r.rest<2.7f){
            tablet(672,b-119,522,42,opacity(ink,.85f),brass);
            label(u.lobby.playing?teamHint():FString(SKY_TEXT("Tab   Statistiques et pouvoir")),933,b-98,22,jade,.5f,492);
        }
    }
    void controlCard(float x,float y)
    {
        tablet(x,y,692,155,opacity(deep,.9f),brass);
        const FString first=u.lobby.playing?teamControls():
            movement()+SKY_TEXT("    Marcher     /     Attaque automatique     /     Échap    Pause");
        label(first,x+346,y+28,22,pearl,.5f,651);
        box(x+22,y+49,648,1,opacity(brass,.8f));
        const FString controls=bind(Dash)+TEXT("   ")+SKY_TEXT("Esquive")+TEXT("     •     ")+
            bind(Power)+TEXT("   ")+fr(flight::Powers[r.pilot].name)+TEXT("     •     ")+
            shiftKey()+TEXT("   ")+fr(flight::Skills[r.pilot].name);
        label(controls,x+346,y+78,23,jade,.5f,651);
        const FString aim=bind(Aim)+SKY_TEXT("    Maintenez pour viser manuellement");
        const FString hints[]={
            aim,
            bind(Power)+((r.pilot>=1&&r.pilot<=3)||r.pilot==6||r.pilot==7?SKY_TEXT("    /    Visez avec la souris"):SKY_TEXT("    /    Lancez votre pouvoir")),
            bind(Dash)+SKY_TEXT("    Esquivez pour traverser les ennemis"),
            lang(TEXT("M    Field map    /    Hover a symbol to inspect it"),TEXT("M    Carte    /    Survolez un symbole pour l’examiner")),
            lang(TEXT("Your shards fly to you within 3.2 m. Keep moving!"),
                 TEXT("À 3,2 m, vos éclats viennent à vous sans vous arrêter.")),
            SKY_TEXT("Échap    Pause, cartes et guide de combat")};
        const int tip=s.hints?int((u.time-u.entered)/6)%(u.lobby.playing?5:6):0;
        label(hints[tip],x+346,y+121,21,fog,.5f,651);
    }
    #include "ChallengeUI.inl"
    #include "PickUI.inl"
    #include "GlossaryUI.inl"
    #include "SurveyUI.inl"
    void draft()
    {
        if(r.gift==flight::Caravan){caravan();return;}
        if(r.act.active){
            if(u.lobby.playing&&r.reward)councilDraft();else set(Page::Play);
            return;
        }
        backdrop();
        bool peak=flight::overdrive(r);
        const bool evolve=r.gift==flight::Evolution,loot=r.gift==flight::Legendary;
        const bool calling=r.gift==flight::Calling;
        const bool guided=!(peak||evolve||loot||calling);
        bool rare=r.premium || peak || evolve || loot || calling;
        int count=r.choice[0]==r.choice[1] ? 1 : (r.choice[0]==r.choice[2] ? 2 : 3);
        Color accent=rare ? gilding : amber;
        if(calling){
            label(fr(flight::Pilots[r.pilot].name),800,72,25,jade,.5f);
            title(SKY_TEXT("Choisissez votre spécialisation"),800,144,58,pearl,.5f,1290);
            label(SKY_TEXT("Ce choix engage votre héros pour cette partie seulement."),800,216,24,fog,.5f,1250);
        }else if(evolve || loot){
            label(evolve?fr(flight::Powers[r.pilot].name):SKY_TEXT("BUTIN LÉGENDAIRE"),800,72,25,jade,.5f);
            title(evolve?SKY_TEXT("Faites évoluer votre pouvoir"):SKY_TEXT("Choisissez votre relique"),800,144,61,pearl,.5f,1220);
            label(evolve?SKY_TEXT("Une seule voie pour le reste de la partie."):
                SKY_TEXT("Chaque objet remplace celui du même type pour cette partie."),800,216,24,fog,.5f,1250);
        }
        else if (peak)
        {
            label(SKY_TEXT("APOGÉE"),800,72,25,amber,.5f);
            title(SKY_TEXT("Prêtez serment"),800,148,63,pearl,.5f,1200);
            label(r.pending>0 ? SKY_TEXT("Ce choix remplace le serment actif    /    ")+fr(flight::stance(r).name)
                              : SKY_TEXT("Un seul serment peut vous lier à la fois."),800,219,25,fog,.5f,1180);
        }
        else
        {
            label(rare?SKY_TEXT("BUTIN RARE"):SKY_TEXT("NIVEAU  ")+num(r.level),800,48,Type::bodyText,accent,.5f);
            title(SKY_TEXT("Choisissez une carte"),800,108,Type::page,pearl,.5f,1200);
        }
        if (dx || dy) focus((u.focus+count+dx+dy)%count);
        const int hotkey=digit(u.key);
        const float cardTop=guided?162.f:275.f;
        const float cardHeight=guided?409.f:448.f;
        // Resolve focus once before drawing. A stationary mouse must yield to the keyboard.
        if(hotkey>0&&hotkey<=count)focus(hotkey-1);
        else if((moved||age==0)&&!dx&&!dy){
            for(int i=0;i<count;++i)if(over(143+(3-count)*223.f+i*446.f,cardTop,422,cardHeight))focus(i);
        }
        for (int i=0;i<count;++i)
        {
            int id=r.choice[i];
            const auto& perk=flight::offering(r,i);
            float x=143+(3-count)*223.f+i*446.f;
            const bool picked=preview()==i;
            const bool hovered=u.focus==i;
            bool on=picked||hovered;
            float y=cardTop+8+20*FMath::Exp(-age*12)-(on?10:0);
            Color tint=flight::rareCard(id) || peak ? gilding : (on ? amber : fog);
            Color rim=on ? amber : brass;
            tablet(x,y,422,cardHeight,on?opacity(flight::rareCard(id)||peak?crimson:azure,.98f):opacity(ink,.96f),rim);
            if(on){
                const Color edge=picked?jade:amber;
                fade(x+11,y+6,400,190,opacity(edge,.12f),opacity(edge,0),true);
                trim(x+6,y+6,410,cardHeight-12,edge,33);
                box(x+24,y+2,374,picked?5:2,edge);
                if(picked){
                    ring(x+211,y+17,12,jade,4,0,2);
                    line({x+205,y+17},{x+210,y+21},jade,2);
                    line({x+210,y+21},{x+217,y+12},jade,2);
                }
            }
            diamond(x+211,y+cardHeight,5,rim);
            float topY=y;
            if(guided)y-=32;
            diamond(x+47,topY+48,20,opacity(tint,.17f));
            if(loot)relic(x+211,y+101,57,id,i==1?jade:gilding);
            else if(guided&&flight::classArt(id)){
                const int a=id-flight::NPerks;
                const auto artTone=flight::rareCard(id)?gilding:jade;
                ring(x+211,y+100,48,artTone,a%2?6:4,u.time*.12f,2);
                ring(x+211,y+100,43,opacity(artTone,.43f),16,-u.time*.18f,1);
                choiceIcon(offeredMark(id),r.pilot,x+211,y+100,31,artTone);
                for(int m=0;m<=a;++m)diamond(x+211+13*(m-.5f*a),y+154,4,artTone);
            }
            else if(evolve||calling){
                const Color pathTint=i==0?jade:i==1?gilding:ember;
                ring(x+211,y+100,57,pathTint,i==0?4:i==1?6:32,0,2);
                choiceIcon(offeredMark(id),r.pilot,x+211,y+100,36,pathTint);
                for(int j=0;j<=i;++j)diamond(x+211+(j-i*.5f)*17,y+168,5,pathTint);
            }else choiceSeal(x+211,y+100,guided?47:59,offeredMark(id),r.pilot,tint);
            label(num(i+1),x+47,topY+48,23,tint,.5f);
            const TCHAR* group=calling?SKY_TEXT("Voie"):evolve?SKY_TEXT("Évolution"):loot?(i==0?SKY_TEXT("Arme"):i==1?SKY_TEXT("Armure"):SKY_TEXT("Repos")):peak ? SKY_TEXT("Serment") : id<15 ? SKY_TEXT("Arme") : id<25 ? SKY_TEXT("Esquive")
                                : id<35 ? SKY_TEXT("Pouvoir") : id<45 ? SKY_TEXT("Réaction") : id<55 ? SKY_TEXT("Survie") : SKY_TEXT("Rare");
            if(guided){
                const bool rarePick=flight::rareCard(id);
                const auto accentCard=rarePick?gilding:flight::classArt(id)?jade:fog;
                const auto* className=flight::classArt(id)?lang(TEXT("Class art"),TEXT("Art de classe")):
                    id==55?SKY_TEXT("Arme"):id==56?SKY_TEXT("Pouvoir"):id==57?SKY_TEXT("Esquive"):
                    id==58?SKY_TEXT("Survie"):id==59?SKY_TEXT("Réaction"):group;
                label(className,x+387,topY+30,19,tint,1,129);
                label(rarePick?lang(TEXT("RARE"),TEXT("RARE")):lang(TEXT("COMMON"),TEXT("COMMUN")),x+387,topY+53,17,accentCard,1,117);
                if(rarePick)diamond(x+395,topY+53,4,accentCard);
            }else label(group,x+382,topY+48,Type::key,tint,1,129);
            title(fr(perk.name),x+211,y+204,Type::card,pearl,.5f,361);
            flourish(x+211,y+237,168,rim);
            if(guided){
                const int rank=r.stack(id);
                const FString rankText=rank?FString::Printf(TEXT("%d → %d / 3"),rank,rank+1):TEXT("1 / 3");
                label(rankText,x+211,topY+139,21,rank?jade:amber,.5f,183);
                label(rankLine(id,rank,true),x+211,topY+227,22,jade,.5f,390);
                paragraph(rankEffect(id),x+211,topY+253,21,374,pearl,.5f,true);
                int names=cardTerms(id);
                int k=0;
                for(int t=1;t<=LastRune;t*=2)if(names&t){
                    float cx=x+373-29*k++;
                    runeIcon(t,cx,topY+79,.83f);
                    if(over(cx-14,topY+65,28,28))wordFocus=t;
                }
            }else{
                const auto note=fr(perk.desc);
                paragraph(note,x+211,y+267,22,365,pearl,.5f,true);
                if(hovered&&over(x,cardTop,422,cardHeight)){
                    const FString rule=calling||evolve?lang(TEXT("One path for this run. The other choices will close."),TEXT("Une voie pour cette partie. Les autres choix seront fermés.")):
                        peak?(r.pending?FString(lang(TEXT("Replaces "),TEXT("Remplace ")))+fr(flight::stance(r).name):FString(lang(TEXT("Only one oath can be active at a time."),TEXT("Un seul serment actif à la fois.")))):
                        i<2?FString(lang(TEXT("Replaces "),TEXT("Remplace ")))+fr(flight::Gear[i?r.armour:r.weapon].name):FString(lang(TEXT("Instant healing. Keep both relics."),TEXT("Soin immédiat. Conservez vos deux reliques.")));
                    inspectArea(x,cardTop,422,cardHeight,fr(perk.name),terms(note),rule);
                }
            }
            if(loot&&i<2)label(SKY_TEXT("Équipé")+FString(TEXT("   /   "))+fr(flight::Gear[i?r.armour:r.weapon].name),x+211,y+355,20,jade,.5f,354);
            if (on)
            {
                actionFace(x+61,topY+cardHeight-64,300,49,picked?(confirmed()?lang(TEXT("Confirmed"),TEXT("Confirmé")):lang(TEXT("Deselect"),TEXT("Retirer"))):SKY_TEXT("Choisir"),true,picked?jade:accent);
            }
            // The mouse may still be firing the frame the screen opens.
            // Keyboard selection works as soon as a full frame is visible.
            if(age>0&&((hovered&&accept&&preview()<0)||(age>.16f&&hit(x,cardTop,422,cardHeight))||hotkey==i+1))
                previewChoice(i);
        }
        if(guided){
            const int slot=FMath::Clamp(int(u.focus),0,count-1);
            if(!over(143+(3-count)*223.f+slot*446.f,cardTop,422,cardHeight))wordFocus=0;
            glossary(slot);
        }
        confirmBar(count);
    }
    void brief(float x,float y,float w,const FString& name,const FString& value,Color c=pearl)
    {
        label(name,x,y,Type::bodyText,fog,0,w*.57f);
        label(value,x+w,y,Type::value,c,1,w*.42f);
        box(x,y+26,w,1,opacity(fog,.24f));
    }
    void report()
    {
        bool dead=u.page==Page::Dead;
        backdrop();
        top(dead ? (r.dead ? SKY_TEXT("Dernier souffle") : SKY_TEXT("Fin du combat")) : SKY_TEXT("Répit"),dead);
        if(r.campaign.chapter&&link(810,43,306,buildLabel()))openJournal();
        title(fr(flight::Pilots[r.pilot].name),801,291,48,pearl,0,444);
        label(r.act.active?FString(actTitle()):SKY_TEXT("Vague  ")+num(r.wave)+TEXT("    /    ")+fr(flight::Regions[r.biome]),1498,289,24,jade,1,274);
        if(r.act.active){
            const FString carried=num(FMath::CountBits(uint32(r.loot.held(r.act))));
            const auto* detail=dead&&r.campaign.cleared?
                lang(TEXT("Gear lost this act   •   Earlier deposits safe"),TEXT("Butin perdu cet acte   •   Dépôts précédents conservés")):
                dead?lang(TEXT("Gear lost   •   Act unfinished"),TEXT("Butin perdu   •   Acte inachevé")):
                lang(TEXT("Pending gear   •   Finish the act to keep it"),TEXT("Butin en attente   •   Terminez l’acte pour le garder"));
            label(carried+TEXT("    /    ")+detail,1500,149,23,dead?ember:jade,1,695);
        }
        brief(805,dead?375:349,692,SKY_TEXT("Durée du combat"),clockLabel(r.seconds));
        brief(805,dead?432:394,692,SKY_TEXT("Ennemis vaincus"),num(r.kills));
        brief(805,dead?489:439,692,SKY_TEXT("Pouvoirs lancés"),num(r.casts));
        brief(805,dead?546:484,692,SKY_TEXT("Record de cibles"),num(r.bestPower));
        if(r.campaign.chapter)
            brief(805,dead?603:529,692,lang(TEXT("Shards this act"),TEXT("Éclats de cet acte")),
                  FString(TEXT("+ "))+num(shardsThisAct())+TEXT("   ·   ")+num(r.coins)+lang(TEXT(" total"),TEXT(" au total")),amber);
        else brief(805,dead?603:529,692,SKY_TEXT("Éclats récoltés"),TEXT("+ ")+num(r.coins),amber);
        brief(805,dead?660:574,692,SKY_TEXT("Graine"),FString::Printf(TEXT("%u"),r.seed));
        if (dead && r.dead)
        {
            FString cause=(r.lastHit>=0 && r.lastHit<flight::NTypes)?arcLastHit(r.lastHit):SKY_TEXT("Malédiction");
            label(SKY_TEXT("Coup fatal     /     ")+cause,805,730,26,ember,0,660);
        }
        label(dead ? SKY_TEXT("BATAILLE ACHEVÉE") : SKY_TEXT("JEU EN PAUSE"),93,297,25,amber);
        if (!dead)
        {
            controlCard(805,626);
            nav(7);
            u.back=Page::Pause;
            if (button(0,SKY_TEXT("Reprendre"),93,352,462) || esc) set(r.reward&&!r.act.active?Page::Draft:Page::Play);
            if (button(1,SKY_TEXT("Mes cartes"),93,420,462)) set(Page::Inventory);
            if (button(2,TEXT("G    ")+FString(SKY_TEXT("Art du combat")),93,488,462)||u.key==EKeys::G) set(Page::Guide);
            if (button(3,SKY_TEXT("Réglages"),93,556,462)) set(Page::Options);
            if (button(4,SKY_TEXT("Sauvegarder et revenir au menu"),93,624,462)) request(Action::Suspend);
            if (button(5,SKY_TEXT("Abandonner la partie"),93,692,462,58,true,ember)) set(Page::Abandon);
            if (button(6,SKY_TEXT("Tab   Statistiques et pouvoir"),93,760,462,55)||u.key==EKeys::Tab)openSheet(Page::Pause,0);
            if(r.act.active&&(u.key==EKeys::F8||link(1211,812,286,lang(TEXT("F8   Playtest"),TEXT("F8   Tests"))))){
                set(Page::Play);u.trialPanel=true;u.termsOpen=u.actChart=false;return;
            }
            if (u.key==EKeys::P || link(805,812,392,SKY_TEXT("P   Fiche des pouvoirs")))openSheet(Page::Pause,1);
        }
        else
        {
            if (age<.18f) { click=false; accept=age>0 && u.key==EKeys::Enter; }
            u.back=Page::Dead;
            nav(5);
            if (button(0,SKY_TEXT("Repartir"),93,352,462) || (u.key==EKeys::R && age>0))
            {
                u.pilot=r.pilot; u.seed=0; u.tier=r.route.tier; u.challenge=r.rules.challenge;request(Action::Start);
            }
            if (button(1,SKY_TEXT("Changer de héros"),93,420,462)) {u.seed=0; set(Page::Pilots);}
            if (button(2,lang(TEXT("Masteries"),TEXT("Maîtrises")),93,488,462)) set(Page::Workshop);
            if (button(3,SKY_TEXT("Chroniques"),93,556,462)) set(Page::Log);
            if (button(4,SKY_TEXT("Menu principal"),93,624,462) || esc) set(Page::Home);
            label(SKY_TEXT("R    Rejouer avec le même héros"),95,790,24,fog);
            if(flight::points(p,r.pilot)>0)
                label(SKY_TEXT("Talents disponibles à la sélection du héros"),95,837,22,jade,0,580);
            int earned=FMath::CountBits(p.goals&~u.goalsBefore);
            if (earned>0)
            {
                star(819,786,13,amber);
                label(num(earned)+SKY_TEXT(" succès     /     + ")+num(5*earned)+SKY_TEXT(" éclats"),850,786,26,amber);
            }
            uint32 newPilots=p.pilots&~u.pilotsBefore;
            if (newPilots)
            {
                FString names;
                for (int i=1;i<flight::NPilots;++i)
                    if (newPilots&(1u<<i)) names+=TEXT("   /   ")+fr(flight::Pilots[i].name);
                crest(818,839,18,jade);
                label(SKY_TEXT("Débloqué")+names,850,835,25,jade,0,654);
            }
        }
    }
    void confirm()
    {
        bool quit=u.page==Page::Exit;
        backdrop();
        crest(800,250,65,amber);
        title(quit ? SKY_TEXT("Quitter le jeu ?") : SKY_TEXT("Abandonner la partie ?"),800,368,59,pearl,.5f);
        label(quit ? SKY_TEXT("Vos progrès sont enregistrés sur cet appareil.") : lang(TEXT("You keep collected shards. Ground drops and unsecured gear will be lost."),
            TEXT("Vous gardez les éclats ramassés. Les éclats au sol et le butin en attente seront perdus.")),800,450,27,fog,.5f,1372);
        if (dx || dy) focus(1-u.focus);
        if (button(0,SKY_TEXT("Annuler"),442,545,343,65) || esc) set(quit ? Page::Home : Page::Pause);
        if (button(1,quit ? SKY_TEXT("Quitter") : SKY_TEXT("Abandonner"),816,545,343,65,true,ember))
            request(quit?Action::Quit:Action::Abandon);
    }

    #include "ReadabilityUI.inl"
    #include "PreferencesUI.inl"
    void setKey(int slot,FKey key)
    {
        FString k=key.GetFName().ToString();
        FCStringAnsi::Strncpy(s.keys[slot],TCHAR_TO_ANSI(*k),32);
    }
    void controls()
    {
        backdrop();
        top(SKY_TEXT("Commandes"),false);
        bool listening=u.binding>=0;
        if (listening)
        {
            if (esc) u.binding=-1;
            else if (u.key.IsValid())
            {
                FKey k=u.key;
                if (k.IsAnalog() || k.IsGamepadKey() || k==EKeys::MouseScrollUp || k==EKeys::MouseScrollDown ||
                    k.GetFName().ToString().Len()>31)
                    u.sound=3;
                else
                {
                    FKey old=s.key(u.binding);
                    for (int j=0;j<BindCount;++j) if (k==s.key(j)) setKey(j,old);
                    setKey(u.binding,k);
                    u.binding=-1;
                    request(Action::Settings);
                }
            }
        }
        else nav(BindCount+2);
        const TCHAR* names[]={SKY_TEXT("Haut"),SKY_TEXT("Gauche"),SKY_TEXT("Bas"),SKY_TEXT("Droite"),SKY_TEXT("Esquive"),SKY_TEXT("Pouvoir"),SKY_TEXT("Visée manuelle")};
        for (int i=0;i<BindCount;++i)
        {
            float y=256+i*72.f;
            if (!listening && moved && over(88,y,808,61)) focus(i);
            bool on=u.focus==i;
            Color co=on ? jade : pearl;
            fade(88,y,808,61,on ? azure : deep,opacity(deep,.5f));
            if (on) box(88,y,3,61,co);
            label(names[i],120,y+30,27,co);
            label(u.binding==i ? SKY_TEXT("Appuyez sur une touche") : keyName(s.key(i)),848,y+30,26,u.binding==i?amber:co,1,401);
            if (!listening && on && (hit(88,y,808,61) || accept)) {u.binding=i; u.sound=2;}
        }
        if (listening)
        {
            label(SKY_TEXT("Échap    Annuler"),92,838,24,amber);
        }
        else
        {
            for (int i=0;i<2;++i)
            {
                if (button(BindCount+i,i?SKY_TEXT("Rétablir AZERTY"):SKY_TEXT("Rétablir QWERTY"),1014,256+i*75.f,449,61))
                {
                    Settings preset;
                    FMemory::Memcpy(s.keys,preset.keys,sizeof(s.keys));
                    if (i) { setKey(Up,EKeys::Z); setKey(Left,EKeys::Q); }
                    request(Action::Settings);
                }
            }
            if (back()) set(Page::Options);
        }
        paragraph(SKY_TEXT("Sélectionnez une action et appuyez sur la touche ou le bouton de souris à utiliser."),1017,465,26,430,pearl);
        paragraph(SKY_TEXT("Si une touche sert déjà à une autre action, les deux sont échangées."),1017,614,24,428,fog);
    }
    #include "CombatGuideUI.inl"
    void credits()
    {
        backdrop();
        crest(800,171,80,amber);
        title(SKY_TEXT("Sillage"),800,281,94,pearl,.5f);
        label(SKY_TEXT("LE SERMENT DES CENDRES"),800,369,26,amber,.5f);
        flourish(800,427,439,brass);
        label(SKY_TEXT("Conception, développement, art et musique"),800,502,25,fog,.5f);
        label(SKY_TEXT("Codex    /    Projet Surprise"),800,551,31,pearl,.5f);
        label(SKY_TEXT("Créé avec Unreal Engine 5 et Blender"),800,650,24,pearl,.5f);
        label(SKY_TEXT("Cinzel et Outfit     •     SIL Open Font License 1.1"),800,694,23,fog,.5f);
        label(TEXT("Sillage uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere."),800,766,19,fog,.5f,1430);
        label(TEXT("Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved."),800,797,19,fog,.5f,1410);
        if (back()) set(Page::Home);
    }
    void workshop()
    {
        backdrop();
        top(lang(TEXT("Masteries"),TEXT("Maîtrises")));
        const TCHAR* seals[]={lang(TEXT("Beacon lit   •   +6 shield"),TEXT("Relais allumé   •   +6 de bouclier")),
            lang(TEXT("Enter a beacon or crypt   •   Dodge ready"),TEXT("Entrée au relais ou dans la crypte   •   Esquive prête")),
            lang(TEXT("Beacon lit   •   Shift recovers 3s"),TEXT("Relais allumé   •   Maj récupère 3 s")),
            lang(TEXT("Beacon lit   •   Power recovers 4s"),TEXT("Relais allumé   •   Pouvoir récupère 4 s"))};
        label(lang(TEXT("Permanent training   /   Buy 3 in a row to unlock its bonus for the next run"),TEXT("Formation permanente   /   3 achats sur une ligne activent son bonus à la prochaine partie")),91,237,23,amber,0,935);
        const int row=u.focus/5;
        const int learned=flight::forged(p.meta,row);
        label(num(learned)+TEXT(" / 5      ")+seals[row],91,266,22,learned>=3?jade:pearl,0,920);
        nav(flight::NMeta,5);
        for (int i=0;i<flight::NMeta;++i)
        {
            float x=90+185.f*(i%5), y=309+111.f*(i/5);
            if (hit(x,y,176,95)) focus(i);
            bool on=i==u.focus, owned=p.meta[i]!=0;
            Color co=owned?jade:(on?amber:pearl);
            tablet(x,y,176,95,on?azure:deep,on?amber:opacity(brass,.51f));
            if(flight::forged(p.meta,i/5)>=3)diamond(x+150,y+68,6,jade);
            if (on) diamond(x+2,y+42,5,co);
            if (over(x,y,176,95)) box(x+12,y+90,152,2,co);
            label(fr(flight::Meta[i].name),x+12,y+26,22,co,0,150);
            if (owned)
            {
                diamond(x+23,y+60,6,jade);
                label(SKY_TEXT("Acquis"),x+40,y+60,21,jade);
            }
            else
            {
                star(x+23,y+60,8,amber);
                label(num(flight::cost(i)),x+40,y+60,21,amber);
            }
        }
        int id=u.focus;
        const auto& item=flight::Meta[id];
        int cost=flight::cost(id);
        bool owned=p.meta[id]!=0, canBuy=!owned && p.coins>=cost;
        choiceSeal(1288,351,81,MasteryMarks[id],u.pilot,owned?jade:amber);
        title(fr(item.name),1288,491,39,pearl,.5f,451);
        cardParagraph(fr(item.desc),1288,544,23,424,94,fog,.5f,false);
        const bool shared=id==6||id==7||id==13||id==14;
        label(shared?SKY_TEXT("Coop   •   Groupe, sans cumul"):
            SKY_TEXT("Coop   •   Votre héros uniquement"),1288,656,21,jade,.5f,421);
        FString str=owned ? SKY_TEXT("Déjà acquis") : canBuy ? SKY_TEXT("Acquérir    /    ")+num(cost)+SKY_TEXT(" éclats") : cost-p.coins==1 ? SKY_TEXT("Il manque 1 éclat") : SKY_TEXT("Il manque ")+num(cost-p.coins)+SKY_TEXT(" éclats");
        bool mouseOver=over(1081,692,419,64);
        tablet(1081,692,419,64,canBuy ? (mouseOver?gilding:amber) : azure,brass);
        label(str,1290,724,27,canBuy?ink:fog,.5f,389);
        if ((mouseOver && click) || accept)
        {
            if (canBuy) request(Action::Buy,id);
            else u.sound=3;
        }
        preparationNote();
        if (back()||((u.back==Page::Lobby||u.back==Page::Company)&&u.key==EKeys::F)) set(u.back);
        label(SKY_TEXT("Flèches    Choisir          /          Entrée    Acquérir"),1510,838,23,fog,1);
    }
    // Keep the original bit positions. Hide goals that require later acts.
    static constexpr uint32 actGoals=((1u<<flight::NGoals)-1)&~((1u<<6)|(1u<<7)|(1u<<8)|(1u<<23));
    void records()
    {
        int goals=FMath::CountBits(p.goals&actGoals);
        int foes=FMath::CountBits(p.seenEnemies);
        int found=FMath::CountBits64(p.found);
        int secrets=FMath::CountBits(p.secrets);
        brief(100,386,624,SKY_TEXT("Batailles menées"),num(p.runs));
        brief(100,449,624,lang(TEXT("Most beacons lit"),TEXT("Relais franchis")),num(FMath::Clamp(p.bestWave-1,0,3))+TEXT(" / 3"),amber);
        brief(100,512,624,SKY_TEXT("Plus longue survie"),clockLabel(p.bestSeconds),amber);
        brief(100,575,624,SKY_TEXT("Record d’éliminations"),num(p.bestKills),amber);
        brief(100,638,624,SKY_TEXT("Ennemis vaincus"),num(p.kills));
        brief(100,701,624,SKY_TEXT("Pouvoirs lancés"),num(p.casts));
        brief(842,386,654,SKY_TEXT("Gardiens majeurs vaincus"),num(p.bosses));
        brief(842,449,654,SKY_TEXT("Succès"),num(goals)+TEXT(" / ")+num(FMath::CountBits(actGoals)),jade);
        brief(842,512,654,lang(TEXT("Gear in reserve"),TEXT("Pièces en réserve")),num(u.reserveCount));
        brief(842,575,654,SKY_TEXT("Créatures"),num(foes)+TEXT(" / 25"));
        brief(842,638,654,SKY_TEXT("Cartes communes"),num(found)+TEXT(" / 60"));
        brief(842,701,654,SKY_TEXT("Secrets"),num(secrets));
    }
    FString goalText(int id)const{
        if(id==5)return lang(TEXT("Light the first beacon."),TEXT("Allumez le premier relais."));
        return fr(flight::Goals[id].desc);
    }
    #include "CollectionUI.inl"
    void journal()
    {
        bool inventory=u.page==Page::Inventory;
        backdrop();
        top(inventory ? SKY_TEXT("Mes cartes") : SKY_TEXT("Chroniques"), !inventory);
        if(inventory)menuFace(r.pilot,614,110,78);
        if (inventory && r.pending>0)
        {
            label(SKY_TEXT("SERMENT ACTIF"),763,97,21,amber);
            title(fr(flight::stance(r).name),760,151,36,pearl,0,245);
            paragraph(fr(flight::stance(r).desc),1033,100,24,464,fog);
        }
        if (!inventory)
        {
            const TCHAR* tabs[]={SKY_TEXT("Records"),SKY_TEXT("Succès"),SKY_TEXT("Créatures"),SKY_TEXT("Cartes communes")};
            int section=u.section;
            if (u.key==EKeys::Tab||u.key==EKeys::Gamepad_FaceButton_Left) section=(section+1)%4;
            for (int i=0;i<4;++i)
            {
                float x=87+i*358.f;
                if (hit(x,243,348,61)) section=i;
                bool active=i==section;
                box(x,243,348,61,active ? azure : opacity(deep,.76f));
                if (active || over(x,243,348,61)) box(x,301,348,3,jade);
                label(tabs[i],x+174,273,26,active?jade:pearl,.5f);
            }
            if (u.section!=section) {u.focus=0; u.section=section; u.sound=2;}
        }
        if (back()){
            set(u.back);
            if(u.page==Page::Sheet)u.back=u.returnTo;
        }
        if (!inventory && u.section==0)
        {
            label(u.padHints?lang(TEXT("X    Switch tabs"),TEXT("X    Changer d’onglet")):SKY_TEXT("Tab    Changer d’onglet"),1508,838,23,fog,1);
            records();
            return;
        }
        const FString navigation=u.padHints?
            (inventory?lang(TEXT("D-pad    Browse"),TEXT("Croix    Parcourir")):
             lang(TEXT("D-pad    Browse     •     X    Switch tabs"),TEXT("Croix    Parcourir     •     X    Changer d’onglet"))):
            (inventory?SKY_TEXT("Flèches    Parcourir"):SKY_TEXT("Flèches    Parcourir         /         Tab    Changer d’onglet"));
        bool powers=inventory || u.section==3, goals=u.section==1 && !inventory;
        if(powers&&!inventory)collectionHero();
        int ids[flight::CardCount],count=0;
        for (int i=0;i<(inventory?flight::CardCount:powers?flight::NPerks:goals?flight::NGoals:flight::NTypes);++i)
            if ((!inventory||r.stack(i))&&(!goals||(actGoals&(1u<<i)))) ids[count++]=i;
        if (!count)
        {
            label(SKY_TEXT("Gagnez un niveau pour choisir votre première carte."),800,482,29,fog,.5f);
            return;
        }
        u.focus=FMath::Clamp(u.focus,0,count-1);
        if (count<6) { if (dx||dy) focus((u.focus+count+dx+dy)%count); }
        else nav(count,5);
        int page=u.focus/25,pages=(count+24)/25;
        if (pages>1)
        {
            for (int n : {-1,1})
            {
                float x=n==-1?916.f:1030.f;
                arrow(x,791,n,over(x-24,767,48,48)?jade:fog);
                if (hit(x-24,767,48,48))
                {
                    page=(page+pages+n)%pages;
                    focus(page*25);
                }
            }
            label(num(page+1)+TEXT(" / ")+num(pages),973,791,22,pearl,.5f);
        }
        if (goals) label(SKY_TEXT("+ 5 éclats par succès"),95,791,23,amber);
        auto known=[&](int id)
        {
            if (inventory) return true;
            if (powers) return (p.found & (uint64(1)<<id))!=0;
            return ((goals?p.goals:p.seenEnemies)&(1u<<id))!=0;
        };
        for (int a=page*25;a<FMath::Min(page*25+25,count);++a)
        {
            int id=ids[a],n=a%25;
            bool found=known(id);
            float x=88+195.f*(n%5), y=(inventory?278:343)+83.f*(n/5);
            bool on=selected(a,x,y,185,73);
            Color co=found?jade:on?amber:fog;
            tablet(x,y,185,73,on?azure:opacity(deep,.87f),on?amber:opacity(brass,.49f));
            if (on) diamond(x,y+36,4,amber);
            FString name=goals ? fr(flight::Goals[id].name) : powers ? fr(cardInfo(id).name) : fr(flight::Types[id]);
            if (!found && !goals) name=TEXT("?");
            if (found) star(x+19,y+23,8,co);
            else diamond(x+19,y+23,5,co);
            FString caption=inventory ? (num(r.stack(id))+TEXT(" / ")+num(flight::cardCap(id))) : FString::Printf(TEXT("%02d"),id+1);
            label(caption,x+36,y+21,19,co);
            label(name,x+11,y+50,22,pearl,0,165);
        }
        int id=ids[u.focus];
        bool found=known(id);
        Color tint=found?jade:amber;
        if(powers&&found){
            collectionCard(id,inventory);
            label(navigation,1508,838,22,fog,1,692);
            return;
        }
        // Unseen entries retain a neutral seal until the first discovery.
        if(powers)choiceSeal(1293,442,65,GlyphSeal,u.guideHero,tint);
        else emblem(1293,442,65,100+id,tint);
        const auto status=goals?(found?SKY_TEXT("ACCOMPLI"):SKY_TEXT("OBJECTIF")):(found?SKY_TEXT("DÉCOUVERTE"):SKY_TEXT("À DÉCOUVRIR"));
        label(status,1293,565,22,tint,.5f,389);
        if(goals){
            title(fr(flight::Goals[id].name),1293,621,32,pearl,.5f,397);
            paragraph(goalText(id),1293,680,24,396,fog,.5f,true);
        }else if(found){
            if(link(1108,724,371,u.padHints?lang(TEXT("A   Bestiary"),TEXT("A   Bestiaire")):SKY_TEXT("Entrée   Bestiaire")) || accept || (click && over(88+195.f*(id%5),343+83.f*(id/5),185,73))){
                u.beast=id;set(Page::Beast);
            }
            title(fr(flight::Types[id]),1293,620,37,pearl,.5f,410);
            label(id>=20 ? SKY_TEXT("Gardien majeur") : id>=15 ? SKY_TEXT("Sentinelle") : SKY_TEXT("Adversaire"),1293,682,25,fog,.5f);
        }
        label(navigation,1508,838,22,fog,1,692);
    }

    #include "VaultUI.inl"
    #include "CampUI.inl"
    #include "ArsenalUI.inl"
    #include "CompanyUI.inl"
    #include "DestinyUI.inl"
    #include "MemorySky.inl"
    #include "ExpeditionUI.inl"
    #include "ResultsUI.inl"
    #include "HaltUI.inl"
    #include "BuildJournal.inl"
    void guardianTitle(float seconds)
    {
        const float blend=FMath::SmoothStep(0.f,.49f,seconds)*(1-FMath::SmoothStep(2.39f,flight::Entrance,seconds));
        const float words=FMath::SmoothStep(.44f,.92f,seconds)*(1-FMath::SmoothStep(2.15f,2.65f,seconds));
        const float widthAll=1600+2*x0,band=(98+y0)*blend;
        const Color night=hex(0x060911);
        box(-x0,-y0,widthAll,band,night);
        box(-x0,900+y0-band,widthAll,band,night);
        fade(-x0,900+y0-band-195,widthAll,196,opacity(night,0),opacity(night,.92f*blend),true);
        if(words<=0)return;
        const float y=774+17*(1-words);
        const auto gold=opacity(gilding,words);
        title(arcCause(20,r.campaign.ruler()).ToUpper(),800,y-18,63,opacity(pearl,words),.5f,780);
        label(landmark(4),800,y+46,25,gold,.5f,465);
        for(int sign:{-1,1}){
            diamond(800+sign*152,y+46,5,gold);
            line({800.+sign*163,y+46.},{800.+sign*(163+151*words),y+46.},gold,1.55f);
            diamond(800+sign*(169+151*words),y+46,2.55f,gold);
        }
    }
    void route()
    {
        begin();
        if(u.readingBuild&&r.campaign.chapter){readBuild();flush();return;}
        u.pickHover=false;
        if(u.page!=Page::Play||u.lobby.help||r.reward||r.dead||flight::guardianShot(r)>=0){
            u.tips.hide();u.dismissTip=false;
        }
        if(u.page!=Page::Guide&&!(u.page==Page::Play&&u.lobby.help&&u.partyGuide))u.tips.review=-1;
        if(u.page==Page::Play&&!u.lobby.help){
            const float shot=flight::guardianShot(r);
            if(shot>=0){guardianTitle(shot);flush();return;}
            if(r.campaign.chapter&&(r.act.started&16)&&!r.act.won()){
                for(int k=0;k<r.nEnemies;++k)if(r.enemies[k].type==20&&r.enemies[k].hp>0&&
                    r.enemies[k].age>=flight::Entrance&&marchDistance(r.enemies[k].p)<23.f)
                    u.watchedCourt=r.campaign.chapter;
            }
        }
        if(u.inspectPowers && (u.page!=Page::Play||u.lobby.help))inspectPage();
        else switch (u.page)
        {
        case Page::Halt:
            if(u.farewell()){
                const float settle6=FMath::SmoothStep(.33f,.72f,u.time-u.lastStandAt);
                fade(0,698,1600,202,opacity(ink,0),opacity(ink,.82f),true);
                title(chapterText(r.campaign.chapter)+lang(TEXT(" cleared"),TEXT(" terminé")),800,773,46,opacity(gilding,settle6),.5f);
                label(lang(TEXT("Spoils secured   •   Rest stop"),TEXT("Butin déposé   •   Halte")),800,826,23,opacity(pearl,settle6),.5f);
            }else halt();
            break;
        case Page::Roads: roads(); break;
        case Page::Armory: arsenal(); break;
        case Page::Achievements: achievements(); break;
        case Page::Network: networkPage(); break;
        case Page::Results:
            if(u.finale()){
                const float phase=u.time-u.victoryAt;
                const float fadeIn=FMath::SmoothStep(.72f,1.23f,phase);
                fade(0,657,1600,243,opacity(ink,0),opacity(ink,.91f),true);
                title(r.campaign.final()?lang(TEXT("VICTORY"),TEXT("VICTOIRE")):lang(TEXT("ACT CLEARED"),TEXT("ACTE TERMINÉ")),800,773,51,opacity(gilding,fadeIn),.5f);
                label(lang(TEXT("Your spoils are safe"),TEXT("Votre butin est en sécurité")),800,827,24,opacity(pearl,fadeIn),.5f);
            }else results();
            break;
        case Page::Abilities: skills(); break;
        case Page::Home: home(); break;
        case Page::Company: case Page::Lobby: companyMenu(); break;
        case Page::Browser: serverBrowser(); break;
        case Page::Pilots: pilots(); break;
        case Page::Sheet: sheet(); break;
        case Page::Tree: tree(); break;
        case Page::Beast: bestiary(); break;
        case Page::Play:
            if(u.lobby.playing&&u.lobby.help){
                if(u.partyGuide)guide();
                else partyHelp();
            }
            else if(u.pickOpen&&r.act.active&&r.reward&&!r.dead&&flight::guardianShot(r)<0&&
                    !u.actChart&&!u.termsOpen&&!u.trialPanel){
                u.pickHover=true;
                if((tabFree()&&u.key==EKeys::Tab)||u.key==EKeys::Gamepad_FaceButton_Top){u.pickOpen=false;u.sound=1;}
                councilDraft();
            }
            else{
                play();combatExtras();
                if(u.lobby.playing)companyHUD();
                if(!u.actChart&&!u.termsOpen&&(!u.trialPanel||flight::timedHand(r)))pendingPick();
                fieldTools();firstAdvice();
            }
            break;
        case Page::Draft: draft(); break;
        case Page::Pause: case Page::Dead: report(); break;
        case Page::Exit: case Page::Abandon: confirm(); break;
        case Page::Options: options(); break;
        case Page::Keys: controls(); break;
        case Page::Credits: credits(); break;
        case Page::Guide: guide(); break;
        case Page::Workshop: workshop(); break;
        case Page::Log: case Page::Inventory: journal(); break;
        }
        if (!u.deferNotice() && u.time<u.noticeUntil && !u.notice.IsEmpty())
        {
            const bool homePage=u.page==Page::Home;
            const bool bench=u.page==Page::Armory;
            const float cx=homePage?1135.f:bench?1395.f:u.page==Page::Halt?887.f:800.f;
            const float cy=homePage?492.f:bench?30.f:u.page==Page::Halt?72.f:u.page==Page::Play?737.f:800.f;
            const float half=FMath::Clamp(width(localized(*u.notice),25)*.5f+36.f,150.f,homePage?360.f:bench?175.f:u.page==Page::Halt?260.f:385.f);
            if(bench)box(1219,2,370,58,ink);
            tablet(cx-half,cy-27,half*2,54,ink,brass);
            label(localized(*u.notice),cx,cy,25,amber,.5f,half*2-36);
        }
        showNotes();
        if(u.combatCursor()) combatCursor();
        flush();
    }
};
#undef SKY_TEXT
}

bool translationReady()
{
    const auto t=readEnglish();
    UE_LOG(LogTemp,Display,TEXT("SKY english entries=%d"),t.Num());
    return t.FindRef(TEXT("Actif")).Equals(TEXT("Active"),ESearchCase::CaseSensitive)
        && t.FindRef(TEXT("ACTIF")).Equals(TEXT("ACTIVE"),ESearchCase::CaseSensitive)
        && t.Num()>=510 && t.FindRef(TEXT("Réglages"))==TEXT("Settings")
        && t.FindRef(TEXT("Vague  "))==TEXT("Wave  ")
        && t.FindRef(TEXT("Chevalier"))==TEXT("Knight");
}

void draw(AHUD& hud,UCanvas* canvas,UI& ui,flight::Run& run,flight::Profile& profile,
          Settings& options,UFont* title,UFont* body)
{
    // The same draft follows the player through all option pages, including from Pause.
    const bool editing=ui.page==Page::Options||ui.page==Page::Keys||ui.page==Page::Network;
    auto& draft=ui.pendingPrefs;
    if(editing&&!ui.editingPrefs){
        ui.originalPrefs=draft=Preferences{options,ui.access,ui.quality,ui.networkPrefs};
        ui.resetPrefs=ui.discardPrefs=false;
        ui.category=ui.page==Page::Keys?4:ui.page==Page::Network?5:0;ui.focus=0;ui.accessOpen=false;
        ui.settingMenu=ui.dragSlider=-1;ui.appliedAt=-10;
    }
    ui.editingPrefs=editing;ui.commitPrefs=false;
    Settings& displayed=editing?draft.options:options;
    const TGuardValue<bool> language(useEnglish,displayed.french==0);
    ui.action=Action::None;
    ui.sound=0;
    if (canvas && canvas->ClipX>1 && canvas->ClipY>1)
    {
        auto exchange=[&](){
            Swap(ui.access,draft.access);Swap(ui.quality,draft.quality);Swap(ui.networkPrefs,draft.network);
        };
        const bool dirty=ui.accessDirty;
        if(editing)exchange();
        Grimoire cockpit{hud,*canvas,ui,run,profile,displayed,title,body};
        cockpit.route();
        if(editing){
            exchange();
            ui.accessDirty=dirty;
            if(ui.action==Action::Settings)ui.action=Action::None;
            if(ui.action==Action::NetworkPref){
                draft.network^=1u<<ui.index;ui.action=Action::None;
            }
            if(ui.commitPrefs){
                if(ui.access.guideSeen&&!draft.access.guideSeen)ui.tips.startRun();
                options=draft.options;ui.access=draft.access;ui.networkPrefs=draft.network;ui.quality=draft.quality;
                ui.accessDirty=true;ui.action=Action::Settings;ui.originalPrefs=draft;
                ui.appliedAt=ui.time;ui.sound=2;
            }
        }
    }
    ui.key=FKey();
}
}
