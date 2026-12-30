using UnrealBuildTool;
public class LUCIDEditorTarget : TargetRules
{
    public LUCIDEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("LUCID");
    }
}
