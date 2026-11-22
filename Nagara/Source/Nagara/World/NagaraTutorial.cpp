// NAGARA - mission 1 tutorial (see NagaraTutorial.h).

#include "NagaraTutorial.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraRouteSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformMisc.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraTutorial, Log, All);

ANagaraTutorial::ANagaraTutorial()
{
	PrimaryActorTick.bCanEverTick = true;
}

FString ANagaraTutorial::StepName(ENagaraTutorialStep S)
{
	switch (S)
	{
	case ENagaraTutorialStep::Move:   return TEXT("Move");
	case ENagaraTutorialStep::Jump:   return TEXT("Jump");
	case ENagaraTutorialStep::Attack: return TEXT("Attack");
	case ENagaraTutorialStep::Block:  return TEXT("Block");
	case ENagaraTutorialStep::Dodge:  return TEXT("Dodge");
	case ENagaraTutorialStep::Done:   return TEXT("Done");
	}
	return TEXT("?");
}

void ANagaraTutorial::CheckRecord(ENagaraTutorialStep Which, bool bPass, const FString& Detail)
{
	++CheckTotal;
	if (bPass)
	{
		++CheckPassed;
	}
	UE_LOG(LogNagaraTutorial, Display, TEXT("NAGARA_CHECK Tutorial%-7s %s  %s"), *StepName(Which), bPass ? TEXT("PASS") : TEXT("FAIL"), *Detail);
}

void ANagaraTutorial::RunCheck(float DeltaSeconds, ANagaraCharacter* Hero)
{
	if (bCheckFinished || !Hero)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	UNagaraCombatComponent* Combat = Hero->GetCombat();

	// the step moved on: record the one that just passed (the switch in Tick advances it)
	if (Step != CheckStep)
	{
		CheckRecord(CheckStep, true, FString::Printf(TEXT("done in %.1f s"), Now - CheckStepStart));
		CheckStep = Step;
		CheckStepStart = Now;
		CheckLastAction = -100.0;
		bCheckActionDone = false;
		if (Step == ENagaraTutorialStep::Done)
		{
			CheckRecord(ENagaraTutorialStep::Done, CheckPassed == 5,
				FString::Printf(TEXT("%d/%d tutorial steps passed"), CheckPassed, 5));
			bCheckFinished = true;
			FPlatformMisc::RequestExit(false, TEXT("NagaraTutorialCheck"));
			return;
		}
	}

	const double Elapsed = Now - CheckStepStart;
	float TimeLimit = 6.f;
	switch (Step)
	{
	case ENagaraTutorialStep::Move:
		TimeLimit = 8.f;
		Hero->AddMovementInput(FVector::ForwardVector, 1.f);
		break;
	case ENagaraTutorialStep::Jump:
		TimeLimit = 4.f;
		if (!bCheckActionDone && Elapsed > 0.3)
		{
			Hero->Jump();
			bCheckActionDone = true;
		}
		break;
	case ENagaraTutorialStep::Attack:
		TimeLimit = 6.f;
		if (Now - CheckLastAction > 1.2)
		{
			Hero->DoLightAttack();
			CheckLastAction = Now;
		}
		break;
	case ENagaraTutorialStep::Block:
		TimeLimit = 5.f;
		if (!bCheckActionDone)
		{
			Hero->DoBlockStart();
			CheckBlockStart = Now;
			bCheckActionDone = true;
		}
		else if (Now - CheckBlockStart > 1.2)
		{
			Hero->DoBlockEnd();
		}
		break;
	case ENagaraTutorialStep::Dodge:
		TimeLimit = 4.f;
		if (!bCheckActionDone && Elapsed > 0.2)
		{
			Hero->DoDodge();
			bCheckActionDone = true;
		}
		break;
	case ENagaraTutorialStep::Done:
		break;
	}

	if (Elapsed > TimeLimit && Step != ENagaraTutorialStep::Done)
	{
		CheckRecord(Step, false, FString::Printf(TEXT("not done after %.1f s (combat state %d, hero speed %.0f cm/s)"),
			Elapsed, Combat ? int32(Combat->GetState()) : -1, Hero->GetVelocity().Size2D()));
		bCheckFinished = true;
		FPlatformMisc::RequestExit(false, TEXT("NagaraTutorialCheck"));
	}
}

