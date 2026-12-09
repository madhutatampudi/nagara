// Copyright 2026 Xae Game Systems. All Rights Reserved.
#include "WeaponTrailLiteComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "DynamicMeshBuilder.h"
#include "Engine/Engine.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "LocalVertexFactory.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialRenderProxy.h"
#include "Misc/EngineVersionComparison.h"
#include "PrimitiveSceneProxy.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "PrimitiveUniformShaderParametersBuilder.h"
#include "PrimitiveViewRelevance.h"
#include "RenderingThread.h"
#include "SceneInterface.h"
#include "SceneView.h"
#include "StaticMeshResources.h"
#include "WeaponTrailLiteSubsystem.h"

CSV_DEFINE_CATEGORY(WeaponTrailsLite, true);

namespace WeaponTrailLite
{
    /** Names of the material parameters the trail sets (see the material contract in the documentation). */
    static const FName ColorParameter(TEXT("TrailColor"));
    static const FName OpacityParameter(TEXT("TrailOpacity"));

    /** Vertices for one frame, handed from the game thread to the render thread (the proxy deletes it). */
    struct FDynamicData
    {
        TArray<FVertex> Vertices;
    };

    /** Index buffer with a fixed strip topology for the maximum number of sections; written once. */
    class FTrailIndexBuffer final : public FIndexBuffer
    {
    public:
        uint32 NumQuads = 0;

        virtual void InitRHI(FRHICommandListBase& RHICmdList) override
        {
            const uint32 NumIndices = FMath::Max<uint32>(NumQuads, 1) * 6;
#if UE_VERSION_OLDER_THAN(5, 6, 0)
            FRHIResourceCreateInfo CreateInfo(TEXT("WeaponTrailLiteIndexBuffer"));
            IndexBufferRHI = RHICmdList.CreateIndexBuffer(sizeof(uint32), NumIndices * sizeof(uint32), EBufferUsageFlags::Static, CreateInfo);
#else
            const FRHIBufferCreateDesc CreateDesc = FRHIBufferCreateDesc::CreateIndex<uint32>(TEXT("WeaponTrailLiteIndexBuffer"), NumIndices)
                                                        .AddUsage(EBufferUsageFlags::Static)
                                                        .DetermineInitialState();
            IndexBufferRHI = RHICmdList.CreateBuffer(CreateDesc);
#endif

            uint32* Indices = static_cast<uint32*>(RHICmdList.LockBuffer(IndexBufferRHI, 0, NumIndices * sizeof(uint32), RLM_WriteOnly));
            for (uint32 Quad = 0; Quad < FMath::Max<uint32>(NumQuads, 1); ++Quad)
            {
                // Vertices 2q / 2q+1 are Start / End of section q; two triangles per quad.
                const uint32 A = Quad * 2;
                *Indices++ = A;
                *Indices++ = A + 1;
                *Indices++ = A + 2;
                *Indices++ = A + 2;
                *Indices++ = A + 1;
                *Indices++ = A + 3;
            }
            RHICmdList.UnlockBuffer(IndexBufferRHI);
        }
    };

    /** Draws the trail strip from persistent buffers that are rewritten only when the trail changes. */
    class FTrailSceneProxy final : public FPrimitiveSceneProxy
    {
    public:
        FTrailSceneProxy(UWeaponTrailLiteComponent* Component)
            : FPrimitiveSceneProxy(Component)
            , VertexFactory(GetScene().GetFeatureLevel(), "FWeaponTrailLiteSceneProxy")
#if UE_VERSION_OLDER_THAN(5, 7, 0)
            , MaterialRelevance(Component->GetMaterialRelevance(GetScene().GetFeatureLevel()))
#else
            , MaterialRelevance(Component->GetMaterialRelevance(GetScene().GetShaderPlatform()))
#endif
            , MaxSections(FMath::Max(Component->GetMaxSections(), 2))
        {
            Material = Component->GetMaterial(0);
            if (!Material)
            {
                Material = UMaterial::GetDefaultMaterial(MD_Surface);
            }
            VertexBuffers.InitWithDummyData(&VertexFactory, MaxSections * 2, 2);
            IndexBuffer.NumQuads = MaxSections - 1;
            ENQUEUE_RENDER_COMMAND(InitWeaponTrailLiteIndexBuffer)([this](FRHICommandListImmediate& RHICmdList) {
                IndexBuffer.InitResource(RHICmdList);
            });
        }

