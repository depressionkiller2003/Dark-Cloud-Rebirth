#include "TitleScreen.h"
#include "RebirthPad.h"
#include "MenuRenderScale.h"
#include "RebirthCameraSettings.h"

#include "CanvasItem.h"
#include "Components/AudioComponent.h"
#include "Components/InputComponent.h"
#include "Engine/Canvas.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Texture2D.h"
#include "Fonts/SlateFontInfo.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Modules/ModuleManager.h"
#include "Sound/SoundBase.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, DarkCloudRebirth, "DarkCloudRebirth");

namespace
{
    constexpr int32 OptionsTabs = 4;
    constexpr int32 CameraTab = 3;
    constexpr int32 CameraReset = OptionsTabs + 4;
    constexpr int32 CameraBack = CameraReset + 1;
    constexpr float SliderLeft = 959.f, SliderRight = 1290.f;
    constexpr int32 GraphicsApply = OptionsTabs + 6;
    constexpr int32 GraphicsBack = GraphicsApply + 1;
    const FIntPoint DisplaySizes[] = {{1280, 720}, {1920, 1080}, {2560, 1440}, {3840, 2160}};
    constexpr EWindowMode::Type WindowModes[] = {EWindowMode::Windowed, EWindowMode::WindowedFullscreen, EWindowMode::Fullscreen};
    constexpr int32 GraphicsQualityLevels[] = {0, 1, 2, 3, 4};
    constexpr int32 FrameCaps[] = {30, 60, 120, 144, 0};
    const TCHAR* GraphicsPresets[] = {TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Epic"), TEXT("Cinematic")};

    void RestoreAutoScreenPercentage()
    {
        // Unreal skips the screen-percentage write when sg.ResolutionQuality is zero.
        // Release only the old scalability override, leaving command-line overrides alone.
        IConsoleVariable* Percentage = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
        if (Percentage && (Percentage->GetFlags() & ECVF_SetByMask) == ECVF_SetByScalability)
            Percentage->Set(0.f, ECVF_SetByScalability);
    }

    template <typename T, int32 Count>
    T CycleOption(const T (&Values)[Count], T Current, int32 Direction)
    {
        for (int32 Index = 0; Index < Count; ++Index)
            if (Values[Index] == Current) return Values[(Index + Direction + Count) % Count];
        return Values[Direction > 0 ? 0 : Count - 1];
    }

    constexpr float PromptDelaySeconds = 0.6f;
    constexpr float FadeOutSeconds = 0.35f;
    constexpr float BlackHoldSeconds = 0.12f;
    constexpr float FadeInSeconds = 0.35f;
    constexpr float ArtWidth = 948.0f;
    constexpr float ArtHeight = 460.0f;
    const FLinearColor Gold(1.0f, 0.73f, 0.34f);
    const FLinearColor Cream(0.95f, 0.9f, 0.78f);
    const FLinearColor Muted(0.51f, 0.49f, 0.55f);
    constexpr int32 BookPageCount = 12;
    constexpr int32 MaxHeroNameLength = 12;
    const TCHAR* NameAlphabet = TEXT("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz");
    const TCHAR* NameSymbols = TEXT("0123456789'\"!?&+-*/%()@<>{}[]:,.$=#|;^  ");
    struct FNameControlBox
    {
        float X = 0, Y = 0, W = 0, H = 0;
        FVector2D Center() const { return FVector2D(X + W * 0.5f, Y + H * 0.5f); }
    };
    FNameControlBox NameControlBox(int32 Index, bool Symbols)
    {
        if (Index >= 0 && Index < (Symbols ? 40 : 52))
        {
            if (Symbols && NameSymbols[Index] == ' ') return {};
            const int32 Columns = Symbols ? 10 : 13;
            return {Symbols ? 350.0f + (Index % Columns) * 91 : 335.0f + (Index % Columns) * 72,
                481.0f + (Index / Columns) * 64, Symbols ? 76.0f : 64.0f, 54};
        }
        switch (Index)
        {
        case 52: return {460, 805, 200, 44}; // Space; modern convenience below the retail frame.
        case 55: return {483, 398, 108, 44}; // DEL.
        case 56: return {690, 805, 200, 44}; // Clear.
        case 57: return {935, 346, 185, 44}; // Default.
        case 58: return {1132, 346, 168, 96}; // Decide.
        case 59: return {920, 805, 200, 44}; // Back.
        case 60: return {327, 346, 238, 44}; // Alphabet.
        case 61: return {577, 346, 346, 44}; // Symbol / numbers.
        case 62: return {327, 398, 66, 44};
        case 63: return {405, 398, 66, 44};
        case 64: return {603, 398, 108, 44}; // Insert / overwrite.
        case 65: return {723, 398, 397, 44}; // Profile.
        default: return {};
        }
    }
    int32 NameNeighbor(int32 Selected, int32 DX, int32 DY, bool Symbols)
    {
        const FVector2D From = NameControlBox(Selected, Symbols).Center();
        int32 Best = Selected;
        double Score = MAX_dbl;
        for (int32 Index = 0; Index < 66; ++Index)
        {
            const auto Box = NameControlBox(Index, Symbols);
            if (Index == Selected || Box.W <= 0) continue;
            const FVector2D Delta = Box.Center() - From;
            const double Forward = Delta.X * DX + Delta.Y * DY;
            if (Forward <= 1) continue;
            const double Cross = FMath::Abs(DY != 0 ? Delta.X : Delta.Y);
            // Prefer the same row/column before moving diagonally between toolbars.
            const double Candidate = (Cross <= 1 ? 0.0 : 10000.0) + Forward + Cross * 3;
            if (Candidate < Score) { Score = Candidate; Best = Index; }
        }
        return Best;
    }
    bool IsHeroNameValid(const FString& Value)
    {
        const FString Name = Value.TrimStartAndEnd();
        if (Name.IsEmpty() || Name.Len() > MaxHeroNameLength) return false;
        bool HasLetter = false;
        for (TCHAR C : Name)
        {
            const bool Letter = (C >= 'A' && C <= 'Z') || (C >= 'a' && C <= 'z');
            if (!Letter && C != ' ' && !FString(NameSymbols).Contains(FString::Chr(C))) return false;
            HasLetter |= Letter;
        }
        return HasLetter;
    }
    bool EditHeroName(FString& Name, int32& Cursor, TCHAR C, bool Insert)
    {
        Cursor = FMath::Clamp(Cursor, 0, Name.Len());
        if (Insert || Cursor == Name.Len())
        {
            if (Name.Len() >= MaxHeroNameLength) return false;
            Name.InsertAt(Cursor, C);
        }
        else Name[Cursor] = C;
        ++Cursor;
        return true;
    }

    // Original English messages 100-111 from the user's openbook.pak.
    const TCHAR* BookPassages[] = {
        TEXT("A book was found in some\nold ruins."),
        TEXT("All the scholars who decoded\nit puzzled over the mystery\nof the book."),
        TEXT("A world with two moons\nilluminating the sky..."),
        TEXT("The many dazzling adventures\nof a young boy..."),
        TEXT("But whether or not this is\na true story..."),
        TEXT("Do you believe in the story\nwoven in the book?"),
        TEXT("Maybe it's  a fantasy that\nexisted only in a boy's\nheart..."),
        TEXT("Let me tell you this story.\nThis ancient book tells of"),
        TEXT("a magical,"),
        TEXT("and magnificent"),
        TEXT("fairy tale..."),
        TEXT("And the hero of this wondrous\ntale, whose name is..."),
    };

    bool DeleteJournal(const FString& Slot, const TArray<uint8>& Expected, FString& Error)
    {
        TArray<uint8> Current;
        if (Expected.IsEmpty() || !UGameplayStatics::LoadDataFromSlot(Current, Slot, 0) || Current != Expected)
        {
            Error = TEXT("The journal changed or could not be read. Nothing was removed.");
            return false;
        }
        if (!UGameplayStatics::DeleteGameInSlot(Slot, 0) || UGameplayStatics::DoesSaveGameExist(Slot, 0))
        {
            Error = TEXT("Could not delete this file.");
            return false;
        }
        return true;
    }

    FString JournalLabel(int32 Index)
    {
        return Index == RebirthJournal::AutoSlot ? FString(TEXT("Auto-Save")) : FString::Printf(TEXT("Journal %02d"), Index);
    }

    bool WriteCheckpoint(const FString& Destination, const URebirthProfile* Journey, int32 Seconds, bool Complete)
    {
        if (!Journey || Journey->OpeningStage != TEXT("OpeningReady") ||
            !RebirthJournal::IsManual(Journey->SourceJournal) || Seconds <= 0 ||
            (!Complete && (Seconds % RebirthJournal::Interval || Seconds <= Journey->ShrineSeconds))) return false;
        auto* Snapshot = DuplicateObject<URebirthProfile>(Journey, GetTransientPackage());
        Snapshot->ShrineSeconds = Seconds;
        Snapshot->SavedAt = FDateTime::UtcNow();
        if (Complete) Snapshot->OpeningStage = TEXT("DarkShrineComplete");
        return UGameplayStatics::SaveGameToSlot(Snapshot, Destination, 0);
    }
}

FString RebirthJournal::SlotName(int32 Index)
{
    if (Index == AutoSlot) return TEXT("Rebirth_AutoSave");
    // Preserve the existing one-based disk names even though the first UI row is now automatic.
    return IsManual(Index) ? FString::Printf(TEXT("Rebirth_Profile_%d"), Index) : FString();
}

int32 RebirthJournal::CheckpointAt(float Seconds)
{
    return FMath::Max(0, FMath::FloorToInt(Seconds / Interval)) * Interval;
}

bool RebirthJournal::SaveCheckpoint(const URebirthProfile* Journey, int32 Seconds, bool Complete)
{
    return WriteCheckpoint(SlotName(AutoSlot), Journey, Seconds, Complete);
}

using RebirthJournal::SlotName;
using RebirthJournal::SlotCount;
using RebirthJournal::BackIndex;
using RebirthJournal::DeleteIndex;

RebirthJournal::EResult RebirthJournal::Finish(const FString& Slot, int64 Created)
{
    // Re-read on every attempt, including a manual confirmation after map travel.
    auto* Profile = Cast<URebirthProfile>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
    if (!Profile || Profile->OpeningStage != TEXT("OpeningReady") || Profile->CreatedAt.GetTicks() != Created)
        return EResult::Failed;
    Profile->SavedAt = FDateTime::UtcNow();
    Profile->OpeningStage = TEXT("DarkShrineComplete");
    return UGameplayStatics::SaveGameToSlot(Profile, Slot, 0) ? EResult::Saved : EResult::Failed;
}

URebirthPreferences* URebirthPreferences::LoadFor(UObject* Owner)
{
    URebirthPreferences* P = nullptr;
    if (UGameplayStatics::DoesSaveGameExist(TEXT("Rebirth_Preferences"), 0))
        P = Cast<URebirthPreferences>(UGameplayStatics::LoadGameFromSlot(TEXT("Rebirth_Preferences"), 0));
    if (!P) P = NewObject<URebirthPreferences>(Owner);
    P->MusicVolume = FMath::Clamp(P->MusicVolume, 0.f, 1.f);
    P->EffectsVolume = FMath::Clamp(P->EffectsVolume, 0.f, 1.f);
    P->ExploreDistance = RebirthCamera::Distance(P->ExploreDistance);
    P->LockDistance = RebirthCamera::Distance(P->LockDistance);
    P->ExploreFOV = RebirthCamera::FOV(P->ExploreFOV);
    P->LockFOV = RebirthCamera::FOV(P->LockFOV);
    return P;
}

void URebirthPreferences::ResetCamera()
{
    const auto* Defaults = GetDefault<URebirthPreferences>();
    ExploreDistance = Defaults->ExploreDistance;
    ExploreFOV = Defaults->ExploreFOV;
    LockDistance = Defaults->LockDistance;
    LockFOV = Defaults->LockFOV;
}

ARebirthTitleGameMode::ARebirthTitleGameMode()
{
    HUDClass = ARebirthTitleHUD::StaticClass();
    PlayerControllerClass = ARebirthTitleController::StaticClass();
    DefaultPawnClass = nullptr;
    bStartPlayersAsSpectators = true;
}

void ARebirthTitleController::SetupInputComponent()
{
    Super::SetupInputComponent();
    for (FKey Key : {EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom})
        InputComponent->BindKey(Key, IE_Pressed, this, &ARebirthTitleController::StartPressed);
    for (FKey Key : {EKeys::Up, EKeys::W, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up})
        InputComponent->BindKey(Key, IE_Pressed, this, &ARebirthTitleController::UpPressed);
    for (FKey Key : {EKeys::Down, EKeys::S, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down})
        InputComponent->BindKey(Key, IE_Pressed, this, &ARebirthTitleController::DownPressed);
    for (FKey Key : {EKeys::Left, EKeys::A, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left})
        InputComponent->BindKey(Key, IE_Pressed, this, &ARebirthTitleController::LeftPressed);
    for (FKey Key : {EKeys::Right, EKeys::D, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right})
        InputComponent->BindKey(Key, IE_Pressed, this, &ARebirthTitleController::RightPressed);
    for (FKey Key : {EKeys::Escape, EKeys::BackSpace, EKeys::Gamepad_FaceButton_Right})
        InputComponent->BindKey(Key, IE_Pressed, this, &ARebirthTitleController::BackPressed);
    bShowMouseCursor = true;
    bEnableClickEvents = true;
    bEnableMouseOverEvents = true;
    SetInputMode(FInputModeGameOnly());
}

void ARebirthTitleController::StartPressed()
{
    if (auto* HUD = Cast<ARebirthTitleHUD>(GetHUD())) HUD->ContinueToMenu();
}
bool ARebirthTitleController::InputKey(const FInputKeyEventArgs& Params)
{
    if (Params.Key.IsGamepadKey() && RebirthPad::Native()) return true;
    if (Params.Event == IE_Pressed || Params.Event == IE_Repeat)
        if (auto* HUD = Cast<ARebirthTitleHUD>(GetHUD()))
            if (HUD->HandleNameKey(Params.Key, IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift)))
                return true;
    return Super::InputKey(Params);
}
void ARebirthTitleController::UpPressed()
{
    if (auto* HUD = Cast<ARebirthTitleHUD>(GetHUD())) HUD->Navigate(-1);
}
void ARebirthTitleController::DownPressed()
{
    if (auto* HUD = Cast<ARebirthTitleHUD>(GetHUD())) HUD->Navigate(1);
}
void ARebirthTitleController::LeftPressed()
{
    if (auto* HUD = Cast<ARebirthTitleHUD>(GetHUD())) HUD->Adjust(-1);
}
void ARebirthTitleController::RightPressed()
{
    if (auto* HUD = Cast<ARebirthTitleHUD>(GetHUD())) HUD->Adjust(1);
}
void ARebirthTitleController::BackPressed()
{
    if (auto* HUD = Cast<ARebirthTitleHUD>(GetHUD())) HUD->Back();
}

