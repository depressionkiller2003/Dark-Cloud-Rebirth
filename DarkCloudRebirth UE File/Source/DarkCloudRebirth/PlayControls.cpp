#include "PlayControls.h"
#include "RebirthPad.h"
#include "NorunePreview.h"
#include "Engine/Canvas.h"
#include "Kismet/GameplayStatics.h"

ARebirthPlayControls::ARebirthPlayControls()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bTickEvenWhenPaused=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
}
void ARebirthPlayControls::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!PlayerOwner) return;
    const auto Pad=RebirthPad::Poll();
    const bool PauseKey=PlayerOwner->IsInputKeyDown(EKeys::P) ||
        (!Pad.Connected && PlayerOwner->IsInputKeyDown(EKeys::Gamepad_Special_Right));
    const bool MapKey=PlayerOwner->IsInputKeyDown(EKeys::G) ||
        (!Pad.Connected && PlayerOwner->IsInputKeyDown(EKeys::Gamepad_Special_Left));
    if((Pad.Pressed & RebirthPad::Options) || (PauseKey && !bHeldPause))
        UGameplayStatics::SetGamePaused(this,!UGameplayStatics::IsGamePaused(this));
    if(((Pad.Pressed & RebirthPad::Share) || (MapKey && !bHeldMap)) && Cast<ANorunePreviewController>(PlayerOwner))
        NoticeUntil=FPlatformTime::Seconds()+3;
    bHeldPause=PauseKey;
    bHeldMap=MapKey;
}
void ARebirthPlayControls::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas || !PlayerOwner) return;
    const bool Paused=UGameplayStatics::IsGamePaused(this);
    const auto* Preview = Cast<ANorunePreviewController>(PlayerOwner);
    const bool Shoulder = Preview && Preview->IsShoulderPreview();
    const bool Notice = FPlatformTime::Seconds() < NoticeUntil;
    if(!Paused && !Notice && !Shoulder) return;
    const FString Label=Paused ? TEXT("Paused     |     Options / P to resume") : Notice ?
        TEXT("Georama is not available in this terrain preview") : TEXT("Lock-on preview     |     L1 / C to return");
    const float Scale=FMath::Max(.75f,Canvas->SizeY/660.f);
    float W=0,H=0;
    GetTextSize(Label,W,H,nullptr,Scale);
    const float X=(Canvas->SizeX-W)*.5f,Y=Canvas->SizeY*.12f;
    DrawRect(FLinearColor(.015f,.012f,.025f,.9f),X-16,Y-9,W+32,H+18);
    DrawText(Label,FLinearColor(1,.84f,.52f),X,Y,nullptr,Scale);
}
