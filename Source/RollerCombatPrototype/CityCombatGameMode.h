#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CityCombatGameMode.generated.h"
class AEnemyMech;

UCLASS()
class ROLLERCOMBATPROTOTYPE_API ACityCombatGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACityCombatGameMode();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    bool IsMissionActive() const { return bMissionActive; }
    bool HasWon() const { return bWon; }
    int32 GetEnemiesRemaining() const;
    float GetElapsedSeconds() const { return ElapsedSeconds; }
private:
    void EndMission(bool bVictory);
    UPROPERTY() TArray<TObjectPtr<AEnemyMech>> Enemies;
    bool bMissionActive = true;
    bool bWon = false;
    float ElapsedSeconds = 0.f;
};
