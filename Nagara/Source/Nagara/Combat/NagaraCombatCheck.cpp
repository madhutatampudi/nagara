// NAGARA - scripted runtime combat check.

#include "NagaraCombatCheck.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraComboData.h"
#include "NagaraAstraTypes.h"
#include "NagaraEnemy.h"
#include "NagaraBoss.h"
#include "NagaraBossRules.h"
#include "NagaraHitSparks.h"
#include "NagaraBloodBurst.h"
#include "NagaraGameUserSettings.h"
#include "NagaraPhysicsSubsystem.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraCombatCheck, Log, All);

ANagaraCombatCheck::ANagaraCombatCheck()
{
	PrimaryActorTick.bCanEverTick = true;
	SetActorHiddenInGame(true);
}

void ANagaraCombatCheck::BeginPlay()
{
	Super::BeginPlay();
	const bool bAstraCmd = FParse::Param(FCommandLine::Get(), TEXT("NagaraAstraCheck"));
	bAstraOnly = bAstraOnly || bAstraCmd;
	bHitTimingOnly = FParse::Param(FCommandLine::Get(), TEXT("NagaraHitTimingCheck"));
	bBossOnly = FParse::Param(FCommandLine::Get(), TEXT("NagaraBossOnly"));
	bLaunchedFromCommandLine = FParse::Param(FCommandLine::Get(), TEXT("NagaraCombatCheck")) || bAstraCmd || bHitTimingOnly || bBossOnly;
	bActive = bLaunchedFromCommandLine || bRunInPlay;
	SetActorTickEnabled(bActive);
	if (bActive)
	{
		UE_LOG(LogNagaraCombatCheck, Display, TEXT("NAGARA_CHECK starting combat check"));
		EnterStage(EStage::Warmup);
	}
}

void ANagaraCombatCheck::EnterStage(EStage NewStage)
{
	Stage = NewStage;
	StageStart = GetWorld()->GetTimeSeconds();
	Step = 0;
	LastSeenStep = NAME_None;
}

void ANagaraCombatCheck::Record(const FString& Name, bool bPass, const FString& Detail)
{
	Rows.Add({ Name, bPass, Detail });
	UE_LOG(LogNagaraCombatCheck, Display, TEXT("NAGARA_CHECK %-14s %s  %s"), *Name, bPass ? TEXT("PASS") : TEXT("FAIL"), *Detail);
}

