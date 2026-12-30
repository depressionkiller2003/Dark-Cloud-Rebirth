using UnrealBuildTool;

public class DarkCloudRebirth : ModuleRules
{
    public DarkCloudRebirth(ReadOnlyTargetRules Target) : base(Target)
    {
        if (Target.Platform == UnrealTargetPlatform.Win64)
            PublicSystemLibraries.AddRange(new[] { "dinput8.lib", "dxguid.lib" });
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "SlateCore", "LevelSequence", "MovieScene" });
    }
}
