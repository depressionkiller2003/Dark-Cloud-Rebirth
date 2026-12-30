#include "NorunePreview.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"

ANorunePreviewMode::ANorunePreviewMode()
{
    PlayerControllerClass = ANorunePreviewController::StaticClass();
    DefaultPawnClass = ADefaultPawn::StaticClass();
}

void ANorunePreviewController::BeginPlay()
{
    Super::BeginPlay();
    SetInputMode(FInputModeGameOnly());
    bShowMouseCursor = false;
    if (APawn* CameraPawn = GetPawn())
    {
        CameraPawn->SetActorLocation(FVector(-195000,65000,10200));
        SetControlRotation(FRotator(-13,-41,0));
    }
}

void ANorunePreviewController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right))
    {
        UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/TitleScreen/L_TitleScreen")), true);
        return;
    }
    if (APawn* CameraPawn = GetPawn())
    {
        if (auto* Move = Cast<UFloatingPawnMovement>(CameraPawn->GetMovementComponent()))
        {
            Move->MaxSpeed = IsInputKeyDown(EKeys::LeftShift) ? 6500.f : 1200.f;
            Move->Acceleration = Move->Deceleration = 12500.f;
        }
    }
}
