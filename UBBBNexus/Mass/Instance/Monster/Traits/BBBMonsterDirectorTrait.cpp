#include "BBBMonsterDirectorTrait.h"
#include "MassEntityTemplateRegistry.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Spawn/BBBMonsterSpawnInputFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Fragments/Director/BBBMonsterDirectorInputFragment.h"
#include "BBBWork/UBBBNexus/Mass/Instance/Monster/Tags/BBBMonsterDirectorTag.h"

void UBBBMonsterDirectorTrait::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const
{
    // 导演只需要调度和出生相关的数据 不给它装普通小怪的移动和身体数据
    BuildContext.AddTag<FBBBMonsterDirectorTag>();
    BuildContext.AddFragment<FBBBMonsterSpawnFragment>();
    BuildContext.AddFragment<FBBBMonsterSpawnInputFragment>();
    BuildContext.AddFragment<FBBBMonsterDirectorFragment>();
    BuildContext.AddFragment<FBBBMonsterDirectorSpawnFragment>();
    BuildContext.AddFragment<FBBBMonsterDirectorInputFragment>();
}
