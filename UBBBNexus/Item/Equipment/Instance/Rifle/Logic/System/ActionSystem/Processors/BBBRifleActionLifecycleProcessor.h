#pragma once

struct FBBBRifleActionUpdateContext;
struct FBBBRifleRuntimeData;
class UBBBRifleDefinition;

/** 初始化动作状态 在停止时取消未完成动作 并在帧末回收请求. */
class FBBBRifleActionLifecycleProcessor final
{
public:
    static void Initialize(FBBBRifleRuntimeData &Data, const UBBBRifleDefinition &Definition);
    static void Stop(FBBBRifleRuntimeData &Data);
    static void FinishFrame(FBBBRifleActionUpdateContext &Context);
};
