// NAGARA - coordinates enemy attack tokens (caps simultaneous attackers) and serves live enemy threat/posture state to HUD.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "NagaraEnemyRules.h"
#include "NagaraEnemyCoordinatorSubsystem.generated.h"

class ANagaraEnemy;

UCLASS()
class UNagaraEnemyCoordinatorSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:

	void RegisterEnemy(ANagaraEnemy* Enemy);
	void UnregisterEnemy(ANagaraEnemy* Enemy);

	/** Tries to grant an attack token to Enemy; releases stale leases automatically. */
	bool TryAcquireAttackToken(ANagaraEnemy* Enemy, int32 TokenCost, bool bRanged = false);
	void ReleaseAttackToken(ANagaraEnemy* Enemy, int32 TokenCost, bool bRanged = false);

	const TArray<TWeakObjectPtr<ANagaraEnemy>>& GetRegisteredEnemies() const { return Enemies; }
	int32 GetActiveTokenCount() const { return Pool.ActiveTokens; }

private:

	struct FLease
	{
		TWeakObjectPtr<ANagaraEnemy> Enemy;
		int32 Cost = 1;
		bool bRanged = false;
		double ExpiresAt = 0.0;
	};

	void PruneExpiredLeases(double Now);
	double WorldNow() const;

	UPROPERTY()
	TArray<TWeakObjectPtr<ANagaraEnemy>> Enemies;

	TArray<FLease> Leases;
	FNagaraTokenPoolState Pool;
	FNagaraTokenConfig Config;
};
