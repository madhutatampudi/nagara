// NAGARA - base actor for the four Astra effects: a budgeted, mobile-friendly CPU particle system drawn with
// our own instanced meshes and ink material (/Game/Combat/FX, made by Tools/Blender/build_astra_fx.py, Tools/UIArt/src/fx_art.py
// and Tools/Python/astra_fx_import.py; no Niagara), a light pulse, ground marks (decals, so they follow slopes), and helpers that send hits back to the caster's combat component. Subclasses own the gameplay shape.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NagaraAstraTypes.h"
#include "NagaraAstraEffect.generated.h"

class UDecalComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UPrimitiveComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTexture2D;
class UNagaraCombatComponent;

/** Which instanced mesh a particle is drawn with */
namespace NagaraAstraPool
{
	enum Type : uint8
	{
		Energy, Gold,      // needles of light
		Stone,             // broken rock
		Ring, GoldRing,    // shock walls: scale = radius and height in metres
		Crystal,           // obsidian spikes growing along +Z
		Smoke,             // ink billows (use FaceCamera)
		Bolt,              // lightning, standing on its spawn point
		Count
	};
}

/** Particle behaviour flags */
namespace NagaraAstraParticleFlags
{
	enum : uint8
	{
		None = 0,
		Stretch = 1,     // long axis follows the velocity (sparks, streaks)
		FlattenOut = 2,  // fades out by flattening Z only (rings, ground cracks)
		ThinOut = 4,     // fades out by thinning X/Y only (light pillars)
		NoGrow = 8,      // starts at full size (the grow-in is part of Scale0 -> Scale1)
		FaceCamera = 16, // a flat card turned to the viewer
		KeepSize = 32    // does not shrink at the end: the ink material burns it away instead
	};
}

struct FNagaraAstraParticle
{
	FVector Pos = FVector::ZeroVector;
	FVector Vel = FVector::ZeroVector;
	FQuat Rot = FQuat::Identity;
	FVector SpinAxis = FVector::UpVector;
	FVector Scale0 = FVector::OneVector;
	FVector Scale1 = FVector::OneVector;
	float SpinRad = 0.f;   // rad/s
	float Seed = 0.f;      // 0..1, varies the material and a card's roll
	float Age = 0.f;
	float Life = 0.f;      // 0 = dead slot
	float Gravity = 0.f;   // cm/s^2 (negative = falls)
	float Drag = 0.f;      // 1/s, exponential
	uint8 Flags = 0;
};

/** One of the Astras' bending pictures: the sheet, what it starts as, the painting, and the way its strands run */
USTRUCT()
struct FNagaraPaintMorph
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<UStaticMesh> Mesh;
	UPROPERTY() TObjectPtr<UTexture2D> From;
	UPROPERTY() TObjectPtr<UTexture2D> To;
	UPROPERTY() TObjectPtr<UTexture2D> Flow;
};

/** A thing an Astra may hit */
struct FNagaraAstraCandidate
{
	TWeakObjectPtr<AActor> Actor;
	TWeakObjectPtr<UPrimitiveComponent> Comp;
	FVector Location = FVector::ZeroVector;
	bool bDone = false;
};

UCLASS(Abstract)
class ANagaraAstraEffect : public AActor
{
	GENERATED_BODY()

public:
	/** Draws one speck of each Astra material at the hero's feet when the level starts: the first use of a material shows late (or white for a frame) */
	static void WarmUp(AActor* Hero);

	ANagaraAstraEffect();

	/** Starts the effect at the actor's location. Aim is the horizontal cast direction. */
	void StartAstra(UNagaraCombatComponent* InCombat, const FNagaraAstraSpec& InSpec, const FVector& InAim);

	virtual void Tick(float DeltaSeconds) override;

	/** Divine Bastion hooks (base: nothing) */
	virtual void OnBarrierAbsorb(const FVector& From) {}
	virtual void BreakBarrier() {}

	/** Live particles over all pools (budget checks and tests) */
	int32 GetLiveParticleCount() const;

