// NAGARA - player combat component.

#include "NagaraCombatComponent.h"
#include "AlphaBlend.h"
#include "NagaraComboData.h"
#include "NagaraCombatTarget.h"
#include "NagaraAstraBurst.h"
#include "NagaraAstraEffect.h"
#include "NagaraHitSparks.h"
#include "NagaraSwordStyle.h"
#include "NagaraBloodBurst.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "WeaponTrailLiteLibrary.h"
#include "NagaraGameUserSettings.h"
#include "NagaraAudioSubsystem.h"
#include "NagaraCharacter.h"
#include "NagaraAstraEffects.h"
#include "NagaraEnemy.h"
#include "NagaraStoryTypes.h"
#include "NagaraStorySubsystem.h"
#include "NagaraTraits.h"
#include "NagaraProfileSave.h"
#include "Misc/CommandLine.h"
#include "NagaraPhysicsInterfaces.h"
#include "CombatDamageable.h"
#include "AnimNotify_DoAttackTrace.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/ForceFeedbackEffect.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/PlatformTime.h"
#include "HAL/IConsoleManager.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraCombat, Log, All);

static TAutoConsoleVariable<int32> CVarCombatDebug(
	TEXT("nagara.Combat.Debug"), 0,
	TEXT("1 = draw attack sweeps, Astra radius and log every hit result"));

static TAutoConsoleVariable<int32> CVarFabVFX(
	TEXT("nagara.FabVFX"), 0,
	TEXT("1 = also play the old Fab effects on Astra casts; 0 = only our own (2026-12-16, owner: no Fab effects on Astras)"));

static TAutoConsoleVariable<int32> CVarSwingTrail(
	TEXT("nagara.SwingTrail"), 1,
	TEXT("1 = sword swings draw a blade trail (the owner's Modular Weapon Trails Lite); 0 = no trail"));

static TAutoConsoleVariable<int32> CVarSwingArcs(
	TEXT("nagara.SwingArcs"), 1,
	TEXT("1 = particles born on the blade, 2 = legacy arc, 0 = off. Reduce Motion disables both."));

static TAutoConsoleVariable<int32> CVarBlood(
	TEXT("nagara.Blood"), 1,
	TEXT("1 = blows that land on an enemy draw blood (droplets and a splat); 0 = no blood"));

static const FName DefaultSlotName(TEXT("DefaultSlot"));

