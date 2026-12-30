using UnrealBuildTool;
public class LUCIDTarget : TargetRules
{
    public LUCIDTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("LUCID");
    }
}
