using UnrealBuildTool;

public class Rift : ModuleRules
{
    public Rift(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "PsyUnreal" });
        PrivateDependencyModuleNames.Add("SlateCore");
    }
}