UNagaraCombatComponent::UNagaraCombatComponent()
{
	SwingArcSystems[0] = TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(TEXT("/Game/Knife_light/VFX/NE_attack03.NE_attack03")));
	SwingArcSystems[1] = TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(TEXT("/Game/Knife_light/VFX/NE_attack05.NE_attack05")));
	// the owner's Fab effects on Astra casts (plan rows 5-9): casting circles and bursts from Free_Magic (tintable),
	// the Storm's strike from Vefects (its own colour curve)
	{
		auto Sys = [](const TCHAR* Path) { return TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(Path)); };
		const FLinearColor Emerald(0.04f, 1.f, 0.38f), Gold(1.f, 0.78f, 0.3f);
		FNagaraAstraFabFX Breaker;
		Breaker.Cast = Sys(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1.NS_Free_Magic_Circle1"));
		Breaker.Impact = Sys(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Area1.NS_Free_Magic_Area1"));
		Breaker.Color = Emerald; Breaker.ImpactForward = 160.f; Breaker.ImpactScale = 1.2f;
		// Area1's mesh parts are big blue ice crystals (seen 2026-11-30): off; its wave, sparks and smoke stay, tinted
		Breaker.ImpactFloats.Add(TEXT("Scale_Mesh1"), 0.f);
		Breaker.ImpactFloats.Add(TEXT("Scale_Mesh2"), 0.f);
		AstraFabFX.Add(ENagaraAstraType::VajraBreaker, Breaker);
		FNagaraAstraFabFX Serpent;
		Serpent.Cast = Sys(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1.NS_Free_Magic_Circle1"));
		Serpent.Impact = Sys(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1.NS_Free_Magic_Hit1"));
		Serpent.Color = Emerald; Serpent.CastScale = 0.8f; Serpent.ImpactForward = 120.f;
		AstraFabFX.Add(ENagaraAstraType::SerpentsReach, Serpent);
		FNagaraAstraFabFX Bastion;
		// Circle2 has an untintable blue ray (seen 2026-11-30): the clean Circle1, larger
		Bastion.Cast = Sys(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1.NS_Free_Magic_Circle1"));
		Bastion.Color = Emerald; Bastion.CastScale = 1.3f;
		AstraFabFX.Add(ENagaraAstraType::DivineBastion, Bastion);
		FNagaraAstraFabFX Storm;
		Storm.Cast = Sys(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Aura.NS_Free_Magic_Aura"));
		// the Vefects lightning's colour is a fixed blue-purple curve (seen 2026-11-30): a gold burst instead, crystals off
		Storm.Impact = Sys(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Area1.NS_Free_Magic_Area1"));
		Storm.Color = Gold; Storm.ImpactScale = 1.5f;
		Storm.ImpactFloats.Add(TEXT("Scale_Mesh1"), 0.f);
		Storm.ImpactFloats.Add(TEXT("Scale_Mesh2"), 0.f);
		AstraFabFX.Add(ENagaraAstraType::VajraStorm, Storm);
	}
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	NagaraAstra::MakeDefaultSpecs(AstraSpecs);
	AstraSlotReadyTime.Init(0.0, int32(ENagaraAstraType::Count));
}

ACharacter* UNagaraCombatComponent::GetCharacter() const
{
	return Cast<ACharacter>(GetOwner());
}

UAnimInstance* UNagaraCombatComponent::GetAnim() const
{
	const ACharacter* Char = GetCharacter();
	return (Char && Char->GetMesh()) ? Char->GetMesh()->GetAnimInstance() : nullptr;
}

float UNagaraCombatComponent::GetAstraCastElapsed() const
{
	return State == ENagaraCombatState::CastingAstra ? float(Now() - AstraCastStart) : -1.f;
}

double UNagaraCombatComponent::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

void UNagaraCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	// load the slash arc effects now: a synchronous load inside the swing window costs frames the blade sweep needs
	bWorldOneEdge = NagaraSwordStyle::InWorldOne(GetOwner());
	if (!bWorldOneEdge || CVarSwingArcs.GetValueOnGameThread() == 2)
	for (const TSoftObjectPtr<UNiagaraSystem>& Arc : SwingArcSystems)
	{
		LoadedArcs.Add(Arc.LoadSynchronous());
	}

	if (Cast<ANagaraCharacter>(GetOwner()))
	{
		ANagaraAstraEffect::WarmUp(GetOwner());
	}

	NagaraAudio::BindHero(this);
	BaseMaxHP = MaxHP;
	HP = MaxHP;
	RespawnTransform = GetOwner()->GetActorTransform();
	AstraEnergy = FMath::Min(StartAstraEnergy, MaxAstraEnergy);
	AstraSlotReadyTime.Init(0.0, int32(ENagaraAstraType::Count));

	if (const ACharacter* Char = GetCharacter())
	{
		bDefaultOrientToMovement = Char->GetCharacterMovement()->bOrientRotationToMovement;
		bDefaultUseControllerDesiredRotation = Char->GetCharacterMovement()->bUseControllerDesiredRotation;
	}

	TArray<UPrimitiveComponent*> Prims;
	GetOwner()->GetComponents(Prims);
	for (UPrimitiveComponent* Prim : Prims)
	{
		if (Prim->ComponentHasTag(TEXT("NagaraGuard")))
		{
			GuardVisual = Prim;
			Prim->SetVisibility(false);
		}
		// the sword: the blade runs along the longest side of the mesh's bounds, from the grip (the mesh's pivot, clamped onto
		// that side) to the far end
		UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Prim);
		if (!BladeComp.IsValid() && Mesh && Mesh->ComponentHasTag(TEXT("NagaraBlade")) && Mesh->GetStaticMesh())
		{
			const FBox B = Mesh->GetStaticMesh()->GetBoundingBox();
			const FVector Ext = B.GetExtent();
			const int32 Axis = (Ext.X >= Ext.Y && Ext.X >= Ext.Z) ? 0 : (Ext.Y >= Ext.Z ? 1 : 2);
			FVector Grip = B.GetCenter();
			FVector Tip = B.GetCenter();
			Grip[Axis] = FMath::Clamp(0.0, B.Min[Axis], B.Max[Axis]);
			Tip[Axis] = FMath::Abs(B.Max[Axis]) >= FMath::Abs(B.Min[Axis]) ? B.Max[Axis] : B.Min[Axis];
			BladeLocalGrip = Grip;
			BladeLocalTip = Tip;
			BladeComp = Mesh;
			UE_LOG(LogNagaraCombat, Log, TEXT("%s blade: %s, %.0f cm grip to tip along local %c"), *GetNameSafe(GetOwner()),
				*GetNameSafe(Mesh->GetStaticMesh()), (Tip - Grip).Size(), TEXT("XYZ")[Axis]);
		}
	}

	// the blade is traced after animation has posed the sword for the frame
	BladeTick.Target = this;
	BladeTick.bCanEverTick = true;
	BladeTick.bStartWithTickEnabled = true;
	BladeTick.TickGroup = TG_PostUpdateWork;
	BladeTick.RegisterTickFunction(GetComponentLevel());

	if (!ComboData)
	{
		UE_LOG(LogNagaraCombat, Warning, TEXT("%s has no ComboData; attacks are disabled"), *GetNameSafe(GetOwner()));
	}
	RefreshWornGear();
}

// ------------------------------------------------------------------ state

void UNagaraCombatComponent::SetState(ENagaraCombatState NewState)
{
	if (State == NewState)
	{
		return;
	}
	ACharacter* Char = GetCharacter();
	UCharacterMovementComponent* Move = Char ? Char->GetCharacterMovement() : nullptr;

	// while attacking, blocking or casting an Astra this component turns the character
	const bool bWasManualFacing = State == ENagaraCombatState::Blocking || State == ENagaraCombatState::Attacking
		|| (State == ENagaraCombatState::CastingAstra && !bUseLegacyAgniAstra);
	const bool bManualFacing = NewState == ENagaraCombatState::Blocking || NewState == ENagaraCombatState::Attacking
		|| (NewState == ENagaraCombatState::CastingAstra && !bUseLegacyAgniAstra);

	if (State == ENagaraCombatState::Blocking && GuardVisual.IsValid())
	{
		GuardVisual->SetVisibility(false);
	}
	if (State == ENagaraCombatState::Dodging)
	{
		LastDodgeEndTime = Now();
	}
	if (NewState != ENagaraCombatState::Attacking)
	{
		bFinisherActive = false; // a finisher lasts exactly as long as its swing
		FinisherTarget = nullptr;
	}

	State = NewState;
	ComboOpenTime = 0.0;
	if (NewState != ENagaraCombatState::Idle)
	{
		MoveCancelTime = -100.0; // a dodge, a block or a hit in between starts the string again
	}

	// While attacking or blocking, this component turns the character (toward the target / threat / camera)
	// instead of the movement component turning it toward the stick.
	if (Move && bManualFacing != bWasManualFacing)
	{
		Move->bOrientRotationToMovement = bManualFacing ? false : bDefaultOrientToMovement;
		Move->bUseControllerDesiredRotation = bManualFacing ? false : bDefaultUseControllerDesiredRotation;
	}
	if (!bManualFacing)
	{
		bHasDesiredYaw = false;
	}
	if (State == ENagaraCombatState::Blocking && GuardVisual.IsValid())
	{
		GuardVisual->SetVisibility(true);
	}
}

float UNagaraCombatComponent::GetMoveSpeedScale() const
{
	switch (State)
	{
	case ENagaraCombatState::Attacking: return AttackMoveScale;
	case ENagaraCombatState::Blocking: return BlockMoveScale;
	case ENagaraCombatState::Staggered:
	case ENagaraCombatState::CastingAstra:
	case ENagaraCombatState::Dead: return 0.f;
	default: return SpeedMultiplier * GearMoveScale * EnvironmentSpeedScale * (HerbEndTime > Now() ? 1.f + ItemTuning.HerbSpeedBonus : 1.f);
	}
}

NagaraItems::EBlock UNagaraCombatComponent::UseItem(ENagaraItem Item, int32 Held)
{
	const double T = Now();
	const bool bBusy = State == ENagaraCombatState::Staggered || State == ENagaraCombatState::CastingAstra || State == ENagaraCombatState::Dodging;
	const float CooldownLeft = FMath::Max(0.f, float(LastItemUseTime + ItemTuning.UseCooldown - T));
	const NagaraItems::EBlock Block = NagaraItems::CanUse(Item, Held, IsAlive(), bBusy, CooldownLeft, HP, MaxHP, AstraEnergy, MaxAstraEnergy);
	if (Block != NagaraItems::EBlock::None)
	{
		if (const TCHAR* Why = NagaraItems::BlockText(Block); Why[0] != 0)
		{
			SetFeedback(FString::Printf(TEXT("%s: %s"), NagaraItems::Name(Item), Why), FLinearColor(0.75f, 0.68f, 0.55f));
		}
		return Block;
	}
	LastItemUseTime = T;
	switch (Item)
	{
	case ENagaraItem::HealthPotion:
		Heal(MaxHP * ItemTuning.PotionHealShare * TraitPotionScale);
		SetFeedback(TEXT("HEALTH POTION"), FLinearColor(0.9f, 0.25f, 0.2f));
		break;
	case ENagaraItem::AstraElixir:
		AddAstraEnergy(MaxAstraEnergy);
		SetFeedback(TEXT("ASTRA ELIXIR"), FLinearColor(0.3f, 0.75f, 1.f));
		break;
	case ENagaraItem::HerbPouch:
		HerbEndTime = T + ItemTuning.HerbDuration;
		SetFeedback(TEXT("HERB POUCH"), FLinearColor(0.45f, 0.85f, 0.4f));
		break;
	case ENagaraItem::Ration:
		RationEndTime = T + ItemTuning.RationDuration;
		SetFeedback(TEXT("RATION"), FLinearColor(0.9f, 0.65f, 0.3f));
		break;
	default:
		break;
	}
	return NagaraItems::EBlock::None;
}

float UNagaraCombatComponent::GetHerbRemaining() const
{
	return FMath::Max(0.f, float(HerbEndTime - Now()));
}

float UNagaraCombatComponent::GetRationRemaining() const
{
	return FMath::Max(0.f, float(RationEndTime - Now()));
}

bool UNagaraCombatComponent::BlocksMovementInput() const
{
	return State == ENagaraCombatState::Staggered || State == ENagaraCombatState::CastingAstra
		|| State == ENagaraCombatState::Dead || State == ENagaraCombatState::Dodging;
}

float UNagaraCombatComponent::GetAstraCooldownRemaining() const
{
	return bUseLegacyAgniAstra ? FMath::Max(0.f, float(AstraReadyTime - Now())) : GetAstraSlotCooldown(SelectedAstra);
}

FName UNagaraCombatComponent::GetCurrentStepName() const
{
	if (ComboData && ComboData->Steps.IsValidIndex(CurrentStep) && State == ENagaraCombatState::Attacking)
	{
		// a finisher reuses a step's swing but is its own move (the HUD names it; "Finisher" is the L L H L string's last hit)
		return bFinisherActive ? FName(TEXT("Execution")) : ComboData->Steps[CurrentStep].Name;
	}
	return NAME_None;
}

void UNagaraCombatComponent::ResetCombat()
{
	StopAttackAnims();
	if (UAnimInstance* Anim = GetAnim())
	{
		Anim->Montage_Stop(0.2f);
	}
	HP = MaxHP;
	CurrentStep = INDEX_NONE;
	bChargeActive = false;
	bAstraBurstPending = false;
	AstraReadyTime = 0.0;
	MoveCancelTime = -100.0;
	LastAttackInputTime = 0.0;
	LastHurtTime = -100.0;
	LastDodgeCounterTime = -100.0;
	HerbEndTime = -1.0;
	RationEndTime = -1.0;
	LastItemUseTime = -100.0;
	DeathTelemetry = FNagaraDeathTelemetry();
	// Astras: energy back to the run start, cooldowns cleared, barrier / empowered state / hit-stop ended
	EndAstraMotion();
	EndAstraHitStop();
	bAstraImpactPending = false;
	AstraEnergy = FMath::Min(StartAstraEnergy, MaxAstraEnergy);
	BreathState = FNagaraBreathState();
	BreathState.Value = BreathTuning.Max;
	AstraSlotReadyTime.Init(0.0, int32(ENagaraAstraType::Count));
	if (ANagaraAstraEffect* Barrier = ActiveBarrier.Get())
	{
		Barrier->Destroy(); // silently: a reset must not shove or damage anything
	}
	ActiveBarrier = nullptr;
	BarrierHP = 0.f;
	if (EmpoweredEndTime > 0.0)
	{
		EmpoweredEndTime = -1.0;
		EmpowerMultiplier = 1.f;
		OnVajraStormChanged.Broadcast(false);
	}
	if (ACharacter* Char = GetCharacter())
	{
		if (Char->GetCharacterMovement()->MovementMode == MOVE_None)
		{
			Char->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
	}
	SetState(ENagaraCombatState::Idle);
	OnHealthChanged.Broadcast(HP, MaxHP);
}

void UNagaraCombatComponent::Heal(float Amount)
{
	if (!IsAlive() || Amount <= 0.f)
	{
		return;
	}
	HP = FMath::Min(HP + Amount, MaxHP);
	OnHealthChanged.Broadcast(HP, MaxHP);
}

void UNagaraCombatComponent::ResetHeldInputs()
{
	bHeavyHeld = false;
	bPressDuringCharge = false;
	BufferedInput = ENagaraAttackInput::None;
	BlockEnd();
}

void UNagaraCombatComponent::AddMaxHP(float Delta, bool bHealDelta)
{
	MaxHP = FMath::Max(10.f, MaxHP + Delta);
	if (IsAlive())
	{
		if (bHealDelta && Delta > 0.f)
		{
			HP = FMath::Min(MaxHP, HP + Delta);
		}
		else
		{
			HP = FMath::Min(HP, MaxHP);
		}
	}
	OnHealthChanged.Broadcast(HP, MaxHP);
}

int32 UNagaraCombatComponent::GetBoonRank(FName BoonId) const
{
	const int32* Found = ActiveBoonRanks.Find(BoonId);
	return Found ? *Found : 0;
}

void UNagaraCombatComponent::RefreshWornGear()
{
	// scripted checks measure the unarmed hero; a profile save on this machine must not change those numbers
	const TCHAR* Cmd = FCommandLine::Get();
	if (FParse::Param(Cmd, TEXT("NagaraCombatCheck")) || FParse::Param(Cmd, TEXT("NagaraMapCheck"))
		|| FParse::Param(Cmd, TEXT("NagaraStoryCheck")) || FParse::Param(Cmd, TEXT("NagaraRunCheck")))
	{
		return;
	}
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	const UNagaraProfileSave* Profile = nullptr;
	if (GI)
	{
		if (const UNagaraProfileSubsystem* Profiles = GI->GetSubsystem<UNagaraProfileSubsystem>())
		{
			Profile = Profiles->GetProfile();
		}
	}
	const FNagaraLootTuning Tune;
	const TArray<FNagaraGearItem> Worn = Profile ? NagaraProfile::WornList(*Profile) : TArray<FNagaraGearItem>();
	const FNagaraGearStats Stats = NagaraLoot::SumStats(Worn, Tune);
	WornPowers = NagaraLoot::PowersOf(Worn);
	GearDamageScale = NagaraLoot::OutgoingDamageScale(Stats);
	GearAstraDamageScale = NagaraLoot::AstraDamageScale(Stats);

	NagaraTraits::FMods Traits;
	if (GI)
	{
		if (const UNagaraStorySubsystem* Story = GI->GetSubsystem<UNagaraStorySubsystem>())
		{
			Traits = NagaraTraits::ModsFor(Story->GetReunitedSurvivors());
		}
	}
	GearMoveScale = (1.f + Stats.Get(ENagaraAffix::MoveSpeed) / 100.f) * Traits.Move;
	GearAstraGain = (1.f + Stats.Get(ENagaraAffix::AstraCharge) / 100.f) * Traits.AstraGain;
	TraitHeavyPoise = Traits.HeavyPoise;
	TraitPotionScale = (1.f + Stats.Get(ENagaraAffix::PotionHealing) / 100.f) * Traits.PotionHeal;

	const float WantHP = BaseMaxHP * (Stats.Get(ENagaraAffix::MaxHealth) / 100.f);
	const float Delta = WantHP - AppliedGearHP;
	AppliedGearHP = WantHP;
	if (!FMath::IsNearlyZero(Delta))
	{
		AddMaxHP(Delta, true);
	}
}

void UNagaraCombatComponent::ApplyBoon(FName BoonId)
{
	const FNagaraBoonDef* Def = NagaraBoonRules::FindDef(BoonId);
	if (!Def)
	{
		return;
	}
	const int32 OldRank = GetBoonRank(BoonId);
	if (OldRank >= Def->MaxRank)
	{
		return;
	}
	const int32 NewRank = OldRank + 1;
	ActiveBoonRanks.Add(BoonId, NewRank);

	const float OldVal = NagaraBoonRules::GetValue(BoonId, OldRank, 0.f);
	const float NewVal = NagaraBoonRules::GetValue(BoonId, NewRank, 0.f);
	const float DeltaVal = NewVal - OldVal;

	if (BoonId == TEXT("WindStep"))
	{
		SpeedMultiplier += DeltaVal;
	}
	else if (BoonId == TEXT("HeavyMomentum"))
	{
		AddMaxHP(DeltaVal, true);
		DamageTakenMultiplier = FMath::Max(0.55f, DamageTakenMultiplier - 0.06f);
	}
	else if (BoonId == TEXT("ResonantEdge"))
	{
		AstraEnergyGainMultiplier += DeltaVal;
	}
	else if (BoonId == TEXT("ConductiveField"))
	{
		AstraCooldownMultiplier = FMath::Clamp(1.f - NewVal, 0.35f, 1.f);
	}

	SetFeedback(FString::Printf(TEXT("%s  RANK %d"), *Def->Title.ToString().ToUpper(), NewRank), FLinearColor(0.25f, 1.f, 0.6f));
}

void UNagaraCombatComponent::ClearBoons()
{
	ActiveBoonRanks.Reset();
	MaxHP = BaseMaxHP;
	HP = FMath::Min(HP, MaxHP);
	DamageMultiplier = 1.f;
	DamageTakenMultiplier = 1.f;
	SpeedMultiplier = 1.f;
	AstraEnergyGainMultiplier = 1.f;
	AstraCooldownMultiplier = 1.f;
	OnHealthChanged.Broadcast(HP, MaxHP);
}

void UNagaraCombatComponent::SetTrapDamageContext(const FText& TrapName)
{
	DeathTelemetry.KillerName = TrapName;
	DeathTelemetry.AttackLabel = NSLOCTEXT("NagaraDeath", "TrapAtk", "Hazard");
	DeathTelemetry.bWasTrap = true;
	DeathTelemetry.bWasGuardBreak = false;
	DeathTelemetry.bWasSideHit = false;
	DeathTelemetry.FatalHitResult = ENagaraHitResult::Hit;
}

void UNagaraCombatComponent::ApplyBoonRadialStrike(float Radius, float Damage, float PoiseDamage, bool bGuardBreak, AActor* ExcludeActor)
{
	AActor* Owner = GetOwner();
	if (!Owner || !GetWorld() || Radius <= 0.f)
	{
		return;
	}
	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraBoonRadial), false, Owner);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Owner->GetActorLocation(), FQuat::Identity, Objects, FCollisionShape::MakeSphere(Radius), Params);

	TSet<AActor*> Done;
	for (const FOverlapResult& O : Overlaps)
	{
		AActor* A = O.GetActor();
		if (!A || A == Owner || A == ExcludeActor || Done.Contains(A) || A->ActorHasTag(FName("Player")))
		{
			continue;
		}
		Done.Add(A);
		if (INagaraCombatTarget* CT = Cast<INagaraCombatTarget>(A))
		{
			if (CT->IsCombatAlive())
			{
				FNagaraHit Hit;
				Hit.Damage = Damage * DamageMultiplier;
				Hit.PoiseDamage = PoiseDamage;
				Hit.Knockback = 240.f;
				Hit.bGuardBreak = bGuardBreak;
				Hit.Instigator = Owner;
				Hit.Origin = Owner->GetActorLocation();
				Hit.ImpactPoint = A->GetActorLocation();
				CT->ReceiveCombatHit(Hit);
				PlayMeleeHitFX(A->GetActorLocation(), false);
			}
		}
	}
}

void UNagaraCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	TickHardLock(DeltaTime);

	const double T = Now();

	if (bAstraBurstPending && T >= AstraBurstTime)
	{
		DoAstraBurst();
	}

	// ---- Astras: hit-stop (real time), energy regen, empowered timer, procedural cast motion, impact
	TickAstraHitStop();
	if (State != ENagaraCombatState::Dead)
	{
		NagaraBreath::Tick(BreathState, BreathTuning, DeltaTime);
		AstraEnergy = NagaraAstra::AddEnergy(AstraEnergy, AstraEnergyRegen * DeltaTime, MaxAstraEnergy);
		// a Ration heals slowly while the hero has not been hit for a few seconds
		if (RationEndTime > T && HP < MaxHP)
		{
			const float Gain = NagaraItems::RationHeal(MaxHP, ItemTuning.RationHealSharePerSecond, float(T - LastHurtTime), ItemTuning.RationHitPause, DeltaTime);
			if (Gain > 0.f)
			{
				HP = FMath::Min(HP + Gain, MaxHP);
				OnHealthChanged.Broadcast(HP, MaxHP);
			}
		}
	}
	if (EmpoweredEndTime > 0.0 && T >= EmpoweredEndTime)
	{
		EmpoweredEndTime = -1.0;
		EmpowerMultiplier = 1.f;
		SetFeedback(TEXT("VAJRA STORM FADES"), FLinearColor(0.6f, 0.8f, 0.6f));
		OnVajraStormChanged.Broadcast(false);
	}
	if (State == ENagaraCombatState::CastingAstra && !bUseLegacyAgniAstra)
	{
		TickAstraMotion(float(T - AstraCastStart) - DeltaTime, DeltaTime);
		// the Storm's slam lands when the feet do (ImpactDelay is only the latest it can happen)
		const ACharacter* Char = GetCharacter();
		if (bAstraSlamming && bAstraImpactPending && Char && Char->GetCharacterMovement()->IsMovingOnGround())
		{
			AstraImpactTime = FMath::Min(AstraImpactTime, T);
		}
	}
	if (bAstraImpactPending && T >= AstraImpactTime)
	{
		DoAstraImpact();
	}

	// a remembered dodge press
	if (LastDodgeInputTime > 0.0)
	{
		if (!NagaraCombat::IsInputFresh(T, LastDodgeInputTime, DodgeBufferTime)) { LastDodgeInputTime = 0.0; }
		else if ((State == ENagaraCombatState::Idle || State == ENagaraCombatState::Attacking || State == ENagaraCombatState::Blocking) && T >= LastDodgeEndTime + DodgeCooldown)
		{
			LastDodgeInputTime = 0.0;
			Dodge();
		}
	}

	// moving breaks out of a swing's recovery (never out of a finisher, never before the blow has landed)
	if (IsComboOpen() && !bFinisherActive && T - ComboOpenTime >= MoveCancelDelay)
	{
		const ACharacter* Char = GetCharacter();
		if (Char && Char->GetCharacterMovement()->GetCurrentAcceleration().SizeSquared2D() > 1.f)
		{
			MoveCancelStep = CurrentStep;
			StopAttackAnims(0.22f);
			ReturnToNeutral();
			MoveCancelTime = T;
			bSwingRanOut = false;
		}
	}

	// guard tracks the nearest threat; with none around it follows the camera
	if (State == ENagaraCombatState::Blocking)
	{
		if (AActor* Threat = FindTarget(FVector::ForwardVector, BlockTrackRadius, 360.f))
		{
			SetDesiredYawToward(Threat, false);
		}
		else if (const ACharacter* Char = GetCharacter())
		{
			if (const AController* Ctrl = Char->GetController())
			{
				DesiredYaw = Ctrl->GetControlRotation().Yaw;
				bHasDesiredYaw = true;
			}
		}
	}

	// lunge: dash strikes and ripostes drive the character forward at the start of the swing
	if (State == ENagaraCombatState::Attacking && !bChargeActive && ComboData && ComboData->Steps.IsValidIndex(CurrentStep))
	{
		const FNagaraAttackStep& Step = ComboData->Steps[CurrentStep];
		if (Step.Lunge > 0.f && !bFinisherActive && T - StepStartTime < Step.LungeTime)
		{
			if (ACharacter* Char = GetCharacter())
			{
				const FVector Dir = bHasDesiredYaw ? FRotator(0.f, DesiredYaw, 0.f).Vector() : Char->GetActorForwardVector();
				FVector& Vel = Char->GetCharacterMovement()->Velocity;
				Vel = FVector(Dir.X * Step.Lunge, Dir.Y * Step.Lunge, Vel.Z);
			}
		}
		// step-in toward the soft-lock target: a direct, collision-swept slide, so root-motion swings get it too
		else if (StepInDistance > 0.f)
		{
			const float E1 = float(T - StepStartTime);
			const float D = NagaraAstra::SmoothTravelDelta(StepInDistance, AttackStepInTime, StepInElapsed, E1);
			StepInElapsed = E1;
			ACharacter* Char = GetCharacter();
			if (D > 0.f && Char)
			{
				FHitResult Blocked;
				Char->GetCharacterMovement()->SafeMoveUpdatedComponent(StepInDir * D, Char->GetActorQuat(), true, Blocked);
			}
			if (E1 >= AttackStepInTime)
			{
				StepInDistance = 0.f;
			}
		}
	}
	else
	{
		StepInDistance = 0.f;
	}

	// smooth turn toward the attack / block / Astra target
	if (bHasDesiredYaw && (State == ENagaraCombatState::Attacking || State == ENagaraCombatState::Blocking || State == ENagaraCombatState::CastingAstra))
	{
		if (ACharacter* Char = GetCharacter())
		{
			const FRotator Cur = Char->GetActorRotation();
			const FRotator Target(0.f, DesiredYaw, 0.f);
			if (State == ENagaraCombatState::Attacking)
			{
				// Use the world clock directly. Hit-stop changes actor dilation mid-frame.
				const float Alpha = NagaraCombat::AttackTurnAlpha(GetWorld()->GetDeltaSeconds(), FacingInterpSpeed);
				Char->SetActorRotation(Cur + (Target - Cur).GetNormalized() * Alpha);
			}
			else
			{
				Char->SetActorRotation(FMath::RInterpTo(Cur, Target, DeltaTime / FMath::Max(Char->CustomTimeDilation, 0.01f), FacingInterpSpeed));
			}
		}
	}

	switch (State)
	{
	case ENagaraCombatState::Dodging:
	{
		if (T - DodgeStartTime < DodgeDriveTime)
		{
			if (ACharacter* Char = GetCharacter())
			{
				FVector& Vel = Char->GetCharacterMovement()->Velocity;
				const float Speed = NagaraCombat::DodgeSpeedAt(float(T - DodgeStartTime), DodgeSpeed, DodgeBlendInTime, DodgeDriveTime, DodgeEaseOutPower);
				Vel = FVector(DodgeDir.X * Speed, DodgeDir.Y * Speed, Vel.Z);
			}
		}
		// recovery cancel: a fresh attack press after the burst ends the dodge early and the attack comes out
		const bool bCancel = T - DodgeStartTime >= DodgeCancelTime && NagaraCombat::IsInputFresh(T, LastAttackInputTime, 0.3f);
		if (bCancel || T - DodgeStartTime >= DodgeDuration)
		{
			ReturnToNeutral();
		}
		break;
	}

	case ENagaraCombatState::Staggered:
		if (T >= StateEndTime)
		{
			ReturnToNeutral();
		}
		break;

	case ENagaraCombatState::CastingAstra:
		if (UAnimMontage* M = AstraMontage.Get())
		{
			// the clip leaves while the hand-keyed pose eases out over the same time, so the recovery goes straight to how the hero stands
			const FNagaraAstraSpec* Spec = FindAstraSpec(CastingType);
			const float Out = Spec ? Spec->BlendOut : 0.22f;
			UAnimInstance* AnimInst = GetAnim();
			if (T >= StateEndTime - Out && AnimInst && AnimInst->Montage_IsPlaying(M))
			{
				AnimInst->Montage_Stop(Out, M);
				AstraMontage = nullptr;
			}
		}
		if (T >= StateEndTime)
		{
			EndAstraMotion();
			ReturnToNeutral();
		}
		break;

	case ENagaraCombatState::Dead:
		if (bRespawnOnDeath && T >= StateEndTime)
		{
			Respawn();
		}
		break;

	default:
		break;
	}
}

void UNagaraCombatComponent::ReturnToNeutral()
{
	CurrentStep = INDEX_NONE;
	bChargeActive = false;

	if (bBlockHeld)
	{
		EnterBlock();
		return;
	}
	SetState(ENagaraCombatState::Idle);

	// an attack pressed during a dodge / stagger comes out as soon as control returns
	if (NagaraCombat::IsInputFresh(Now(), LastAttackInputTime, 0.3f))
	{
		const ENagaraAttackInput Input = BufferedInput;
		LastAttackInputTime = 0.0;
		if (Input == ENagaraAttackInput::Heavy && bHeavyHeld)
		{
			StartCharge();
		}
		else if (Input == ENagaraAttackInput::Light && TryStartFinisher())
		{
			// an enemy open to a finisher takes the press
		}
		else if (ComboData)
		{
			StartStep(ResolveOpenerStep(Input), true);
		}
	}
}

int32 UNagaraCombatComponent::ResolveOpenerStep(ENagaraAttackInput Input) const
{
	if (!ComboData)
	{
		return INDEX_NONE;
	}
	const double T = Now();
	NagaraCombat::FOpenerContext Ctx;
	Ctx.bRiposteWindow = T - LastPerfectBlockTime <= ComboData->RiposteWindow;
	Ctx.bDodgeCounterWindow = T - LastDodgeEndTime <= ComboData->DodgeCounterWindow;
	if (const ACharacter* Char = GetCharacter())
	{
		Ctx.bSprinting = Char->GetCharacterMovement()->IsMovingOnGround() && Char->GetVelocity().Size2D() >= ComboData->SprintAttackSpeed;
	}
	NagaraCombat::FOpenerSteps Openers;
	Openers.LightStart = ComboData->LightStart;
	Openers.HeavyStart = ComboData->HeavyStart;
	Openers.Riposte = ComboData->RiposteStep;
	Openers.DodgeCounter = ComboData->DodgeCounterStep;
	Openers.Sprint = ComboData->SprintStep;
	return NagaraCombat::ResolveOpener(ComboData->Steps, Input, Ctx, Openers);
}