	const FNagaraAstraSpec& GetSpec() const { return Spec; }

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Called once from StartAstra after pools are ready */
	virtual void BeginAstra() {}

	/** Gameplay / emission per frame (DeltaSeconds already includes time dilation) */
	virtual void TickAstra(float DeltaSeconds) {}

	/** True once the gameplay part is over; the actor then lingers only until its particles and light are gone */
	virtual bool IsAstraDone() const { return true; }

	// ---------------- components ----------------

	UPROPERTY(VisibleAnywhere, Category="Astra")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UPointLightComponent> Light;

	/** Emerald shards, motes, crescent segments */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> EnergyPool;

	/** Gold sparks and rune tiles (the gold accents) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> GoldPool;

	/** Rock chunks thrown out of the ground */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> StonePool;

	/** Walls of torn light racing outward (emerald, accent) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> RingPool;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> GoldRingPool;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> CrystalPool;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> SmokePool;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UInstancedStaticMeshComponent> BoltPool;

	/** One big moving piece: the Breaker's front, the serpent's head. Hidden until an effect uses it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Astra")
	TObjectPtr<UStaticMeshComponent> Shape;

	// ---------------- look (phase6_astras.py assigns the emissive materials) ----------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	TObjectPtr<UMaterialInterface> EnergyMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	TObjectPtr<UMaterialInterface> GoldMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	TObjectPtr<UMaterialInterface> StoneMaterial;

	/** Drawn look: dark outline, coloured body, pale core; eroded by the particle's life (M_FX_Ink) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	TObjectPtr<UMaterialInterface> InkMaterial;

	/** The same for marks on the ground (M_FX_InkDecal) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	TObjectPtr<UMaterialInterface> GroundMaterial;

	/** Upright painted layers (M_FX_Paint) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	TObjectPtr<UMaterialInterface> PaintMaterial;
	UPROPERTY() TObjectPtr<UStaticMesh> PaintMesh;
	UPROPERTY() TObjectPtr<UMaterialInterface> MorphMaterial;   // M_FX_PaintMorph
	UPROPERTY() FNagaraPaintMorph SplashArt;                    // the crown of white water, shared by the two water Astras

	/** Near-black crystal lit from inside (M_FX_Obsidian) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	TObjectPtr<UMaterialInterface> ObsidianMaterial;

	/** The drawn shapes the ink material shows */
	UPROPERTY() TObjectPtr<UTexture2D> StreakTex;
	UPROPERTY() TObjectPtr<UTexture2D> CrackTex;
	UPROPERTY() TObjectPtr<UTexture2D> SealTex;
	UPROPERTY() TObjectPtr<UTexture2D> PuffTex;
	UPROPERTY() TObjectPtr<UTexture2D> PetalTex;
	UPROPERTY() TObjectPtr<UTexture2D> BoltTex;
	UPROPERTY() TObjectPtr<UTexture2D> SplashTex;
	UPROPERTY() TObjectPtr<UTexture2D> RippleTex;

	/** The second ring pool stands as a torn crown (water, dust) in this colour instead of a gold wall of light.
	 *  Alpha = how much pale foam it carries, 0 = off */
	FLinearColor CrownColor = FLinearColor(0.f, 0.f, 0.f, 0.f);

