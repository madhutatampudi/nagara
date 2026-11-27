// NAGARA - enemy attack-token coordinator and HUD registry.

#include "NagaraEnemyCoordinatorSubsystem.h"
#include "NagaraEnemy.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarMaxAttackTokens(
	TEXT("nagara.AI.MaxAttackTokens"), 2,
	TEXT("Maximum combined attack tokens held simultaneously by nearby enemies (1..6)"));

void UNagaraEnemyCoordinatorSubsystem::RegisterEnemy(ANagaraEnemy* Enemy)
{
	if (Enemy && !Enemies.Contains(Enemy))
	{
		Enemies.Add(Enemy);
	}
}

void UNagaraEnemyCoordinatorSubsystem::UnregisterEnemy(ANagaraEnemy* Enemy)
{
	ReleaseAttackToken(Enemy, 1, false);
	Enemies.RemoveAll([Enemy](const TWeakObjectPtr<ANagaraEnemy>& Ptr)
	{
		return !Ptr.IsValid() || Ptr.Get() == Enemy;
	});
}

double UNagaraEnemyCoordinatorSubsystem::WorldNow() const
{
	const UWorld* W = GetWorld();
	return W ? W->GetTimeSeconds() : 0.0;
}

void UNagaraEnemyCoordinatorSubsystem::PruneExpiredLeases(double Now)
{
	for (int32 i = Leases.Num() - 1; i >= 0; --i)
	{
		const FLease& L = Leases[i];
		if (!L.Enemy.IsValid() || !L.Enemy->IsCombatAlive() || Now >= L.ExpiresAt)
		{
			NagaraEnemyRules::ReleaseToken(Pool, L.Cost, L.bRanged);
			Leases.RemoveAtSwap(i);
		}
	}
}

bool UNagaraEnemyCoordinatorSubsystem::TryAcquireAttackToken(ANagaraEnemy* Enemy, int32 TokenCost, bool bRanged)
{
	if (!Enemy)
	{
		return false;
	}
	const double Now = WorldNow();
	PruneExpiredLeases(Now);

	// Already holds a token: refresh lease rather than double-charging
	for (FLease& L : Leases)
	{
		if (L.Enemy.Get() == Enemy)
		{
			L.ExpiresAt = Now + Config.TokenLeaseTimeout;
			return true;
		}
	}

	FNagaraTokenConfig Effective = Config;
	Effective.MaxAttackTokens = FMath::Clamp(CVarMaxAttackTokens.GetValueOnGameThread(), 1, 6);
	if (!NagaraEnemyRules::TryAcquireToken(Pool, TokenCost, bRanged, Now, Effective))
	{
		return false;
	}
	Leases.Add({ Enemy, FMath::Max(1, TokenCost), bRanged, Now + Config.TokenLeaseTimeout });
	return true;
}

void UNagaraEnemyCoordinatorSubsystem::ReleaseAttackToken(ANagaraEnemy* Enemy, int32 TokenCost, bool bRanged)
{
	for (int32 i = Leases.Num() - 1; i >= 0; --i)
	{
		if (!Leases[i].Enemy.IsValid() || Leases[i].Enemy.Get() == Enemy)
		{
			NagaraEnemyRules::ReleaseToken(Pool, Leases[i].Cost, Leases[i].bRanged);
			Leases.RemoveAtSwap(i);
		}
	}
}
