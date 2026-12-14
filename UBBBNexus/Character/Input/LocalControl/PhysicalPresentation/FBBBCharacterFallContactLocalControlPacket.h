#pragma once
#include "BBBWork/UBBBNexus/Character/Logic/System/ParseSystem/DomainData/Context/BBBCharacterInputContext.h"
#include "BBBWork/UBBBNexus/Character/Logic/System/PhysicalPresentationSystem/DomainData/States/BBBCharacterPhysicalPresentationState.h"

/** 把本轮收到的身体接触记录一起交给角色的物理表现系统 */
struct FBBBCharacterFallContactLocalControlPacket final
{
    /** 同帧实际接触 */
    TArray<FBBBCharacterFallContact> Contacts;

    /**
     * 按提交顺序追加本轮输入记录
     * @param Other	本次提交的输入包
     * @return 无
     */
    void Accumulate(const FBBBCharacterFallContactLocalControlPacket &Other)
    {
        Contacts.Append(Other.Contacts);
    }

    /** @return 接触数值是否有效 */
    bool IsValid() const
    {
        return !Contacts.IsEmpty() && !Contacts.ContainsByPredicate([](const auto& Contact)
        {
            return Contact.Episode == 0 || !FMath::IsFinite(Contact.DownSpeed) || Contact.DownSpeed < 0
                || Contact.Hit.ImpactNormal.ContainsNaN() || Contact.Hit.ImpactPoint.ContainsNaN();
        });
    }
    /** @param Context 当前事实 @return 是否接受本机碰撞 */
    bool CanApply(const FBBBCharacterInputContext &Context) const
    {
        return !Context.bIsMirror;
    }
    /** @param Context 接触收件状态 @return 无 */
    void Apply(FBBBCharacterInputContext &Context) const
    {
        Context.PhysicalPresentation.FallContacts.Append(Contacts);
    }
};
