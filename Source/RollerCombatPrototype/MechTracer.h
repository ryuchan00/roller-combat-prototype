#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MechTracer.generated.h"

/** Cosmetic round that flies from the muzzle to a hitscan impact point. */
UCLASS()
class ROLLERCOMBATPROTOTYPE_API AMechTracer : public AActor
{
    GENERATED_BODY()
public:
    AMechTracer();
    virtual void Tick(float DeltaSeconds) override;
    static void Fire(UWorld* World, const FVector& From, const FVector& To);
private:
    FVector Destination = FVector::ZeroVector;
};