        virtual ~FTrailSceneProxy() override
        {
            VertexBuffers.PositionVertexBuffer.ReleaseResource();
            VertexBuffers.StaticMeshVertexBuffer.ReleaseResource();
            VertexBuffers.ColorVertexBuffer.ReleaseResource();
            IndexBuffer.ReleaseResource();
            VertexFactory.ReleaseResource();
        }

        void SetDynamicData_RenderThread(FRHICommandListBase& RHICmdList, FDynamicData* Data)
        {
            check(IsInRenderingThread());
            TRACE_CPUPROFILER_EVENT_SCOPE(WeaponTrailLite_UploadVertices);
            CSV_SCOPED_TIMING_STAT(WeaponTrailsLite, RenderUpload);
            const int32 NumVertices = FMath::Min(Data->Vertices.Num(), MaxSections * 2);
            for (int32 Index = 0; Index < NumVertices; ++Index)
            {
                const FVertex& Vertex = Data->Vertices[Index];
                VertexBuffers.PositionVertexBuffer.VertexPosition(Index) = Vertex.Position;
                const FVector3f TangentY = FVector3f::CrossProduct(Vertex.TangentZ, Vertex.TangentX);
                VertexBuffers.StaticMeshVertexBuffer.SetVertexTangents(Index, Vertex.TangentX, TangentY, Vertex.TangentZ);
                VertexBuffers.StaticMeshVertexBuffer.SetVertexUV(Index, 0, Vertex.UV0);
                VertexBuffers.StaticMeshVertexBuffer.SetVertexUV(Index, 1, Vertex.UV1);
                VertexBuffers.ColorVertexBuffer.VertexColor(Index) = FColor(255, 255, 255, Vertex.Alpha);
            }
            NumDrawnSections = NumVertices / 2;
            delete Data;

            if (NumDrawnSections < 2)
            {
                return;
            }
            auto Upload = [&RHICmdList](FRHIBuffer* Buffer, const void* Source, uint32 Size) {
                void* Destination = RHICmdList.LockBuffer(Buffer, 0, Size, RLM_WriteOnly);
                FMemory::Memcpy(Destination, Source, Size);
                RHICmdList.UnlockBuffer(Buffer);
            };
            FPositionVertexBuffer& Positions = VertexBuffers.PositionVertexBuffer;
            Upload(Positions.VertexBufferRHI, Positions.GetVertexData(), Positions.GetNumVertices() * Positions.GetStride());
            FColorVertexBuffer& Colors = VertexBuffers.ColorVertexBuffer;
            Upload(Colors.VertexBufferRHI, Colors.GetVertexData(), Colors.GetNumVertices() * Colors.GetStride());
            FStaticMeshVertexBuffer& Attributes = VertexBuffers.StaticMeshVertexBuffer;
            Upload(Attributes.TangentsVertexBuffer.VertexBufferRHI, Attributes.GetTangentData(), Attributes.GetTangentSize());
            Upload(Attributes.TexCoordVertexBuffer.VertexBufferRHI, Attributes.GetTexCoordData(), Attributes.GetTexCoordSize());
        }

