#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DemoPilot.generated.h"

/** Dev-only check, enabled with -CombatDemo: presses the real keys, logs results and takes screenshots. */
UCLASS()
class ROLLERCOMBATPROTOTYPE_API UDemoPilot : public UActorComponent
{
    GENERATED_BODY()
public:
    UDemoPilot();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Function) override;
private:
    void Press(FKey Key, bool bDown);
    void Shot(const TCHAR* Name);
    void Report(const TCHAR* Step) const;
    void HuntEnemies();
    float Clock = 0.f;
    float LastReport = 0.f;
    int32 Step = 0;
    FIntPoint Waypoint = FIntPoint::ZeroValue;
    bool bHasWaypoint = false;
    int32 PunchShots = 0;
    FRotator StickStart = FRotator::ZeroRotator;
    float LastPunchShot = 0.f;
    TMap<FKey, bool> Held;
};
