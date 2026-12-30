#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShrineCinematic.generated.h"

class URebirthProfile;
class ACameraActor;
class APointLight;

USTRUCT(BlueprintType)
struct FShrineCameraKey
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere) float Time = 0;
    UPROPERTY(EditAnywhere) FVector Eye = FVector::ZeroVector;
    UPROPERTY(EditAnywhere) FVector Target = FVector::ZeroVector;
    UPROPERTY(EditAnywhere) float Fov = 55;
    UPROPERTY(EditAnywhere) int32 Shot = 0;
};

// Direct previews loop without reading or writing journals.
UCLASS()
class ARebirthShrineCinematic : public AActor
{
    GENERATED_BODY()
public:
    ARebirthShrineCinematic();
    float GetFilmTime() const { return Elapsed; }
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    UPROPERTY(EditAnywhere) TArray<FShrineCameraKey> CameraKeys;
    UPROPERTY(EditAnywhere) TObjectPtr<ACameraActor> Camera;
    UPROPERTY(EditAnywhere) TArray<TObjectPtr<APointLight>> CandleLights;
    UPROPERTY(EditAnywhere) TObjectPtr<APointLight> RitualLight;
    UPROPERTY(EditAnywhere) float Duration = 80;
private:
    UPROPERTY(Transient) TObjectPtr<URebirthProfile> Journey;
    int32 LastCheckpoint = 0;
    bool bSeekOnFirstTick = false;
    float Elapsed = 0;
    int32 CurrentShot = INDEX_NONE;
    int32 CameraKeyIndex = 0;
    TArray<TWeakObjectPtr<class UPointLightComponent>> CandleComponents;
    TWeakObjectPtr<class UPointLightComponent> RitualComponent;
    float HoldTime = -1;
    float CaptureWait = 0;
    FString CapturePath;
    bool Captured = false;
    FString CaptureDirectory;
    TSet<int32> CapturedShots;
    float ShotTime = 0;
    float FinishCaptureWait = 0;
};
