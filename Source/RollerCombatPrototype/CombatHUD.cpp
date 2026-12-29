#include "CombatHUD.h"
#include "CanvasItem.h"
#include "CityCombatGameMode.h"
#include "CombatPlayerController.h"
#include "EnemyMech.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/GameplayStatics.h"
#include "Rendering/SlateRenderer.h"

namespace
{
const FLinearColor Ink(0.01f, 0.014f, 0.016f, 0.62f);
const FLinearColor Paper(0.93f, 0.95f, 0.92f, 1.f);
const FLinearColor Muted(0.6f, 0.68f, 0.67f, 1.f);
const FLinearColor Accent(1.f, 0.45f, 0.08f, 1.f);
const FLinearColor Green(0.3f, 0.95f, 0.55f, 1.f);
const FLinearColor Danger(1.f, 0.12f, 0.06f, 1.f);
}

bool ACombatHUD::IsUsingGamepad() const
{
    const auto* Pilot = Cast<ACombatPlayerController>(PlayerOwner);
    return Pilot && Pilot->IsUsingGamepad();
}
float ACombatHUD::Width() const { return Canvas->SizeX / Unit; }
float ACombatHUD::Height() const { return Canvas->SizeY / Unit; }
void ACombatHUD::Box(float X, float Y, float W, float H, FLinearColor Color)
{
    DrawRect(Color, X * Unit, Y * Unit, W * Unit, H * Unit);
}
void ACombatHUD::Label(const FString& Text, float X, float Y, float Size, FLinearColor Color, float Align)
{
    // Slate font sizes are points at 96 dpi; the engine font falls back to a CJK face.
    static UFont* Roboto = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
    const FSlateFontInfo Font(Roboto, FMath::Max(6.f, Size * Unit * .75f), TEXT("Bold"));
    float Offset = 0.f;
    if (Align > 0.f && FSlateApplication::IsInitialized())
        Offset = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font).X * Align;
    FCanvasTextItem Item(FVector2D(X * Unit - Offset, Y * Unit), FText::FromString(Text), Font, Color);
    Item.EnableShadow(FLinearColor(0, 0, 0, .8f), FVector2D(1.f, 1.f));
    Canvas->DrawItem(Item);
}
void ACombatHUD::KeyCap(const FString& Key, float X, float Y, float W)
{
    Box(X, Y, W, 21, FLinearColor(.75f, .78f, .75f, .95f));
    Box(X + 1.5f, Y + 1.5f, W - 3, 17, FLinearColor(.045f, .05f, .055f, 1.f));
    Label(Key, X + W / 2, Y + 2.5f, 12, Paper, .5f);
}
void ACombatHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !PlayerOwner) return;
    Unit = FMath::Min(Canvas->SizeX / 1600.f, Canvas->SizeY / 900.f);
    const ARollerMech* Mech = Cast<ARollerMech>(PlayerOwner->GetPawn());
    const ACityCombatGameMode* Mission = GetWorld()->GetAuthGameMode<ACityCombatGameMode>();
    if (Mech)
    {
        DrawDamage(Mech);
        if (Mech->GetZoomLevel() > 0) DrawScope(Mech);
        DrawEnemyMarkers();
        DrawReticle(Mech);
        DrawLock(Mech);
        DrawWeapons(Mech);
    }
    DrawMission(Mission);
    DrawControls(Mech);
    DrawRadar();
    DrawOverlay(Mission);
}
void ACombatHUD::DrawMission(const ACityCombatGameMode* Mission)
{
    if (!Mission) return;
    Box(28, 26, 300, 74, Ink);
    Box(28, 26, 4, 74, Accent);
    Label(TEXT("市街区の敵機をすべて撃破せよ"), 46, 34, 17, Paper);
    const int32 Seconds = static_cast<int32>(Mission->GetElapsedSeconds());
    Label(FString::Printf(TEXT("残存  %d"), Mission->GetEnemiesRemaining()), 46, 66, 18, Accent);
    Label(FString::Printf(TEXT("%02d:%02d"), Seconds / 60, Seconds % 60), 308, 66, 18, Muted, 1.f);
}
void ACombatHUD::DrawControls(const ARollerMech* Mech)
{
    struct FRow { const TCHAR* Keys[2]; float KeyWidth; const TCHAR* Action; };
    static const FRow Keyboard[] = {
        {{TEXT("W A S D"), nullptr}, 66, TEXT("移動")},
        {{TEXT("Shift"), nullptr}, 66, TEXT("ローラーダッシュ")},
        {{TEXT("Q"), TEXT("E")}, 31, TEXT("ターンピック（長押しで反転）")},
        {{TEXT("Space"), nullptr}, 66, TEXT("敵を追尾（ホイールで切替）")},
        {{TEXT("左クリック"), nullptr}, 66, TEXT("マシンガン")},
        {{TEXT("右クリック"), nullptr}, 66, TEXT("肩部ミサイル")},
        {{TEXT("F"), nullptr}, 66, TEXT("アームパンチ")},
        {{TEXT("中クリック"), nullptr}, 66, TEXT("望遠")},
        {{TEXT("R"), nullptr}, 66, TEXT("リロード")},
        {{TEXT("Esc"), nullptr}, 66, TEXT("ポーズ")},
    };
    static const FRow Gamepad[] = {
        {{TEXT("L"), TEXT("R")}, 31, TEXT("移動 / 視点（スティック）")},
        {{TEXT("LT"), nullptr}, 66, TEXT("ローラーダッシュ")},
        {{TEXT("LB"), TEXT("RB")}, 31, TEXT("ターンピック（長押しで反転）")},
        {{TEXT("R3"), nullptr}, 66, TEXT("敵を追尾（ターゲットアシスト）")},
        {{TEXT("RT"), nullptr}, 66, TEXT("マシンガン")},
        {{TEXT("B"), nullptr}, 66, TEXT("肩部ミサイル")},
        {{TEXT("X"), nullptr}, 66, TEXT("アームパンチ")},
        {{TEXT("A"), nullptr}, 66, TEXT("望遠")},
        {{TEXT("Y"), nullptr}, 66, TEXT("リロード")},
        {{TEXT("Menu"), nullptr}, 66, TEXT("ポーズ")},
    };
    static_assert(UE_ARRAY_COUNT(Keyboard) == UE_ARRAY_COUNT(Gamepad));
    constexpr int32 RowCount = UE_ARRAY_COUNT(Keyboard);
    const FRow* Rows = IsUsingGamepad() ? Gamepad : Keyboard;
    constexpr float RowHeight = 25.f;
    const float Top = Height() - 28 - RowCount * RowHeight - 14;
    Box(28, Top, 336, RowCount * RowHeight + 14, Ink);
    for (int32 I = 0; I < RowCount; ++I)
    {
        const float Y = Top + 9 + I * RowHeight;
        const bool bActive = Mech && ((I == 1 && Mech->IsDashing()) || (I == 2 && Mech->IsPicking()) || (I == 3 && Mech->IsTargetAssistOn()) || (I == 6 && Mech->IsPunching()) || (I == 7 && Mech->GetZoomLevel() > 0));
        KeyCap(Rows[I].Keys[0], 40, Y, Rows[I].KeyWidth);
        if (Rows[I].Keys[1]) KeyCap(Rows[I].Keys[1], 75, Y, Rows[I].KeyWidth);
        Label(Rows[I].Action, 118, Y + 1, 15, bActive ? Accent : Paper);
    }
}
void ACombatHUD::DrawWeapons(const ARollerMech* Mech)
{
    const float X = Width() - 328;
    const float Y = Height() - 178;
    const float Fraction = Mech->GetHealthFraction();
    Box(X, Y, 300, 150, Ink);
    Label(TEXT("装甲"), X + 16, Y + 10, 14, Muted);
    Label(FString::FromInt(FMath::CeilToInt(Fraction * 100)), X + 284, Y + 8, 17, Paper, 1.f);
    Box(X + 16, Y + 33, 268, 7, Muted.CopyWithNewOpacity(.25f));
    Box(X + 16, Y + 33, 268 * Fraction, 7, Fraction > .3f ? Green : Danger);
    Label(TEXT("機銃"), X + 16, Y + 56, 14, Muted);
    if (Mech->IsReloading()) Label(TEXT("装填中"), X + 284, Y + 49, 24, Accent, 1.f);
    else Label(FString::Printf(TEXT("%d / %d"), Mech->GetAmmo(), CombatRules::MagazineSize), X + 284, Y + 47, 26, Mech->GetAmmo() > 12 ? Paper : Accent, 1.f);
    const float Cooldown = Mech->GetMissileCooldown();
    Label(TEXT("ミサイル"), X + 16, Y + 88, 14, Muted);
    for (int32 Tube = 0; Tube < 4; ++Tube)
    {
        const float Ready = FMath::Clamp((5.f - Cooldown) / 5.f * 4.f - Tube, 0.f, 1.f);
        Box(X + 172 + Tube * 29, Y + 93, 25, 10, Muted.CopyWithNewOpacity(.25f));
        Box(X + 172 + Tube * 29, Y + 93, 25 * Ready, 10, Cooldown <= 0.f ? Accent : Muted);
    }
    Label(Mech->IsDashing() ? TEXT("ローラー") : TEXT("歩行"), X + 16, Y + 119, 14, Mech->IsDashing() ? Green : Muted);
    Label(FString::Printf(TEXT("%d km/h"), FMath::RoundToInt(Mech->GetVelocity().Size2D() * .036f)), X + 284, Y + 116, 17, Paper, 1.f);
}
void ACombatHUD::DrawReticle(const ARollerMech* Mech)
{
    if (!Mech->IsAlive()) return;
    const float X = Width() / 2;
    const float Y = Height() / 2;
    const float Gap = Mech->IsDashing() ? 16.f : 9.f;
    Box(X - Gap - 12, Y - 1, 12, 2, Paper);
    Box(X + Gap, Y - 1, 12, 2, Paper);
    Box(X - 1, Y - Gap - 12, 2, 12, Paper);
    Box(X - 1, Y + Gap, 2, 12, Paper);
    Box(X - 1.5f, Y - 1.5f, 3, 3, Accent);
    if (Mech->GetHitMarkerTime() <= 0.f) return;
    for (const float SideX : {-1.f, 1.f})
        for (const float SideY : {-1.f, 1.f})
            DrawLine((X + SideX * 7) * Unit, (Y + SideY * 7) * Unit, (X + SideX * 16) * Unit, (Y + SideY * 16) * Unit, Danger, 2.5f * Unit);
}
void ACombatHUD::DrawScope(const ARollerMech* Mech)
{
    const float W = Width();
    const float H = Height();
    const FLinearColor Shade(0.f, .012f, .008f, .8f);
    Box(0, 0, W, 105, Shade);
    Box(0, H - 105, W, 105, Shade);
    Box(0, 105, 200, H - 210, Shade);
    Box(W - 200, 105, 200, H - 210, Shade);
    const FLinearColor Line = Green.CopyWithNewOpacity(.55f);
    Box(200, 105, W - 400, 1.5f, Line);
    Box(200, H - 106.5f, W - 400, 1.5f, Line);
    for (int32 Tick = -5; Tick <= 5; ++Tick)
    {
        Box(W / 2 + Tick * 60, H / 2 + (Tick ? 60 : 50), 1.5f, Tick % 5 ? 7 : 13, Line);
        Box(210, H / 2 + Tick * 45, Tick % 5 ? 8 : 16, 1.5f, Line);
    }
    Label(FString::Printf(TEXT("x%.1f"), CombatRules::ZoomFactor(Mech->GetZoomLevel())), W / 2 + 90, H / 2 + 88, 20, Green);
    Label(FString::Printf(TEXT("%d m"), FMath::RoundToInt(Mech->GetAimDistance() / 100.f)), W / 2 - 90, H / 2 + 88, 20, Green, 1.f);
}
void ACombatHUD::DrawRadar()
{
    const APawn* Pawn = PlayerOwner->GetPawn();
    if (!Pawn) return;
    const float X = Width() - 188;
    Box(X, 26, 160, 160, Ink);
    Box(X + 79.5f, 34, 1, 144, Muted.CopyWithNewOpacity(.2f));
    Box(X + 8, 105.5f, 144, 1, Muted.CopyWithNewOpacity(.2f));
    Box(X + 77, 103, 6, 6, Green);
    for (TActorIterator<AEnemyMech> It(GetWorld()); It; ++It)
    {
        if (!It->IsAlive()) continue;
        const FVector Local = FRotator(0, PlayerOwner->GetControlRotation().Yaw, 0).UnrotateVector(It->GetActorLocation() - Pawn->GetActorLocation());
        FVector2D Point(Local.Y * .0085, -Local.X * .0085);
        if (Point.Size() > 72.0) Point = Point.GetSafeNormal() * 72.0;
        Box(X + 80 + Point.X - 2.5f, 106 + Point.Y - 2.5f, 5, 5, It->IsAlerted() ? Danger : Accent);
    }
}
void ACombatHUD::DrawEnemyMarkers()
{
    for (TActorIterator<AEnemyMech> It(GetWorld()); It; ++It)
    {
        if (!It->IsAlive() || !It->IsAlerted()) continue;
        const FVector Screen = Project(It->GetActorLocation() + FVector(0, 0, 250), true);
        if (Screen.Z <= 0.f) continue;
        const float X = Screen.X / Unit;
        const float Y = Screen.Y / Unit;
        if (It->GetAlertAge() < 1.2f) Label(TEXT("！"), X, Y - 42, 34, Danger, .5f);
        if (It->GetHealthFraction() >= 1.f) continue;
        Box(X - 28, Y, 56, 5, Ink);
        Box(X - 28, Y, 56 * It->GetHealthFraction(), 5, Danger);
    }
}
void ACombatHUD::DrawLock(const ARollerMech* Mech)
{
    const ARollerMech* Target = Mech->GetLockedMech();
    if (!Target) return;
    const FVector Center = Project(Target->GetActorLocation(), true);
    const FVector Top = Project(Target->GetActorLocation() + FVector(0, 0, 210), true);
    if (Center.Z <= 0.f || Top.Z <= 0.f) return;
    const float X = Center.X / Unit;
    const float Y = Center.Y / Unit;
    const float Half = FMath::Clamp(FMath::Abs(Center.Y - Top.Y) / Unit * 1.15f, 22.f, 190.f);
    const float Arm = Half * .35f;
    // Red while the view follows the target, orange for the automatic lock.
    const FLinearColor Color = Mech->IsTargetAssistOn() ? Danger : Accent;
    for (const float SideX : {-1.f, 1.f})
        for (const float SideY : {-1.f, 1.f})
        {
            Box(X + SideX * Half - (SideX > 0 ? Arm : 0.f), Y + SideY * Half - 1, Arm, 2, Color);
            Box(X + SideX * Half - 1, Y + SideY * Half - (SideY > 0 ? Arm : 0.f), 2, Arm, Color);
        }
    Label(FString::Printf(TEXT("%d m"), FMath::RoundToInt(Mech->GetDistanceTo(Target) / 100.f)), X + Half + 8, Y + Half - 14, 14, Color);
}
void ACombatHUD::DrawDamage(const ARollerMech* Mech)
{
    const float Low = Mech->IsAlive() && Mech->GetHealthFraction() < .3f ? .25f + .12f * FMath::Sin(GetWorld()->GetTimeSeconds() * 6.f) : 0.f;
    const float Strength = FMath::Max(Mech->GetDamageFlash() * .6f, Low);
    if (Strength <= .01f) return;
    for (int32 Ring = 0; Ring < 8; ++Ring)
    {
        const FLinearColor Color(.7f, .02f, .01f, Strength * FMath::Square(1.f - Ring / 8.f));
        const float T = 9.f;
        const float O = Ring * T;
        Box(O, O, Width() - 2 * O, T, Color);
        Box(O, Height() - O - T, Width() - 2 * O, T, Color);
        Box(O, O + T, T, Height() - 2 * (O + T), Color);
        Box(Width() - O - T, O + T, T, Height() - 2 * (O + T), Color);
    }
}
void ACombatHUD::DrawOverlay(const ACityCombatGameMode* Mission)
{
    if (!Mission) return;
    const bool bPaused = UGameplayStatics::IsGamePaused(this);
    if (Mission->IsMissionActive() && !bPaused) return;
    const float Y = Height() / 2 - 85;
    Box(0, Y, Width(), 150, FLinearColor(0.f, 0.f, 0.f, .75f));
    const bool bWon = Mission->HasWon();
    const FString Title = bPaused ? TEXT("一時停止") : (bWon ? TEXT("任務完了") : TEXT("機体大破"));
    Label(Title, Width() / 2, Y + 24, 46, bPaused ? Paper : (bWon ? Green : Danger), .5f);
    Label(IsUsingGamepad() ? (bPaused ? TEXT("Menu  再開      View  最初からやり直す") : TEXT("Menu  再出撃"))
        : (bPaused ? TEXT("Esc  再開      Enter  最初からやり直す") : TEXT("Enter  再出撃")), Width() / 2, Y + 100, 18, Paper, .5f);
}
