using UnrealBuildTool;
public class SlimeInsteadRuntime : ModuleRules
{
    public SlimeInsteadRuntime(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "FactoryGame", "SML", "NetCore", "PhysicsCore", "AIModule", "DeveloperSettings", "GameplayTasks", "AkAudio" });
    }
}