#pragma once
#include "CoreMinimal.h"
#include "RollerMech.h"
#include "EnemyMech.generated.h"

/** Stands watch until it sees the player, is hit, or a squadmate raises the alarm, then hunts. */
UCLASS()
class ROLLERCOMBATPROTOTYPE_API AEnemyMech : public ARollerMech
{
    GENERATED_BODY()
public:
    AEnemyMech();
    virtual void Tick(float DeltaSeconds) override;
    bool IsAlerted() const { return bAlerted; }
    float GetAlertAge() const { return AlertAge; }
    void Alert(const FVector& ThreatPosition, bool bCallSquad);
protected:
    virtual void BeginPlay() override;
    virtual void OnDamaged(AActor* Attacker) override;
private:
    bool HasSight(const ARollerMech* Target) const;
    void KeepWatch(const ARollerMech* Player, float DeltaSeconds);
    void Engage(const ARollerMech* Player, float DeltaSeconds);
    void Search(float DeltaSeconds);
    void Drive(const FVector& Direction, float Speed);
    void Face(const FVector& Point, float DeltaSeconds);
    bool bAlerted = false;
    float AlertAge = 0.f;
    float LostSightTime = 0.f;
    float BurstTime = 0.f;
    float StrafeTime = 0.f;
    float StrafeSide = 1.f;
    float HomeYaw = 0.f;
    float WatchPhase = 0.f;
    FVector LastSeenPosition = FVector::ZeroVector;
};
