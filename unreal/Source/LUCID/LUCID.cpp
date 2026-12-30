#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#if PLATFORM_WINDOWS && UE_BUILD_SHIPPING
#include "HAL/PlatformMutex.h"
#include "Misc/MessageDialog.h"

// The packaged exe and compatibility launcher share one player profile.
class FBayCityGameModule final : public FDefaultGameModuleImpl
{
    TUniquePtr<UE::FPlatformSystemWideMutex> PlayerLock;
public:
    virtual void StartupModule() override
    {
        FDefaultGameModuleImpl::StartupModule();
        PlayerLock=MakeUnique<UE::FPlatformSystemWideMutex>(TEXT("LucidBayCity.563D2ACD4A8A4B16"));
        if(!PlayerLock->IsValid())
        {
            FMessageDialog::Open(EAppMsgType::Ok,FText::FromString(
                TEXT("Bay City cannot lock your save files. Close any other running copy before playing.")));
            FPlatformMisc::RequestExit(false);
        }
    }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FBayCityGameModule, LUCID, "LUCID");
#else
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, LUCID, "LUCID");
#endif
