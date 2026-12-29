#pragma once
#include "CoreMinimal.h"

/** 背包主界面文案 物品名称与描述继续使用物品自身展示数据 */
namespace BBBItemText
{
inline const FText Backpack = NSLOCTEXT("BBBPlayerItems", "Backpack", "背包");
inline const FText Weapons = NSLOCTEXT("BBBPlayerItems", "Weapons", "武器");
inline const FText Character = NSLOCTEXT("BBBPlayerItems", "Character", "角色");
inline const FText Wearables = NSLOCTEXT("BBBPlayerItems", "Wearables", "穿戴");
inline const FText Consumables = NSLOCTEXT("BBBPlayerItems", "Consumables", "消耗品");
inline const FText Misc = NSLOCTEXT("BBBPlayerItems", "Misc", "杂物");
inline const FText Return = NSLOCTEXT("BBBPlayerItems", "Return", "返回");
inline const FText Health = NSLOCTEXT("BBBPlayerItems", "Health", "生命  {0} / {1}");
inline const FText PlacementRejected = NSLOCTEXT("BBBPlayerItems", "PlacementRejected", "此位置无法放置该物品");

/** @param Slot	角色提供的穿戴位置标识 @return 仅用于界面的中文位置名称 */
inline FText WearPosition(const FName Slot)
{
    static const TMap<FName, FText> Labels = {
        {TEXT("Headgear"), NSLOCTEXT("BBBPlayerItems", "HeadgearPosition", "头饰")},
        {TEXT("Face"), NSLOCTEXT("BBBPlayerItems", "FacePosition", "面部")},
        {TEXT("Upper"), NSLOCTEXT("BBBPlayerItems", "UpperPosition", "上装")},
        {TEXT("Vest"), NSLOCTEXT("BBBPlayerItems", "VestPosition", "背心")},
        {TEXT("Back"), NSLOCTEXT("BBBPlayerItems", "BackPosition", "背负")},
        {TEXT("Belt"), NSLOCTEXT("BBBPlayerItems", "BeltPosition", "腰带")},
        {TEXT("Lower"), NSLOCTEXT("BBBPlayerItems", "LowerPosition", "下装")},
        {TEXT("Hands"), NSLOCTEXT("BBBPlayerItems", "HandsPosition", "手部")}};
    if (const FText *Label = Labels.Find(Slot))
    {
        return *Label;
    }
    return Wearables;
}
}
