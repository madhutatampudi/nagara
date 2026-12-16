// NAGARA - sound and music playback. See the header.

#include "NagaraAudioSubsystem.h"
#include "NagaraAudioSettings.h"
#include "NagaraBoss.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraEnemy.h"
#include "NagaraEnemyCoordinatorSubsystem.h"
#include "NagaraGameUserSettings.h"
#include "NagaraMenuGameMode.h"
#include "NagaraRouteSubsystem.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundWave.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraAudio, Log, All);

namespace
{
	/** Each missing event is logged once per run, not once per level */
	bool GLoggedMissing[int32(ENagaraSound::Count)] = {};

	/** The volume slider class for a group, from the player's settings; null when the settings class is not switched on */
	USoundClass* ClassFor(ENagaraSoundGroup Group)
	{
		const UNagaraGameUserSettings* S = UNagaraGameUserSettings::Get();
		if (!S) { return nullptr; }
		switch (Group)
		{
		case ENagaraSoundGroup::Music: return Cast<USoundClass>(S->MusicClassPath.TryLoad());
		case ENagaraSoundGroup::Ambience: return Cast<USoundClass>(S->AmbienceClassPath.TryLoad());
		case ENagaraSoundGroup::Voice: return Cast<USoundClass>(S->VoiceClassPath.TryLoad());
		case ENagaraSoundGroup::Interface: return Cast<USoundClass>(S->InterfaceClassPath.TryLoad());
		default: return Cast<USoundClass>(S->EffectsClassPath.TryLoad());
		}
	}

	ENagaraSound MusicEventFor(ENagaraMusicState S)
	{
		switch (S)
		{
		case ENagaraMusicState::Menu: return ENagaraSound::MusicMenu;
		case ENagaraMusicState::Explore: return ENagaraSound::MusicExplore;
		case ENagaraMusicState::Combat: return ENagaraSound::MusicCombat;
		case ENagaraMusicState::Boss: return ENagaraSound::MusicBoss;
		case ENagaraMusicState::Victory: return ENagaraSound::MusicVictory;
		case ENagaraMusicState::Death: return ENagaraSound::MusicDeath;
		default: return ENagaraSound::Count;
		}
	}
}

UNagaraAudioSubsystem* UNagaraAudioSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UNagaraAudioSubsystem>() : nullptr;
}

TStatId UNagaraAudioSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNagaraAudioSubsystem, STATGROUP_Tickables);
}

bool UNagaraAudioSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UNagaraAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const UNagaraAudioSettings* Cfg = GetDefault<UNagaraAudioSettings>();
	bActive = Cfg->bEnabled && !IsRunningDedicatedServer() && GEngine && GEngine->UseSound();
	FadeSeconds = FMath::Clamp(Cfg->MusicFadeSeconds, 0.1f, 10.f);
	CombatRadius = FMath::Max(Cfg->CombatRadiusCm, 300.f);
	MusicTuning.CombatHold = FMath::Max(Cfg->CombatHoldSeconds, 0.f);
	MusicTuning.MinDwell = FadeSeconds + 1.f; // a fade-out finishes before the state can flip back
	if (!bActive) { return; }

	// limits and falloff per event, made once
	const int32 N = int32(ENagaraSound::Count);
	Attenuations.SetNum(N);
	Concurrencies.SetNum(N);
	for (int32 i = 0; i < N; ++i)
	{
		const FNagaraSoundSpec& Sp = NagaraAudio::Spec(ENagaraSound(i));
		USoundConcurrency* Conc = NewObject<USoundConcurrency>(this);
		Conc->Concurrency.MaxCount = FMath::Max(Sp.MaxConcurrent, 1);
		Conc->Concurrency.ResolutionRule = (Sp.InnerCm > 0.f && Sp.InnerCm < 1400.f) ? EMaxConcurrentResolutionRule::StopFarthestThenOldest : EMaxConcurrentResolutionRule::StopOldest;
		Concurrencies[i] = Conc;
		if (Sp.InnerCm > 0.f)
		{
			USoundAttenuation* Att = NewObject<USoundAttenuation>(this);
			FSoundAttenuationSettings& A = Att->Attenuation;
			A.bAttenuate = true;
			A.bSpatialize = true;
			A.bEnableOcclusion = false; // a tell must not vanish behind a tree
			A.DistanceAlgorithm = EAttenuationDistanceModel::Linear;
			A.AttenuationShape = EAttenuationShape::Sphere;
			A.AttenuationShapeExtents = FVector(Sp.InnerCm, 0.f, 0.f);
			A.FalloffDistance = Sp.FalloffCm;
			Attenuations[i] = Att;
		}
	}
	Loops.SetNum(N);
}