USoundBase* ARebirthTitleHUD::LoadTitleSound(const TCHAR* Name) const
{
    const FString Package = FString::Printf(TEXT("/Game/TitleScreen/Audio/%s"), Name);
    if (!FPackageName::DoesPackageExist(Package)) return nullptr;
    return LoadObject<USoundBase>(nullptr, *(Package + TEXT(".") + Name));
}

void ARebirthTitleHUD::SetMenuFrameLimit(bool bInMenu)
{
    if (!GEngine) return;
    const float Active = GEngine->GetMaxFPS();
    const float Target = bInMenu ? MenuFrameLimit.Apply(Active) : MenuFrameLimit.Release(Active);
    if (Target != Active) GEngine->SetMaxFPS(Target);
}

void ARebirthTitleHUD::BeginPlay()
{
    Super::BeginPlay();
    // The title level paints a full-screen HUD, including the letterbox bars.
    // Skip only its hidden 3D scene. Never leave this set on a travelling viewport.
    if (auto* Viewport = GetWorld()->GetGameViewport())
    {
        if (!Viewport->bDisableWorldRendering)
        {
            TitleViewport = Viewport;
            Viewport->bDisableWorldRendering = true;
        }
    }
    for (int32 I = 0; I < SlotCount; ++I) JournalJumps.Emplace(*FString::Printf(TEXT("JournalJump_%d"), I));
    for (int32 I = 0; I < 66; ++I) Choices.Emplace(*FString::Printf(TEXT("Choice_%d"), I));
    for (int32 I = 0; I < MaxHeroNameLength; ++I) NameSlots.Emplace(*FString::Printf(TEXT("NameSlot_%d"), I));
    SetMenuFrameLimit(true);
    ShrineTitleCard = LoadObject<UTexture2D>(nullptr, TEXT("/Game/TitleScreen/Art/DarkShrineTitleCard.DarkShrineTitleCard"));
    IntroArt = LoadObject<UTexture2D>(nullptr, TEXT("/Game/TitleScreen/Art/Intro_Logo_NoMarks.Intro_Logo_NoMarks"));
    MenuArt = LoadObject<UTexture2D>(nullptr, TEXT("/Game/TitleScreen/Art/Menu_Illustrated_Reference.Menu_Illustrated_Reference"));
    if (auto* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/TitleScreen/Art/M_IntroScreen.M_IntroScreen")))
        IntroMaterial = UMaterialInstanceDynamic::Create(Material, this);
    if (IntroMaterial && IntroArt) IntroMaterial->SetTextureParameterValue(TEXT("LogoTexture"), IntroArt);
    MenuMaterial = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/TitleScreen/Art/M_MenuBackdrop.M_MenuBackdrop"));
    JournalArt = LoadObject<UTexture2D>(nullptr, TEXT("/Game/TitleScreen/Art/JournalCover.JournalCover"));
    BookArt = LoadObject<UTexture2D>(nullptr, TEXT("/Game/TitleScreen/Art/OpeningBook_Remaster.OpeningBook_Remaster"));
    ToanPortrait = LoadObject<UTexture2D>(nullptr, TEXT("/Game/TitleScreen/Art/ToanPortrait_Remaster.ToanPortrait_Remaster"));
    NamingStone = LoadObject<UTexture2D>(nullptr, TEXT("/Game/TitleScreen/Art/NamingPanel_Remaster.NamingPanel_Remaster"));
    PromptFont = LoadObject<UFont>(nullptr, TEXT("/Game/TitleScreen/Fonts/Georgia_Font.Georgia_Font"));
    if (!PromptFont) PromptFont = GEngine->GetLargeFont();

    Preferences = URebirthPreferences::LoadFor(this);
    RefreshSlots();
    const TCHAR* SaveSlot = GetWorld()->URL.GetOption(TEXT("SaveShrine="), nullptr);
    const TCHAR* Created = GetWorld()->URL.GetOption(TEXT("JournalCreated="), nullptr);
    if (SaveSlot && Created && FCString::IsNumeric(SaveSlot) && FCString::IsNumeric(Created))
    {
        bTransitionStarted = bInputReady = true;
        FadeStartedAt = FPlatformTime::Seconds() - FadeOutSeconds - BlackHoldSeconds - FadeInSeconds;
        ActiveSlot = FCString::Atoi(SaveSlot);
        PendingCompletion = FCString::Atoi64(Created);
        if (RebirthJournal::IsManual(ActiveSlot) && Profiles[ActiveSlot] &&
            Profiles[ActiveSlot]->CreatedAt.GetTicks() == PendingCompletion &&
            Profiles[ActiveSlot]->OpeningStage == TEXT("OpeningReady"))
        {
            OpenScreen(ERebirthScreen::ConfirmProgress);
            if (GetWorld()->URL.HasOption(TEXT("SaveFailed")))
                Status = TEXT("Auto-save failed. Choose Save to update this journal manually.");
        }
        else Status = TEXT("Journal unavailable or changed. Progress was not saved.");
        return;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("DeleteFilePreview")))
    {
        bTransitionStarted = true;
        bInputReady = true;
        FadeStartedAt = FPlatformTime::Seconds() - FadeOutSeconds - BlackHoldSeconds - FadeInSeconds;
        OpenScreen(ERebirthScreen::ManageSlots);
        return;
    }
    IntroStartedAt = FPlatformTime::Seconds();
    if (auto* Chime = LoadTitleSound(TEXT("LogoChime")))
    {
        RevealSeconds = FMath::Max(Chime->GetDuration(), 0.1f);
        ChimeAudio = UGameplayStatics::CreateSound2D(this, Chime, Preferences->EffectsVolume);
        if (ChimeAudio) ChimeAudio->Play();
    }
}

void ARebirthTitleHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* Viewport = TitleViewport.Get()) Viewport->bDisableWorldRendering = false;
    TitleViewport.Reset();
    SetActorTickEnabled(false);
    // Loading a journal can travel straight from the menu to the shrine.
    SetMenuFrameLimit(false);
    if (ChimeAudio) ChimeAudio->Stop();
    if (ThemeAudio) ThemeAudio->Stop();
    if (BookAudio)
    {
        BookAudio->OnAudioFinished.RemoveDynamic(this, &ARebirthTitleHUD::BeginBookMusicLoop);
        BookAudio->Stop();
    }
    Super::EndPlay(Reason);
}

void ARebirthTitleHUD::RefreshSlots()
{
    Profiles.SetNum(SlotCount);
    OccupiedSlots.SetNum(SlotCount);
    SlotDates.SetNum(SlotCount);
    SlotProgress.SetNum(SlotCount);
    for (int32 Index = 0; Index < SlotCount; ++Index)
    {
        OccupiedSlots[Index] = UGameplayStatics::DoesSaveGameExist(SlotName(Index), 0);
        Profiles[Index] = OccupiedSlots[Index]
            ? Cast<URebirthProfile>(UGameplayStatics::LoadGameFromSlot(SlotName(Index), 0)) : nullptr;
        SlotDates[Index].Reset();
        SlotProgress[Index].Reset();
        if (const auto* P = Profiles[Index].Get())
        {
            const FDateTime Stamp = P->SavedAt.GetTicks() ? P->SavedAt : P->CreatedAt;
            SlotDates[Index] = Stamp.ToString(TEXT("%d %b %Y   %H:%M UTC"));
            SlotProgress[Index] = P->OpeningStage == TEXT("DarkShrineComplete") ? FString(TEXT("Complete")) :
                FString::Printf(TEXT("%d:%02d"), P->ShrineSeconds / 60, P->ShrineSeconds % 60);
        }
    }
}

void ARebirthTitleHUD::PlayCue(const TCHAR* Name)
{
    const TCHAR* Original = FCString::Strcmp(Name, TEXT("MenuMove")) == 0 ? TEXT("MenuMoveOriginal") :
        FCString::Strcmp(Name, TEXT("MenuConfirm")) == 0 ? TEXT("MenuConfirmOriginal") :
        FCString::Strcmp(Name, TEXT("MenuBack")) == 0 ? TEXT("MenuBackOriginal") : Name;
    auto& Clip = MenuSounds.FindOrAdd(FName(Original));
    if (!Clip) Clip = LoadTitleSound(Original);
    if (auto* Sound = Clip.Get())
        UGameplayStatics::PlaySound2D(this, Sound, Preferences->EffectsVolume);
}

int32 ARebirthTitleHUD::SelectionCount() const
{
    if (Screen == ERebirthScreen::Options) return OptionsTabs + (OptionsTab == 0 ? 8 : OptionsTab == 2 ? 1 : OptionsTab == CameraTab ? 6 : 4);
    if (Screen == ERebirthScreen::ConfirmDelete || Screen == ERebirthScreen::ConfirmProgress) return 2;
    if (Screen == ERebirthScreen::NewGameSlots || Screen == ERebirthScreen::LoadGameSlots) return SlotCount + 2;
    if (Screen == ERebirthScreen::ManageSlots) return SlotCount + 1;
    if (Screen == ERebirthScreen::NameHero) return 66;
    if (Screen == ERebirthScreen::ConfirmName) return 3;
    if (Screen == ERebirthScreen::OpeningBook) return 1;
    if (Screen == ERebirthScreen::JourneyCreated) return 1;
    return Screen == ERebirthScreen::Menu ? 5 : 4;
}

bool ARebirthTitleHUD::SelectionEnabled(int32 Index) const
{
    if (Index < 0 || Index >= SelectionCount()) return false;
    if (Screen == ERebirthScreen::Options && VideoConfirmDeadline > 0.0) return Index == GraphicsApply || Index == GraphicsBack;
    if (Screen == ERebirthScreen::Options && OptionsTab == 0 && Index == OptionsTabs)
        if (const auto* Settings = GEngine->GetGameUserSettings())
            return Settings->GetFullscreenMode() != EWindowMode::WindowedFullscreen;
    if (Screen == ERebirthScreen::ManageSlots && Index < SlotCount) return OccupiedSlots[Index];
    if (Screen == ERebirthScreen::NameHero) return NameControlBox(Index, bNameSymbols).W > 0;
    if (Screen == ERebirthScreen::ConfirmName && Index == 0) return ValidHeroName();
    if (Screen == ERebirthScreen::Menu && Index == 1)
        return Profiles.ContainsByPredicate([](const auto& Profile) { return Profile != nullptr; });
    if ((Screen == ERebirthScreen::NewGameSlots || Screen == ERebirthScreen::LoadGameSlots) && Index < SlotCount)
        return Screen == ERebirthScreen::NewGameSlots ? RebirthJournal::IsManual(Index) && !OccupiedSlots[Index] : Profiles[Index] != nullptr;
    return true;
}

void ARebirthTitleHUD::ContinueToMenu()
{
    if (bInputReady)
    {
        ActivateSelection();
        return;
    }
    if (bTransitionStarted || FPlatformTime::Seconds() - IntroStartedAt < PromptDelaySeconds) return;
    PlayCue(TEXT("MenuConfirm"));
    if (ChimeAudio) ChimeAudio->FadeOut(0.2f, 0.0f);
    bTransitionStarted = true;
    FadeStartedAt = FPlatformTime::Seconds();
}

void ARebirthTitleHUD::Navigate(int32 Direction)
{
    if (!bInputReady) return;
    if (Screen == ERebirthScreen::OpeningBook) { ChangeBookPage(Direction); return; }
    if (Screen == ERebirthScreen::NameHero)
    {
        if (!bNameProfile) Selected = NameNeighbor(Selected, 0, Direction, bNameSymbols);
        PlayCue(TEXT("MenuMove"));
        return;
    }
    if (BrowsingJournals())
    {
        // Allow inspection of occupied and empty books. ActivateSelection still checks write permissions.
        const int32 Count = SelectionCount();
        Selected = (Selected + Direction + Count) % Count;
        PlayCue(TEXT("MenuMove"));
        return;
    }
    const bool InOptions = Screen == ERebirthScreen::Options;
    const bool InList = InOptions && Selected >= OptionsTabs;
    const int32 First = InList ? OptionsTabs : 0;
    const bool GraphicsRows = InList && OptionsTab == 0;
    if (GraphicsRows && VideoConfirmDeadline > 0.0) return;
    // The two graphics buttons occupy one row in the vertical list.
    if (GraphicsRows && Selected == GraphicsBack) Selected = GraphicsApply;
    const bool CameraRows = InList && OptionsTab == CameraTab;
    if (CameraRows && Selected == CameraBack) Selected = CameraReset;
    const int32 Count = InOptions && !InList ? OptionsTabs : SelectionCount() - First - ((GraphicsRows || CameraRows) ? 1 : 0);
    for (int32 Attempts = 0; Attempts < Count; ++Attempts)
    {
        Selected = First + (Selected - First + Direction + Count) % Count;
        if (SelectionEnabled(Selected)) break;
    }
    if (InOptions && !InList) OptionsTab = Selected;
    PlayCue(TEXT("MenuMove"));
}