        virtual void GetDynamicMeshElements(const TArray<const FSceneView*>& Views, const FSceneViewFamily& ViewFamily,
                                            uint32 VisibilityMap, FMeshElementCollector& Collector) const override
        {
            if (NumDrawnSections < 2)
            {
                return;
            }
            const bool bWireframe = AllowDebugViewmodes() && ViewFamily.EngineShowFlags.Wireframe;
            FMaterialRenderProxy* MaterialProxy = Material->GetRenderProxy();
            if (bWireframe)
            {
                FColoredMaterialRenderProxy* WireframeProxy =
                    new FColoredMaterialRenderProxy(GEngine->WireframeMaterial ? GEngine->WireframeMaterial->GetRenderProxy() : nullptr,
                                                    FLinearColor(0.f, 0.5f, 1.f));
                Collector.RegisterOneFrameMaterialProxy(WireframeProxy);
                MaterialProxy = WireframeProxy;
            }

            for (int32 ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
            {
                if (!(VisibilityMap & (1 << ViewIndex)))
                {
                    continue;
                }
                FMeshBatch& Mesh = Collector.AllocateMesh();
                FMeshBatchElement& Element = Mesh.Elements[0];
                Element.IndexBuffer = &IndexBuffer;
                Mesh.bWireframe = bWireframe;
                Mesh.VertexFactory = &VertexFactory;
                Mesh.MaterialRenderProxy = MaterialProxy;

                FDynamicPrimitiveUniformBuffer& PrimitiveUniform = Collector.AllocateOneFrameResource<FDynamicPrimitiveUniformBuffer>();
                FPrimitiveUniformShaderParametersBuilder Builder;
                BuildUniformShaderParameters(Builder);
                PrimitiveUniform.Set(Collector.GetRHICommandList(), Builder);
                Element.PrimitiveUniformBufferResource = &PrimitiveUniform.UniformBuffer;

                Element.FirstIndex = 0;
                Element.NumPrimitives = (NumDrawnSections - 1) * 2;
                Element.MinVertexIndex = 0;
                Element.MaxVertexIndex = NumDrawnSections * 2 - 1;
                Mesh.ReverseCulling = IsLocalToWorldDeterminantNegative();
                Mesh.Type = PT_TriangleList;
                Mesh.DepthPriorityGroup = SDPG_World;
                Mesh.bCanApplyViewModeOverrides = false;
                Collector.AddMesh(ViewIndex, Mesh);
            }
        }

        virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View) const override
        {
            FPrimitiveViewRelevance Result;
            Result.bDrawRelevance = IsShown(View);
            Result.bShadowRelevance = false;
            Result.bDynamicRelevance = true; // section count changes every frame: never cache static draw commands
            Result.bRenderInMainPass = ShouldRenderInMainPass();
            Result.bRenderCustomDepth = ShouldRenderCustomDepth();
            Result.bUsesLightingChannels = GetLightingChannelMask() != GetDefaultLightingChannelMask();
            MaterialRelevance.SetPrimitiveViewRelevance(Result);
            Result.bVelocityRelevance = false;
            return Result;
        }

        virtual bool CanBeOccluded() const override { return !MaterialRelevance.bDisableDepthTest; }
        virtual uint32 GetMemoryFootprint() const override { return sizeof(*this) + GetAllocatedSize(); }
        virtual SIZE_T GetTypeHash() const override
        {
            static size_t UniquePointer;
            return reinterpret_cast<size_t>(&UniquePointer);
        }

    private:
        UMaterialInterface* Material = nullptr;
        FStaticMeshVertexBuffers VertexBuffers;
        FTrailIndexBuffer IndexBuffer;
        FLocalVertexFactory VertexFactory;
        FMaterialRelevance MaterialRelevance;
        int32 MaxSections = 2;
        int32 NumDrawnSections = 0;
    };
}

UWeaponTrailLiteComponent::UWeaponTrailLiteComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    // After animation, attachment updates and physics: socket transforms are final for this frame.
    PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
    bTickInEditor = true;

    SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
    SetGenerateOverlapEvents(false);
    SetCanEverAffectNavigation(false);
    CastShadow = false;
    bCastDynamicShadow = false;
    bReceivesDecals = false;
    bUseAsOccluder = false;
    bSelectable = false;
    Mobility = EComponentMobility::Movable;
    SetUsingAbsoluteLocation(true);
    SetUsingAbsoluteRotation(true);
    SetUsingAbsoluteScale(true);
}

