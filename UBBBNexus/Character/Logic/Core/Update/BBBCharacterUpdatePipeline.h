#pragma once

#include "BBBWork/UBBBNexus/Character/Logic/Core/Update/BBBCharacterLateUpdate.h"

class ABBBCharacter;
class AActor;
class UActorComponent;
class USkeletalMeshComponent;
class FBBBCharacterInitializer;
class FBBBCharacterShutdown;

/** 安排角色主更新和移动后的两次回调 统一管理它们与网格的执行顺序 */
class FBBBCharacterUpdatePipeline final
{
public:
    /**
     * @param Character	相机跟随的角色
     * @param Camera	读取角色物理更新结果的相机
     * @return 无
     */
    static void RegisterCameraTicks(ABBBCharacter &Character, UActorComponent &Camera);
    /**
     * @param Mesh	角色网格
     * @param Item	需要跟随角色更新的物品
     * @return 无
     */
    static void RegisterItemTicks(USkeletalMeshComponent &Mesh, AActor &Item);

    /**
     * @param Mesh	角色网格
     * @param Item	不再跟随角色更新的物品
     * @return 无
     */
    static void UnregisterItemTicks(USkeletalMeshComponent &Mesh, AActor &Item);

private:
    friend class ABBBCharacter;
    friend class FBBBCharacterInitializer;
    friend struct FBBBCharacterLateUpdate;
    friend class FBBBCharacterShutdown;

    /**
     * 各系统初始化完再启用移动后和物理后的回调
     *
     * 注册时已经排好执行顺序
     * 这里让两个回调开始工作
     *
     * @param InCharacter	要启用回调的角色
     * @return 无
     */
    void Initialize(ABBBCharacter &InCharacter);

    /**
     * 集中注册或注销角色一帧内所有 Tick 排队顺序与自定义回调
     *
     * 注册后固定整条顺序:
     * 物理前: 角色主 Tick(Update) -> CMC -> LateUpdate -> 骨骼网格 -> 物理受击 -> 物理动画
     * 物理后: PostPhysics(读取物理刚体结果并让角色跟上布偶)
     *
     * @param InCharacter	要绑定或解除更新顺序的角色
     * @param bRegister		true 表示注册并排好顺序 false 表示按反顺序拆掉
     * @return 无
     */
    void RegisterTickFunctions(ABBBCharacter &InCharacter, bool bRegister);

    /**
     * 执行 CMC 前的角色主更新
     *
     * 两边先处理输入 末尾都由 NetworkSystem 检查需要同步的变化
     * 镜像从收到的结果恢复手持物品 外观与角色状态
     * 本机控制的角色还要更新背包 瞄准和拾取
     *
     * @param DeltaSeconds	本帧时长
     * @return 无
     */
    void Update(float DeltaSeconds);

    /** @return 无 移动组件更新完以后采集移动结果 再交给动画系统 */
    void LateUpdate() const;
    /** @return 无 等 Chaos 模拟结束后读取刚体位置 让角色跟上布偶 */
    void PostPhysicsUpdate() const;

    /** 管线所属角色 */
    ABBBCharacter *Character = nullptr;

    /** CMC 后执行的引擎 Tick 适配器 */
    FBBBCharacterLateUpdate LateUpdateTick;
    /** 位于 CMC 与骨骼动画之后的 PostPhysics 采集阶段 */
    FBBBCharacterLateUpdate PostPhysicsTick;
};
