// NAGARA - mission 1 tutorial: one prompt at a time, advancing when the hero does the action.
// Placeholder wording until the owner approves the tutorial text.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraTutorial.generated.h"

class UNagaraCombatComponent;

UENUM(BlueprintType)
enum class ENagaraTutorialStep : uint8
{
	Move,
	Jump,
	Attack,
	Block,
	Dodge,
	Done
};

UCLASS()
class ANagaraTutorial : public AActor
{
	GENERATED_BODY()

public:

	ANagaraTutorial();

	ENagaraTutorialStep GetStep() const { return Step; }

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Prompts shown in order, one per step. Placeholder wording (not lore). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tutorial")
	FText MovePrompt = NSLOCTEXT("Nagara", "TutMove", "Move with the left stick or WASD.");
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tutorial")
	FText JumpPrompt = NSLOCTEXT("Nagara", "TutJump", "Jump with Space or A.");
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tutorial")
	FText AttackPrompt = NSLOCTEXT("Nagara", "TutAttack", "Strike with the left mouse button or X.");
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tutorial")
	FText BlockPrompt = NSLOCTEXT("Nagara", "TutBlock", "Hold the right mouse button or LB to guard.");
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tutorial")
	FText DodgePrompt = NSLOCTEXT("Nagara", "TutDodge", "Press Shift or B to dodge out of the way.");
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tutorial")
	FText DonePrompt = NSLOCTEXT("Nagara", "TutDone", "Follow the path to the gate.");

	/** Horizontal speed the hero must reach to count as moving, in cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tutorial", meta=(ClampMin=0, Units="cm/s"))
	float MoveSpeedThreshold = 150.f;

	/** How long the hero must hold a move or a guard before the step counts, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tutorial", meta=(ClampMin=0, Units="s"))
	float HoldSeconds = 0.5f;

	UFUNCTION()
	void OnHeroStep(FName StepName);

private:

	void SetStep(ENagaraTutorialStep NewStep);
	void BindToHero();

	/** -NagaraTutorialCheck: drive the hero through each step and log NAGARA_CHECK lines. */
	void RunCheck(float DeltaSeconds, class ANagaraCharacter* Hero);
	void CheckRecord(ENagaraTutorialStep Which, bool bPass, const FString& Detail);
	static FString StepName(ENagaraTutorialStep S);

	ENagaraTutorialStep Step = ENagaraTutorialStep::Move;
	float HeldTime = 0.f;
	bool bJumped = false;
	bool bAttacked = false;
	bool bBound = false;
	TWeakObjectPtr<UNagaraCombatComponent> BoundCombat;

	bool bCheckMode = false;
	bool bCheckFinished = false;
	ENagaraTutorialStep CheckStep = ENagaraTutorialStep::Move;
	double CheckStepStart = 0.0;
	double CheckLastAction = -100.0;
	double CheckBlockStart = 0.0;
	bool bCheckActionDone = false;
	int32 CheckPassed = 0;
	int32 CheckTotal = 0;
};
