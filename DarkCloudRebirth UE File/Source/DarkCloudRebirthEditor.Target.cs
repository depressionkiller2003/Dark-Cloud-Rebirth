using UnrealBuildTool;

public class DarkCloudRebirthEditorTarget : TargetRules
{
    public DarkCloudRebirthEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
    }
}
