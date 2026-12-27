#include "Misc/EngineVersionComparison.h"
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/EngineVersion.h"
#include "Modules/ModuleManager.h"

// The gameplay DLL is optional. Leave the game alone if it cannot load.
class FSlimeInsteadLoader final : public IModuleInterface
{
    void StartupModule() override
    {
#if !WITH_EDITOR
        const FEngineVersion& V=FEngineVersion::Current();
        if (IsRunningCommandlet() || IsRunningDedicatedServer() ||
            FParse::Param(FCommandLine::Get(),TEXT("SlimeInsteadDisable")) ||
            V.GetMajor()!=ENGINE_MAJOR_VERSION || V.GetMinor()!=ENGINE_MINOR_VERSION)
        {
            UE_LOG(LogTemp,Warning,TEXT("SlimeInstead: vanilla mode (disabled or unsupported engine %s)"),*V.ToString());
            return;
        }
        EModuleLoadResult Reason;
        if (!FModuleManager::Get().LoadModuleWithFailureReason(TEXT("SlimeInsteadRuntime"),Reason))
            UE_LOG(LogTemp,Warning,TEXT("SlimeInstead: vanilla mode (runtime unavailable %d)"),int(Reason));
#endif
    }
};
IMPLEMENT_MODULE(FSlimeInsteadLoader,SlimeInstead)

