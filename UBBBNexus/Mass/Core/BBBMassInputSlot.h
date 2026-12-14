#pragma once

/** 每个实体为同一种输入留一个槽 包里的记录可以有多条 */
template<typename TPacket>
struct TBBBMassInputSlot
{
    /** 是否有尚未处理的输入 */
    bool bActive = false;

    /** 等待解析的内容 普通状态保留最新值 独立命中保留先后顺序 */
    TPacket Packet;
};