ANagaraEnemy* ANagaraCombatCheck::SpawnEnemy(const FVector& Location, bool bPassive)
{
	if (!EnemyClass)
	{
		return nullptr;
	}
	const FTransform T(FRotator::ZeroRotator, Location);
	ANagaraEnemy* E = GetWorld()->SpawnActorDeferred<ANagaraEnemy>(EnemyClass, T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (E)
	{
		E->bPassive = bPassive;
		E->GuardChance = 0.f; // guards are triggered explicitly by the checks
		if (MaxPostureOverride > 0.f)
		{
			E->MaxPosture = MaxPostureOverride;
		}
		E->FinishSpawning(T);
		if (bPassive)
		{
			E->CurrentHP = 1000.f; // the test dummy must survive every check until the death check
		}
	}
	return E;
}

void ANagaraCombatCheck::PlaceEnemyInFront(ANagaraEnemy* E, float Distance)
{
	ANagaraCharacter* P = Player.Get();
	if (!E || !P)
	{
		return;
	}
	const FVector Fwd = P->GetActorForwardVector().GetSafeNormal2D();
	const FVector Loc = P->GetActorLocation() + Fwd * Distance + FVector(0, 0, 5.f);
	E->SetActorLocationAndRotation(Loc, FRotator(0.f, (-Fwd).Rotation().Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
	E->GetCharacterMovement()->StopMovementImmediately();
}

void ANagaraCombatCheck::FacePlayerToward(const FVector& Target)
{
	ANagaraCharacter* P = Player.Get();
	if (!P)
	{
		return;
	}
	const FRotator Rot(0.f, (Target - P->GetActorLocation()).GetSafeNormal2D().Rotation().Yaw, 0.f);
	P->SetActorRotation(Rot);
	if (AController* C = P->GetController())
	{
		C->SetControlRotation(FRotator(-15.f, Rot.Yaw, 0.f));
	}
}

void ANagaraCombatCheck::PrepareAstra(float Distance)
{
	ANagaraCharacter* P = Player.Get();
	ANagaraEnemy* E = Enemy.Get();
	if (!P || !E)
	{
		return;
	}
	UNagaraCombatComponent* C = P->GetCombat();
	C->ResetCombat();
	C->AddAstraEnergy(C->GetMaxAstraEnergy());
	C->ReduceAstraCooldown(1000.f);
	E->ResetForTest(); E->CurrentHP = 1000.f;
	PlaceEnemyInFront(E, Distance);
	FacePlayerToward(E->GetActorLocation());
	EnemyHPBefore = E->CurrentHP;
	Mark = E->GetActorLocation();
	for (int32 i = 0; i < AstraProps.Num() && i < PropHome.Num(); ++i)
	{
		if (!AstraProps[i]) { continue; }
		AstraProps[i]->SetActorTransform(PropHome[i], false, nullptr, ETeleportType::ResetPhysics);
		if (UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(AstraProps[i]->GetRootComponent()); Body && Body->IsSimulatingPhysics())
		{
			Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
			Body->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		}
	}
	PropStart.Reset();
	for (AActor* A : AstraProps) { PropStart.Add(A ? A->GetActorLocation() : FVector::ZeroVector); }
}

float ANagaraCombatCheck::ExpectedAstraDamage(int32 Slot, bool bSecondary) const
{
	const UNagaraCombatComponent* C = Player.IsValid() ? Player->GetCombat() : nullptr;
	const FNagaraAstraSpec* Spec = C ? C->FindAstraSpec(ENagaraAstraType(Slot)) : nullptr;
	if (!Spec)
	{
		return -1.f;
	}
	const float Empower = C->GetEmpoweredRemaining() > 0.f ? Spec->EmpowerDamageMultiplier : 1.f;
	return (bSecondary ? Spec->SecondaryDamage : Spec->Damage) * NagaraAstra::LevelDamageScale(Spec->Level) * C->DamageMultiplier * (bSecondary ? Empower : 1.f);
}

int32 ANagaraCombatCheck::CountMovedProps() const
{
	int32 Moved = 0;
	for (int32 i = 0; i < AstraProps.Num() && i < PropStart.Num(); ++i)
	{
		if (AstraProps[i] && FVector::Dist(PropStart[i], AstraProps[i]->GetActorLocation()) > 50.f) { ++Moved; }
	}
	return Moved;
}

ANagaraEnemy* ANagaraCombatCheck::SpawnVictim(float Distance)
{
	ANagaraCharacter* P = Player.Get();
	if (!P)
	{
		return nullptr;
	}
	if (ANagaraEnemy* Old = Victim.Get())
	{
		Old->Destroy();
	}
	ANagaraEnemy* V = SpawnEnemy(P->GetActorLocation() + P->GetActorForwardVector().GetSafeNormal2D() * Distance, true);
	if (V)
	{
		V->ResetForTest(); // normal health: the finisher has to kill it for real
		PlaceEnemyInFront(V, Distance);
	}
	Victim = V;
	return V;
}

float ANagaraCombatCheck::FullStringDamage(const TArray<FName>& StepNames) const
{
	const UNagaraCombatComponent* C = Player.IsValid() ? Player->GetCombat() : nullptr;
	if (!C || !C->ComboData)
	{
		return 1.0e9f; // no data: the stage cannot pass
	}
	float Sum = 0.f;
	for (const FName& N : StepNames)
	{
		const FNagaraAttackStep* S = C->ComboData->Steps.FindByPredicate([&N](const FNagaraAttackStep& X) { return X.Name == N; });
		Sum += S ? S->Damage * C->DamageMultiplier : 1.0e9f;
	}
	return Sum;
}

bool ANagaraCombatCheck::PlayerIdle() const
{
	return Player.IsValid() && Player->GetCombat()->GetState() == ENagaraCombatState::Idle;
}

void ANagaraCombatCheck::Screenshot(const FString& Tag)
{
	const FString Path = FPaths::ProjectSavedDir() / TEXT("Screenshots") / FString::Printf(TEXT("NagaraCombat_%s.png"), *Tag);
	FScreenshotRequest::RequestScreenshot(Path, true, false);
}

void ANagaraCombatCheck::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bActive)
	{
		return;
	}

	const double T = GetWorld()->GetTimeSeconds() - StageStart;
	ANagaraCharacter* P = Player.Get();
	UNagaraCombatComponent* C = P ? P->GetCombat() : nullptr;
	ANagaraEnemy* E = Enemy.Get();

	// watch combo progress: each newly started step lets the script press the next button
	const FName CurStep = C ? C->GetCurrentStepName() : NAME_None;
	const bool bNewStep = !CurStep.IsNone() && CurStep != LastSeenStep;
	if (bNewStep)
	{
		LastSeenStep = CurStep;
		if (P && E)
		{
			UE_LOG(LogNagaraCombatCheck, Display, TEXT("NAGARA_TRACE step %s: enemy %.0f cm away, %.0f deg off facing, enemy HP %.0f"),
				*CurStep.ToString(), FVector::Dist2D(P->GetActorLocation(), E->GetActorLocation()),
				FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(P->GetActorForwardVector(), (E->GetActorLocation() - P->GetActorLocation()).GetSafeNormal2D()))),
				E->CurrentHP);
		}
	}

	// AIFight and CrowdFinisher come after the Death stage killed the test enemy: they spawn their own and need only the player
	const bool bOwnEnemies = Stage == EStage::AIFight || Stage == EStage::CrowdFinisher || Stage == EStage::LockShare || Stage == EStage::Boss;
	const bool bNeedsActors = Stage != EStage::Warmup && !bOwnEnemies && Stage != EStage::Done;
	if (bNeedsActors && (!P || !E))
	{
		Record(TEXT("Setup"), false, TEXT("player or test enemy disappeared"));
		EnterStage(EStage::Done);
		return;
	}
	if (bOwnEnemies && !P)
	{
		EnterStage(EStage::Done);
		return;
	}

	switch (Stage)
	{
	case EStage::Warmup:
		if (T > 3.0)
		{
			Player = Cast<ANagaraCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
			if (!Player.IsValid())
			{
				Record(TEXT("Setup"), false, TEXT("no NagaraCharacter player pawn"));
				EnterStage(EStage::Done);
				break;
			}
			// placed enemies would join in; the check spawns its own
			for (TActorIterator<ANagaraEnemy> It(GetWorld()); It; ++It)
			{
				It->Destroy();
			}
			StartLocation = Player->GetActorLocation();
			StartForward = Player->GetActorForwardVector().GetSafeNormal2D();
			Player->GetCombat()->SetRespawnTransform(Player->GetActorTransform());
			Enemy = SpawnEnemy(StartLocation + StartForward * 160.f, true);
			if (!Enemy.IsValid())
			{
				Record(TEXT("Setup"), false, TEXT("could not spawn the enemy (EnemyClass not set?)"));
				EnterStage(EStage::Done);
				break;
			}
			FacePlayerToward(Enemy->GetActorLocation());
			PlaceEnemyInFront(Enemy.Get(), 160.f);
			int32 BladeTrace = 1;
			if (FParse::Value(FCommandLine::Get(), TEXT("NagaraBladeTrace="), BladeTrace))
			{
				Player->GetCombat()->bBladeHitTrace = BladeTrace != 0;
			}
			for (const AActor* A : AstraProps) { PropHome.Add(A ? A->GetActorTransform() : FTransform::Identity); }
			float StepIn = -1.f;
			if (FParse::Value(FCommandLine::Get(), TEXT("NagaraStepIn="), StepIn) && StepIn >= 0.f)
			{
				Player->GetCombat()->AttackMaxStepIn = StepIn;
			}
			// switches to watch the finisher checks fail: no finisher reach at all, and a posture meter one string can fill
			float FinisherRange = -1.f;
			if (FParse::Value(FCommandLine::Get(), TEXT("NagaraFinisherRange="), FinisherRange) && FinisherRange >= 0.f)
			{
				Player->GetCombat()->FinisherRange = FinisherRange;
			}
			FParse::Value(FCommandLine::Get(), TEXT("NagaraMaxPosture="), MaxPostureOverride);
			if (MaxPostureOverride > 0.f)
			{
				Enemy->MaxPosture = MaxPostureOverride;
			}
			UE_LOG(LogNagaraCombatCheck, Display, TEXT("NAGARA_CHECK blade hit trace %s, attack step-in up to %.0f cm"),
				Player->GetCombat()->bBladeHitTrace ? TEXT("ON") : TEXT("OFF (old sweep)"), Player->GetCombat()->AttackMaxStepIn);
			EnterStage(bBossOnly ? EStage::Boss : (bAstraOnly ? EStage::Astra : (bHitTimingOnly ? EStage::HitTiming : EStage::LightCombo)));
		}
		break;

	case EStage::LightCombo:
		if (Step == 0)
		{
			EnemyHPBefore = E->CurrentHP;
			HistoryBefore = C->GetStepHistory().Num();
			P->DoLightAttack();
			Step = 1;
		}
		else if (Step == 1 && bNewStep && CurStep == TEXT("Light1")) { P->DoLightAttack(); Step = 2; }
		else if (Step == 2 && bNewStep && CurStep == TEXT("Light2")) { P->DoLightAttack(); Step = 3; }
		else if ((Step >= 1 && T > 0.8 && PlayerIdle()) || T > 6.0)
		{
			const TArray<FName>& H = C->GetStepHistory();
			FString Seq;
			for (int32 i = HistoryBefore; i < H.Num(); ++i) { Seq += H[i].ToString() + TEXT(" "); }
			const float Dmg = EnemyHPBefore - E->CurrentHP;
			// every swing must land (2026-11-29: a string whose last swing whiffed used to pass)
			const float Full = FullStringDamage({ TEXT("Light1"), TEXT("Light2"), TEXT("Light3") });
			Record(TEXT("LightCombo"), Seq.Contains(TEXT("Light1 Light2 Light3")) && Dmg + 0.5f >= Full,
				FString::Printf(TEXT("steps [%s] enemy damage %.0f (all landed = %.0f+)"), *Seq.TrimEnd(), Dmg, Full));
			EnterStage(EStage::Flow);
		}
		break;

	case EStage::Flow: // a press past the combo point chains at once; moving breaks a recovery and keeps the string; an early dodge is remembered
		if (Step == 0 && T > 0.5)
		{
			E->ResetForTest(); E->CurrentHP = 1000.f;
			C->ResetCombat();
			PlaceEnemyInFront(E, 160.f);
			FacePlayerToward(E->GetActorLocation());
			P->DoLightAttack();
			Step = 1;
		}
		else if (Step == 1 && C->IsComboOpen()) { FlowMark = T; Step = 2; }
		else if (Step == 2 && T - FlowMark > 0.05) { P->DoLightAttack(); FlowMark = T; Step = 3; }
		else if (Step == 3 && (C->GetCurrentStepName() == TEXT("Light2") || T - FlowMark > 2.0))
		{
			const double Wait = T - FlowMark;
			Record(TEXT("LateChain"), Wait < 0.1, FString::Printf(TEXT("a press after Light1's combo point started %s after %.2f s (want under 0.10)"), *C->GetCurrentStepName().ToString(), Wait));
			Step = 4;
		}
		else if (Step == 4 && C->IsComboOpen()) { FlowMark = T; Step = 5; }
		else if (Step == 5)
		{
			P->AddMovementInput(P->GetActorForwardVector(), 1.f);
			if (C->GetState() == ENagaraCombatState::Idle || T - FlowMark > 2.0)
			{
				FlowWait = T - FlowMark;
				P->DoLightAttack();
				FlowMark = T;
				Step = 6;
			}
		}
		else if (Step == 6 && T - FlowMark > 0.1)
		{
			Record(TEXT("MoveCancel"), FlowWait < 0.2 && C->GetCurrentStepName() == TEXT("Light3"),
				FString::Printf(TEXT("moving ended Light2's recovery after %.2f s (want under 0.20), the next press gave %s (want Light3)"), FlowWait, *C->GetCurrentStepName().ToString()));
			C->ResetCombat();
			FlowMark = T;
			Step = 7;
		}
		else if (Step == 7 && T - FlowMark > 1.0) { P->DoDodge(); FlowMark = T; Step = 8; }
		else if (Step == 8 && T - FlowMark > 0.42) { P->DoDodge(); Step = 9; }
		else if (Step == 9 && C->GetState() != ENagaraCombatState::Dodging) { Step = 10; }
		else if (Step == 10 && (C->GetState() == ENagaraCombatState::Dodging || T - FlowMark > 1.5))
		{
			Record(TEXT("DodgeBuffer"), C->GetState() == ENagaraCombatState::Dodging, FString::Printf(TEXT("a dodge pressed during a dodge: %s, %.2f s after the first"),
				C->GetState() == ENagaraCombatState::Dodging ? TEXT("came out") : TEXT("LOST"), T - FlowMark));
			C->ResetCombat();
			FlowMark = T;
			Step = 11;
		}
		else if (Step == 11 && T - FlowMark > 1.0) { P->DoLightAttack(); FlowMark = T; Step = 12; }
		else if (Step == 12 && T - FlowMark > 0.1 && C->GetState() == ENagaraCombatState::Idle) { FlowMark = T; Step = 13; }
		else if (Step == 13 && T - FlowMark > 0.15) { P->DoLightAttack(); FlowMark = T; Step = 14; }
		else if ((Step == 14 && T - FlowMark > 0.05) || (Step == 12 && T - FlowMark > 4.0))
		{
			Record(TEXT("SlowChain"), C->GetCurrentStepName() == TEXT("Light2"),
				FString::Printf(TEXT("a press 0.15 s after Light1 ended by itself gave %s (want Light2)"), *C->GetCurrentStepName().ToString()));
			C->ResetCombat();
			EnterStage(EStage::MeleeSparks);
		}
		break;

	case EStage::MeleeSparks: // a landed light hit throws sparks from the pooled effect actor (see NagaraHitSparks)
		if (Step == 0)
		{
			if (T < 0.5) { break; }
			E->ResetForTest(); E->CurrentHP = 1000.f;
			PlaceEnemyInFront(E, 160.f);
			FacePlayerToward(E->GetActorLocation());
			EnemyHPBefore = E->CurrentHP;
			SparkPeak = 0;
			P->DoLightAttack();
			Step = 1;
		}
		else if (Step == 1)
		{
			// the effect's own count, not the flag that asked for it: live particles in the sparks actor
			const ANagaraHitSparks* Sparks = C->GetHitSparks();
			SparkPeak = FMath::Max(SparkPeak, Sparks ? Sparks->GetLiveParticleCount() : 0);
			if ((T > 0.8 && PlayerIdle()) || T > 3.0)
			{
				const float Dmg = EnemyHPBefore - E->CurrentHP;
				Record(TEXT("MeleeSparks"), Dmg > 0.f && SparkPeak > 0,
					FString::Printf(TEXT("enemy damage %.0f, peak live spark particles %d"), Dmg, SparkPeak));
				EnterStage(EStage::Blood);
			}
		}
		break;

	case EStage::Blood: // a blow that lands on an enemy draws blood: droplets in the air, then a splat (NagaraBloodBurst);
		// then the same blow with nagara.Blood 0 draws none. The effect's own counts, not the flag that asked for it.
		if (Step == 0)
		{
			if (T < 0.5) { break; }
			E->ResetForTest(); E->CurrentHP = 1000.f;
			PlaceEnemyInFront(E, 160.f);
			FacePlayerToward(E->GetActorLocation());
			EnemyHPBefore = E->CurrentHP;
			BloodSplatsBefore = C->GetBloodBurst() ? C->GetBloodBurst()->GetSplatCount() : 0;
			BloodPeak = 0; BloodSeenT = -1.f; bBloodShot = false;
			P->DoLightAttack();
			Step = 1;
		}
		else if (Step == 1)
		{
			const ANagaraBloodBurst* B = C->GetBloodBurst();
			const int32 Live = B ? B->GetLiveParticleCount() : 0;
			BloodPeak = FMath::Max(BloodPeak, Live);
			if (Live > 0 && BloodSeenT < 0.f) { BloodSeenT = float(T); }
			if (!bBloodShot && BloodSeenT >= 0.f && T > BloodSeenT + 0.12f)
			{
				Screenshot(TEXT("Blood_Drops"));   // nothing else changes in this frame
				bBloodShot = true;
			}
			else if ((T > 1.4 && PlayerIdle()) || T > 3.5)
			{
				Screenshot(TEXT("Blood_Splat"));
				Step = 2;
			}
		}
		else if (Step == 2)
		{
			const ANagaraBloodBurst* B = C->GetBloodBurst();
			const int32 Splats = (B ? B->GetSplatCount() : 0) - BloodSplatsBefore;
			const float Dmg = EnemyHPBefore - E->CurrentHP;
			Record(TEXT("Blood"), Dmg > 0.f && BloodPeak > 0 && Splats > 0,
				FString::Printf(TEXT("enemy damage %.0f, peak live droplets %d, splats laid %d"), Dmg, BloodPeak, Splats));
			// the off switch: the same blow draws no blood
			if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("nagara.Blood"))) { V->Set(0); }
			E->ResetForTest(); E->CurrentHP = 1000.f;
			PlaceEnemyInFront(E, 160.f);
			FacePlayerToward(E->GetActorLocation());
			EnemyHPBefore = E->CurrentHP;
			BloodSplatsBefore = B ? B->GetSplatCount() : 0;
			BloodPeak = 0;
			BloodStepT = float(T);
			P->DoLightAttack();
			Step = 3;
		}
		else if (Step == 3)
		{
			const ANagaraBloodBurst* B = C->GetBloodBurst();
			BloodPeak = FMath::Max(BloodPeak, B ? B->GetLiveParticleCount() : 0);
			if ((T > BloodStepT + 1.2f && PlayerIdle()) || T > BloodStepT + 3.5f)
			{
				const int32 Splats = (B ? B->GetSplatCount() : 0) - BloodSplatsBefore;
				const float Dmg = EnemyHPBefore - E->CurrentHP;
				if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("nagara.Blood"))) { V->Set(1); }
				Record(TEXT("BloodOff"), Dmg > 0.f && BloodPeak == 0 && Splats == 0,
					FString::Printf(TEXT("nagara.Blood 0: enemy damage %.0f, live droplets %d, splats laid %d (want 0 and 0)"), Dmg, BloodPeak, Splats));
				// the player's switch: Settings > Blood off (not saved to the config file)
				if (UNagaraGameUserSettings* S = UNagaraGameUserSettings::Get()) { S->bBlood = false; }
				E->ResetForTest(); E->CurrentHP = 1000.f;
				PlaceEnemyInFront(E, 160.f);
				FacePlayerToward(E->GetActorLocation());
				EnemyHPBefore = E->CurrentHP;
				BloodSplatsBefore = B ? B->GetSplatCount() : 0;
				BloodPeak = 0;
				BloodStepT = float(T);
				P->DoLightAttack();
				Step = 4;
			}
		}
		else if (Step == 4)
		{
			const ANagaraBloodBurst* B = C->GetBloodBurst();
			BloodPeak = FMath::Max(BloodPeak, B ? B->GetLiveParticleCount() : 0);
			if ((T > BloodStepT + 1.2f && PlayerIdle()) || T > BloodStepT + 3.5f)
			{
				const int32 Splats = (B ? B->GetSplatCount() : 0) - BloodSplatsBefore;
				const float Dmg = EnemyHPBefore - E->CurrentHP;
				if (UNagaraGameUserSettings* S = UNagaraGameUserSettings::Get()) { S->bBlood = true; }
				Record(TEXT("BloodSetting"), Dmg > 0.f && BloodPeak == 0 && Splats == 0,
					FString::Printf(TEXT("Settings > Blood off: enemy damage %.0f, live droplets %d, splats laid %d (want 0 and 0)"), Dmg, BloodPeak, Splats));
				EnterStage(EStage::Finisher);
			}
		}
		break;

	case EStage::Finisher:
		if (Step == 0)
		{
			if (T < 0.5) { break; }
			E->ResetForTest(); E->CurrentHP = 1000.f;
			PlaceEnemyInFront(E, 160.f);
			EnemyHPBefore = E->CurrentHP;
			StaggersBefore = E->GetStaggerCount();
			HistoryBefore = C->GetStepHistory().Num();
			P->DoLightAttack();
			Step = 1;
		}
		else if (Step == 1 && bNewStep && CurStep == TEXT("Light1")) { P->DoLightAttack(); Step = 2; }
		else if (Step == 2 && bNewStep && CurStep == TEXT("Light2")) { P->DoHeavyAttackStart(); P->DoHeavyAttackEnd(); Step = 3; }
		else if (Step == 3 && bNewStep && CurStep == TEXT("Heavy")) { P->DoLightAttack(); Step = 4; }
		else if (Step == 4 && bNewStep && CurStep == TEXT("Finisher")) { Step = 5; }
		else if (Step == 5 && T > 0.1 && Mark.IsZero())
		{
			Mark = FVector(1);
			Screenshot(TEXT("Finisher"));
		}
		else if ((Step >= 1 && T > 1.0 && PlayerIdle()) || T > 8.0)
		{
			const TArray<FName>& H = C->GetStepHistory();
			FString Seq;
			for (int32 i = HistoryBefore; i < H.Num(); ++i) { Seq += H[i].ToString() + TEXT(" "); }
			const int32 Staggers = E->GetStaggerCount() - StaggersBefore;
			const float Full = FullStringDamage({ TEXT("Light1"), TEXT("Light2"), TEXT("Heavy"), TEXT("Finisher") });
			const float Dmg = EnemyHPBefore - E->CurrentHP;
			Record(TEXT("FinisherString"), Seq.Contains(TEXT("Light1 Light2 Heavy Finisher")) && Staggers > 0 && Dmg + 0.5f >= Full,
				FString::Printf(TEXT("steps [%s] enemy damage %.0f (all landed = %.0f+), staggers %d"), *Seq.TrimEnd(), Dmg, Full, Staggers));
			// souls-like: one string's flinch stagger is not a finisher opening (no free kills)
			Record(TEXT("NoFreeFinisher"), !E->IsOpenToFinisher() && E->GetPosture() < E->MaxPosture && !Seq.Contains(TEXT("Execution")),
				FString::Printf(TEXT("after one full L L H L string: posture %.0f of %.0f, open to a finisher %s"),
					E->GetPosture(), E->MaxPosture, E->IsOpenToFinisher() ? TEXT("YES") : TEXT("no")));
			Mark = FVector::ZeroVector;
			EnterStage(EStage::HeavyString);
		}
		break;

	case EStage::HeavyString:
		if (Step == 0)
		{
			if (T < 2.0) { break; } // let the enemy recover from the finisher stagger
			E->ResetForTest(); E->CurrentHP = 1000.f;
			PlaceEnemyInFront(E, 160.f);
			FacePlayerToward(E->GetActorLocation());
			EnemyHPBefore = E->CurrentHP;
			HistoryBefore = C->GetStepHistory().Num();
			P->DoHeavyAttackStart(); P->DoHeavyAttackEnd(); // tap: resolves to Heavy at the first charge check
			Step = 1;
		}
		else if (Step == 1 && bNewStep && CurStep == TEXT("Heavy")) { P->DoHeavyAttackStart(); P->DoHeavyAttackEnd(); Step = 2; }
		else if (Step == 2 && bNewStep && CurStep == TEXT("Cleave")) { P->DoHeavyAttackStart(); P->DoHeavyAttackEnd(); Step = 3; }
		else if ((Step >= 1 && T > 1.5 && PlayerIdle()) || T > 10.0)
		{
			const TArray<FName>& H = C->GetStepHistory();
			FString Seq;
			for (int32 i = HistoryBefore; i < H.Num(); ++i) { Seq += H[i].ToString() + TEXT(" "); }
			const float Dmg = EnemyHPBefore - E->CurrentHP;
			const float Full = FullStringDamage({ TEXT("Heavy"), TEXT("Cleave"), TEXT("Earthshaker") });
			Record(TEXT("HeavyString"), Seq.Contains(TEXT("Heavy Cleave Earthshaker")) && Dmg + 0.5f >= Full,
				FString::Printf(TEXT("steps [%s] enemy damage %.0f (all landed = %.0f+)"), *Seq.TrimEnd(), Dmg, Full));
			EnterStage(EStage::Charged);
		}
		break;

	case EStage::Charged:
		if (Step == 0)
		{
			if (T < 2.0) { break; } // let the enemy recover from the stagger
			E->ResetForTest(); E->CurrentHP = 1000.f;
			PlaceEnemyInFront(E, 160.f);
			FacePlayerToward(E->GetActorLocation());
			EnemyHPBefore = E->CurrentHP;
			StaggersBefore = E->GetStaggerCount();
			HistoryBefore = C->GetStepHistory().Num();
			P->DoHeavyAttackStart();
			Step = 1;
		}
		else if (Step == 1 && T > 3.3) // held ~1.3 s: through at least one charge loop
		{
			PlaceEnemyInFront(E, 160.f);
			FacePlayerToward(E->GetActorLocation());
			E->StartGuard(); // guard is up when the charged swing lands
			P->DoHeavyAttackEnd();
			bSawFinisherOpen = false;
			Step = 2;
		}
		else if (Step == 2 && ((T > 4.0 && PlayerIdle()) || T > 8.0))
		{
			const TArray<FName>& H = C->GetStepHistory();
			const bool bCharged = H.Num() > HistoryBefore && H.Last() == TEXT("ChargedHeavy");
			const int32 Staggers = E->GetStaggerCount() - StaggersBefore;
			Record(TEXT("ChargedGuardBrk"), bCharged && Staggers > 0 && !E->IsGuarding(),
				FString::Printf(TEXT("last step %s, enemy damage %.1f (guarding, x0.6), staggers %d"),
					H.Num() ? *H.Last().ToString() : TEXT("-"), EnemyHPBefore - E->CurrentHP, Staggers));
			Record(TEXT("GuardBrkOpens"), bSawFinisherOpen, FString::Printf(TEXT("breaking the guard left the enemy open to a finisher: %s"),
				bSawFinisherOpen ? TEXT("yes") : TEXT("NO")));
			EnterStage(EStage::Block);
		}
		else if (Step == 2)
		{
			bSawFinisherOpen |= E->IsOpenToFinisher();
		}
		break;

	case EStage::Block:
		if (Step == 0)
		{
			if (T < 1.5) { break; }
			E->ResetForTest(); E->CurrentHP = 1000.f;
			PlaceEnemyInFront(E, 160.f);
			FacePlayerToward(E->GetActorLocation());
			C->ResetCombat();
			P->DoBlockStart();
			Step = 1;
		}
		else if (Step == 1 && T > 2.1)
		{
			PlaceEnemyInFront(E, 160.f); // defence stages test the player's rules, so the attacker is always in front
			PlayerHPBefore = C->GetHP();
			const ENagaraHitResult R = E->DeliverSwingTo(P, false);
			const float Dmg = PlayerHPBefore - C->GetHP();
			Record(TEXT("Block"), R == ENagaraHitResult::Blocked && FMath::IsNearlyEqual(Dmg, E->SwingDamage * C->Defense.BlockDamageMultiplier, 0.01f),
				FString::Printf(TEXT("%s, damage %.1f of %.0f"), *UEnum::GetValueAsString(R), Dmg, E->SwingDamage));
			P->DoBlockEnd();
			EnterStage(EStage::PerfectBlock);
		}
		break;

	case EStage::PerfectBlock:
		if (Step == 0 && T > 0.3)
		{
			StaggersBefore = E->GetStaggerCount();
			P->DoBlockStart();
			Step = 1;
			StageStart = GetWorld()->GetTimeSeconds();
		}
		else if (Step == 1 && T > 0.05)
		{
			PlaceEnemyInFront(E, 160.f); // defence stages test the player's rules, so the attacker is always in front
			PlayerHPBefore = C->GetHP();
			const ENagaraHitResult R = E->DeliverSwingTo(P, false);
			const float Dmg = PlayerHPBefore - C->GetHP();
			const bool bStag = E->GetStaggerCount() > StaggersBefore;
			Record(TEXT("PerfectBlock"), R == ENagaraHitResult::PerfectBlocked && Dmg == 0.f && bStag,
				FString::Printf(TEXT("%s, damage %.1f, attacker staggered %s"), *UEnum::GetValueAsString(R), Dmg, bStag ? TEXT("yes") : TEXT("no")));
			EnterStage(EStage::GuardBreak);
		}
		break;

	case EStage::GuardBreak:
		if (Step == 0 && T > 0.6) // block still held, past the perfect window
		{
			PlaceEnemyInFront(E, 160.f); // defence stages test the player's rules, so the attacker is always in front
			PlayerHPBefore = C->GetHP();
			const ENagaraHitResult R = E->DeliverSwingTo(P, true);
			const float Dmg = PlayerHPBefore - C->GetHP();
			const bool bStag = C->GetState() == ENagaraCombatState::Staggered;
			Record(TEXT("GuardBreak"), R == ENagaraHitResult::GuardBroken && bStag && Dmg > 0.f,
				FString::Printf(TEXT("%s, damage %.1f, player staggered %s"), *UEnum::GetValueAsString(R), Dmg, bStag ? TEXT("yes") : TEXT("no")));
			P->DoBlockEnd();
			Step = 1;
		}
		else if (Step == 1 && PlayerIdle())
		{
			EnterStage(EStage::Dodge);
		}
		else if (T > 5.0)
		{
			EnterStage(EStage::Dodge);
		}
		break;

	case EStage::Dodge:
		if (Step == 0 && T > 0.3)
		{
			E->ResetForTest(); E->CurrentHP = 1000.f;
			PlaceEnemyInFront(E, 160.f);
			FacePlayerToward(E->GetActorLocation());
			C->ResetCombat();
			Mark = P->GetActorLocation();
			P->DoDodge();
			Step = 1;
			StageStart = GetWorld()->GetTimeSeconds();
		}
		else if (Step == 1 && T > 0.12)
		{
			PlaceEnemyInFront(E, 160.f); // defence stages test the player's rules, so the attacker is always in front
			PlayerHPBefore = C->GetHP();
			const ENagaraHitResult R = E->DeliverSwingTo(P, true); // even a guard-break swing is dodged
			Rows.Add({ TEXT("_dodge_result"), R == ENagaraHitResult::Dodged && C->GetHP() == PlayerHPBefore, UEnum::GetValueAsString(R) });
			Step = 2;
		}
		else if (Step == 2 && T > 0.7)
		{
			const FRow Hit = Rows.Pop();
			const float Moved = FVector::Dist2D(Mark, P->GetActorLocation());
			Record(TEXT("Dodge"), Hit.bPass && Moved > 120.f,
				FString::Printf(TEXT("%s during i-frames, damage %.0f, moved %.0f cm"), *Hit.Detail, PlayerHPBefore - C->GetHP(), Moved));
			Mark = FVector::ZeroVector;
			EnterStage(EStage::Breath);
		}
		break;

	case EStage::Breath:
		// Breath (dodge and sprint only): four dodges back to back, then refused; the refill; attacks still work at zero
		if (Step == 0 && T > 0.3)
		{
			E->ResetForTest(); E->CurrentHP = 1000.f;
			PlaceEnemyInFront(E, 160.f);
			FacePlayerToward(E->GetActorLocation());
			C->ResetCombat();
			Record(TEXT("BreathFull"), C->GetBreath() >= C->GetMaxBreath() - 0.01f && !C->IsBreathEmpty(),
				FString::Printf(TEXT("%.0f of %.0f after a reset"), C->GetBreath(), C->GetMaxBreath()));
			BreathDodgeCount = 0;
			bBreathWasDodging = false;
			Step = 1;
			StageStart = GetWorld()->GetTimeSeconds();
		}
		else if (Step == 1)
		{
			// press dodge every frame; the cooldown and the Breath decide which presses count (one dodge = one entry into Dodging)
			const bool bDodging = C->GetState() == ENagaraCombatState::Dodging;
			if (bDodging && !bBreathWasDodging) { ++BreathDodgeCount; }
			bBreathWasDodging = bDodging;
			if (BreathDodgeCount >= 4 && !bDodging)
			{
				Record(TEXT("BreathDodges"), BreathDodgeCount == 4 && !C->HasBreathForDodge(),
					FString::Printf(TEXT("%d dodges in a row, %.0f Breath left (a dodge costs %.0f)"), BreathDodgeCount, C->GetBreath(), C->GetBreathDodgeCost()));
				BreathRefusalsBefore = C->GetBreathRefusals();
				Step = 2;
				StageStart = GetWorld()->GetTimeSeconds();
			}
			else if (T > 6.0)
			{
				Record(TEXT("BreathDodges"), false, FString::Printf(TEXT("only %d dodges in 6 s"), BreathDodgeCount));
				EnterStage(EStage::PlainHit);
			}
			else if (!bDodging && BreathDodgeCount < 4)
			{
				P->DoDodge();
			}
		}
		else if (Step == 2)
		{
			// the fifth press (once the dodge cooldown is over) must be refused for lack of Breath
			P->DoDodge();
			if (C->GetBreathRefusals() > BreathRefusalsBefore)
			{
				Record(TEXT("BreathRefused"), C->GetState() != ENagaraCombatState::Dodging,
					FString::Printf(TEXT("fifth dodge refused with %.0f Breath"), C->GetBreath()));
				Step = 3;
				StageStart = GetWorld()->GetTimeSeconds();
			}
			else if (T > 2.0)
			{
				Record(TEXT("BreathRefused"), false, FString::Printf(TEXT("no refusal in 2 s (state %s, Breath %.0f)"),
					*UEnum::GetValueAsString(C->GetState()), C->GetBreath()));
				EnterStage(EStage::PlainHit);
			}
		}
		else if (Step == 3)
		{
			if (C->GetBreath() >= C->GetMaxBreath() - 0.01f)
			{
				Record(TEXT("BreathRegen"), T < 4.0, FString::Printf(TEXT("refilled in %.1f s (35 per second after 0.6 s)"), T));
				Step = 4;
				StageStart = GetWorld()->GetTimeSeconds();
			}
			else if (T > 5.0)
			{
				Record(TEXT("BreathRegen"), false, FString::Printf(TEXT("only %.0f of %.0f after 5 s"), C->GetBreath(), C->GetMaxBreath()));
				EnterStage(EStage::PlainHit);
			}
		}
		else if (Step == 4 && PlayerIdle())
		{
			// out of Breath (as a sprint running dry would leave it): no dodge, but the sword still swings
			C->DrainSprintBreath(1000.f);
			BreathRefusalsBefore = C->GetBreathRefusals();
			P->DoDodge();
			Record(TEXT("BreathEmpty"), C->IsBreathEmpty() && C->GetState() != ENagaraCombatState::Dodging && C->GetBreathRefusals() == BreathRefusalsBefore + 1,
				FString::Printf(TEXT("Breath %.0f, empty %s, state %s"), C->GetBreath(), C->IsBreathEmpty() ? TEXT("yes") : TEXT("no"), *UEnum::GetValueAsString(C->GetState())));
			PlaceEnemyInFront(E, 160.f);
			FacePlayerToward(E->GetActorLocation());
			EnemyHPBefore = E->CurrentHP;
			HistoryBefore = C->GetStepHistory().Num();
			BreathAtSwing = C->GetBreath();
			P->DoLightAttack();
			Step = 5;
			StageStart = GetWorld()->GetTimeSeconds();
		}
		else if (Step == 5 && ((T > 0.6 && PlayerIdle()) || T > 3.0))
		{
			const float Dmg = EnemyHPBefore - E->CurrentHP;
			Record(TEXT("BreathAttackAtZero"), BreathAtSwing < 1.f && C->GetStepHistory().Num() > HistoryBefore && Dmg > 0.f,
				FString::Printf(TEXT("swung at %.0f Breath, %d new step(s), enemy damage %.0f"), BreathAtSwing, C->GetStepHistory().Num() - HistoryBefore, Dmg));
			EnterStage(EStage::PlainHit);
		}
		else if (Step == 4 && T > 4.0)
		{
			Record(TEXT("BreathEmpty"), false, TEXT("hero never went idle"));
			EnterStage(EStage::PlainHit);
		}
		break;

	case EStage::PlainHit:
		if (Step == 0 && T > 0.3 && PlayerIdle())
		{
			PlaceEnemyInFront(E, 160.f);
			PlaceEnemyInFront(E, 160.f); // defence stages test the player's rules, so the attacker is always in front
			PlayerHPBefore = C->GetHP();
			const ENagaraHitResult R = E->DeliverSwingTo(P, false);
			const float Dmg = PlayerHPBefore - C->GetHP();
			Record(TEXT("UnblockedHit"), R == ENagaraHitResult::Hit && FMath::IsNearlyEqual(Dmg, E->SwingDamage) && C->GetState() == ENagaraCombatState::Staggered,
				FString::Printf(TEXT("%s, damage %.0f, player state %s"), *UEnum::GetValueAsString(R), Dmg, *UEnum::GetValueAsString(C->GetState())));
			Step = 1;
		}
		else if ((Step == 1 && T > 1.0 && PlayerIdle()) || T > 4.0)
		{
			EnterStage(EStage::HitReacts);
		}
		break;

	case EStage::HitReacts:
		// 2026-11-30 (owner: stronger impact reactions): a blow from behind plays the back reaction, and a heavy stagger knocks
		// the enemy back a step. Checked on the reaction montage really playing and on the distance moved, not on a flag.
		// Watch it fail: -NagaraHeavyStumble=0, or a Raider without BackHitReact.
		if (Step == 0 && T > 0.3 && PlayerIdle())
		{
			C->ResetCombat();
			E->ResetForTest(); E->CurrentHP = 1000.f;
			float StumbleOverride = -1.f;
			if (FParse::Value(FCommandLine::Get(), TEXT("NagaraHeavyStumble="), StumbleOverride) && StumbleOverride >= 0.f)
			{
				E->HeavyStumble = StumbleOverride;
			}
			PlaceEnemyInFront(E, 200.f);
			const FVector ToHero = (P->GetActorLocation() - E->GetActorLocation()).GetSafeNormal2D();
			E->SetActorRotation(FRotator(0.f, (-ToHero).Rotation().Yaw, 0.f));     // turned away: the blow lands from behind
			FNagaraHit Back;
			Back.Origin = P->GetActorLocation();
			Back.ImpactPoint = E->GetActorLocation();
			Back.Damage = 5.f;
			Back.PoiseDamage = 4.f;                                                    // a light hit: no stagger
			// the dummy is passive (its AI locked), and a locked enemy never flinches on a light hit: wake it for the blow,
			// which lands in the same frame, before its AI can act
			E->SetPassive(false);
			E->ReceiveCombatHit(Back);
			const bool bBack = E->IsPlayingReact(E->BackHitReact);
			E->SetPassive(true);
			Record(TEXT("BackHitReact"), bBack, FString::Printf(TEXT("a light hit from behind plays the back reaction: %s (clip %s)"),
				bBack ? TEXT("yes") : TEXT("no"), E->BackHitReact ? *E->BackHitReact->GetName() : TEXT("not set")));
			Step = 1;
		}
		else if (Step == 1 && T > 0.55)
		{
			Screenshot(TEXT("HitReactBack"));                                          // mid-reaction, for a look
			Step = 2;
		}
		else if (Step == 2 && T > 1.4)
		{
			E->ResetForTest(); E->CurrentHP = 1000.f;
			PlaceEnemyInFront(E, 200.f);                                               // facing the hero again
			EnemyStartLocation = E->GetActorLocation();
			FNagaraHit Heavy;
			Heavy.Origin = P->GetActorLocation();
			Heavy.ImpactPoint = E->GetActorLocation();
			Heavy.Damage = 5.f;
			Heavy.PoiseDamage = 999.f;                                                 // breaks poise: a heavy stagger
			Heavy.Knockback = 0.f;                                                     // so any push is the stumble alone
			E->ReceiveCombatHit(Heavy);
			bHeavyReactSeen = E->IsPlayingReact(E->HeavyHitReact);
			Step = 3;
		}
		else if (Step == 3 && T > 1.65)
		{
			Screenshot(TEXT("HitReactHeavy"));
			Step = 4;
		}
		else if (Step == 4 && T > 2.6)
		{
			const float Moved = FVector::Dist2D(E->GetActorLocation(), EnemyStartLocation);
			Record(TEXT("HeavyStumble"), bHeavyReactSeen && Moved > 40.f, FString::Printf(TEXT("heavy reaction playing %s, pushed back %.0f cm (need 40; stumble %.0f cm/s)"),
				bHeavyReactSeen ? TEXT("yes") : TEXT("no"), Moved, E->HeavyStumble));
			E->ResetForTest();
			EnterStage(EStage::Riposte);
		}
		else if (Step == 0 && T > 5.0)
		{
			Record(TEXT("HeavyStumble"), false, TEXT("the stage never ran: the player did not go idle"));
			EnterStage(EStage::Riposte);
		}
		break;

	case EStage::Riposte:
		// 2026-11-29: a perfect block now opens the enemy to a finisher, so LMB after it is the finisher (a souls-like riposte
		// that kills a normal enemy), not the old Riposte step; the Riposte step is left for an attacker out of finisher reach
		if (Step == 0 && T > 0.3 && PlayerIdle())
		{
			C->ResetCombat();
			E->ResetForTest(); E->CurrentHP = 1000.f;
			ANagaraEnemy* V = SpawnVictim(160.f);
			if (!V)
			{
				Record(TEXT("ParryFinisher"), false, TEXT("could not spawn the victim"));
				EnterStage(EStage::PostureFinisher);
				break;
			}
			FacePlayerToward(V->GetActorLocation());
			// the test dummy stands to the side: a second attacker that must not be able to hurt the hero mid-finisher
			const FVector Right = P->GetActorRightVector().GetSafeNormal2D();
			E->SetActorLocation(P->GetActorLocation() + Right * 220.f + FVector(0, 0, 5.f), false, nullptr, ETeleportType::TeleportPhysics);
			HistoryBefore = C->GetStepHistory().Num();
			PlayerHPBefore = C->GetHP();
			P->DoBlockStart();
			const ENagaraHitResult R = V->DeliverSwingTo(P, false); // perfect block: the victim staggers, open to a finisher
			const bool bOpen = V->IsOpenToFinisher();
			P->DoLightAttack();
			P->DoBlockEnd();
			bParryOk = R == ENagaraHitResult::PerfectBlocked && bOpen;
			ParryDetail = FString::Printf(TEXT("%s, victim open %s"), *UEnum::GetValueAsString(R), bOpen ? TEXT("yes") : TEXT("NO"));
			bSawImpactFrame = false;
			bIFrameTested = false;
			Step = 2;
			StageStart = GetWorld()->GetTimeSeconds();
		}
		else if (Step == 2)
		{
			if (P->IsImpactFrameOn() && !bSawImpactFrame)
			{
				Screenshot(TEXT("ImpactFrame"));
			}
			bSawImpactFrame |= P->IsImpactFrameOn();
			if (!bIFrameTested && T > 0.15 && C->IsFinishing())
			{
				bIFrameTested = true;
				const float Before = C->GetHP();
				const ENagaraHitResult R2 = E->DeliverSwingTo(P, true); // even a guard-break swing from the side
				Record(TEXT("FinisherIFrames"), R2 == ENagaraHitResult::Dodged && C->GetHP() == Before,
					FString::Printf(TEXT("a second enemy's swing mid-finisher: %s, damage %.0f"), *UEnum::GetValueAsString(R2), Before - C->GetHP()));
			}
			if ((T > 1.0 && PlayerIdle()) || T > 5.0)
			{
				const ANagaraEnemy* V = Victim.Get();
				const TArray<FName>& H = C->GetStepHistory();
				const FName First = H.Num() > HistoryBefore ? H[HistoryBefore] : NAME_None;
				const bool bDead = !V || !V->IsCombatAlive();
				Record(TEXT("ParryFinisher"), bParryOk && First == TEXT("Execution") && bDead && C->GetHP() == PlayerHPBefore,
					FString::Printf(TEXT("%s, then LMB -> %s, victim %s, hero damage %.0f"), *ParryDetail, *First.ToString(),
						bDead ? TEXT("killed") : TEXT("ALIVE"), PlayerHPBefore - C->GetHP()));
				if (!bIFrameTested)
				{
					Record(TEXT("FinisherIFrames"), false, TEXT("the finisher never started, nothing to test"));
				}
				// the effect itself: the camera's colour went to black and white while the blow landed
				Record(TEXT("ImpactFrame"), bSawImpactFrame, FString::Printf(TEXT("black-and-white impact frame on screen: %s"), bSawImpactFrame ? TEXT("yes") : TEXT("NO")));
				EnterStage(EStage::PostureFinisher);
			}
		}
		break;

	case EStage::PostureFinisher: // heavy swings fill the posture meter; a full meter opens a finisher (more than one string's worth)
		if (Step == 0 && T > 2.0 && PlayerIdle())
		{
			C->ResetCombat();
			E->ResetForTest(); E->CurrentHP = 1000.f;
			E->SetActorLocation(StartLocation - StartForward * 600.f + FVector(0, 0, 5.f), false, nullptr, ETeleportType::TeleportPhysics); // out of the way
			P->SetActorLocation(StartLocation, false, nullptr, ETeleportType::TeleportPhysics);
			FacePlayerToward(StartLocation + StartForward * 100.f);
			ANagaraEnemy* V = SpawnVictim(160.f);
			if (!V)
			{
				Record(TEXT("PostureFinisher"), false, TEXT("could not spawn the victim"));
				EnterStage(EStage::Astra);
				break;
			}
			// an elite's health (NagaraMapGenerator: 220 at difficulty 1): normal raiders (85-150) usually die before their posture breaks
			V->ConfigureStats(220.f, V->SwingDamage, V->ChargedSwingDamage);
			SwingCount = 0;
			Step = 1;
			StageStart = GetWorld()->GetTimeSeconds();
		}
		else if (Step == 1 && (T > 0.2) && PlayerIdle())
		{
			ANagaraEnemy* V = Victim.Get();
			if (V && V->IsOpenToFinisher())
			{
				Screenshot(TEXT("FinisherMark")); // the HUD's finisher mark over the open enemy
				Step = 3;
				StageStart = GetWorld()->GetTimeSeconds();
			}
			else if (!V || SwingCount >= 10)
			{
				Record(TEXT("PostureFinisher"), false, FString::Printf(TEXT("posture never broke after %d heavy swings (posture %.0f, victim %s, HP %.0f)"),
					SwingCount, V ? V->GetPosture() : -1.f, V && V->IsCombatAlive() ? TEXT("alive") : TEXT("DEAD"), V ? V->CurrentHP : 0.f));
				EnterStage(EStage::Astra);
			}
			else
			{
				PlaceEnemyInFront(V, 160.f); // knockback pushed it away
				FacePlayerToward(V->GetActorLocation());
				C->DebugStartStep(TEXT("Heavy"));
				++SwingCount;
				StageStart = GetWorld()->GetTimeSeconds();
			}
		}
		else if (Step == 3 && T > 0.25)
		{
			ANagaraEnemy* V = Victim.Get();
			HistoryBefore = C->GetStepHistory().Num();
			PlayerHPBefore = C->GetHP();
			if (V)
			{
				FacePlayerToward(V->GetActorLocation());
			}
			P->DoLightAttack();
			Step = 2;
			StageStart = GetWorld()->GetTimeSeconds();
		}
		else if (Step == 2 && ((T > 1.0 && PlayerIdle()) || T > 5.0))
		{
			const ANagaraEnemy* V = Victim.Get();
			const TArray<FName>& H = C->GetStepHistory();
			const FName First = H.Num() > HistoryBefore ? H[HistoryBefore] : NAME_None;
			const bool bDead = !V || !V->IsCombatAlive();
			// a heavy is 20 posture: the meter needs 5, more than one L L H L string's 76
			Record(TEXT("PostureFinisher"), First == TEXT("Execution") && bDead && SwingCount >= 4,
				FString::Printf(TEXT("posture broke after %d heavy swings, then LMB -> %s, victim %s"), SwingCount, *First.ToString(),
					bDead ? TEXT("killed") : TEXT("ALIVE")));
			if (ANagaraEnemy* Gone = Victim.Get()) { Gone->Destroy(); }
			EnterStage(EStage::Astra);
		}
		break;

	case EStage::Astra: // 1. Vajra Breaker: cone shockwave, damage, launch, props fly
		if (Step == 0)
		{
			C->ResetCombat();
			FVector Spot = StartLocation;
			if (AstraProps.Num() > 0)
			{
				FVector Sum = FVector::ZeroVector;
				for (const FTransform& H : PropHome) { Sum += H.GetLocation(); }
				Spot = Sum / AstraProps.Num();
				Spot.Z = StartLocation.Z;
			}
			P->SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
			PrepareAstra(220.f);
			Step = 1;
		}
		else if (Step == 1 && T > 0.5)
		{
			P->DoAstraSlot(0);
			Step = 2;
		}
		else if (Step == 2 && T > 1.0)
		{
			Screenshot(TEXT("Astra_VajraBreaker"));
			Step = 3;
		}
		else if (Step == 3 && T > 2.8)
		{
			const int32 Moved = CountMovedProps();
			const float Dmg = EnemyHPBefore - E->CurrentHP;
			const float Want = ExpectedAstraDamage(0, false);
			const float Push = FVector::Dist2D(Mark, E->GetActorLocation());
			const bool bProps = AstraProps.Num() == 0 || Moved >= 1; // a forward cone: the props ring is all around the player
			const float CD = C->GetAstraSlotCooldown(ENagaraAstraType::VajraBreaker);
			Record(TEXT("AstraBreaker"), FMath::IsNearlyEqual(Dmg, Want, 0.5f) && Push > 100.f && bProps && CD > 0.f,
				FString::Printf(TEXT("enemy damage %.1f (want %.1f), pushed %.0f cm, props moved %d/%d, cooldown %.1fs"),
					Dmg, Want, Push, Moved, AstraProps.Num(), CD));
			EnterStage(EStage::AstraSerpent);
		}
		break;

	case EStage::AstraSerpent: // 2. Serpent's Reach: long piercing crescent that knocks sideways
		if (Step == 0 && T > 0.3)
		{
			PrepareAstra(450.f);
			Step = 1;
		}
		else if (Step == 1 && T > 0.8)
		{
			P->DoAstraSlot(1);
			Step = 2;
		}
		else if (Step == 2 && T > 1.2)
		{
			Screenshot(TEXT("Astra_SerpentsReach"));
			Step = 3;
		}
		else if (Step == 3 && T > 2.8)
		{
			const float Dmg = EnemyHPBefore - E->CurrentHP;
			const float Want = ExpectedAstraDamage(1, false);
			const FVector Delta = E->GetActorLocation() - Mark;
			const float Side = FMath::Abs(FVector::DotProduct(Delta, P->GetActorRightVector()));
			Record(TEXT("AstraSerpent"), FMath::IsNearlyEqual(Dmg, Want, 0.5f) && Side > 60.f,
				FString::Printf(TEXT("enemy damage %.1f (want %.1f), sideways push %.0f cm, total %.0f cm; enemy %.0f cm away, %.0f cm higher, %.0f deg off the hero's facing"),
					Dmg, Want, Side, Delta.Size2D(), FVector::Dist2D(Mark, P->GetActorLocation()), Mark.Z - P->GetActorLocation().Z,
					FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct((Mark - P->GetActorLocation()).GetSafeNormal2D(), P->GetActorForwardVector())))));
			EnterStage(EStage::AstraBastion);
		}
		break;

	case EStage::AstraBastion: // 3. Divine Bastion: the dome soaks a hit that would otherwise land in full
		if (Step == 0 && T > 0.3)
		{
			PrepareAstra(300.f);
			P->DoAstraSlot(2);
			Step = 1;
		}
		else if (Step == 1 && T > 1.2)
		{
			Screenshot(TEXT("Astra_DivineBastion"));
			PlaceEnemyInFront(E, 160.f);
			BarrierBefore = C->GetBarrierHP();
			const bool bUp = C->IsBarrierActive();
			PlayerHPBefore = C->GetHP();
			const ENagaraHitResult R = E->DeliverSwingTo(P, false);
			const float Dmg = PlayerHPBefore - C->GetHP();
			Record(TEXT("AstraBastion"), bUp && Dmg < E->SwingDamage * 0.5f && C->GetBarrierHP() < BarrierBefore,
				FString::Printf(TEXT("barrier %s, %s, player damage %.1f of %.0f, barrier HP %.0f -> %.0f"),
					bUp ? TEXT("up") : TEXT("DOWN"), *UEnum::GetValueAsString(R), Dmg, E->SwingDamage, BarrierBefore, C->GetBarrierHP()));
			Step = 2;
		}
		else if (Step == 2 && T > 2.0)
		{
			EnterStage(EStage::AstraStorm);
		}
		break;

	case EStage::AstraStorm: // 4. Vajra Storm: hover, slam, shockwave, divine strikes, empowered state
		if (Step == 0 && T > 0.3)
		{
			PrepareAstra(450.f);
			P->DoAstraSlot(3);
			Step = 1;
		}
		else if (Step == 1 && T > 1.6)
		{
			Screenshot(TEXT("Astra_VajraStorm"));
			Step = 2;
		}
		else if (Step == 2 && T > 6.0)
		{
			const float Dmg = EnemyHPBefore - E->CurrentHP;
			const float Want = ExpectedAstraDamage(3, false);
			const float Emp = C->GetEmpoweredRemaining();
			const int32 Moved = CountMovedProps();
			Record(TEXT("AstraStorm"), Dmg + 0.5f >= Want && Emp > 0.f && (AstraProps.Num() == 0 || Moved * 2 >= AstraProps.Num()),
				FString::Printf(TEXT("enemy damage %.1f (shockwave alone %.1f), empowered %.1fs left, props moved %d/%d"),
					Dmg, Want, Emp, Moved, AstraProps.Num()));
			Mark = FVector::ZeroVector;
			C->ResetCombat();
			EnterStage(bAstraOnly ? EStage::Done : EStage::HitTiming);
		}
		break;

	case EStage::HitTiming: // the video's calibration: every swing at a dummy in front and one behind; the blade must land, and only in front
	{
		static const TCHAR* const TimedSteps[] = {
			TEXT("Light1"), TEXT("Light2"), TEXT("Light3"), TEXT("Heavy"), TEXT("Finisher"), TEXT("RisingSlash"),
			TEXT("Skyfall"), TEXT("Cleave"), TEXT("DashStrike"), TEXT("EvasiveSlash"), TEXT("Riposte") };
		constexpr int32 NumTimed = UE_ARRAY_COUNT(TimedSteps);
		const int32 Index = Step / 2;
		if (Index >= NumTimed)
		{
			if (ANagaraEnemy* B = Behind.Get()) { B->Destroy(); }
			C->ResetCombat();
			EnterStage(bHitTimingOnly ? EStage::Done : EStage::Death);
			break;
		}
		if (Step % 2 == 0)
		{
			if (T < 0.4) { break; } // let the last swing's knockback settle
			if (!Behind.IsValid()) { Behind = SpawnEnemy(StartLocation - StartForward * 160.f, true); }
			ANagaraEnemy* B = Behind.Get();
			C->ResetCombat();
			P->SetActorLocation(StartLocation, false, nullptr, ETeleportType::TeleportPhysics);
			P->GetCharacterMovement()->StopMovementImmediately();
			FacePlayerToward(StartLocation + StartForward * 100.f);
			E->ResetForTest(); E->CurrentHP = 1000.f;
			PlaceEnemyInFront(E, 160.f);
			EnemyHPBefore = E->CurrentHP;
			if (B)
			{
				B->ResetForTest(); B->CurrentHP = 1000.f;
				const FVector Loc = StartLocation - StartForward * 160.f + FVector(0, 0, 5.f);
				B->SetActorLocationAndRotation(Loc, FRotator(0.f, StartForward.Rotation().Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
				B->GetCharacterMovement()->StopMovementImmediately();
				BehindHPBefore = B->CurrentHP;
			}
			if (!C->DebugStartStep(TimedSteps[Index]))
			{
				Record(FString::Printf(TEXT("Hit_%s"), TimedSteps[Index]), false, TEXT("could not start the step"));
				Step += 2;
			}
			else
			{
				Step += 1;
			}
			StageStart = GetWorld()->GetTimeSeconds();
		}
		else if ((T > 0.5 && PlayerIdle()) || T > 4.0)
		{
			const FNagaraBladeStats& BS = C->GetBladeStats();
			const ANagaraEnemy* B = Behind.Get();
			const float Front = EnemyHPBefore - E->CurrentHP;
			const float Back = B ? BehindHPBefore - B->CurrentHP : 0.f;
			const bool bBlade = BS.bBladeWindow && BS.Step == FName(TimedSteps[Index]);
			const FString Contact = BS.FirstContactTime >= 0.f ? FString::Printf(TEXT("%.2fs"), BS.FirstContactTime) : FString(TEXT("never"));
			Record(FString::Printf(TEXT("Hit_%s"), TimedSteps[Index]), bBlade && Front > 0.f && Back == 0.f,
				FString::Printf(TEXT("%s: blade contact %s (authored hit %.2fs, window %.2f-%.2fs), tip reach %.0f cm, blade %.0f cm, %d frames %d sweeps; front damage %.0f, behind %.0f"),
					bBlade ? TEXT("blade") : TEXT("OLD SWEEP"), *Contact, BS.HitNotifyTime, BS.WindowStart, BS.WindowEnd,
					BS.MaxTipReach, BS.BladeLength, BS.Samples, BS.Sweeps, Front, Back));
			Step += 1;
			StageStart = GetWorld()->GetTimeSeconds();
		}
		break;
	}

	case EStage::Death:
		if (Step == 0)
		{
			FNagaraHit Kill;
			Kill.Damage = 9999.f;
			Kill.Knockback = 300.f;
			Kill.Instigator = P;
			Kill.Origin = P->GetActorLocation();
			E->ReceiveCombatHit(Kill);
			Step = 1;
		}
		else if (Step == 1 && T > 0.5)
		{
			const UNagaraPhysicsSubsystem* Phys = GetWorld()->GetSubsystem<UNagaraPhysicsSubsystem>();
			const int32 Ragdolls = Phys ? Phys->GetStats().ActiveRagdolls : -1;
			const IConsoleVariable* Cap = IConsoleManager::Get().FindConsoleVariable(TEXT("nagara.Physics.MaxRagdolls"));
			const int32 MaxRag = Cap ? Cap->GetInt() : 4;
			Record(TEXT("DeathRagdoll"), !E->IsCombatAlive() && E->GetMesh()->IsSimulatingPhysics() && Ragdolls >= 1 && Ragdolls <= MaxRag,
				FString::Printf(TEXT("enemy dead, ragdoll simulating, budget ragdolls %d / cap %d"), Ragdolls, MaxRag));
			EnterStage(EStage::AIFight);
		}
		break;

	case EStage::AIFight:
		if (Step == 0)
		{
			C->ResetCombat();
			P->SetActorLocation(StartLocation, false, nullptr, ETeleportType::TeleportPhysics);
			FacePlayerToward(StartLocation + StartForward * 100.f);
			Fighter = SpawnEnemy(StartLocation + StartForward * 800.f, false);
			if (Fighter.IsValid())
			{
				Mark = Fighter->GetActorLocation();
			}
			PlayerHPBefore = C->GetHP();
			Step = 1;
		}
		else if (Step == 1)
		{
			const bool bHurt = C->GetHP() < PlayerHPBefore || C->GetState() == ENagaraCombatState::Dead;
			if (Fighter.IsValid())
			{
				ClosestFighter = FMath::Min(ClosestFighter, float(FVector::Dist2D(P->GetActorLocation(), Fighter->GetActorLocation())));
			}
			if (bHurt || T > 30.0)
			{
				const float Approach = Fighter.IsValid() ? FVector::Dist2D(Mark, Fighter->GetActorLocation()) : 0.f;
				Record(TEXT("EnemyAI"), bHurt && Approach > 200.f,
					FString::Printf(TEXT("enemy walked %.0f cm, came within %.0f cm and %s the player after %.1fs (player HP %.0f)"),
						Approach, ClosestFighter, bHurt ? TEXT("hit") : TEXT("did NOT hit"), T, C->GetHP()));
				Screenshot(TEXT("EnemyAI"));
				EnterStage(EStage::CrowdFinisher);
			}
		}
		break;

	case EStage::CrowdFinisher:
		// 2026-11-30: the finisher entry left one case untested: an execution while other raiders are awake and attacking on
		// their own AI (FinisherIFrames tests one scripted swing). The hero must take no damage while the execution runs, the
		// victim must die, and the AI must still land a hit afterwards ("enemies must also act").
		if (Step == 0 && T > 1.0)
		{
			C->ResetCombat();
			P->SetActorLocation(StartLocation, false, nullptr, ETeleportType::TeleportPhysics);
			FacePlayerToward(StartLocation + StartForward * 100.f);
			ANagaraEnemy* V = SpawnVictim(160.f);
			const FVector Right = FVector::CrossProduct(FVector::UpVector, StartForward).GetSafeNormal();
			if (Fighter.IsValid() && Fighter->IsCombatAlive())
			{
				Fighter->SetActorLocation(StartLocation + Right * 150.f + FVector(0, 0, 5.f), false, nullptr, ETeleportType::TeleportPhysics);
			}
			else
			{
				Fighter = SpawnEnemy(StartLocation + Right * 150.f, false);
			}
			Crowd2 = SpawnEnemy(StartLocation - Right * 150.f - StartForward * 60.f, false);
			if (!V || !Fighter.IsValid() || !Crowd2.IsValid())
			{
				Record(TEXT("CrowdFinisher"), false, TEXT("could not spawn the victim and two awake attackers"));
				EnterStage(EStage::Done);
				break;
			}
			bCrowdFinisherSeen = false;
			Step = 1;
		}
		// the attackers have had about a second to engage and wind up; a hero still reeling from a hit cannot act, so wait that out
		else if (Step == 1 && T > 1.9 && (PlayerIdle() || T > 5.0))
		{
			if (ANagaraEnemy* V = Victim.Get())
			{
				V->OpenToFinisher(3.f);
				FacePlayerToward(V->GetActorLocation());
			}
			HistoryBefore = C->GetStepHistory().Num();
			PlayerHPBefore = C->GetHP();
			P->DoLightAttack();
			Step = 2;
		}
		else if (Step == 2)
		{
			if (C->IsFinishing())
			{
				bCrowdFinisherSeen = true;
			}
			else if (bCrowdFinisherSeen || T > 8.0)
			{
				// the execution is over (or never ran): judge it, then give the AI ten seconds to hit
				CrowdHPAtFinisherEnd = C->GetHP();
				const TArray<FName>& H = C->GetStepHistory();
				const FName First = H.Num() > HistoryBefore ? H[HistoryBefore] : NAME_None;
				const ANagaraEnemy* V = Victim.Get();
				const bool bDead = !V || !V->IsCombatAlive();
				Record(TEXT("CrowdFinisher"), bCrowdFinisherSeen && First == TEXT("Execution") && bDead && CrowdHPAtFinisherEnd >= PlayerHPBefore,
					FString::Printf(TEXT("with two awake raiders beside the hero: LMB -> %s, victim %s, hero HP %.0f -> %.0f during the execution"),
						*First.ToString(), bDead ? TEXT("killed") : TEXT("ALIVE"), PlayerHPBefore, CrowdHPAtFinisherEnd));
				Screenshot(TEXT("CrowdFinisher"));
				Step = 3;
				StageStart = GetWorld()->GetTimeSeconds();
			}
		}
		else if (Step == 3)
		{
			const bool bHit = C->GetHP() < CrowdHPAtFinisherEnd || C->GetState() == ENagaraCombatState::Dead;
			if (bHit || T > 10.0)
			{
				Record(TEXT("CrowdResumes"), bHit, FString::Printf(TEXT("after the execution the raiders %s the hero within %.1f s (limit 10)"),
					bHit ? TEXT("hit") : TEXT("did NOT hit"), T));
				if (ANagaraEnemy* A = Crowd2.Get()) { A->Destroy(); }
				EnterStage(EStage::LockShare);
			}
		}
		break;

	case EStage::LockShare:
	{
		// M2 step 1 (2026-12-09): hard target lock (acquire, hold while the target runs across the arena at 9 m/s, face on attack,
		// release on toggle, on range, on death) and the per-class finisher share (a warden survives with half its health; a normal
		// enemy still dies). Measured on the screen position of the chest and on the elite's health, not on flags.
		// Watch it fail: -NagaraLockRange=0 (lock breaks at once), -NagaraEliteShare=1 (warden dies to the finisher).
		ANagaraEnemy* L = LockElite.Get();
		auto Next = [this](int32 S) { Step = S; StageStart = GetWorld()->GetTimeSeconds(); };
		const FVector Right = FVector::CrossProduct(FVector::UpVector, StartForward).GetSafeNormal();
		if (Step == 0 && T > 0.5)
		{
			for (ANagaraEnemy* X : { Fighter.Get(), Crowd2.Get(), Victim.Get() }) { if (X) { X->Destroy(); } }
			C->ResetCombat();
			P->SetActorLocation(StartLocation, false, nullptr, ETeleportType::TeleportPhysics);
			P->GetCharacterMovement()->StopMovementImmediately();
			FacePlayerToward(StartLocation + StartForward * 100.f);
			float RangeOverride = -1.f;
			if (FParse::Value(FCommandLine::Get(), TEXT("NagaraLockRange="), RangeOverride)) { C->HardLockMaxRange = RangeOverride; }
			LockElite = SpawnEnemy(StartLocation + StartForward * 800.f, true);
			L = LockElite.Get();
			if (!L)
			{
				Record(TEXT("LockAcquire"), false, TEXT("could not spawn the elite"));
				EnterStage(EStage::Done);
				break;
			}
			L->ConfigureStats(220.f, L->SwingDamage, L->ChargedSwingDamage);   // a warden's health, as the generators set it
			L->ApplyEliteTuning();                                              // the one warden path every spawner uses
			float ShareOverride = -1.f;
			if (FParse::Value(FCommandLine::Get(), TEXT("NagaraEliteShare="), ShareOverride)) { L->FinisherHealthShare = ShareOverride; }
			L->SetActorLocation(StartLocation + StartForward * 800.f + FVector(0, 0, 5.f), false, nullptr, ETeleportType::TeleportPhysics);
			const bool bOn = C->ToggleHardLock();
			Record(TEXT("LockAcquire"), bOn && C->GetHardLockTarget() == L,
				FString::Printf(TEXT("toggle on picks the elite 800 cm ahead: %s"), C->GetHardLockTarget() == L ? TEXT("locked") : TEXT("NOT locked")));
			LockFracMin = 1.f; LockFracMax = 0.f; LockXMin = 1.f; LockXMax = 0.f; LockSamples = 0; bLockHeldThroughRun = true;
			Next(1);
		}
		else if (Step == 1)
		{
			// the elite runs 9 m/s back and forth across a 24 m line, 8 m ahead of the hero (a triangle wave)
			const float Speed = 900.f, Half = 1200.f;
			const float Phase = FMath::Fmod(float(T) * Speed + Half, 4.f * Half);
			const float Lat = Phase < 2.f * Half ? Phase - Half : 3.f * Half - Phase;
			L->SetActorLocation(StartLocation + StartForward * 800.f + Right * Lat + FVector(0, 0, 5.f), false, nullptr, ETeleportType::TeleportPhysics);
			bLockHeldThroughRun &= C->GetHardLockTarget() == L;
			APlayerController* PC = Cast<APlayerController>(P->GetController());
			if (PC && T > 1.2) // the camera needs about a second to swing onto the target first
			{
				int32 VW = 0, VH = 0;
				PC->GetViewportSize(VW, VH);
				FVector2D Px;
				if (VW > 0 && VH > 0 && PC->ProjectWorldLocationToScreen(C->GetHardLockChest(), Px, false))
				{
					LockFracMin = FMath::Min(LockFracMin, Px.Y / VH); LockFracMax = FMath::Max(LockFracMax, Px.Y / VH);
					LockXMin = FMath::Min(LockXMin, Px.X / VW); LockXMax = FMath::Max(LockXMax, Px.X / VW);
					++LockSamples;
				}
			}
			if (T > 7.0)
			{
				const bool bFrame = LockSamples > 100 && LockFracMin >= 0.30f && LockFracMax <= 0.50f && LockXMin > 0.02f && LockXMax < 0.98f;
				Record(TEXT("LockHold"), bLockHeldThroughRun && bFrame,
					FString::Printf(TEXT("target at 9 m/s for 7 s: lock held %s, chest %.0f-%.0f%% down the screen (want 30-50), x %.0f-%.0f%%, %d samples"),
						bLockHeldThroughRun ? TEXT("yes") : TEXT("NO"), LockFracMin * 100.f, LockFracMax * 100.f, LockXMin * 100.f, LockXMax * 100.f, LockSamples));
				Screenshot(TEXT("HardLock"));
				// a swing at a target to the side: the hero turns to the locked target, not to where it faces
				L->SetActorLocation(StartLocation + StartForward * 150.f + Right * 150.f + FVector(0, 0, 5.f), false, nullptr, ETeleportType::TeleportPhysics);
				C->ResetCombat();
				P->DoLightAttack();
				Next(2);
			}
		}
		else if (Step == 2 && T > 0.35)
		{
			const FVector To = (L->GetActorLocation() - P->GetActorLocation()).GetSafeNormal2D();
			const float Err = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(float(FVector::DotProduct(P->GetActorForwardVector().GetSafeNormal2D(), To)), -1.f, 1.f)));
			Record(TEXT("LockFacing"), C->IsHardLocked() && Err < 30.f,
				FString::Printf(TEXT("a swing with the elite 45 deg to the side: hero facing error %.0f deg (want under 30), locked %s"), Err, C->IsHardLocked() ? TEXT("yes") : TEXT("NO")));
			Next(3);
		}
		else if (Step == 3 && T > 1.5 && PlayerIdle())
		{
			// elite finisher: survives with half its health, is not stuck, and can still be hurt
			C->ResetCombat();
			L->ResetForTest();
			PlaceEnemyInFront(L, 160.f);
			FacePlayerToward(L->GetActorLocation());
			LockEliteHPBefore = L->CurrentHP;
			L->OpenToFinisher(3.f);
			HistoryBefore = C->GetStepHistory().Num();
			P->DoLightAttack();
			Next(4);
		}
		else if (Step == 4 && ((T > 1.0 && PlayerIdle()) || T > 5.0))
		{
			const TArray<FName>& H = C->GetStepHistory();
			const FName First = H.Num() > HistoryBefore ? H[HistoryBefore] : NAME_None;
			const float Taken = LockEliteHPBefore - L->CurrentHP;
			const float Want = L->GetMaxHP() * L->FinisherHealthShare;
			Record(TEXT("EliteFinisher"), First == TEXT("Execution") && L->IsCombatAlive() && FMath::Abs(Taken - Want) < 1.f && FMath::IsNearlyEqual(L->FinisherHealthShare, 0.5f),
				FString::Printf(TEXT("%s on a warden (share %.2f): took %.0f of %.0f max HP (want %.0f), %s"), *First.ToString(), L->FinisherHealthShare,
					Taken, L->GetMaxHP(), Want, L->IsCombatAlive() ? TEXT("alive") : TEXT("DEAD")));
			Next(5);
		}
		else if (Step == 5 && T > 2.5)
		{
			// after its reel the survivor is free again (not stuck in the finisher state) and takes ordinary damage
			const float Before = L->CurrentHP;
			FNagaraHit Poke;
			Poke.Damage = 5.f; Poke.PoiseDamage = 1.f; Poke.Instigator = P; Poke.Origin = P->GetActorLocation();
			L->ReceiveCombatHit(Poke);
			Record(TEXT("EliteSurvives"), L->IsCombatAlive() && !L->IsStaggered() && Before - L->CurrentHP > 0.f && !L->IsOpenToFinisher() && C->IsHardLocked(),
				FString::Printf(TEXT("2.5 s after the finisher: staggered %s, took %.0f from a 5-damage poke, lock still on %s"),
					L->IsStaggered() ? TEXT("YES") : TEXT("no"), Before - L->CurrentHP, C->IsHardLocked() ? TEXT("yes") : TEXT("NO")));
			// toggling again switches the lock off
			C->ToggleHardLock();
			Record(TEXT("LockToggleOff"), !C->IsHardLocked(), FString::Printf(TEXT("second toggle: locked %s"), C->IsHardLocked() ? TEXT("YES") : TEXT("no")));
			// a normal enemy's finisher still kills
			ANagaraEnemy* V = SpawnVictim(160.f);
			if (V) { FacePlayerToward(V->GetActorLocation()); V->OpenToFinisher(3.f); }
			HistoryBefore = C->GetStepHistory().Num();
			P->DoLightAttack();
			Next(6);
		}
		else if (Step == 6 && ((T > 1.0 && PlayerIdle()) || T > 5.0))
		{
			const ANagaraEnemy* V = Victim.Get();
			const TArray<FName>& H = C->GetStepHistory();
			const FName First = H.Num() > HistoryBefore ? H[HistoryBefore] : NAME_None;
			const bool bDead = !V || !V->IsCombatAlive();
			Record(TEXT("NormalFinisher"), First == TEXT("Execution") && bDead,
				FString::Printf(TEXT("%s on a normal enemy (share 1.0): %s"), *First.ToString(), bDead ? TEXT("killed") : TEXT("ALIVE")));
			// range break: park the elite beyond the acquire radius (behind the hero was not enough: the toggle still picked it),
			// lock a fresh enemy, then move it past the max range
			if (C->IsHardLocked()) { C->ToggleHardLock(); }
			L->SetActorLocation(StartLocation - StartForward * (C->HardLockAcquireRadius + 1000.f) + FVector(0, 0, 5.f), false, nullptr, ETeleportType::TeleportPhysics);
			ANagaraEnemy* R = SpawnVictim(500.f);
			if (R) { FacePlayerToward(R->GetActorLocation()); }
			const bool bOn = R && C->ToggleHardLock() && C->GetHardLockTarget() == R;
			if (!bOn) { UE_LOG(LogTemp, Warning, TEXT("NAGARA_LOCKDBG range stage: wanted %s, locked %s"), R ? *R->GetName() : TEXT("none"), C->GetHardLockTarget() ? *C->GetHardLockTarget()->GetName() : TEXT("none")); }
			if (R) { R->SetActorLocation(StartLocation + StartForward * (C->HardLockMaxRange + 300.f) + FVector(0, 0, 5.f), false, nullptr, ETeleportType::TeleportPhysics); }
			Rows.Add({ TEXT("_lockon"), bOn, TEXT("") });
			Next(7);
		}
		else if (Step == 7 && T > 0.3)
		{
			const FRow On = Rows.Pop();
			Record(TEXT("LockRangeBreak"), On.bPass && !C->IsHardLocked(),
				FString::Printf(TEXT("locked at 5 m: %s; moved %.0f m away: lock %s"), On.bPass ? TEXT("yes") : TEXT("NO"), (C->HardLockMaxRange + 300.f) / 100.f, C->IsHardLocked() ? TEXT("STILL ON") : TEXT("off")));
			if (ANagaraEnemy* V = Victim.Get()) { V->Destroy(); }
			// death break: lock the elite again and kill it
			if (C->IsHardLocked()) { C->ToggleHardLock(); }   // independent of the range stage's result
			L->ResetForTest();
			PlaceEnemyInFront(L, 400.f);
			FacePlayerToward(L->GetActorLocation());
			const bool bOn = C->ToggleHardLock() && C->GetHardLockTarget() == L;
			if (!bOn) { UE_LOG(LogTemp, Warning, TEXT("NAGARA_LOCKDBG death stage: wanted %s, locked %s"), *L->GetName(), C->GetHardLockTarget() ? *C->GetHardLockTarget()->GetName() : TEXT("none")); }
			FNagaraHit Kill;
			Kill.Damage = 9999.f; Kill.Instigator = P; Kill.Origin = P->GetActorLocation();
			L->ReceiveCombatHit(Kill);
			Rows.Add({ TEXT("_lockon"), bOn, TEXT("") });
			Next(8);
		}
		else if (Step == 8 && T > 0.3)
		{
			const FRow On = Rows.Pop();
			Record(TEXT("LockDeathBreak"), On.bPass && !L->IsCombatAlive() && !C->IsHardLocked(),
				FString::Printf(TEXT("locked the elite: %s; killed it: lock %s"), On.bPass ? TEXT("yes") : TEXT("NO"), C->IsHardLocked() ? TEXT("STILL ON") : TEXT("off")));
			EnterStage(EStage::Boss);
		}
		else if (T > 40.0)
		{
			Record(TEXT("LockShare"), false, FString::Printf(TEXT("stage stuck at step %d"), Step));
			EnterStage(EStage::Boss);
		}
		break;
	}

	case EStage::Boss:
		TickBossStage(T);
		break;

	case EStage::Done:
		if (Step == 0)
		{
			Finish();
			Step = 1;
		}
		else if (Step == 1 && bLaunchedFromCommandLine && bQuitWhenDone && T > 2.0)
		{
			Step = 2;
			FPlatformMisc::RequestExit(false, TEXT("NagaraCombatCheck"));
		}
		break;
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Boss stage (M2 step 2). Each attack row spawns a fresh boss (stand-in body) in front of the hero, forces one attack through
// ANagaraBoss::ForceAttack and measures the REAL effect on the hero (health lost, boss staggered, hero held), never the flags.
// Tell times come from the boss's real timestamps (tell start -> first damage test). Watch-it-fail switches:
//   -NagaraBossTether=0 (BossTether must FAIL), -NagaraBossClamp=0 (BossPhaseClamp must FAIL).
// ---------------------------------------------------------------------------------------------------------------------

