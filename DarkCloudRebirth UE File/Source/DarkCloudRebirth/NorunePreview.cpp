#include "NorunePreview.h"
#include "TitleScreen.h"
#include "RebirthCameraSettings.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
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
        CameraPreferences = URebirthPreferences::LoadFor(this);
        Boom = NewObject<USpringArmComponent>(CameraPawn);
        Boom->SetupAttachment(CameraPawn->GetRootComponent());
        Boom->bUsePawnControlRotation = true;
        Boom->bInheritRoll = false;
        Boom->bDoCollisionTest = true;
        Boom->ProbeSize = 14.f;
        Boom->TargetOffset = FVector(0,0,64);
        Boom->TargetArmLength = RebirthCamera::ArmLength(CameraPreferences->ExploreDistance);
        Boom->RegisterComponent();
        FollowCamera = NewObject<UCameraComponent>(CameraPawn);
        FollowCamera->SetupAttachment(Boom, USpringArmComponent::SocketName);
        FollowCamera->bUsePawnControlRotation = false;
        FollowCamera->SetFieldOfView(CameraPreferences->ExploreFOV);
        FollowCamera->RegisterComponent();
        CameraPawn->bFindCameraComponentWhenViewTarget = true;
        SetViewTarget(CameraPawn);
    }
}

void ANorunePreviewController::SetLockOnTarget(AActor* Target)
{
    bPreviewShoulder = false;
    LockOnTarget = Target != GetPawn() && IsValid(Target) ? Target : nullptr;
}

void ANorunePreviewController::UpdateFollowCamera(float DeltaSeconds)
{
    if (!Boom || !FollowCamera || !CameraPreferences) return;
    const auto* Target = LockOnTarget.Get();
    const bool Locked = Target || bPreviewShoulder;
    CameraBlend = FMath::FInterpConstantTo(CameraBlend, Locked ? 1.f : 0.f, DeltaSeconds, 3.5f);
    const float T = FMath::SmoothStep(0.f, 1.f, CameraBlend);
    const float Length = FMath::Lerp(RebirthCamera::ArmLength(CameraPreferences->ExploreDistance),
        RebirthCamera::ArmLength(CameraPreferences->LockDistance), T);
    Boom->TargetArmLength = Length;
    // SocketOffset keeps the lateral shift inside the spring arm collision sweep.
    Boom->SocketOffset = FVector(0, T * 58.f, -T * 8.f);
    FollowCamera->SetFieldOfView(FMath::Lerp(float(CameraPreferences->ExploreFOV),float(CameraPreferences->LockFOV),T));
    if (Target)
    {
        const FVector Aim = Target->GetTargetLocation(GetPawn()) - (GetPawn()->GetActorLocation() + Boom->TargetOffset);
        if (!Aim.IsNearlyZero())
        {
            FRotator Facing = Aim.Rotation();
            Facing.Yaw -= FMath::RadiansToDegrees(FMath::Atan2(Boom->SocketOffset.Y, FMath::Max(Aim.Size2D(), 100.0)));
            Facing.Pitch = FMath::Clamp(Facing.Pitch, -75.0, 75.0);
            SetControlRotation(FMath::RInterpTo(GetControlRotation(), Facing, DeltaSeconds, 12.f));
        }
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
        // The terrain preview has no enemies. Let players inspect the two framings.
        if ((Pad.Pressed & RebirthPad::L1) || WasInputKeyJustPressed(EKeys::C) ||
            (!Pad.Connected && WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder)))
        {
            if (LockOnTarget.IsValid()) SetLockOnTarget(nullptr);
            else bPreviewShoulder = !bPreviewShoulder;
        }
        UpdateFollowCamera(DeltaSeconds);
        if (auto* Move = Cast<UFloatingPawnMovement>(CameraPawn->GetMovementComponent()))
        {
            Move->MaxSpeed = (IsInputKeyDown(EKeys::LeftShift) || (Pad.Held & (RebirthPad::L3|RebirthPad::R1))) ? 6500.f : 1200.f;
            Move->Acceleration = Move->Deceleration = 12500.f;
        }
    }
}
