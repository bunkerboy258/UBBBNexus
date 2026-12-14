#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Logic/Core/Initialization/BBBEquipmentInitializer.h"

class ABBBRifleEquipment;

/** 装配步枪运行时数据 */
class FBBBRifleInitializer final : public FBBBEquipmentInitializer
{
private:

    /**
     * 初始化步枪运行时数据
     * @param Equipment	待初始化的步枪
     * @return 是否初始化成功
     */
    virtual bool InitializeInstance(ABBBEquipment &Equipment) const override;
};
