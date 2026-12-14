#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Initialization/BBBEquipmentInitializer.h"

class ABBBPistolEquipment;

/** 装配手枪运行时数据 */
class FBBBPistolInitializer final : public FBBBEquipmentInitializer
{
private:

    /**
     * 初始化手枪运行时数据
     * @param Equipment	待初始化的手枪
     * @return 是否初始化成功
     */
    virtual bool InitializeInstance(ABBBEquipment &Equipment) const override;
};
