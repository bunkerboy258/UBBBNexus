#pragma once
#include "CoreMinimal.h"
class AActor;
class ABBBCharacter;
class USkeletalMeshComponent;
struct FBBBCharacterInteractionUpdateContext;

/** 主手装备的挂接 卸下以及镜像临时装备的创建与销毁 */
class FBBBCharacterInteractionLifecycleProcessor final
{
public:
    /** @param Context	当前交互上下文 @return 无 */
    void Update(FBBBCharacterInteractionUpdateContext &Context) const;
    /** @param Context	关闭上下文 @return 无 */
    void Shutdown(FBBBCharacterInteractionUpdateContext &Context);

private:
    static void UpdateLocal(FBBBCharacterInteractionUpdateContext &Context);
    static void RestoreTransfer(FBBBCharacterInteractionUpdateContext &Context);
    static void UpdateMirror(FBBBCharacterInteractionUpdateContext &Context);
    static AActor *CreateMirrorItem(ABBBCharacter &Character, TSubclassOf<AActor> ItemClass);
    static bool Attach(USkeletalMeshComponent &Mesh, FName Socket, AActor &Item);
    static void Detach(USkeletalMeshComponent &Mesh, AActor &Item);
};
