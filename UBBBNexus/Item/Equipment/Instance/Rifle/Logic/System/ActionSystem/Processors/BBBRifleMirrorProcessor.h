#pragma once

struct FBBBRifleActionUpdateContext;

/** 仅处理首次同步之后新收到的动作序号. */
class FBBBRifleMirrorProcessor final
{
public:
    static void Update(FBBBRifleActionUpdateContext &Context);
};
