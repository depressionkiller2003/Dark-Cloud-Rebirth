#pragma once
#include "CoreMinimal.h"
#include "PlayControls.h"
#include "ShrineDialogue.generated.h"

class ARebirthShrineCinematic;
class UTexture2D;

struct FShrineLine
{
    double Start = 0, End = 0;
    float X = .5f, Y = .8f, Tail = -1, Rate = 0;
    FString Speaker;
    TArray<FString> Rows;
    TArray<FVector2D> RowGlyphs;
    float RevealRate = 0.f;
    float Size = 0, Width = 0;
    int32 Count = 0;
};

UCLASS()
class AShrineDialogue : public ARebirthPlayControls
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    virtual void BeginPlay() override;
private:
    TWeakObjectPtr<ARebirthShrineCinematic> Film;
    UPROPERTY() TObjectPtr<UTexture2D> Parchment;
    UPROPERTY() TObjectPtr<UTexture2D> Letters;
    TArray<FShrineLine> Cues;
    TMap<TCHAR, FVector2D> Glyphs;
};
