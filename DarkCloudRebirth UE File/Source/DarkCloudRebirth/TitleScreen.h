#pragma once

#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SaveGame.h"
#include "MenuFrameLimit.h"
#include "TitleScreen.generated.h"

class UAudioComponent;
class UTexture2D;
class UFont;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USoundBase;

UCLASS()
class URebirthProfile : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) int32 Version = 2;
    UPROPERTY(SaveGame) FString CharacterName = TEXT("Toan");
    UPROPERTY(SaveGame) FString Chapter = TEXT("Dark Shrine");
    UPROPERTY(SaveGame) FDateTime CreatedAt;
    UPROPERTY(SaveGame) int32 ShrineSeconds = 0;
    UPROPERTY(SaveGame) int32 SourceJournal = INDEX_NONE;
    UPROPERTY(SaveGame) FDateTime SavedAt;
    // Legacy previews already created a profile; leave those ready for the cinematic.
    UPROPERTY(SaveGame) FName OpeningStage = TEXT("OpeningReady");
};

namespace RebirthJournal
{
    constexpr int32 AutoSlot = 0;
    constexpr int32 ManualCount = 10;
    constexpr int32 SlotCount = ManualCount + 1;
    constexpr int32 BackIndex = SlotCount;
    constexpr int32 DeleteIndex = SlotCount + 1;
    constexpr int32 Interval = 60;
    constexpr bool IsManual(int32 Index) { return Index > AutoSlot && Index < SlotCount; }
    FString SlotName(int32 Index);
    int32 CheckpointAt(float Seconds);
    bool SaveCheckpoint(const URebirthProfile* Journey, int32 Seconds, bool Complete);
    enum class EResult : uint8 { Saved, Failed };
    EResult Finish(const FString& Slot, int64 Created);
}

UCLASS()
class URebirthPreferences : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) float MusicVolume = 0.7f;
    UPROPERTY(SaveGame) float EffectsVolume = 0.7f;
    UPROPERTY(SaveGame) int32 ExploreDistance = 1;
    UPROPERTY(SaveGame) int32 ExploreFOV = 80;
    UPROPERTY(SaveGame) int32 LockDistance = 0;
    UPROPERTY(SaveGame) int32 LockFOV = 70;
    static URebirthPreferences* LoadFor(UObject* Owner);
    void ResetCamera();
};

enum class ERebirthScreen : uint8
{
    Menu, NewGameSlots, LoadGameSlots, Options, JourneyCreated, OpeningBook, NameHero, ConfirmName,
    ManageSlots, ConfirmDelete, ConfirmProgress
};

UCLASS()
class ARebirthTitleHUD : public AHUD
{
    GENERATED_BODY()
public:
    void ContinueToMenu();
    void Navigate(int32 Direction);
    void Adjust(int32 Direction);
    void Back();
    bool HandleNameKey(FKey Key, bool Shift);
    virtual void DrawHUD() override;
    virtual void NotifyHitBoxClick(FName BoxName) override;
    virtual void NotifyHitBoxBeginCursorOver(FName BoxName) override;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    FRebirthMenuFrameLimit MenuFrameLimit;
    void SetMenuFrameLimit(bool bInMenu);
    void DrawIntro(float Opacity);
    void DrawMenu(float Opacity);
    void DrawInterface();
    void DrawJournals();
    bool BrowsingJournals() const;
    int32 JournalIndex = 0;
    float JournalPosition = 0.f;
    TArray<FName> JournalJumps;
    void DrawCameraSettings();
    void ReadCameraSlider();
    int32 DraggedSlider = INDEX_NONE;
    void DrawBook();
    void DrawNaming();
    void DrawOpeningBackdrop(float Darkness);
    void ChangeBookPage(int32 Direction);
    void ApplyNameKey(int32 Index);
    void InsertNameCharacter(TCHAR Character);
    void DeleteNameCharacter(bool Backwards);
    void DrawNamingStone(float X, float Y, float Width, float Height, FLinearColor Tint = FLinearColor::White);
    void DrawNameControl(const FString& Label, int32 Index, bool Raised);
    bool ValidHeroName() const;
    void ConfirmHeroName();
    void BeginShrineTransition();
    void RequestJournalRemoval(int32 Slot);
    void RemoveConfirmedJournal();
    void Caption(const FString& Value, float X, float Y, float Size, FLinearColor Color, bool Center = true);
    void Text(const FString& Value, float X, float Y, float Size, FLinearColor Color, bool Center = true);
    void Panel(float X, float Y, float Width, float Height, FLinearColor Color);
    void Border(float X, float Y, float Width, float Height, FLinearColor Color);
    void Button(const FString& Label, int32 Index, float X, float Y, float Width, float Height, bool Enabled = true);
    void OpenScreen(ERebirthScreen Next);
    void ActivateSelection();
    void RefreshSlots();
    bool SavePreferences();
    void PlayCue(const TCHAR* Name);
    UFUNCTION() void BeginBookMusicLoop();
    int32 SelectionCount() const;
    bool SelectionEnabled(int32 Index) const;
    USoundBase* LoadTitleSound(const TCHAR* Name) const;