	/** Brightness of the ink and obsidian pieces */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0))
	float InkGlow = 1.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	FLinearColor SmokeColor = FLinearColor(0.012f, 0.03f, 0.025f);

	/** How much of the light pulse reaches the world */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0))
	float LightGain = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	FLinearColor EnergyColor = FLinearColor(0.04f, 1.f, 0.38f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	FLinearColor GoldColor = FLinearColor(1.f, 0.7f, 0.18f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look")
	FLinearColor StoneColor = FLinearColor(0.16f, 0.14f, 0.12f);

	/** Emissive multiplier sent to the materials' "Glow" parameter */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0))
	float Glow = 10.f;

	/** Pool sizes before the nagara.Astra.ParticleScale budget is applied */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=0, ClampMax=512))
	int32 EnergyCapacity = 96;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=0, ClampMax=512))
	int32 GoldCapacity = 48;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=0, ClampMax=512))
	int32 StoneCapacity = 40;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=0, ClampMax=128))
	int32 RingCapacity = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=0, ClampMax=128))
	int32 CrystalCapacity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=0, ClampMax=128))
	int32 SmokeCapacity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Budget", meta=(ClampMin=0, ClampMax=64))
	int32 BoltCapacity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Astra|Look", meta=(ClampMin=0, Units="cm"))
	float LightRadius = 1600.f;

	// ---------------- particle helpers ----------------

	/** Returns false when the pool is full (the spawn is skipped rather than popping an older particle) */
	bool SpawnParticle(uint8 Pool, const FVector& Pos, const FVector& Vel, const FVector& Scale0, const FVector& Scale1,
		float Life, float Gravity = 0.f, float Drag = 0.f, float SpinDegPerSec = 0.f, uint8 Flags = 0, const FQuat& Rot = FQuat::Identity);

	/**
	 *  A painted layer that stands upright on Foot and turns to the viewer. Age drives everything: it appears over In, burns away over
	 *  Out, grows from Grow to full height. The picture may be moved afterwards through FindPaint.
	 */
	struct FPaint
	{
		TWeakObjectPtr<UStaticMeshComponent> Comp;
		TWeakObjectPtr<UMaterialInstanceDynamic> MID;
		TWeakObjectPtr<const AActor> Follow;  // stands at this actor's feet instead
		FVector Foot = FVector::ZeroVector;
		FVector Vel = FVector::ZeroVector;
		FVector Toward = FVector::ZeroVector; // world direction the picture's right side points to (zero = as painted)
		float Height = 300.f, Aspect = 1.f, Grow = 0.6f;
		float Drift = 0.f, Side = 0.f;        // cm/s and cm along the viewer's right
		float Push = 0.f;                     // cm away from the viewer
		float Age = 0.f, Life = 1.f, In = 0.1f, Out = 0.4f;
		int32 Id = 0;
		// a bending picture (SpawnMorph): 0..1 from its first stage to the painting, the two swings round it, and 0..1 to its last stage
		bool bMorph = false;
		float Morph = 1.f, SwingC = 0.f, SwingD = 0.f, End = 0.f;
		float Rise = 0.f, Fall = 0.f;         // seconds: Morph runs up by itself after the start, End before the end (0 = the owner drives them)
	};
	/** A painted layer on a bending sheet (Tools/UIArt/src/paint_morph.py): one picture that grows, swings and falls without a swap */
	FPaint* SpawnMorph(const FNagaraPaintMorph& Art, const FVector& Foot, float Height, float Life, float In, float Out, float Glow, float Rise = 0.f, float Fall = 0.f, float Reveal = 0.f);
	static FNagaraPaintMorph MorphArt(const TCHAR* Name, const TCHAR* From, const TCHAR* To);
	/** Where a spot of the painting (0..1, v down) is in the world */
	static FVector PaintPoint(const FPaint& P, float U, float V);
	/** Drops torn off along a line of the painting, thrown against its right side and up */
	void SpawnSpray(const FPaint& P, const FVector2f& From, const FVector2f& To, int32 Num, float Back, float Up);
	FPaint* SpawnPaint(UTexture2D* Tex, const FVector& Foot, float Height, float Life, float In, float Out, float Glow = 1.f, float Reveal = 0.f, float Wobble = 0.008f);
	FPaint* FindPaint(int32 Id) { return Paints.FindByPredicate([Id](const FPaint& P) { return P.Id == Id; }); }
	static UTexture2D* PaintTex(const TCHAR* Name);

	/** A wall of torn light running outward over the ground */
	void SpawnRing(const FVector& Center, float RadiusFrom, float RadiusTo, float Life, float Height = 60.f, bool bGold = false);

	/** Obsidian spikes bursting out of the ground at Pos, leaning along Lean */
	void SpawnCrystal(const FVector& Pos, const FVector& Lean, float LeanDegrees, float Height, float Life);

	/** Ink billows rolling out along the ground (zero Dir = all around) */
	void SpawnSmoke(const FVector& Center, int32 Num, const FVector& Dir, float Speed, float SizeFrom, float SizeTo, float Life, float Spread = 40.f);

	/** Radial burst of stretched sparks */
	void SpawnSparks(uint8 Pool, const FVector& Center, int32 Num, float SpeedMin, float SpeedMax, float UpBias, float Life, float Size = 0.06f);

	/** Tumbling chunks thrown along Dir (zero Dir = all around) */
	void SpawnChunks(uint8 Pool, const FVector& Center, int32 Num, const FVector& Dir, float SpeedMin, float SpeedMax, float Lift, float SizeMin, float SizeMax, float Life);

	/** Eased light flash at Location */
	void PulseLight(const FVector& Location, float Intensity, float Duration);

	/** A mark on the ground: drawn in over In seconds, burnt away over the last Out seconds. Returns its index. */
	void SpawnMark(UTexture2D* Tex, const FVector& Location, float Radius, float Yaw, float Life, float In, float Out, const FLinearColor& Color,
		float Brightness, float SpinDegPerSec = 0.f, USceneComponent* Follow = nullptr);

	/** Number of particles to emit after the budget scale (at least Min) */
	int32 Budget(int32 Num, int32 Min = 1) const;

	/** Material instance helper ("Color" and "Glow" parameters) */
	UMaterialInstanceDynamic* MakeMID(UMaterialInterface* Base, const FLinearColor& Color, float InGlow, UTexture2D* Tex = nullptr);

	/** A mesh of ours from /Game/Combat/FX (constructor only) */
	static UStaticMesh* FXMesh(const TCHAR* Name);

	// ---------------- gameplay helpers ----------------

	/** Overlap query for everything an Astra can affect, owner excluded */
	void GatherCandidates(const FVector& Center, float Radius, TArray<FNagaraAstraCandidate>& Out) const;

	/** Sends one hit to the combat component; respects the per-cast prop budget. Returns true if a fighter was hit. */
	bool ApplyHit(AActor* Target, UPrimitiveComponent* Comp, float BaseDamage, float ForceScale, const FVector& PushDir, const FVector& ImpactPoint, bool bPlayHitFeel);

	/** Ground height below Location (falls back to Location.Z) */
	float GroundZ(const FVector& Location) const;

	TWeakObjectPtr<UNagaraCombatComponent> Combat;
	FNagaraAstraSpec Spec;
	FVector Aim = FVector::ForwardVector;
	FVector Origin = FVector::ZeroVector;
	float Age = 0.f;
	float SizeScale = 1.f;
	FRandomStream Rng;

