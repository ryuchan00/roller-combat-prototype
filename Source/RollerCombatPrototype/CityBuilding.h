#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CityBuilding.generated.h"
class UBoxComponent;

UENUM()
enum class EBuildingKit : uint8 { BrickBlock, LimestoneTower, StoneTower };

/** Assembles a building from City Sample modular facade kits. Editable in the level. */
UCLASS()
class ROLLERCOMBATPROTOTYPE_API ACityBuilding : public AActor
{
    GENERATED_BODY()
public:
    ACityBuilding();
    virtual void OnConstruction(const FTransform& Transform) override;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building") EBuildingKit Kit = EBuildingKit::BrickBlock;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building", meta = (ClampMin = 1, ClampMax = 20)) int32 WallsX = 8;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building", meta = (ClampMin = 1, ClampMax = 20)) int32 WallsY = 10;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building", meta = (ClampMin = 1, ClampMax = 20)) int32 RepeatedFloors = 3;
private:
    UPROPERTY(VisibleAnywhere, Category = "Building") TObjectPtr<UBoxComponent> Blocker;
    class UInstancedStaticMeshComponent* AddMesh(const FString& Path);
};