void UWeaponTrailLiteComponent::BeginTrail(int32 InTrailId, UMeshComponent* InSource, const FWeaponTrailLiteSettings& InSettings,
                                          UMaterialInterface* InMaterial, bool bInNotifyDriven)
{
    TrailId = InTrailId;
    Source = InSource;
    Settings = InSettings;
    Settings.Sanitize();
    bNotifyDriven = bInNotifyDriven;
    bEmitting = true;
    bFinished = false;
    StopReason = EWeaponTrailLiteStopReason::None;

    // Never store more samples than the section budget can draw over the whole lifetime. Samples are stored once
    // 80% of the interval has passed (frame-time jitter), so the interval is sized for that.
    SampleInterval = FMath::Max(1.0 / Settings.MaxSamplesPerSecond,
                                static_cast<double>(Settings.Lifetime) / (0.8 * FMath::Max(Settings.MaxTrailSegments - 2, 1)));
    Samples.Reset(Settings.MaxTrailSegments + 2);

    // One material instance per trail, created once; color and opacity never change afterwards.
    BaseMaterial = InMaterial;
    MaterialInstance = UMaterialInstanceDynamic::Create(InMaterial, this);
    if (MaterialInstance)
    {
        MaterialInstance->SetVectorParameterValue(WeaponTrailLite::ColorParameter, Settings.Color);
        MaterialInstance->SetScalarParameterValue(WeaponTrailLite::OpacityParameter, Settings.Opacity);
    }

    const UWorld* World = InSource ? InSource->GetWorld() : nullptr;
    const double Now = World ? World->GetTimeSeconds() : 0.0;
    LastKeepAlive = Now;
    LastKeepAliveFrame = GFrameCounter;

    WeaponTrailLite::FSample First;
    if (SampleEndpoints(First))
    {
        First.Time = Now;
        Samples.Add(First);
        Head = First;
        bHasHead = true;
        Origin = First.End;
    }
    else if (InSource)
    {
        Origin = InSource->GetComponentLocation();
    }
    SetWorldLocationAndRotation(Origin, FQuat::Identity);

    // Sample after the weapon's animated mesh has finished for this frame (it may tick late, for example in physics).
    for (USceneComponent* Link = InSource; Link; Link = Link->GetAttachParent())
    {
        if (USkeletalMeshComponent* Animated = Cast<USkeletalMeshComponent>(Link))
        {
            AddTickPrerequisiteComponent(Animated);
            break;
        }
    }
    PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UWeaponTrailLiteComponent::StopEmitting(EWeaponTrailLiteStopReason Reason)
{
    if (bEmitting)
    {
        bEmitting = false;
        StopReason = Reason;
    }
}

void UWeaponTrailLiteComponent::KeepAlive()
{
    if (const UWorld* World = GetWorld())
    {
        LastKeepAlive = World->GetTimeSeconds();
        LastKeepAliveFrame = GFrameCounter;
    }
}

bool UWeaponTrailLiteComponent::SampleEndpoints(WeaponTrailLite::FSample& OutSample) const
{
    const UMeshComponent* Mesh = Source.Get();
    if (!IsValid(Mesh) || !Mesh->IsRegistered())
    {
        return false;
    }
    auto Point = [Mesh](FName Socket, const FVector& Offset) {
        const FTransform Frame = Socket.IsNone() ? Mesh->GetComponentTransform() : Mesh->GetSocketTransform(Socket, RTS_World);
        return Frame.TransformPosition(Offset);
    };
    const FVector Start = Point(Settings.StartSocketName, Settings.StartLocalOffset);
    const FVector End = Point(Settings.EndSocketName, Settings.EndLocalOffset);
    if (Start.ContainsNaN() || End.ContainsNaN())
    {
        return false;
    }
    // The width multiplier keeps the End point (blade tip) and moves the Start point along the blade.
    OutSample.Start = End + (Start - End) * Settings.WidthMultiplier;
    OutSample.End = End;
    return true;
}

void UWeaponTrailLiteComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    TRACE_CPUPROFILER_EVENT_SCOPE(WeaponTrailLite_Tick);
    CSV_SCOPED_TIMING_STAT(WeaponTrailsLite, TrailTick);
    const UWorld* World = GetWorld();
    if (!World || bFinished)
    {
        return;
    }
    const double Now = World->GetTimeSeconds();

    if (bEmitting)
    {
        const UMeshComponent* Mesh = Source.Get();
        if (!IsValid(Mesh) || !Mesh->IsRegistered())
        {
            StopEmitting(EWeaponTrailLiteStopReason::SourceLost);
        }
        else if (bNotifyDriven && Now - LastKeepAlive > NotifyStallSeconds && GFrameCounter - LastKeepAliveFrame > NotifyStallFrames)
        {
            StopEmitting(EWeaponTrailLiteStopReason::NotifyStalled);
        }
        else
        {
            WeaponTrailLite::FSample Sample;
            if (!Mesh->IsVisible() || Mesh->bHiddenInGame)
            {
                // A hidden weapon leaves no trail; keep fading what was drawn.
            }
            else if (SampleEndpoints(Sample))
            {
                Sample.Time = Now;
                // Teleport, respawn or camera cut that moves the character: start the strip afresh instead of drawing
                // a streak across the level.
                if (bHasHead)
                {
                    const double Blade = FVector::Dist(Head.Start, Head.End);
                    const double Jump = FMath::Max(FVector::Dist(Head.End, Sample.End), FVector::Dist(Head.Start, Sample.Start));
                    if (Jump > FMath::Max(400.0, 10.0 * Blade))
                    {
                        Samples.Reset();
                        Origin = Sample.End;
                        SetWorldLocation(Origin);
                    }
                }
                Head = Sample;
                bHasHead = true;
                // Store at most one sample per interval (with some slack for frame-time jitter); the head is drawn anyway.
                if (Samples.Num() == 0 || Now - Samples.Last().Time >= SampleInterval * 0.8)
                {
                    Samples.Add(Sample);
                    if (Samples.Num() > Settings.MaxTrailSegments + 1)
                    {
                        Samples.RemoveAt(0, 1, EAllowShrinking::No);
                    }
                }
                if (Settings.bDebugEndpoints)
                {
                    DrawDebugEndpoints(Sample);
                }
            }
        }
    }

    // Keep exactly one sample older than the lifetime (the strip is cut between it and the next one).
    while (Samples.Num() >= 2 && Now - Samples[1].Time >= Settings.Lifetime)
    {
        Samples.RemoveAt(0, 1, EAllowShrinking::No);
    }

    Rebuild(Now);

    const bool bNothingLeft = NumSections < 2 && (!bHasHead || Now - Head.Time >= Settings.Lifetime);
    if (!bEmitting && bNothingLeft)
    {
        bFinished = true;
        SetComponentTickEnabled(false);
        if (UWeaponTrailLiteSubsystem* Subsystem = World->GetSubsystem<UWeaponTrailLiteSubsystem>())
        {
            Subsystem->OnTrailFinished(this); // destroys this component
        }
    }
}

