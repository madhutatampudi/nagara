// Copyright 2026 Xae Game Systems. All Rights Reserved.
#include "Misc/EngineVersionComparison.h"
#include "Modules/ModuleManager.h"
#include "WeaponTrailLiteLog.h"
#include "WeaponTrailLiteProjectSettings.h"
#if WITH_EDITOR
#if UE_VERSION_OLDER_THAN(5, 6, 0)
#include "GameDelegates.h"
#else
#include "UObject/ICookInfo.h"
#endif
#endif

DEFINE_LOG_CATEGORY(LogWeaponTrailLite);

class FModularWeaponTrailsLiteModule final : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
#if WITH_EDITOR
#if UE_VERSION_OLDER_THAN(5, 6, 0)
        CookHandle = FGameDelegates::Get().GetModifyCookDelegate().AddRaw(this, &FModularWeaponTrailsLiteModule::IncludeDefaultLook);
#else
        CookHandle = UE::Cook::FDelegates::ModifyCook.AddRaw(this, &FModularWeaponTrailsLiteModule::IncludeDefaultLook);
#endif
#endif
    }

    virtual void ShutdownModule() override
    {
#if WITH_EDITOR
#if UE_VERSION_OLDER_THAN(5, 6, 0)
        FGameDelegates::Get().GetModifyCookDelegate().Remove(CookHandle);
#else
        UE::Cook::FDelegates::ModifyCook.Remove(CookHandle);
#endif
#endif
    }

private:
#if WITH_EDITOR
    // Notifies left at their default preset do not save a reference to it, and the runtime falls back to the
    // default preset from the project settings. Make sure that preset (and through it its material) is cooked.
#if UE_VERSION_OLDER_THAN(5, 6, 0)
    void IncludeDefaultLook(TConstArrayView<const ITargetPlatform*>, TArray<FName>& PackagesToCook, TArray<FName>& PackagesToNeverCook)
    {
        const FSoftObjectPath& Preset = GetDefault<UWeaponTrailLiteProjectSettings>()->DefaultPreset.ToSoftObjectPath();
        if (Preset.IsValid() && !PackagesToNeverCook.Contains(Preset.GetLongPackageFName()))
        {
            PackagesToCook.AddUnique(Preset.GetLongPackageFName());
        }
    }
#else
    void IncludeDefaultLook(UE::Cook::ICookInfo&, TArray<UE::Cook::FPackageCookRule>& Rules)
    {
        const FSoftObjectPath& Preset = GetDefault<UWeaponTrailLiteProjectSettings>()->DefaultPreset.ToSoftObjectPath();
        if (Preset.IsValid())
        {
            UE::Cook::FPackageCookRule Rule;
            Rule.PackageName = Preset.GetLongPackageFName();
            Rule.InstigatorName = TEXT("ModularWeaponTrailsLite");
            Rule.CookRule = UE::Cook::EPackageCookRule::AddToCook;
            Rules.Add(Rule);
        }
    }
#endif
    FDelegateHandle CookHandle;
#endif
};

IMPLEMENT_MODULE(FModularWeaponTrailsLiteModule, ModularWeaponTrailsLite)
