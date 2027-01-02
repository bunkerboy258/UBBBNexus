#pragma once

struct FBBBCharacterRuntimeData;

/** 主管线在外观前确认观察方式 在物理结束后驱动当前本地输出 */
class FBBBCharacterCameraSystem final
{
public:
    /** @param InData	当前角色黑板 @return 无 */
    void Initialize(FBBBCharacterRuntimeData &InData)
    {
        Data = &InData;
    }

    /** @return 无 在外观处理前确认当前观察模式 */
    void Update();

    /** @return 无 在物理更新后提交当前镜头 */
    void UpdateView();

private:
    FBBBCharacterRuntimeData *Data = nullptr;
};