void UWeaponTrailLiteComponent::Rebuild(double Now)
{
    BuildInput.Reset();
    BuildInput.Append(Samples);
    if (bHasHead && (BuildInput.Num() == 0 || Head.Time > BuildInput.Last().Time))
    {
        BuildInput.Add(Head);
    }

    WeaponTrailLite::FBuildParams Params;
    Params.Now = Now;
    Params.Lifetime = Settings.Lifetime;
    Params.FadeDuration = Settings.FadeDuration;
    Params.MaxSegments = Settings.MaxTrailSegments;
    Params.bSmooth = Settings.bSmoothCurves;
    Params.Origin = Origin;

    const int32 PreviousSections = NumSections;
    NumSections = WeaponTrailLite::BuildStrip(BuildInput, Params, Vertices, LocalBounds);
    if (NumSections < 2)
    {
        Vertices.Reset();
    }
    if (NumSections >= 2 || PreviousSections >= 2)
    {
        MarkRenderDynamicDataDirty();
        UpdateBounds();
        MarkRenderTransformDirty();
    }
}

void UWeaponTrailLiteComponent::DrawDebugEndpoints(const WeaponTrailLite::FSample& Sample) const
{
#if ENABLE_DRAW_DEBUG
    if (const UWorld* World = GetWorld())
    {
        DrawDebugSphere(World, Sample.Start, 3.f, 8, FColor(80, 200, 255), false, -1.f, SDPG_Foreground);
        DrawDebugSphere(World, Sample.End, 3.f, 8, FColor(255, 120, 60), false, -1.f, SDPG_Foreground);
        DrawDebugLine(World, Sample.Start, Sample.End, FColor::White, false, -1.f, SDPG_Foreground, 0.5f);
    }
#endif
}

