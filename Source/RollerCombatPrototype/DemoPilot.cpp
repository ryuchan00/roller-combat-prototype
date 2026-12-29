#include "DemoPilot.h"
#include "CityCombatGameMode.h"
#include "EnemyMech.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

UDemoPilot::UDemoPilot() { PrimaryComponentTick.bCanEverTick = true; }

void UDemoPilot::Press(FKey Key, bool bDown)
{
    if (Held.FindRef(Key) == bDown) return;
    Held.Add(Key, bDown);
    CastChecked<APlayerController>(GetOwner())->InputKey(FInputKeyParams(Key, bDown ? IE_Pressed : IE_Released, bDown ? 1.0 : 0.0, false));
}
void UDemoPilot::Shot(const TCHAR* Name)
{
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Demo") / Name, true, false);
}
void UDemoPilot::Report(const TCHAR* Label) const
{
    const auto* Mech = Cast<ARollerMech>(CastChecked<APlayerController>(GetOwner())->GetPawn());
    const auto* Mode = GetWorld()->GetAuthGameMode<ACityCombatGameMode>();
    if (!Mech || !Mode) return;
    int32 Alerted = 0;
    for (TActorIterator<AEnemyMech> It(GetWorld()); It; ++It) Alerted += It->IsAlive() && It->IsAlerted();
    UE_LOG(LogTemp, Display, TEXT("DEMO %5.1fs %-10s pos=%s speed=%.0f yaw=%.0f hp=%.2f ammo=%d missile=%.1f zoom=%d lock=%s assist=%d enemies=%d alerted=%d fps=%.0f"),
        Clock, Label, *Mech->GetActorLocation().ToCompactString(), Mech->GetVelocity().Size2D(), Mech->GetActorRotation().Yaw, Mech->GetHealthFraction(),
        Mech->GetAmmo(), Mech->GetMissileCooldown(), Mech->GetZoomLevel(), *GetNameSafe(Mech->GetLockedMech()), Mech->IsTargetAssistOn(), Mode->GetEnemiesRemaining(), Alerted, 1.f / FMath::Max(.001f, FApp::GetDeltaTime()));
}
void UDemoPilot::HuntEnemies()
{
    auto* Owner = CastChecked<APlayerController>(GetOwner());
    const auto* Mech = Cast<ARollerMech>(Owner->GetPawn());
    if (!Mech) return;
    const AEnemyMech* Nearest = nullptr;
    for (TActorIterator<AEnemyMech> It(GetWorld()); It; ++It)
        if (It->IsAlive() && (!Nearest || Mech->GetDistanceTo(*It) < Mech->GetDistanceTo(Nearest))) Nearest = *It;
    if (!Nearest) return;
    FHitResult Hit;
    FCollisionQueryParams Params(NAME_None, false, Mech);
    const FVector Eye = Mech->GetActorLocation() + FVector(0, 0, 130);
    const FVector Target = Nearest->GetActorLocation();
    const bool bClear = !GetWorld()->LineTraceSingleByChannel(Hit, Eye, Target, ECC_Visibility, Params) || Hit.GetActor() == Nearest;
    FVector Goal = Target;
    const FVector Here = Mech->GetActorLocation();
    if (bClear) bHasWaypoint = false;
    else
    {
        // Walk crossing to crossing on the 3x3 street grid, then straight at the target from the last one.
        const auto Crossing = [](const FVector& At) { return FIntPoint(FMath::Clamp(FMath::RoundToInt(At.X / 5750.0), -1, 1), FMath::Clamp(FMath::RoundToInt(At.Y / 6400.0), -1, 1)); };
        const FIntPoint Last = Crossing(Target);
        if (!bHasWaypoint) Waypoint = Crossing(Here);
        bHasWaypoint = true;
        Goal = FVector(Waypoint.X * 5750.0, Waypoint.Y * 6400.0, Here.Z);
        if (FVector::Dist2D(Here, Goal) < 900.0 && Waypoint != Last)
        {
            if (Waypoint.X != Last.X) Waypoint.X += FMath::Sign(Last.X - Waypoint.X);
            else Waypoint.Y += FMath::Sign(Last.Y - Waypoint.Y);
        }
        else if (FVector::Dist2D(Here, Goal) < 900.0) Goal = Target;
    }
    FVector View;
    FRotator Look;
    Owner->GetPlayerViewPoint(View, Look);
    const FRotator Aim = bClear ? (Target - View).Rotation() : FRotator(-3.f, (Goal - Mech->GetActorLocation()).Rotation().Yaw, 0.f);
    const bool bLocked = Mech->GetLockedMech() != nullptr;
    Press(EKeys::Gamepad_RightThumbstick, bClear && bLocked && !Mech->IsTargetAssistOn() && FMath::Fmod(Clock, .4f) < .2f);
    if (!bLocked || !Mech->IsTargetAssistOn()) Owner->SetControlRotation(FMath::RInterpTo(Owner->GetControlRotation(), Aim, GetWorld()->GetDeltaSeconds(), 9.f));
    const float Distance = Mech->GetDistanceTo(Nearest);
    Press(EKeys::W, !bClear || Distance > 1500.f);
    Press(EKeys::D, bClear && FMath::Fmod(Clock, 4.f) < 2.f);
    Press(EKeys::A, bClear && FMath::Fmod(Clock, 4.f) >= 2.f);
    Press(EKeys::LeftShift, bClear || FVector::Dist2D(Here, Goal) > 2200.0);
    // Hold fire up close so the punch, not the gun, decides those fights.
    const bool bShoot = bClear && Distance > 2600.f;
    Press(EKeys::LeftMouseButton, bShoot);
    Press(EKeys::RightMouseButton, bShoot && FMath::Fmod(Clock, 1.f) < .5f);
    Press(EKeys::Gamepad_FaceButton_Left, bLocked && Distance < 2000.f && FMath::Fmod(Clock, .4f) < .2f);
}
void UDemoPilot::TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* Function)
{
    Super::TickComponent(Dt, TickType, Function);
    auto* Owner = CastChecked<APlayerController>(GetOwner());
    if (Clock == 0.f)
    {
        // Ignore the real mouse so runs are repeatable.
        Owner->SetIgnoreLookInput(true);
        Owner->SetControlRotation(Owner->GetPawn() ? Owner->GetPawn()->GetActorRotation() : FRotator::ZeroRotator);
    }
    Clock += Dt;
    float MaxSeconds = 150.f;
    FParse::Value(FCommandLine::Get(), TEXT("DemoSeconds="), MaxSeconds);
    struct FStep { float Time; TFunction<void()> Run; };
    const FStep Steps[] = {
        {3.f, [&] { UE_LOG(LogTemp, Display, TEXT("DEMO world started")); Report(TEXT("start")); Shot(TEXT("01_start.png")); }},
        {3.5f, [&] { Press(EKeys::W, true); }},
        {4.6f, [&] { Report(TEXT("walk")); Shot(TEXT("02_walk.png")); Press(EKeys::LeftShift, true); }},
        {5.8f, [&] { Report(TEXT("dash")); Shot(TEXT("03_dash.png")); Press(EKeys::E, true); }},
        {6.0f, [&] { Shot(TEXT("04_pick.png")); }},
        {6.45f, [&] { Press(EKeys::E, false); Report(TEXT("pick180")); }},
        {7.2f, [&] { Press(EKeys::Q, true); }},
        {7.85f, [&] { Press(EKeys::Q, false); Report(TEXT("pick-back")); Press(EKeys::LeftShift, false); Press(EKeys::W, false); }},
        {8.4f, [&] { Report(TEXT("coast")); }},
        {10.f, [&] { Press(EKeys::F, true); }},
        {10.1f, [&] { Press(EKeys::F, false); Shot(TEXT("05_punch.png")); }},
        {10.8f, [&] { Press(EKeys::MiddleMouseButton, true); Press(EKeys::MiddleMouseButton, false); }},
        {11.6f, [&] { Report(TEXT("zoom")); Shot(TEXT("06_zoom.png")); }},
        {11.8f, [&] { Press(EKeys::MiddleMouseButton, true); Press(EKeys::MiddleMouseButton, false); }},
        {12.0f, [&] { Press(EKeys::MiddleMouseButton, true); Press(EKeys::MiddleMouseButton, false); }},
        {12.5f, [&] { Press(EKeys::LeftMouseButton, true); Press(EKeys::RightMouseButton, true); }},
        {12.62f, [&] { Report(TEXT("weapons")); Shot(TEXT("07_weapons.png")); Press(EKeys::RightMouseButton, false); }},
        {13.2f, [&] { Press(EKeys::LeftMouseButton, false); }},
        {13.4f, [&] { Press(EKeys::R, true); Press(EKeys::R, false); }},
        {15.4f, [&] { Report(TEXT("reloaded")); }},
    };
    // Push the right stick through the real input path for half a second and measure how far the view turns.
    const bool bStick = Clock > 8.6f && Clock < 9.1f;
    if (bStick)
    {
        if (StickStart.IsZero()) StickStart = Owner->GetControlRotation();
        Owner->ResetIgnoreLookInput();
        Owner->InputKey(FInputKeyParams(EKeys::Gamepad_RightX, 1.0, Dt, 1, true));
        Owner->InputKey(FInputKeyParams(EKeys::Gamepad_RightY, .8, Dt, 1, true));
    }
    else if (!StickStart.IsZero())
    {
        const FRotator Turned = (Owner->GetControlRotation() - StickStart).GetNormalized();
        UE_LOG(LogTemp, Display, TEXT("DEMO stick turned view yaw=%.1f pitch=%.1f"), Turned.Yaw, Turned.Pitch);
        Owner->SetControlRotation(StickStart);
        StickStart = FRotator::ZeroRotator;
        Owner->SetIgnoreLookInput(true);
    }
    while (Step < UE_ARRAY_COUNT(Steps) && Clock >= Steps[Step].Time) Steps[Step++].Run();
    if (Step < UE_ARRAY_COUNT(Steps)) return;
    HuntEnemies();
    // Capture the first few punches as they fire, since they are over in a blink.
    const auto* Mech = Cast<ARollerMech>(Owner->GetPawn());
    if (Mech && Mech->IsPunchFiring() && PunchShots < 6 && Clock - LastPunchShot > .5f)
    {
        LastPunchShot = Clock;
        Shot(*FString::Printf(TEXT("punch_%d.png"), PunchShots++));
    }
    const auto* Mode = GetWorld()->GetAuthGameMode<ACityCombatGameMode>();
    const bool bOver = !Mode->IsMissionActive();
    if (Clock - LastReport > 2.3f)
    {
        LastReport = Clock;
        Report(bOver ? TEXT("over") : TEXT("hunt"));
        Shot(*FString::Printf(TEXT("hunt_%03d.png"), FMath::RoundToInt(Clock)));
        // Redeploy once so the restart path is exercised too.
        static bool bRestarted = false;
        if (bOver && !bRestarted)
        {
            bRestarted = true;
            Press(EKeys::Gamepad_Special_Right, true);
        }
        else if (bOver || Clock > MaxSeconds) FPlatformMisc::RequestExit(false);
    }
}
