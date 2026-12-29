#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MechMissile.generated.h"
class USphereComponent;
class UProjectileMovementComponent;
class ARollerMech;

UCLASS()
class ROLLERCOMBATPROTOTYPE_API AMechMissile : public AActor
{
    GENERATED_BODY()
public:
    AMechMissile();
    virtual void Tick(float DeltaSeconds) override;
    void Guide(const FVector& Point, ARollerMech* Target);
protected:
    virtual void BeginPlay() override;
private:
    UFUNCTION() void OnHit(UPrimitiveComponent* HitComponent, AActor* Other, UPrimitiveComponent* OtherComponent, FVector Impulse, const FHitResult& Hit);
    void Explode(const FVector& Center, AActor* Direct);
    UPROPERTY() TObjectPtr<USphereComponent> Collision;
    UPROPERTY() TObjectPtr<UProjectileMovementComponent> Movement;
    TWeakObjectPtr<ARollerMech> Tracked;
    FVector AimPoint = FVector::ZeroVector;
    float TrailTime = 0.f;
    bool bGuided = false;
    bool bExploded = false;
};