FPrimitiveSceneProxy* UWeaponTrailLiteComponent::CreateSceneProxy()
{
    return new WeaponTrailLite::FTrailSceneProxy(this);
}

void UWeaponTrailLiteComponent::CreateRenderState_Concurrent(FRegisterComponentContext* Context)
{
    Super::CreateRenderState_Concurrent(Context);
    FRegisterComponentContext::SendRenderDynamicData(Context, this);
}

void UWeaponTrailLiteComponent::SendRenderDynamicData_Concurrent()
{
    Super::SendRenderDynamicData_Concurrent();
    if (!SceneProxy)
    {
        return;
    }
    WeaponTrailLite::FDynamicData* Data = new WeaponTrailLite::FDynamicData;
    Data->Vertices = Vertices;
    WeaponTrailLite::FTrailSceneProxy* Proxy = static_cast<WeaponTrailLite::FTrailSceneProxy*>(SceneProxy);
    ENQUEUE_RENDER_COMMAND(UpdateWeaponTrailLite)([Proxy, Data](FRHICommandListImmediate& RHICmdList) {
        Proxy->SetDynamicData_RenderThread(RHICmdList, Data);
    });
}

UMaterialInterface* UWeaponTrailLiteComponent::GetMaterial(int32 ElementIndex) const
{
    if (ElementIndex != 0)
    {
        return nullptr;
    }
    return MaterialInstance ? static_cast<UMaterialInterface*>(MaterialInstance) : BaseMaterial.Get();
}

void UWeaponTrailLiteComponent::GetUsedMaterials(TArray<UMaterialInterface*>& OutMaterials, bool bGetDebugMaterials) const
{
    if (UMaterialInterface* Material = GetMaterial(0))
    {
        OutMaterials.Add(Material);
    }
}

void UWeaponTrailLiteComponent::ApplyWorldOffset(const FVector& InOffset, bool bWorldShift)
{
    Super::ApplyWorldOffset(InOffset, bWorldShift);
    // World origin rebasing: stored samples are in world space and move with the world.
    Origin += InOffset;
    Head.Start += InOffset;
    Head.End += InOffset;
    for (WeaponTrailLite::FSample& Sample : Samples)
    {
        Sample.Start += InOffset;
        Sample.End += InOffset;
    }
}

FBoxSphereBounds UWeaponTrailLiteComponent::CalcBounds(const FTransform& LocalToWorld) const
{
    if (NumSections < 2 || !LocalBounds.IsValid)
    {
        return FBoxSphereBounds(LocalToWorld.GetLocation(), FVector(1.0), 1.0);
    }
    return FBoxSphereBounds(LocalBounds.ExpandBy(1.0)).TransformBy(LocalToWorld);
}