// ------------------------------------------------------------------ attacks

void UNagaraCombatComponent::LightAttack()
{
	PressAttack(ENagaraAttackInput::Light);
}

void UNagaraCombatComponent::HeavyAttackStart()
{
	bHeavyHeld = true;
	PressAttack(ENagaraAttackInput::Heavy);
}

void UNagaraCombatComponent::HeavyAttackEnd()
{
	bHeavyHeld = false;
	if (bChargeActive)
	{
		// Quick-tap heavy unleashes HeavyStart immediately instead of stalling until CheckChargedAttack.
		ResolveCharge();
	}
}

void UNagaraCombatComponent::PressAttack(ENagaraAttackInput Input)
{
	if (!ComboData)
	{
		return;
	}
	switch (State)
	{
	case ENagaraCombatState::Idle:
	case ENagaraCombatState::Blocking: // attacking drops the guard
		if (State == ENagaraCombatState::Idle && Now() - MoveCancelTime <= ComboMemoryTime && !(bSwingRanOut && Input == ENagaraAttackInput::Heavy))
		{
			// the last swing was a moment ago: the string carries on, so a slow rhythm does not repeat the first swing
			const int32 Next = NagaraCombat::ResolveNextStep(ComboData->Steps, MoveCancelStep, Input, ComboData->LightStart, ComboData->HeavyStart);
			MoveCancelTime = -100.0;
			if (!(Input == ENagaraAttackInput::Light && TryStartFinisher()) && !(Next != INDEX_NONE && StartStep(Next, true)))
			{
				StartStep(ResolveOpenerStep(Input), true);
			}
			return;
		}
		if (Input == ENagaraAttackInput::Heavy)
		{
			StartCharge();
		}
		else if (!TryStartFinisher()) // the finisher wins whenever an open enemy is in reach
		{
			StartStep(ResolveOpenerStep(Input), true);
		}
		break;

	case ENagaraCombatState::Attacking:
		if (bChargeActive)
		{
			// winding up a heavy: holding decides tap vs charge, but a fresh press is remembered so that
			// mashing H H H (or H L) still chains once the heavy swing comes out
			bPressDuringCharge = true;
			BufferedInput = Input;
			return;
		}
		// fallthrough: buffer for the combo check
	case ENagaraCombatState::Dodging:
	case ENagaraCombatState::Staggered:
	case ENagaraCombatState::CastingAstra:
		LastAttackInputTime = Now();
		LastDodgeInputTime = 0.0; // the latest press wins
		BufferedInput = Input;
		if (IsComboOpen())
		{
			TryChain(false); // past the combo point: chain now, not at the end of the recovery
		}
		break;

	default:
		break;
	}
}

bool UNagaraCombatComponent::StartStep(int32 StepIndex, bool bForceRestart)
{
	if (!ComboData || !ComboData->Steps.IsValidIndex(StepIndex))
	{
		return false;
	}
	const FNagaraAttackStep& Step = ComboData->Steps[StepIndex];
	UAnimInstance* Anim = GetAnim();
	if (!Step.Montage || !Anim)
	{
		UE_LOG(LogNagaraCombat, Warning, TEXT("Attack step %s has no montage or anim instance"), *Step.Name.ToString());
		return false;
	}

	bFinisherActive = false; // TryStartFinisher marks its own swing after this
	FinisherTarget = nullptr;
	SetState(ENagaraCombatState::Attacking);
	CurrentStep = StepIndex;
	StepStartTime = Now();
	ComboOpenTime = 0.0;
	bChargeActive = false;
	HitThisStep.Reset();
	SetupBladeWindow(Step, Step.Montage, Step.Section);
	StepHistory.Add(Step.Name);
	FaceBestTarget();

	const float Rate = Step.PlayRate * AttackSpeedScale;
	const FAnimMontageInstance* Inst = Anim->GetActiveInstanceForMontage(Step.Montage);
	if (!bForceRestart && Inst && !Inst->IsStopped())
	{
		// same montage still playing: jump to the next section (keeps the blend smooth)
		Anim->Montage_JumpToSection(Step.Section, Step.Montage);
		Anim->Montage_SetPlayRate(Step.Montage, Rate);
	}
	else
	{
		// The light string uses separate clips. Carry the outgoing pose into the
		// next wind-up for up to 90 ms, ending before the trace window. Leave
		// openers, dodge cancels, authored long blends and charge releases alone.
		FAlphaBlendArgs Blend = Step.Montage->GetBlendInArgs();
		if (!bForceRestart && BladeStats.bBladeWindow && Rate > 0.f && Blend.BlendTime < 0.09f)
		{
			float SectionStart = 0.f, SectionEnd = 0.f;
			const int32 Section = Step.Montage->GetSectionIndex(Step.Section);
			if (Step.Montage->IsValidSectionIndex(Section))
			{
				Step.Montage->GetSectionStartAndEndTime(Section, SectionStart, SectionEnd);
			}
			const float Available = (BladeWindowStartT - SectionStart) / Rate;
			if (Available > Blend.BlendTime)
			{
				Blend.BlendTime = FMath::Min(0.09f, Available);
				Blend.BlendOption = EAlphaBlendOption::HermiteCubic;
			}
		}
		if (Anim->Montage_PlayWithBlendIn(Step.Montage, Blend, Rate, EMontagePlayReturnType::MontageLength, 0.f, true) <= 0.f)
		{
			UE_LOG(LogNagaraCombat, Warning, TEXT("Could not play montage for step %s"), *Step.Name.ToString());
			ReturnToNeutral();
			return false;
		}
		if (!Step.Section.IsNone())
		{
			Anim->Montage_JumpToSection(Step.Section, Step.Montage);
		}
		FOnMontageBlendingOutStarted BlendOut = FOnMontageBlendingOutStarted::CreateUObject(this, &UNagaraCombatComponent::OnAttackBlendingOut, ++PlayId);
		Anim->Montage_SetBlendingOutDelegate(BlendOut, Step.Montage);
	}

	NotifyDangerAhead();
	OnStepStarted.Broadcast(Step.Name);
	return true;
}

void UNagaraCombatComponent::StartCharge()
{
	UAnimInstance* Anim = GetAnim();
	if (!ComboData || !ComboData->ChargeMontage || !Anim)
	{
		StartStep(ComboData ? ComboData->HeavyStart : INDEX_NONE, true);
		return;
	}
	SetState(ENagaraCombatState::Attacking);
	CurrentStep = ComboData->HeavyStart;
	StepStartTime = Now();
	ComboOpenTime = 0.0;
	bChargeActive = true;
	BladeWindowMontage.Reset();
	bHasBladeSample = false;
	SetupSwingTrail(nullptr, -1.f, 0.f, 0.f); // no trail while the blow is held; the release sets one
	bCharged = false;
	bPressDuringCharge = false;
	ChargeLoops = 0;
	HitThisStep.Reset();
	FaceBestTarget();

	if (Anim->Montage_Play(ComboData->ChargeMontage, AttackSpeedScale, EMontagePlayReturnType::MontageLength, 0.f, true) <= 0.f)
	{
		ReturnToNeutral();
		return;
	}
	FOnMontageBlendingOutStarted BlendOut = FOnMontageBlendingOutStarted::CreateUObject(this, &UNagaraCombatComponent::OnAttackBlendingOut, ++PlayId);
	Anim->Montage_SetBlendingOutDelegate(BlendOut, ComboData->ChargeMontage);
	NotifyDangerAhead();
}

void UNagaraCombatComponent::HandleCheckChargedAttack()
{
	if (!bChargeActive || !ComboData)
	{
		return;
	}
	++ChargeLoops;
	if (bHeavyHeld && ChargeLoops < ComboData->MaxChargeLoops)
	{
		bCharged = true;
		if (UAnimInstance* Anim = GetAnim())
		{
			Anim->Montage_JumpToSection(ComboData->ChargeLoopSection, ComboData->ChargeMontage);
		}
	}
	else
	{
		ResolveCharge();
	}
}

void UNagaraCombatComponent::ResolveCharge()
{
	if (!bChargeActive || !ComboData)
	{
		return;
	}
	bChargeActive = false;
	const bool bBufferedDuringWindup = bPressDuringCharge && !bCharged;
	bPressDuringCharge = false;
	if (!bCharged)
	{
		if (StartStep(ComboData->HeavyStart, true) && bBufferedDuringWindup)
		{
			LastAttackInputTime = Now();
		}
		return;
	}
	CurrentStep = ComboData->ChargedStep;
	if (!ComboData->Steps.IsValidIndex(CurrentStep))
	{
		ReturnToNeutral();
		return;
	}
	const FNagaraAttackStep& Step = ComboData->Steps[CurrentStep];
	StepStartTime = Now();
	LastAttackInputTime = 0.0;
	HitThisStep.Reset();
	StepHistory.Add(Step.Name);
	FaceBestTarget();
	if (UAnimInstance* Anim = GetAnim())
	{
		Anim->Montage_JumpToSection(ComboData->ChargeAttackSection, ComboData->ChargeMontage);
		Anim->Montage_SetPlayRate(ComboData->ChargeMontage, Step.PlayRate * AttackSpeedScale);
	}
	// Release stays on the charge montage, which can differ from the step's regular montage.
	SetupBladeWindow(Step, ComboData->ChargeMontage, ComboData->ChargeAttackSection);
	NotifyDangerAhead();
	OnStepStarted.Broadcast(Step.Name);
}

void UNagaraCombatComponent::HandleCheckCombo()
{
	if (State == ENagaraCombatState::Attacking && !bChargeActive && !TryChain(false))
	{
		ComboOpenTime = Now();
	}
}

bool UNagaraCombatComponent::TryChain(bool bForceRestart)
{
	// any press made during the current swing counts, however early: the swing carries straight
	// into the next one at the combo point instead of dropping the input
	if (!ComboData || LastAttackInputTime <= 0.0 || LastAttackInputTime < StepStartTime - 0.05)
	{
		return false;
	}
	const ENagaraAttackInput Input = BufferedInput;
	const double PressedAt = LastAttackInputTime;
	LastAttackInputTime = 0.0; // consume
	// souls-like rule: a light press with an enemy open to a finisher is the finisher, even in the middle of a string
	if (Input == ENagaraAttackInput::Light && !bFinisherActive && TryStartFinisher())
	{
		return true;
	}
	const int32 Next = NagaraCombat::ResolveNextStep(ComboData->Steps, CurrentStep, Input, ComboData->LightStart, ComboData->HeavyStart);
	if (Next == INDEX_NONE)
	{
		LastAttackInputTime = PressedAt; // the string ends here: a late press opens a new one when the swing is over
		return false;
	}
	return StartStep(Next, bForceRestart);
}

void UNagaraCombatComponent::OnAttackBlendingOut(UAnimMontage* Montage, bool bInterrupted, int32 Id)
{
	if (Id != PlayId || State != ENagaraCombatState::Attacking || bInterrupted)
	{
		return; // stale (a newer swing started) or cancelled by a dodge / hit
	}
	if (!TryChain(true))
	{
		MoveCancelStep = CurrentStep;
		MoveCancelTime = Now();
		bSwingRanOut = true;
		ReturnToNeutral();
	}
}

void UNagaraCombatComponent::StopAttackAnims(float BlendOut)
{
	bChargeActive = false;
	++PlayId; // invalidate pending blend-out callbacks
	UAnimInstance* Anim = GetAnim();
	if (!Anim || !ComboData)
	{
		return;
	}
	for (const FNagaraAttackStep& Step : ComboData->Steps)
	{
		if (Step.Montage)
		{
			Anim->Montage_Stop(BlendOut, Step.Montage);
		}
	}
	if (ComboData->ChargeMontage)
	{
		Anim->Montage_Stop(BlendOut, ComboData->ChargeMontage);
	}
}

AActor* UNagaraCombatComponent::FindTarget(const FVector& Desired, float Radius, float ConeDegrees) const
{
	const ACharacter* Char = GetCharacter();
	if (!Char || Radius <= 0.f)
	{
		return nullptr;
	}
	const FVector Origin = Char->GetActorLocation();
	const bool bFullCircle = ConeDegrees >= 360.f;
	const float MinDot = bFullCircle ? -2.f : FMath::Cos(FMath::DegreesToRadians(ConeDegrees * 0.5f));

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraSoftLock), false, Char);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Radius), Params);

	AActor* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (const FOverlapResult& O : Overlaps)
	{
		AActor* A = O.GetActor();
		if (!A || A == Char)
		{
			continue;
		}
		const INagaraCombatTarget* Target = Cast<INagaraCombatTarget>(A);
		if (!Target || !Target->IsCombatAlive())
		{
			continue;
		}
		const FVector To = A->GetActorLocation() - Origin;
		const float DistSq = To.SizeSquared2D();
		// Skip normalization and cone checks if already farther than current best
		if (DistSq >= BestDistSq)
		{
			continue;
		}
		if (!bFullCircle && FVector::DotProduct(To.GetSafeNormal2D(), Desired) < MinDot)
		{
			continue;
		}
		BestDistSq = DistSq;
		Best = A;
	}
	return Best;
}

void UNagaraCombatComponent::SetDesiredYawToward(const AActor* Target, bool bSnap)
{
	ACharacter* Char = GetCharacter();
	if (!Char || !Target)
	{
		return;
	}
	const FVector Dir = (Target->GetActorLocation() - Char->GetActorLocation()).GetSafeNormal2D();
	if (Dir.IsNearlyZero())
	{
		return;
	}
	DesiredYaw = Dir.Rotation().Yaw;
	bHasDesiredYaw = true;
	if (bSnap)
	{
		Char->SetActorRotation(FRotator(0.f, DesiredYaw, 0.f));
	}
}

void UNagaraCombatComponent::FaceBestTarget()
{
	ACharacter* Char = GetCharacter();
	if (!Char)
	{
		return;
	}
	const FVector Accel = Char->GetCharacterMovement()->GetCurrentAcceleration();
	const FVector Desired = Accel.SizeSquared2D() > 1.f ? Accel.GetSafeNormal2D() : Char->GetActorForwardVector().GetSafeNormal2D();

	StepInDistance = 0.f;
	StepInElapsed = 0.f;
	// a hard lock overrides the soft lock: every swing turns toward the locked target
	AActor* Best = HardLockTarget.Get();
	if (!Best)
	{
		Best = FindTarget(Desired, SoftLockRadius, SoftLockAngle);
	}
	if (Best)
	{
		SetDesiredYawToward(Best, false);
		// a swing at an enemy just out of blade reach (the last hit knocked it back) steps in so the blade can land
		const FVector To = Best->GetActorLocation() - Char->GetActorLocation();
		StepInDistance = NagaraCombat::AttackStepInDistance(float(To.Size2D()), AttackStrikeDistance, AttackMaxStepIn);
		StepInDir = To.GetSafeNormal2D();
	}
	else if (!Desired.IsNearlyZero())
	{
		DesiredYaw = Desired.Rotation().Yaw;
		bHasDesiredYaw = true;
	}
}

void UNagaraCombatComponent::SetFeedback(const FString& Text, const FLinearColor& Color)
{
	FeedbackText = Text;
	FeedbackColor = Color;
	FeedbackTime = Now();
}

void UNagaraCombatComponent::NotifyDangerAhead()
{
	ACharacter* Char = GetCharacter();
	if (!Char)
	{
		return;
	}
	TArray<FHitResult> Hits;
	const FVector Start = Char->GetActorLocation();
	const FVector End = Start + Char->GetActorForwardVector() * 300.f;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraDanger), false, Char);
	GetWorld()->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(100.f), Params);
	TSet<AActor*> Done;
	for (const FHitResult& H : Hits)
	{
		AActor* A = H.GetActor();
		if (A && !Done.Contains(A))
		{
			Done.Add(A);
			if (ICombatDamageable* D = Cast<ICombatDamageable>(A))
			{
				D->NotifyDanger(Start, Char);
			}
		}
	}
}

void UNagaraCombatComponent::HandleAttackTrace()
{
	if (State != ENagaraCombatState::Attacking || bChargeActive || !ComboData || !ComboData->Steps.IsValidIndex(CurrentStep))
	{
		return;
	}
	ACharacter* Char = GetCharacter();
	const FNagaraAttackStep& Step = ComboData->Steps[CurrentStep];
	if (bFinisherActive)
	{
		LandFinisherBlow();
		return;
	}
	if (BladeWindowMontage.IsValid() && BladeComp.IsValid() && Step.AreaRadius <= 0.f)
	{
		return; // the blade lands this swing (TickBladeTrace)
	}

	const FVector Fwd = Char->GetActorForwardVector();
	const FVector Base = Char->GetActorLocation();
	const bool bArea = Step.AreaRadius > 0.f;
	const FVector Start = bArea ? Base : Base + Fwd * 30.f;
	const FVector End = bArea ? Base + FVector(0, 0, 1.f) : Base + Fwd * FMath::Max(30.f, Step.Reach - Step.Radius);
	const float SweepRadius = bArea ? Step.AreaRadius : Step.Radius;
	if (bArea)
	{
		// ground slam ring at the feet
		const float HalfHeight = Char->GetCapsuleComponent() ? Char->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
		SpawnFX(PerfectBlockFXClass, Base - FVector(0, 0, HalfHeight - 5.f), Step.AreaRadius);
	}

	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraSwordTrace), false, Char);

	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, Objects, FCollisionShape::MakeSphere(SweepRadius), Params);

	if (CVarCombatDebug.GetValueOnGameThread() > 0)
	{
		DrawDebugCapsule(GetWorld(), (Start + End) * 0.5f, (End - Start).Size() * 0.5f + SweepRadius, SweepRadius,
			FRotationMatrix::MakeFromZ(Fwd).ToQuat(), FColor::Orange, false, 1.f);
	}

	for (const FHitResult& H : Hits)
	{
		ApplySweepHit(H, Step);
	}
}

