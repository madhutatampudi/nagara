// NAGARA - the hero in the inventory (see NagaraHeroPreview.h).

#include "NagaraHeroPreview.h"
#include "NagaraSwordStyle.h"
#include "NagaraCharacter.h"
#include "NagaraUIStyle.h"
#include "Animation/AnimSequence.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

ANagaraHeroPreview::ANagaraHeroPreview()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	// lighting channel 1 only: the sun does not reach the figure, and its lights do not reach the world
	auto Own = [](UPrimitiveComponent* C)
	{
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->LightingChannels.bChannel0 = false;
		C->LightingChannels.bChannel1 = true;
		C->SetReceivesDecals(false);
	};
	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Body->PrimaryComponentTick.bTickEvenWhenPaused = true;
	Own(Body);
	Sword = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sword"));
	Sword->SetupAttachment(Body);
	Own(Sword);

	Camera = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetRelativeLocationAndRotation(FVector(900.f, 0.f, 112.f), FRotator(-1.5f, 180.f, 0.f));
	Camera->FOVAngle = 9.f;   // across; the picture is 2:3, so about 13.5 degrees up and down: 2.1 m at the figure
	Camera->bCaptureEveryFrame = false;
	Camera->bCaptureOnMovement = false;
	Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Camera->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDR;   // alpha = how empty the pixel is
	Camera->ShowFlags.SetFog(false);
	Camera->ShowFlags.SetAtmosphere(false);
	Camera->ShowFlags.SetVolumetricFog(false);

	auto Light = [&](const TCHAR* Name, const FVector& At, const FLinearColor& Colour, float Candela)
	{
		USpotLightComponent* L = CreateDefaultSubobject<USpotLightComponent>(Name);
		L->SetupAttachment(RootComponent);
		L->SetRelativeLocationAndRotation(At, (FVector(0.f, 0.f, 105.f) - At).Rotation());
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(Candela);
		L->SetLightColor(Colour);
		L->SetOuterConeAngle(38.f);
		L->SetAttenuationRadius(900.f);
		L->LightingChannels.bChannel0 = false;
		L->LightingChannels.bChannel1 = true;
	};
	Light(TEXT("Key"), FVector(330.f, -260.f, 300.f), FLinearColor(1.f, 0.80f, 0.58f), 60.f);      // warm, high, from the side
	Light(TEXT("Rim"), FVector(-300.f, 240.f, 260.f), FLinearColor(0.45f, 1.f, 0.82f), 110.f);     // the cold edge behind
	Light(TEXT("Fill"), FVector(380.f, 300.f, 90.f), FLinearColor(0.55f, 0.75f, 0.80f), 18.f);
}