void ARebirthTitleHUD::Adjust(int32 Direction)
{
    if (!bInputReady) return;
    if (Screen == ERebirthScreen::OpeningBook) { ChangeBookPage(Direction); return; }
    if (Screen == ERebirthScreen::NameHero)
    {
        if (!bNameProfile) Selected = NameNeighbor(Selected, Direction, 0, bNameSymbols);
        PlayCue(TEXT("MenuMove"));
        return;
    }
    if (Screen != ERebirthScreen::Options) { Navigate(Direction); return; }
    if (OptionsTab == 0 && (Selected == GraphicsApply || Selected == GraphicsBack))
    {
        const int32 Target = Direction < 0 ? GraphicsApply : GraphicsBack;
        if (Selected != Target && SelectionEnabled(Target))
        {
            Selected = Target;
            PlayCue(TEXT("MenuMove"));
        }
        return;
    }
    if (VideoConfirmDeadline > 0.0 || !SelectionEnabled(Selected)) return;
    if (OptionsTab == CameraTab && Selected >= OptionsTabs)
    {
        if (Selected >= CameraReset)
            Selected = Direction < 0 ? CameraReset : CameraBack;
        else
        {
            const int32 Row = Selected - OptionsTabs;
            int32& Value = Row == 0 ? Preferences->ExploreDistance : Row == 1 ? Preferences->ExploreFOV :
                Row == 2 ? Preferences->LockDistance : Preferences->LockFOV;
            Value = RebirthCamera::Adjust(Row, Value, Direction);
        }
        PlayCue(TEXT("MenuMove"));
        return;
    }
    if (Selected < OptionsTabs)
    {
        OptionsTab = (Selected + Direction + OptionsTabs) % OptionsTabs;
        Selected = OptionsTab;
    }
    else if (OptionsTab == 0 && Selected < GraphicsApply)
    {
        auto* Settings = GEngine->GetGameUserSettings();
        if (!Settings) return;
        switch (Selected - OptionsTabs)
        {
        case 0: Settings->SetScreenResolution(CycleOption(DisplaySizes, Settings->GetScreenResolution(), Direction)); break;
        case 1: Settings->SetFullscreenMode(CycleOption(WindowModes, Settings->GetFullscreenMode(), Direction)); break;
        case 2: Settings->SetVSyncEnabled(!Settings->IsVSyncEnabled()); break;
        case 3: Settings->SetFrameRateLimit(CycleOption(FrameCaps, FMath::RoundToInt(Settings->GetFrameRateLimit()), Direction)); break;
        case 4: Settings->SetOverallScalabilityLevel(CycleOption(GraphicsQualityLevels, Settings->GetOverallScalabilityLevel(), Direction)); break;
        case 5:
        {
            float Normalized, Current, Minimum, Maximum;
            Settings->GetResolutionScaleInformationEx(Normalized, Current, Minimum, Maximum);
            const float Next = RebirthRenderScale::Adjust(Current, Direction, Minimum, Maximum);
            if (RebirthRenderScale::IsAuto(Next))
            {
                // SetResolutionScaleValueEx(0) would also zero the desired pixel dimensions.
                Settings->ScalabilityQuality.ResolutionQuality = RebirthRenderScale::Auto;
            }
            else Settings->SetResolutionScaleValueEx(Next);
            break;
        }
        }
    }
    else if (OptionsTab == 1 && Selected <= OptionsTabs + 1)
    {
        float& Volume = Selected == OptionsTabs ? Preferences->MusicVolume : Preferences->EffectsVolume;
        Volume = FMath::Clamp(Volume + Direction * 0.1f, 0.0f, 1.0f);
        if (ThemeAudio) ThemeAudio->SetVolumeMultiplier(Preferences->MusicVolume);
        if (BookAudio) BookAudio->SetVolumeMultiplier(Preferences->MusicVolume);
    }
    else return;
    PlayCue(TEXT("MenuMove"));
}

bool ARebirthTitleHUD::SavePreferences()
{
    if (!UGameplayStatics::SaveGameToSlot(Preferences, TEXT("Rebirth_Preferences"), 0))
    {
        Status = TEXT("Could not save preferences. Please try again.");
        return false;
    }
    Status.Empty();
    return true;
}

void ARebirthTitleHUD::OpenScreen(ERebirthScreen Next)
{
    const auto UsesBookMusic = [](ERebirthScreen Value) {
        return Value == ERebirthScreen::OpeningBook || Value == ERebirthScreen::NameHero ||
            Value == ERebirthScreen::ConfirmName;
    };
    const bool StartBookMusic = UsesBookMusic(Next) && !UsesBookMusic(Screen);
    const bool StopBookMusic = !UsesBookMusic(Next) && UsesBookMusic(Screen);
    const bool WasStory = Screen == ERebirthScreen::OpeningBook || Screen == ERebirthScreen::NameHero ||
        Screen == ERebirthScreen::ConfirmName || Screen == ERebirthScreen::JourneyCreated;
    const bool IsStory = Next == ERebirthScreen::OpeningBook || Next == ERebirthScreen::NameHero ||
        Next == ERebirthScreen::ConfirmName || Next == ERebirthScreen::JourneyCreated;
    if (WasStory != IsStory) SetMenuFrameLimit(!IsStory);
    if (ThemeAudio && WasStory != IsStory)
    {
        if (IsStory) ThemeAudio->FadeOut(0.4f, 0.0f);
        else ThemeAudio->FadeIn(0.4f, Preferences->MusicVolume);
    }
    DraggedSlider = INDEX_NONE;
    Screen = Next;
    if (Next == ERebirthScreen::Options) OptionsTab = 0;
    if (StopBookMusic && BookAudio) BookAudio->FadeOut(0.4f, 0.0f);
    if (StartBookMusic)
    {
        if (BookAudio)
        {
            BookAudio->OnAudioFinished.RemoveDynamic(this, &ARebirthTitleHUD::BeginBookMusicLoop);
            BookAudio->Stop();
            BookAudio->DestroyComponent();
            BookAudio = nullptr;
        }
        if (auto* Intro = LoadTitleSound(TEXT("BookMusicIntro")))
        {
            BookAudio = UGameplayStatics::CreateSound2D(this, Intro, Preferences->MusicVolume);
            if (BookAudio)
            {
                BookAudio->bAutoDestroy = false;
                BookAudio->OnAudioFinished.AddDynamic(this, &ARebirthTitleHUD::BeginBookMusicLoop);
                BookAudio->FadeIn(0.35f, Preferences->MusicVolume);
            }
        }
    }
    if (Next == ERebirthScreen::OpeningBook) bBookChanging = false;
    JournalScreenStartedAt = FPlatformTime::Seconds();
    Selected = 0;
    Status.Empty();
    if (Screen == ERebirthScreen::NewGameSlots || Screen == ERebirthScreen::LoadGameSlots || Screen == ERebirthScreen::ManageSlots)
    {
        RefreshSlots();
        while (Selected < SlotCount && !SelectionEnabled(Selected)) ++Selected;
        JournalIndex = Selected < SlotCount ? Selected : 0;
        JournalPosition = float(JournalIndex);
        if (Selected == BackIndex && Next == ERebirthScreen::NewGameSlots)
            Status = TEXT("All ten journals are full. Delete a file to start a new journey.");
    }
}

void ARebirthTitleHUD::BeginBookMusicLoop()
{
    if (!BookAudio || (Screen != ERebirthScreen::OpeningBook && Screen != ERebirthScreen::NameHero &&
        Screen != ERebirthScreen::ConfirmName)) return;
    BookAudio->OnAudioFinished.RemoveDynamic(this, &ARebirthTitleHUD::BeginBookMusicLoop);
    if (auto* Loop = LoadTitleSound(TEXT("BookMusicLoop")))
    {
        BookAudio->SetSound(Loop);
        BookAudio->SetVolumeMultiplier(Preferences->MusicVolume);
        BookAudio->Play();
    }
}

void ARebirthTitleHUD::RevertGraphicsPreview()
{
    VideoConfirmDeadline = 0.0;
    if (auto* Settings = GEngine->GetGameUserSettings())
    {
        Settings->RevertVideoMode();
        Settings->ApplyResolutionSettings(false);
        Settings->LoadSettings(true);
    }
    Status = TEXT("Previous graphics settings restored.");
}

void ARebirthTitleHUD::Back()
{
    if (VideoConfirmDeadline > 0.0) { RevertGraphicsPreview(); return; }
    if (!bInputReady || Screen == ERebirthScreen::Menu) return;
    if (Screen == ERebirthScreen::ConfirmDelete)
    {
        PendingDeleteBytes.Empty();
        OpenScreen(ERebirthScreen::ManageSlots);
        PlayCue(TEXT("MenuBack"));
        return;
    }
    if (Screen == ERebirthScreen::ManageSlots)
    {
        OpenScreen(JournalReturnScreen);
        PlayCue(TEXT("MenuBack"));
        return;
    }
    if (Screen == ERebirthScreen::OpeningBook)
    {
        if (bBookChanging) return;
        if (BookPage > 0) ChangeBookPage(-1);
        else OpenScreen(ERebirthScreen::NewGameSlots);
        PlayCue(TEXT("MenuBack"));
        return;
    }
    if (Screen == ERebirthScreen::NameHero)
    {
        if (bNameProfile) { bNameProfile = false; PlayCue(TEXT("MenuBack")); return; }
        OpenScreen(ERebirthScreen::OpeningBook);
        PlayCue(TEXT("MenuBack"));
        return;
    }
    if (Screen == ERebirthScreen::ConfirmName)
    {
        OpenScreen(ERebirthScreen::NameHero);
        Selected = 58;
        PlayCue(TEXT("MenuBack"));
        return;
    }
    if (Screen == ERebirthScreen::Options)
    {
        if (auto* Settings = GEngine->GetGameUserSettings()) Settings->LoadSettings(true);
        if (!SavePreferences()) return;
        if (Selected >= OptionsTabs)
        {
            Selected = OptionsTab;
            PlayCue(TEXT("MenuBack"));
            return;
        }
    }
    if (Screen == ERebirthScreen::ConfirmProgress) Status = TEXT("Progress unchanged. Load your journal to replay the shrine.");
    const FString SaveError = Status;
    OpenScreen(ERebirthScreen::Menu);
    Status = SaveError;
    PlayCue(TEXT("MenuBack"));
}

void ARebirthTitleHUD::ActivateSelection()
{
    if (!SelectionEnabled(Selected)) return;
    if (Screen == ERebirthScreen::ConfirmProgress)
    {
        if (Selected == 1) { Back(); return; }
        if (RebirthJournal::Finish(SlotName(ActiveSlot), PendingCompletion) != RebirthJournal::EResult::Saved)
        {
            Status = TEXT("Could not save. Check the journal and try again.");
            return;
        }
        RefreshSlots();
        PlayCue(TEXT("MenuConfirm"));
        OpenScreen(ERebirthScreen::Menu);
        Status = TEXT("Dark Shrine progress saved.");
        return;
    }
    const bool BackAction = Screen == ERebirthScreen::JourneyCreated ||
        ((Screen == ERebirthScreen::NewGameSlots || Screen == ERebirthScreen::LoadGameSlots || Screen == ERebirthScreen::ManageSlots) && Selected == BackIndex) ||
        (Screen == ERebirthScreen::Options && Selected == SelectionCount() - 1) ||
        (Screen == ERebirthScreen::NameHero && Selected == 59) ||
        (Screen == ERebirthScreen::ConfirmName && Selected == 1) ||
        (Screen == ERebirthScreen::ConfirmDelete && Selected == 0);
    if (!BackAction) PlayCue(TEXT("MenuConfirm"));
    if (Screen == ERebirthScreen::ConfirmDelete)
    {
        if (Selected == 0) Back(); else RemoveConfirmedJournal();
        return;
    }
    if ((Screen == ERebirthScreen::NewGameSlots || Screen == ERebirthScreen::LoadGameSlots) && Selected == DeleteIndex)
    {
        JournalReturnScreen = Screen;
        OpenScreen(ERebirthScreen::ManageSlots);
        return;
    }
    if (Screen == ERebirthScreen::ManageSlots)
    {
        if (Selected == BackIndex) Back(); else RequestJournalRemoval(Selected);
        return;
    }
    if (Screen == ERebirthScreen::OpeningBook)
    {
        ChangeBookPage(1);
        return;
    }
    if (Screen == ERebirthScreen::NameHero)
    {
        if (bNameProfile) bNameProfile = false;
        else ApplyNameKey(Selected);
        return;
    }
    if (Screen == ERebirthScreen::ConfirmName)
    {
        if (Selected == 0) ConfirmHeroName();
        else if (Selected == 1) Back();
        else OpenScreen(ERebirthScreen::NewGameSlots);
        return;
    }
    if (Screen == ERebirthScreen::Menu)
    {
        switch (Selected)
        {
        case 0: OpenScreen(ERebirthScreen::NewGameSlots); break;
        case 1: OpenScreen(ERebirthScreen::LoadGameSlots); break;
        case 2: OpenScreen(ERebirthScreen::Options); break;
        case 3: UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/World/Overworld/L_Mainland")), true, TEXT("game=/Script/DarkCloudRebirth.NorunePreviewMode")); break;
        case 4: UKismetSystemLibrary::QuitGame(this, PlayerOwner, EQuitPreference::Quit, false); break;
        }
        return;
    }
    if (Screen == ERebirthScreen::Options)
    {
        if (Selected < OptionsTabs)
        {
            OptionsTab = Selected;
            for (int32 Row = OptionsTabs; Row < SelectionCount(); ++Row)
            {
                if (SelectionEnabled(Row)) { Selected = Row; break; }
            }
        }
        else if (Selected == SelectionCount() - 1) Back();
        else if (OptionsTab == 0 && Selected == GraphicsApply)
        {
            if (auto* Settings = GEngine->GetGameUserSettings())
            {
                if (VideoConfirmDeadline <= 0.0 &&
                    (Settings->GetScreenResolution() != Settings->GetLastConfirmedScreenResolution() ||
                     Settings->GetFullscreenMode() != Settings->GetLastConfirmedFullscreenMode()))
                {
                    Settings->ApplyResolutionSettings(false);
                    VideoConfirmDeadline = FPlatformTime::Seconds() + 15.0;
                }
                else
                {
                    VideoConfirmDeadline = 0.0;
                    Settings->ConfirmVideoMode();
                    Settings->ApplySettings(false);
                    if (RebirthRenderScale::IsAuto(Settings->ScalabilityQuality.ResolutionQuality))
                        RestoreAutoScreenPercentage();
                    SetMenuFrameLimit(true);
                    Status = TEXT("Graphics settings saved.");
                }
            }
        }
        else if (OptionsTab == CameraTab && Selected == CameraReset)
            Preferences->ResetCamera();
        else if (OptionsTab == 1 && Selected == OptionsTabs + 2)
        {
            Preferences->MusicVolume = Preferences->EffectsVolume = 0.7f;
            if (ThemeAudio) ThemeAudio->SetVolumeMultiplier(0.7f);
            if (BookAudio) BookAudio->SetVolumeMultiplier(0.7f);
        }
        else Adjust(1);
        return;
    }
    if (Screen == ERebirthScreen::JourneyCreated || Selected == BackIndex)
    {
        Back();
        return;
    }
    ActiveSlot = Selected;
    if (Screen == ERebirthScreen::NewGameSlots)
    {
        // Recheck immediately before writing so an existing profile is never overwritten.
        if (UGameplayStatics::DoesSaveGameExist(SlotName(ActiveSlot), 0))
        {
            RefreshSlots();
            Status = TEXT("This journal already contains a journey. Choose an empty one.");
            return;
        }
        // Keep the journal empty until the player confirms the hero's name.
        BookPage = 0;
        PendingHeroName = TEXT("Toan");
        NameCursor = 4;
        bNameSymbols = bNameProfile = false;
        bNameInsert = true;
        bReplaceNameOnInput = true;
        OpenScreen(ERebirthScreen::OpeningBook);
        return;
    }
    RefreshSlots();
    if (!Profiles.IsValidIndex(ActiveSlot) || !Profiles[ActiveSlot])
    {
        OpenScreen(ERebirthScreen::LoadGameSlots);
        Status = TEXT("This file is no longer available.");
        return;
    }
    if (Profiles[ActiveSlot]->OpeningStage == TEXT("OpeningReady"))
    {
        BeginShrineTransition();
        return;
    }
    OpenScreen(ERebirthScreen::JourneyCreated);
}

