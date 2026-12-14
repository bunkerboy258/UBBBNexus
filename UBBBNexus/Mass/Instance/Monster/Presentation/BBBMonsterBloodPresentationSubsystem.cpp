#include "BBBMonsterBloodPresentationSubsystem.h"

#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterBloodPresentationDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterPresentationDefinition.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Config/BBBMonsterSoundPresentationDefinition.h"
#include "Components/DecalComponent.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundCue.h"
#include "Sound/SoundWave.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Math/RotationMatrix.h"
#include "NiagaraDataChannel.h"
#include "NiagaraDataChannelAccessor.h"
#include "NiagaraDataChannelFunctionLibrary.h"
#include "NiagaraDataChannelHandler.h"
#include "NiagaraDataChannelData.h"
#include "Misc/App.h"
#include "HAL/PlatformTime.h"

namespace
{
    /**
     * @param Random	本次表现的确定性随机源
     * @param Range		允许倒序填写的速度或尺寸范围
     * @param Lower		安全下界
     * @param Upper		安全上界
     * @return 有界采样结果
     */
    float BloodRange(FRandomStream& Random, const FVector2D& Range, const float Lower, const float Upper)
    {
        const float A = FMath::Clamp(static_cast<float>(Range.X), Lower, Upper);
        const float B = FMath::Clamp(static_cast<float>(Range.Y), Lower, Upper);
        return Random.FRandRange(FMath::Min(A, B), FMath::Max(A, B));
    }

    /**
     * @param Settings	当前共享喷射权重
     * @param Impact	本轮真实接触方向
     * @return 非零归一化喷射方向
     */
    FVector BloodDirection(const UBBBMonsterBloodPresentationDefinition& Settings, const FBBBMonsterBloodImpact& Impact)
    {
        const FVector Outward = Impact.Normal.GetSafeNormal();
        const FVector Tangent = FVector::VectorPlaneProject(Impact.Direction, Outward).GetSafeNormal();
        return (Outward * Settings.SprayDirectionWeights.X + Tangent * Settings.SprayDirectionWeights.Y
            + FVector::UpVector * Settings.SprayDirectionWeights.Z).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
    }
}

void UBBBMonsterBloodPresentationSubsystem::Prepare(const UBBBMonsterBloodPresentationDefinition &Settings)
{
    if (GetWorld()->GetNetMode() == NM_DedicatedServer || !FApp::CanEverRender())
    {
        return;
    }
    PreparationSettings = &Settings;
    DesiredDecals = FMath::Max(DesiredDecals, FMath::Min(8, FMath::Clamp(Settings.MaximumDecals, 1, 256)));
    // 多只小怪可以共用同一份表现配置 已经准备过就不再重复加载
    if (PreparedSettings.Contains(&Settings))
    {
        return;
    }
    PreparedSettings.Add(&Settings);
    if (Settings.ImpactChannel)
    {
        UNiagaraDataChannelLibrary::GetNiagaraDataChannel(GetWorld(), Settings.ImpactChannel);
    }
    const auto *Presentation = Settings.GetTypedOuter<UBBBMonsterPresentationDefinition>();
    const auto *Sounds = Presentation ? Presentation->Sounds.Get() : nullptr;
    if (Sounds)
    {
        for (const auto *Pool : {&Sounds->FleshImpacts, &Sounds->HeadImpacts, &Sounds->Severings})
        {
            for (const auto &Sound : *Pool)
            {
                if (auto *Wave = Cast<USoundWave>(Sound.Get()))
                {
                    UAudioMixerBlueprintLibrary::PrimeSoundForPlayback(Wave, FOnSoundLoadComplete());
                }
                if (auto *Cue = Cast<USoundCue>(Sound.Get()))
                {
                    UAudioMixerBlueprintLibrary::PrimeSoundCueForPlayback(Cue);
                }
            }
        }
    }
}

