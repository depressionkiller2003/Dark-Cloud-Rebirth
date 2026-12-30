#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "NorunePreview.generated.h"

UCLASS()
class ANorunePreviewController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
};

UCLASS()
class ANorunePreviewMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ANorunePreviewMode();
};