bool UNagaraCombatComponent::ApplySweepHit(const FHitResult& H, const FNagaraAttackStep& Step)
{
	AActor* A = H.GetActor();
	if (!A || A == GetOwner() || HitThisStep.Contains(A))
	{
		return false;
	}
	HitThisStep.Add(A);
	ApplyStepToActor(A, H.GetComponent(), Step, H.ImpactPoint);
	return true;
}

// ------------------------------------------------------------------ blade hit timing

void FNagaraBladeTraceTickFunction::ExecuteTick(float DeltaTime, ELevelTick TickType, ENamedThreads::Type CurrentThread, const FGraphEventRef& MyCompletionGraphEvent)
{
	if (IsValid(Target))
	{
		Target->TickBladeTrace();
		Target->TickSwingTrail();
	}
}

float UNagaraCombatComponent::FindSectionHitTime(const UAnimMontage* M, FName SectionName, float& OutStart, float& OutEnd)
{
	OutStart = 0.f;
	OutEnd = M ? M->GetPlayLength() : 0.f;
	if (!M)
	{
		return -1.f;
	}
	int32 Section = SectionName.IsNone() ? 0 : M->GetSectionIndex(SectionName);
	Section = M->IsValidSectionIndex(Section) ? Section : 0;
	if (M->IsValidSectionIndex(Section))
	{
		M->GetSectionStartAndEndTime(Section, OutStart, OutEnd);
	}
	// the authored hit frame: the earliest DoAttackTrace notify inside the section
	float HitTime = -1.f;
	for (const FAnimNotifyEvent& Ev : M->Notifies)
	{
		const float T = Ev.GetTriggerTime();
		if (Ev.Notify && Ev.Notify->IsA<UAnimNotify_DoAttackTrace>() && T >= OutStart && T < OutEnd && (HitTime < 0.f || T < HitTime))
		{
			HitTime = T;
		}
	}
	return HitTime;
}

void UNagaraCombatComponent::SetupSwingTrail(const UAnimMontage* M, float HitTime, float SectionStart, float SectionEnd)
{
	++SwingTrailStepSerial;
	SwingTrailMontage.Reset();
	if (M && NagaraCombat::ComputeHitWindow(HitTime, SwingTrailLead, SwingTrailTail, SectionStart, SectionEnd, SwingTrailStartT, SwingTrailEndT))
	{
		SwingTrailMontage = M;
	}
}

void UNagaraCombatComponent::StopSwingTrail(bool bRemoveNow)
{
	if (SwingTrail.IsSet())
	{
		UWeaponTrailLiteLibrary::StopWeaponTrail(SwingTrail, bRemoveNow);
		SwingTrail = FWeaponTrailLiteHandle();
	}
}

static ANagaraHitSparks* AcquireHitSparks(UWorld* World, TWeakObjectPtr<ANagaraHitSparks>& Cache, const FVector& Location);

void UNagaraCombatComponent::TickSwingTrail()
{
	UStaticMeshComponent* Blade = BladeComp.Get();
	const UAnimMontage* M = SwingTrailMontage.Get();
	UAnimInstance* Anim = (Blade && M && State == ENagaraCombatState::Attacking && CVarSwingTrail.GetValueOnGameThread() != 0) ? GetAnim() : nullptr;
	const bool bPlaying = Anim && Anim->Montage_IsPlaying(M);
	const float Pos = bPlaying ? Anim->Montage_GetPosition(M) : -1.f;
	const bool bInWindow = bPlaying && Pos >= SwingTrailStartT && Pos <= SwingTrailEndT;
	const FVector Grip = Blade ? Blade->GetComponentTransform().TransformPosition(BladeLocalGrip) : FVector::ZeroVector;

	if (SwingTrail.IsSet())
	{
		// a new step, the window passed, or the sword jumped (back to hand, a body swap): this trail is done
		const bool bJumped = FVector::Dist(Grip, SwingTrailPrevGrip) > BladeTeleportDistance;
		if (bJumped || !bInWindow || SwingTrailStartedSerial != SwingTrailStepSerial)
		{
			StopSwingTrail(bJumped);
		}
	}
	const int32 ArcMode = CVarSwingArcs.GetValueOnGameThread();
	if (bWorldOneEdge && ArcMode == 1 && bInWindow && ComboData && ComboData->Steps.IsValidIndex(CurrentStep))
	{
		const FVector Tip = Blade->GetComponentTransform().TransformPosition(BladeLocalTip);
		const bool bFresh = EdgeStep != SwingTrailStepSerial || FVector::Dist(Grip,SwingTrailPrevGrip) > BladeTeleportDistance;
		const FVector Travel = bFresh ? FVector::ZeroVector : Tip - EdgePrevTip;
		const auto* Settings = UNagaraGameUserSettings::Get();
		EdgeCarry = bFresh ? 0.f : EdgeCarry;
		if (!(Settings && Settings->bReduceMotion) && Travel.SizeSquared() > 1.)
		{
			const auto& Attack = ComboData->Steps[CurrentStep];
			const int32 Weight = NagaraCombat::SwingTrailTier(Attack.PoiseDamage,Attack.bGuardBreak,bFinisherActive,SwingTrailHeavyPoise,SwingTrailSpecialPoise);
			EdgeCarry += float(Travel.Size()) / (Weight ? 12.f : 21.f);
			const int32 Samples = FMath::Min(6,FMath::FloorToInt(EdgeCarry));
			EdgeCarry -= FMath::FloorToFloat(EdgeCarry);
			if (Samples > 0)
			{
				if (auto* Fx = AcquireHitSparks(GetWorld(), HitSparks, Grip))
				{
					for (int32 I=1; I<=Samples; ++I)
					{
						const float U = float(I)/Samples;
						const FVector H = FMath::Lerp(SwingTrailPrevGrip,Grip,U);
						const FVector T = NagaraCombat::BladePointAt(SwingTrailPrevGrip,EdgePrevTip,Grip,Tip,U,1.f);
						Fx->ShedEdge(H,T,Travel,Weight);
					}
				}
			}
		}
		EdgePrevTip = Tip;
		EdgeTravel = Travel;
		EdgeStep = SwingTrailStepSerial;
	}
	else { EdgeStep = -1; EdgeTravel = FVector::ZeroVector; }
	SwingTrailPrevGrip = Grip;
	if (SwingTrail.IsSet() || !bInWindow || SwingTrailStartedSerial == SwingTrailStepSerial || !ComboData || !ComboData->Steps.IsValidIndex(CurrentStep))
	{
		return;
	}
	SwingTrailStartedSerial = SwingTrailStepSerial; // one trail per swing, even if it cannot start

	const FNagaraAttackStep& Step = ComboData->Steps[CurrentStep];
	const int32 Tier = NagaraCombat::SwingTrailTier(Step.PoiseDamage, Step.bGuardBreak, bFinisherActive, SwingTrailHeavyPoise, SwingTrailSpecialPoise);
	FWeaponTrailLiteSettings S;
	S.StartSocketName = NAME_None;
	S.EndSocketName = NAME_None;
	S.bFitBladeAutomatically = false;
	S.StartLocalOffset = BladeLocalGrip;
	S.EndLocalOffset = BladeLocalTip;
	S.WidthMultiplier = SwingTrailWidth;
	S.Color = GetEmpoweredRemaining() > 0.f ? SwingTrailEmpoweredColor : NagaraSwordStyle::Trail(Blade,SwingTrailColors[Tier]);
	S.Opacity = SwingTrailOpacity[Tier];
	S.Lifetime = SwingTrailLifetime[Tier];
	S.FadeDuration = SwingTrailLifetime[Tier] * 0.7f;
	// slash arc: heavy / charged / special blows only, aligned to the hero's facing at the start of the swing window
	if (Tier >= 1 && (ArcMode == 2 || (!bWorldOneEdge && ArcMode != 0)))
	{
		const UNagaraGameUserSettings* ArcSettings = UNagaraGameUserSettings::Get();
		AActor* Owner = GetOwner();
		UNiagaraSystem* Arc = SwingArcSystems[Tier - 1].LoadSynchronous();
		if (Owner && Arc && !(ArcSettings && ArcSettings->bReduceMotion))
		{
			const FVector Fwd = Owner->GetActorForwardVector().GetSafeNormal2D();
			const FVector Loc = Owner->GetActorLocation() + Fwd * SwingArcForward + FVector(0.f, 0.f, SwingArcHeight - 90.f);
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Arc, Loc, FRotator(0.f, Fwd.Rotation().Yaw, 0.f), FVector(SwingArcScale[Tier - 1]), true, true);
			UE_LOG(LogTemp, Display, TEXT("NAGARA_ARC tier=%d at %s"), Tier, *Loc.ToString());
		}
	}
	SwingTrail = UWeaponTrailLiteLibrary::StartWeaponTrail(Blade, S);
	if (SwingTrail.IsSet())
	{
		++SwingTrailsStarted;
		UE_LOG(LogTemp, Display, TEXT("NAGARA_TRAIL start step=%s tier=%d pos=%.2f window=%.2f-%.2f"),
			bFinisherActive ? TEXT("Execution") : *Step.Name.ToString(), Tier, Pos, SwingTrailStartT, SwingTrailEndT);
	}
}

bool UNagaraCombatComponent::DebugStartStep(FName StepName)
{
	if (!ComboData)
	{
		return false;
	}
	const int32 Index = ComboData->Steps.IndexOfByPredicate([StepName](const FNagaraAttackStep& S) { return S.Name == StepName; });
	return Index != INDEX_NONE && StartStep(Index, true);
}

// ------------------------------------------------------------------ finishers

AActor* UNagaraCombatComponent::FindFinisherTarget() const
{
	const ACharacter* Char = GetCharacter();
	if (!Char || !ComboData || !ComboData->Steps.IsValidIndex(ComboData->FinisherStep) || State == ENagaraCombatState::Dead || !GetWorld())
	{
		return nullptr;
	}
	const FVector Origin = Char->GetActorLocation();
	const FVector Accel = Char->GetCharacterMovement()->GetCurrentAcceleration();
	const FVector Aim = Accel.SizeSquared2D() > 1.f ? Accel.GetSafeNormal2D() : Char->GetActorForwardVector().GetSafeNormal2D();

	TArray<FOverlapResult> Overlaps;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraFinisher), false, Char);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(FinisherRange), Params);

	AActor* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();
	for (const FOverlapResult& O : Overlaps)
	{
		AActor* A = O.GetActor();
		const INagaraCombatTarget* T = Cast<INagaraCombatTarget>(A);
		if (!A || A == Char || !T)
		{
			continue;
		}
		const FVector To = A->GetActorLocation() - Origin;
		const float Dist = float(To.Size2D());
		if (Dist < BestDist && NagaraCombat::CanStartFinisher(T->IsOpenToFinisher(), T->IsCombatAlive(), Dist,
			float(FVector::DotProduct(To.GetSafeNormal2D(), Aim)), FinisherRange, FinisherConeDegrees))
		{
			Best = A;
			BestDist = Dist;
		}
	}
	return Best;
}

bool UNagaraCombatComponent::TryStartFinisher()
{
	AActor* Target = FindFinisherTarget();
	INagaraCombatTarget* CT = Cast<INagaraCombatTarget>(Target);
	if (!CT || !StartStep(ComboData->FinisherStep, true))
	{
		return false;
	}
	bFinisherActive = true;
	FinisherTarget = Target;
	BladeWindowMontage.Reset(); // the blow lands on its target at the swing's hit frame, never on someone else
	CT->BeginFinisher(GetOwner(), FinisherHoldTime);

	// face the target and close to the finishing distance (StartStep aimed at the soft-lock target, which may be another enemy)
	const FVector To = Target->GetActorLocation() - GetOwner()->GetActorLocation();
	SetDesiredYawToward(Target, true);
	StepInDistance = FMath::Max(0.f, float(To.Size2D()) - FinisherStandDistance);
	StepInDir = To.GetSafeNormal2D();
	StepInElapsed = 0.f;

	const FNagaraAttackStep& Step = ComboData->Steps[ComboData->FinisherStep];
	if (UAnimInstance* Anim = GetAnim())
	{
		Anim->Montage_SetPlayRate(Step.Montage, Step.PlayRate * AttackSpeedScale * FinisherPlayRate);
	}
	if (StepHistory.Num() > 0)
	{
		StepHistory.Last() = TEXT("Execution");
	}
	SetFeedback(TEXT("FINISH"), FLinearColor(0.85f, 0.12f, 0.1f));
	OnStepStarted.Broadcast(TEXT("Execution"));
	return true;
}

void UNagaraCombatComponent::LandFinisherBlow()
{
	AActor* Target = FinisherTarget.Get();
	INagaraCombatTarget* CT = Cast<INagaraCombatTarget>(Target);
	if (!CT || !CT->IsCombatAlive() || HitThisStep.Contains(Target) || !ComboData || !ComboData->Steps.IsValidIndex(CurrentStep))
	{
		return;
	}
	HitThisStep.Add(Target);
	const FNagaraAttackStep& Step = ComboData->Steps[CurrentStep];
	AActor* Owner = GetOwner();

	FNagaraHit Hit;
	Hit.Damage = Step.Damage * DamageMultiplier * GetEmpowerScale() * GearDamageScale;
	Hit.PoiseDamage = Step.PoiseDamage * NagaraLoot::HeavyPoiseScale(WornPowers) * TraitHeavyPoise;
	Hit.Knockback = Step.Knockback;
	Hit.bFinisher = true;
	Hit.Instigator = Owner;
	Hit.Origin = Owner->GetActorLocation();
	Hit.ImpactPoint = Target->GetActorLocation() + (Owner->GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D() * 30.f + FVector(0.f, 0.f, 25.f);
	CT->ReceiveCombatHit(Hit);
	NagaraAudio::Play(this, ENagaraSound::Finisher, Target->GetActorLocation());

	HitStop(Target, FinisherHitStop);
	const NagaraLoot::FNagaraOathPay Oath = NagaraLoot::ExecutionPay(WornPowers, MaxAstraEnergy, MaxHP);
	if (Oath.Astra > 0.f) { AddAstraEnergy(Oath.Astra); }
	if (Oath.Heal > 0.f) { Heal(Oath.Heal); }
	AddAstraEnergy(AstraEnergyPerPerfectBlock);
	PlayMeleeHitFX(Hit.ImpactPoint, false);
	if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(Owner))
	{
		const float Cam = FMath::Max(AstraCameraShakeScale, 0.f);
		Hero->AddCameraPunch(-9.f * Cam, 0.05f, 0.5f, -80.f * Cam, 3.5f * Cam, 0.3f, 24.f);
		if (bFinisherImpactFrame)
		{
			Hero->PlayImpactFrame(FinisherImpactFrameTime);
		}
	}
	if (CVarCombatDebug.GetValueOnGameThread() > 0)
	{
		UE_LOG(LogNagaraCombat, Log, TEXT("Finisher -> %s (alive after: %d)"), *Target->GetName(), CT->IsCombatAlive() ? 1 : 0);
	}
}

void UNagaraCombatComponent::SetupBladeWindow(const FNagaraAttackStep& Step, const UAnimMontage* Montage, FName Section)
{
	BladeWindowMontage.Reset();
	bHasBladeSample = false;
	BladeStats = FNagaraBladeStats();
	BladeStats.Step = Step.Name;
	if (!Montage)
	{
		SetupSwingTrail(nullptr, -1.f, 0.f, 0.f);
		return;
	}
	float SectionStart = 0.f;
	float SectionEnd = 0.f;
	const float HitTime = FindSectionHitTime(Montage, Section, SectionStart, SectionEnd);
	// the blade trail's own window (slams and finishers draw one too, and it does not need hit tracing)
	SetupSwingTrail(Montage, HitTime, SectionStart, SectionEnd);
	if (!bBladeHitTrace || !BladeComp.IsValid() || Step.AreaRadius > 0.f)
	{
		return;
	}
	const float Lead = Step.HitWindowLead >= 0.f ? Step.HitWindowLead : BladeWindowLead;
	const float Trail = Step.HitWindowTrail >= 0.f ? Step.HitWindowTrail : BladeWindowTrail;
	float WindowStart = 0.f;
	float WindowEnd = 0.f;
	if (!NagaraCombat::ComputeHitWindow(HitTime, Lead, Trail, SectionStart, SectionEnd, WindowStart, WindowEnd))
	{
		return; // no hit frame: the notify's old sweep stays in charge
	}
	BladeWindowStartT = WindowStart;
	BladeWindowEndT = WindowEnd;
	BladeWindowMontage = Montage;
	BladeStats.bBladeWindow = true;
	BladeStats.HitNotifyTime = HitTime;
	BladeStats.WindowStart = WindowStart;
	BladeStats.WindowEnd = WindowEnd;
}

bool UNagaraCombatComponent::GetBladeSegment(FVector& OutGrip, FVector& OutTip) const
{
	const UStaticMeshComponent* Blade = BladeComp.Get();
	if (!Blade)
	{
		return false;
	}
	const FTransform& X = Blade->GetComponentTransform();
	OutGrip = X.TransformPosition(BladeLocalGrip);
	const FVector RawTip = X.TransformPosition(BladeLocalTip);
	const FVector Dir = (RawTip - OutGrip).GetSafeNormal();
	OutTip = RawTip + Dir * BladeReachBonus;
	return !Dir.IsNearlyZero();
}

