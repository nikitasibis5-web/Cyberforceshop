using UnrealBuildTool;

public class NovosibirskOpenWorld : ModuleRules
{
    public NovosibirskOpenWorld(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "InputCore",
            "Json", "JsonUtilities", "ProceduralMeshComponent"
        });
    }
}