void ARebirthTitleHUD::ChangeBookPage(int32 Direction)
{
    if (bBookChanging) return;
    PendingBookPage = FMath::Clamp(BookPage + Direction, 0, BookPageCount);
    if (PendingBookPage == BookPage) return;
    bBookChanging = true;
    JournalScreenStartedAt = FPlatformTime::Seconds();
    Selected = 0;
    PlayCue(TEXT("MenuMove"));
}

bool ARebirthTitleHUD::ValidHeroName() const
{
    return IsHeroNameValid(PendingHeroName);
}

void ARebirthTitleHUD::InsertNameCharacter(TCHAR Character)
{
    Status.Empty();
    if (bReplaceNameOnInput)
    {
        PendingHeroName.Empty(); NameCursor = 0; bReplaceNameOnInput = false;
    }
    if (!EditHeroName(PendingHeroName, NameCursor, Character, bNameInsert))
        Status = TEXT("Names can contain up to 12 characters.");
}

void ARebirthTitleHUD::DeleteNameCharacter(bool Backwards)
{
    bReplaceNameOnInput = false;
    NameCursor = FMath::Clamp(NameCursor, 0, PendingHeroName.Len());
    const int32 At = Backwards || NameCursor == PendingHeroName.Len() ? NameCursor - 1 : NameCursor;
    if (At >= 0 && At < PendingHeroName.Len())
    {
        PendingHeroName.RemoveAt(At, 1);
        if (At < NameCursor) --NameCursor;
    }
    Status.Empty();
}

void ARebirthTitleHUD::ApplyNameKey(int32 Index)
{
    Status.Empty();
    if (Index == 58)
    {
        if (ValidHeroName()) OpenScreen(ERebirthScreen::ConfirmName);
        else Status = TEXT("Please enter a name containing at least one letter.");
        return;
    }
    if (Index == 59) { Back(); return; }
    if (Index == 55) { DeleteNameCharacter(false); return; }
    if (Index == 56) { PendingHeroName.Empty(); NameCursor = 0; bReplaceNameOnInput = false; return; }
    if (Index == 57) { PendingHeroName = TEXT("Toan"); NameCursor = 4; bReplaceNameOnInput = true; return; }
    if (Index == 60 || Index == 61) { bNameSymbols = Index == 61; return; }
    if (Index == 62 || Index == 63)
    {
        bReplaceNameOnInput = false;
        NameCursor = FMath::Clamp(NameCursor + (Index == 62 ? -1 : 1), 0, PendingHeroName.Len());
        return;
    }
    if (Index == 64) { bNameInsert = !bNameInsert; return; }
    if (Index == 65) { bNameProfile = true; return; }
    if (Index == 52) { InsertNameCharacter(' '); return; }
    if (Index >= 0 && Index < (bNameSymbols ? 40 : 52))
        InsertNameCharacter(bNameSymbols ? NameSymbols[Index] : NameAlphabet[Index]);
}

bool ARebirthTitleHUD::HandleNameKey(FKey Key, bool Shift)
{
    if (!bInputReady || Screen != ERebirthScreen::NameHero || bNameProfile) return false;
    const FString KeyName = Key.GetFName().ToString();
    if (KeyName.Len() == 1 && KeyName[0] >= 'A' && KeyName[0] <= 'Z')
    {
        const bool Capital = Shift || bReplaceNameOnInput || PendingHeroName.IsEmpty();
        InsertNameCharacter(NameAlphabet[KeyName[0] - 'A' + (Capital ? 0 : 26)]);
        PlayCue(TEXT("MenuMove"));
        return true;
    }
    const FKey Digits[] = {EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four,
        EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
    const TCHAR* ShiftDigits = TEXT(")!@#$%^&*(");
    for (int32 Index = 0; Index < 10; ++Index)
        if (Key == Digits[Index]) { InsertNameCharacter(Shift ? ShiftDigits[Index] : '0' + Index); return true; }
    if (Key == EKeys::BackSpace) { DeleteNameCharacter(true); return true; }
    if (Key == EKeys::Delete) { DeleteNameCharacter(false); return true; }
    if (Key == EKeys::Insert) { ApplyNameKey(64); return true; }
    if (Key == EKeys::SpaceBar) { InsertNameCharacter(' '); return true; }
    if (Key == EKeys::Hyphen) { InsertNameCharacter('-'); return true; }
    if (Key == EKeys::Apostrophe) { InsertNameCharacter(Shift ? '"' : '\''); return true; }
    const FKey Punctuation[] = {EKeys::Comma, EKeys::Period, EKeys::Slash, EKeys::Semicolon, EKeys::Equals, EKeys::LeftBracket, EKeys::RightBracket};
    const TCHAR* Plain = TEXT(",./;=[]");
    const TCHAR* Shifted = TEXT("<>?:+{}");
    for (int32 Index = 0; Index < 7; ++Index)
        if (Key == Punctuation[Index]) { InsertNameCharacter(Shift ? Shifted[Index] : Plain[Index]); return true; }
    return false;
}

void ARebirthTitleHUD::RequestJournalRemoval(int32 Slot)
{
    if (!OccupiedSlots.IsValidIndex(Slot) || !OccupiedSlots[Slot]) return;
    PendingDeleteBytes.Empty();
    if (!UGameplayStatics::LoadDataFromSlot(PendingDeleteBytes, SlotName(Slot), 0))
    {
        Status = TEXT("Could not read this journal. Nothing was removed.");
        return;
    }
    PendingDeleteSlot = Slot;
    OpenScreen(ERebirthScreen::ConfirmDelete); // Cancel is selected by default.
}

void ARebirthTitleHUD::RemoveConfirmedJournal()
{
    if (!OccupiedSlots.IsValidIndex(PendingDeleteSlot) || PendingDeleteBytes.IsEmpty()) return;
    FString Error;
    const bool Removed = DeleteJournal(SlotName(PendingDeleteSlot), PendingDeleteBytes, Error);
    PendingDeleteBytes.Empty();
    PendingDeleteSlot = -1;
    OpenScreen(ERebirthScreen::ManageSlots);
    Status = Removed ? TEXT("File deleted. The slot is empty.") : Error;
}

void ARebirthTitleHUD::ConfirmHeroName()
{
    if (!ValidHeroName() || !RebirthJournal::IsManual(ActiveSlot)) return;
    // Recheck at the only write point, including after a long time on the book screen.
    if (UGameplayStatics::DoesSaveGameExist(SlotName(ActiveSlot), 0))
    {
        OpenScreen(ERebirthScreen::NewGameSlots);
        Status = TEXT("That journal is now in use. Your existing save was preserved.");
        return;
    }
    auto* Profile = NewObject<URebirthProfile>(this);
    Profile->CharacterName = PendingHeroName.TrimStartAndEnd();
    Profile->CreatedAt = Profile->SavedAt = FDateTime::UtcNow();
    Profile->SourceJournal = ActiveSlot;
    if (!UGameplayStatics::SaveGameToSlot(Profile, SlotName(ActiveSlot), 0))
    {
        Status = TEXT("Could not save your journal. Please try again.");
        return;
    }
    RefreshSlots();
    BeginShrineTransition();
}

void ARebirthTitleHUD::BeginShrineTransition()
{
    ShrineTransitionStartedAt = FPlatformTime::Seconds();
    bInputReady = false;
    if (BookAudio) BookAudio->FadeOut(0.8f, 0.0f);
}

void ARebirthTitleHUD::NotifyHitBoxClick(FName BoxName)
{
    Super::NotifyHitBoxClick(BoxName);
    if (!bInputReady) return;
    const FString Name = BoxName.ToString();
    if (Screen == ERebirthScreen::Options && OptionsTab == CameraTab &&
        (Name == TEXT("ExploreSlider") || Name == TEXT("LockSlider")))
    {
        DraggedSlider = Name == TEXT("ExploreSlider") ? 1 : 3;
        Selected = OptionsTabs + DraggedSlider;
        ReadCameraSlider();
        return;
    }
    if (Name == TEXT("ProfileClose")) { bNameProfile = false; return; }
    if (Name.StartsWith(TEXT("NameSlot_")) && Screen == ERebirthScreen::NameHero)
    {
        NameCursor = FMath::Clamp(FCString::Atoi(*Name.Mid(9)), 0, PendingHeroName.Len());
        bReplaceNameOnInput = false;
        return;
    }
    if (BrowsingJournals())
    {
        const int32 Jump = JournalJumps.IndexOfByKey(BoxName);
        const int32 Book = Choices.IndexOfByKey(BoxName);
        if (Jump != INDEX_NONE || (Book >= 0 && Book < SlotCount && Book != Selected))
        {
            Selected = Jump != INDEX_NONE ? Jump : Book;
            PlayCue(TEXT("MenuMove"));
            return;
        }
    }
    if (Name == TEXT("BookNext")) { ChangeBookPage(1); return; }
    if (Name.StartsWith(TEXT("Choice_")))
    {
        Selected = FCString::Atoi(*Name.Mid(7));
        ActivateSelection();
    }
    else if (Name == TEXT("Decrease")) Adjust(-1);
    else if (Name == TEXT("Increase")) Adjust(1);
}

void ARebirthTitleHUD::NotifyHitBoxBeginCursorOver(FName BoxName)
{
    Super::NotifyHitBoxBeginCursorOver(BoxName);
    const FString Name = BoxName.ToString();
    // Scrolling moves the books under a stationary mouse. Only a click should move focus.
    if (BrowsingJournals() || !bInputReady || DraggedSlider != INDEX_NONE || !Name.StartsWith(TEXT("Choice_"))) return;
    const int32 Hovered = FCString::Atoi(*Name.Mid(7));
    if (Hovered != Selected && SelectionEnabled(Hovered))
    {
        Selected = Hovered;
        PlayCue(TEXT("MenuMove"));
    }
}

void ARebirthTitleHUD::Text(const FString& Value, float X, float Y, float Size, FLinearColor Color, bool Center)
{
    const FSlateFontInfo Font(PromptFont, Size * UIScale);
    FCanvasTextItem Item(UIOrigin + FVector2D(X, Y) * UIScale, FText::FromString(Value), PromptFont, Color);
    Item.SlateFontInfo = Font;
    Item.bCentreX = Center;
    Item.bCentreY = true;
    Item.EnableShadow(FLinearColor(0, 0, 0, 0.85f), FVector2D(2, 2));
    Canvas->DrawItem(Item);
}

void ARebirthTitleHUD::Panel(float X, float Y, float Width, float Height, FLinearColor Color)
{
    DrawRect(Color, UIOrigin.X + X * UIScale, UIOrigin.Y + Y * UIScale, Width * UIScale, Height * UIScale);
}

void ARebirthTitleHUD::Border(float X, float Y, float Width, float Height, FLinearColor Color)
{
    Panel(X, Y, Width, 1, Color);
    Panel(X, Y + Height - 1, Width, 1, Color);
    Panel(X, Y, 1, Height, Color);
    Panel(X + Width - 1, Y, 1, Height, Color);
}

void ARebirthTitleHUD::Button(const FString& Label, int32 Index, float X, float Y, float Width, float Height, bool Enabled)
{
    const bool Focused = Selected == Index && Enabled;
    Panel(X, Y, Width, Height, Focused ? FLinearColor(0.19f, 0.09f, 0.035f, 0.96f) : FLinearColor(0.035f, 0.025f, 0.055f, 0.97f));
    Border(X, Y, Width, Height, Focused ? Gold : FLinearColor(0.25f, 0.18f, 0.3f));
    Text(Label, X + Width * 0.5f, Y + Height * 0.5f, 25, Enabled ? (Focused ? Gold : Cream) : Muted);
    if (Enabled && bInputReady)
        AddHitBox(UIOrigin + FVector2D(X, Y) * UIScale, FVector2D(Width, Height) * UIScale,
            Choices[Index], true);
}

bool ARebirthTitleHUD::HasOpaqueBackground() const
{
    switch (Screen)
    {
    case ERebirthScreen::Options:
    case ERebirthScreen::NewGameSlots:
    case ERebirthScreen::LoadGameSlots:
    case ERebirthScreen::ManageSlots:
        return true;
    case ERebirthScreen::OpeningBook:
    case ERebirthScreen::NameHero:
    case ERebirthScreen::ConfirmName:
        return BookArt && !BookArt->HasAlphaChannel();
    default:
        return false;
    }
}

void ARebirthTitleHUD::ReadCameraSlider()
{
    float X, Y;
    if (!PlayerOwner || !PlayerOwner->GetMousePosition(X, Y) || UIScale <= 0.f) return;
    const float Fraction = ((X - UIOrigin.X) / UIScale - SliderLeft) / (SliderRight - SliderLeft);
    int32& Value = DraggedSlider == 1 ? Preferences->ExploreFOV : Preferences->LockFOV;
    Value = RebirthCamera::FromFraction(Fraction);
}

void ARebirthTitleHUD::DrawCameraSettings()
{
    const FLinearColor Ink(.125f,.064f,.036f), Bronze(.31f,.15f,.075f);
    const TCHAR* Distances[] = {TEXT("Close"), TEXT("Standard"), TEXT("Far")};
    if (DraggedSlider != INDEX_NONE)
    {
        if (PlayerOwner && PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton)) ReadCameraSlider();
        else DraggedSlider = INDEX_NONE;
    }
    for (int32 Group = 0; Group < 2; ++Group)
    {
        const float Top = 323.f + Group * 160.f;
        Text(Group ? TEXT("Enemy lock-on") : TEXT("Exploration"), 623, Top+20, 24, Ink, false);
        Caption(Group ? TEXT("Right shoulder") : TEXT("Centred third person"), 1240, Top+20, 18, Ink);
        for (int32 Line = 0; Line < 2; ++Line)
        {
            const int32 Index = OptionsTabs + 2*Group + Line;
            const bool Focus = Selected == Index;
            const float Y = Top + 42.f + Line * 53.f;
            const auto Color = Focus ? Cream : Ink;
            const auto Detail = Focus ? Gold : Bronze;
            Panel(614,Y,803,47,Focus ? Bronze : FLinearColor(.20f,.10f,.045f,.09f));
            if (Focus) Border(614,Y,803,47,Gold);
            Text(Line ? TEXT("Field of view") : TEXT("Camera distance"), 633, Y+23, 22, Color, false);
            Text(TEXT("<"), 921, Y+23, 21, Detail);
            Text(TEXT(">"), 1387, Y+23, 21, Detail);
            if (Line)
            {
                const int32 Value = Group ? Preferences->LockFOV : Preferences->ExploreFOV;
                const float X = SliderLeft + (SliderRight-SliderLeft)*RebirthCamera::Fraction(Value);
                Panel(SliderLeft,Y+22,SliderRight-SliderLeft,4,Ink.CopyWithNewOpacity(.37f));
                if (X > SliderLeft) Panel(SliderLeft,Y+22,X-SliderLeft,4,Detail);
                for (int32 Mark=0; Mark<=4; ++Mark)
                    Panel(SliderLeft+(SliderRight-SliderLeft)*Mark*.25f-1,Y+19,2,10,Detail);
                Panel(X-5,Y+11,10,26,Detail);
                Border(X-5,Y+11,10,26,Ink);
                Text(FString::Printf(TEXT("%d\u00B0"),Value), 1340, Y+23, 21, Color);
            }
            else
            {
                const int32 Distance = Group ? Preferences->LockDistance : Preferences->ExploreDistance;
                Text(Distances[Distance], 1153, Y+23, 22, Color);
            }
            if (!bInputReady) continue;
            auto Hit = [&](float Left, float Width, FName Name, int32 Priority)
            {
                AddHitBox(UIOrigin+FVector2D(Left,Y)*UIScale, FVector2D(Width,47)*UIScale, Name,true,Priority);
            };
            if (Line) Hit(SliderLeft-10,SliderRight-SliderLeft+20,Group ? TEXT("LockSlider") : TEXT("ExploreSlider"),3);
            if (Focus)
            {
                Hit(892,56,TEXT("Decrease"),2);
                Hit(1359,56,TEXT("Increase"),2);
            }
            Hit(614,803,Choices[Index],0);
        }
    }
    Button(TEXT("Restore camera defaults"), CameraReset, 615, 660, 385, 46);
    Button(TEXT("Save & back"), CameraBack, 1030, 660, 385, 46);
    Caption(TEXT("60\u00B0 narrows the view. 100\u00B0 shows more of your surroundings."),1015,730,18,Ink);
}

