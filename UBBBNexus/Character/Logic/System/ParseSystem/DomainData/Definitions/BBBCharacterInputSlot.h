#pragma once

/** 一种输入占一个槽 bActive 表示这一轮有没有收到这种包 */
template<typename TPacket>
struct TBBBCharacterInputSlot final
{
    /** 本帧或上次解析后是否收到输入 */
    bool bActive = false;

    /** 当前待解析的数据 移动方向只留最新值 拾取交付可以追加多条 */
    TPacket Data;
};
