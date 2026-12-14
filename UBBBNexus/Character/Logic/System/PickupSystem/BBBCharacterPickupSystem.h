#pragma once
#include "BBBWork/UBBBNexus/Character/Logic/System/PickupSystem/Processors/BBBCharacterPickupProcessor.h"
class ABBBCharacter;
struct FBBBCharacterRuntimeData;
struct FBBBCharacterPickupConfig;
/** 把这名角色的背包数据和拾取配置交给拾取处理器 */
class FBBBCharacterPickupSystem final
{
public:
    /**
     * @param InCharacter	发起拾取的角色
     * @param InData		角色的运行数据
     * @param InConfig		拾取时使用的配置
     * @return 无 保存本次初始化用到的对象和数据
     */
    void Initialize(ABBBCharacter &InCharacter, FBBBCharacterRuntimeData &InData, const FBBBCharacterPickupConfig &InConfig);
    /** @return 无 处理角色的拾取请求和物品交付 */
    void Update();
    /** @return 无 解除本角色的交付跟踪 */
    void Shutdown();
private:
    /** 发起拾取的角色 */
    ABBBCharacter *Character = nullptr;
    /** 角色的运行数据 拾取记录也保存在里面 */
    FBBBCharacterRuntimeData *Data = nullptr;
    /** 这名角色使用的拾取配置 */
    const FBBBCharacterPickupConfig *Config = nullptr;
    /** 处理本次拾取和物品交付 */
    FBBBCharacterPickupProcessor Processor;
};
