#pragma once

#include "CoreMinimal.h"
#include "BBBWork/UBBBNexus/Character/Config/Animation/BBBLocomotionAnimSet.h"

/** 同一帧的地面运动采样 由角色的所有表现层共用 */
struct FBBBGroundMotion
{
    float Speed = 0.0f;
    float Travel = 0.0f;
    float StopDistance = 0.0f;
    float InputAngle = 0.0f;
    float VelocityAngle = 0.0f;
    float DrivenSeconds = 0.0f;
    float ReleaseSpeed = 0.0f;
    float BaseYawDelta = 0.0f;
    float MeshHeading = 0.0f;
    float Gravity = 0.0f;
    float ImpactSpeed = 0.0f;
    bool bJumpImpulse = false;
    bool bBackpedal = false;
    bool bShouldered = false;
    bool bHandling = false;
    bool bOverrideBody = false;
    bool bDriven = false;
    bool bReset = true;
    bool bReleasedRun = false;
    EBBBLocomotionDirection8 Direction = EBBBLocomotionDirection8::Forward;
};
