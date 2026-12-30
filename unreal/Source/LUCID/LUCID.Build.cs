using UnrealBuildTool;
public class LUCID : ModuleRules
{
    public LUCID(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.Add("ImageCore");
        if (target.Platform == UnrealTargetPlatform.Win64)
        {
            PublicSystemLibraries.AddRange(new [] { "shell32.lib", "ole32.lib", "uuid.lib" });
        }
        PublicDependencyModuleNames.AddRange(new [] { "Core", "CoreUObject", "Engine", "InputCore", "RenderCore", "RHI", "SlateCore", "ProceduralMeshComponent" });
    }
}