private:

	struct FPool
	{
		UInstancedStaticMeshComponent* ISM = nullptr;
		TArray<FNagaraAstraParticle> Particles;
		TArray<FTransform> Transforms;
		int32 Cursor = 0;
		int32 Live = 0;
		bool bDirty = false;
	};

	void InitPool(uint8 Index, UInstancedStaticMeshComponent* ISM, int32 Capacity, UMaterialInterface* Material, const FLinearColor& Color, float InGlow);
	void UpdatePools(float DeltaSeconds);
	void UpdateLight(float DeltaSeconds);
	void UpdatePaints(float DeltaSeconds);
	TArray<FPaint> Paints;
	int32 NextPaint = 0;
	void UpdateMarks(float DeltaSeconds);

	struct FMark
	{
		TWeakObjectPtr<UDecalComponent> Decal;
		TWeakObjectPtr<UMaterialInstanceDynamic> MID;
		float Age = 0.f, Life = 1.f, In = 0.1f, Out = 1.f, Spin = 0.f;
	};
	TArray<FMark> Marks;

	FPool Pools[NagaraAstraPool::Count];
	int32 PropsPushed = 0;
	float LightPeak = 0.f;
	float LightAge = 0.f;
	float LightDuration = 0.f;
	bool bStarted = false;
};