void ANagaraTutorial::BeginPlay()
{
	Super::BeginPlay();
	bCheckMode = FParse::Param(FCommandLine::Get(), TEXT("NagaraTutorialCheck"));
	if (bCheckMode)
	{
		UE_LOG(LogNagaraTutorial, Display, TEXT("NAGARA_CHECK starting tutorial check"));
	}
	// the hero's combat component is created with the hero, so bind on the next tick (as the encounters do)
	GetWorldTimerManager().SetTimerForNextTick([this]()
	{
		BindToHero();
		SetStep(ENagaraTutorialStep::Move);
	});
}

void ANagaraTutorial::BindToHero()
{
	if (bBound)
	{
		return;
	}
	ANagaraCharacter* Hero = Cast<ANagaraCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	UNagaraCombatComponent* Combat = Hero ? Hero->GetCombat() : nullptr;
	if (Combat)
	{
		Combat->OnStepStarted.AddDynamic(this, &ANagaraTutorial::OnHeroStep);
		BoundCombat = Combat;
		bBound = true;
	}
}

void ANagaraTutorial::OnHeroStep(FName StepName)
{
	// any attack counts for the attack step, whichever combo step it was
	bAttacked = true;
}

void ANagaraTutorial::SetStep(ENagaraTutorialStep NewStep)
{
	Step = NewStep;
	HeldTime = 0.f;
	UNagaraRouteSubsystem* Route = GetWorld() ? GetWorld()->GetSubsystem<UNagaraRouteSubsystem>() : nullptr;
	if (!Route)
	{
		return;
	}
	switch (Step)
	{
	case ENagaraTutorialStep::Move:   Route->SetObjective(MovePrompt); break;
	case ENagaraTutorialStep::Jump:   Route->SetObjective(JumpPrompt); break;
	case ENagaraTutorialStep::Attack: Route->SetObjective(AttackPrompt); break;
	case ENagaraTutorialStep::Block:  Route->SetObjective(BlockPrompt); break;
	case ENagaraTutorialStep::Dodge:  Route->SetObjective(DodgePrompt); break;
	case ENagaraTutorialStep::Done:   Route->SetObjective(DonePrompt); break;
	}
}

void ANagaraTutorial::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Step == ENagaraTutorialStep::Done && (!bCheckMode || bCheckFinished))
	{
		return;
	}
	if (!bBound)
	{
		BindToHero();
	}
	ANagaraCharacter* Hero = Cast<ANagaraCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Hero)
	{
		return;
	}
	if (bCheckMode)
	{
		RunCheck(DeltaSeconds, Hero);
	}
	const UNagaraCombatComponent* Combat = Hero->GetCombat();
	UCharacterMovementComponent* Move = Hero->GetCharacterMovement();
	const float Speed2D = Hero->GetVelocity().Size2D();
	const ENagaraCombatState CombatState = Combat ? Combat->GetState() : ENagaraCombatState::Idle;

	switch (Step)
	{
	case ENagaraTutorialStep::Move:
		HeldTime = Speed2D >= MoveSpeedThreshold ? HeldTime + DeltaSeconds : 0.f;
		if (HeldTime >= HoldSeconds)
		{
			SetStep(ENagaraTutorialStep::Jump);
		}
		break;
	case ENagaraTutorialStep::Jump:
		// a jump is a rise off the ground, not just a fall
		if (Move && Move->IsFalling() && Hero->GetVelocity().Z > 100.f)
		{
			bJumped = true;
		}
		if (bJumped)
		{
			SetStep(ENagaraTutorialStep::Attack);
		}
		break;
	case ENagaraTutorialStep::Attack:
		if (bAttacked)
		{
			SetStep(ENagaraTutorialStep::Block);
		}
		break;
	case ENagaraTutorialStep::Block:
		HeldTime = CombatState == ENagaraCombatState::Blocking ? HeldTime + DeltaSeconds : 0.f;
		if (HeldTime >= HoldSeconds)
		{
			SetStep(ENagaraTutorialStep::Dodge);
		}
		break;
	case ENagaraTutorialStep::Dodge:
		if (CombatState == ENagaraCombatState::Dodging)
		{
			SetStep(ENagaraTutorialStep::Done);
		}
		break;
	case ENagaraTutorialStep::Done:
		break;
	}
}
