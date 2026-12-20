using UnrealBuildTool;
public class Sillage : ModuleRules
{
    public Sillage(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(new [] {"Core","CoreUObject","Engine","InputCore","Slate","SlateCore","RenderCore","RHI","ApplicationCore"});
        PrivateDependencyModuleNames.AddRange(new [] {"ProceduralMeshComponent","Sockets","Networking","EOSSDK"});
        if (Target.bBuildEditor)
            PrivateDependencyModuleNames.AddRange(new [] {"UnrealEd","ImageCore","AssetRegistry","MeshDescription","StaticMeshDescription","MaterialEditor"});
    }
}