ANagaraBoss* ANagaraCombatCheck::SpawnBoss(const FVector& Ground, const FVector& FaceDir, float WakeHold)
{
	if (ANagaraBoss* Old = BossActor.Get())
	{
		Old->Destroy();
	}
	if (!EnemyClass)
	{
		return nullptr;
	}
	const FRotator Rot(0.f, FaceDir.Rotation().Yaw, 0.f);
	ANagaraBoss* B = GetWorld()->SpawnActorDeferred<ANagaraBoss>(ANagaraBoss::StaticClass(), FTransform(Rot, Ground), nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!B)
	{
		return nullptr;
	}
	B->SetBodyFrom(GetDefault<ANagaraEnemy>(EnemyClass));
	B->Tuning.WakeHold = WakeHold;
	int32 Flag = 1;
	if (FParse::Value(FCommandLine::Get(), TEXT("NagaraBossTether="), Flag)) { B->Tuning.bTetherEnabled = Flag != 0; }
	Flag = 1;
	if (FParse::Value(FCommandLine::Get(), TEXT("NagaraBossClamp="), Flag)) { B->Tuning.bPhaseClamp = Flag != 0; }
	B->SetTetherCentre(Ground);
	B->SetAutoAttack(false);
	B->FinishSpawning(FTransform(Rot, B->AdjustedForBody(Ground)));
	BossActor = B;
	return B;
}