void UNagaraAudioSubsystem::Deinitialize()
{
	for (UAudioComponent* C : Loops)
	{
		if (IsValid(C)) { C->Stop(); }
	}
	Loops.Reset();
	LoadHandle.Reset();
	Super::Deinitialize();
}

void UNagaraAudioSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!bActive) { return; }
	bMenuLevel = Cast<ANagaraMenuGameMode>(InWorld.GetAuthGameMode()) != nullptr;

	// what to load: a config row wins; otherwise /Game/Audio/<Folder>/<Prefix>_01.._08 as far as they exist
	const UNagaraAudioSettings* Cfg = GetDefault<UNagaraAudioSettings>();
	const int32 N = int32(ENagaraSound::Count);
	Wanted.Reset();
	Wanted.SetNum(N);
	for (const FNagaraSoundEntry& E : Cfg->Events)
	{
		if (int32(E.Event) >= N) { continue; }
		for (const TSoftObjectPtr<USoundBase>& S : E.Sounds)
		{
			if (!S.IsNull()) { Wanted[int32(E.Event)].Add(S.ToSoftObjectPath()); }
		}
	}
	TArray<FSoftObjectPath> All;
	for (int32 i = 0; i < N; ++i)
	{
		const FNagaraSoundSpec& Sp = NagaraAudio::Spec(ENagaraSound(i));
		if (Wanted[i].Num() == 0)
		{
			for (int32 n = 1; n <= NagaraAudio::MaxVariations; ++n)
			{
				const FString Name = FString::Printf(TEXT("%s_%02d"), Sp.Prefix, n);
				const FString Pkg = FString::Printf(TEXT("/Game/Audio/%s/%s"), NagaraAudio::FolderFor(Sp.Group), *Name);
				if (!FPackageName::DoesPackageExist(Pkg)) { break; }
				Wanted[i].Add(FSoftObjectPath(Pkg + TEXT(".") + Name));
			}
		}
		All.Append(Wanted[i]);
	}
	if (All.Num() == 0)
	{
		OnSoundsLoaded();
		return;
	}
	LoadHandle = Streamable.RequestAsyncLoad(MoveTemp(All), FStreamableDelegate::CreateUObject(this, &UNagaraAudioSubsystem::OnSoundsLoaded));
}