void ARebirthTitleHUD::DrawInterface()
{
    if (Screen == ERebirthScreen::Menu)
    {
        const TCHAR* Labels[] = {TEXT("New Game"), TEXT("Load Game"), TEXT("Options"), TEXT("Norune Preview"), TEXT("Exit")};
        auto Line = [this](float X1, float Y1, float X2, float Y2, FLinearColor Color, float Thickness)
        {
            DrawLine(UIOrigin.X + X1 * UIScale, UIOrigin.Y + Y1 * UIScale,
                UIOrigin.X + X2 * UIScale, UIOrigin.Y + Y2 * UIScale, Color, Thickness * UIScale);
        };
        auto Rule = [&](float Y, bool Highlighted)
        {
            for (int32 Segment = 0; Segment < 40; ++Segment)
            {
                const float Intensity = FMath::Sin((Segment + 0.5f) * PI / 40.0f);
                const float X = 520 + Segment * 14;
                if (Highlighted)
                    Line(X, Y, X + 14, Y, FLinearColor(1, 0.22f, 0.015f, Intensity * 0.25f), 8);
                Line(X, Y, X + 14, Y, FLinearColor(1, 0.5f, 0.08f, Intensity * (Highlighted ? 1.0f : 0.5f)),
                    Highlighted ? 2 : 1);
            }
        };
        for (int32 Index = 0; Index < 5; ++Index)
        {
            const float Y = 609 + Index * 52;
            const bool Enabled = SelectionEnabled(Index);
            const bool Highlighted = Selected == Index && Enabled;
            Rule(Y + 26, Highlighted);
            if (Highlighted)
            {
                Rule(Y - 26, true);
                for (float X : {610.0f, 990.0f})
                {
                    Line(X, Y - 12, X + 12, Y, Gold, 2);
                    Line(X + 12, Y, X, Y + 12, Gold, 2);
                    Line(X, Y + 12, X - 12, Y, Gold, 2);
                    Line(X - 12, Y, X, Y - 12, Gold, 2);
                    Text(TEXT("*"), X, Y + 2, 21, Gold);
                }
            }
            Text(Labels[Index], 800, Y, 32, Enabled ? Cream : Muted);
            if (Enabled && bInputReady)
                AddHitBox(UIOrigin + FVector2D(520, Y - 26) * UIScale, FVector2D(560, 52) * UIScale,
                    Choices[Index], true);
        }
    }
    else
    {
        if (!HasOpaqueBackground()) Panel(0, 0, 1600, 900, FLinearColor(0.008f, 0.006f, 0.025f, 0.94f));
        if (Screen == ERebirthScreen::NewGameSlots || Screen == ERebirthScreen::LoadGameSlots || Screen == ERebirthScreen::ManageSlots)
        {
            DrawJournals();
            return;
        }
        else if (Screen == ERebirthScreen::OpeningBook)
        {
            DrawBook();
            return;
        }
        else if (Screen == ERebirthScreen::NameHero)
        {
            DrawNaming();
            return;
        }
        else if (Screen == ERebirthScreen::ConfirmName)
        {
            DrawOpeningBackdrop(0.65f);
            DrawNamingStone(430, 192, 740, 554);
            Text(TEXT("Accept this name?"), 800, 258, 36, Cream);
            Text(PendingHeroName.TrimStartAndEnd(), 800, 343, 51, Cream);
            Caption(JournalLabel(ActiveSlot), 800, 400, 18, Cream);
            auto Choice = [this](const TCHAR* Label, int32 Index, float Y)
            {
                DrawNamingStone(526, Y, 548, 64, Selected == Index ? FLinearColor(1.12f, 1.12f, 1.12f, 1) : FLinearColor(0.76f, 0.8f, 0.76f, 1));
                if (Selected == Index) Border(533, Y + 6, 534, 52, Gold);
                Text(Label, 800, Y + 32, 25, Selected == Index ? Gold : Cream);
                if (bInputReady) AddHitBox(UIOrigin + FVector2D(526, Y) * UIScale, FVector2D(548, 64) * UIScale,
                    Choices[Index], true);
            };
            Choice(TEXT("Yes - confirm name & save"), 0, 450);
            Choice(TEXT("No - edit name"), 1, 533);
            Choice(TEXT("Cancel new adventure"), 2, 616);
        }
        else if (Screen == ERebirthScreen::ConfirmProgress)
        {
            Text(TEXT("Save your progress?"), 800, 210, 44, Cream);
            DrawNamingStone(450, 280, 700, 166);
            Text(Profiles[ActiveSlot]->CharacterName, 800, 330, 36, Gold);
            Caption(FString::Printf(TEXT("Journal %02d   /   Dark Shrine complete"), ActiveSlot), 800, 397, 21, Cream);
            Caption(TEXT("Without saving, loading this journal replays the shrine."), 800, 502, 21, Cream);
            Button(TEXT("Save"), 0, 500, 555, 600, 68);
            Button(TEXT("Return without saving"), 1, 500, 650, 600, 68);
        }
        else if (Screen == ERebirthScreen::ConfirmDelete)
        {
            Text(TEXT("Delete this file?"), 800, 200, 43, Cream);
            DrawNamingStone(450, 285, 700, 165);
            Text(JournalLabel(PendingDeleteSlot), 800, 325, 27, Cream);
            const auto* Profile = Profiles.IsValidIndex(PendingDeleteSlot) ? Profiles[PendingDeleteSlot].Get() : nullptr;
            Text(Profile ? Profile->CharacterName : TEXT("Reserved journal"), 800, 385, 38, Gold);
            Caption(TEXT("This permanently deletes the selected journal."), 800, 490, 21, Cream);
            Button(TEXT("Cancel"), 0, 500, 555, 600, 68);
            Button(TEXT("Delete File"), 1, 500, 650, 600, 68);
        }
        else if (Screen == ERebirthScreen::Options)
        {
            const FLinearColor Brass(.76f, .54f, .27f);
            const FLinearColor Ink(.125f, .064f, .036f);
            const FLinearColor FadedInk(.28f, .18f, .12f);
            for (int32 Strip = 0; Strip < 90; ++Strip)
            {
                const float T = Strip / 89.f;
                Panel(0, Strip * 10, 1600, 10, FLinearColor(.019f + .022f*T, .012f + .011f*T, .032f + .026f*T));
            }
            Panel(140, 112, 56, 2, Brass);
            Text(TEXT("Options"), 140, 164, 55, Cream, false);
            Panel(140, 215, 1320, 1, Brass.CopyWithNewOpacity(.32f));

            const TCHAR* Tabs[] = {TEXT("Graphics"), TEXT("Audio"), TEXT("Controls"), TEXT("Camera")};
            const TCHAR* Descriptions[] = {TEXT("Display and performance"), TEXT("Music and effects"), TEXT("Keyboard and controller"), TEXT("Distance and field of view")};
            static_assert(UE_ARRAY_COUNT(Tabs) == OptionsTabs && UE_ARRAY_COUNT(Descriptions) == OptionsTabs);
            auto Bind = [&](int32 Index, float X, float Y, float W, float H)
            {
                if (bInputReady && SelectionEnabled(Index))
                    AddHitBox(UIOrigin + FVector2D(X,Y)*UIScale, FVector2D(W,H)*UIScale,
                        Choices[Index], true);
            };
            auto Stroke = [&](float X1, float Y1, float X2, float Y2, FLinearColor Color, float Width = 2.f)
            {
                DrawLine(UIOrigin.X + X1 * UIScale, UIOrigin.Y + Y1 * UIScale,
                    UIOrigin.X + X2 * UIScale, UIOrigin.Y + Y2 * UIScale, Color, Width * UIScale);
            };
            for (int32 Tab = 0; Tab < OptionsTabs; ++Tab)
            {
                const float Y = 245 + Tab * 133;
                const bool Active = Tab == OptionsTab;
                const bool Focused = Selected == Tab && SelectionEnabled(Tab);
                const auto Trim = Active || Focused ? Gold : Brass.CopyWithNewOpacity(.50f);
                if (Active || Focused) Panel(135, Y - 4, 419, 129, Brass.CopyWithNewOpacity(.12f));
                Panel(140, Y, 409, 121, FLinearColor(.073f, .041f, .050f));
                if (JournalArt)
                    DrawTexture(JournalArt, UIOrigin.X + 140*UIScale, UIOrigin.Y + Y*UIScale, 409*UIScale, 121*UIScale,
                        0.10f, 0.22f, .80f, .35f, FLinearColor(.33f,.25f,.30f), BLEND_Translucent);
                Panel(140, Y, 409, 121, FLinearColor(.035f,.021f,.040f,.62f));
                Border(140, Y, 409, 121, Trim);
                Border(147, Y + 7, 395, 107, Trim.CopyWithNewOpacity(.45f));
                if (Active) Panel(140, Y + 22, 4, 77, Gold);
                const float CX = 202, CY = Y + 60;
                Border(CX-29, CY-29, 58, 58, Trim);
                if (Tab == 0)
                {
                    Border(CX-17, CY-12, 34, 23, Gold);
                    Stroke(CX, CY+11, CX, CY+18, Gold);
                    Stroke(CX-9, CY+18, CX+9, CY+18, Gold);
                }
                else if (Tab == 1)
                {
                    Stroke(CX-14,CY+10,CX-14,CY-6,Gold);
                    Stroke(CX-14,CY-6,CX+13,CY-15,Gold);
                    Stroke(CX+13,CY-15,CX+13,CY+3,Gold);
                    Panel(CX-20,CY+8,8,5,Gold);
                    Panel(CX+7,CY+1,8,5,Gold);
                }
                else if (Tab == CameraTab)
                {
                    Border(CX-18, CY-11, 36, 24, Gold);
                    Panel(CX-8, CY-16, 16, 5, Gold);
                    for (int32 N = 0; N < 16; ++N)
                    {
                        const float A = N * PI / 8.f, B = (N+1) * PI / 8.f;
                        Stroke(CX+8*FMath::Cos(A), CY+1+8*FMath::Sin(A), CX+8*FMath::Cos(B), CY+1+8*FMath::Sin(B), Gold);
                    }
                }
                else
                {
                    Border(CX-18,CY-10,36,22,Gold);
                    Stroke(CX-10,CY-5,CX-10,CY+7,Gold);
                    Stroke(CX-16,CY+1,CX-4,CY+1,Gold);
                    Panel(CX+7,CY-4,4,4,Gold);
                    Panel(CX+13,CY+2,4,4,Gold);
                }
                Text(Tabs[Tab], 247, Y + 42, 31, Active ? Gold : Cream, false);
                Caption(Descriptions[Tab], 249, Y + 81, 17, Cream, false);
                Bind(Tab, 140, Y, 409, 121);
            }

            Panel(571, 253, 879, 530, FLinearColor(.008f,.005f,.010f,.9f));
            for (int32 Strip = 0; Strip < 65; ++Strip)
            {
                const float T = Strip/64.f;
                Panel(580, 245 + Strip*8, 870, 8, FLinearColor(.63f+.15f*T,.48f+.16f*T,.31f+.13f*T));
            }
            Border(580, 245, 870, 520, Brass);
            Border(591, 255, 848, 500, FadedInk.CopyWithNewOpacity(.52f));
            Text(Tabs[OptionsTab], 615, 286, 37, Ink, false);
            Panel(615, 315, 800, 1, FadedInk.CopyWithNewOpacity(.55f));
            auto Row = [&](const FString& Label, int32 Index)
            {
                const float Y = 326 + (Index - OptionsTabs) * 53;
                const bool Enabled = SelectionEnabled(Index);
                const bool Focus = Selected == Index && Enabled;
                Panel(614, Y, 803, 47, Focus ? FLinearColor(.31f,.15f,.075f) : FLinearColor(.20f,.10f,.045f,.09f));
                if (Focus) Border(614, Y, 803, 47, Gold);
                const FLinearColor Color = Focus ? Cream : (Enabled ? Ink : FadedInk);
                FString Name, Value;
                if (!Label.Split(TEXT("    "), &Name, &Value)) Name = Label;
                Text(Name, 633, Y+23, 23, Color, false);
                Text(Value, 1246, Y+23, 23, Color);
                if (Focus)
                {
                    Text(TEXT("<"), 1102, Y+23, 23, Gold);
                    Text(TEXT(">"), 1380, Y+23, 23, Gold);
                    AddHitBox(UIOrigin + FVector2D(1078,Y)*UIScale, FVector2D(52,47)*UIScale, TEXT("Decrease"), true, 2);
                    AddHitBox(UIOrigin + FVector2D(1352,Y)*UIScale, FVector2D(56,47)*UIScale, TEXT("Increase"), true, 2);
                }
                Bind(Index, 614, Y, 803, 47);
            };
            if (OptionsTab == 0)
            {
                if (auto* Settings = GEngine->GetGameUserSettings())
                {
                    const FIntPoint Size = Settings->GetScreenResolution();
                    const int32 Cap = FMath::RoundToInt(Settings->GetFrameRateLimit());
                    const int32 Quality = Settings->GetOverallScalabilityLevel();
                    float Normalized, Current, Minimum, Maximum;
                    Settings->GetResolutionScaleInformationEx(Normalized, Current, Minimum, Maximum);
                    Row(Settings->GetFullscreenMode() == EWindowMode::WindowedFullscreen ? FString(TEXT("Resolution    Desktop")) : FString::Printf(TEXT("Resolution    %d x %d"), Size.X, Size.Y), OptionsTabs);
                    Row(FString::Printf(TEXT("Window mode    %s"), Settings->GetFullscreenMode() == EWindowMode::Fullscreen ? TEXT("Fullscreen") : Settings->GetFullscreenMode() == EWindowMode::WindowedFullscreen ? TEXT("Borderless") : TEXT("Windowed")), OptionsTabs + 1);
                    Row(FString::Printf(TEXT("VSync    %s"), Settings->IsVSyncEnabled() ? TEXT("On") : TEXT("Off")), OptionsTabs + 2);
                    Row(FString::Printf(TEXT("Frame cap    %s%s"), Cap > 0 ? *FString::FromInt(Cap) : TEXT("Unlimited"),
                        Cap == 0 || Cap > FRebirthMenuFrameLimit::Ceiling ? TEXT("   (menus: 60 FPS)") : TEXT("")), OptionsTabs + 3);
                    Row(FString::Printf(TEXT("Quality    %s"), Quality >= 0 && Quality < UE_ARRAY_COUNT(GraphicsPresets) ? GraphicsPresets[Quality] : TEXT("Custom")), OptionsTabs + 4);
                    Row(RebirthRenderScale::IsAuto(Current) ? FString(TEXT("Render scale    Auto")) :
                        FString::Printf(TEXT("Render scale    %d%%"), FMath::Max(1, FMath::RoundToInt(Current))), OptionsTabs + 5);
                }
                const bool Confirming = VideoConfirmDeadline > 0.0;
                Button(Confirming ? TEXT("Keep changes") : TEXT("Apply graphics"), GraphicsApply, 615, 660, 385, 46);
                Button(Confirming ? TEXT("Revert") : TEXT("Back"), GraphicsBack, 1030, 660, 385, 46);
                Caption(Confirming ? FString::Printf(TEXT("Reverting in %d seconds"), FMath::CeilToInt(VideoConfirmDeadline - FPlatformTime::Seconds())) :
                    FString(TEXT("Auto lets Unreal choose the render scale. Go past 100% to return to Auto.")), 1015, 730, 18, Ink);
            }
            else if (OptionsTab == 1)
            {
                Row(FString::Printf(TEXT("Music    %d%%"), FMath::RoundToInt(Preferences->MusicVolume * 100)), OptionsTabs);
                Row(FString::Printf(TEXT("Sound effects    %d%%"), FMath::RoundToInt(Preferences->EffectsVolume * 100)), OptionsTabs + 1);
                Button(TEXT("Restore audio defaults"), OptionsTabs + 2, 615, 660, 385, 46);
                Button(TEXT("Save & back"), OptionsTabs + 3, 1030, 660, 385, 46);
            }
            else if (OptionsTab == CameraTab) DrawCameraSettings();
            else
            {
                Text(TEXT("Keyboard"), 822, 360, 28, Ink);
                Text(RebirthPad::Native() ? TEXT("PS4 / PS5") : TEXT("Controller"), 1220, 360, 28, Ink);
                Panel(1015, 349, 1, 230, FadedInk.CopyWithNewOpacity(.40f));
                Text(TEXT("Arrows / WASD = Navigate"), 822, 423, 22, Ink);
                Text(TEXT("D-pad / Left stick = Navigate"), 1220, 423, 22, Ink);
                Text(TEXT("Enter / Space = Select"), 822, 482, 22, Ink);
                Text(RebirthPad::Native() ? TEXT("Cross = Select") : TEXT("A = Select"), 1220, 482, 22, Ink);
                Text(TEXT("Esc / Backspace = Back"), 822, 541, 22, Ink);
                Text(RebirthPad::Native() ? TEXT("Circle = Back") : TEXT("B = Back"), 1220, 541, 22, Ink);
                Button(TEXT("Back"), OptionsTabs, 1030, 660, 385, 46);
            }
        }
        else
        {
            Text(TEXT("Dark Shrine complete"), 800, 235, 43, Gold);
            Text(JournalLabel(ActiveSlot), 800, 375, 27, Cream);
            if (Profiles.IsValidIndex(ActiveSlot) && Profiles[ActiveSlot])
                Text(Profiles[ActiveSlot]->CharacterName, 800, 315, 48, Cream);
            Text(TEXT("Dark Shrine"), 800, 450, 35, Cream);
            Caption(TEXT("Your name and journal have been saved."), 800, 510, 22, Cream);
            Caption(TEXT("You have reached the end of this preview."), 800, 555, 19, Muted);
            Button(TEXT("Return to title"), 0, 610, 645, 380, 64);
        }
    }
    if (!Status.IsEmpty()) Text(Status, 800, 808, 20, Gold);
    if (Screen == ERebirthScreen::Options && ((OptionsTab == 0 && (Selected == GraphicsApply || Selected == GraphicsBack)) ||
        (OptionsTab == CameraTab && Selected >= CameraReset)))
        Text(RebirthPad::Native() ? TEXT("Left / Right = Choose button     |     Cross = Select     |     Circle = Back") : TEXT("Left / Right = Choose button     |     Enter / A = Select     |     Esc / B = Back"), 800, 858, 18, Muted);
    else if (Screen == ERebirthScreen::Options && Selected >= OptionsTabs && RebirthPad::Native() && VideoConfirmDeadline <= 0.0 && OptionsTab != 2)
        Text(TEXT("Up / Down = Navigate     |     Left / Right = Adjust     |     Cross = Select     |     Circle = Back"), 800, 858, 18, Muted);
    else if (Screen == ERebirthScreen::Menu)
        Text(RebirthPad::Native() ? TEXT("Cross = Select") : TEXT("Enter / A = Select"), 800, 858, 21, Cream);
    else
        Text(RebirthPad::Native() ? TEXT("Cross = Select     |     Circle = Back") : TEXT("Enter / A = Select     |     Esc / B = Back"), 800, 858, 18, Muted);
}

