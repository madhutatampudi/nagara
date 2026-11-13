// NAGARA - scripted runtime combat check.

#include "NagaraCombatCheck.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraEnemy.h"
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
	bLaunchedFromCommandLine = FParse::Param(FCommandLine::Get(), TEXT("NagaraCombatCheck"));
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

	const bool bNeedsActors = Stage != EStage::Warmup && Stage != EStage::AIFight && Stage != EStage::Done;
	if (bNeedsActors && (!P || !E))
	{
		Record(TEXT("Setup"), false, TEXT("player or test enemy disappeared"));
		EnterStage(EStage::Done);
		return;
	}
	if (Stage == EStage::AIFight && !P)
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
			EnterStage(EStage::LightCombo);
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
			Record(TEXT("LightCombo"), Seq.Contains(TEXT("Light1 Light2 Light3")) && Dmg >= 20.f,
				FString::Printf(TEXT("steps [%s] enemy damage %.0f"), *Seq.TrimEnd(), Dmg));
			EnterStage(EStage::Finisher);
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
		else if (Step == 5 && T > 0.1 && Mark.IsZero()) { Mark = FVector(1); Screenshot(TEXT("Finisher")); }
		else if ((Step >= 1 && T > 1.0 && PlayerIdle()) || T > 8.0)
		{
			const TArray<FName>& H = C->GetStepHistory();
			FString Seq;
			for (int32 i = HistoryBefore; i < H.Num(); ++i) { Seq += H[i].ToString() + TEXT(" "); }
			const int32 Staggers = E->GetStaggerCount() - StaggersBefore;
			Record(TEXT("FinisherString"), Seq.Contains(TEXT("Light1 Light2 Heavy Finisher")) && Staggers > 0,
				FString::Printf(TEXT("steps [%s] enemy damage %.0f, staggers %d"), *Seq.TrimEnd(), EnemyHPBefore - E->CurrentHP, Staggers));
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
			Record(TEXT("HeavyString"), Seq.Contains(TEXT("Heavy Cleave Earthshaker")) && Dmg >= 60.f,
				FString::Printf(TEXT("steps [%s] enemy damage %.0f"), *Seq.TrimEnd(), Dmg));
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
			EnterStage(EStage::Block);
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
		}
		else if (Step == 1 && T > 0.35)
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
			EnterStage(EStage::Riposte);
		}
		break;

	case EStage::Riposte:
		if (Step == 0 && T > 0.3 && PlayerIdle())
		{
			C->ResetCombat();
			E->ResetForTest(); E->CurrentHP = 1000.f;
			PlaceEnemyInFront(E, 160.f);
			FacePlayerToward(E->GetActorLocation());
			HistoryBefore = C->GetStepHistory().Num();
			P->DoBlockStart();
			Step = 1;
			StageStart = GetWorld()->GetTimeSeconds();
		}
		else if (Step == 1 && T > 0.05)
		{
			PlaceEnemyInFront(E, 160.f);
			const ENagaraHitResult R = E->DeliverSwingTo(P, false); // perfect block opens the riposte window
			EnemyHPBefore = E->CurrentHP;
			P->DoLightAttack();
			P->DoBlockEnd();
			Rows.Add({ TEXT("_riposte_block"), R == ENagaraHitResult::PerfectBlocked, UEnum::GetValueAsString(R) });
			Step = 2;
		}
		else if (Step == 2 && ((T > 1.0 && PlayerIdle()) || T > 5.0))
		{
			const FRow Blk = Rows.Pop();
			const TArray<FName>& H = C->GetStepHistory();
			const bool bRiposte = H.Num() > HistoryBefore && H[HistoryBefore] == TEXT("Riposte");
			const float Dmg = EnemyHPBefore - E->CurrentHP;
			Record(TEXT("Riposte"), Blk.bPass && bRiposte && Dmg >= 35.f,
				FString::Printf(TEXT("%s, then LMB -> %s, enemy damage %.0f"), *Blk.Detail,
					H.Num() > HistoryBefore ? *H[HistoryBefore].ToString() : TEXT("-"), Dmg));
			EnterStage(EStage::Astra);
		}
		break;

	case EStage::Astra:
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
			E->ResetForTest(); E->CurrentHP = 1000.f;
			PlaceEnemyInFront(E, 220.f);
			FacePlayerToward(E->GetActorLocation());
			EnemyHPBefore = E->CurrentHP;
			Mark = E->GetActorLocation();
			PropStart.Reset();
			for (AActor* A : AstraProps) { PropStart.Add(A ? A->GetActorLocation() : FVector::ZeroVector); }
			Step = 1;
		}
		else if (Step == 1 && T > 0.5)
		{
			P->DoAstra();
			Step = 2;
		}
		else if (Step == 2 && T > 0.85)
		{
			Screenshot(TEXT("Astra"));
			Step = 3;
		}
		else if (Step == 3 && T > 2.5)
		{
			int32 Moved = 0;
			for (int32 i = 0; i < AstraProps.Num(); ++i)
			{
				if (AstraProps[i] && FVector::Dist(PropStart[i], AstraProps[i]->GetActorLocation()) > 50.f) { ++Moved; }
			}
			const float Dmg = EnemyHPBefore - E->CurrentHP;
			const float Push = FVector::Dist2D(Mark, E->GetActorLocation());
			const bool bProps = AstraProps.Num() == 0 || Moved * 2 >= AstraProps.Num();
			Record(TEXT("Astra"), FMath::IsNearlyEqual(Dmg, C->AstraDamage) && Push > 100.f && bProps && C->GetAstraCooldownRemaining() > 0.f,
				FString::Printf(TEXT("enemy damage %.0f, enemy pushed %.0f cm, props moved %d/%d, cooldown %.1fs"),
					Dmg, Push, Moved, AstraProps.Num(), C->GetAstraCooldownRemaining()));
			Mark = FVector::ZeroVector;
			EnterStage(EStage::Death);
		}
		break;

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
				EnterStage(EStage::Done);
			}
		}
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
