#pragma once

/** 单种装备输入在当前解析帧中的固定槽位 */
template<typename TPacket>
struct TBBBRevolverInputSlot final
{
    /** 本帧是否收到该输入 */
    bool bActive = false;

    /** 本轮待处理的数据 按键次数可以累加 动画通知的编号可以有多个 */
    TPacket Packet;
private:
    friend struct FBBBRevolverInputState;
    TBBBRevolverInputSlot() = default;
};
