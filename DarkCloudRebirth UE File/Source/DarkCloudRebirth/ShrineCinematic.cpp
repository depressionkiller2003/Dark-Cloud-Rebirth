#include "ShrineCinematic.h"
#include "ShrineDialogue.h"
#include "TitleScreen.h"
#include "EngineUtils.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

ARebirthShrineCinematic::ARebirthShrineCinematic()
{
    PrimaryActorTick.bCanEverTick = true;
}

void ARebirthShrineCinematic::BeginPlay()
{
    Super::BeginPlay();
    CameraKeyIndex = 0;
    CandleComponents.Reset(CandleLights.Num());
    for (const auto& Candle : CandleLights)
        CandleComponents.Emplace(Candle ? Candle->FindComponentByClass<UPointLightComponent>() : nullptr);
    RitualComponent = RitualLight ? RitualLight->FindComponentByClass<UPointLightComponent>() : nullptr;
    if (auto* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());
        if (Camera) PC->SetViewTarget(Camera);
        PC->SetCinematicMode(true, true, false, true, true);
        PC->ClientSetHUD(AShrineDialogue::StaticClass());
    }
    const bool bPreviewStart = FParse::Value(FCommandLine::Get(), TEXT("ShrineStart="), Elapsed);
    FParse::Value(FCommandLine::Get(), TEXT("ShrineHold="), HoldTime);
    FParse::Value(FCommandLine::Get(), TEXT("ShrineCapture="), CapturePath);
    FParse::Value(FCommandLine::Get(), TEXT("ShrineCaptureAll="), CaptureDirectory);
    const auto& URL = GetWorld()->URL;
    const TCHAR* SlotOption = URL.GetOption(TEXT("JournalSlot="), nullptr);
    const TCHAR* CreatedOption = URL.GetOption(TEXT("JournalCreated="), nullptr);
    if (URL.HasOption(TEXT("FromNaming")) && SlotOption && CreatedOption && FCString::IsNumeric(SlotOption) &&
        FCString::IsNumeric(CreatedOption) && HoldTime < 0 && CapturePath.IsEmpty() && CaptureDirectory.IsEmpty() &&
        !bPreviewStart)
    {
        const int32 Slot = FCString::Atoi(SlotOption);
        const FString File = RebirthJournal::SlotName(Slot);
        auto* Loaded = File.IsEmpty() ? nullptr : Cast<URebirthProfile>(UGameplayStatics::LoadGameFromSlot(File, 0));
        if (Loaded && Loaded->CreatedAt.GetTicks() == FCString::Atoi64(CreatedOption) &&
            Loaded->OpeningStage == TEXT("OpeningReady") && Loaded->ShrineSeconds >= 0 && Loaded->ShrineSeconds < Duration)
        {
            Journey = Loaded;
            if (RebirthJournal::IsManual(Slot)) Journey->SourceJournal = Slot;
            Elapsed = Journey->ShrineSeconds;
            LastCheckpoint = RebirthJournal::CheckpointAt(Elapsed);
            bSeekOnFirstTick = Elapsed > 0;
        }
    }
    if (HoldTime >= 0) Elapsed = HoldTime;
    Elapsed = FMath::Clamp(Elapsed, 0.f, FMath::Max(0.f, Duration - .01f));
    UE_LOG(LogTemp, Display, TEXT("SHRINE_FILM_STARTED keys=%d duration=%.2f environment_only=1"), CameraKeys.Num(), Duration);
    Tick(0);
}

