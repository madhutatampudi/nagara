// NAGARA - scripted runtime check of the handcrafted route.

#include "NagaraRouteCheck.h"
#include "NagaraBreakableActor.h"
#include "NagaraCharacter.h"
#include "NagaraCombatComponent.h"
#include "NagaraEncounter.h"
#include "NagaraEnemy.h"
#include "NagaraGate.h"
#include "NagaraPerfGoal.h"
#include "NagaraPhysicsInterfaces.h"
#include "NagaraPressurePlate.h"
#include "NagaraPushableBlock.h"
#include "NagaraRoomModule.h"
#include "NagaraRouteGoal.h"
#include "NagaraRouteSubsystem.h"
#include "NagaraTraps.h"
#include "NagaraWorldTypes.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogNagaraRouteCheck, Log, All);

ANagaraRouteCheck::ANagaraRouteCheck()
{
	PrimaryActorTick.bCanEverTick = true;
	SetActorHiddenInGame(true);
}

void ANagaraRouteCheck::BeginPlay()
{
	Super::BeginPlay();
	bLaunchedFromCommandLine = FParse::Param(FCommandLine::Get(), TEXT("NagaraRouteCheck"));
	bActive = bLaunchedFromCommandLine || bRunInPlay;
	SetActorTickEnabled(bActive);
	if (bActive)
	{
		UE_LOG(LogNagaraRouteCheck, Display, TEXT("NAGARA_CHECK starting route check"));
		EnterStage(EStage::Warmup);
	}
}

void ANagaraRouteCheck::EnterStage(EStage NewStage)
{
	Stage = NewStage;
	StageStart = GetWorld()->GetTimeSeconds();
	Step = 0;
	StepTime = StageStart;
}

void ANagaraRouteCheck::Record(const FString& Name, bool bPass, const FString& Detail)
{
	Rows.Add({ Name, bPass, Detail });
	UE_LOG(LogNagaraRouteCheck, Display, TEXT("NAGARA_CHECK %-14s %s  %s"), *Name, bPass ? TEXT("PASS") : TEXT("FAIL"), *Detail);
}

void ANagaraRouteCheck::Teleport(const FVector& Location, const FVector& LookAt)
{
	ANagaraCharacter* P = Player.Get();
	if (!P)
	{
		return;
	}
	FRotator Facing = (LookAt - Location).GetSafeNormal2D().Rotation();
	Facing.Pitch = 0.f;
	P->GetCharacterMovement()->StopMovementImmediately();
	P->SetActorLocationAndRotation(Location, Facing, false, nullptr, ETeleportType::TeleportPhysics);
	if (APlayerController* PC = Cast<APlayerController>(P->GetController()))
	{
		PC->SetControlRotation(FRotator(-12.f, Facing.Yaw, 0.f));
	}
}

void ANagaraRouteCheck::Screenshot(const FString& Tag)
{
	const FString Path = FPaths::ProjectSavedDir() / TEXT("Screenshots") / FString::Printf(TEXT("NagaraRoute_%s.png"), *Tag);
	FScreenshotRequest::RequestScreenshot(Path, true, false);
}

float ANagaraRouteCheck::PlayerHP() const
{
	const ANagaraCharacter* P = Player.Get();
	return P && P->GetCombat() ? P->GetCombat()->GetHP() : 0.f;
}

void ANagaraRouteCheck::HealPlayer()
{
	if (ANagaraCharacter* P = Player.Get())
	{
		P->GetCombat()->ResetCombat();
	}
}

