// NAGARA - plays the game's sounds and music. One per world, so a level reload starts clean.
//
//  - Events (ENagaraSound) map to lists of soft sound references (UNagaraAudioSettings); loaded asynchronously at level
//    start. A missing or empty event is silent and logged once. Nothing here loads during play.
//  - One-shots: random variation (never the same twice), slight pitch / volume change, distance attenuation, a
//    concurrency limit per event, sound class from the player's settings.
//  - Music: states from FNagaraMusicState (pure rules), polled 4 times a second, cross-faded; plus a looping forest bed.
//    The engine pauses these sounds with the game, so pause and resume are clean.
//
// Gameplay code calls the NagaraAudio:: functions below (one line per hook).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Engine/StreamableManager.h"
#include "NagaraAudioTypes.h"
#include "NagaraAudioRules.h"
#include "NagaraCombatTypes.h"
#include "NagaraAudioSubsystem.generated.h"

class UAudioComponent;
class USoundBase;
class USoundAttenuation;
class USoundConcurrency;
class UNagaraCombatComponent;

UCLASS()
class UNagaraAudioSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:

	static UNagaraAudioSubsystem* Get(const UObject* WorldContext);

	/** Plays an event. Placed events (tells, hits) use At; 2D events ignore it. Silent when nothing is loaded. */
	void PlayEvent(ENagaraSound Event, const FVector& At, float VolumeScale = 1.f);

	/** A burning fire: the nearest one to the hero crackles */
	void AddFire(const FVector& At) { Fires.Add(At); }

	/** Listens to the hero's combat component (swings, blocks, hurt, death) */
	void BindHero(UNagaraCombatComponent* Combat);

	ENagaraMusicState GetMusicState() const { return MusicState.Current; }

	// UTickableWorldSubsystem
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:

	UFUNCTION() void HandleHeroStep(FName StepName);
	UFUNCTION() void HandleHeroHit(ENagaraHitResult Result);
	void HandleHeroDied();
	void OnSoundsLoaded();
	void PollWorld(float Dt);
	void SetMusic(ENagaraMusicState NewState);
	ENagaraMusicState PlayableState(ENagaraMusicState Want) const;
	UAudioComponent* MakeLoop(ENagaraSound Event);

	struct FSlot { int32 Start = 0; int32 Num = 0; int32 Last = -1; };

	bool bActive = false;
	bool bLoaded = false;
	bool bMenuLevel = false;
	bool bBossSeenDead = false;
	float PollTimer = 0.f;
	FStreamableManager Streamable;
	TSharedPtr<FStreamableHandle> LoadHandle;
	FSlot Slots[int32(ENagaraSound::Count)];
	TArray<TArray<FSoftObjectPath>> Wanted; // per event, from config or file-name convention

	TArray<FVector> Fires;

	FNagaraMusicState MusicState;
	FNagaraMusicTuning MusicTuning;
	ENagaraMusicState PlayingMusic = ENagaraMusicState::None;
	float FadeSeconds = 2.f;
	float CombatRadius = 2200.f;

	UPROPERTY(Transient) TArray<TObjectPtr<USoundBase>> Pool;
	UPROPERTY(Transient) TArray<TObjectPtr<USoundAttenuation>> Attenuations;
	UPROPERTY(Transient) TArray<TObjectPtr<USoundConcurrency>> Concurrencies;
	UPROPERTY(Transient) TArray<TObjectPtr<UAudioComponent>> Loops; // indexed by ENagaraSound; null for non-loops
	UPROPERTY(Transient) TWeakObjectPtr<UNagaraCombatComponent> Hero;
};

/** One-line hooks for gameplay code. All are safe with a null world, no audio device or no files. */
namespace NagaraAudio
{
	void Play(const UObject* WorldContext, ENagaraSound Event, const FVector& At = FVector::ZeroVector);
	void AddFire(const UObject* WorldContext, const FVector& At);
	/** Called once from the combat component's BeginPlay */
	void BindHero(UNagaraCombatComponent* Combat);
	/** The hero's blow landed on Target (flesh, guard, guard broken) */
	void HeroHit(const UObject* WorldContext, ENagaraHitResult Result, const FVector& At);
}
