#pragma once
#include "Misc/Paths.h"
#if WITH_EDITOR
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#endif

// Study packages live outside both Fleet and Content. A cooked client has
// neither the mount point nor the catalogue switch. No preview can replace
// a package when reading it back with the production commandlet.
namespace sillage::workshop {
inline bool preview(){
#if WITH_EDITOR
    static const bool allowed=FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))&&
        FParse::Param(FCommandLine::Get(),TEXT("ArcPreview"));
    return allowed;
#else
    return false;
#endif
}
inline FString root(){
#if WITH_EDITOR
    if(preview())return FPaths::ProjectDir()/TEXT("Local/Phase6/Plastique/Prive");
#endif
    return FPaths::ProjectDir();
}
inline FString fleet(const FString& id){
#if WITH_EDITOR
    if(preview()&&id.StartsWith(TEXT("P_arc"),ESearchCase::CaseSensitive)){
        static const bool mounted=[](){
            return FPackageName::RegisterMountPoint(TEXT("/Chapitre/"),root()/TEXT("Content/")).GetReference()!=nullptr;
        }();
        if(mounted)return TEXT("/Chapitre/Fleet/");
    }
#else
    (void)id;
#endif
    return TEXT("/Game/Fleet/");
}
inline FString clips(bool arc){
#if WITH_EDITOR
    if(arc&&preview())return root()/TEXT("Content/Motions");
#else
    (void)arc;
#endif
    return FPaths::ProjectContentDir()/TEXT("Motions");
}
}