void ARebirthShrineCinematic::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Camera || CameraKeys.Num() < 2) return;
    // BeginPlay calls Tick(0) before other actors necessarily have initialized their players.
    if (bSeekOnFirstTick && DeltaSeconds > 0.f)
    {
        for (TActorIterator<ALevelSequenceActor> It(GetWorld()); It; ++It)
            if (auto* Player = It->GetSequencePlayer())
            {
                Player->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(Elapsed, EUpdatePositionMethod::Jump));
                if (!Player->IsPlaying()) Player->Play();
            }
        bSeekOnFirstTick = false;
    }
    if (GetWorld()->URL.HasOption(TEXT("FromNaming")) && HoldTime < 0 && Elapsed + DeltaSeconds >= Duration)
    {
        SetActorTickEnabled(false);
        FString ReturnOptions;
        if (Journey && !RebirthJournal::SaveCheckpoint(Journey, FMath::RoundToInt(Duration), true))
        {
            // A failed automatic write may only update a manual journal with explicit confirmation.
            ReturnOptions = FString::Printf(TEXT("SaveShrine=%d?JournalCreated=%lld?SaveFailed=1"),
                Journey->SourceJournal, Journey->CreatedAt.GetTicks());
        }
        UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/TitleScreen/L_TitleScreen")), true, ReturnOptions);
        return;
    }
    Elapsed = FMath::Fmod(Elapsed + (HoldTime >= 0 ? 0.f : DeltaSeconds), FMath::Max(1.f, Duration));
    if (Journey)
    {
        const int32 Minute = RebirthJournal::CheckpointAt(Elapsed);
        if (Minute > LastCheckpoint)
        {
            LastCheckpoint = Minute;
            if (!RebirthJournal::SaveCheckpoint(Journey, Minute, false))
                UE_LOG(LogTemp, Warning, TEXT("Unable to save the shrine checkpoint at %d seconds."), Minute);
        }
    }
    if (!CapturePath.IsEmpty())
    {
        CaptureWait += DeltaSeconds;
        if (!Captured && CaptureWait > 18.f)
        {
            FScreenshotRequest::RequestScreenshot(CapturePath, false, false);
            Captured = true;
            UE_LOG(LogTemp, Display, TEXT("SHRINE_CAPTURE_REQUESTED %s"), *CapturePath);
        }
        if (Captured && CaptureWait > 22.f) FPlatformMisc::RequestExit(false);
    }
    // Keep the last key at or before film time. Restart on a loop or backwards seek.
    if (!CameraKeys.IsValidIndex(CameraKeyIndex) || CameraKeys[CameraKeyIndex].Time > Elapsed)
        CameraKeyIndex = 0;
    while (CameraKeyIndex + 1 < CameraKeys.Num() && CameraKeys[CameraKeyIndex + 1].Time <= Elapsed)
        ++CameraKeyIndex;
    const int32 Index = CameraKeyIndex;
    const auto& A = CameraKeys[Index];
    const auto& B = CameraKeys[FMath::Min(Index + 1, CameraKeys.Num() - 1)];
    const float Alpha = A.Shot == B.Shot ? FMath::Clamp((Elapsed - A.Time) / FMath::Max(.0001f, B.Time - A.Time), 0.f, 1.f) : 0.f;
    const FVector Eye = FMath::Lerp(A.Eye, B.Eye, Alpha);
    const FVector Target = FMath::Lerp(A.Target, B.Target, Alpha);
    Camera->SetActorLocationAndRotation(Eye, (Target - Eye).Rotation());
    Camera->GetCameraComponent()->SetFieldOfView(FMath::Lerp(A.Fov, B.Fov, Alpha));
    if (CurrentShot != A.Shot)
    {
        CurrentShot = A.Shot;
        ShotTime = 0;
        Camera->GetCameraComponent()->NotifyCameraCut();
        UE_LOG(LogTemp, Display, TEXT("SHRINE_FILM_SHOT %d time=%.2f"), CurrentShot, Elapsed);
    }
    ShotTime += DeltaSeconds;
    if (!CaptureDirectory.IsEmpty())
    {
        CaptureWait += DeltaSeconds;
        if (CaptureWait > 20.f && ShotTime > 3.f && !CapturedShots.Contains(CurrentShot))
        {
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(CaptureDirectory, FString::Printf(TEXT("Shot%02d.png"), CurrentShot)), false, false);
            CapturedShots.Add(CurrentShot);
            UE_LOG(LogTemp, Display, TEXT("SHRINE_CAPTURE_SHOT %d"), CurrentShot);
        }
        const int32 ShotCount = CameraKeys.Last().Shot + 1;
        if (CapturedShots.Num() == ShotCount)
        {
            FinishCaptureWait += DeltaSeconds;
            if (FinishCaptureWait > 3.f) FPlatformMisc::RequestExit(false);
        }
    }
    // The overhead flash decays while the camera moves back over the urn.
    const float Strike = FMath::SmoothStep(172.43f, 172.52f, Elapsed)
        * (1.f - FMath::SmoothStep(172.52f, 174.24f, Elapsed));
    const float Summon = FMath::SmoothStep(183.63f, 187.9f, Elapsed)
        * (1.f - FMath::SmoothStep(195.6f, 200.2f, Elapsed));
    for (int32 I = 0; I < CandleComponents.Num(); ++I)
        if (auto* Light = CandleComponents[I].Get()) Light->SetIntensity(1700.f * (1.f + 1.5f * Strike + .65f * Summon + .07f * FMath::Sin(Elapsed * 8.7f + I * 2.3f) + .035f * FMath::Sin(Elapsed * 17.1f + I)));
    if (auto* Light = RitualComponent.Get()) Light->SetIntensity(18000.f * (1.f + 4.f * Strike + 2.f * Summon + .16f * FMath::Sin(Elapsed * .8f)));
    if (auto* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        const float Fade = FMath::Max(1.f - FMath::Clamp(Elapsed / 1.4f, 0.f, 1.f), FMath::Clamp((Elapsed - Duration + 2.f) / 2.f, 0.f, 1.f));
        if (PC->PlayerCameraManager)
        {
            const FLinearColor Glow(1.f, .76f, .97f);
            PC->PlayerCameraManager->SetManualCameraFade(FMath::Max(Fade, .72f * Strike),
                Strike > 0.f ? Glow : FLinearColor::Black, false);
        }
    }
}