void UBBBMonsterBloodPresentationSubsystem::Deinitialize()
{
    for (UDecalComponent* Decal : Decals)
    {
        if (Decal)
        {
            Decal->DestroyComponent();
        }
    }
    Decals.Reset();
    Residues.Reset();
    Droplets.Reset();
    PreparationSettings = nullptr;
    DesiredDecals = 0;
    PreparedSettings.Reset();
    CombatContactAttenuations.Reset();
    Super::Deinitialize();
}

void UBBBMonsterBloodPresentationSubsystem::Publish(const UBBBMonsterBloodPresentationDefinition& Settings, TConstArrayView<FBBBMonsterBloodImpact> Impacts)
{
    UWorld* World = GetWorld();
    if (Impacts.IsEmpty() || World->GetNetMode() == NM_DedicatedServer || !FApp::CanEverRender())
    {
        return;
    }
    Prepare(Settings);
    DesiredDecals = FMath::Max(DesiredDecals,
        FMath::Min(Decals.Num() + Impacts.Num() * 3, FMath::Clamp(Settings.MaximumDecals, 1, 256)));
    const auto* Presentation = Settings.GetTypedOuter<UBBBMonsterPresentationDefinition>();
    auto* Sounds = Presentation ? Presentation->Sounds.Get() : nullptr;
    if (Sounds && Sounds->Attenuation && Sounds->ContactConcurrency)
    {
        auto& ContactAttenuation = CombatContactAttenuations.FindOrAdd(Sounds);
        if (!ContactAttenuation)
        {
            ContactAttenuation = NewObject<USoundAttenuation>(this, NAME_None, RF_Transient);
            ContactAttenuation->Attenuation = Sounds->GetCombatAttenuationSettings();
        }
        for (const FBBBMonsterBloodImpact& Impact : Impacts)
        {
            if (Impact.bDripOnly || !UGameplayStatics::AreAnyListenersWithinRange(World, Impact.Position, Sounds->GetCombatAudibleDistance()))
            {
                continue;
            }
            const bool bTear = Impact.bSevering || Impact.bWoundOpening;
            const auto& Pool = bTear ? Sounds->Severings
                : Impact.Region == EBBBMonsterHitRegion::Head ? Sounds->HeadImpacts : Sounds->FleshImpacts;
            if (!ensureMsgf(!Pool.IsEmpty(), TEXT("[BBBMonsterBlood]命中声音池为空")))
            {
                continue;
            }
            FRandomStream Random(static_cast<int32>(HashCombineFast(Impact.Seed, GetTypeHash(Impact.Position))));
            UGameplayStatics::PlaySoundAtLocation(World, Pool[Random.RandRange(0, Pool.Num() - 1)], Impact.Position,
                bTear ? 1.0f : 0.8f, Random.FRandRange(0.95f, 1.05f), 0.0f, ContactAttenuation, Sounds->ContactConcurrency);
        }
    }
    bool bHasSpray = false;
    for (const auto& Impact : Impacts)
    {
        bHasSpray |= !Impact.bDripOnly;
    }
    if (Settings.bEnableParticles && bHasSpray)
    {
        if (!ensureMsgf(Settings.ImpactChannel && Settings.ImpactChannel->Get(), TEXT("[BBBMonsterBlood]血效配置不完整")))
        {
            return;
        }

        UNiagaraDataChannel* Channel = Settings.ImpactChannel->Get();
        auto* Handler = UNiagaraDataChannelLibrary::FindDataChannelHandler(World, Channel);
        if (!ensureMsgf(Channel && Handler, TEXT("[BBBMonsterBlood]通道处理器缺失")))
        {
            return;
        }
        TMap<FNiagaraDataChannelData*, TArray<int32>> Batches;
        for (int32 Index = 0; Index < Impacts.Num(); ++Index)
        {
            if (Impacts[Index].bDripOnly)
            {
                continue;
            }
            FNDCAccessContextInst Access(Channel->GetAccessContextType());
            Access.GetChecked<FNDCAccessContextLegacy>() = FNDCAccessContextLegacy(Impacts[Index].Position);
            auto Data = Handler->FindData(Access, ENiagaraResourceAccess::WriteOnly);
            if (ensureMsgf(Data.IsValid(), TEXT("[BBBMonsterBlood]空间岛缺失")))
            {
                Batches.FindOrAdd(Data.Get()).Add(Index);
            }
        }
        for (const auto& Batch : Batches)
        {
            FNDCAccessContextInst Access(Channel->GetAccessContextType());
            Access.GetChecked<FNDCAccessContextLegacy>() = FNDCAccessContextLegacy(Impacts[Batch.Value[0]].Position);
            auto* Writer = UNiagaraDataChannelLibrary::WriteToNiagaraDataChannel_WithContext(World,
                Settings.ImpactChannel, Access, Batch.Value.Num(), false, true, false, TEXT("BBBMonsterBlood"));
            if (ensureMsgf(Writer, TEXT("[BBBMonsterBlood]批量血粒子通道写入失败")))
            {
                for (int32 Index = 0; Index < Batch.Value.Num(); ++Index)
                {
                    const auto& Impact = Impacts[Batch.Value[Index]];
                    Writer->WritePosition(TEXT("Position"), Index, Impact.Position);
                    Writer->WriteInt(TEXT("ImpactSeed"), Index, static_cast<int32>(Impact.Seed));
                    const FVector Outward = Impact.Normal.GetSafeNormal();
                    const FVector Spray = BloodDirection(Settings, Impact);
                    Writer->WriteVector(TEXT("Normal"), Index, Outward);
                    Writer->WriteVector(TEXT("Direction"), Index, Spray);
                    Writer->WriteInt(TEXT("Surface"), Index, Impact.bWoundOpening ? 4 : Impact.bSevering ? 3 : 2);
                    const auto& SpraySettings = Impact.bWoundOpening ? Settings.WoundSpray
                        : Impact.bSevering ? Settings.SeveringSpray : Settings.HitSpray;
                    const bool bHeadSevering = Impact.bSevering && Impact.Region == EBBBMonsterHitRegion::Head;
                    const bool bLegSevering = Impact.bSevering && (Impact.Region == EBBBMonsterHitRegion::LeftLeg
                        || Impact.Region == EBBBMonsterHitRegion::RightLeg);
                    const float SizeScale = bHeadSevering ? 1.15f : bLegSevering ? 1.1f : 1.0f;
                    const float SpeedScale = bHeadSevering ? 1.1f : bLegSevering ? 0.9f : 1.0f;
                    Writer->WriteVector4(TEXT("SprayScale"), Index, FVector4(FMath::Min(SpraySettings.Size * SizeScale, 3.0f),
                        FMath::Min(SpraySettings.Speed * SpeedScale, 3.0f),
                        SpraySettings.Lifetime, SpraySettings.Opacity));
                }
            }
        }
    }
    if (!Settings.bEnableResidue)
    {
        return;
    }
    for (const FBBBMonsterBloodImpact& Impact : Impacts)
    {
        EmitDroplets(Settings, Impact);
    }
}

