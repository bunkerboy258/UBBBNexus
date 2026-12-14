#include "BBBSlimeTrait.h"
#include "MassEntityTemplateRegistry.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Slime/Fragments/BBBSlimeInputFragment.h"

void UBBBSlimeTrait::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld&) const
{
    // 一列保存当前状态 另一列放还没处理的出生或同步输入
    BuildContext.AddFragment<FBBBSlimeFragment>();
    BuildContext.AddFragment<FBBBSlimeInputFragment>();
}
