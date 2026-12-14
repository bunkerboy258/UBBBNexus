#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"

/**
 * 角色输入包编写示例. 本文件不注册槽位 请勿直接提交示例类型.
 *
 * 以跑步按键为例. 按下时提交 true 松开时提交 false.
 * 提交时只合并数据. 解析时依次检查 IsValid 和 CanApply 都通过才调用 Apply.
 * 无论是否生效 解析结束都会清空槽位. 下一轮从默认构造的包开始.
 *
 * 新增正式输入包时按以下步骤接入. 可对照现有的 FBBBRunLocalControlPacket 和 Run 槽位.
 * 1. 复制到 Input/<输入类别>/<功能领域>/ 按动作和类别同步修改文件名 结构体名及参数类型.
 * 2. 在 BBBCharacterInputState.h 引入新头文件 并声明 TBBBCharacterInputSlot<新包类型> 成员.
 * 3. 在 BBBCharacterInputSlotSelector.h 用 BBB_CHARACTER_INPUT_SLOT 关联新包类型与槽位成员.
 * 4. 在 BBBCharacterInputProcessor.cpp 按解析顺序为新槽位调用 Process.
 * 5. 从调用处通过角色的 SubmitInput 提交新包. 不要直接写入槽位.
 */
struct FBBBExampleLocalControlPacket final
{
    /** false 表示请求停止跑步. 是否收到输入由槽位的 bActive 单独记录. */
    bool bRun = false;

    /**
     * 每次提交都在槽位保存的包上调用本方法. 本例先按下再松开时只保留 false.
     * 次数类输入应累加次数. 多条离散记录应按提交顺序追加.
     * 改成跳跃等无字段请求时删除数据字段 保留本方法并清空函数体.
     * @param Other	本次新提交的输入包
     * @return 无 只修改当前包的数据
     */
    void Accumulate(const FBBBExampleLocalControlPacket &Other)
    {
        bRun = Other.bRun;
    }

    /**
     * 检查合并后的数据本身. 本例中按下和松开都是合法值.
     * @return 数据合法时返回 true
     */
    bool IsValid() const
    {
        return true;
    }

    /**
     * 停止跑步始终允许. 开始跑步要求角色可以行动且没有开始救援.
     * @param Context	本轮解析使用的只读角色上下文
     * @return 当前允许写入跑步意图时返回 true
     */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return !bRun || (Context.Life.bActionsAllowed && !Context.RescueInputs.bBegin);
    }

    /**
     * 只把意图写入角色黑板. 实际移动由后续系统处理.
     * 改成无字段跳跃请求时可直接写入 Context.Control.bJump = true.
     * @param Context	本轮解析使用的角色上下文
     * @return 无
     */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.Control.bRun = bRun;
    }
};
