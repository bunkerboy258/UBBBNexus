#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/InteractionSystem/DomainData/Definitions/FBBBHandAction.h"
#include "BBBCharacterInteractionSelectionState.generated.h"

/** 角色已经成立的实际主手关系 */
USTRUCT(BlueprintType)
struct FBBBCharacterInteractionSelectionState final
{
    GENERATED_BODY()
    /** 正在执行的收取动作 */
    FBBBHandAction HandAction;
    /** 与待还原持有代次一起接收的动作 */
    FBBBHandAction PendingHandAction;
    /** 已收到本次交接通知的动作编号 */
    uint64 TransferSerial = 0;
    /** 已收到本次复握通知的动作编号 */
    uint64 FinishSerial = 0;
    /** 实际持有物品的型号 */
    FName ActiveItemId;
    /** 唯一实际持有实例 */
    UPROPERTY(BlueprintReadOnly, meta = (DisplayName = "当前主手物品"))
    TObjectPtr<AActor> ActiveMainHandInstance = nullptr;
    /** 待还原的目标型号 空标识表示空手 */
    FName PendingItemId;
    /** 是否收到持有结果 */
    bool bHasInteractionRequest = false;
    /** 上次应用生命与使用强制隐藏时的持有代次 */
    uint64 VisibilityGeneration = 0;
    /** 生命或使用状态是否正在要求隐藏 */
    bool bVisibilityForced = false;
    /** 当前实际持有代次 */
    uint64 ActiveGeneration = 1;
    /** 待还原代次 */
    uint64 PendingGeneration = 0;
};