void UNagaraCombatComponent::TickBladeTrace()
{
	const UAnimMontage* Montage = BladeWindowMontage.Get();
	const bool bLive = Montage && State == ENagaraCombatState::Attacking && !bChargeActive && ComboData && ComboData->Steps.IsValidIndex(CurrentStep);
	UAnimInstance* Anim = bLive ? GetAnim() : nullptr;
	if (!Anim || !Anim->Montage_IsPlaying(Montage))
	{
		bHasBladeSample = false;
		return;
	}
	const float Pos = Anim->Montage_GetPosition(Montage);
	FVector Grip;
	FVector Tip;
	if ((!bHasBladeSample && Pos > BladeWindowEndT) || !GetBladeSegment(Grip, Tip))
	{
		bHasBladeSample = false;
		return;
	}
	// Keep a pose before the window so a long frame can cross either edge, or both.
	// Never connect a teleport, a hand swap or a backwards montage jump.
	float From = 0.f, To = 0.f;
	const bool bSweep = bHasBladeSample
		&& NagaraCombat::ClipBladeInterval(PrevBladeTime, Pos, BladeWindowStartT, BladeWindowEndT, From, To)
		&& FVector::Dist(PrevBladeGrip, Grip) <= BladeTeleportDistance;
	const FVector LastGrip = PrevBladeGrip;
	const FVector LastTip = PrevBladeTip;
	const float LastTime = PrevBladeTime;
	PrevBladeGrip = Grip;
	PrevBladeTip = Tip;
	PrevBladeTime = Pos;
	bHasBladeSample = Pos < BladeWindowEndT;
	if (!bSweep)
	{
		return;
	}

	const FNagaraAttackStep& Step = ComboData->Steps[CurrentStep];
	const FVector StartGrip = FMath::Lerp(LastGrip, Grip, From);
	const FVector EndGrip = FMath::Lerp(LastGrip, Grip, To);
	const FVector StartTip = From == 0.f ? LastTip : NagaraCombat::BladePointAt(LastGrip, LastTip, Grip, Tip, From, 1.f);
	const FVector EndTip = To == 1.f ? Tip : NagaraCombat::BladePointAt(LastGrip, LastTip, Grip, Tip, To, 1.f);
	const float EndTime = FMath::Min(Pos, BladeWindowEndT);
	++BladeStats.Samples;
	BladeStats.BladeLength = float(FVector::Dist(EndGrip, EndTip));
	static const bool bBladeLog = FParse::Param(FCommandLine::Get(), TEXT("NagaraBladeLog"));
	if (bBladeLog || CVarCombatDebug.GetValueOnGameThread() > 1)
	{
		// where the blade is on each sample, in the hero's frame (forward, right, up from the actor), for fitting swings to a body
		const FTransform& A = GetOwner()->GetActorTransform();
		const FVector TL = A.InverseTransformPosition(EndTip), GL = A.InverseTransformPosition(EndGrip);
		UE_LOG(LogTemp, Display, TEXT("NAGARA_BLADE step=%s pos=%.2f tip=(%.0f, %.0f, %.0f) grip=(%.0f, %.0f, %.0f)"), *Step.Name.ToString(), EndTime,
			TL.X, TL.Y, TL.Z, GL.X, GL.Y, GL.Z);
	}
	BladeStats.MaxTipReach = FMath::Max(BladeStats.MaxTipReach, float(FVector::Dist2D(EndTip, GetOwner()->GetActorLocation())));
	SweepBlade(StartGrip, StartTip, EndGrip, EndTip, Step, FMath::Max(LastTime, BladeWindowStartT), EndTime);
}

void UNagaraCombatComponent::SweepBlade(const FVector& G0, const FVector& T0, const FVector& G1, const FVector& T1, const FNagaraAttackStep& Step, float StartTime, float EndTime)
{
	const float Move = float(FMath::Max(FVector::Dist(G0, G1), FVector::Dist(T0, T1)));
	const int32 Pieces = NagaraCombat::BladeSubsteps(Move, BladeMaxSubstep, 12);
	const int32 Points = FMath::Clamp(BladeTracePoints, 2, 12);

	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraBladeTrace), false, GetOwner());
	const FCollisionShape Shape = FCollisionShape::MakeSphere(BladeTraceRadius);
	const bool bDebug = CVarCombatDebug.GetValueOnGameThread() > 0;

	TArray<FHitResult> Hits;
	// Evaluate each intermediate pose once, then share it across all trace points.
	FVector LastGrip = G0, LastTip = T0;
	for (int32 S = 1; S <= Pieces; ++S)
	{
		const float Alpha = float(S) / float(Pieces);
		const FVector Grip = FMath::Lerp(G0, G1, Alpha);
		const FVector Tip = S == Pieces ? T1 : NagaraCombat::BladePointAt(G0, T0, G1, T1, Alpha, 1.f);
		for (int32 P = 0; P < Points; ++P)
		{
			const float Along = float(P) / float(Points - 1);
			const FVector From = FMath::Lerp(LastGrip, LastTip, Along);
			const FVector To = FMath::Lerp(Grip, Tip, Along);
			Hits.Reset();
			GetWorld()->SweepMultiByObjectType(Hits, From, To, FQuat::Identity, Objects, Shape, Params);
			++BladeStats.Sweeps;
			if (bDebug)
			{
				DrawDebugLine(GetWorld(), From, To, FColor::Orange, false, 1.f, 0, 1.5f);
			}
			for (const FHitResult& H : Hits)
			{
				if (ApplySweepHit(H, Step) && BladeStats.FirstContactTime < 0.f && Cast<INagaraCombatTarget>(H.GetActor()))
				{
					BladeStats.FirstContactTime = FMath::Lerp(StartTime, EndTime, (float(S - 1) + H.Time) / float(Pieces));
				}
			}
		}
		LastGrip = Grip;
		LastTip = Tip;
	}
}

void UNagaraCombatComponent::ApplyStepToActor(AActor* Target, UPrimitiveComponent* HitComponent, const FNagaraAttackStep& Step, const FVector& ImpactPoint)
{
	AActor* Owner = GetOwner();
	const FVector Dir = (Target->GetActorLocation() - Owner->GetActorLocation()).GetSafeNormal2D();
	bool bLanded = false;
	bool bBlocked = false; // the target guarded: it gets the emerald ring, not the gold burst

	if (INagaraCombatTarget* CT = Cast<INagaraCombatTarget>(Target))
	{
		if (CT->IsCombatAlive())
		{
			FNagaraHit Hit;
			Hit.Damage = Step.Damage * DamageMultiplier * GetEmpowerScale() * GearDamageScale;
			Hit.PoiseDamage = Step.PoiseDamage;
			const bool bLight = Step.Name == TEXT("Light1") || Step.Name == TEXT("Light2") || Step.Name == TEXT("Light3");
			const bool bHeavy = Step.Name == TEXT("Heavy") || Step.Name == TEXT("Cleave") || Step.Name == TEXT("Earthshaker") || Step.Name == TEXT("ChargedHeavy");
			if (bLight) { Hit.Damage *= NagaraLoot::LightDamageScale(WornPowers); }
			if (bHeavy) { Hit.PoiseDamage *= NagaraLoot::HeavyPoiseScale(WornPowers) * TraitHeavyPoise; }

			if (const int32 VultureRank = GetBoonRank(TEXT("VultureEdge")); VultureRank > 0)
			{
				const ANagaraEnemy* Enemy = Cast<ANagaraEnemy>(Target);
				const bool bStaggered = Enemy && Enemy->IsStaggered();
				const bool bFlanked = FVector::DotProduct(Target->GetActorForwardVector().GetSafeNormal2D(), Dir) > 0.35f;
				if (bStaggered || bFlanked)
				{
					Hit.Damage *= (1.f + NagaraBoonRules::GetValue(TEXT("VultureEdge"), VultureRank));
				}
			}
			if (const int32 SplinterRank = GetBoonRank(TEXT("SplinteringBlow")); SplinterRank > 0)
			{
				if (Step.bGuardBreak || Step.Name == TEXT("Heavy") || Step.Name == TEXT("Cleave") || Step.Name == TEXT("Earthshaker") || Step.Name == TEXT("ChargedHeavy"))
				{
					Hit.PoiseDamage *= (1.f + NagaraBoonRules::GetValue(TEXT("SplinteringBlow"), SplinterRank));
				}
			}

			Hit.Knockback = Step.Knockback;
			Hit.Launch = Step.Launch;
			Hit.bGuardBreak = Step.bGuardBreak;
			Hit.Instigator = Owner;
			Hit.Origin = Owner->GetActorLocation();
			Hit.ImpactPoint = ImpactPoint;
			const ENagaraHitResult R = CT->ReceiveCombatHit(Hit);
			bLanded = (R == ENagaraHitResult::Hit || R == ENagaraHitResult::GuardBroken);
			bBlocked = (R == ENagaraHitResult::Blocked);
			NagaraAudio::HeroHit(this, R, Target->GetActorLocation());
			if (R == ENagaraHitResult::Blocked)
			{
				SetFeedback(TEXT("ENEMY GUARDING - hold F for a charged heavy"), FLinearColor(0.8f, 0.8f, 0.8f));
			}
			else if (R == ENagaraHitResult::GuardBroken)
			{
				SetFeedback(TEXT("GUARD BREAK!"), FLinearColor(1.f, 0.6f, 0.1f));
				if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(Owner)) { Hero->PlayImpactFrame(ParryImpactFrame); }
			}
			if (bLanded && (Step.Name == TEXT("ChargedHeavy") || Step.Name == TEXT("Earthshaker")))
			{
				if (const int32 ShatterRank = GetBoonRank(TEXT("ShatterWave")); ShatterRank > 0)
				{
					ApplyBoonRadialStrike(320.f, NagaraBoonRules::GetValue(TEXT("ShatterWave"), ShatterRank), 18.f, true, Target);
				}
			}
			if (CVarCombatDebug.GetValueOnGameThread() > 0)
			{
				UE_LOG(LogNagaraCombat, Log, TEXT("%s -> %s: %s"), *Step.Name.ToString(), *Target->GetName(), *UEnum::GetValueAsString(R));
			}
		}
	}
	else if (ICombatDamageable* D = Cast<ICombatDamageable>(Target))
	{
		D->ApplyDamage(Step.Damage * DamageMultiplier * GetEmpowerScale(), Owner, ImpactPoint, Dir * Step.Knockback + FVector::UpVector * Step.Launch);
		bLanded = true;
	}

	if (Step.ImpactImpulse > 0.f && Target->Implements<UNagaraImpactReceiver>())
	{
		INagaraImpactReceiver::Execute_ReceiveImpact(Target, Dir * Step.ImpactImpulse, ImpactPoint, Owner);
	}

	if (HitComponent && HitComponent->IsSimulatingPhysics() && !Cast<INagaraCombatTarget>(Target))
	{
		HitComponent->AddImpulse(Dir * (Step.Knockback + 200.f) + FVector::UpVector * 150.f, NAME_None, true);
		bLanded = true;
	}

	if (bLanded)
	{
		// per-weight feel: hit-stop, camera shake and (charged only) the impact frame
		const bool bChargedBlow = Step.Name == TEXT("ChargedHeavy") || Step.Name == TEXT("Earthshaker") || Step.Name == TEXT("Skyfall");
		const bool bHeavyBlow = bChargedBlow || Step.Name == TEXT("Heavy") || Step.Name == TEXT("Cleave") || Step.Name == TEXT("RisingSlash");
		const FNagaraHitFeel& Feel = bChargedBlow ? ChargedFeel : (bHeavyBlow ? HeavyFeel : LightFeel);
		HitStop(Target, Feel.HitStop);
		if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(Owner))
		{
			Hero->AddCameraPunch(Feel.FOVKick, 0.03f, 0.16f, Feel.ArmPush, Feel.ShakeAmplitude, Feel.ShakeDuration, 26.f);
			if (Feel.ImpactFrame > 0.f) { Hero->PlayImpactFrame(Feel.ImpactFrame); }
		}
		AddAstraEnergy(AstraEnergyPerHit); // Astra energy is charged through attacks (bible §16)
	}
	if (bLanded || bBlocked)
	{
		PlayMeleeHitFX(ImpactPoint.IsNearlyZero() ? Target->GetActorLocation() : ImpactPoint, bBlocked);
	}
	// enemies bleed, heavier blows more (light 10 damage = 1, heavy 18 = 1.8, charged 28 = 2.5)
	if (bLanded && !bBlocked && Cast<ANagaraEnemy>(Target))
	{
		PlayBloodFX(ImpactPoint.IsNearlyZero() ? Target->GetActorLocation() + FVector(0.f, 0.f, 40.f) : ImpactPoint, Dir,
			FMath::Clamp(Step.Damage / 10.f, 0.8f, 2.5f));
	}
}

static ANagaraHitSparks* AcquireHitSparks(UWorld* World, TWeakObjectPtr<ANagaraHitSparks>& Cache, const FVector& Location)
{
	if (!World)
	{
		return nullptr;
	}
	// one persistent effect actor per combat component, made on the first blow it has to show
	ANagaraHitSparks* FX = Cache.Get();
	if (!FX)
	{
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		FX = World->SpawnActor<ANagaraHitSparks>(ANagaraHitSparks::StaticClass(), FTransform(Location), P);
		if (!FX)
		{
			return nullptr;
		}
		FX->StartAstra(nullptr, FNagaraAstraSpec(), FVector::ForwardVector);
		Cache = FX;
	}
	return FX;
}

void UNagaraCombatComponent::PlayMeleeHitFX(const FVector& Location, bool bBlocked)
{
	if (!bMeleeHitSparks)
	{
		return;
	}
	if (ANagaraHitSparks* FX = AcquireHitSparks(GetWorld(), HitSparks, Location))
	{
		FX->PlayHit(Location, FVector::UpVector, bBlocked);
		const auto* Settings = UNagaraGameUserSettings::Get();
		if (bWorldOneEdge && !bBlocked && !(Settings && Settings->bReduceMotion) && ComboData && ComboData->Steps.IsValidIndex(CurrentStep))
		{
			const auto& Attack = ComboData->Steps[CurrentStep];
			const FVector Heading = EdgeTravel.GetSafeNormal(UE_SMALL_NUMBER, GetOwner()->GetActorForwardVector());
			FX->ContactFan(Location, Heading, Attack.PoiseDamage >= SwingTrailHeavyPoise || Attack.bGuardBreak);
		}
	}
}

void UNagaraCombatComponent::PlayBloodFX(const FVector& Location, const FVector& Dir, float Strength)
{
	UWorld* World = GetWorld();
	const UNagaraGameUserSettings* Settings = UNagaraGameUserSettings::Get();
	if (!bBloodOnHit || CVarBlood.GetValueOnGameThread() == 0 || (Settings && !Settings->bBlood) || !World)
	{
		return;   // off in Settings > Blood, by nagara.Blood 0, or on this component
	}
	// one persistent effect actor per combat component, made on the first blow that draws blood
	ANagaraBloodBurst* FX = BloodBurst.Get();
	if (!FX)
	{
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		FX = World->SpawnActor<ANagaraBloodBurst>(ANagaraBloodBurst::StaticClass(), FTransform(Location), P);
		if (!FX)
		{
			return;
		}
		FX->StartAstra(nullptr, FNagaraAstraSpec(), FVector::ForwardVector);
		BloodBurst = FX;
	}
	FX->PlayBlood(Location, Dir, Strength);
}

// ------------------------------------------------------------------ defence

void UNagaraCombatComponent::BlockStart()
{
	bBlockHeld = true;
	LastHurtTime = -100.0;
	if (State == ENagaraCombatState::Attacking)
	{
		// raising the guard cancels the swing, so block is always available when it matters
		StopAttackAnims();
		CurrentStep = INDEX_NONE;
		LastAttackInputTime = 0.0;
		EnterBlock();
	}
	else if (State == ENagaraCombatState::Idle)
	{
		EnterBlock();
	}
}

void UNagaraCombatComponent::BlockEnd()
{
	bBlockHeld = false;
	if (State == ENagaraCombatState::Blocking)
	{
		SetState(ENagaraCombatState::Idle);
	}
}

void UNagaraCombatComponent::EnterBlock()
{
	SetState(ENagaraCombatState::Blocking);
	BlockStartTime = Now(); // the guard rises now, so the perfect-block window starts now

	// snap the guard onto the nearest threat so a late block still covers it
	if (AActor* Threat = FindTarget(FVector::ForwardVector, BlockTrackRadius, 360.f))
	{
		SetDesiredYawToward(Threat, true);
	}
	if (BlockRaiseAnim)
	{
		PlayReact(BlockRaiseAnim, 1.15f);
	}
	if (const int32 BastionRank = GetBoonRank(TEXT("BastionEcho")); BastionRank > 0)
	{
		ApplyBoonRadialStrike(230.f, 0.f, NagaraBoonRules::GetValue(TEXT("BastionEcho"), BastionRank), false);
	}
}

float UNagaraCombatComponent::GetSecondsSinceBreathRefusal() const
{
	return float(Now() - LastBreathRefusalTime);
}

void UNagaraCombatComponent::DrainSprintBreath(float Dt)
{
	NagaraBreath::DrainSprint(BreathState, BreathTuning, Dt);
}

void UNagaraCombatComponent::SetBreathForTest(float Value)
{
	BreathState = FNagaraBreathState();
	BreathState.Value = FMath::Clamp(Value, 0.f, BreathTuning.Max);
}