void UNagaraAudioSubsystem::OnSoundsLoaded()
{
	if (!bActive) { return; }
	const int32 N = int32(ENagaraSound::Count);
	const UNagaraGameUserSettings* US = UNagaraGameUserSettings::Get();
	USoundClass* Master = US ? Cast<USoundClass>(US->MasterClassPath.TryLoad()) : nullptr;
	USoundClass* GroupClass[5] = {};
	for (int32 g = 0; g < 5; ++g) { GroupClass[g] = ClassFor(ENagaraSoundGroup(g)); }

	Pool.Reset();
	for (int32 i = 0; i < N; ++i)
	{
		const FNagaraSoundSpec& Sp = NagaraAudio::Spec(ENagaraSound(i));
		FSlot& Slot = Slots[i];
		Slot = FSlot();
		Slot.Start = Pool.Num();
		if (Wanted.IsValidIndex(i))
		{
			for (const FSoftObjectPath& P : Wanted[i])
			{
				USoundBase* S = Cast<USoundBase>(P.ResolveObject());
				if (!S) { continue; }
				USoundClass* Cls = GroupClass[int32(Sp.Group)];
				if (Cls && (!S->SoundClassObject || S->SoundClassObject == Master)) { S->SoundClassObject = Cls; }
				if (USoundWave* W = Cast<USoundWave>(S)) { W->bLooping = Sp.bLoop; }
				Pool.Add(S);
				++Slot.Num;
			}
		}
		if (Slot.Num == 0 && !GLoggedMissing[i])
		{
			GLoggedMissing[i] = true;
			UE_LOG(LogNagaraAudio, Log, TEXT("NAGARA_AUDIO no sounds for %s (expected /Game/Audio/%s/%s_01 or a config row): silent"),
				Sp.Prefix, NagaraAudio::FolderFor(Sp.Group), Sp.Prefix);
		}
	}
	bLoaded = true;
	UE_LOG(LogNagaraAudio, Display, TEXT("NAGARA_AUDIO loaded %d sounds"), Pool.Num());

	// the long tracks: one component each, created now so no allocation happens when the music changes
	for (int32 i = int32(ENagaraSound::MusicMenu); i < N; ++i)
	{
		if (Slots[i].Num > 0 && !Loops[i]) { Loops[i] = MakeLoop(ENagaraSound(i)); }
	}
	if (UAudioComponent* Bed = Loops[int32(ENagaraSound::AmbForest)]; Bed && !bMenuLevel)
	{
		Bed->FadeIn(FadeSeconds, 1.f, 0.f);
	}
	if (UAudioComponent* Fire = Loops[int32(ENagaraSound::FireLoop)])
	{
		Fire->bAllowSpatialization = true;
		Fire->AttenuationSettings = Attenuations[int32(ENagaraSound::FireLoop)];
	}
	PlayingMusic = ENagaraMusicState::None;
	PollWorld(0.f);
}

UAudioComponent* UNagaraAudioSubsystem::MakeLoop(ENagaraSound Event)
{
	const FSlot& Slot = Slots[int32(Event)];
	USoundBase* S = Pool.IsValidIndex(Slot.Start) ? Pool[Slot.Start] : nullptr;
	UWorld* World = GetWorld();
	if (!S || !World) { return nullptr; }
	UAudioComponent* C = UGameplayStatics::CreateSound2D(World, S, 1.f, 1.f, 0.f, nullptr, false, /*bAutoDestroy*/ false);
	if (C)
	{
		C->bIsUISound = false; // paused with the game
		C->bIsMusic = NagaraAudio::Spec(Event).Group == ENagaraSoundGroup::Music;
	}
	return C;
}

void UNagaraAudioSubsystem::PlayEvent(ENagaraSound Event, const FVector& At, float VolumeScale)
{
	const int32 I = int32(Event);
	if (!bActive || !bLoaded || I < 0 || I >= int32(ENagaraSound::Count)) { return; }
	FSlot& Slot = Slots[I];
	if (Slot.Num <= 0) { return; } // silent: nothing dropped in for this event yet
	const FNagaraSoundSpec& Sp = NagaraAudio::Spec(Event);
	const int32 Pick = NagaraAudio::PickVariation(Slot.Num, Slot.Last, FMath::FRand());
	Slot.Last = Pick;
	USoundBase* S = Pool.IsValidIndex(Slot.Start + Pick) ? Pool[Slot.Start + Pick].Get() : nullptr;
	UWorld* World = GetWorld();
	if (!S || !World) { return; }
	const float Vol = NagaraAudio::Jitter(Sp.VolumeJitter, FMath::FRandRange(-1.f, 1.f)) * VolumeScale;
	const float Pitch = NagaraAudio::Jitter(Sp.PitchJitter, FMath::FRandRange(-1.f, 1.f));
	if (Sp.InnerCm > 0.f)
	{
		UGameplayStatics::PlaySoundAtLocation(World, S, At, FRotator::ZeroRotator, Vol, Pitch, 0.f, Attenuations[I], Concurrencies[I]);
	}
	else
	{
		UGameplayStatics::PlaySound2D(World, S, Vol, Pitch, 0.f, Concurrencies[I], nullptr, Sp.Group == ENagaraSoundGroup::Interface);
	}
}

// ------------------------------------------------------------------ hero