void ARebirthTitleHUD::DrawOpeningBackdrop(float Darkness)
{
    if (BookArt)
        DrawTexture(BookArt, UIOrigin.X, UIOrigin.Y, 1600 * UIScale, 900 * UIScale,
            0, 0, 1, 1, FLinearColor::White, BLEND_Translucent);
    else Panel(0, 0, 1600, 900, FLinearColor(0.08f, 0.055f, 0.025f));
    if (Darkness > 0) Panel(0, 0, 1600, 900, FLinearColor(0, 0, 0, Darkness));
}

void ARebirthTitleHUD::DrawBook()
{
    DrawOpeningBackdrop(0.0f);
    // Retail keeps one picture on screen and crossfades the twelve short passages.
    const float Elapsed = static_cast<float>(FPlatformTime::Seconds() - JournalScreenStartedAt);
    float Alpha = FMath::SmoothStep(0.0f, 0.45f, Elapsed);
    if (bBookChanging)
    {
        Alpha = 1 - FMath::SmoothStep(0.0f, 0.25f, Elapsed);
        if (Elapsed >= 0.25f)
        {
            if (PendingBookPage >= BookPageCount)
            {
                bBookChanging = false;
                OpenScreen(ERebirthScreen::NameHero);
                Selected = 58;
                return;
            }
            BookPage = PendingBookPage;
            bBookChanging = false;
            JournalScreenStartedAt = FPlatformTime::Seconds();
            Alpha = 0;
        }
    }
    // A soft lower vignette supports live, high-resolution text without a boxed menu.
    for (int32 Strip = 0; Strip < 30; ++Strip)
        Panel(0, 570 + Strip * 11, 1600, 11, FLinearColor(0, 0, 0, Strip / 29.0f * 0.42f));
    if (CachedPage != BookPage)
    {
        PageLines.Reset();
        FString(BookPassages[BookPage]).ParseIntoArrayLines(PageLines);
        CachedPage = BookPage;
    }
    const auto& Lines = PageLines;
    const float FirstY = 691 - (Lines.Num() - 1) * 23;
    for (int32 Line = 0; Line < Lines.Num(); ++Line)
        Text(Lines[Line], 800, FirstY + Line * 46, 33, Cream.CopyWithNewOpacity(Alpha));
    if (!bBookChanging && Alpha >= 1)
    {
        const float Pulse = 0.65f + 0.35f * FMath::Sin(static_cast<float>(FPlatformTime::Seconds()) * 2.5f);
        Text(TEXT("v"), 800, 808, 23, Gold.CopyWithNewOpacity(Pulse));
        Caption(RebirthPad::Native() ? TEXT("Cross = Continue     |     Circle = Back     |     L1 / R1 = Turn page") : TEXT("ENTER / A: CONTINUE     ESC / B: PREVIOUS"), 800, 864, 14, Cream.CopyWithNewOpacity(0.65f));
        if (bInputReady)
            AddHitBox(UIOrigin + FVector2D(0, 590) * UIScale, FVector2D(1600, 250) * UIScale, TEXT("BookNext"), true);
    }
}

void ARebirthTitleHUD::DrawNamingStone(float X, float Y, float Width, float Height, FLinearColor Tint)
{
    if (!NamingStone)
    {
        Panel(X, Y, Width, Height, FLinearColor(0.1f, 0.3f, 0.24f));
        Border(X, Y, Width, Height, FLinearColor(0.48f, 0.68f, 0.57f));
        return;
    }
    // Nine-slice the remastered plaque so small tabs keep the same edge detail.
    const float Corner = FMath::Min(20.0f, Height * 0.32f);
    const float DestX[] = {X, X + Corner, X + Width - Corner, X + Width};
    const float DestY[] = {Y, Y + Corner, Y + Height - Corner, Y + Height};
    const float U[] = {0, 0.05f, 0.95f, 1};
    const float V[] = {0, 0.10f, 0.90f, 1};
    for (int32 Row = 0; Row < 3; ++Row)
        for (int32 Col = 0; Col < 3; ++Col)
            DrawTexture(NamingStone, UIOrigin.X + DestX[Col] * UIScale, UIOrigin.Y + DestY[Row] * UIScale,
                (DestX[Col + 1] - DestX[Col]) * UIScale, (DestY[Row + 1] - DestY[Row]) * UIScale,
                U[Col], V[Row], U[Col + 1] - U[Col], V[Row + 1] - V[Row], Tint, BLEND_Translucent);
}

void ARebirthTitleHUD::DrawNameControl(const FString& Label, int32 Index, bool Raised)
{
    const auto Box = NameControlBox(Index, bNameSymbols);
    if (Box.W <= 0) return;
    const bool Focused = Selected == Index && !bNameProfile;
    const bool Active = (Index == 60 && !bNameSymbols) || (Index == 61 && bNameSymbols) || (Index == 64 && bNameInsert);
    if (Raised)
    {
        Panel(Box.X + 2, Box.Y + 3, Box.W, Box.H, FLinearColor(0, 0, 0, 0.25f));
        const float Shade = Focused ? 1.17f : Active ? 1.06f : 0.79f;
        DrawNamingStone(Box.X, Box.Y, Box.W, Box.H, FLinearColor(Shade, Shade, Shade, 1));
    }
    Text(Label, Box.Center().X, Box.Center().Y, Index < 52 ? 31 : Index == 61 ? 22 : 25,
        Focused || Active ? FLinearColor(1, 0.86f, 0.48f) : Cream);
    if (Focused)
    {
        const FLinearColor Highlight(1, 0.68f, 0.12f);
        const float X = Box.X + 2, Y = Box.Y + 2, W = Box.W - 4, H = Box.H - 4;
        for (float CX : {X, X + W - 10})
            for (float CY : {Y, Y + H - 2}) Panel(CX, CY, 10, 2, Highlight);
        for (float CX : {X, X + W - 2})
            for (float CY : {Y, Y + H - 10}) Panel(CX, CY, 2, 10, Highlight);
        if (!Raised) Text(TEXT(">"), Box.X - 9, Box.Center().Y, 23, Cream);
    }
    if (Screen == ERebirthScreen::NameHero && bInputReady && !bNameProfile)
        AddHitBox(UIOrigin + FVector2D(Box.X, Box.Y) * UIScale, FVector2D(Box.W, Box.H) * UIScale,
            Choices[Index], true);
}

void ARebirthTitleHUD::DrawNaming()
{
    DrawOpeningBackdrop(0.48f);
    Text(TEXT("Register name"), 265, 82, 40, Cream, false);
    if (ToanPortrait)
        DrawTexture(ToanPortrait, UIOrigin.X + 291 * UIScale, UIOrigin.Y + 145 * UIScale,
            177 * UIScale, 177 * UIScale, 0, 0, 1, 1, FLinearColor::White, BLEND_Translucent);
    DrawNamingStone(500, 160, 790, 56);
    Text(TEXT("Boy from Norune"), 895, 188, 27, Cream);
    for (int32 Index = 0; Index < MaxHeroNameLength; ++Index)
    {
        const float X = 563 + Index * 54;
        if (Screen == ERebirthScreen::NameHero && bInputReady && !bNameProfile)
            AddHitBox(UIOrigin + FVector2D(X - 4, 231) * UIScale, FVector2D(48, 67) * UIScale,
                NameSlots[Index], true);
        Panel(X, 293, 38, 2, Index < PendingHeroName.Len() ? Cream : Cream.CopyWithNewOpacity(0.38f));
        if (Index < PendingHeroName.Len()) Text(FString::Chr(PendingHeroName[Index]), X + 19, 263, 35, Cream);
        if (Index == FMath::Min(NameCursor, MaxHeroNameLength - 1) && !bNameProfile)
        {
            Border(X - 4, 232, 46, 69, Gold.CopyWithNewOpacity(0.8f));
            Text(TEXT("v"), X + 19, 221, 18, Gold);
        }
    }
    DrawNamingStone(265, 332, 1070, 125);
    DrawNamingStone(265, 457, 1070, 319, FLinearColor(0.87f, 0.92f, 0.89f, 1));
    DrawNameControl(TEXT("ALPHABET"), 60, true);
    DrawNameControl(TEXT("SYMBOL / NUMBERS"), 61, true);
    DrawNameControl(TEXT("DEFAULT"), 57, true);
    DrawNameControl(TEXT("DECIDE"), 58, true);
    DrawNameControl(TEXT("<"), 62, true);
    DrawNameControl(TEXT(">"), 63, true);
    DrawNameControl(TEXT("DEL."), 55, true);
    DrawNameControl(bNameInsert ? TEXT("INS.") : TEXT("OVER"), 64, true);
    DrawNameControl(TEXT("PROFILE"), 65, true);
    for (int32 Index = 0; Index < (bNameSymbols ? 40 : 52); ++Index)
        DrawNameControl(FString::Chr(bNameSymbols ? NameSymbols[Index] : NameAlphabet[Index]), Index, false);
    DrawNameControl(TEXT("Space"), 52, true);
    DrawNameControl(TEXT("Clear"), 56, true);
    DrawNameControl(TEXT("Back"), 59, true);
    if (!Status.IsEmpty()) Caption(Status, 800, 879, 17, Gold);
    else Caption(RebirthPad::Native() ? TEXT("Cross = Enter   |   Square = Erase   |   L1 / R1 = Cursor   |   Triangle = Decide   |   Circle = Back") : TEXT("ARROWS / D-PAD: SELECT    ENTER / A: ENTER    ESC / B: BACK    TYPE TO EDIT"), 800, 879, 14, Cream);
    if (bNameProfile)
    {
        Panel(0, 0, 1600, 900, FLinearColor(0, 0, 0, 0.68f));
        DrawNamingStone(490, 320, 620, 270);
        Text(TEXT("Boy from Norune"), 800, 379, 33, Cream);
        Text(PendingHeroName.IsEmpty() ? TEXT("Toan") : PendingHeroName, 800, 441, 36, Gold);
        Caption(TEXT("His adventure begins in Norune Village."), 800, 497, 21, Cream);
        Caption(RebirthPad::Native() ? TEXT("Cross / Circle = Return") : TEXT("ENTER / A OR ESC / B TO RETURN"), 800, 553, 15, Cream);
        if (bInputReady) AddHitBox(UIOrigin + FVector2D(490, 320) * UIScale, FVector2D(620, 270) * UIScale, TEXT("ProfileClose"), true, 10);
    }
}

