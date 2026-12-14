#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Minigun/Logic/RuntimeData/BBBMinigunRuntimeData.h"

struct FBBBMinigunParseUpdateContext;

/** 提交时分类存放输入 更新时再按顺序检查和应用 */
class FBBBMinigunParseProcessor final
{
public:
    /** @param Context	本轮装备数据和控制身份 @return 无 处理收到的输入 */
    static void Update(FBBBMinigunParseUpdateContext &Context);

    /** @param Data	当前装备的运行数据 @return 无 清空等待解析的输入 */
    static void Clear(FBBBMinigunRuntimeData &Data);
};
