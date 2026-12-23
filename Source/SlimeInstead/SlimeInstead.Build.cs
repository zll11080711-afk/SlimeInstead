using UnrealBuildTool;
public class SlimeInstead : ModuleRules
{
    public SlimeInstead(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "FactoryGame", "SML", "NetCore", "PhysicsCore", "AIModule", "DeveloperSettings", "GameplayTasks", "AkAudio" });
    }
}