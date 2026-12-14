#include "BBBMonsterClimbLinkComponent.h"

#include "BBBMonsterClimbLinkActor.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Processors/Movement/BBBMonsterNavigationRequest.h"

bool UBBBMonsterClimbLinkComponent::IsLinkPathfindingAllowed(const UObject* Querier) const
{
    const auto* Query = Cast<UBBBMonsterNavigationRequest>(Querier);
    const auto* Link = Cast<ABBBMonsterClimbLinkActor>(GetOwner());
    if (!Query || !Link || !Super::IsLinkPathfindingAllowed(Querier))
    {
        return false;
    }
    // 同一处台沿对不同小怪未必都能通行 用这次寻路请求带来的高度上限检查
    const float Height = Link->GetLedge().Z - Link->GetEntry().Z;
    return Height > 0 && Height <= Query->TraversalLimit;
}
