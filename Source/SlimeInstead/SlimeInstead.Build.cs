using UnrealBuildTool;
public class SlimeInstead : ModuleRules
{
    public SlimeInstead(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.NoPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.Add("Core");
    }
}