bool ANagaraRouteCheck::RunEncounterStage(ANagaraEncounter* Encounter, const FString& Name, double T)
{
	if (!Encounter)
	{
		Record(Name, false, TEXT("no encounter assigned"));
		return true;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (Step == 0)
	{
		HealPlayer();
		const FVector Center = Encounter->GetActorLocation();
		Teleport(FVector(Center.X, Center.Y, Center.Z), Center + FVector(1000.f, 0.f, 0.f));
		Step = 1;
		StepTime = Now;
	}
	else if (Step == 1 && Now - StepTime > 1.0)
	{
		bool bGatesClosed = true;
		for (AActor* G : Encounter->LockGates)
		{
			const ANagaraGate* Gate = Cast<ANagaraGate>(G);
			bGatesClosed &= Gate && !Gate->IsOpen();
		}
		int32 Awake = 0;
		for (const ANagaraEnemy* E : Encounter->Enemies)
		{
			Awake += (E && !E->bPassive) ? 1 : 0;
		}
		const bool bStarted = Encounter->GetState() == ENagaraEncounterState::Active;
		Record(Name + TEXT("Start"), bStarted && bGatesClosed && Awake == Encounter->Enemies.Num(),
			FString::Printf(TEXT("state %s, lock gates closed %d, enemies awake %d/%d"),
				*UEnum::GetValueAsString(Encounter->GetState()), bGatesClosed, Awake, Encounter->Enemies.Num()));
		Screenshot(Name + TEXT("Fight"));
		HPBefore = PlayerHP();
		Step = 10;
		StepTime = Now;
	}
	else if (Step == 10)
	{
		// woken raiders must actually come for the player: close the distance and land (or have blocked) a hit
		float Closest = 1.0e9f;
		for (const ANagaraEnemy* E : Encounter->Enemies)
		{
			if (E && Player.IsValid())
			{
				Closest = FMath::Min(Closest, float(FVector::Dist2D(E->GetActorLocation(), Player->GetActorLocation())));
			}
		}
		ClosestEnemy = FMath::Min(ClosestEnemy, Closest);
		const float Lost = HPBefore - PlayerHP();
		if (Lost <= 0.f && Now - StepTime < 20.0)
		{
			return false;
		}
		Record(Name + TEXT("AI"), Lost > 0.f,
			FString::Printf(TEXT("after %.1f s: closest enemy %.0f cm, player lost %.0f HP"), Now - StepTime, ClosestEnemy, Lost));
		ClosestEnemy = 1.0e9f;

		// defeat everyone
		for (ANagaraEnemy* E : Encounter->Enemies)
		{
			if (IsValid(E) && E->IsCombatAlive())
			{
				FNagaraHit Hit;
				Hit.Damage = 5000.f;
				Hit.PoiseDamage = 500.f;
				Hit.bGuardBreak = true;
				Hit.Instigator = Player.Get();
				Hit.Origin = Player.IsValid() ? Player->GetActorLocation() : E->GetActorLocation();
				Hit.ImpactPoint = E->GetActorLocation();
				E->ReceiveCombatHit(Hit);
			}
		}
		Step = 2;
		StepTime = Now;
	}
	else if (Step == 2)
	{
		const bool bCleared = Encounter->GetState() == ENagaraEncounterState::Cleared;
		if (bCleared && Now - StepTime > 2.0)
		{
			bool bAllOpen = true;
			for (AActor* G : Encounter->LockGates)
			{
				const ANagaraGate* Gate = Cast<ANagaraGate>(G);
				bAllOpen &= Gate && Gate->IsOpen() && Gate->GetOpenAlpha() > 0.9f; // physically risen, not just told to open
			}
			for (AActor* G : Encounter->RewardGates)
			{
				const ANagaraGate* Gate = Cast<ANagaraGate>(G);
				bAllOpen &= Gate && Gate->IsOpen() && Gate->GetOpenAlpha() > 0.9f; // physically risen, not just told to open
			}
			Record(Name + TEXT("Clear"), bAllOpen, FString::Printf(TEXT("cleared, %d alive, all gates open %d"), Encounter->CountAlive(), bAllOpen));
			HealPlayer();
			return true;
		}
		if (Now - StepTime > 5.0)
		{
			Record(Name + TEXT("Clear"), false, FString::Printf(TEXT("state %s, %d alive after 5 s"),
				*UEnum::GetValueAsString(Encounter->GetState()), Encounter->CountAlive()));
			HealPlayer();
			return true;
		}
	}
	return false;
}

void ANagaraRouteCheck::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bActive)
	{
		return;
	}

	UWorld* World = GetWorld();
	const double Now = World->GetTimeSeconds();
	const double T = Now - StageStart;
	ANagaraCharacter* P = Player.Get();
	UNagaraRouteSubsystem* Route = World->GetSubsystem<UNagaraRouteSubsystem>();

	if (Stage != EStage::Warmup && Stage != EStage::Done && !P)
	{
		Record(TEXT("Setup"), false, TEXT("player disappeared"));
		EnterStage(EStage::Done);
		return;
	}

	switch (Stage)
	{
	case EStage::Warmup:
	{
		if (T < 2.0)
		{
			return;
		}
		Player = Cast<ANagaraCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
		for (TActorIterator<ANagaraRoomModule> It(World); It; ++It)
		{
			Rooms.Add(*It);
		}
		Rooms.Sort([](const TWeakObjectPtr<ANagaraRoomModule>& A, const TWeakObjectPtr<ANagaraRoomModule>& B) { return A->RouteIndex < B->RouteIndex; });
		if (!Player.IsValid() || Rooms.Num() == 0 || !Route)
		{
			Record(TEXT("Setup"), false, FString::Printf(TEXT("player %d, rooms %d"), Player.IsValid(), Rooms.Num()));
			EnterStage(EStage::Done);
			return;
		}
		EnterStage(EStage::Validate);
		return;
	}

	case EStage::Validate:
	{
		// 1. room graph
		TArray<FNagaraRoomInfo> Infos;
		FString Names;
		for (const TWeakObjectPtr<ANagaraRoomModule>& R : Rooms)
		{
			Infos.Add(R->MakeInfo());
			Names += FString::Printf(TEXT("%d:%s "), R->RouteIndex, *UEnum::GetDisplayValueAsText(R->RoomType).ToString());
		}
		const FString Problem = NagaraWorld::ValidateRoute(Infos);
		Record(TEXT("RouteGraph"), Problem.IsEmpty(), Problem.IsEmpty() ? FString::Printf(TEXT("%d rooms: %s"), Rooms.Num(), *Names.TrimEnd()) : Problem);

		// 2. navigation: every room reaches the next, and the start reaches the goal
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		int32 LinksOk = 0;
		FString LinkDetail;
		for (int32 i = 0; i + 1 < Rooms.Num(); ++i)
		{
			const FVector From = Rooms[i]->GetEntranceWorld(0).GetLocation() + FVector(0, 0, 50);
			const FVector To = Rooms[i + 1]->GetEntranceWorld(0).GetLocation() + FVector(0, 0, 50);
			UNavigationPath* Path = Nav ? UNavigationSystemV1::FindPathToLocationSynchronously(World, From, To, P) : nullptr;
			const bool bOk = Path && Path->IsValid() && !Path->IsPartial();
			LinksOk += bOk ? 1 : 0;
			LinkDetail += FString::Printf(TEXT("%d>%d %s(%.0fm) "), i, i + 1, bOk ? TEXT("ok") : TEXT("BROKEN"), Path ? Path->GetPathLength() / 100.f : 0.f);
		}
		Record(TEXT("RoomLinks"), LinksOk == Rooms.Num() - 1, LinkDetail.TrimEnd());

		if (Goal)
		{
			const FVector From = Rooms[0]->GetEntranceWorld(0).GetLocation() + FVector(0, 0, 50);
			UNavigationPath* Path = Nav ? UNavigationSystemV1::FindPathToLocationSynchronously(World, From, Goal->GetActorLocation(), P) : nullptr;
			const bool bOk = Path && Path->IsValid() && !Path->IsPartial();
			Record(TEXT("StartToGoal"), bOk, FString::Printf(TEXT("path %s, %.0f m, %d points"), bOk ? TEXT("complete") : TEXT("missing/partial"),
				Path ? Path->GetPathLength() / 100.f : 0.f, Path ? Path->PathPoints.Num() : 0));
		}
		else
		{
			Record(TEXT("StartToGoal"), false, TEXT("no goal assigned"));
		}

		// 3. enemies stand on the navmesh (not inside geometry)
		int32 Enemies = 0;
		int32 OnNav = 0;
		FString Off;
		for (TActorIterator<ANagaraEnemy> It(World); It; ++It)
		{
			++Enemies;
			FNavLocation Out;
			const FVector Feet = It->GetActorLocation() - FVector(0, 0, It->GetSimpleCollisionHalfHeight());
			if (Nav && Nav->ProjectPointToNavigation(Feet, Out, FVector(60.f, 60.f, 150.f)))
			{
				++OnNav;
			}
			else
			{
				Off += It->GetName() + TEXT(" ");
			}
		}
		Record(TEXT("EnemySpawns"), Enemies > 0 && OnNav == Enemies, FString::Printf(TEXT("%d/%d on navmesh %s"), OnNav, Enemies, *Off));

		RoomCursor = 0;
		EnterStage(EStage::RoomTour);
		return;
	}

	case EStage::RoomTour:
	{
		if (RoomCursor >= Rooms.Num())
		{
			Record(TEXT("RoomTour"), RoomsOk == Rooms.Num(), FString::Printf(TEXT("%d/%d rooms reported entry. %s"), RoomsOk, Rooms.Num(), *RoomsDetail.TrimEnd()));
			// perf spots: first, middle and last room entrances, looking into the room
			for (int32 Idx : { 0, Rooms.Num() / 2, Rooms.Num() - 1 })
			{
				const FTransform E = Rooms[Idx]->GetEntranceWorld(0);
				PerfSpots.Add(E.GetLocation() + FVector(0, 0, 100));
				PerfLooks.Add(E.GetLocation() + E.GetRotation().GetForwardVector() * 1500.f + FVector(0, 0, 100));
				PerfRooms.Add(Rooms[Idx]->RouteIndex);
			}
			PerfCursor = 0;
			EnterStage(EStage::Perf);
			return;
		}
		ANagaraRoomModule* Room = Rooms[RoomCursor].Get();
		if (Step == 0)
		{
			const FTransform E = Room->GetEntranceWorld(0);
			Teleport(E.GetLocation() + FVector(0, 0, 100), E.GetLocation() + E.GetRotation().GetForwardVector() * 1500.f);
			Step = 1;
			StepTime = Now;
		}
		else if (Step == 1 && Now - StepTime > 0.8)
		{
			const bool bOk = Route->GetCurrentRoom() == Room;
			RoomsOk += bOk ? 1 : 0;
			RoomsDetail += FString::Printf(TEXT("%d:%s "), Room->RouteIndex, bOk ? TEXT("ok") : TEXT("missed"));
			Screenshot(FString::Printf(TEXT("Room%d"), Room->RouteIndex));
			Step = 2;
			StepTime = Now;
		}
		else if (Step == 2 && Now - StepTime > 0.4)
		{
			++RoomCursor;
			Step = 0;
		}
		return;
	}

	case EStage::Perf:
	{
		if (PerfCursor >= PerfSpots.Num())
		{
			const float FpsGoal = NagaraWorld::PerfGoalFps(MinAverageFPS);
			Record(TEXT("Perf"), PerfLowestAvg >= FpsGoal, FString::Printf(TEXT("%s(min avg needed %.0f)"), *PerfDetail, FpsGoal));
			EnterStage(EStage::Secret);
			return;
		}
		if (Step == 0)
		{
			Teleport(PerfSpots[PerfCursor], PerfLooks[PerfCursor]);
			Step = 1;
			StepTime = Now;
		}
		else if (Step == 1 && Now - StepTime > 1.0)
		{
			Step = 2;
			PerfSampleStart = FPlatformTime::Seconds();
			PerfFrames = 0;
			PerfWorstMs = 0.f;
		}
		else if (Step == 2)
		{
			++PerfFrames;
			PerfWorstMs = FMath::Max(PerfWorstMs, float(FApp::GetDeltaTime() * 1000.0));
			const double Elapsed = FPlatformTime::Seconds() - PerfSampleStart;
			if (Elapsed >= 3.0)
			{
				const float Avg = float(PerfFrames / Elapsed);
				PerfLowestAvg = FMath::Min(PerfLowestAvg, Avg);
				PerfDetail += FString::Printf(TEXT("room%d %.0f fps (worst %.1f ms); "), PerfRooms[PerfCursor], Avg, PerfWorstMs);
				Screenshot(FString::Printf(TEXT("Perf%d"), PerfCursor));
				++PerfCursor;
				Step = 0;
			}
		}
		return;
	}

	case EStage::Secret:
	{
		if (!SecretWall || !SecretRelic)
		{
			Record(TEXT("Secret"), false, TEXT("secret wall or relic not assigned"));
			EnterStage(EStage::Glade);
			return;
		}
		const FVector Wall = SecretWall->GetActorLocation();
		const FVector Away = (Wall - SecretRelic->GetActorLocation()).GetSafeNormal2D();
		if (Step == 0)
		{
			Teleport(FVector(Wall.X, Wall.Y, 0.f) + Away * 300.f + FVector(0, 0, 100), Wall);
			Step = 1;
			StepTime = Now;
		}
		else if (Step == 1 && Now - StepTime > 0.5)
		{
			// a charged heavy delivers ~36000; the arena's combat check covers the attack itself
			INagaraImpactReceiver::Execute_ReceiveImpact(SecretWall, -Away * 40000.f, Wall, P);
			Step = 2;
			StepTime = Now;
		}
		else if (Step == 2 && Now - StepTime > 1.5)
		{
			Screenshot(TEXT("SecretWall"));
			const FVector Relic = SecretRelic->GetActorLocation();
			Teleport(Relic + FVector(0, 0, 20), Relic + FVector(100, 0, 0));
			Step = 3;
			StepTime = Now;
		}
		else if (Step == 3 && Now - StepTime > 0.8)
		{
			Record(TEXT("Secret"), SecretWall->IsBroken() && SecretRelic->IsCollected() && Route->GetSecretsFound() == 1,
				FString::Printf(TEXT("wall broken %d, relic collected %d, secrets %d"), SecretWall->IsBroken(), SecretRelic->IsCollected(), Route->GetSecretsFound()));
			EnterStage(EStage::Glade);
		}
		return;
	}

	case EStage::Glade:
		if (RunEncounterStage(GladeEncounter, TEXT("Glade"), T))
		{
			EnterStage(EStage::Spikes);
		}
		return;

	case EStage::Spikes:
	{
		if (!SpikeTrap)
		{
			Record(TEXT("SpikeTrap"), false, TEXT("not assigned"));
			EnterStage(EStage::Swing);
			return;
		}
		if (Step == 0)
		{
			HealPlayer();
			HPBefore = PlayerHP();
			const FVector L = SpikeTrap->GetActorLocation();
			Teleport(L + FVector(0, 0, 20), L + FVector(1000, 0, 0));
			Step = 1;
			StepTime = Now;
		}
		else if (Step == 1)
		{
			const float Cycle = SpikeTrap->RestTime + SpikeTrap->WarnTime + SpikeTrap->UpTime + SpikeTrap->DownTime;
			if (PlayerHP() < HPBefore || Now - StepTime > Cycle + 0.5)
			{
				Record(TEXT("SpikeTrap"), PlayerHP() < HPBefore, FString::Printf(TEXT("HP %.0f -> %.0f after %.1f s"), HPBefore, PlayerHP(), Now - StepTime));
				HealPlayer();
				EnterStage(EStage::Swing);
			}
		}
		return;
	}

	case EStage::Swing:
	{
		if (!SwingTrap)
		{
			Record(TEXT("SwingTrap"), false, TEXT("not assigned"));
			EnterStage(EStage::Puzzle);
			return;
		}
		if (Step == 0)
		{
			HealPlayer();
			HPBefore = PlayerHP();
			// stand right under the pivot, where the log passes at the bottom of its swing
			const FVector L = SwingTrap->GetActorLocation();
			Teleport(L + FVector(0, 0, 100), L + FVector(1000, 0, 100));
			Step = 1;
			StepTime = Now;
		}
		else if (Step == 1)
		{
			if (PlayerHP() < HPBefore || Now - StepTime > SwingTrap->Period + 0.5)
			{
				Record(TEXT("SwingTrap"), PlayerHP() < HPBefore, FString::Printf(TEXT("HP %.0f -> %.0f after %.1f s"), HPBefore, PlayerHP(), Now - StepTime));
				Screenshot(TEXT("SwingTrap"));
				HealPlayer();
				EnterStage(EStage::Puzzle);
			}
		}
		return;
	}

	case EStage::Puzzle:
	{
		if (!PuzzlePlate || !PuzzleBlock || !PuzzleGate)
		{
			Record(TEXT("Puzzle"), false, TEXT("plate, block or gate not assigned"));
			EnterStage(EStage::Shrine);
			return;
		}
		const FVector Plate = PuzzlePlate->GetActorLocation();
		const FVector Block = PuzzleBlock->GetActorLocation();
		if (Step == 0)
		{
			const bool bStartClosed = !PuzzlePlate->IsActive() && !PuzzleGate->IsOpen();
			if (!bStartClosed)
			{
				Record(TEXT("PuzzleStart"), false, TEXT("plate already pressed or gate already open"));
			}
			const FVector Dir = (Plate - Block).GetSafeNormal2D();
			Teleport(FVector(Block.X, Block.Y, PuzzleBlock->GetActorLocation().Z + 25.f) - Dir * 170.f, Block);
			StartBlockDist = FVector::Dist2D(Block, Plate);
			StartHeroPos = P->GetActorLocation();
			Step = 1;
			StepTime = Now;
		}
		else if (Step == 1)
		{
			// walk into the block, steering so the block travels toward the plate
			const FVector ToPlate = (Plate - Block).GetSafeNormal2D();
			const FVector Behind = Block - ToPlate * 120.f;
			const FVector ToBehind = (Behind - P->GetActorLocation()) * FVector(1, 1, 0);
			const FVector Move = (ToPlate + ToBehind.GetClampedToMaxSize(100.f) / 100.f).GetSafeNormal2D();
			P->AddMovementInput(Move, 1.f);
			if (PuzzlePlate->IsActive())
			{
				Step = 2;
				HPBefore = float(Now - StepTime); // reuse: push time
				StepTime = Now;
			}
			else if (Now - StepTime > 15.0)
			{
				Record(TEXT("Puzzle"), false, FString::Printf(TEXT("block still %.0f cm from the plate after 15 s (block started %.0f cm away; hero %.0f cm from block, hero moved %.0f cm, hero speed %.0f cm/s)"),
					FVector::Dist2D(Block, Plate), StartBlockDist, FVector::Dist2D(P->GetActorLocation(), Block), FVector::Dist2D(P->GetActorLocation(), StartHeroPos), P->GetVelocity().Size2D()));
				Screenshot(TEXT("PuzzleFail"));
				EnterStage(EStage::Shrine);
			}
		}
		else if (Step == 2 && (PuzzleGate->GetOpenAlpha() > 0.9f || Now - StepTime > 4.0))
		{
			Record(TEXT("Puzzle"), PuzzleGate->IsOpen() && PuzzleGate->GetOpenAlpha() > 0.9f, FString::Printf(TEXT("block pushed onto plate in %.1f s, plate mass %.0f kg, gate risen %.0f%%"),
				HPBefore, PuzzlePlate->GetMassOnPlate(), PuzzleGate->GetOpenAlpha() * 100.f));
			Screenshot(TEXT("Puzzle"));
			EnterStage(EStage::Shrine);
		}
		return;
	}

	case EStage::Shrine:
		if (RunEncounterStage(ShrineEncounter, TEXT("Shrine"), T))
		{
			EnterStage(EStage::Goal);
		}
		return;

	case EStage::Goal:
	{
		if (!Goal)
		{
			Record(TEXT("Goal"), false, TEXT("not assigned"));
			EnterStage(EStage::Done);
			return;
		}
		if (Step == 0)
		{
			const FVector L = Goal->GetActorLocation();
			Teleport(L - FVector(250, 0, 0), L);
			Step = 1;
			StepTime = Now;
		}
		else if (Step == 1 && Now - StepTime > 0.5)
		{
			Teleport(Goal->GetActorLocation(), Goal->GetActorLocation() + FVector(100, 0, 0));
			Step = 2;
			StepTime = Now;
		}
		else if (Step == 2 && Now - StepTime > 1.0)
		{
			Record(TEXT("Goal"), Route->IsRouteComplete(), FString::Printf(TEXT("route complete %d, %d rooms visited, secrets %d"),
				Route->IsRouteComplete(), Route->GetRoomsVisited(), Route->GetSecretsFound()));
			Screenshot(TEXT("Goal"));
			EnterStage(EStage::Done);
		}
		return;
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
			FPlatformMisc::RequestExit(false, TEXT("NagaraRouteCheck"));
		}
		return;
	}
}

void ANagaraRouteCheck::Finish()
{
	int32 Passed = 0;
	FString Csv = TEXT("Check,Result,Detail\n");
	for (const FRow& R : Rows)
	{
		Passed += R.bPass ? 1 : 0;
		Csv += FString::Printf(TEXT("%s,%s,\"%s\"\n"), *R.Name, R.bPass ? TEXT("PASS") : TEXT("FAIL"), *R.Detail.Replace(TEXT("\""), TEXT("'")));
	}
	const FString Path = FPaths::ProjectSavedDir() / TEXT("Profiling") /
		FString::Printf(TEXT("NagaraRouteCheck_%s.csv"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	FFileHelper::SaveStringToFile(Csv, *Path);
	UE_LOG(LogNagaraRouteCheck, Display, TEXT("NAGARA_CHECK SUMMARY %d/%d passed -> %s"), Passed, Rows.Num(), *Path);
}
