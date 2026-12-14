#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Initialization/BBBEquipmentInitializer.h"
class ABBBMeleeEquipment;
/** 核对近战装备的配置 动画和所需通知 */
class FBBBMeleeInitializer final : public FBBBEquipmentInitializer
{
private:
    /** @param Equipment	当前装备 @return 能否完成初始化 */
    virtual bool InitializeInstance(ABBBEquipment &Equipment) const override;
};
