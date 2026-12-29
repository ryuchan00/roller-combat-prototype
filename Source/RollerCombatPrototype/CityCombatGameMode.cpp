#include "CityCombatGameMode.h"
#include "CombatHUD.h"
#include "CombatPlayerController.h"
#include "EnemyMech.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

ACityCombatGameMode::ACityCombatGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultPawnClass = ARollerMech::StaticClass();
    HUDClass = ACombatHUD::StaticClass();
    PlayerControllerClass = ACombatPlayerController::StaticClass();
}
void ACityCombatGameMode::BeginPlay()
{
    Super::BeginPlay();
    for (TActorIterator<AEnemyMech> It(GetWorld()); It; ++It) Enemies.Add(*It);
    if (Enemies.IsEmpty()) UE_LOG(LogTemp, Warning, TEXT("No EnemyMech placed in this level; the mission cannot be won."));
}
int32 ACityCombatGameMode::GetEnemiesRemaining() const
{
    int32 Count = 0;
    for (const auto& Enemy : Enemies) if (IsValid(Enemy) && Enemy->IsAlive()) ++Count;
    return Count;
}
void ACityCombatGameMode::EndMission(bool bVictory)
{
    bMissionActive = false;
    bWon = bVictory;
    UE_LOG(LogTemp, Log, TEXT("Mission ended: %s"), bVictory ? TEXT("victory") : TEXT("defeat"));
    if (auto* Player = Cast<ARollerMech>(UGameplayStatics::GetPlayerPawn(this, 0))) Player->SetCombatEnabled(false);
    for (const auto& Enemy : Enemies) if (IsValid(Enemy)) Enemy->SetCombatEnabled(false);
}
void ACityCombatGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bMissionActive) return;
    ElapsedSeconds += DeltaSeconds;
    const auto* Player = Cast<ARollerMech>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (Player && !Player->IsAlive()) EndMission(false);
    else if (!Enemies.IsEmpty() && GetEnemiesRemaining() == 0) EndMission(true);
}
