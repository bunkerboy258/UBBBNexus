#pragma once
#include "Components/BillboardComponent.h"
#include "BBBMonsterDirectorBillboardComponent.generated.h"

/** 导演模块的编辑器图标 使用引擎的视口拾取与选中效果 */
UCLASS()
class ABBB_EVAC_API UBBBMonsterDirectorBillboardComponent final : public UBillboardComponent
{
    GENERATED_BODY()

#if WITH_EDITOR
protected:
    virtual void OnRegister() override;
#endif
};