    double ShrineTransitionStartedAt = -1;
    UPROPERTY() TObjectPtr<UTexture2D> ShrineTitleCard;
    UPROPERTY() TObjectPtr<UTexture2D> IntroArt;
    UPROPERTY() TObjectPtr<UTexture2D> MenuArt;
    UPROPERTY() TObjectPtr<UTexture2D> JournalArt;
    UPROPERTY() TObjectPtr<UTexture2D> BookArt;
    UPROPERTY() TObjectPtr<UTexture2D> ToanPortrait;
    UPROPERTY() TObjectPtr<UTexture2D> NamingStone;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> IntroMaterial;
    UPROPERTY() TObjectPtr<UMaterialInterface> MenuMaterial;
    UPROPERTY() TObjectPtr<UFont> PromptFont;
    UPROPERTY() TObjectPtr<UAudioComponent> ChimeAudio;
    UPROPERTY() TObjectPtr<UAudioComponent> ThemeAudio;
    UPROPERTY() TObjectPtr<UAudioComponent> BookAudio;
    UPROPERTY() TObjectPtr<URebirthPreferences> Preferences;
    UPROPERTY() TArray<TObjectPtr<URebirthProfile>> Profiles;
    TArray<bool> OccupiedSlots;
    TArray<FString> SlotDates, SlotProgress, PageLines;
    int32 CachedPage = INDEX_NONE;
    TArray<FName> Choices, NameSlots;
    TWeakObjectPtr<class UGameViewportClient> TitleViewport;
    FIntPoint LogoViewport = FIntPoint::ZeroValue;
    float LogoOpacity = -1.f;
    bool HasOpaqueBackground() const;
    UPROPERTY(Transient) TMap<FName, TObjectPtr<USoundBase>> MenuSounds;

    double JournalScreenStartedAt = 0.0;
    double FadeStartedAt = 0.0;
    double IntroStartedAt = 0.0;
    float RevealSeconds = 4.0f;
    float UIScale = 1.0f;
    FVector2D UIOrigin = FVector2D::ZeroVector;
    ERebirthScreen Screen = ERebirthScreen::Menu;
    int32 Selected = 0;
    int32 OptionsTab = 0;
    double VideoConfirmDeadline = 0.0;
    void RevertGraphicsPreview();
    virtual void Tick(float DeltaSeconds) override;
    int32 ActiveSlot = -1;
    int64 PendingCompletion = 0;
    bool bTransitionStarted = false;
    bool bMenuVisible = false;
    bool bInputReady = false;
    FString Status;
    FString PendingHeroName = TEXT("Toan");
    int32 BookPage = 0;
    int32 PendingBookPage = 0;
    bool bBookChanging = false;
    bool bReplaceNameOnInput = true;
    int32 NameCursor = 4;
    bool bNameSymbols = false;
    bool bNameInsert = true;
    bool bNameProfile = false;
    int32 PendingDeleteSlot = -1;
    TArray<uint8> PendingDeleteBytes;
    ERebirthScreen JournalReturnScreen = ERebirthScreen::NewGameSlots;
};

UCLASS()
class ARebirthTitleController : public APlayerController
{
    GENERATED_BODY()
protected:
    virtual void SetupInputComponent() override;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
private:
    void StartPressed();
    void UpPressed();
    void DownPressed();
    void LeftPressed();
    void RightPressed();
    void BackPressed();
};

UCLASS()
class ARebirthTitleGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARebirthTitleGameMode();
};
