#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/Processors/BBBRiflePoseProcessor.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/System/AnimationSystem/DomainData/Context/BBBRifleAnimationUpdateContext.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/BBBRifleEquipment.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Config/BBBRifleDefinition.h"
#include "BBBWork/UBBBNexus/Character/BBBCharacter.h"
#include "BBBWork/UBBBNexus/Item/Equipment/Base/Animation/BBBEquipmentAnimationFacts.h"
#include "Components/SkeletalMeshComponent.h"

void FBBBRiflePoseProcessor::Update(FBBBRifleAnimationUpdateContext &Context)
{
    auto &Facts = Context.RuntimeData.Animation.AnimationState.Pose;
    // 失败时清除目标 避免动画继续使用上一帧的握持位置
    Facts.LeftHandTargetHandRSpace = FVector::ZeroVector;
    Facts.LeftHandTargetHandRSpaceRotation = FRotator::ZeroRotator;
    Facts.bHasLeftHandTarget = false;
    if (!ensureMsgf(IsInGameThread(), TEXT("步枪左手握持目标只能在游戏线程计算")))
    {
        return;
    }

    const FName SocketName = Context.Definition.LeftHandSocketName;
    FTransform HandWorld;
    if (!ensureMsgf(
        Context.Character.TryGetRightHandWorldTransform(HandWorld),
        TEXT("角色 %s 缺少左手握持转换所需的 hand_r 骨骼"),
        *Context.Character.GetName()))
    {
        return;
    }

    if (!ensureMsgf(
        !SocketName.IsNone() && Context.WeaponMesh.DoesSocketExist(SocketName),
        TEXT("步枪配置 %s 的左手握持 Socket %s 不存在于网格 %s"),
        *Context.Definition.GetName(),
        *SocketName.ToString(),
        *GetNameSafe(Context.WeaponMesh.GetSkeletalMeshAsset())))
    {
        return;
    }

    // 根的 Tick 依赖保证两侧网格已完成更新 动画线程仅消费随后发布的快照
    const FTransform SocketWorld = Context.WeaponMesh.GetSocketTransform(SocketName, RTS_World);
    // 挂点取到的是世界位置 动画图要的是相对角色右手的位置
    const FVector TargetHandRSpace = HandWorld.InverseTransformPosition(SocketWorld.GetLocation())
        + Context.Definition.LeftHandIKOffset;
    if (!ensureMsgf(
        !Context.Definition.LeftHandIKRotation.ContainsNaN(),
        TEXT("步枪配置 %s 的左手握持旋转包含非有限数值"),
        *Context.Definition.GetName()))
    {
        return;
    }

    const FQuat TargetRotationHandRSpace = (HandWorld.GetRotation().Inverse()
        * SocketWorld.GetRotation()
        * Context.Definition.LeftHandIKRotation.Quaternion()).GetNormalized();
    if (!ensureMsgf(
        !TargetHandRSpace.ContainsNaN() && !TargetRotationHandRSpace.ContainsNaN() && TargetRotationHandRSpace.IsNormalized(),
        TEXT("步枪配置 %s 产生非有限左手握持目标"),
        *Context.Definition.GetName()))
    {
        return;
    }

    // 位置和旋转都通过校验后再标记目标有效. 动画图按右手骨骼空间读取.
    Facts.LeftHandTargetHandRSpace = TargetHandRSpace;
    Facts.LeftHandTargetHandRSpaceRotation = TargetRotationHandRSpace.Rotator();
    Facts.bHasLeftHandTarget = true;
}
