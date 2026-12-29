#include "CityBuilding.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace
{
struct FFloor { int32 Level; float Height; const TCHAR* Wall; bool bRepeat; };
struct FKit { const TCHAR* Folder; const TCHAR* Code; float Corner; float Wall; TArray<FFloor> Floors; };

const FKit& GetKit(EBuildingKit Kit)
{
    static const FKit Brick{TEXT("SF/A"), TEXT("SFA"), 150.f, 325.f, {
        {1, 1275, TEXT("Wall_01"), false}, {2, 750, TEXT("Wall_01"), false}, {3, 1125, TEXT("Wall_01"), false},
        {4, 375, TEXT("Wall_01"), true}, {6, 375, TEXT("Wall_01"), false}, {7, 700, TEXT("Wall_01"), false},
        {8, 200, TEXT("Wall_01"), false}, {9, 214, TEXT("Wall_01"), false}}};
    static const FKit Limestone{TEXT("NY/H"), TEXT("NYH"), 75.f, 400.f, {
        {1, 575, TEXT("Wall_01"), false}, {2, 450, TEXT("Wall_01"), false}, {3, 400, TEXT("Wall_01"), false},
        {4, 375, TEXT("Wall_01"), false}, {5, 350, TEXT("Wall_01"), true}, {10, 350, TEXT("Wall_01"), false},
        {11, 300, TEXT("Wall_01"), false}, {12, 540, TEXT("Wall_02"), false}}};
    static const FKit Stone{TEXT("CH/D"), TEXT("CHD"), 200.f, 825.f, {
        {1, 800, TEXT("Wall_01"), false}, {2, 850, TEXT("Wall_01"), false}, {3, 925, TEXT("Wall_02"), false},
        {4, 550, TEXT("Wall_02"), true}, {5, 950, TEXT("Wall_02"), false}, {6, 725, TEXT("Wall_01"), false}}};
    return Kit == EBuildingKit::BrickBlock ? Brick : (Kit == EBuildingKit::LimestoneTower ? Limestone : Stone);
}
}

ACityBuilding::ACityBuilding()
{
    Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
    RootComponent = Blocker;
    Blocker->SetCollisionProfileName(TEXT("BlockAll"));
    Blocker->SetMobility(EComponentMobility::Static);
}

UInstancedStaticMeshComponent* ACityBuilding::AddMesh(const FString& Path)
{
    UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path);
    if (!Mesh)
    {
        UE_LOG(LogTemp, Warning, TEXT("Missing building part: %s"), *Path);
        return nullptr;
    }
    auto* Part = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transactional);
    Part->CreationMethod = EComponentCreationMethod::UserConstructionScript;
    Part->SetMobility(EComponentMobility::Static);
    Part->SetStaticMesh(Mesh);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetupAttachment(RootComponent);
    Part->RegisterComponent();
    return Part;
}

void ACityBuilding::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    const FKit& Spec = GetKit(Kit);
    const FVector2D Size(Spec.Corner * 2 + Spec.Wall * WallsX, Spec.Corner * 2 + Spec.Wall * WallsY);
    float Height = 0.f;
    for (const FFloor& Floor : Spec.Floors) Height += Floor.Height * (Floor.bRepeat ? RepeatedFloors : 1);
    Blocker->SetBoxExtent(FVector(Size / 2, Height));

    // Kit walls face +X and run toward -Y from their origin; corners sit on the outer corner.
    const FVector2D Corners[] = {{Size.X / 2, -Size.Y / 2}, {Size.X / 2, Size.Y / 2}, {-Size.X / 2, Size.Y / 2}, {-Size.X / 2, -Size.Y / 2}};
    float Z = 0.f;
    for (const FFloor& Floor : Spec.Floors)
    {
        const FString Base = FString::Printf(TEXT("/Game/Building/%s/Kit_Bldg_%s_L%d_A/Mesh/SM_BLDG_%s_L%d_A_"),
            Spec.Folder, Spec.Code, Floor.Level, Spec.Code, Floor.Level);
        auto* Walls = AddMesh(Base + Floor.Wall + TEXT("_N1"));
        auto* CornerParts = AddMesh(Base + TEXT("CornerEx_01_N1"));
        for (int32 Repeat = 0; Repeat < (Floor.bRepeat ? RepeatedFloors : 1); ++Repeat, Z += Floor.Height)
            for (int32 Side = 0; Side < 4; ++Side)
            {
                const FTransform SideTransform(FRotator(0, Side * 90.f, 0), FVector(Corners[Side], Z));
                if (CornerParts) CornerParts->AddInstance(SideTransform);
                if (!Walls) continue;
                for (int32 Index = 0; Index < (Side % 2 ? WallsX : WallsY); ++Index)
                    Walls->AddInstance(FTransform(FVector(0, Spec.Corner + Spec.Wall * (Index + 1), 0)) * SideTransform);
            }
    }
    if (auto* Roof = AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube")))
    {
        Roof->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Concrete")));
        Roof->AddInstance(FTransform(FQuat::Identity, FVector(0, 0, Height - 120.f), FVector((Size.X - 90) / 100, (Size.Y - 90) / 100, .3f)));
    }
}