void ARebirthTitleHUD::Caption(const FString& Value, float X, float Y, float Size, FLinearColor Color, bool Center)
{
    UFont* Font = GEngine->GetMediumFont();
    FCanvasTextItem Item(UIOrigin + FVector2D(X, Y) * UIScale, FText::FromString(Value), Font, Color);
    const float NativeHeight = FMath::Max<float>(Font->GetMaxCharHeight(), 1.0f);
    Item.Scale = FVector2D(Size * UIScale / NativeHeight);
    Item.bCentreX = Center;
    Item.bCentreY = true;
    Item.EnableShadow(FLinearColor(0, 0, 0, 0.75f), FVector2D(1, 1));
    Canvas->DrawItem(Item);
}

bool ARebirthTitleHUD::BrowsingJournals() const
{
    return Screen == ERebirthScreen::NewGameSlots || Screen == ERebirthScreen::LoadGameSlots ||
        Screen == ERebirthScreen::ManageSlots;
}

void ARebirthTitleHUD::DrawJournals()
{
    const bool NewGame = Screen == ERebirthScreen::NewGameSlots;
    const bool Manage = Screen == ERebirthScreen::ManageSlots;
    const FLinearColor SoftGold(.76f,.61f,.37f), Paper(.94f,.88f,.73f), Secondary(.65f,.63f,.70f);
    const FLinearColor Ice(.47f,.84f,.88f);
    for (int32 Strip=0; Strip<90; ++Strip)
    {
        const float T = FMath::Sin(PI * (Strip+.5f)/90.f);
        Panel(0,Strip*10,1600,10,FLinearColor(.010f+.024f*T,.008f+.013f*T,.026f+.041f*T));
    }

    // Only books are save targets. Neighbouring covers scroll into the centre.
    if (Selected < SlotCount) JournalIndex = Selected;
    if (FMath::Abs(JournalPosition-JournalIndex)>1.95f) JournalPosition = float(JournalIndex);
    JournalPosition = FMath::FInterpConstantTo(JournalPosition,float(JournalIndex),GetWorld()->GetDeltaSeconds(),8.f);
    const bool Settled = FMath::IsNearlyEqual(JournalPosition,float(JournalIndex));
    const bool InBooks = Selected < SlotCount;
    Panel(105,325,43,2,SoftGold);
    Caption(TEXT("JOURNALS"),166,325,17,SoftGold,false);
    Text(Manage ? TEXT("Delete a file") : NewGame ? TEXT("New adventure") : TEXT("Load game"),
        103,382,38,Paper,false);
    Caption(Manage ? TEXT("Choose a journal to review.") : NewGame ? TEXT("Choose an empty journal.") :
        TEXT("Choose a journal to continue."),107,438,21,Secondary,false);
    Caption(TEXT("Auto-Save   /   Every minute"),107,485,18,SoftGold,false);

    // The centre book has the same 500-unit cover as the original three-book layout.
    constexpr float CX = 800.f, CY = 414.f;
    const float Aspect = JournalArt ? float(JournalArt->GetSizeX()) / FMath::Max(1,JournalArt->GetSizeY()) : .67f;
    for (int32 Index=0; Index<SlotCount; ++Index)
    {
        const float D = Index-JournalPosition;
        const float AbsD = FMath::Abs(D);
        if (AbsD >= 2.f) continue;
        const bool Automatic = Index == RebirthJournal::AutoSlot;
        const bool Enabled = SelectionEnabled(Index);
        const bool Focus = Selected == Index;
        const auto* Profile = Profiles[Index].Get();
        const FLinearColor Accent = Automatic ? Ice : SoftGold;
        const float Fade = 1.f - FMath::Max(0.f,AbsD-1.f);
        const float Prominence = FMath::Max(0.f,1.f-AbsD);
        const float Height = 134.f + 366.f*Prominence;
        const float Width = Height*Aspect;
        const float Mid = CY + FMath::Clamp(D,-1.f,1.f)*333.f + (D-FMath::Clamp(D,-1.f,1.f))*153.f;
        const float X = CX-Width*.5f, Y = Mid-Height*.5f;
        const float Light = (.62f + .38f*Prominence) * (Enabled ? 1.f : .72f);
        if (Focus && Prominence>.65f)
        {
            for (int32 Layer=4; Layer>0; --Layer)
            {
                const float M = Layer*3.f;
                Panel(X-M,Y-M,Width+2*M,Height+2*M,FLinearColor(.34f,.15f,.46f,.035f*Prominence));
            }
        }
        Panel(X+5,Y+6,Width-4,Height-1,FLinearColor(0,0,0,.38f*Fade));
        if (JournalArt)
            DrawTexture(JournalArt,UIOrigin.X+X*UIScale,UIOrigin.Y+Y*UIScale,
                Width*UIScale,Height*UIScale,0,0,1,1,FLinearColor(Light,Light,Light,Fade),BLEND_Translucent);
        else
        {
            Panel(X,Y,Width,Height,FLinearColor(.04f,.025f,.08f,Fade));
            Border(X,Y,Width,Height,Accent);
        }
        if (Prominence > .54f)
        {
            const float S = Height/500.f;
            Caption(JournalLabel(Index).ToUpper(),CX,Y+168*S,18*S,Accent);
            if (Profile)
            {
                Text(Profile->CharacterName,CX,Y+223*S,Profile->CharacterName.Len()>9 ? 20*S : 25*S,Paper);
                Text(Profile->Chapter,CX,Y+268*S,22*S,Cream);
                Caption(SlotProgress[Index],CX,Y+308*S,19*S,Accent);
                Caption(SlotDates[Index],CX,Y+342*S,16*S,Secondary);
            }
            else if (OccupiedSlots[Index])
            {
                Text(TEXT("Reserved journal"),CX,Y+256*S,22*S,Paper);
                Caption(TEXT("This save is unavailable."),CX,Y+303*S,17*S,Secondary);
            }
            else
            {
                Text(Automatic ? TEXT("No auto-save yet") : TEXT("An unwritten story"),CX,Y+255*S,21*S,Paper);
                Caption(Automatic ? TEXT("Saved during your journey") : TEXT("An empty journal awaits you."),CX,Y+302*S,17*S,Secondary);
            }
            const TCHAR* Action = Enabled ? (Manage ? TEXT("Review removal") : NewGame ? TEXT("Begin journey") : TEXT("Continue journey")) :
                Automatic ? TEXT("Auto-Save") : OccupiedSlots[Index] ? TEXT("Already in use") : TEXT("Empty journal");
            Panel(CX-96*S,Y+380*S,192*S,1,Accent.CopyWithNewOpacity(.58f));
            Text(Action,CX,Y+415*S,21*S,Enabled && Focus ? Gold : Paper);
        }
        else if (AbsD <= 1.f)
        {
            Caption(Automatic ? FString(TEXT("AUTO")) : FString::Printf(TEXT("%02d"),Index),CX,Mid+8,17,Accent);
        }
        if (Settled && bInputReady)
            AddHitBox(UIOrigin+FVector2D(X,Y)*UIScale,FVector2D(Width,Height)*UIScale,Choices[Index],true);
    }
    // A compact page index lets the mouse jump to any book without creating a second list.
    constexpr float Rail = 1272;
    Caption(JournalLabel(JournalIndex).ToUpper(),Rail,233,18,JournalIndex == 0 ? Ice : SoftGold);
    for (int32 Index=0; Index<SlotCount; ++Index)
    {
        const float Y = 274+Index*28;
        const bool Current = Index == JournalIndex;
        const auto Color = Index == 0 ? Ice : Current ? Gold : SoftGold;
        const float Size = Current ? 13.f : 7.f;
        if (Current || OccupiedSlots[Index]) Panel(Rail-Size/2,Y-Size/2,Size,Size,Color);
        else Border(Rail-Size/2,Y-Size/2,Size,Size,Color.CopyWithNewOpacity(.65f));
        if (bInputReady) AddHitBox(UIOrigin+FVector2D(Rail-24,Y-14)*UIScale,FVector2D(48,28)*UIScale,
            JournalJumps[Index],true);
    }
    Caption(TEXT("Up / Down"),Rail,602,17,Secondary);
    if (InBooks)
    {
        for (float Side : {-1.f,1.f})
        {
            const float Tip = CX+Side*188;
            for (float End : {-1.f,1.f})
                DrawLine(UIOrigin.X+Tip*UIScale,UIOrigin.Y+CY*UIScale,
                    UIOrigin.X+(Tip+Side*12)*UIScale,UIOrigin.Y+(CY+End*10)*UIScale,Gold,2*UIScale);
        }
    }
    Button(TEXT("Back"), BackIndex, 113, 808, 186, 54);
    if (!Manage) Button(TEXT("Delete File"), DeleteIndex, 1248, 808, 240, 54);
    Caption(Status.IsEmpty() ? RebirthPad::Native() ? FString(TEXT("D-pad = Navigate     |     Cross = Select     |     Circle = Back")) :
        FString(TEXT("Up / Down = Navigate     |     Enter / A = Select     |     Esc / B = Back")) : Status,
        800,856,18,Status.IsEmpty() ? Secondary : Gold);

    const float Entrance = FMath::SmoothStep(0.0f, 0.22f,
        static_cast<float>(FPlatformTime::Seconds() - JournalScreenStartedAt));
    if (Entrance < 1)
        DrawRect(FLinearColor(0.008f, 0.006f, 0.018f, 1 - Entrance), 0, 0, Canvas->SizeX, Canvas->SizeY);
}
void ARebirthTitleHUD::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bInputReady && PlayerOwner && BrowsingJournals())
    {
        if (PlayerOwner->WasInputKeyJustPressed(EKeys::MouseScrollUp)) Navigate(-1);
        else if (PlayerOwner->WasInputKeyJustPressed(EKeys::MouseScrollDown)) Navigate(1);
    }
    const auto Pad = RebirthPad::Poll();
    if (Pad.Pressed && ShrineTransitionStartedAt < 0)
    {
        const unsigned K = Pad.Pressed;
        if (K & RebirthPad::Circle) Back();
        else if (K & RebirthPad::Cross) ContinueToMenu();
        else if (bInputReady && Screen == ERebirthScreen::NameHero && !bNameProfile && (K & RebirthPad::Square)) DeleteNameCharacter(true);
        else if (bInputReady && Screen == ERebirthScreen::NameHero && !bNameProfile && (K & RebirthPad::Triangle)) ApplyNameKey(58);
        else if (bInputReady && Screen == ERebirthScreen::NameHero && !bNameProfile && (K & (RebirthPad::L1|RebirthPad::R1))) ApplyNameKey((K & RebirthPad::L1) ? 62 : 63);
        else if (Screen == ERebirthScreen::OpeningBook && (K & (RebirthPad::L1|RebirthPad::R1))) Adjust((K & RebirthPad::L1) ? -1 : 1);
        else if (K & RebirthPad::North) Navigate(-1);
        else if (K & RebirthPad::South) Navigate(1);
        else if (K & RebirthPad::West) Adjust(-1);
        else if (K & RebirthPad::East) Adjust(1);
    }
    // A resolution change can re-enter viewport drawing and invalidate the HUD canvas.
    if (VideoConfirmDeadline > 0.0 && FPlatformTime::Seconds() >= VideoConfirmDeadline)
        RevertGraphicsPreview();
}

void ARebirthTitleHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || Canvas->SizeX <= 0 || Canvas->SizeY <= 0) return;
    UIScale = FMath::Min(Canvas->SizeX / 1600.0f, Canvas->SizeY / 900.0f);
    UIOrigin = FVector2D((Canvas->SizeX - 1600 * UIScale) * 0.5f, (Canvas->SizeY - 900 * UIScale) * 0.5f);
    DrawRect(FLinearColor::Black, 0, 0, Canvas->SizeX, Canvas->SizeY);
    if (ShrineTransitionStartedAt >= 0)
    {
        const float Time = static_cast<float>(FPlatformTime::Seconds() - ShrineTransitionStartedAt);
        if (Time < 0.8f)
        {
            if (!HasOpaqueBackground()) DrawMenu(1);
            DrawInterface();
            DrawRect(FLinearColor(0, 0, 0, FMath::SmoothStep(0.f, 0.8f, Time)), 0, 0, Canvas->SizeX, Canvas->SizeY);
        }
        else if (Time < 4.2f && ShrineTitleCard)
        {
            const float Opacity = FMath::SmoothStep(0.9f, 1.6f, Time) * (1.f - FMath::SmoothStep(3.3f, 4.2f, Time));
            const float Width = 1280 * UIScale;
            const float Height = Width * ShrineTitleCard->GetSizeY() / FMath::Max(1, ShrineTitleCard->GetSizeX());
            DrawTexture(ShrineTitleCard, (Canvas->SizeX - Width) * 0.5f, (Canvas->SizeY - Height) * 0.5f,
                Width, Height, 0, 0, 1, 1, FLinearColor(1, 1, 1, Opacity), BLEND_Translucent);
        }
        else if (Time >= 4.35f)
        {
            ShrineTransitionStartedAt = -1;
            const int64 CreatedAt = Profiles[ActiveSlot]->CreatedAt.GetTicks();
            const FString Options = FString::Printf(TEXT("FromNaming=1?JournalSlot=%d?JournalCreated=%lld"), ActiveSlot, CreatedAt);
            UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Opening/L_DarkShrineCinematic")), true, Options);
        }
        return;
    }
    if (!bTransitionStarted)
    {
        DrawIntro(1);
        if (FPlatformTime::Seconds() - IntroStartedAt >= PromptDelaySeconds)
            Text(RebirthPad::Native() ? TEXT("Press Cross to Continue") : TEXT("Press Enter or A to Continue"), 800, 756, 45, Cream);
        return;
    }
    const float Elapsed = static_cast<float>(FPlatformTime::Seconds() - FadeStartedAt);
    if (Elapsed < FadeOutSeconds)
    {
        DrawIntro(1 - FMath::SmoothStep(0.0f, FadeOutSeconds, Elapsed));
        return;
    }
    constexpr float MenuStartsAt = FadeOutSeconds + BlackHoldSeconds;
    if (Elapsed <= MenuStartsAt) return;
    const float Fade = FMath::SmoothStep(MenuStartsAt, MenuStartsAt + FadeInSeconds, Elapsed);
    if (!HasOpaqueBackground()) DrawMenu(1);
    DrawInterface();
    if (Fade < 1.f) DrawRect(FLinearColor(0, 0, 0, 1 - Fade), 0, 0, Canvas->SizeX, Canvas->SizeY);
    bInputReady = Fade >= 1;
    if (!bMenuVisible)
    {
        bMenuVisible = true;
        if (auto* Theme = LoadTitleSound(TEXT("MainTheme")))
        {
            ThemeAudio = UGameplayStatics::CreateSound2D(this, Theme, Preferences->MusicVolume);
            if (ThemeAudio)
            {
                ThemeAudio->bAutoDestroy = false;
                ThemeAudio->Play();
            }
        }
    }
}

void ARebirthTitleHUD::DrawIntro(float Opacity)
{
    if (!IntroMaterial) return;
    const FIntPoint Size(Canvas->SizeX, Canvas->SizeY);
    if (LogoViewport != Size)
    {
        LogoViewport = Size;
        const float Width = IntroArt ? IntroArt->GetSizeX() : ArtWidth;
        const float Height = IntroArt ? IntroArt->GetSizeY() : ArtHeight;
        const float Scale = FMath::Min(Canvas->SizeX * 0.76f / Width, Canvas->SizeY * 0.62f / Height);
        IntroMaterial->SetVectorParameterValue(TEXT("LogoSize"), FLinearColor(Width * Scale / Canvas->SizeX, Height * Scale / Canvas->SizeY, 0, 0));
        IntroMaterial->SetScalarParameterValue(TEXT("Reveal"), 1.0f);
    }
    if (LogoOpacity != Opacity)
    {
        LogoOpacity = Opacity;
        IntroMaterial->SetScalarParameterValue(TEXT("Fade"), Opacity);
    }
    DrawMaterialSimple(IntroMaterial, 0, 0, Canvas->SizeX, Canvas->SizeY);
}

void ARebirthTitleHUD::DrawMenu(float Opacity)
{
    if (MenuMaterial)
    {
        DrawMaterialSimple(MenuMaterial, UIOrigin.X, UIOrigin.Y, 1600 * UIScale, 900 * UIScale);
        return;
    }
    if (!MenuArt) return;
    DrawTexture(MenuArt, UIOrigin.X, UIOrigin.Y, 1600 * UIScale, 900 * UIScale,
        0, 0, 1, 1, FLinearColor(1, 1, 1, Opacity), BLEND_Translucent);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRebirthOpeningNameTest, "Rebirth.Opening.NameValidation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRebirthOpeningNameTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("Default hero name"), IsHeroNameValid(TEXT("Toan")));
    TestTrue(TEXT("Custom name"), IsHeroNameValid(TEXT("Liam")));
    TestTrue(TEXT("Spaces, hyphens and apostrophes"), IsHeroNameValid(TEXT("A O'Neil-S")));
    TestTrue(TEXT("Twelve character boundary"), IsHeroNameValid(TEXT("Abcdefghijkl")));
    TestFalse(TEXT("Thirteen characters rejected"), IsHeroNameValid(TEXT("Abcdefghijklm")));
    TestFalse(TEXT("Empty name rejected"), IsHeroNameValid(TEXT("")));
    TestFalse(TEXT("Whitespace rejected"), IsHeroNameValid(TEXT("   ")));
    TestFalse(TEXT("Punctuation alone rejected"), IsHeroNameValid(TEXT("-'")));
    TestFalse(TEXT("Control characters rejected"), IsHeroNameValid(TEXT("Toan\nX")));
    TestTrue(TEXT("Numbers supported by the original symbol tab"), IsHeroNameValid(TEXT("Hero1")));
    TestTrue(TEXT("Symbols supported by the original symbol tab"), IsHeroNameValid(TEXT("Hero!?")));
    TestFalse(TEXT("Unsupported characters rejected"), IsHeroNameValid(TEXT("Hero\\")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRebirthOpeningProfileTest, "Rebirth.Opening.ProfileRoundTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRebirthOpeningProfileTest::RunTest(const FString& Parameters)
{
    auto* Profile = NewObject<URebirthProfile>();
    Profile->CharacterName = TEXT("Liam");
    Profile->CreatedAt = FDateTime(2026, 11, 27);
    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("Serialize profile in memory without touching save slots"), UGameplayStatics::SaveGameToMemory(Profile, Bytes))) return false;
    auto* Restored = Cast<URebirthProfile>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!TestNotNull(TEXT("Deserialize profile"), Restored)) return false;
    TestEqual(TEXT("Custom name survives serialization"), Restored->CharacterName, FString(TEXT("Liam")));
    TestEqual(TEXT("Creation date preserved"), Restored->CreatedAt, Profile->CreatedAt);
    TestEqual(TEXT("Opening stage stored"), Restored->OpeningStage, FName(TEXT("OpeningReady")));
    TestEqual(TEXT("Chapter preserved"), Restored->Chapter, FString(TEXT("Dark Shrine")));
    TestEqual(TEXT("Profile version"), Restored->Version, 2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRebirthNameEditingTest, "Rebirth.Opening.CursorEditing",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRebirthNameEditingTest::RunTest(const FString& Parameters)
{
    FString Name = TEXT("Toan");
    int32 Cursor = 1;
    TestTrue(TEXT("Insert in middle"), EditHeroName(Name, Cursor, 'X', true));
    TestEqual(TEXT("Existing suffix preserved"), Name, FString(TEXT("TXoan")));
    TestEqual(TEXT("Cursor advances"), Cursor, 2);
    Cursor = 1;
    TestTrue(TEXT("Overwrite in middle"), EditHeroName(Name, Cursor, 'a', false));
    TestEqual(TEXT("Overwrite does not insert"), Name, FString(TEXT("Taoan")));
    Name = TEXT("Abcdefghijkl"); Cursor = 4;
    TestFalse(TEXT("Insertion at maximum length is refused"), EditHeroName(Name, Cursor, 'Z', true));
    TestEqual(TEXT("Refused insertion preserves name"), Name, FString(TEXT("Abcdefghijkl")));
    TestTrue(TEXT("Overwrite still works at maximum length"), EditHeroName(Name, Cursor, 'Z', false));
    for (bool Symbols : {false, true})
        for (int32 Index = 0; Index < 66; ++Index)
            if (NameControlBox(Index, Symbols).W > 0)
                for (FIntPoint Direction : {FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1)})
                    TestTrue(TEXT("Navigation never lands on a blank symbol cell or absent control"),
                        NameControlBox(NameNeighbor(Index, Direction.X, Direction.Y, Symbols), Symbols).W > 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRebirthAutoSaveTest, "Rebirth.Saves.AutoSave",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRebirthAutoSaveTest::RunTest(const FString& Parameters)
{
    using namespace RebirthJournal;
    const FString Slot = TEXT("Rebirth_AutoTest_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
    auto* Journal = NewObject<URebirthProfile>();
    Journal->CharacterName = TEXT("Test Hero");
    Journal->CreatedAt = FDateTime::UtcNow();
    const int64 Ticks = Journal->CreatedAt.GetTicks();
    if (!TestTrue(TEXT("Create test journal"), UGameplayStatics::SaveGameToSlot(Journal, Slot, 0))) return false;
    TArray<uint8> Before, After;
    TestTrue(TEXT("Read starting journal"), UGameplayStatics::LoadDataFromSlot(Before, Slot, 0));
    TestTrue(TEXT("Reject changed journal"), Finish(Slot, Ticks+1) == EResult::Failed);
    TestTrue(TEXT("Unchanged before confirmation"), UGameplayStatics::LoadDataFromSlot(After, Slot, 0) && Before == After);
    TestTrue(TEXT("Completion saved"), Finish(Slot, Ticks) == EResult::Saved);
    const auto* Done = Cast<URebirthProfile>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
    TestTrue(TEXT("Stage persisted and name intact"), Done && Done->OpeningStage == TEXT("DarkShrineComplete") &&
        Done->CharacterName == Journal->CharacterName && Done->CreatedAt == Journal->CreatedAt);
    TestTrue(TEXT("Protect completed journal"), Finish(Slot, Ticks) == EResult::Failed);
    TestTrue(TEXT("Remove test fixture"), UGameplayStatics::DeleteGameInSlot(Slot, 0));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRebirthMinuteTest, "Rebirth.Saves.MinuteCheckpoints",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRebirthMinuteTest::RunTest(const FString& Parameters)
{
    using namespace RebirthJournal;
    TestEqual(TEXT("Eleven rows"), SlotCount, 11);
    TestEqual(TEXT("Reserved first row"), SlotName(0), FString(TEXT("Rebirth_AutoSave")));
    TestFalse(TEXT("Reserved for automatic writes"), IsManual(0));
    TestTrue(TEXT("Back is outside list"), SlotName(BackIndex).IsEmpty());
    for (int32 I = 1; I <= 10; ++I)
        TestEqual(TEXT("Stable manual names"), SlotName(I), FString::Printf(TEXT("Rebirth_Profile_%d"), I));
    const FString Fixture = TEXT("Rebirth_MinuteTest_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
    auto* Hero = NewObject<URebirthProfile>();
    Hero->CharacterName = TEXT("Liam");
    Hero->SourceJournal = 10;
    Hero->CreatedAt = FDateTime::UtcNow();
    TestFalse(TEXT("Too soon"), WriteCheckpoint(Fixture, Hero, 59, false));
    TestFalse(TEXT("No save yet"), UGameplayStatics::DoesSaveGameExist(Fixture, 0));
    auto* Current = Hero;
    for (int32 Sec = 60; Sec <= 240; Sec += 60)
    {
        TestEqual(TEXT("No early trigger"), CheckpointAt(Sec - .01f), Sec - 60);
        TestEqual(TEXT("On the minute"), CheckpointAt(Sec), Sec);
        TestEqual(TEXT("Crossing between frames"), CheckpointAt(Sec + .03f), Sec);
        TestTrue(TEXT("Write minute"), WriteCheckpoint(Fixture, Current, Sec, false));
        Current = Cast<URebirthProfile>(UGameplayStatics::LoadGameFromSlot(Fixture, 0));
        if (!Current) { AddError(TEXT("Reload failed")); break; }
        TestEqual(TEXT("Resume seconds"), Current->ShrineSeconds, Sec);
        TestTrue(TEXT("Same journey"), Current->SourceJournal == 10 && Current->CharacterName == Hero->CharacterName &&
            Current->CreatedAt == Hero->CreatedAt && Current->OpeningStage == TEXT("OpeningReady"));
        TestFalse(TEXT("No repeated save on resume"), WriteCheckpoint(Fixture, Current, Sec, false));
    }
    TestTrue(TEXT("Completion"), WriteCheckpoint(Fixture, Current, 292, true));
    const auto* Done = Cast<URebirthProfile>(UGameplayStatics::LoadGameFromSlot(Fixture, 0));
    TestTrue(TEXT("Completed auto-save"), Done && Done->OpeningStage == TEXT("DarkShrineComplete") && Done->ShrineSeconds == 292);
    TestTrue(TEXT("Manual unchanged"), Hero->ShrineSeconds == 0 && Hero->OpeningStage == TEXT("OpeningReady"));
    TestTrue(TEXT("Remove isolated fixture"), UGameplayStatics::DeleteGameInSlot(Fixture, 0));
    return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRebirthJournalRemovalTest, "Rebirth.Saves.DeleteFile",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRebirthJournalRemovalTest::RunTest(const FString& Parameters)
{
    // These unique fixtures never use any of the player journal slots.
    const FString Slot = TEXT("Rebirth_Test_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
    const TArray<uint8> Original = {1, 3, 5, 7, 9, 11};
    const TArray<uint8> Changed = {2, 4, 6, 8};
    FString Error;
    TestTrue(TEXT("Create isolated raw fixture"), UGameplayStatics::SaveDataToSlot(Original, Slot, 0));
    TestTrue(TEXT("Simulate journal changing after confirmation screen opens"), UGameplayStatics::SaveDataToSlot(Changed, Slot, 0));
    TestFalse(TEXT("Changed journal cannot be removed"), DeleteJournal(Slot, Original, Error));
    TArray<uint8> Actual;
    TestTrue(TEXT("Changed journal still exists"), UGameplayStatics::LoadDataFromSlot(Actual, Slot, 0));
    TestTrue(TEXT("Changed bytes preserved"), Actual == Changed);
    TestTrue(TEXT("Write test fixture for successful path"), UGameplayStatics::SaveDataToSlot(Original, Slot, 0));
    TestTrue(TEXT("Delete confirmed file"), DeleteJournal(Slot, Original, Error));
    TestFalse(TEXT("Original slot is free"), UGameplayStatics::DoesSaveGameExist(Slot, 0));
    TArray<FString> BackupFiles;
    IFileManager::Get().FindFiles(BackupFiles, *(FPaths::ProjectSavedDir() / TEXT("SaveGames") /
        (Slot + TEXT("_Backup_*.sav"))), true, false);
    TestEqual(TEXT("No backup file created"), BackupFiles.Num(), 0);
    if (UGameplayStatics::DoesSaveGameExist(Slot, 0)) UGameplayStatics::DeleteGameInSlot(Slot, 0);
    return true;
}
#endif