namespace
{
	enum class EBossAct : uint8 { None, Hold, PerfectA1, PerfectA2, DodgeA2, DodgeA4, SideA5 };
	struct FBossRowSpec { const TCHAR* Name; int32 Attack; float Dist; EBossAct Act; float Eval; int32 Phase = 1; };
	const FBossRowSpec GBossRows[] =
	{
		{ TEXT("BossA1Idle"),         0, 150.f, EBossAct::None,      1.6f },
		{ TEXT("BossA1PerfectBlock"), 0, 150.f, EBossAct::PerfectA1, 1.7f },
		{ TEXT("BossA2BlockBroken"),  1, 150.f, EBossAct::Hold,      1.5f },
		{ TEXT("BossA2PerfectBlock"), 1, 150.f, EBossAct::PerfectA2, 1.6f },
		{ TEXT("BossA2Dodge"),        1, 150.f, EBossAct::DodgeA2,   1.5f },
		{ TEXT("BossA3Outer"),        2, 500.f, EBossAct::None,      1.4f },
		{ TEXT("BossA3Inner"),        2, 150.f, EBossAct::None,      1.4f },
		{ TEXT("BossA4Grab"),         3, 350.f, EBossAct::Hold,      3.3f },
		{ TEXT("BossA4Dodge"),        3, 350.f, EBossAct::DodgeA4,   2.3f },
		// phase 2 (step 3): the boss is forced into phase 2 without the transition
		{ TEXT("BossA5Idle"),         4, 900.f, EBossAct::None,      2.2f, 2 },
		{ TEXT("BossA5Sidestep"),     4, 900.f, EBossAct::SideA5,    3.4f, 2 },
		{ TEXT("BossA6Inside"),       5, 300.f, EBossAct::None,      1.3f, 2 },
		{ TEXT("BossA6Outside"),      5, 700.f, EBossAct::None,      1.3f, 2 },
		{ TEXT("BossA6Blocked"),      5, 300.f, EBossAct::Hold,      1.3f, 2 },
	};
	constexpr int32 NumBossRows = UE_ARRAY_COUNT(GBossRows);
}

