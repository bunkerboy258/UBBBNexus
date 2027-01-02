#pragma once

struct FBBBCharacterRuntimeData;

/** 确认本地观察目标和模式 */
class FBBBCharacterViewProcessor final
{
public:
    /** @param Data	本帧角色黑板 @return 无 */
    static void Update(FBBBCharacterRuntimeData &Data);
};
