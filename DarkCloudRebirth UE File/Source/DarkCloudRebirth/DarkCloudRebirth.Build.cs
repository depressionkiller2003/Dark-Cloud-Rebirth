using UnrealBuildTool;

public class DarkCloudRebirth : ModuleRules
{
    public DarkCloudRebirth(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "SlateCore", "LevelSequence", "MovieScene" });
    }
}
