#pragma once

#include "CoreMinimal.h"

struct FBBBMonsterNavigationFragment;
class dtNavMeshQuery;

/** 用小怪实际走到的位置修正导航走廊 保持下一步寻路的起点和脚下一致 */
struct FBBBMonsterNavigation
{
    /**
     * @param Path	当前路线
     * @return 无
     */
    static void Reset(FBBBMonsterNavigationFragment& Path);
    /**
     * @param Path	当前路线
     * @param Query	当前执行批次独占的路径查询器
     * @param Feet	实际脚底位置
     * @return 无
     */
    static void Feedback(FBBBMonsterNavigationFragment& Path, const FVector& Feet, dtNavMeshQuery* Query);
    /**
     * @param Path	当前路线
     * @param Query	当前执行批次独占的路径查询器
     * @param Feet	期望脚底位置
     * @return 导航网格允许的脚底位置
     */
    static FVector Constrain(const FBBBMonsterNavigationFragment& Path, const FVector& Feet, dtNavMeshQuery* Query);
    /**
     * @param Path	当前路线
     * @param Feet	期望脚底位置
     * @param Query	当前执行批次独占的路径查询器
     * @param bOutHasHeight	是否成功采样到导航多边形高度
     * @return 导航网格允许且贴合多边形高度的脚底位置
     */
    static FVector ConstrainWithHeight(const FBBBMonsterNavigationFragment& Path, const FVector& Feet, dtNavMeshQuery* Query, bool& bOutHasHeight);
    /**
     * @param Path	当前路线
     * @param Query	当前执行批次独占的路径查询器
     * @param Feet	跨障后的实际脚底
     * @return 无
     */
    static void FinishTraversal(FBBBMonsterNavigationFragment& Path, const FVector& Feet, dtNavMeshQuery* Query);
};
