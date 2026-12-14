#pragma once

/** 一种输入包在本轮解析前的存储位置. 无字段请求也依靠 bActive 区分收到和未收到. */
template<typename TPacket>
struct TBBBRifleInputSlot final
{
    /** 本帧是否收到该输入 */
    bool bActive = false;

    /** 本轮待处理的数据 按键次数可以累加 动画通知的编号可以有多个 */
    TPacket Packet;
private:
    friend struct FBBBRifleInputState;
    TBBBRifleInputSlot() = default;
};
