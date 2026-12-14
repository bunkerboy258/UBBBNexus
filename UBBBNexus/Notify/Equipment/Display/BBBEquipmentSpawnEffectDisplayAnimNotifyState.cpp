#include "BBBWork/UBBBNexus/Notify/Equipment/Display/BBBEquipmentSpawnEffectDisplayAnimNotifyState.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "ProfilingDebugging/CountersTrace.h"

namespace
{
    TAutoConsoleVariable<float> OffscreenMuzzleDistance(
        TEXT("bbb.Equipment.OffscreenMuzzleDistance"), 3000.0f,
        TEXT("超出此距离的队友枪口焰仅在本地视口内生成 单位厘米 0 为关闭剔除"));
    TRACE_DECLARE_INT_COUNTER(BBBOffscreenMuzzlesSkipped, TEXT("BBBEquipment/OffscreenMuzzlesSkipped"));

    bool IsDistantMuzzleOutsideViews(const USkeletalMeshComponent &Mesh, FName Socket, const UWorld &World)
    {
        static const FName MuzzleSocket(TEXT("BBBMuzzle"));
        const float Distance = OffscreenMuzzleDistance.GetValueOnGameThread();
        if (Socket != MuzzleSocket || Distance <= 0.0f || !World.IsGameWorld()
            || World.CachedViewInfoRenderedLastFrame.IsEmpty() || World.GetTimeSeconds() - World.LastRenderTime > 0.2)
        {
            return false;
        }
        const AActor *Equipment = Mesh.GetOwner();
        const APawn *Shooter = Equipment ? Cast<APawn>(Equipment->GetOwner()) : nullptr;
        if (!Shooter || Shooter->IsLocallyControlled())
        {
            return false;
        }
        const FVector Muzzle = Mesh.GetSocketLocation(Socket);
        for (const FWorldCachedViewInfo &View : World.CachedViewInfoRenderedLastFrame)
        {
            if (FVector::DistSquared(View.ViewToWorld.GetOrigin(), Muzzle) <= FMath::Square(Distance))
            {
                return false;
            }
            // 为相机在两帧间的移动保留屏幕边缘附近的枪口焰
            const FVector4 Clip = View.ViewProjectionMatrix.TransformPosition(Muzzle);
            if (Clip.W > 0.0 && FMath::Abs(Clip.X) <= 1.25 * Clip.W && FMath::Abs(Clip.Y) <= 1.25 * Clip.W)
            {
                return false;
            }
        }
        return true;
    }
}

void UBBBEquipmentSpawnEffectDisplayAnimNotifyState::NotifyBegin(
    USkeletalMeshComponent *MeshComp,
    UAnimSequenceBase *,
    float,
    const FAnimNotifyEventReference &)
{
    if (!Effect)
    {
        return;
    }

    // 没有渲染能力的进程跳过特效 不影响动作本身
    if (!FApp::CanEverRender())
    {
        return;
    }

    UWorld *World = MeshComp ? MeshComp->GetWorld() : nullptr;
    if (!ensureMsgf(IsInGameThread() && IsValid(MeshComp) && World
        && (SocketName.IsNone() || MeshComp->DoesSocketExist(SocketName))
        && !RelativeTransform.ContainsNaN() && !Effect->IsLooping(),
        TEXT("装备生成特效通知缺少有效网格 插槽 变换或使用了循环特效 %s"), *GetPathName()))
    {
        return;
    }

    if (IsDistantMuzzleOutsideViews(*MeshComp, SocketName, *World))
    {
        TRACE_COUNTER_INCREMENT(BBBOffscreenMuzzlesSkipped);
        return;
    }

    UNiagaraComponent *Component = nullptr;
    if (bAttached)
    {
        Component = UNiagaraFunctionLibrary::SpawnSystemAttached(
            Effect, MeshComp, SocketName,
            RelativeTransform.GetLocation(), RelativeTransform.Rotator(), RelativeTransform.GetScale3D(),
            EAttachLocation::KeepRelativeOffset, true, ENCPoolMethod::AutoRelease, true, false);
    }

    if (!bAttached)
    {
        const FTransform Transform = RelativeTransform * MeshComp->GetSocketTransform(SocketName);
        Component = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            World, Effect, Transform.GetLocation(), Transform.Rotator(), Transform.GetScale3D(),
            true, true, ENCPoolMethod::AutoRelease, false);
    }

    ensureMsgf(Component, TEXT("装备动画特效生成失败 %s"), *Effect->GetPathName());
}
