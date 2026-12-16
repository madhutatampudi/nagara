// World 1 wardrobe appearance. Independent of loot, damage and save schema.
#pragma once
#include "CoreMinimal.h"
class APlayerController;
class UStaticMeshComponent;
struct FNagaraSwordStyle
{
    bool bOriginal = true;
    int32 Blade = 0, Guard = 0, Hilt = 0, Glow = 0;
    bool Valid() const
    {
        return uint32(Blade) < 3 && uint32(Guard) < 3 && uint32(Hilt) < 3 && uint32(Glow) < 3;
    }
    int32 Pack() const { return bOriginal ? 0 : 1 + Blade + 3*Guard + 9*Hilt + 27*Glow; }
    static FNagaraSwordStyle Unpack(int32 Id)
    {
        if (Id < 1 || Id > 81) { return {}; }
        --Id;
        return {false, Id%3, Id/3%3, Id/9%3, Id/27};
    }
};
namespace NagaraSwordStyle
{
    bool InWorldOne(const AActor* Owner);
    bool IsAvailable(APlayerController* PC);
    FNagaraSwordStyle Get(APlayerController* PC);
    bool Apply(APlayerController* PC, const FNagaraSwordStyle& Style);
    FText OptionName(int32 Part, int32 Choice);
    FLinearColor GlowColor(int32 Choice);
    bool Display(UStaticMeshComponent* Base, const FNagaraSwordStyle& Style);
    void Restore(UStaticMeshComponent* Base);
    FLinearColor Trail(UStaticMeshComponent* Base, FLinearColor Default);
}
