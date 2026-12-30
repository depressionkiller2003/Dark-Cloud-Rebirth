#include "NorunePreview.h"
#include "RebirthPad.h"
#include "PlayControls.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"

ANorunePreviewMode::ANorunePreviewMode()
{
    HUDClass = ARebirthPlayControls::StaticClass();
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
    if (UGameplayStatics::IsGamePaused(this)) return;
    const auto Pad=RebirthPad::Poll();
    if ((Pad.Pressed & RebirthPad::Circle) || WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right))
    {
        UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/TitleScreen/L_TitleScreen")), true);
        return;
    }
    if (APawn* CameraPawn = GetPawn())
    {
        if (Pad.Connected)
        {
            FRotator Look=GetControlRotation();
            Look.Yaw+=Pad.RX*110.f*DeltaSeconds;
            Look.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Look.Pitch)+Pad.RY*86.f*DeltaSeconds,-88.f,88.f);
            SetControlRotation(Look);
            CameraPawn->AddMovementInput(Look.Vector(),Pad.Y);
            CameraPawn->AddMovementInput(FRotationMatrix(Look).GetUnitAxis(EAxis::Y),Pad.X);
            CameraPawn->AddMovementInput(FVector::UpVector,float(bool(Pad.Held & RebirthPad::R2))-float(bool(Pad.Held & RebirthPad::L2)));
        }
        if (auto* Move = Cast<UFloatingPawnMovement>(CameraPawn->GetMovementComponent()))
        {
            Move->MaxSpeed = (IsInputKeyDown(EKeys::LeftShift) || (Pad.Held & (RebirthPad::L3|RebirthPad::R1))) ? 6500.f : 1200.f;
            Move->Acceleration = Move->Deceleration = 12500.f;
        }
    }
}
