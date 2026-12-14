#include "BBBMonsterNavigation.h"

#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Movement/BBBMonsterNavigationFragment.h"
#include "NavMesh/RecastQueryFilter.h"
#include "NavMesh/RecastHelpers.h"
#include "DetourCrowd/DetourPathCorridor.h"

void FBBBMonsterNavigation::Reset(FBBBMonsterNavigationFragment& Path)
{
    // 清路线时一起清掉拐点和墙边 否则避让还会参考上一条路
    Path.NativePath.Reset();
    Path.Corridor.Reset();
    Path.Filter.Reset();
    Path.Corners.Reset();
    Path.Walls.Reset();
    Path.bHasPath = false;
    Path.bCornersValid = false;
    Path.TraversalPoly = 0;
    Path.TraversalLink = FNavLinkId::Invalid;
    Path.RemainingDistance = 0;
    Path.NextBoundaryTime = 0;
    Path.NextCorridorValidTime = 0;
}

void FBBBMonsterNavigation::Feedback(FBBBMonsterNavigationFragment& Path, const FVector& Feet, dtNavMeshQuery* Query)
{
    if (!Path.bHasPath || !Path.Corridor || !Query || !Path.Filter)
    {
        return;
    }
    const auto* Filter = static_cast<const FRecastQueryFilter*>(Path.Filter->GetImplementation());
    const auto Point = Unreal2RecastPoint(Feet);
    Path.Corridor->movePosition(&Point.X, Query, Filter);
}

FVector FBBBMonsterNavigation::Constrain(const FBBBMonsterNavigationFragment& Path, const FVector& Feet, dtNavMeshQuery* Query)
{
    bool bUnusedHeight = false;
    FVector Result = ConstrainWithHeight(Path, Feet, Query, bUnusedHeight);
    Result.Z = Feet.Z;
    return Result;
}

FVector FBBBMonsterNavigation::ConstrainWithHeight(const FBBBMonsterNavigationFragment& Path, const FVector& Feet, dtNavMeshQuery* Query, bool& bOutHasHeight)
{
    bOutHasHeight = false;
    if (!Path.bHasPath || !Path.Corridor || !Query || !Path.Filter)
    {
        return Feet;
    }
    const auto* Filter = static_cast<const FRecastQueryFilter*>(Path.Filter->GetImplementation());
    const auto Target = Unreal2RecastPoint(Feet);
    dtReal Result[3];
    dtPolyRef Visited[16];
    int32 Count = 0;
    const dtStatus Status = Query->moveAlongSurface(Path.Corridor->getFirstPoly(),
        Path.Corridor->getPos(), &Target.X, Filter, Result, Visited, &Count, UE_ARRAY_COUNT(Visited));
    if (dtStatusFailed(Status))
    {
        return Recast2UnrealPoint(Path.Corridor->getPos());
    }
    const dtPolyRef LandPoly = Count > 0 ? Visited[Count - 1] : Path.Corridor->getFirstPoly();
    dtReal PolyHeight = 0;
    if (LandPoly != 0 && !dtStatusFailed(Query->getPolyHeight(LandPoly, Result, &PolyHeight)))
    {
        Result[1] = PolyHeight;
        bOutHasHeight = true;
    }
    FVector Constrained = Recast2UnrealPoint(Result);
    if (!bOutHasHeight)
    {
        Constrained.Z = Feet.Z;
    }
    return Constrained;
}

void FBBBMonsterNavigation::FinishTraversal(FBBBMonsterNavigationFragment& Path, const FVector& Feet, dtNavMeshQuery* Query)
{
    if (Path.TraversalPoly == 0 || !Path.Corridor || !Query)
    {
        Reset(Path);
        return;
    }
    dtPolyRef Refs[2];
    dtReal Start[3];
    dtReal End[3];
    if (!Path.Corridor->moveOverOffmeshConnection(Path.TraversalPoly, Refs, Path.Corridor->getPos(), Start, End, Query))
    {
        Reset(Path);
        return;
    }
    Path.TraversalPoly = 0;
    Path.TraversalLink = FNavLinkId::Invalid;
    Path.NextBoundaryTime = 0;
    Feedback(Path, Feet, Query);
}