ANagaraHeroPreview* ANagaraHeroPreview::Spawn(ANagaraCharacter* Hero)
{
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/UI/Materials/M_UI_HeroPreview.M_UI_HeroPreview"));
	if (!Hero || !Hero->GetMesh() || !Hero->GetMesh()->GetSkeletalMeshAsset() || !Base) { return nullptr; }
	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ANagaraHeroPreview* P = Hero->GetWorld()->SpawnActor<ANagaraHeroPreview>(Hero->GetActorLocation() - FVector(0.f, 0.f, 30000.f), FRotator::ZeroRotator, Params);
	if (!P) { return nullptr; }

	const USkeletalMeshComponent* From = Hero->GetMesh();
	P->Body->SetSkeletalMeshAsset(From->GetSkeletalMeshAsset());
	for (int32 i = 0; i < From->GetNumMaterials(); ++i) { P->Body->SetMaterial(i, From->GetMaterial(i)); }
	P->Body->SetRelativeScale3D(From->GetRelativeScale3D());
	if (UAnimSequence* Idle = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/EternalWarrior/Anims/EW_MM_Idle.EW_MM_Idle")))
	{
		P->Body->PlayAnimation(Idle, true);
	}
	if (const UStaticMeshComponent* S = Hero->GetSword(); S && S->GetStaticMesh())
	{
		// wherever the hero carries it now: on the back or in the hand
		P->Sword->SetStaticMesh(S->GetStaticMesh());
		for (int32 i = 0; i < S->GetNumMaterials(); ++i) { P->Sword->SetMaterial(i, S->GetMaterial(i)); }
		P->Sword->AttachToComponent(P->Body, FAttachmentTransformRules::KeepRelativeTransform, S->GetAttachSocketName());
		P->Sword->SetRelativeTransform(S->GetRelativeTransform());
		P->SwordSocket = S->GetAttachSocketName();
		P->SwordTransform = S->GetRelativeTransform();
		if (NagaraSwordStyle::InWorldOne(Hero)) { P->SetSwordStyle(NagaraSwordStyle::Get(nullptr)); }
	}

	P->Target = NewObject<UTextureRenderTarget2D>(P);
	P->Target->ClearColor = FLinearColor(0.f, 0.f, 0.f, 1.f);
	P->Target->InitCustomFormat(1024, 1536, PF_FloatRGBA, true);
	P->Target->UpdateResourceImmediate(true);
	P->Camera->TextureTarget = P->Target;
	P->Camera->ShowOnlyActorComponents(P);
	P->Picture = UMaterialInstanceDynamic::Create(Base, P);
	P->Picture->SetTextureParameterValue(TEXT("Tex"), P->Target);
	P->Yaw = P->WantYaw = -62.f;   // the mesh faces +Y and the camera stands at +X: a three-quarter stance
	P->Frame(0.f);
	return P;
}

void ANagaraHeroPreview::SetSwordStyle(const FNagaraSwordStyle& Style)
{
	if (Style.Valid() && LastStyle != Style.Pack() && NagaraSwordStyle::Display(Sword, Style))
	{
		LastStyle = Style.Pack();
		Camera->ClearShowOnlyComponents();
		Camera->ShowOnlyActorComponents(this);
	}
}

void ANagaraHeroPreview::SetSwordView(bool bEnabled)
{
	if (bSwordView == bEnabled || !Sword->GetStaticMesh()) { return; }
	bSwordView = bEnabled;
	Body->SetVisibility(!bEnabled, false);
	if (bEnabled)
	{
		Sword->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
	}
	else
	{
		Sword->AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform, SwordSocket);
		Sword->SetRelativeTransform(SwordTransform);
	}
}

void ANagaraHeroPreview::Frame(float Dt)
{
	WantYaw += Spin * Dt;
	Yaw = FMath::Lerp(Yaw, WantYaw, NagaraUI::Approach(Dt, 12.f));
	const FRotator Turned(0.f, Yaw, 0.f);
	// the idle stands beside its root: keep the hips in the middle (at once while the page opens, then too slowly to undo the sway)
	Age += Dt;
	const FVector Hips = Body->GetSocketTransform(TEXT("pelvis"), RTS_Component).GetLocation() * Body->GetRelativeScale3D();
	Middle = FMath::Lerp(Middle, FVector(Hips.X, Hips.Y, 0.f), Age < 0.15f ? 1.f : NagaraUI::Approach(Dt, 1.f));
	Body->SetRelativeLocationAndRotation(-Turned.RotateVector(Middle), Turned);
	if (bSwordView)
	{
		const FBox B = Sword->GetStaticMesh()->GetBoundingBox();
		const double Zoom = 178. / FMath::Max(1., B.GetSize().Z);
		const double Flat = B.GetSize().X > B.GetSize().Y ? 150. : 60.;   // the broad side of the blade faces the camera
		const FQuat Pose = FQuat(FVector::ForwardVector, -0.32) * FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw + Flat));
		const FVector Center(0., 0., 89.);
		Sword->SetRelativeTransform(FTransform(Pose, Center - Pose.RotateVector(B.GetCenter() * Zoom), FVector(Zoom)));
	}
	Camera->CaptureSceneDeferred();
}
