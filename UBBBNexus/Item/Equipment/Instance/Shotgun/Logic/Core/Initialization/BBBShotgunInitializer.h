#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Initialization/BBBEquipmentInitializer.h"

class ABBBShotgunEquipment;

/** 装配霰弹枪运行时数据 */
class FBBBShotgunInitializer final : public FBBBEquipmentInitializer
{
private:

    /**
     * 初始化霰弹枪运行时数据
     * @param Equipment	待初始化的霰弹枪
     * @return 是否初始化成功
     */
    virtual bool InitializeInstance(ABBBEquipment &Equipment) const override;
};
