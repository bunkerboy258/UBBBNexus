#include "BBBMonsterDirectorBillboardComponent.h"

#if WITH_EDITOR
#include "Engine/Texture2D.h"
#include "Engine/World.h"

void UBBBMonsterDirectorBillboardComponent::OnRegister()
{
    // 只给编辑器里的模块画图标 运行游戏不需要创建这张纹理
    if (!IsRunningCommandlet() && GetWorld() && GetWorld()->WorldType == EWorldType::Editor)
    {
        static TWeakObjectPtr<UTexture2D> ZombieSprite;
        if (!ZombieSprite.IsValid())
        {
            constexpr int32 Size = 16;
            constexpr ANSICHAR Glyph[Size][Size + 1] = {
                "................",
                ".....######.....",
                "....########....",
                "....##.##.##....",
                "....########....",
                ".....##..##.....",
                "......####......",
                "..##..####.##...",
                ".##############.",
                "##....####...###",
                "......####......",
                ".....######.....",
                ".....##..##.....",
                "....##....##....",
                "...###....###...",
                "................",
            };
            FColor Pixels[Size * Size];
            for (int32 Y = 0; Y < Size; ++Y)
            {
                for (int32 X = 0; X < Size; ++X)
                {
                    Pixels[Y * Size + X] = Glyph[Y][X] == '#' ? FColor::White : FColor::Transparent;
                }
            }
            ZombieSprite = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8, NAME_None,
                TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Pixels), sizeof(Pixels)));
        }
        SetSprite(ZombieSprite.Get());
    }
    Super::OnRegister();
}
#endif
