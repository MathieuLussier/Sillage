#include "HeldRules.inl"

// The record is a reference, not the inventory of the most recent run.
// Q/E changes only the inspected class. Keep all unknown names and ranks hidden.
void collectionHero(){
    const bool left=link(878,128,74,TEXT("<")),right=link(1432,128,74,TEXT(">"));
    const int direction=int(right||u.key==EKeys::E||u.key==EKeys::Gamepad_LeftShoulder)
        -int(left||u.key==EKeys::Q);
    if(direction){
        u.guideHero=(u.guideHero+direction+flight::NPilots)%flight::NPilots;
        u.sound=1;
    }
    menuFace(u.guideHero,976,121,64);
    label(fr(flight::Pilots[u.guideHero].name),1059,137,27,pearl,0,354);
    label(shortcut(TEXT("Q / E"),TEXT("LB"),lang(TEXT("Solo starting kit"),TEXT("Départ en solo"))),1059,172,20,jade,0,354);
}
// Explain a failed requirement without suggesting another card to take.
const TCHAR* startingReason(flight::CardGate gate)const{
    using Gate=flight::CardGate;
    switch(gate){
    case Gate::Open:return lang(TEXT("Can be offered with this kit"),TEXT("Tirage possible avec ce départ"));
    case Gate::Class:return lang(TEXT("Unavailable to this class"),TEXT("Indisponible pour cette classe"));
    case Gate::FullHealth:return lang(TEXT("Already at full HP at the start"),TEXT("PV déjà au maximum au départ"));
    case Gate::Burn:return lang(TEXT("No source of Burn at the start"),TEXT("Départ sans source de Brûlure"));
    case Gate::Chill:return lang(TEXT("No source of Chill at the start"),TEXT("Départ sans source de Givre"));
    case Gate::Lightning:return lang(TEXT("No source of Lightning at the start"),TEXT("Départ sans source de Foudre"));
    case Gate::MissingEffect:return lang(TEXT("Required effect missing at the start"),TEXT("Effet requis absent au départ"));
    case Gate::ShortChill:return lang(TEXT("Would not extend your current Chill"),TEXT("Ne prolongerait pas votre Givre"));
    case Gate::Later:return lang(TEXT("Requires an earlier choice"),TEXT("Demande un choix préalable"));
    default:return lang(TEXT("Unavailable with this starting kit"),TEXT("Indisponible avec ce départ"));
    }
}
void collectionCard(int id,bool inventory){
    const int hero=inventory?r.pilot:u.guideHero;
    const auto& view=inventory?r:previewRun(hero,false);
    const auto name=fr(cardInfo(id).name);
    const int maximum=flight::cardCap(id);
    const auto co=inventory?jade:gilding;
    tablet(1076,332,436,466,opacity(ink,.95f),brass);
    choiceSeal(1294,397,43,cardMark(hero,id),hero,co);
    title(name,1294,477,31,pearl,.5f,397);
    FString metric;
    const int cell=u.focus%25;
    const float cx=88+195.f*(cell%5),cy=(inventory?278:343)+83.f*(cell/5);
    if(inventory){
        const int held=r.stack(id);
        FString status=rankLine(id,held,false);
        if(id==58)status=FString(lang(TEXT("Revivals left   "),TEXT("Résurrections restantes   ")))+
            num(held-r.rules.spent)+TEXT(" / ")+num(held);
        label(status,1294,531,23,jade,.5f,398);
        label(FString(lang(TEXT("Rank "),TEXT("Rang ")))+num(held)+TEXT(" / ")+num(maximum),1294,567,19,fog,.5f,382);
    }else{
        const int pressed=digit(u.key);
        if(pressed>=1&&pressed<=maximum)u.guideRank=pressed;
        if(u.key==EKeys::Gamepad_FaceButton_Top)u.guideRank=u.guideRank%maximum+1;
        u.guideRank=FMath::Clamp(u.guideRank,1,maximum);
        // These are total values. Vigor's text separately states the HP
        // gained by buying this rank, as it does on a level-up offer.
        for(int j=1;j<=maximum;++j){
            const float x=1094+135.f*(j-1);
            if(hit(x,548,129,49)){u.guideRank=j;u.sound=1;}
        }
        for(int j=1;j<=maximum;++j){
            const float x=1094+135.f*(j-1);
            const bool on=j==u.guideRank;
            const auto value=rankLine(id,j,false,&metric,hero);
            tablet(x,548,129,49,on?azure:deep,on?jade:over(x,548,129,49)?gilding:brass);
            if(on)box(x+12,593,105,3,jade);
            label(j==1?TEXT("I"):j==2?TEXT("II"):TEXT("III"),x+23,573,20,on?jade:fog,.5f);
            label(value,x+81,573,22,pearl,.5f,81);
        }
        label(metric,1294,520,21,jade,.5f,399);
    }
    const int rank=inventory?r.stack(id):u.guideRank;
    const FString text=inventory?heldText(id):effectAt(view,id,rank,true);
    const int bits=effectTerms(hero,id,text);
    float points=0;
    const float room=inventory?158.f:121.f;
    const int lines=cardParagraph(text,1097,inventory?613:632,22,394,room,pearl,0,true,6,hero,&points);
    const auto gate=inventory?flight::CardGate::Closed:flight::startingGate(view,id);
    const bool eligible=gate==flight::CardGate::Open;
    if(!inventory)label(startingReason(gate),1294,773,19,eligible?jade:amber,.5f,395);
    if(u.measureRecords){
        const auto value=rankLine(id,rank,false,&metric,hero);
        const int access=inventory?-1:int(gate);
        u.measuredRecords.Add(FString::Printf(TEXT("%d\t%d\t%d\t%d\t%d\t%.2f\t%d\t%d\t%s\t%s\t%s\t%s"),
            hero,id,rank,int(u.access.text),lines,points,bits,access,*name,*text,*metric,*value));
    }
    const auto note=inventory?(rankLine(id,rank,rank<maximum)+(rank==maximum?
        lang(TEXT("   •   Max rank"),TEXT("   •   Rang max")):TEXT(""))):FString();
    inspectArea(cx,cy,185,73,name,bits,note,&view);
    inspectArea(1085,607,413,155,name,bits,note,&view);
    const int focused=focusRune(200000+hero*1000+id*10+rank,bits);
    if(focused){
        tipName=name;tipRun=&view;tipBits=focused;tipLine=note;
        tipX=1294;tipY=573;
    }
    if(!inventory||bits){
        FString hint;
        if(!inventory)hint=shortcut(TEXT("1 / 2 / 3"),TEXT("Y"),lang(TEXT("Rank"),TEXT("Rang")));
        if(bits){
            if(!hint.IsEmpty())hint+=TEXT("     •     ");
            hint+=shortcut(TEXT("F"),TEXT("RB"),lang(TEXT("Terms"),TEXT("Lexique")));
        }
        label(hint,293,838,21,jade,0,464);
    }
}
