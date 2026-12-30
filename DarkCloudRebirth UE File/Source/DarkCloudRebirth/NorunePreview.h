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

    // Gameplay supplies the chosen enemy. Passing nullptr releases the lock.
    UFUNCTION(BlueprintCallable, Category="Camera")
    void SetLockOnTarget(AActor* Target);
    bool IsShoulderPreview() const { return bPreviewShoulder; }
private:
    UPROPERTY(Transient) TObjectPtr<class USpringArmComponent> Boom;
    UPROPERTY(Transient) TObjectPtr<class UCameraComponent> FollowCamera;
    UPROPERTY(Transient) TObjectPtr<class URebirthPreferences> CameraPreferences;
    TWeakObjectPtr<AActor> LockOnTarget;
    bool bPreviewShoulder = false;
    float CameraBlend = 0.f;
    void UpdateFollowCamera(float DeltaSeconds);
};

UCLASS()
class ANorunePreviewMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ANorunePreviewMode();
};