void UBBBMonsterBloodPresentationSubsystem::EmitDroplets(const UBBBMonsterBloodPresentationDefinition& Settings, const FBBBMonsterBloodImpact& Impact)
{
    if (Settings.SplatterMaterials.IsEmpty() || Settings.DropletMaterials.IsEmpty())
    {
        return;
    }

    const FVector Outward = Impact.Normal.GetSafeNormal();
    const FVector Spray = BloodDirection(Settings, Impact);
    const FVector Tangent = FVector::CrossProduct(Spray, FMath::Abs(Spray.Z) > 0.95f ? FVector::ForwardVector : FVector::UpVector).GetSafeNormal();
    const FVector Bitangent = FVector::CrossProduct(Spray, Tangent);
    FRandomStream Random(Impact.Seed ^ GetTypeHash(Impact.Position));
    const int32 Minimum = FMath::Clamp(FMath::Min(Settings.DropletCount.X, Settings.DropletCount.Y), 0, 32);
    const int32 Maximum = FMath::Clamp(FMath::Max(Settings.DropletCount.X, Settings.DropletCount.Y), 0, 32);
    const int32 Count = Impact.bDripOnly ? 1 : Impact.bSevering ? FMath::Clamp(Settings.SeveringDropletCount, 0, 32) : Random.RandRange(Minimum, Maximum);
    for (int32 Index = 0; Index < Count && Droplets.Num() < FMath::Clamp(Settings.MaximumFlights, 3, 128); ++Index)
    {
        const float Angle = Random.FRandRange(0.0f, 2.0f * PI);
        const FVector Spread = Tangent * FMath::Cos(Angle) + Bitangent * FMath::Sin(Angle);
        FBBBMonsterBloodDroplet Droplet;
        Droplet.Settings = &Settings;
        Droplet.Source = Impact.Source;
        Droplet.Position = Impact.Position + Outward * FMath::Clamp(Settings.SurfaceOffset, 0.0f, 50.0f);
        Droplet.Velocity = Spray * BloodRange(Random, Settings.DropletSpeed, 0, 5000)
            + Spread * BloodRange(Random, Settings.DropletSpreadSpeed, 0, 2000);
        Droplet.Seed = Random.GetUnsignedInt();
        Droplet.bFine = Index > 0;
        if (Impact.bDripOnly || (Impact.bSevering && Index >= 3))
        {
            Droplet.Velocity = FVector(0.0f, 0.0f, -FMath::Clamp(Settings.SeveringDripSpeed, 0.0f, 2000.0f))
                + Spread * FMath::Clamp(Settings.SeveringDripSpread, 0.0f, 2000.0f);
            Droplet.Age = Impact.bDripOnly ? 0 : -FMath::Clamp(Settings.SeveringDripInterval, 0.0f, 0.5f) * static_cast<float>(Index - 2);
            Droplet.bFine = true;
        }
        Droplets.Add(Droplet);
    }
}

