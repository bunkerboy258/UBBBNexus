#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/Processors/BBBCharacterInputProcessor.h"

class FBBBCharacterInitializer;
struct FBBBCharacterRuntimeData;

/** 先解析角色收到的输入 本轮各系统随后读取更新后的状态 */
class ABBB_EVAC_API FBBBCharacterParseSystem final
{
public:
    /** 解析当前固定输入帧 */
    void Update() const;

private:
    friend class FBBBCharacterInitializer;
    friend class FBBBCharacterItemSystemTest;
    friend class FBBBCharacterItemRegionsTest;

    void Initialize(FBBBCharacterRuntimeData &InData);

    FBBBCharacterRuntimeData *Data = nullptr;
    FBBBCharacterInputProcessor InputProcessor;
};