void UNagaraCombatComponent::Dodge()
{
	if (bAstraCine) // skip the cut-scene: the cast goes on at full speed behind the normal camera
	{
		CutAstraCine();
		return;
	}
	const bool bCanDodge = State == ENagaraCombatState::Idle || State == ENagaraCombatState::Attacking || State == ENagaraCombatState::Blocking;
	if (!bCanDodge || Now() < LastDodgeEndTime + DodgeCooldown)
	{
		LastDodgeInputTime = Now(); // remembered: comes out as soon as it can (DodgeBufferTime)
		LastAttackInputTime = 0.0;
		return;
	}
	if (!NagaraBreath::CanDodge(BreathState, BreathTuning))
	{
		// out of Breath: no dodge; the HUD flashes its bar on this
		++BreathRefusals;
		NagaraAudio::Play(this, ENagaraSound::OutOfBreath, GetOwner()->GetActorLocation());
		LastBreathRefusalTime = Now();
		return;
	}
	const bool bFromBlock = (State == ENagaraCombatState::Blocking) || bBlockHeld;
	LastHurtTime = -100.0;
	ACharacter* Char = GetCharacter();
	if (!Char)
	{
		return;
	}
	LastDodgeInputTime = 0.0;
	NagaraBreath::TrySpendDodge(BreathState, BreathTuning);
	NagaraAudio::Play(this, ENagaraSound::Dodge, GetOwner()->GetActorLocation());

	const FVector Accel = Char->GetCharacterMovement()->GetCurrentAcceleration();
	const bool bHasInput = Accel.SizeSquared2D() > 1.f;
	DodgeDir = bHasInput ? Accel.GetSafeNormal2D() : -Char->GetActorForwardVector().GetSafeNormal2D(); // no input = backstep

	StopAttackAnims();
	CurrentStep = INDEX_NONE;
	SetState(ENagaraCombatState::Dodging);
	DodgeStartTime = Now();

	UAnimSequenceBase* ChosenDodge = nullptr;
	if (!bHasInput)
	{
		ChosenDodge = DodgeBackAnim ? DodgeBackAnim.Get() : DodgeAnim.Get();
	}
	else if (bFromBlock || IsHardLocked())
	{
		// guarded or hard-locked: keep facing the enemy and pick the clip relative to it (free movement turns into the dodge instead)
		AActor* Threat = HardLockTarget.IsValid() ? HardLockTarget.Get() : FindTarget(FVector::ForwardVector, BlockTrackRadius, 360.f);
		if (Threat)
		{
			SetDesiredYawToward(Threat, true);
			Char->SetActorRotation(FRotator(0.f, DesiredYaw, 0.f));
		}
		const FVector Fwd = Char->GetActorForwardVector().GetSafeNormal2D();
		const FVector Right = Char->GetActorRightVector().GetSafeNormal2D();
		const float FwdDot = FVector::DotProduct(Fwd, DodgeDir);
		const float RightDot = FVector::DotProduct(Right, DodgeDir);
		if (FMath::Abs(RightDot) >= FMath::Abs(FwdDot))
		{
			ChosenDodge = (RightDot >= 0.f) ? DodgeRightAnim.Get() : DodgeLeftAnim.Get();
		}
		else
		{
			ChosenDodge = (FwdDot >= 0.f) ? DodgeAnim.Get() : DodgeBackAnim.Get();
		}
		if (!ChosenDodge)
		{
			ChosenDodge = DodgeAnim.Get();
		}
	}
	else
	{
		Char->SetActorRotation(FRotator(0.f, DodgeDir.Rotation().Yaw, 0.f));
		ChosenDodge = DodgeAnim.Get();
	}
	PlayReact(ChosenDodge, DodgeAnimRate);
}

ENagaraHitResult UNagaraCombatComponent::ReceiveHit(const FNagaraHit& Hit)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return ENagaraHitResult::Ignored;
	}
	FNagaraDefenseState D;
	D.bDead = State == ENagaraCombatState::Dead;
	D.bBlocking = State == ENagaraCombatState::Blocking;
	D.BlockHeldTime = float(Now() - BlockStartTime);
	D.bDodging = State == ENagaraCombatState::Dodging;
	D.DodgeElapsed = float(Now() - DodgeStartTime);
	const FVector ToAttacker = (Hit.Origin - Owner->GetActorLocation()).GetSafeNormal2D();
	D.FacingDot = ToAttacker.IsNearlyZero() ? 1.f : FVector::DotProduct(Owner->GetActorForwardVector().GetSafeNormal2D(), ToAttacker);

	// a finisher cannot be interrupted: the hero is untouchable until its swing ends (souls-like riposte i-frames)
	if (IsFinishing() || bAstraCine)
	{
		LastHitResult = ENagaraHitResult::Dodged;
		OnHitReceived.Broadcast(LastHitResult);
		return LastHitResult;
	}

	// Grace i-frames after an unblocked hit so packs cannot frame-trap in 1 frame
	if (!D.bDead && !D.bBlocking && !D.bDodging && !IsBarrierActive()
		&& Defense.PostHitIFrameDuration > 0.f && (Now() - LastHurtTime) < Defense.PostHitIFrameDuration)
	{
		LastHitResult = ENagaraHitResult::Dodged;
		OnHitReceived.Broadcast(LastHitResult);
		return LastHitResult;
	}

	if (Hit.Instigator)
	{
		if (const ANagaraEnemy* EnemyInst = Cast<ANagaraEnemy>(Hit.Instigator))
		{
			DeathTelemetry.KillerName = EnemyInst->GetDisplayName();
		}
		else
		{
			DeathTelemetry.KillerName = FText::FromString(Hit.Instigator->GetName());
		}
		DeathTelemetry.AttackLabel = Hit.bGuardBreak ? NSLOCTEXT("NagaraDeath", "ChargedAtk", "Guard-Break Strike") : NSLOCTEXT("NagaraDeath", "SlashAtk", "Blade Strike");
		DeathTelemetry.bWasTrap = false;
	}

	// Divine Bastion: the dome soaks the hit before block / dodge rules (only a sliver leaks through)
	if (!D.bDead && IsBarrierActive() && !(D.bDodging && NagaraCombat::IsDodgeInvulnerable(D.DodgeElapsed, Defense)))
	{
		const float Passed = NagaraAstra::AbsorbBarrierDamage(BarrierHP, Hit.Damage * DamageTakenMultiplier, BarrierLeak);
		LastHitResult = ENagaraHitResult::Blocked;
		SetFeedback(TEXT("DIVINE BASTION HOLDS"), FLinearColor(0.2f, 1.f, 0.55f));
		ApplyDamageAmount(Passed);
		if (ANagaraAstraEffect* Barrier = ActiveBarrier.Get())
		{
			Barrier->OnBarrierAbsorb(Hit.Origin);
			if (const FNagaraAstraSpec* Spec = FindAstraSpec(ENagaraAstraType::DivineBastion))
			{
				PlayAstraFeel(Spec->HitFeel, Hit.ImpactPoint, 1.f, Hit.Instigator);
			}
			if (BarrierHP <= 0.f)
			{
				Barrier->BreakBarrier();
			}
		}
		OnHitReceived.Broadcast(LastHitResult);
		return LastHitResult;
	}

	const FNagaraHitOutcome Out = NagaraCombat::ResolveIncomingHit(D, Hit.Damage * DamageTakenMultiplier, Hit.bGuardBreak, Defense, Hit.bUnblockable, Hit.bPerfectBlockable);
	LastHitResult = Out.Result;
	DeathTelemetry.FatalHitResult = Out.Result;
	DeathTelemetry.bWasGuardBreak = (Out.Result == ENagaraHitResult::GuardBroken || Hit.bGuardBreak);
	DeathTelemetry.bWasSideHit = (Out.Result == ENagaraHitResult::Hit && D.bBlocking);

	const FVector Away = -ToAttacker;
	ACharacter* Char = GetCharacter();
	const FVector ClashLoc = Hit.ImpactPoint.IsNearlyZero()
		? (Owner->GetActorLocation() + Owner->GetActorForwardVector() * 60.f + FVector(0.f, 0.f, 95.f))
		: Hit.ImpactPoint;

	switch (Out.Result)
	{
	case ENagaraHitResult::Dodged:
		SetFeedback(TEXT("DODGED"), FLinearColor(0.6f, 0.9f, 1.f));
		if (const int32 MirageRank = GetBoonRank(TEXT("MirageSlash")); MirageRank > 0 && LastDodgeCounterTime < DodgeStartTime)
		{
			LastDodgeCounterTime = DodgeStartTime;
			ApplyBoonRadialStrike(260.f, NagaraBoonRules::GetValue(TEXT("MirageSlash"), MirageRank), 14.f, false);
		}
		break;

	case ENagaraHitResult::PerfectBlocked:
		SetFeedback(TEXT("PERFECT BLOCK!  LMB = FINISH"), FLinearColor(1.f, 0.85f, 0.3f));
		LastPerfectBlockTime = Now();
		AddAstraEnergy(AstraEnergyPerPerfectBlock);
		if (BlockDeflectAnim)
		{
			PlayReact(BlockDeflectAnim, 1.15f);
		}
		if (bMeleeHitSparks)
		{
			if (ANagaraHitSparks* FX = AcquireHitSparks(GetWorld(), HitSparks, ClashLoc))
			{
				FX->PlayDeflect(ClashLoc, ToAttacker.IsNearlyZero() ? Owner->GetActorForwardVector() : ToAttacker);
			}
		}
		HitStop(Hit.Instigator);
		if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(Char))
		{
			Hero->AddCameraPunch(-2.f, 0.03f, 0.14f, -15.f, 2.2f, 0.12f, 28.f);
			Hero->PlayImpactFrame(ParryImpactFrame);
		}
		SpawnFX(PerfectBlockFXClass, Owner->GetActorLocation() + Owner->GetActorForwardVector() * 60.f, 120.f);
		if (INagaraCombatTarget* Attacker = Cast<INagaraCombatTarget>(Hit.Instigator))
		{
			Attacker->ForceStagger(PerfectBlockStaggerTime, Owner);
			Attacker->OpenToFinisher(PerfectBlockStaggerTime); // a perfect block earns the finisher (a riposte, souls-like)
		}
		if (const int32 RiposteRank = GetBoonRank(TEXT("LightningRiposte")); RiposteRank > 0)
		{
			AddAstraEnergy(10.f * float(RiposteRank));
			ApplyBoonRadialStrike(280.f, NagaraBoonRules::GetValue(TEXT("LightningRiposte"), RiposteRank), 20.f, false);
		}
		break;

	case ENagaraHitResult::Blocked:
	{
		SetFeedback(TEXT("BLOCKED"), FLinearColor(0.9f, 0.9f, 0.9f));
		if (BlockHitAnim)
		{
			PlayReact(BlockHitAnim, 1.0f);
		}
		PlayMeleeHitFX(ClashLoc, true);
		const float BlockMitigate = NagaraBoonRules::GetValue(TEXT("UnyieldingStance"), GetBoonRank(TEXT("UnyieldingStance")), 0.f);
		ApplyDamageAmount(Out.Damage * (1.f - FMath::Clamp(BlockMitigate, 0.f, 0.85f)));
		AddAstraEnergy(AstraEnergyPerBlock); // ...and through successful blocks
		if (BlockMitigate > 0.f)
		{
			if (INagaraCombatTarget* Attacker = Cast<INagaraCombatTarget>(Hit.Instigator))
			{
				FNagaraHit Reflect;
				Reflect.PoiseDamage = 12.f * float(GetBoonRank(TEXT("UnyieldingStance")));
				Reflect.Instigator = Owner;
				Reflect.Origin = Owner->GetActorLocation();
				Reflect.ImpactPoint = Hit.Origin;
				Attacker->ReceiveCombatHit(Reflect);
			}
		}
		if (Char && State != ENagaraCombatState::Dead)
		{
			Char->LaunchCharacter(Away * Hit.Knockback * 0.4f, true, false);
		}
		break;
	}

	case ENagaraHitResult::GuardBroken:
	case ENagaraHitResult::Hit:
		LastHurtTime = Now();
		if (Out.Result == ENagaraHitResult::GuardBroken)
		{
			SetFeedback(TEXT("GUARD BROKEN - dodge charged attacks"), FLinearColor(1.f, 0.25f, 0.2f));
		}
		else if (D.bBlocking && !Hit.bUnblockable)
		{
			SetFeedback(TEXT("HIT FROM THE SIDE - face the enemy"), FLinearColor(1.f, 0.4f, 0.3f));
		}
		ApplyDamageAmount(Out.Damage);
		if (State != ENagaraCombatState::Dead)
		{
			const bool bHeavy = Out.bStaggerDefender;
			Stagger(bHeavy ? GuardBreakStunTime : HitStunTime, bHeavy);
			if (Out.Result == ENagaraHitResult::GuardBroken && BlockGuardBreakAnim)
			{
				PlayReact(BlockGuardBreakAnim, 1.0f);
			}
			if (Char)
			{
				Char->LaunchCharacter(Away * Hit.Knockback + FVector::UpVector * Hit.Launch, true, Hit.Launch > 0.f);
			}
		}
		break;

	default:
		break;
	}

	OnHitReceived.Broadcast(Out.Result);
	if (CVarCombatDebug.GetValueOnGameThread() > 0)
	{
		UE_LOG(LogNagaraCombat, Log, TEXT("Player hit by %s: %s, %.1f damage, HP %.0f"), *GetNameSafe(Hit.Instigator),
			*UEnum::GetValueAsString(Out.Result), Out.Damage, HP);
	}
	return Out.Result;
}

void UNagaraCombatComponent::ForceStagger(float Duration, AActor* Source)
{
	if (State != ENagaraCombatState::Dead)
	{
		Stagger(Duration, true);
	}
}

void UNagaraCombatComponent::ApplyDamageAmount(float Amount)
{
	if (Amount <= 0.f || State == ENagaraCombatState::Dead)
	{
		return;
	}
	HP = FMath::Max(0.f, HP - Amount);
	OnHealthChanged.Broadcast(HP, MaxHP);
	if (HP <= 0.f)
	{
		Die();
	}
}

void UNagaraCombatComponent::Stagger(float Duration, bool bHeavy)
{
	SetState(ENagaraCombatState::Staggered);
	StopAttackAnims();
	CurrentStep = INDEX_NONE;
	bAstraBurstPending = false;
	bAstraImpactPending = false; // a staggered cast fizzles (energy and cooldown stay spent)
	EndAstraMotion();
	StateEndTime = Now() + Duration;

	UAnimSequenceBase* Anim = bHeavy ? HeavyHitReact.Get() : nullptr;
	if (!Anim && LightHitReacts.Num() > 0)
	{
		Anim = LightHitReacts[FMath::RandRange(0, LightHitReacts.Num() - 1)];
	}
	PlayReact(Anim);
}

void UNagaraCombatComponent::Die()
{
	EndAstraMotion(); // before the movement is disabled below
	SetState(ENagaraCombatState::Dead);
	StopAttackAnims();
	CurrentStep = INDEX_NONE;
	bAstraBurstPending = false;
	bAstraImpactPending = false;
	StateEndTime = Now() + RespawnDelay;

	if (ACharacter* Char = GetCharacter())
	{
		Char->GetCharacterMovement()->StopMovementImmediately();
		Char->GetCharacterMovement()->DisableMovement();
	}
	if (UAnimInstance* AnimInst = GetAnim())
	{
		if (DeathAnim)
		{
			if (UAnimMontage* M = AnimInst->PlaySlotAnimationAsDynamicMontage(DeathAnim, DefaultSlotName, 0.1f, 0.2f))
			{
				M->bEnableAutoBlendOut = false; // stay down until respawn
			}
		}
	}
	UE_LOG(LogNagaraCombat, Log, TEXT("%s died; respawning in %.1fs"), *GetNameSafe(GetOwner()), RespawnDelay);
	OnDied.Broadcast();
}

void UNagaraCombatComponent::SetHealth(float NewHP)
{
	if (IsAlive())
	{
		HP = FMath::Clamp(NewHP, 1.f, MaxHP);
		OnHealthChanged.Broadcast(HP, MaxHP);
	}
}

void UNagaraCombatComponent::ReduceAstraCooldown(float Seconds)
{
	AstraReadyTime = FMath::Max(Now(), AstraReadyTime - FMath::Max(Seconds, 0.f));
	for (double& Ready : AstraSlotReadyTime)
	{
		Ready = FMath::Max(Now(), Ready - FMath::Max(Seconds, 0.f));
	}
}