void UBBBMonsterBloodPresentationSubsystem::AdvancePresentation(float DeltaSeconds)
{
    const double Started = FPlatformTime::Seconds();
    UWorld* World = GetWorld();
    if (!World || !FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.0f)
    {
        return;
    }
    if (AdvancedFrame == GFrameCounter)
    {
        return;
    }
    AdvancedFrame = GFrameCounter;
    if (Droplets.IsEmpty() && Decals.IsEmpty() && DesiredDecals <= 0)
    {
        LastTraceCount = 0;
        LastAdvanceMilliseconds = 0.0;
        return;
    }
    const int32 PreparationLimit = World->WorldType == EWorldType::EditorPreview
        ? FMath::Max(0, DesiredDecals - Decals.Num()) : 1;
    for (int32 Prepared = 0; PreparationSettings && Decals.Num() < DesiredDecals && Prepared < PreparationLimit; ++Prepared)
    {
        TArray<UMaterialInterface *> Materials;
        for (const auto *Pool : {&PreparationSettings->SplatterMaterials,
            &PreparationSettings->DropletMaterials, &PreparationSettings->PoolMaterials})
        {
            for (const auto &Material : *Pool)
            {
                if (Material)
                {
                    Materials.Add(Material.Get());
                }
            }
        }
        auto *Decal = NewObject<UDecalComponent>(this);
        Decal->SetVisibility(false);
        Decal->SetFadeScreenSize(0.002f);
        if (!Materials.IsEmpty())
        {
            Decal->SetDecalMaterial(UMaterialInstanceDynamic::Create(Materials[Decals.Num() % Materials.Num()], Decal));
        }
        Decal->RegisterComponentWithWorld(World);
        Decal->PrecachePSOs();
        Decals.Add(Decal);
        Residues.AddDefaulted();
    }


    int32 TraceBudget = 8;
    const int32 MaxTraceCap = World->WorldType == EWorldType::EditorPreview ? 256 : 16;
    for (const auto& Droplet : Droplets)
    {
        if (const auto* Settings = Droplet.Settings.Get())
        {
            TraceBudget = FMath::Max(TraceBudget, FMath::Clamp(Settings->MaximumTracesPerFrame, 8, MaxTraceCap));
        }
    }

    FCollisionObjectQueryParams Objects(ECC_WorldStatic);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(BBBMonsterBloodFlight), false);
    const float Step = FMath::Min(DeltaSeconds, 0.05f);
    const int32 InitialBudget = TraceBudget;
    for (int32 Index = Droplets.Num() - 1; Index >= 0; --Index)
    {
        auto& Droplet = Droplets[Index];
        Droplet.Age += DeltaSeconds;
        if (!Droplet.Settings.IsValid() || Droplet.Age > 2.0f || TraceBudget <= 0)
        {
            Droplets.RemoveAtSwap(Index);
            continue;
        }
        if (Droplet.Age < 0.0f)
        {
            continue;
        }

        const FVector End = Droplet.Position + Droplet.Velocity * Step - FVector::UpVector * (490.0f * Step * Step);
        FHitResult Contact;
        --TraceBudget;
        if (World->LineTraceSingleByObjectType(Contact, Droplet.Position, End, Objects, Params))
        {
            PlaceResidue(Droplet, Contact, TraceBudget);
            Droplets.RemoveAtSwap(Index);
            continue;
        }

        Droplet.Position = End;
        Droplet.Velocity.Z -= 980.0f * Step;
    }

    const double Now = World->GetTimeSeconds();
    for (int32 Index = 0; Index < Decals.Num(); ++Index)
    {
        if (Decals[Index]->IsVisible()
            && (!Residues[Index].Surface.IsValid() || Now - Residues[Index].CreatedAt > Residues[Index].Lifetime + Residues[Index].FadeDuration))
        {
            Decals[Index]->SetVisibility(false);
        }
    }
    LastTraceCount = InitialBudget - TraceBudget;
    LastAdvanceMilliseconds = (FPlatformTime::Seconds() - Started) * 1000.0;
}

