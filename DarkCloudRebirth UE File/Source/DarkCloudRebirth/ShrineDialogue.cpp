#include "ShrineDialogue.h"
#include "ShrineCinematic.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
    bool ParseTime(const FString& Value, double& Result)
    {
        FString Minutes, Seconds;
        if (!Value.Split(TEXT(":"), &Minutes, &Seconds) || !Minutes.IsNumeric() || !Seconds.IsNumeric()) return false;
        const double Fraction = FCString::Atod(*Seconds);
        if (Fraction < 0 || Fraction >= 60) return false;
        Result = 60 * FCString::Atoi(*Minutes) + Fraction;
        return Result >= 0;
    }

    float Measure(const FString& Row, const TMap<TCHAR, FVector2D>& Glyphs, float Size)
    {
        float Width = 0;
        for (TCHAR Letter : Row) Width += Glyphs.FindChecked(Letter).Y * Size / 100;
        return Width;
    }

    void Arrange(FShrineLine& Cue, const FString& Content, const TMap<TCHAR, FVector2D>& Glyphs)
    {
        constexpr float Limit = 1070;
        TArray<FString> Paragraphs;
        Content.ParseIntoArray(Paragraphs, TEXT("\\n"), true);
        for (Cue.Size = 48; Cue.Size >= 30; Cue.Size -= 2)
        {
            Cue.Rows.Reset();
            Cue.Width = 0;
            Cue.Count = 0;
            for (const FString& Paragraph : Paragraphs)
            {
                TArray<FString> Words;
                Paragraph.ParseIntoArrayWS(Words);
                FString Row;
                for (const FString& Word : Words)
                {
                    FString Next = Row.IsEmpty() ? Word : Row + TEXT(" ") + Word;
                    if (!Row.IsEmpty() && Measure(Next, Glyphs, Cue.Size) > Limit)
                    {
                        Cue.Rows.Add(Row);
                        Row = Word;
                    }
                    else Row = MoveTemp(Next);
                }
                if (!Row.IsEmpty()) Cue.Rows.Add(Row);
            }
            for (const FString& Row : Cue.Rows)
            {
                Cue.Width = FMath::Max(Cue.Width, Measure(Row, Glyphs, Cue.Size));
                Cue.Count += Row.Len();
            }
            if (Cue.Rows.Num() <= 4 && Cue.Width <= Limit) break;
        }
    }
}

void AShrineDialogue::BeginPlay()
{
    Super::BeginPlay();
    Film = Cast<ARebirthShrineCinematic>(UGameplayStatics::GetActorOfClass(this, ARebirthShrineCinematic::StaticClass()));
    const FString Art = FPaths::ProjectContentDir() / TEXT("ShrineDialogueArt");
    const FString Script = FPaths::ProjectContentDir() / TEXT("ShrineDialogue/DarkShrine.txt");
    TArray<FString> ScriptLines, Metrics;
    if (!FFileHelper::LoadFileToStringArray(ScriptLines, *Script) ||
        !FFileHelper::LoadFileToStringArray(Metrics, *(Art / TEXT("Quill.txt"))))
    {
        UE_LOG(LogTemp, Warning, TEXT("SHRINE_DIALOGUE missing script or font metrics"));
        return;
    }
    for (const FString& Metric : Metrics)
    {
        FString Code, Width;
        if (Metric.Split(TEXT(" "), &Code, &Width))
            Glyphs.Add(TCHAR(FCString::Atoi(*Code)), FVector2D(Glyphs.Num(), FCString::Atof(*Width)));
    }
    if (!Glyphs.Contains('?') || !Glyphs.Contains(' ')) return;
    Parchment = FImageUtils::ImportFileAsTexture2D(Art / TEXT("Vellum.png"));
    Letters = FImageUtils::ImportFileAsTexture2D(Art / TEXT("Quill.png"));
    if (!Parchment || !Letters)
    {
        UE_LOG(LogTemp, Warning, TEXT("SHRINE_DIALOGUE missing artwork"));
        return;
    }
    for (const FString& Raw : ScriptLines)
    {
        const FString Line = Raw.TrimStartAndEnd();
        if (Line.IsEmpty() || Line.StartsWith(TEXT("#"))) continue;
        TArray<FString> Fields;
        Line.ParseIntoArray(Fields, TEXT("|"), false);
        for (FString& Field : Fields) Field.TrimStartAndEndInline();
        FShrineLine Cue;
        if (Fields.Num() != 8 || !ParseTime(Fields[0], Cue.Start) || !ParseTime(Fields[1], Cue.End)
            || Cue.End <= Cue.Start || Fields[7].IsEmpty())
        {
            UE_LOG(LogTemp, Warning, TEXT("SHRINE_DIALOGUE invalid line %s"), *Raw);
            continue;
        }
        Cue.Speaker = Fields[2];
        Cue.X = FCString::Atof(*Fields[3]);
        Cue.Y = FCString::Atof(*Fields[4]);
        Cue.Tail = FCString::Atof(*Fields[5]);
        Cue.Rate = FCString::Atof(*Fields[6]);
        FString Content = Fields[7];
        for (int32 Index = 0; Index < Content.Len(); ++Index)
            if (!Glyphs.Contains(Content[Index])) Content[Index] = '?';
        Arrange(Cue, Content, Glyphs);
        if (Cue.Size < 30 || Cue.Count == 0)
        {
            UE_LOG(LogTemp, Warning, TEXT("SHRINE_DIALOGUE split long line for %s"), *Cue.Speaker);
            continue;
        }
        Cue.RowGlyphs.Reserve(Cue.Count);
        for (const FString& Row : Cue.Rows)
            for (TCHAR Letter : Row) Cue.RowGlyphs.Add(Glyphs.FindChecked(Letter));
        Cue.RevealRate = Cue.Rate<=0 ? 0 : FMath::Max(Cue.Rate, Cue.Count/FMath::Max(.1f,float(Cue.End-Cue.Start)-.44f));
        Cues.Add(MoveTemp(Cue));
    }
    UE_LOG(LogTemp, Display, TEXT("SHRINE_DIALOGUE loaded %d cues, %d glyphs, actor %d"), Cues.Num(), Glyphs.Num(), Film.IsValid());
}