void ANagaraCombatCheck::TickBossStage(double T)
{
	ANagaraCharacter* P = Player.Get();
	UNagaraCombatComponent* C = P ? P->GetCombat() : nullptr;
	if (!P || !C)
	{
		EnterStage(EStage::Done);
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	auto NextRow = [this, Now]() { ++BossRow; Step = 0; StageStart = Now; };

	// the boss stage needs only the hero: clear the other test actors once, measure the arena, pick the axis with the most room
	if (BossPhase == 0)
	{
		for (ANagaraEnemy* X : { Enemy.Get(), Fighter.Get(), Crowd2.Get(), Victim.Get(), LockElite.Get() }) { if (X) { X->Destroy(); } }
		for (TActorIterator<ANagaraEnemy> It(GetWorld()); It; ++It) { It->Destroy(); }
		C->ResetCombat();
		P->SetActorLocation(StartLocation, false, nullptr, ETeleportType::TeleportPhysics);
		P->GetCharacterMovement()->StopMovementImmediately();
		BossCentre = StartLocation;
		float BestFree = -1.f;
		FString Dump;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(BossArena), false, P);
		for (int32 i = 0; i < 8; ++i)
		{
			const FVector D = StartForward.RotateAngleAxis(i * 45.f, FVector::UpVector);
			FHitResult H;
			const FVector From = StartLocation + FVector(0, 0, 50.f);
			const bool bHit = GetWorld()->LineTraceSingleByChannel(H, From, From + D * 3500.f, ECC_Visibility, Q);
			const float Free = bHit ? H.Distance : 3500.f;
			Dump += FString::Printf(TEXT("%d deg: %.0f cm; "), i * 45, Free);
			if (Free > BestFree) { BestFree = Free; BossDir = D; }
		}
		UE_LOG(LogNagaraCombatCheck, Display, TEXT("NAGARA_CHECK boss arena free room from the hero start: %s -> boss axis %.0f deg, %.0f cm free (tether radius 1000, kite at 1500 + 600 sideways)"),
			*Dump, BossDir.Rotation().Yaw, BestFree);
		BossPhase = 1;
		BossRow = 0;
		Step = 0;
		StageStart = Now;
		return;
	}

	const FVector Right = FVector::CrossProduct(FVector::UpVector, BossDir).GetSafeNormal();
	auto HeroAt = [&](const FVector& Pos)
	{
		P->SetActorLocation(FVector(Pos.X, Pos.Y, StartLocation.Z), false, nullptr, ETeleportType::TeleportPhysics);
		P->GetCharacterMovement()->StopMovementImmediately();
		FacePlayerToward(BossCentre);
	};

	if (BossRow < NumBossRows)
	{
		const FBossRowSpec& R = GBossRows[BossRow];
		if (Step == 0)
		{
			if (T < 0.5) { return; }
			C->ResetCombat();
			ANagaraBoss* B = SpawnBoss(BossCentre, BossDir, 0.2f);
			if (!B)
			{
				Record(R.Name, false, TEXT("could not spawn the boss (EnemyClass not set?)"));
				NextRow();
				return;
			}
			if (R.Phase >= 2) { B->DebugEnterPhase2(); }
			HeroAt(BossCentre + BossDir * R.Dist);
			BossStaggersBefore = B->GetStaggerCount();
			PlayerHPBefore = C->GetHP();
			BossStaggerSecs = 0.f;
			bBossActed = false; bBossActed2 = false;
			if (R.Act == EBossAct::Hold || R.Act == EBossAct::PerfectA1) { P->DoBlockStart(); }
			B->ForceAttack(R.Attack);
			BossT0 = B->GetLastTellStartTime();
			Step = 1;
			return;
		}
		ANagaraBoss* B = BossActor.Get();
		if (!B)
		{
			Record(R.Name, false, TEXT("the boss disappeared"));
			NextRow();
			return;
		}
		const double Rel = Now - BossT0;
		if (Rel > 0.5 && C->GetState() == ENagaraCombatState::Staggered) { BossStaggerSecs += GetWorld()->GetDeltaSeconds(); }
		switch (R.Act)
		{
		case EBossAct::PerfectA1: // block the first rake, drop and re-raise the guard so the second one meets a fresh block
			if (Rel >= 0.84 && !bBossActed) { bBossActed = true; P->DoBlockEnd(); }
			if (Rel >= 0.90 && !bBossActed2) { bBossActed2 = true; P->DoBlockStart(); }
			break;
		case EBossAct::PerfectA2:
			if (Rel >= 0.80 && !bBossActed) { bBossActed = true; P->DoBlockStart(); }
			break;
		case EBossAct::DodgeA2:
			if (Rel >= 0.78 && !bBossActed) { bBossActed = true; P->DoDodge(); }
			break;
		case EBossAct::DodgeA4:
			if (Rel >= 0.56 && !bBossActed) { bBossActed = true; P->DoDodge(); }
			break;
		case EBossAct::SideA5: // the charge line was fixed at the start of the tell: step out of it just before the charge
			if (Rel >= 0.9 && !bBossActed) { bBossActed = true; HeroAt(BossCentre + BossDir * 900.f + Right * 450.f); }
			break;
		default:
			break;
		}
		if (Rel < R.Eval) { return; }

		const float Dmg = PlayerHPBefore - C->GetHP();
		const float TellSeen = float(B->GetLastFirstHitTime() - B->GetLastTellStartTime());
		if (R.Attack >= 0 && R.Attack < 6 && TellSeen > 0.f) { BossTell[R.Attack] = TellSeen; }
		const bool bBossStaggered = B->GetStaggerCount() > BossStaggersBefore;
		const float Moved = FVector::Dist2D(B->GetActorLocation(), BossCentre);
		bool bPass = false;
		FString Detail;
		switch (BossRow)
		{
		case 0: bPass = FMath::Abs(Dmg - 24.f) < 0.5f; Detail = FString::Printf(TEXT("two rakes on an idle hero: %.1f damage (want 24)"), Dmg); break;
		case 1: bPass = bBossStaggered && Dmg < 3.6f; Detail = FString::Printf(TEXT("first rake blocked, guard re-raised for the second: %.1f damage (want <= 3), boss staggered %s"), Dmg, bBossStaggered ? TEXT("yes") : TEXT("NO")); break;
		case 2: { const float Want = 26.f * C->Defense.GuardBreakDamageMultiplier; bPass = FMath::Abs(Dmg - Want) < 0.3f && BossStaggerSecs > 0.1f;
			Detail = FString::Printf(TEXT("mace drop into a held block: %.1f damage (want %.1f = 26 x guard-break share), hero staggered %.1f s"), Dmg, Want, BossStaggerSecs); break; }
		case 3: bPass = Dmg == 0.f && bBossStaggered; Detail = FString::Printf(TEXT("mace drop into a fresh block: %.1f damage (want 0), boss staggered %s"), Dmg, bBossStaggered ? TEXT("yes") : TEXT("NO")); break;
		case 4: bPass = Dmg == 0.f; Detail = FString::Printf(TEXT("mace drop dodged: %.1f damage (want 0)"), Dmg); break;
		case 5: bPass = FMath::Abs(Dmg - 16.f) < 0.5f; Detail = FString::Printf(TEXT("chain lash with the hero at 5 m: %.1f damage (want 16)"), Dmg); break;
		case 6: bPass = Dmg == 0.f; Detail = FString::Printf(TEXT("chain lash with the hero at 1.5 m (inside 2.5 m is safe): %.1f damage (want 0)"), Dmg); break;
		case 7: bPass = FMath::Abs(Dmg - 35.f) < 0.5f && BossStaggerSecs > 1.2f;
			Detail = FString::Printf(TEXT("grab with the block held: %.1f damage (want 35), hero held %.1f s (want >= 1.2)"), Dmg, BossStaggerSecs); break;
		case 8: bPass = Dmg == 0.f && Moved > 250.f && BossStaggerSecs < 0.3f;
			Detail = FString::Printf(TEXT("grab dodged: %.1f damage (want 0), the boss really lunged %.0f cm, hero held %.1f s"), Dmg, Moved, BossStaggerSecs); break;
		case 9: bPass = FMath::Abs(Dmg - 20.f) < 0.5f && Moved > 400.f;
			Detail = FString::Printf(TEXT("scuttle charge at an idle hero 9 m away: %.1f damage (want 20), the boss ran %.0f cm"), Dmg, Moved); break;
		case 10: bPass = Dmg == 0.f && Moved > 600.f;
			Detail = FString::Printf(TEXT("scuttle charge, hero stepped 4.5 m out of the line: %.1f damage (want 0), the boss ran %.0f cm (want > 600)"), Dmg, Moved); break;
		case 11: bPass = FMath::Abs(Dmg - 18.f) < 0.5f; Detail = FString::Printf(TEXT("spore burst with the hero at 3 m (inside the 5 m ring): %.1f damage (want 18)"), Dmg); break;
		case 12: bPass = Dmg == 0.f && B->GetSporePatchCount() == 3;
			Detail = FString::Printf(TEXT("spore burst with the hero at 7 m: %.1f damage (want 0), %d fungus patches (want 3)"), Dmg, B->GetSporePatchCount()); break;
		case 13: { const float Want = 18.f * C->Defense.BlockDamageMultiplier; bPass = FMath::Abs(Dmg - Want) < 0.6f;
			Detail = FString::Printf(TEXT("spore burst into a held block: %.1f damage (want %.1f = 18 x block share)"), Dmg, Want); break; }
		}
		Record(R.Name, bPass, FString::Printf(TEXT("%s; tell to first damage test %.2f s"), *Detail, TellSeen));
		if (BossRow == 7 || BossRow == 4) { Screenshot(FString::Printf(TEXT("Boss%d"), BossRow)); }
		C->ResetCombat();
		NextRow();
		return;
	}

	switch (BossRow - NumBossRows)
	{
	case 0: // tell times, from the real timestamps of the rows above
	{
		float Min = 1.0e9f;
		FString D;
		bool bAll = true;
		for (int32 i = 0; i < 6; ++i)
		{
			bAll &= BossTell[i] > 0.f;
			Min = FMath::Min(Min, BossTell[i] > 0.f ? BossTell[i] : -1.f);
			D += FString::Printf(TEXT("A%d %.2f s  "), i + 1, BossTell[i]);
		}
		Record(TEXT("BossTellTimes"), bAll && Min >= 0.42f, FString::Printf(TEXT("tell start to first damage test: %s(all want >= 0.42)"), *D));
		NextRow();
		break;
	}
	case 1: // tether: the hero kites at 15 m; the boss must stay inside its circle yet push against the edge
	{
		if (Step == 0)
		{
			if (T < 0.5) { break; }
			C->ResetCombat();
			ANagaraBoss* B = SpawnBoss(BossCentre, BossDir, 0.2f);
			if (!B) { Record(TEXT("BossTether"), false, TEXT("could not spawn the boss")); NextRow(); break; }
			B->SetAutoAttack(true);
			B->Wake();
			BossMaxDist = 0.f;
			HeroAt(BossCentre + BossDir * 1500.f);
			Step = 1;
			StageStart = Now;
			break;
		}
		ANagaraBoss* B = BossActor.Get();
		if (!B) { Record(TEXT("BossTether"), false, TEXT("the boss disappeared")); NextRow(); break; }
		HeroAt(BossCentre + BossDir * 1500.f + Right * (FMath::Sin(float(T) * 0.8f) * 600.f));
		BossMaxDist = FMath::Max(BossMaxDist, FVector::Dist2D(B->GetActorLocation(), BossCentre));
		if (T >= 8.0)
		{
			const float R = B->GetTetherRadius();
			const bool bTried = BossMaxDist >= R - 250.f;
			Record(TEXT("BossTether"), BossMaxDist <= R + 30.f && bTried,
				FString::Printf(TEXT("hero kiting at 15 m for 8 s: boss got %.0f cm from the seat (limit %.0f + 30; it must also have pushed to within 250 of the edge: %s)"),
					BossMaxDist, R, bTried ? TEXT("yes") : TEXT("NO")));
			NextRow();
		}
		break;
	}
	case 2: // phase clamp
	{
		if (Step == 0)
		{
			if (T < 0.5) { break; }
			C->ResetCombat();
			ANagaraBoss* B = SpawnBoss(BossCentre, BossDir, 0.1f);
			if (!B) { Record(TEXT("BossPhaseClamp"), false, TEXT("could not spawn the boss")); NextRow(); break; }
			HeroAt(BossCentre + BossDir * 300.f);
			B->Wake();
			Step = 1;
			StageStart = Now;
			break;
		}
		ANagaraBoss* B = BossActor.Get();
		if (!B) { Record(TEXT("BossPhaseClamp"), false, TEXT("the boss disappeared")); NextRow(); break; }
		if (Step == 1 && T > 0.5)
		{
			B->DebugSetHPShare(0.60f);
			FNagaraHit Big;
			Big.Damage = 2000.f; Big.Instigator = P; Big.Origin = P->GetActorLocation(); Big.ImpactPoint = B->GetActorLocation();
			B->ReceiveCombatHit(Big);
			Step = 2;
			StageStart = Now;
		}
		else if (Step == 2 && T > 0.1)
		{
			const float Share = B->CurrentHP / B->GetMaxHP();
			const bool bAt55 = FMath::Abs(Share - 0.55f) < 0.003f;
			const float HPNow = B->CurrentHP;
			FNagaraHit Poke; // during the placeholder transition the boss is invulnerable
			Poke.Damage = 50.f; Poke.Instigator = P; Poke.Origin = P->GetActorLocation(); Poke.ImpactPoint = B->GetActorLocation();
			B->ReceiveCombatHit(Poke);
			const bool bInvuln = FMath::IsNearlyEqual(B->CurrentHP, HPNow, 0.01f);
			Record(TEXT("BossPhaseClamp"), bAt55 && B->HasTransitioned() && bInvuln,
				FString::Printf(TEXT("HP 60%% then a 2000 hit: stopped at %.1f%% (want 55), transition %s, a 50 poke during it did %s"),
					Share * 100.f, B->HasTransitioned() ? TEXT("started") : TEXT("NOT started"), bInvuln ? TEXT("nothing") : TEXT("DAMAGE")));
			NextRow();
		}
		break;
	}
	case 3: // posture break -> finisher takes 15% of max health
	{
		if (Step == 0)
		{
			if (T < 0.5) { break; }
			C->ResetCombat();
			ANagaraBoss* B = SpawnBoss(BossCentre, BossDir, 0.1f);
			if (!B) { Record(TEXT("BossFinisher"), false, TEXT("could not spawn the boss")); NextRow(); break; }
			HeroAt(BossCentre + BossDir * 200.f);
			B->Wake();
			Step = 1;
			StageStart = Now;
			break;
		}
		ANagaraBoss* B = BossActor.Get();
		if (!B) { Record(TEXT("BossFinisher"), false, TEXT("the boss disappeared")); NextRow(); break; }
		if (Step == 1 && T > 0.5)
		{
			for (int32 i = 0; i < 4 && !B->IsOpenToFinisher(); ++i) // real hits until the posture meter (300) is full
			{
				FNagaraHit H;
				H.Damage = 1.f; H.PoiseDamage = 110.f; H.Instigator = P; H.Origin = P->GetActorLocation(); H.ImpactPoint = B->GetActorLocation();
				B->ReceiveCombatHit(H);
			}
			Step = 2;
			StageStart = Now;
		}
		else if (Step == 2 && T > 0.3)
		{
			if (!B->IsOpenToFinisher())
			{
				Record(TEXT("BossFinisher"), false, TEXT("posture never broke the boss open to a finisher"));
				NextRow();
				break;
			}
			EnemyHPBefore = B->CurrentHP;
			HistoryBefore = C->GetStepHistory().Num();
			FacePlayerToward(B->GetActorLocation());
			P->DoLightAttack();
			Step = 3;
			StageStart = Now;
		}
		else if (Step == 3 && ((T > 1.0 && PlayerIdle()) || T > 5.0))
		{
			const TArray<FName>& H = C->GetStepHistory();
			const FName First = H.Num() > HistoryBefore ? H[HistoryBefore] : NAME_None;
			const float Taken = EnemyHPBefore - B->CurrentHP;
			const float Want = B->GetMaxHP() * 0.15f;
			Record(TEXT("BossFinisher"), First == TEXT("Execution") && B->IsCombatAlive() && FMath::Abs(Taken - Want) < 1.5f,
				FString::Printf(TEXT("posture break then %s: took %.0f of %.0f max HP (want %.0f = 15%%), %s"), *First.ToString(), Taken, B->GetMaxHP(), Want, B->IsCombatAlive() ? TEXT("alive") : TEXT("DEAD")));
			NextRow();
		}
		break;
	}
	case 4: // the transition: rope gone, untethered, two looters held then joining, the clamp gone
	{
		if (Step == 0)
		{
			if (T < 0.5) { break; }
			C->ResetCombat();
			ANagaraBoss* B = SpawnBoss(BossCentre, BossDir, 0.1f);
			if (!B) { Record(TEXT("BossTransition"), false, TEXT("could not spawn the boss")); NextRow(); break; }
			HeroAt(BossCentre + BossDir * 1300.f);
			B->Wake();
			Step = 1;
			StageStart = Now;
			break;
		}
		ANagaraBoss* B = BossActor.Get();
		if (!B) { Record(TEXT("BossTransition"), false, TEXT("the boss disappeared")); NextRow(); break; }
		if (Step == 1 && T > 0.5)
		{
			B->DebugSetHPShare(0.60f);
			FNagaraHit Big;
			Big.Damage = 2000.f; Big.Instigator = P; Big.Origin = P->GetActorLocation(); Big.ImpactPoint = B->GetActorLocation();
			B->ReceiveCombatHit(Big);
			Step = 2;
			StageStart = Now;
		}
		else if (Step == 2 && T > 0.3)
		{
			const TArray<ANagaraEnemy*> Adds = B->GetLiveAdds();
			bool bAllHeld = Adds.Num() > 0;
			for (const ANagaraEnemy* E : Adds) { bAllHeld &= E->bPassive; }
			Record(TEXT("BossTransitionAdds"), Adds.Num() == 2 && bAllHeld && B->GetBossState() == ENagaraBossState::Transition,
				FString::Printf(TEXT("during the transition: %d looters in (want 2), held passive %s, boss state transition %s"),
					Adds.Num(), bAllHeld ? TEXT("yes") : TEXT("NO"), B->GetBossState() == ENagaraBossState::Transition ? TEXT("yes") : TEXT("NO")));
			Step = 3;
			StageStart = Now;
		}
		else if (Step == 3 && T > B->Tuning.TransitionTime + 0.3)
		{
			const TArray<ANagaraEnemy*> Adds = B->GetLiveAdds();
			bool bAnyActive = false;
			for (const ANagaraEnemy* E : Adds) { bAnyActive |= !E->bPassive; }
			const float HPNow = B->CurrentHP;
			FNagaraHit Poke; // below 55% the clamp is gone: this lands in full
			Poke.Damage = 50.f; Poke.Instigator = P; Poke.Origin = P->GetActorLocation(); Poke.ImpactPoint = B->GetActorLocation();
			B->ReceiveCombatHit(Poke);
			const float Lost = HPNow - B->CurrentHP;
			Record(TEXT("BossTransition"), !B->IsTethered() && bAnyActive && Lost > 25.f && B->GetBossState() != ENagaraBossState::Transition,
				FString::Printf(TEXT("after the transition: untethered %s, looters fighting %s, a 50 poke below 55%% took %.0f (want > 25: no clamp), state %d"),
					B->IsTethered() ? TEXT("NO") : TEXT("yes"), bAnyActive ? TEXT("yes") : TEXT("NO"), Lost, int32(B->GetBossState())));
			NextRow();
		}
		break;
	}
	case 5: // add waves (2 then 1, cap 3) and the boss's sweep hitting a looter
	{
		if (Step == 0)
		{
			if (T < 0.5) { break; }
			C->ResetCombat();
			ANagaraBoss* B = SpawnBoss(BossCentre, BossDir, 0.1f);
			if (!B) { Record(TEXT("BossAdds"), false, TEXT("could not spawn the boss")); NextRow(); break; }
			B->DebugEnterPhase2();
			HeroAt(BossCentre + BossDir * 1400.f);
			B->DebugSetHPShare(0.54f);
			Step = 1;
			StageStart = Now;
			break;
		}
		ANagaraBoss* B = BossActor.Get();
		if (!B) { Record(TEXT("BossAdds"), false, TEXT("the boss disappeared")); NextRow(); break; }
		if (Step == 1 && T > 0.4)
		{
			const int32 AfterFirst = B->GetLiveAddCount();
			for (ANagaraEnemy* E : B->GetLiveAdds()) { E->SetPassive(true); } // stand still: they are targets now
			B->DebugSetHPShare(0.28f);
			BossMaxDist = float(AfterFirst);
			Step = 2;
			StageStart = Now;
		}
		else if (Step == 2 && T > 0.4)
		{
			TArray<ANagaraEnemy*> Adds = B->GetLiveAdds();
			Record(TEXT("BossAddWaves"), int32(BossMaxDist) == 2 && Adds.Num() == 3 && B->GetAddWavesSpawned() == 2,
				FString::Printf(TEXT("HP 54%% -> %d looters (want 2); HP 28%% -> %d alive (want 3, cap 3), waves %d (want 2)"), int32(BossMaxDist), Adds.Num(), B->GetAddWavesSpawned()));
			for (ANagaraEnemy* E : Adds) { E->SetPassive(true); }
			if (Adds.Num() > 0)
			{
				Adds[0]->SetActorLocation(B->GetActorLocation() + B->GetActorForwardVector() * 200.f, false, nullptr, ETeleportType::TeleportPhysics);
				BossAddHPBefore = Adds[0]->CurrentHP;
			}
			for (int32 i = 1; i < Adds.Num(); ++i)
			{
				Adds[i]->SetActorLocation(B->GetActorLocation() - B->GetActorForwardVector() * 1200.f, false, nullptr, ETeleportType::TeleportPhysics);
			}
			B->ForceAttack(NagaraBossRules::A1);
			Step = 3;
			StageStart = Now;
		}
		else if (Step == 3 && T > 1.6)
		{
			TArray<ANagaraEnemy*> Adds = B->GetLiveAdds();
			const float Now0 = Adds.Num() > 0 ? Adds[0]->CurrentHP : 0.f;
			Record(TEXT("BossSweepHitsAdds"), Adds.Num() == 0 || Now0 < BossAddHPBefore - 9.f,
				FString::Printf(TEXT("a looter 2 m in front during the claw rake: health %.0f -> %.0f (want a drop of 12 per rake)"), BossAddHPBefore, Now0));
			NextRow();
		}
		break;
	}
	case 6: // a charge into a pillar: stun, posture
	{
		if (Step == 0)
		{
			if (T < 0.5) { break; }
			C->ResetCombat();
			ANagaraBoss* B = SpawnBoss(BossCentre, BossDir, 0.1f);
			if (!B) { Record(TEXT("BossScuttlePillar"), false, TEXT("could not spawn the boss")); NextRow(); break; }
			B->DebugEnterPhase2();
			if (AStaticMeshActor* Wall = GetWorld()->SpawnActor<AStaticMeshActor>(BossCentre + BossDir * 700.f + FVector(0.f, 0.f, 105.f), FRotator::ZeroRotator))
			{
				Wall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				Wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
				Wall->SetActorScale3D(FVector(2.f, 4.f, 4.f));
				BossProp = Wall;
			}
			HeroAt(BossCentre + BossDir * 1300.f); // behind the pillar
			B->ForceAttack(NagaraBossRules::A5);
			Step = 1;
			StageStart = Now;
			break;
		}
		ANagaraBoss* B = BossActor.Get();
		if (!B) { Record(TEXT("BossScuttlePillar"), false, TEXT("the boss disappeared")); NextRow(); break; }
		if (T > 2.0)
		{
			Record(TEXT("BossScuttlePillar"), B->LastChargeStunned() && B->GetBossState() == ENagaraBossState::Stunned && B->GetPosture() >= 70.f,
				FString::Printf(TEXT("charge at the hero behind a 2 m pillar: ran %.0f cm, stunned %s, state stunned %s, posture %.0f (want >= 70)"),
					B->GetLastChargeTravelled(), B->LastChargeStunned() ? TEXT("yes") : TEXT("NO"), B->GetBossState() == ENagaraBossState::Stunned ? TEXT("yes") : TEXT("NO"), B->GetPosture()));
			Screenshot(TEXT("BossPillar"));
			if (AActor* Wall = BossProp.Get()) { Wall->Destroy(); }
			C->ResetCombat();
			NextRow();
		}
		break;
	}
	case 7: // desperation: the string rake, rake, mace drop; tells never under 0.42 s
	{
		if (Step == 0)
		{
			if (T < 0.5) { break; }
			C->ResetCombat();
			ANagaraBoss* B = SpawnBoss(BossCentre, BossDir, 0.1f);
			if (!B) { Record(TEXT("BossDesperation"), false, TEXT("could not spawn the boss")); NextRow(); break; }
			B->DebugEnterPhase2();
			B->DebugSetHPShare(0.20f);
			HeroAt(BossCentre + BossDir * 200.f);
			BossSeq.Reset();
			BossSeqLastTell = -100.0;
			B->SetAutoAttack(true);
			Step = 1;
			StageStart = Now;
			break;
		}
		ANagaraBoss* B = BossActor.Get();
		if (!B) { Record(TEXT("BossDesperation"), false, TEXT("the boss disappeared")); NextRow(); break; }
		C->ResetCombat(); // the hero is only a target here: keep him alive and close
		if (B->GetLastTellStartTime() != BossSeqLastTell)
		{
			BossSeqLastTell = B->GetLastTellStartTime();
			BossSeq.Add(B->GetLastAttackIndex());
		}
		bool bString = false;
		for (int32 i = 0; i + 2 < BossSeq.Num(); ++i)
		{
			bString |= BossSeq[i] == NagaraBossRules::A1 && BossSeq[i + 1] == NagaraBossRules::A1 && BossSeq[i + 2] == NagaraBossRules::A2;
		}
		const bool bTells = B->GetTellTime(NagaraBossRules::A1) >= 0.42f && B->GetTellTime(NagaraBossRules::A2) >= 0.42f && B->GetTellTime(NagaraBossRules::A2) < 0.70f;
		if ((bString && Step == 1) || T > 40.0)
		{
			FString Seq;
			for (int32 A : BossSeq) { Seq += FString::Printf(TEXT("A%d "), A + 1); }
			Record(TEXT("BossDesperation"), B->IsDesperate() && bString && bTells,
				FString::Printf(TEXT("HP 20%%: desperate %s, attacks seen: %s(want A1 A1 A2 in a row), A1 tell %.2f s (want >= 0.42), A2 tell %.2f s (want 0.42 to under 0.70)"),
					B->IsDesperate() ? TEXT("yes") : TEXT("NO"), *Seq, B->GetTellTime(NagaraBossRules::A1), B->GetTellTime(NagaraBossRules::A2)));
			NextRow();
		}
		break;
	}
	default:
		if (ANagaraBoss* B = BossActor.Get()) { B->Destroy(); }
		EnterStage(EStage::Done);
		break;
	}

	if (T > 60.0 && Stage == EStage::Boss && BossRow < NumBossRows + 8 && Step != 0)
	{
		Record(TEXT("BossStage"), false, FString::Printf(TEXT("row %d stuck at step %d"), BossRow, Step));
		NextRow();
	}
}

void ANagaraCombatCheck::Finish()
{
	int32 Passed = 0;
	FString Csv = TEXT("Check,Result,Detail\n");
	for (const FRow& R : Rows)
	{
		Passed += R.bPass ? 1 : 0;
		Csv += FString::Printf(TEXT("%s,%s,\"%s\"\n"), *R.Name, R.bPass ? TEXT("PASS") : TEXT("FAIL"), *R.Detail.Replace(TEXT("\""), TEXT("'")));
	}
	const FString Path = FPaths::ProjectSavedDir() / TEXT("Profiling") /
		FString::Printf(TEXT("NagaraCombatCheck_%s.csv"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	FFileHelper::SaveStringToFile(Csv, *Path);
	UE_LOG(LogNagaraCombatCheck, Display, TEXT("NAGARA_CHECK SUMMARY %d/%d passed -> %s"), Passed, Rows.Num(), *Path);
}
