using UnrealBuildTool;
public class LUCID : ModuleRules
{
    public LUCID(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.Add("ImageCore");
        PublicDependencyModuleNames.AddRange(new [] { "Core", "CoreUObject", "Engine", "InputCore", "RenderCore", "RHI", "SlateCore", "ProceduralMeshComponent" });
    }
}