void AShrineDialogue::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !Film.IsValid() || !Parchment || !Letters) return;
    const float Time = Film->GetFilmTime();
    const float S = FMath::Min(Canvas->SizeX / 1600.f, Canvas->SizeY / 900.f);
    const float X0 = (Canvas->SizeX - 1600*S)*.5f;
    const float Y0 = (Canvas->SizeY - 900*S)*.5f;
    for (const FShrineLine& Cue : Cues)
    {
        if (Time < Cue.Start || Time >= Cue.End) continue;
        const float Age = Time - Cue.Start;
        const float Left = Cue.End - Time;
        const float Open = FMath::SmoothStep(0.f,.17f,Age);
        const float Alpha = FMath::SmoothStep(0.f,.10f,Age)*FMath::SmoothStep(0.f,.12f,Left);
        const float W = FMath::Max(396.f,Cue.Width + 188.f);
        const float Leading = 1.08f*Cue.Size;
        const float H = 116 + (Cue.Rows.Num()-1)*Leading;
        const float CX = FMath::Clamp(1600*Cue.X,W*.5f+52,1548-W*.5f);
        const float CY = FMath::Clamp(900*Cue.Y,H*.5f+85,845-H*.5f);
        const float Zoom = S * (.90f+.10f*Open);
        const float Ox = X0 + CX*S;
        const float Oy = Y0 + (CY+10*(1-Open))*S;
        const float Tail = FMath::Clamp(1600*Cue.Tail-CX,-W*.5f+157,W*.5f-157);
        // Fixed border, scrollwork and pointer. Only unadorned paper stretches.
        const float U[]={0,104,460,564,920,1024};
        const float V[]={0,85,99,137,151,208};
        const float X[]={-W*.5f,-W*.5f+104,Tail-52,Tail+52,W*.5f-104,W*.5f};
        const float Y[]={-H*.5f-60,-H*.5f+25,-19,19,H*.5f-25,H*.5f+32};
        float ScreenX[6], ScreenY[6];
        for (int32 Edge=0; Edge<6; ++Edge)
        {
            ScreenX[Edge]=FMath::RoundToFloat(Ox+X[Edge]*Zoom);
            ScreenY[Edge]=FMath::RoundToFloat(Oy+Y[Edge]*Zoom);
        }
        for (int32 i=0;i<5;i++) for(int32 j=0;j<5;j++)
        {
            const float U1 = i==2 && Cue.Tail<0 ? 200 : U[i];
            const float U2 = i==2 && Cue.Tail<0 ? 304 : U[i+1];
            const float Ax = ScreenX[i], Ay = ScreenY[j];
            DrawTexture(Parchment,Ax,Ay,ScreenX[i+1]-Ax,
                ScreenY[j+1]-Ay,U1/1024,(V[j])/208,(U2-U1)/1024,
                (V[j+1]-V[j])/208,FLinearColor(1,1,1,Alpha));
        }
        const float Rate = Cue.RevealRate;
        int32 GlyphIndex = 0;
        int32 Visible = Rate==0 ? Cue.Count : FMath::Max(0,FMath::FloorToInt((Age-.104f)*Rate));
        const float Em = Zoom*Cue.Size/100;
        float Baseline = Oy+Zoom*(Cue.Size*.295f-(Cue.Rows.Num()-1)*Leading*.5f);
        for (const FString& Row : Cue.Rows)
        {
            float Pen = Ox-Zoom*Cue.Width*.5f;
            for (TCHAR Letter : Row)
            {
                if (--Visible<0) break;
                const FVector2D& Glyph = Cue.RowGlyphs[GlyphIndex++];
                const int32 Id = FMath::RoundToInt(Glyph.X);
                if (Letter!=' ')
                {
                    DrawTexture(Letters,Pen-16*Em,Baseline-108*Em,128*Em,160*Em,(Id%16)/16.f,
                        (Id/16)/8.f,1.f/16,1.f/8,FLinearColor(.035f,.013f,.006f,Alpha));
                }
                Pen += Em*Glyph.Y;
            }
            Baseline += Leading*Zoom;
        }
    }
}
