#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PlayControls.generated.h"

UCLASS()
class ARebirthPlayControls : public AHUD
{
    GENERATED_BODY()
public:
    ARebirthPlayControls();
    virtual void Tick(float DeltaSeconds) override;
    virtual void DrawHUD() override;
private:
    bool bHeldPause=false;
    bool bHeldMap=false;
    double NoticeUntil=0;
};
