#include "NagaraSwordStyle.h"
#include "NagaraCharacter.h"
#include "NagaraRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
    const TCHAR* Section = TEXT("Nagara.World1.Appearance");
    const TCHAR* Key = TEXT("SwordStyleV1");
    const FName StylePiece(TEXT("NagaraCosmeticPiece"));
    const TCHAR* Motif[] = {TEXT("Lotus"), TEXT("Moon"), TEXT("Sun")};
    const TCHAR* Piece[] = {TEXT("Blade"), TEXT("Guard"), TEXT("Hilt")};
    const FName Glows[] = {TEXT("EdgeJade"), TEXT("EdgeMoon"), TEXT("EdgeAmber")};
    UStaticMeshComponent* Sword(APlayerController* PC)
    {
        auto* Hero = PC ? Cast<ANagaraCharacter>(PC->GetPawn()) : nullptr;
        return Hero ? Hero->GetSword() : nullptr;
    }
    FNagaraSwordStyle LoadStyle()
    {
        int32 Id = 0;
        if (GConfig) { GConfig->GetInt(Section, Key, Id, GGameUserSettingsIni); }
        return FNagaraSwordStyle::Unpack(Id);
    }
}

FLinearColor NagaraSwordStyle::GlowColor(int32 Choice)
{
    const FLinearColor Colors[] = {{.055f,.94f,.54f}, {.25f,.62f,1.f}, {1.f,.43f,.075f}};
    return Colors[FMath::Clamp(Choice,0,2)];
}

FText NagaraSwordStyle::OptionName(int32 Part, int32 Choice)
{
    const TCHAR* Palette[] = {TEXT("Jade"),TEXT("Moonlight"),TEXT("Amber")};
    return FText::FromString((Part == 3 ? Palette : Motif)[FMath::Clamp(Choice,0,2)]);
}
bool NagaraSwordStyle::InWorldOne(const AActor* Owner)
{
    const auto* Game = Owner ? Owner->GetGameInstance() : nullptr;
    const auto* Run = Game ? Game->GetSubsystem<UNagaraRunSubsystem>() : nullptr;
    return !Run || Run->GetWorldIndex() <= 1; // Includes the isolated test arena.
}

bool NagaraSwordStyle::IsAvailable(APlayerController* PC)
{
    return InWorldOne(PC) && Sword(PC) && Sword(PC)->GetStaticMesh();
}
FNagaraSwordStyle NagaraSwordStyle::Get(APlayerController* PC) { return InWorldOne(PC) ? LoadStyle() : FNagaraSwordStyle{}; }

FLinearColor NagaraSwordStyle::Trail(UStaticMeshComponent* Base, FLinearColor Default)
{
    for (int32 I=0; Base && I<3; ++I)
    {
        if (Base->ComponentHasTag(Glows[I])) { return GlowColor(I); }
    }
    return Default;
}

bool NagaraSwordStyle::Display(UStaticMeshComponent* Base, const FNagaraSwordStyle& Style)
{
    if (!Base || !Base->GetStaticMesh() || !Style.Valid()) { return false; }
    UStaticMesh* Meshes[3] = {};
    const int32 Id[] = {Style.Blade,Style.Guard,Style.Hilt};
    if (!Style.bOriginal)
    {
        for (int32 I=0; I<3; ++I)
        {
            const FString Asset = FString::Printf(TEXT("SM_W1_%s_%s"), Piece[I], Motif[Id[I]]);
            const FString Path = TEXT("/Game/World1/Cosmetics/") + Asset + TEXT(".") + Asset;
            Meshes[I] = LoadObject<UStaticMesh>(nullptr,*Path);
            if (!Meshes[I]) { return false; }
        }
    }
    // Retain the existing component, pivot and bounds for attachment and hit timing.
    // Only its rendering changes. Never propagate visibility into the custom pieces.
    for (FName Tag : Glows) { Base->ComponentTags.Remove(Tag); }
    if (!Style.bOriginal) { Base->ComponentTags.Add(Glows[Style.Glow]); }
    Base->SetVisibility(Style.bOriginal, false);
    for (int32 I=0; I<3; ++I)
    {
        const FName Slot(Piece[I]);
        UStaticMeshComponent* Part = nullptr;
        for (USceneComponent* Child : Base->GetAttachChildren())
        {
            if (Child && Child->ComponentHasTag(StylePiece) && Child->ComponentHasTag(Slot))
            {
                Part = Cast<UStaticMeshComponent>(Child);
                break;
            }
        }
        if (Style.bOriginal)
        {
            if (Part) { Part->SetVisibility(false); }
            continue;
        }
        if (!Part)
        {
            Part = NewObject<UStaticMeshComponent>(Base->GetOwner());
            Part->ComponentTags.Add(StylePiece);
            Part->ComponentTags.Add(Slot);
            Part->SetupAttachment(Base);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCanEverAffectNavigation(false);
            Part->SetReceivesDecals(false);
            Part->LightingChannels = Base->LightingChannels;
            Part->RegisterComponent();
        }
        Part->SetStaticMesh(Meshes[I]);
        Part->SetVisibility(true);
        if (Part->GetNumMaterials() > 2)
        {
            if (auto* Gem = Part->CreateDynamicMaterialInstance(2))
            {
                Gem->SetVectorParameterValue(TEXT("Tint"),GlowColor(Style.Glow));
                Gem->SetScalarParameterValue(TEXT("Glow"),2.5f);
            }
        }
    }
    return true;
}
void NagaraSwordStyle::Restore(UStaticMeshComponent* Base)
{
    const auto Style = LoadStyle();
    if (Base && InWorldOne(Base->GetOwner()) && !Style.bOriginal && !Display(Base,Style))
    {
        UE_LOG(LogTemp, Warning, TEXT("NAGARA_STYLE missing appearance %d, original retained"), Style.Pack());
    }
}
bool NagaraSwordStyle::Apply(APlayerController* PC, const FNagaraSwordStyle& Style)
{
    if (!GConfig || !IsAvailable(PC) || !Display(Sword(PC),Style)) { return false; }
    GConfig->SetInt(Section, Key, Style.Pack(), GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
    return true;
}