void UNagaraAudioSubsystem::BindHero(UNagaraCombatComponent* Combat)
{
	if (!bActive || !Combat || Hero.Get() == Combat || !Cast<ANagaraCharacter>(Combat->GetOwner())) { return; }
	Hero = Combat;
	Combat->OnStepStarted.AddUniqueDynamic(this, &UNagaraAudioSubsystem::HandleHeroStep);
	Combat->OnHitReceived.AddUniqueDynamic(this, &UNagaraAudioSubsystem::HandleHeroHit);
	Combat->OnDied.AddUObject(this, &UNagaraAudioSubsystem::HandleHeroDied);
}

void UNagaraAudioSubsystem::HandleHeroStep(FName StepName)
{
	static const FName Light1(TEXT("Light1")), Light2(TEXT("Light2")), Light3(TEXT("Light3"));
	static const FName Heavy(TEXT("Heavy")), Cleave(TEXT("Cleave")), Earth(TEXT("Earthshaker")), Charged(TEXT("ChargedHeavy")), Rising(TEXT("RisingSlash"));
	const FVector At = Hero.IsValid() && Hero->GetOwner() ? Hero->GetOwner()->GetActorLocation() : FVector::ZeroVector;
	if (StepName == Light1 || StepName == Light2 || StepName == Light3)
	{
		PlayEvent(ENagaraSound::HeroSwingLight, At);
	}
	else if (StepName == Heavy || StepName == Cleave || StepName == Earth || StepName == Charged || StepName == Rising)
	{
		PlayEvent(ENagaraSound::HeroSwingHeavy, At);
	}
}

void UNagaraAudioSubsystem::HandleHeroHit(ENagaraHitResult Result)
{
	const FVector At = Hero.IsValid() && Hero->GetOwner() ? Hero->GetOwner()->GetActorLocation() : FVector::ZeroVector;
	switch (Result)
	{
	case ENagaraHitResult::Blocked: PlayEvent(ENagaraSound::Block, At); break;
	case ENagaraHitResult::PerfectBlocked: PlayEvent(ENagaraSound::PerfectBlock, At); break;
	case ENagaraHitResult::GuardBroken: PlayEvent(ENagaraSound::GuardBreak, At); PlayEvent(ENagaraSound::HeroHurt, At); break;
	case ENagaraHitResult::Hit: PlayEvent(ENagaraSound::HeroHurt, At); break;
	default: break;
	}
}

void UNagaraAudioSubsystem::HandleHeroDied()
{
	PlayEvent(ENagaraSound::HeroDeath, Hero.IsValid() && Hero->GetOwner() ? Hero->GetOwner()->GetActorLocation() : FVector::ZeroVector);
}

// ------------------------------------------------------------------ music

void UNagaraAudioSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bActive || !bLoaded) { return; }
	PollTimer += DeltaTime;
	if (PollTimer >= 0.25f)
	{
		PollWorld(PollTimer);
		PollTimer = 0.f;
	}
}

void UNagaraAudioSubsystem::PollWorld(float Dt)
{
	UWorld* World = GetWorld();
	if (!World) { return; }
	FNagaraMusicInput In;
	In.bMenu = bMenuLevel;
	if (!bMenuLevel)
	{
		const APawn* Pawn = UGameplayStatics::GetPlayerPawn(World, 0);
		// shortcut: only the nearest fire is heard; give each its own voice if two fires ever stand close together
		if (UAudioComponent* Fire = Pawn ? Loops[int32(ENagaraSound::FireLoop)].Get() : nullptr)
		{
			const FVector* Near = nullptr;
			float Best = FMath::Square(2000.f);
			for (const FVector& F : Fires)
			{
				const float D = FVector::DistSquared(F, Pawn->GetActorLocation());
				if (D < Best) { Best = D; Near = &F; }
			}
			if (Near) { Fire->SetWorldLocation(*Near); }
			if ((Near != nullptr) != Fire->IsPlaying()) { if (Near) { Fire->Play(); } else { Fire->Stop(); } }
		}
		const ANagaraCharacter* Hero2 = Cast<ANagaraCharacter>(Pawn);
		const UNagaraCombatComponent* HC = Hero2 ? Hero2->GetCombat() : nullptr;
		In.bHeroDead = HC && HC->GetState() == ENagaraCombatState::Dead;
		const UNagaraEnemyCoordinatorSubsystem* Coord = World->GetSubsystem<UNagaraEnemyCoordinatorSubsystem>();
		if (Coord && Pawn)
		{
			const FVector P = Pawn->GetActorLocation();
			const float R2 = CombatRadius * CombatRadius;
			for (const TWeakObjectPtr<ANagaraEnemy>& W : Coord->GetRegisteredEnemies())
			{
				const ANagaraEnemy* E = W.Get();
				if (!E) { continue; }
				if (const ANagaraBoss* B = Cast<ANagaraBoss>(E))
				{
					const ENagaraBossState BS = B->GetBossState();
					if (BS == ENagaraBossState::Dead) { bBossSeenDead = true; }
					else if (BS != ENagaraBossState::Asleep) { In.bBossFight = true; }
					continue;
				}
				if (E->bPassive || !E->IsCombatAlive()) { continue; }
				if (FVector::DistSquared2D(E->GetActorLocation(), P) <= R2) { ++In.EngagedEnemies; }
			}
		}
		const UNagaraRouteSubsystem* Route = World->GetSubsystem<UNagaraRouteSubsystem>();
		In.bVictory = bBossSeenDead || (Route && Route->IsRouteComplete());
	}
	MusicState.Update(Dt, In, MusicTuning);
	SetMusic(PlayableState(MusicState.Current));
}