void UNagaraCombatComponent::Respawn()
{
	if (ACharacter* Char = GetCharacter())
	{
		Char->SetActorLocationAndRotation(RespawnTransform.GetLocation(), RespawnTransform.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
		Char->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	ResetCombat();
}

// ------------------------------------------------------------------ Astra

void UNagaraCombatComponent::Astra()
{
	if (!bUseLegacyAgniAstra)
	{
		CastAstra(SelectedAstra);
		return;
	}
	LegacyAgniAstra();
}

void UNagaraCombatComponent::LegacyAgniAstra()
{
	const bool bCanCast = State == ENagaraCombatState::Idle || State == ENagaraCombatState::Attacking || State == ENagaraCombatState::Blocking;
	if (!bCanCast || Now() < AstraReadyTime)
	{
		return;
	}
	StopAttackAnims();
	CurrentStep = INDEX_NONE;
	SetState(ENagaraCombatState::CastingAstra);
	StateEndTime = Now() + AstraCastTime;
	AstraReadyTime = Now() + AstraCooldown;
	bAstraBurstPending = true;
	AstraBurstTime = Now() + AstraBurstDelay;
	PlayReact(AstraAnim);
	StepHistory.Add(TEXT("Astra"));
	OnStepStarted.Broadcast(TEXT("Astra"));
}

void UNagaraCombatComponent::DoAstraBurst()
{
	bAstraBurstPending = false;
	ACharacter* Char = GetCharacter();
	if (!Char)
	{
		return;
	}
	const FVector Center = Char->GetActorLocation();

	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraAstra), false, Char);
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, Objects, FCollisionShape::MakeSphere(AstraRadius), Params);

	TSet<AActor*> DoneActors;
	TSet<UPrimitiveComponent*> DoneComps;
	int32 Targets = 0, Props = 0;
	for (const FOverlapResult& O : Overlaps)
	{
		AActor* A = O.GetActor();
		if (!A || A == Char)
		{
			continue;
		}
		FVector Dir = (A->GetActorLocation() - Center).GetSafeNormal2D();
		if (Dir.IsNearlyZero())
		{
			Dir = Char->GetActorForwardVector();
		}

		UPrimitiveComponent* Comp = O.GetComponent();
		if (Comp && Comp->IsSimulatingPhysics() && !DoneComps.Contains(Comp) && !Cast<INagaraCombatTarget>(A))
		{
			DoneComps.Add(Comp);
			Comp->AddImpulse((Dir + FVector(0, 0, 0.5f)).GetSafeNormal() * AstraPropSpeed, NAME_None, true);
			++Props;
		}

		if (DoneActors.Contains(A))
		{
			continue;
		}
		DoneActors.Add(A);

		if (INagaraCombatTarget* CT = Cast<INagaraCombatTarget>(A))
		{
			if (CT->IsCombatAlive())
			{
				FNagaraHit Hit;
				Hit.Damage = AstraDamage * DamageMultiplier;
				Hit.PoiseDamage = AstraPoiseDamage;
				Hit.Knockback = AstraKnockback;
				Hit.Launch = AstraLaunch;
				Hit.bGuardBreak = true; // fire ignores guards
				Hit.bFromAstra = true;
				Hit.Instigator = Char;
				Hit.Origin = Center;
				Hit.ImpactPoint = A->GetActorLocation();
				CT->ReceiveCombatHit(Hit);
				++Targets;
			}
		}
		else if (ICombatDamageable* D = Cast<ICombatDamageable>(A))
		{
			D->ApplyDamage(AstraDamage * DamageMultiplier, Char, A->GetActorLocation(), Dir * AstraKnockback + FVector::UpVector * AstraLaunch);
			++Targets;
		}
		if (A->Implements<UNagaraImpactReceiver>())
		{
			INagaraImpactReceiver::Execute_ReceiveImpact(A, Dir * AstraImpactImpulse, A->GetActorLocation(), Char);
		}
	}

	const float HalfHeight = Char->GetCapsuleComponent() ? Char->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
	SpawnFX(AstraFXClass, Center - FVector(0, 0, HalfHeight - 5.f), AstraRadius);

	if (CVarCombatDebug.GetValueOnGameThread() > 0)
	{
		DrawDebugSphere(GetWorld(), Center, AstraRadius, 24, FColor::Red, false, 1.5f);
	}
	UE_LOG(LogNagaraCombat, Log, TEXT("Astra burst: %d combat targets, %d physics props"), Targets, Props);
}

// ------------------------------------------------------------------ feel / helpers

void UNagaraCombatComponent::HitStop(AActor* Other, float Duration)
{
	const float Hold = Duration >= 0.f ? Duration : HitStopDuration;
	if (Hold <= 0.f)
	{
		return;
	}
	AActor* Owner = GetOwner();
	Owner->CustomTimeDilation = HitStopDilation;
	if (Other)
	{
		Other->CustomTimeDilation = HitStopDilation;
	}
	TWeakObjectPtr<AActor> WeakOwner = Owner;
	TWeakObjectPtr<AActor> WeakOther = Other;
	FTimerHandle Handle;
	GetWorld()->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([WeakOwner, WeakOther]()
	{
		if (WeakOwner.IsValid()) { WeakOwner->CustomTimeDilation = 1.f; }
		if (WeakOther.IsValid()) { WeakOther->CustomTimeDilation = 1.f; }
	}), Hold, false);
}

void UNagaraCombatComponent::PlayReact(UAnimSequenceBase* AnimAsset, float Rate)
{
	UAnimInstance* Anim = GetAnim();
	if (Anim && AnimAsset)
	{
		Anim->PlaySlotAnimationAsDynamicMontage(AnimAsset, DefaultSlotName, 0.04f, 0.14f, Rate);
	}
}

void UNagaraCombatComponent::SpawnFX(TSubclassOf<ANagaraAstraBurst> FXClass, const FVector& Location, float Radius)
{
	if (!FXClass)
	{
		return;
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ANagaraAstraBurst* FX = GetWorld()->SpawnActor<ANagaraAstraBurst>(FXClass, Location, FRotator::ZeroRotator, P))
	{
		FX->Play(Radius);
	}
}

// ------------------------------------------------------------------ the four Astras

namespace
{
	const TCHAR* AstraDisplayName(ENagaraAstraType Type)
	{
		switch (Type)
		{
		case ENagaraAstraType::VajraBreaker: return TEXT("VAJRA BREAKER");
		case ENagaraAstraType::SerpentsReach: return TEXT("SERPENT'S REACH");
		case ENagaraAstraType::DivineBastion: return TEXT("DIVINE BASTION");
		case ENagaraAstraType::VajraStorm: return TEXT("VAJRA STORM");
		default: return TEXT("ASTRA");
		}
	}

	const FLinearColor AstraEmerald(0.15f, 1.f, 0.5f);
	const FLinearColor AstraGold(1.f, 0.78f, 0.3f);
}

int32 UNagaraCombatComponent::AstraIndex(ENagaraAstraType Type) const
{
	const int32 Index = int32(Type);
	return (Index >= 0 && Index < int32(ENagaraAstraType::Count)) ? Index : INDEX_NONE;
}

const FNagaraAstraSpec* UNagaraCombatComponent::FindAstraSpec(ENagaraAstraType Type) const
{
	return AstraSpecs.FindByPredicate([Type](const FNagaraAstraSpec& S) { return S.Type == Type; });
}

float UNagaraCombatComponent::GetAstraSlotCooldown(ENagaraAstraType Type) const
{
	const int32 Index = AstraIndex(Type);
	return AstraSlotReadyTime.IsValidIndex(Index) ? FMath::Max(0.f, float(AstraSlotReadyTime[Index] - Now())) : 0.f;
}

float UNagaraCombatComponent::GetAstraSlotCooldownFraction(ENagaraAstraType Type) const
{
	const int32 Index = AstraIndex(Type);
	const FNagaraAstraSpec* Spec = FindAstraSpec(Type);
	return (Spec && AstraSlotReadyTime.IsValidIndex(Index)) ? NagaraAstra::CooldownFraction(Now(), AstraSlotReadyTime[Index], Spec->Cooldown) : 0.f;
}

bool UNagaraCombatComponent::CanCastAstra(ENagaraAstraType Type) const
{
	const int32 Index = AstraIndex(Type);
	const FNagaraAstraSpec* Spec = FindAstraSpec(Type);
	return Spec && AstraSlotReadyTime.IsValidIndex(Index) && NagaraAstra::CanCast(AstraEnergy, Spec->EnergyCost, Now(), AstraSlotReadyTime[Index]);
}

bool UNagaraCombatComponent::IsBarrierActive() const
{
	return ActiveBarrier.IsValid() && BarrierHP > 0.f;
}

float UNagaraCombatComponent::GetEmpoweredRemaining() const
{
	return EmpoweredEndTime > 0.0 ? FMath::Max(0.f, float(EmpoweredEndTime - Now())) : 0.f;
}

float UNagaraCombatComponent::GetEmpowerScale() const
{
	return GetEmpoweredRemaining() > 0.f ? EmpowerMultiplier : 1.f;
}

void UNagaraCombatComponent::AddAstraEnergy(float Amount)
{
	const float Scaled = Amount > 0.f ? Amount * AstraEnergyGainMultiplier * GearAstraGain : Amount;
	AstraEnergy = NagaraAstra::AddEnergy(AstraEnergy, Scaled, MaxAstraEnergy);
}

void UNagaraCombatComponent::SetAstraLevel(ENagaraAstraType Type, int32 Level)
{
	if (FNagaraAstraSpec* Spec = AstraSpecs.FindByPredicate([Type](const FNagaraAstraSpec& S) { return S.Type == Type; }))
	{
		Spec->Level = FMath::Clamp(Level, 1, 3);
	}
}

void UNagaraCombatComponent::SelectAstra(ENagaraAstraType Type)
{
	if (AstraIndex(Type) != INDEX_NONE && FindAstraSpec(Type))
	{
		SelectedAstra = Type;
	}
}

void UNagaraCombatComponent::CycleAstra(int32 Direction)
{
	const int32 Count = int32(ENagaraAstraType::Count);
	const int32 Next = ((int32(SelectedAstra) + (Direction >= 0 ? 1 : -1)) % Count + Count) % Count;
	SelectAstra(ENagaraAstraType(Next));
	SetFeedback(AstraDisplayName(SelectedAstra), AstraEmerald);
}

bool UNagaraCombatComponent::CastAstra(ENagaraAstraType Type)
{
	const bool bCanAct = State == ENagaraCombatState::Idle || State == ENagaraCombatState::Attacking || State == ENagaraCombatState::Blocking;
	const int32 Index = AstraIndex(Type);
	const FNagaraAstraSpec* Spec = FindAstraSpec(Type);
	ACharacter* Char = GetCharacter();
	if (!bCanAct || !Spec || !Char || !AstraSlotReadyTime.IsValidIndex(Index))
	{
		return false;
	}
	SelectAstra(Type);
	const bool bWeaveFree = NagaraLoot::AstraWeaveIsFree(WornPowers, Now(), LastPerfectBlockTime, LastWeaveFreeTime);
	if (!bWeaveFree && !NagaraAstra::CanCast(AstraEnergy, Spec->EnergyCost, Now(), AstraSlotReadyTime[Index]))
	{
		const float CD = GetAstraSlotCooldown(Type);
		SetFeedback(CD > 0.f ? FString::Printf(TEXT("%s  %.1fs"), AstraDisplayName(Type), CD)
			: FString::Printf(TEXT("%s NEEDS %.0f ENERGY"), AstraDisplayName(Type), Spec->EnergyCost), FLinearColor(0.7f, 0.75f, 0.7f));
		return false;
	}
	if (bWeaveFree)
	{
		LastWeaveFreeTime = Now();
		SetFeedback(TEXT("ASTRA WEAVE"), FLinearColor(0.85f, 0.95f, 0.55f));
	}
	else
	{
		AstraEnergy -= Spec->EnergyCost;
	}
	AstraSlotReadyTime[Index] = Now() + Spec->Cooldown * FMath::Max(AstraCooldownMultiplier, 0.25f);
	if (const int32 SurgeRank = GetBoonRank(TEXT("AstraSurge")); SurgeRank > 0)
	{
		Heal(NagaraBoonRules::GetValue(TEXT("AstraSurge"), SurgeRank));
	}

	StopAttackAnims();
	CurrentStep = INDEX_NONE;

	// aim: the camera's direction, bent toward an enemy inside it
	FVector Aim = Char->GetActorForwardVector().GetSafeNormal2D();
	if (const AController* Ctrl = Char->GetController())
	{
		Aim = FRotator(0.f, Ctrl->GetControlRotation().Yaw, 0.f).Vector();
	}
	const float LockRange = Spec->Range > 0.f ? FMath::Min(Spec->Range, 1200.f) : SoftLockRadius * 2.f;
	if (const AActor* Target = FindTarget(Aim, LockRange, 70.f))
	{
		const FVector To = (Target->GetActorLocation() - Char->GetActorLocation()).GetSafeNormal2D();
		Aim = To.IsNearlyZero() ? Aim : To;
	}
	AstraAimDir = Aim;
	DesiredYaw = float(Aim.Rotation().Yaw);
	bHasDesiredYaw = true; // eased turn in TickComponent, no snap

	CastingType = Type;
	SetState(ENagaraCombatState::CastingAstra);
	AstraCastStart = Now();
	StateEndTime = AstraCastStart + Spec->CastTime;
	bAstraImpactPending = true;
	AstraImpactTime = AstraCastStart + Spec->ImpactDelay;
	bAstraHovering = false;
	bAstraSlamming = false;

	AstraMontage = nullptr;
	if (UAnimInstance* AnimInst = GetAnim())
	{
		if (Spec->Anim)
		{
			// eased (cubic Hermite) blend in and out instead of linear, so the cast never snaps in or out of locomotion
			FAlphaBlendArgs In(Spec->BlendIn), Out(Spec->BlendOut);
			In.BlendOption = EAlphaBlendOption::HermiteCubic;
			Out.BlendOption = EAlphaBlendOption::HermiteCubic;
			AstraMontage = AnimInst->PlaySlotAnimationAsDynamicMontage_WithBlendArgs(Spec->Anim, Spec->SlotName, In, Out,
				Spec->PlayRate, 1, -1.f, Spec->AnimStartTime);
		}
	}

	PlayAstraFeel(Spec->CastFeel, Char->GetActorLocation(), 1.f, nullptr); // anticipation
	PlayAstraFabFX(false);
	{
		FActorSpawnParameters P;
		P.Owner = Char;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const float HalfHeight = Char->GetCapsuleComponent() ? Char->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
		if (ANagaraAstraEffect* Gather = GetWorld()->SpawnActor<ANagaraAstra_Gather>(Char->GetActorLocation() - FVector(0.f, 0.f, HalfHeight - 2.f), Aim.Rotation(), P))
		{
			Gather->StartAstra(this, *Spec, Aim);
		}
		NagaraAudio::Play(this, ENagaraSound::AstraGather);
	}
	if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(Char); Hero && Type == ENagaraAstraType::VajraStorm && Hero->StartAstraCine(Aim, Spec->ImpactDelay))
	{
		EndAstraHitStop(); // it saves and restores the time speed this sets
		bAstraCine = true;
		UGameplayStatics::SetGlobalTimeDilation(this, 0.42f);
	}
	SetFeedback(AstraDisplayName(Type), Type == ENagaraAstraType::VajraStorm ? AstraGold : AstraEmerald);
	StepHistory.Add(Spec->Name);
	OnStepStarted.Broadcast(Spec->Name);
	OnAstraCast.Broadcast(Type);
	return true;
}

void UNagaraCombatComponent::TickAstraMotion(float E0, float DeltaTime)
{
	ACharacter* Char = GetCharacter();
	const FNagaraAstraSpec* Spec = FindAstraSpec(CastingType);
	if (!Char || !Spec || DeltaTime <= 0.f)
	{
		return;
	}
	UCharacterMovementComponent* Move = Char->GetCharacterMovement();
	const float E1 = E0 + DeltaTime;

	// exact eased displacement for this frame's slice of the curve: same total at 30, 60 or 120 fps
	FVector Delta = FVector::ZeroVector;
	if (!FMath::IsNearlyZero(Spec->LungeDistance))
	{
		Delta += AstraAimDir * NagaraAstra::SmoothTravelDelta(Spec->LungeDistance, Spec->LungeTime, E0 - Spec->LungeStart, E1 - Spec->LungeStart);
	}
	if (Spec->HoverHeight > 0.f)
	{
		if (E0 < Spec->HoverTime && !bAstraSlamming)
		{
			if (!bAstraHovering)
			{
				Move->SetMovementMode(MOVE_Flying); // no gravity while rising
				bAstraHovering = true;
			}
			Delta.Z += NagaraAstra::SmoothTravelDelta(Spec->HoverHeight, Spec->HoverTime, E0, E1);
			Move->Velocity = FVector::ZeroVector;
		}
		else if (bAstraHovering)
		{
			bAstraHovering = false;
			bAstraSlamming = true;
			Move->SetMovementMode(MOVE_Falling);
			Move->Velocity = FVector(0.f, 0.f, -Spec->SlamSpeed);
		}
	}
	if (!Delta.IsNearlyZero())
	{
		FHitResult Hit;
		Move->SafeMoveUpdatedComponent(Delta, Char->GetActorQuat(), true, Hit);
		Move->Velocity.X = 0.f;
		Move->Velocity.Y = 0.f;
	}
}

void UNagaraCombatComponent::EndAstraCine()
{
	if (bAstraCine)
	{
		bAstraCine = false;
		UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
	}
}

void UNagaraCombatComponent::CutAstraCine()
{
	if (ANagaraCharacter* Hero = bAstraCine ? Cast<ANagaraCharacter>(GetCharacter()) : nullptr)
	{
		Hero->StopAstraCine();
	}
	EndAstraCine();
}

void UNagaraCombatComponent::EndAstraMotion()
{
	CutAstraCine(); // only when cut short (death, reset): the slam ends it otherwise
	ACharacter* Char = GetCharacter();
	if (Char && Char->GetCharacterMovement()->MovementMode == MOVE_Flying && (bAstraHovering || State == ENagaraCombatState::CastingAstra))
	{
		Char->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	}
	bAstraHovering = false;
	bAstraSlamming = false;
}

