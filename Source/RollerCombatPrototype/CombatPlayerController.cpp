#include "CombatPlayerController.h"
#include "CityCombatGameMode.h"
#include "DemoPilot.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerInput.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"

void ACombatPlayerController::BeginPlay()
{
    Super::BeginPlay();
    GAreScreenMessagesEnabled = false;
    SetInputMode(FInputModeGameOnly());
    bShowMouseCursor = false;
    if (PlayerCameraManager)
    {
        PlayerCameraManager->ViewPitchMin = -65.f;
        PlayerCameraManager->ViewPitchMax = 30.f;
    }
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("CombatDemo"))) NewObject<UDemoPilot>(this)->RegisterComponent();
#endif
}

void ACombatPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindAction("Restart", IE_Pressed, this, &ACombatPlayerController::RestartMission).bExecuteWhenPaused = true;
    InputComponent->BindAction("Pause", IE_Pressed, this, &ACombatPlayerController::TogglePause).bExecuteWhenPaused = true;
}

void ACombatPlayerController::RestartMission()
{
    SetPause(false);
    UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}

bool ACombatPlayerController::InputKey(const FInputKeyParams& Params)
{
    // Ignore stick drift and tiny mouse noise when deciding which device is active.
    const bool bWasGamepad = bUsingGamepad;
    if (Params.Key.IsGamepadKey()) bUsingGamepad |= !Params.Key.IsAnalog() || FMath::Abs(Params.Delta.X) > .4;
    else if (!Params.Key.IsAnalog() || FMath::Abs(Params.Delta.X) > 3.0) bUsingGamepad = false;
    if (bUsingGamepad != bWasGamepad) UE_LOG(LogTemp, Log, TEXT("Input device is now %s (%s %.2f)"), bUsingGamepad ? TEXT("gamepad") : TEXT("keyboard"), *Params.Key.ToString(), Params.Delta.X);
    return Super::InputKey(Params);
}
void ACombatPlayerController::TogglePause()
{
    const auto* Mission = GetWorld()->GetAuthGameMode<ACityCombatGameMode>();
    if (Mission && !Mission->IsMissionActive())
    {
        RestartMission();
        return;
    }
    SetPause(!IsPaused());
}
