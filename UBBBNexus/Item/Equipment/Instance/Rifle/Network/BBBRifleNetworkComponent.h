#pragma once

#include "BBBWork/UBBBNexus/Item/Equipment/Base/Network/BBBEquipmentNetworkComponent.h"
#include "BBBRifleNetworkComponent.generated.h"

/** 定义实例消息的编码和解码. 发送交给基类 PublishMessage. 接收时将消息转换为对应来源的输入包. */
UCLASS()
class ABBB_EVAC_API UBBBRifleNetworkComponent final : public UBBBEquipmentNetworkComponent
{
    GENERATED_BODY()

public:
    /** 使用公共消息通道 本组件默认关闭自身复制 */
    UBBBRifleNetworkComponent();

private:
    friend class FBBBRifleNetworkProcessor;

    /** @param Sequence	动作序号 @param bAimed	精瞄状态 @param Time	发射时刻 @return 是否接受发送 */
    bool PublishFire(int32 Sequence, bool bAimed, double Time);

    /** @param Sequence	动作序号 @param Pose	动作姿势 @param Time	开始时刻 @param bInserted	已装入 @return 是否接受发送 */
    bool PublishReloadStart(int32 Sequence, uint8 Pose, double Time, bool bInserted);

    /** @param Sequence	动作序号 @param bCompleted 是否装填完成 @return 是否接受发送 */
    bool PublishReloadEnd(int32 Sequence, bool bCompleted);

    /**
     * 校验消息格式后按来源构造输入包. 状态更新留给解析阶段.
     * @param Kind			消息种类
     * @param Data			本次消息的序列化数据
     * @param Revision		持有期间的消息版本
     * @param bRemoteMessage	是否为控制端上报
     * @return 是否成功识别并提交消息
     */
    virtual bool ReceiveMessage(uint8 Kind, const TArray<uint8> &Data, uint64 Revision, bool bRemoteMessage) override;
};
