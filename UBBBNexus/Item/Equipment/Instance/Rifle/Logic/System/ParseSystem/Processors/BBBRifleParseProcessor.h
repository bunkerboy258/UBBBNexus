#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Instance/Rifle/Logic/RuntimeData/BBBRifleRuntimeData.h"

struct FBBBRifleParseUpdateContext;

/** Submit 按包类型合并到固定槽位. Update 按角色控制身份消费槽位. Clear 结束本轮输入. */
class FBBBRifleParseProcessor final
{
public:
    /** @param Context	本轮装备数据和控制身份 @return 无 处理收到的输入 */
    static void Update(FBBBRifleParseUpdateContext &Context);

    /** @param Data	当前装备的运行数据 @return 无 清空等待解析的输入 */
    static void Clear(FBBBRifleRuntimeData &Data);
};