void UNagaraCombatComponent::PlayAstraFabFX(bool bImpact)
{
	ACharacter* Char = GetCharacter();
	const FNagaraAstraFabFX* FX = AstraFabFX.Find(CastingType);
	if (!Char || !FX || CVarFabVFX.GetValueOnGameThread() == 0 || !GetWorld())
	{
		return;
	}
	UNiagaraSystem* System = (bImpact ? FX->Impact : FX->Cast).LoadSynchronous();
	if (!System)
	{
		return;
	}
	const float HalfHeight = Char->GetCapsuleComponent() ? Char->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 88.f;
	const FVector Fwd = Char->GetActorForwardVector().GetSafeNormal2D();
	const FVector Feet = Char->GetActorLocation() - FVector(0.f, 0.f, HalfHeight - 2.f);
	const float Scale = bImpact ? FX->ImpactScale : FX->CastScale;
	UNiagaraComponent* NC = bImpact
		? UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), System, Feet + Fwd * FX->ImpactForward, Fwd.Rotation(), FVector(Scale), true, true)
		: UNiagaraFunctionLibrary::SpawnSystemAttached(System, Char->GetRootComponent(), NAME_None, FVector(0.f, 0.f, -(HalfHeight - 2.f)),
			FRotator::ZeroRotator, FVector(Scale), EAttachLocation::KeepRelativeOffset, true, ENCPoolMethod::None, true, true);
	if (!NC)
	{
		return;
	}
	if (!(bImpact && FX->bImpactOwnColors))
	{
		// the packs name their tints Color, ColorA/B or Color_<part>; setting a name a system lacks does nothing
		static const FName Names[] = { TEXT("Color"), TEXT("ColorA"), TEXT("ColorB"), TEXT("Color_Circle"), TEXT("Color_Mesh1"),
			TEXT("Color_Mesh2"), TEXT("Color_Ray"), TEXT("Color_Spiral1"), TEXT("Color_Sparks1"), TEXT("Color_Sparks2"), TEXT("Color_Trace"),
			TEXT("Color_Wave"), TEXT("Color_Flash") };
		for (const FName& N : Names) { NC->SetVariableLinearColor(N, FX->Color); }
		NC->SetVariableLinearColor(TEXT("Color_Smoke"), FX->Color * 0.35f);
	}
	if (bImpact)
	{
		for (const TPair<FName, float>& F : FX->ImpactFloats) { NC->SetVariableFloat(F.Key, F.Value); }
	}
	++FabFXSpawned;
	UE_LOG(LogTemp, Display, TEXT("NAGARA_FABFX %s %s: %s"), AstraDisplayName(CastingType), bImpact ? TEXT("impact") : TEXT("cast"), *System->GetName());
}

void UNagaraCombatComponent::DoAstraImpact()
{
	bAstraImpactPending = false;
	EndAstraCine(); // full speed for the blow
	ACharacter* Char = GetCharacter();
	const FNagaraAstraSpec* Spec = FindAstraSpec(CastingType);
	if (!Char || !Spec)
	{
		return;
	}
	const float HalfHeight = Char->GetCapsuleComponent() ? Char->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
	const FVector Feet = Char->GetActorLocation() - FVector(0.f, 0.f, HalfHeight - 2.f);

	if (UClass* FXClass = Spec->EffectClass.Get())
	{
		FActorSpawnParameters P;
		P.Owner = Char;
		P.Instigator = Char;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FTransform Xf(FRotator(0.f, float(AstraAimDir.Rotation().Yaw), 0.f), Feet);
		if (ANagaraAstraEffect* FX = GetWorld()->SpawnActor<ANagaraAstraEffect>(FXClass, Xf, P))
		{
			if (CastingType == ENagaraAstraType::DivineBastion)
			{
				if (ANagaraAstraEffect* Old = ActiveBarrier.Get())
				{
					Old->Destroy();
				}
				ActiveBarrier = FX;
				BarrierHP = Spec->BarrierHP * NagaraAstra::LevelDamageScale(Spec->Level);
				BarrierLeak = Spec->BarrierLeak;
			}
			FX->StartAstra(this, *Spec, AstraAimDir);
		}
	}

	PlayAstraFabFX(true);
	if (CastingType == ENagaraAstraType::VajraStorm && Spec->EmpowerTime > 0.f)
	{
		const bool bWasEmpowered = GetEmpoweredRemaining() > 0.f;
		EmpoweredEndTime = Now() + Spec->EmpowerTime;
		EmpowerMultiplier = Spec->EmpowerDamageMultiplier;
		SetFeedback(TEXT("VAJRA STORM - EMPOWERED"), AstraGold);
		if (!bWasEmpowered)
		{
			OnVajraStormChanged.Broadcast(true);
		}
	}

	PlayAstraFeel(Spec->ImpactFeel, Feet, 1.f, nullptr);
	if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(Char))
	{
		// the camera takes the blow's direction: driven down by the slams, whipped aside by the serpent, lifted by the bud
		static const FRotator Kicks[] = { FRotator(-2.6f, 0.f, 1.2f), FRotator(-0.6f, -1.8f, -3.f), FRotator(1.6f, 0.f, 0.8f), FRotator(-4.f, 0.f, 2.4f) };
		Hero->AddCameraKick(Kicks[FMath::Clamp(int32(CastingType), 0, 3)]);
	}
	static const ENagaraSound ImpactSounds[] = { ENagaraSound::AstraBreaker, ENagaraSound::AstraSerpent, ENagaraSound::AstraBastion, ENagaraSound::AstraStorm };
	NagaraAudio::Play(this, ImpactSounds[FMath::Clamp(int32(CastingType), 0, 3)]);
	OnAstraImpact.Broadcast(CastingType);

	if (CVarCombatDebug.GetValueOnGameThread() > 0)
	{
		const float R = CastingType == ENagaraAstraType::SerpentsReach || CastingType == ENagaraAstraType::VajraBreaker ? Spec->Range : Spec->Radius;
		DrawDebugSphere(GetWorld(), Feet, R, 24, FColor::Green, false, 1.5f);
	}
	UE_LOG(LogNagaraCombat, Log, TEXT("Astra %s impact (energy left %.0f)"), *Spec->Name.ToString(), AstraEnergy);
}

bool UNagaraCombatComponent::ApplyAstraHit(AActor* Target, UPrimitiveComponent* HitComponent, const FNagaraAstraSpec& Spec, float BaseDamage,
	float ForceScale, const FVector& PushDir, const FVector& ImpactPoint)
{
	AActor* Owner = GetOwner();
	if (!Target || Target == Owner)
	{
		return false;
	}
	FVector Push = PushDir.GetSafeNormal2D();
	if (Push.IsNearlyZero())
	{
		Push = Owner->GetActorForwardVector().GetSafeNormal2D();
	}
	const float Damage = BaseDamage * NagaraAstra::LevelDamageScale(Spec.Level) * DamageMultiplier * GetEmpowerScale()
		* GearDamageScale * GearAstraDamageScale;
	bool bFighter = false;

	if (INagaraCombatTarget* CT = Cast<INagaraCombatTarget>(Target))
	{
		if (CT->IsCombatAlive())
		{
			FNagaraHit Hit;
			Hit.Damage = Damage;
			Hit.PoiseDamage = Spec.PoiseDamage;
			Hit.Knockback = Spec.Knockback * ForceScale;
			Hit.Launch = Spec.Launch * ForceScale;
			Hit.bGuardBreak = Spec.bGuardBreak; Hit.bFromAstra = true;
			if (Spec.Type == ENagaraAstraType::VajraBreaker) { Hit.AppliedStatus = 1; Hit.StatusSeconds = 3.f; }
			else if (Spec.Type == ENagaraAstraType::SerpentsReach) { Hit.AppliedStatus = 2; Hit.StatusSeconds = 5.f; }
			Hit.Instigator = Owner;
			// targets knock back away from Origin, so placing it behind the target along Push steers the knockback
			Hit.Origin = Target->GetActorLocation() - Push * 100.f;
			Hit.ImpactPoint = ImpactPoint;
			CT->ReceiveCombatHit(Hit);
			bFighter = true;
		}
	}
	else if (ICombatDamageable* D = Cast<ICombatDamageable>(Target))
	{
		D->ApplyDamage(Damage, Owner, ImpactPoint, Push * Spec.Knockback * ForceScale + FVector::UpVector * Spec.Launch * ForceScale);
		bFighter = true;
	}

	if (Spec.ImpactImpulse > 0.f && Target->Implements<UNagaraImpactReceiver>())
	{
		INagaraImpactReceiver::Execute_ReceiveImpact(Target, (Push + FVector(0.f, 0.f, 0.3f)).GetSafeNormal() * Spec.ImpactImpulse * ForceScale, ImpactPoint, Owner);
		bFighter = true;
	}

	if (HitComponent && HitComponent->IsSimulatingPhysics() && !Cast<INagaraCombatTarget>(Target))
	{
		// loose props fly along the push with an arc and a tumble
		const FVector Vel = (Push + FVector(0.f, 0.f, Spec.PropLift)).GetSafeNormal() * Spec.PropSpeed * ForceScale;
		HitComponent->AddImpulse(Vel, NAME_None, true);
		HitComponent->AddAngularImpulseInDegrees(FMath::VRand() * Spec.PropSpin * ForceScale, NAME_None, true);
	}
	return bFighter;
}

void UNagaraCombatComponent::PlayAstraFeel(const FNagaraAstraFeel& Feel, const FVector& Location, float Scale, AActor* HitActor)
{
	if (Feel.HitStopDuration > 0.f)
	{
		StartAstraHitStop(Feel, HitActor);
	}
	const float Cam = FMath::Max(Scale, 0.f) * AstraCameraShakeScale;
	ACharacter* Char = GetCharacter();
	if (ANagaraCharacter* Hero = Cast<ANagaraCharacter>(Char))
	{
		Hero->AddCameraPunch(Feel.FOVKick * Cam, Feel.FOVKickIn, Feel.FOVKickOut, Feel.CameraArmPush * Cam,
			Feel.ShakeAmplitude * Cam, Feel.ShakeDuration, Feel.ShakeFrequency);
		Hero->AddAstraGlow(Feel.Glow * 0.25f); // a glint on the armour; the Astra itself is the light
	}
	if (APlayerController* PC = Char ? Cast<APlayerController>(Char->GetController()) : nullptr)
	{
		if (Feel.CameraShakeClass && Cam > 0.f)
		{
			PC->ClientStartCameraShake(Feel.CameraShakeClass, Cam);
		}
		if (Feel.ForceFeedback)
		{
			PC->ClientPlayForceFeedback(Feel.ForceFeedback);
		}
	}
	if (Feel.RumbleIntensity > 0.f)
	{
		OnAstraRumble.Broadcast(FMath::Clamp(Feel.RumbleIntensity * Scale, 0.f, 1.f), Feel.RumbleDuration);
	}
	if (Feel.Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Feel.Sound, Location);
	}
	if (Feel.Glow > 0.f)
	{
		OnAstraGlow.Broadcast(Feel.Glow);
	}
}

void UNagaraCombatComponent::StartAstraHitStop(const FNagaraAstraFeel& Feel, AActor* HitActor)
{
	const float Dilation = FMath::Clamp(Feel.HitStopDilation, 0.01f, 1.f);
	HitStopEndReal = FMath::Max(HitStopEndReal, FPlatformTime::Seconds() + Feel.HitStopDuration);
	if (Feel.bGlobalHitStop)
	{
		if (!bGlobalHitStopActive)
		{
			SavedGlobalDilation = UGameplayStatics::GetGlobalTimeDilation(this);
			bGlobalHitStopActive = true;
		}
		UGameplayStatics::SetGlobalTimeDilation(this, Dilation);
	}
	else
	{
		AActor* Owner = GetOwner();
		Owner->CustomTimeDilation = Dilation;
		HitStopActors.AddUnique(Owner);
		if (HitActor && HitActor != Owner)
		{
			HitActor->CustomTimeDilation = Dilation;
			HitStopActors.AddUnique(HitActor);
		}
	}
	bAstraHitStopActive = true;
}

void UNagaraCombatComponent::TickAstraHitStop()
{
	if (bAstraHitStopActive && FPlatformTime::Seconds() >= HitStopEndReal)
	{
		EndAstraHitStop();
	}
}

void UNagaraCombatComponent::EndAstraHitStop()
{
	for (const TWeakObjectPtr<AActor>& A : HitStopActors)
	{
		if (A.IsValid())
		{
			A->CustomTimeDilation = 1.f;
		}
	}
	HitStopActors.Reset();
	if (bGlobalHitStopActive)
	{
		bGlobalHitStopActive = false;
		if (UWorld* World = GetWorld())
		{
			UGameplayStatics::SetGlobalTimeDilation(World, SavedGlobalDilation > 0.f ? SavedGlobalDilation : 1.f);
		}
	}
	bAstraHitStopActive = false;
	HitStopEndReal = 0.0;
}

void UNagaraCombatComponent::NotifyBarrierEnded(ANagaraAstraEffect* Barrier)
{
	if (ActiveBarrier.Get() == Barrier)
	{
		ActiveBarrier = nullptr;
		BarrierHP = 0.f;
	}
}

void UNagaraCombatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	EndAstraCine();
	EndAstraHitStop(); // never leave the world or an actor slowed down
	StopSwingTrail(true);
	if (BladeTick.IsTickFunctionRegistered())
	{
		BladeTick.UnRegisterTickFunction();
	}
	if (ANagaraHitSparks* FX = HitSparks.Get())
	{
		FX->Destroy();
	}
	Super::EndPlay(EndPlayReason);
}

// ------------------------------------------------------------------ hard target lock (boss doc section 8)

FVector UNagaraCombatComponent::GetHardLockChest() const
{
	const AActor* T = HardLockTarget.Get();
	if (!T)
	{
		return FVector::ZeroVector;
	}
	float HalfHeight = 90.f;
	if (const ACharacter* TC = Cast<ACharacter>(T))
	{
		HalfHeight = TC->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}
	return T->GetActorLocation() + FVector(0.f, 0.f, HalfHeight * HardLockChestHeightShare);
}

bool UNagaraCombatComponent::ToggleHardLock()
{
	if (HardLockTarget.IsValid())
	{
		ClearHardLock(TEXT("toggled off"));
		return false;
	}
	const ACharacter* Char = GetCharacter();
	if (!Char || State == ENagaraCombatState::Dead)
	{
		return false;
	}
	// the cone is around where the camera looks, not where the hero faces
	const FRotator View = Char->GetController() ? Char->GetController()->GetControlRotation() : Char->GetActorRotation();
	AActor* Best = FindTarget(FRotator(0.f, View.Yaw, 0.f).Vector(), HardLockAcquireRadius, HardLockAcquireAngle);
	if (!Best)
	{
		SetFeedback(TEXT("NO TARGET"), FLinearColor(0.7f, 0.7f, 0.7f));
		return false;
	}
	HardLockTarget = Best;
	HardLockNoLosTime = 0.f;
	HardLockLosTimer = 0.f;
	bHardLockLosClear = true;
	UE_LOG(LogNagaraCombat, Log, TEXT("Hard lock -> %s"), *Best->GetName());
	return true;
}

void UNagaraCombatComponent::ClearHardLock(const TCHAR* Why)
{
	if (HardLockTarget.IsValid())
	{
		UE_LOG(LogNagaraCombat, Log, TEXT("Hard lock off: %s"), Why);
	}
	HardLockTarget.Reset();
	HardLockNoLosTime = 0.f;
}

void UNagaraCombatComponent::TickHardLock(float DeltaTime)
{
	AActor* T = HardLockTarget.Get();
	if (!T)
	{
		return;
	}
	ACharacter* Char = GetCharacter();
	const INagaraCombatTarget* CT = Cast<INagaraCombatTarget>(T);
	if (!Char || State == ENagaraCombatState::Dead)
	{
		ClearHardLock(TEXT("hero gone or dead"));
		return;
	}
	const FVector Chest = GetHardLockChest();
	const UCameraComponent* Cam = Char->FindComponentByClass<UCameraComponent>();
	const FVector Eye = Cam ? Cam->GetComponentLocation() : Char->GetActorLocation() + FVector(0.f, 0.f, 60.f);

	// line of sight, sampled 10 times a second
	HardLockLosTimer += DeltaTime;
	if (HardLockLosTimer >= 0.1f)
	{
		HardLockLosTimer = 0.f;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(NagaraHardLockLos), false, Char);
		Params.AddIgnoredActor(T);
		bHardLockLosClear = !GetWorld()->LineTraceTestByChannel(Char->GetActorLocation() + FVector(0.f, 0.f, 60.f), Chest, ECC_Visibility, Params);
	}
	HardLockNoLosTime = bHardLockLosClear ? 0.f : HardLockNoLosTime + DeltaTime;

	const float Dist = float(FVector::Dist(Char->GetActorLocation(), T->GetActorLocation()));
	if (!NagaraCombat::HardLockHolds(CT && CT->IsCombatAlive(), Dist, HardLockMaxRange, HardLockNoLosTime, HardLockLosGrace))
	{
		ClearHardLock(!CT || !CT->IsCombatAlive() ? TEXT("target died") : Dist > HardLockMaxRange ? TEXT("out of range") : TEXT("line of sight lost"));
		return;
	}

	// camera: aim so the chest sits HardLockChestScreenFrac down the screen
	AController* PC = Char->GetController();
	if (!PC)
	{
		return;
	}
	const FVector To = Chest - Eye;
	const float PitchToChest = FMath::RadiansToDegrees(FMath::Atan2(To.Z, To.Size2D()));
	float HFov = Cam ? Cam->FieldOfView : 90.f;
	int32 VW = 16, VH = 9;
	if (const APlayerController* P = Cast<APlayerController>(PC))
	{
		int32 W = 0, H = 0;
		P->GetViewportSize(W, H);
		if (W > 0 && H > 0) { VW = W; VH = H; }
	}
	const float VFov = FMath::RadiansToDegrees(2.f * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(HFov * 0.5f)) * float(VH) / float(VW)));
	const FRotator Want(NagaraCombat::LockCameraPitch(PitchToChest, VFov, HardLockChestScreenFrac), To.Rotation().Yaw, 0.f);
	PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(), Want, DeltaTime, HardLockCameraSpeed));
}