void UBBBMonsterBloodPresentationSubsystem::PlaceResidue(const FBBBMonsterBloodDroplet& Droplet, const FHitResult& Contact, int32& TraceBudget)
{
    const auto* Settings = Droplet.Settings.Get();
    UPrimitiveComponent* Surface = Contact.GetComponent();
    if (!Settings || !Surface || !Surface->bReceivesDecals || Contact.bStartPenetrating
        || Cast<USkeletalMeshComponent>(Surface) || Cast<APawn>(Contact.GetActor()))
    {
        return;
    }

    UWorld* World = GetWorld();
    const double Now = World->GetTimeSeconds();
    const FVector Normal = Contact.ImpactNormal.GetSafeNormal();
    int32 Nearby = 0;
    int32 NearbyPool = INDEX_NONE;
    int32 NearbyFine = 0;
    for (int32 Index = 0; Index < Decals.Num(); ++Index)
    {
        if (Residues[Index].Source == Droplet.Source && Residues[Index].Surface.Get() == Surface && Now - Residues[Index].CreatedAt < Residues[Index].Lifetime
            && FVector::DistSquared(Decals[Index]->GetComponentLocation(), Contact.ImpactPoint) < FMath::Square(Settings->AccumulationRadius)
            && FVector::DotProduct(Residues[Index].Normal, Normal) > 0.95f)
        {
            if (Residues[Index].Kind == 1)
            {
                ++NearbyFine;
            }
            if (Residues[Index].Kind != 1)
            {
                ++Nearby;
            }
            if (Residues[Index].Kind == 2)
            {
                NearbyPool = Index;
            }
        }
    }

    if (Droplet.bFine && NearbyFine >= Settings->LocalDecalLimit * 2)
    {
        return;
    }

    if (!Droplet.bFine && NearbyPool != INDEX_NONE && Nearby >= Settings->LocalDecalLimit)
    {
        auto& Residue = Residues[NearbyPool];
        Residue.Coverage = FMath::Min(1.0f, Residue.Coverage + FMath::Clamp(Settings->PoolCoverageStep, 0.0f, 1.0f));
        Residue.CreatedAt = Now;
        auto* Material = Cast<UMaterialInstanceDynamic>(Decals[NearbyPool]->GetDecalMaterial());
        if (ensure(Material))
        {
            Material->SetScalarParameterValue(TEXT("Coverage"), Residue.Coverage);
            Material->SetScalarParameterValue(TEXT("SpawnTime"), Now);
        }
        Decals[NearbyPool]->SetFadeOut(Residue.Lifetime, Residue.FadeDuration, false);
        Decals[NearbyPool]->SetLifeSpan(0.0f);
        return;
    }

    const uint8 Kind = Droplet.bFine ? 1 : Nearby >= Settings->LocalDecalLimit - 1 && !Settings->PoolMaterials.IsEmpty() ? 2 : 0;
    const auto& Materials = Kind == 1 ? Settings->DropletMaterials : Kind == 2 ? Settings->PoolMaterials : Settings->SplatterMaterials;
    if (Materials.IsEmpty() || (!Droplet.bFine && Nearby >= Settings->LocalDecalLimit))
    {
        return;
    }

    FRandomStream Random(Droplet.Seed);
    UMaterialInterface* Source = Materials[Random.RandRange(0, Materials.Num() - 1)];
    if (!Source)
    {
        return;
    }

    UTexture* Mask = nullptr;
    Source->GetTextureParameterValue(FMaterialParameterInfo(TEXT("BloodMask")), Mask);
    const auto* Texture = Cast<UTexture2D>(Mask);
    const float Aspect = Texture ? FMath::Clamp(static_cast<float>(Texture->GetSizeX()) / FMath::Max(1, Texture->GetSizeY()), 0.5f, 3.0f) : 1.0f;
    float HalfLength = BloodRange(Random, Kind == 1 ? Settings->FineHalfLength : Settings->SplatterHalfLength, 1, 200);
    const float WidthRatio = BloodRange(Random, Kind == 0 ? Settings->SplatterWidthRatio : Settings->OtherWidthRatio, 0.05f, 2);
    float HalfWidth = HalfLength / Aspect * WidthRatio;
    FVector Axis = FVector::VectorPlaneProject(Droplet.Velocity, Normal).GetSafeNormal();
    if (Axis.IsNearlyZero())
    {
        Axis = FVector::CrossProduct(Normal, FMath::Abs(Normal.Z) > 0.95f ? FVector::ForwardVector : FVector::UpVector).GetSafeNormal();
    }
    const float Jitter = FMath::Clamp(Settings->DirectionJitter, 0.0f, 180.0f);
    Axis = Axis.RotateAngleAxis(Random.FRandRange(-Jitter, Jitter), Normal);
    const FVector Side = FVector::CrossProduct(Normal, Axis).GetSafeNormal();

    FCollisionObjectQueryParams Objects(ECC_WorldStatic);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(BBBMonsterBloodEdge), false);
    bool bSupported = false;
    for (int32 Attempt = 0; Attempt < 2 && !bSupported; ++Attempt)
    {
        bSupported = true;
        for (const FVector& Offset : {Axis * HalfLength + Side * HalfWidth, Axis * HalfLength - Side * HalfWidth,
            -Axis * HalfLength + Side * HalfWidth, -Axis * HalfLength - Side * HalfWidth})
        {
            if (TraceBudget <= 0)
            {
                return;
            }
            --TraceBudget;
            FHitResult Edge;
            const FVector Point = Contact.ImpactPoint + Offset;
            if (!World->LineTraceSingleByObjectType(Edge, Point + Normal * 3.0f, Point - Normal * 3.0f, Objects, Params)
                || Edge.GetComponent() != Surface || FVector::DotProduct(Edge.ImpactNormal, Normal) < 0.95f)
            {
                bSupported = false;
                break;
            }
        }
        if (!bSupported)
        {
            HalfLength *= 0.5f;
            HalfWidth *= 0.5f;
        }
    }
    if (!bSupported)
    {
        return;
    }

    int32 Slot = INDEX_NONE;
    double Oldest = TNumericLimits<double>::Max();
    for (int32 Index = 0; Index < Decals.Num(); ++Index)
    {
        if (Residues[Index].CreatedAt + Residues[Index].Lifetime < Oldest)
        {
            Oldest = Residues[Index].CreatedAt + Residues[Index].Lifetime;
            Slot = Index;
        }
    }
    if (Slot == INDEX_NONE)
    {
        return;
    }

    for (int32 Index = 0; Index < Decals.Num(); ++Index)
    {
        const auto *Material = Cast<UMaterialInstanceDynamic>(Decals[Index]->GetDecalMaterial());
        if (Material && Material->Parent == Source && Residues[Index].CreatedAt + Residues[Index].Lifetime <= Now)
        {
            Slot = Index;
            break;
        }
    }
    UDecalComponent* Decal = Decals[Slot];
    auto* Material = Cast<UMaterialInstanceDynamic>(Decal->GetDecalMaterial());
    if (!Material || Material->Parent != Source)
    {
        Material = UMaterialInstanceDynamic::Create(Source, Decal);
    }
    if (Mask)
    {
        Material->SetTextureParameterValue(TEXT("BloodMask"), Mask);
    }
    auto& Residue = Residues[Slot];
    Residue.Surface = Surface;
    Residue.Source = Droplet.Source;
    Residue.FadeDuration = FMath::Clamp(Settings->FadeDuration, 0.1f, 60.0f);
    Residue.Normal = Normal;
    Residue.CreatedAt = Now;
    Residue.Kind = Kind;
    Residue.Coverage = Kind == 2 ? 0.4f : 1.0f;
    Residue.Lifetime = Kind == 1 ? Settings->DropletLifetime : Settings->DecalLifetime;
    Material->SetScalarParameterValue(TEXT("Coverage"), Residue.Coverage);
    Material->SetScalarParameterValue(TEXT("SpawnTime"), Now);
    Material->SetScalarParameterValue(TEXT("MirrorU"), Random.RandRange(0, 1));
    Decal->SetDecalMaterial(Material);
    Decal->DecalSize = FVector(2.0f, HalfLength, HalfWidth);
    Decal->SetWorldLocationAndRotation(Contact.ImpactPoint + Normal * 0.25f, FRotationMatrix::MakeFromXY(-Normal, Axis).Rotator());
    Decal->SetFadeOut(Residue.Lifetime, Residue.FadeDuration, false);
    Decal->SetLifeSpan(0.0f);
    Decal->SetVisibility(true);
    Decal->MarkRenderStateDirty();
}

void UBBBMonsterBloodPresentationSubsystem::ClearForSource(const AActor& Source)
{
    Droplets.RemoveAllSwap([&Source](const FBBBMonsterBloodDroplet& Droplet)
    {
        return Droplet.Source.Get() == &Source;
    });
    for (int32 Index = 0; Index < Residues.Num(); ++Index)
    {
        if (Residues[Index].Source.Get() == &Source)
        {
            Decals[Index]->SetVisibility(false);
            Residues[Index] = FBBBMonsterBloodResidue();
        }
    }
}
