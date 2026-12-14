#pragma once

class FBBBCharacterInitializer;

/** 角色主管线保留了攀爬的调用位置 当前 Update 为空 */
class ABBB_EVAC_API FBBBCharacterTraversalSystem final
{
public:
    /** @return 无 保留主管线调用位置 */
    void Update();

private:
    friend class FBBBCharacterInitializer;

    /** @return 无 当前没有运行依赖或状态 */
    void Initialize();
};