ENagaraMusicState UNagaraAudioSubsystem::PlayableState(ENagaraMusicState Want) const
{
	// a missing track falls back to the calmer one; Menu, Victory and Death have no fallback (the bed carries on)
	auto Has = [this](ENagaraMusicState S) { const ENagaraSound E = MusicEventFor(S); return E != ENagaraSound::Count && Loops.IsValidIndex(int32(E)) && Loops[int32(E)] != nullptr; };
	if (Want == ENagaraMusicState::Boss && !Has(Want)) { Want = ENagaraMusicState::Combat; }
	if (Want == ENagaraMusicState::Combat && !Has(Want)) { Want = ENagaraMusicState::Explore; }
	return Has(Want) ? Want : ENagaraMusicState::None;
}

void UNagaraAudioSubsystem::SetMusic(ENagaraMusicState NewState)
{
	if (NewState == PlayingMusic) { return; }
	if (PlayingMusic != ENagaraMusicState::None)
	{
		if (UAudioComponent* Old = Loops[int32(MusicEventFor(PlayingMusic))]) { Old->FadeOut(FadeSeconds, 0.f); }
	}
	if (NewState != ENagaraMusicState::None)
	{
		if (UAudioComponent* Next = Loops[int32(MusicEventFor(NewState))]) { Next->FadeIn(FadeSeconds, 1.f, 0.f); }
	}
	PlayingMusic = NewState;
	UE_LOG(LogNagaraAudio, Verbose, TEXT("NAGARA_AUDIO music state %d"), int32(NewState));
}

// ------------------------------------------------------------------ hooks

namespace NagaraAudio
{
	void Play(const UObject* WorldContext, ENagaraSound Event, const FVector& At)
	{
		if (UNagaraAudioSubsystem* A = UNagaraAudioSubsystem::Get(WorldContext)) { A->PlayEvent(Event, At); }
	}

	void AddFire(const UObject* WorldContext, const FVector& At)
	{
		if (UNagaraAudioSubsystem* A = UNagaraAudioSubsystem::Get(WorldContext)) { A->AddFire(At); }
	}

	void BindHero(UNagaraCombatComponent* Combat)
	{
		if (UNagaraAudioSubsystem* A = UNagaraAudioSubsystem::Get(Combat)) { A->BindHero(Combat); }
	}

	void HeroHit(const UObject* WorldContext, ENagaraHitResult Result, const FVector& At)
	{
		switch (Result)
		{
		case ENagaraHitResult::Hit: Play(WorldContext, ENagaraSound::HitFlesh, At); break;
		case ENagaraHitResult::Blocked: Play(WorldContext, ENagaraSound::HitArmour, At); break;
		case ENagaraHitResult::GuardBroken: Play(WorldContext, ENagaraSound::GuardBreak, At); break;
		default: break;
		}
	}
}
