#include "NagaraWindSubsystem.h"

#include "Engine/World.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"

void UNagaraWindSubsystem::ConfigureWorldOne()
{
	Collection = LoadObject<UMaterialParameterCollection>(nullptr,
		TEXT("/Game/World/Materials/MPC_GlobalWind.MPC_GlobalWind"), nullptr, LOAD_NoWarn);
	if (!Collection)
	{
		UE_LOG(LogTemp, Warning, TEXT("NAGARA_WIND MPC_GlobalWind is missing; run build_global_wind.py in the editor"));
		return;
	}
	SetWind(FVector(0.8, 0.6, 0.0), 0.56f, 0.28f, 0.40f);
}

void UNagaraWindSubsystem::SetWind(FVector Direction, float Strength, float GustFrequency, float GustStrength)
{
	if (!Collection)
	{
		return;
	}
	UMaterialParameterCollectionInstance* Instance = GetWorld()->GetParameterCollectionInstance(Collection);
	if (!Instance)
	{
		return;
	}
	const FVector Heading = Direction.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	Instance->SetVectorParameterValue(TEXT("WindDirection"), FLinearColor(Heading.X, Heading.Y, 0.f, 0.f));
	Instance->SetScalarParameterValue(TEXT("WindStrength"), FMath::Clamp(Strength, 0.f, 1.f));
	Instance->SetScalarParameterValue(TEXT("GustFrequency"), FMath::Max(0.f, GustFrequency));
	Instance->SetScalarParameterValue(TEXT("GustStrength"), FMath::Clamp(GustStrength, 0.f, 1.f));
}
