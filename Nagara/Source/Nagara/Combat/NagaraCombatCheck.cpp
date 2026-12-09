// NAGARA - scripted runtime combat check.

#include "NagaraCombatCheck.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraComboData.h"
#include "NagaraAstraTypes.h"
#include "NagaraEnemy.h"
#include "NagaraHitSparks.h"
#include "NagaraBloodBurst.h"
#include "NagaraGameUserSettings.h"
#include "NagaraPhysicsSubsystem.h"
#include "Engine/World.h"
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
	bLaunchedFromCommandLine = FParse::Param(FCommandLine::Get(), TEXT("NagaraCombatCheck")) || bAstraCmd || bHitTimingOnly;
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
	const bool bOwnEnemies = Stage == EStage::AIFight || Stage == EStage::CrowdFinisher || Stage == EStage::LockShare;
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
			EnterStage(bAstraOnly ? EStage::Astra : (bHitTimingOnly ? EStage::HitTiming : EStage::LightCombo));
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
				for (AActor* A : AstraProps) { if (A) { Sum += A->GetActorLocation(); } }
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
				FString::Printf(TEXT("enemy damage %.1f (want %.1f), sideways push %.0f cm, total %.0f cm"), Dmg, Want, Side, Delta.Size2D()));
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
		else if (Step == 1 && T > 1.9)   // the attackers have had about a second to engage and wind up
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
			else if (bCrowdFinisherSeen || T > 6.0)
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
			EnterStage(EStage::Done);
		}
		else if (T > 40.0)
		{
			Record(TEXT("LockShare"), false, FString::Printf(TEXT("stage stuck at step %d"), Step));
			EnterStage(EStage::Done);
		}
		break;
	}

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
