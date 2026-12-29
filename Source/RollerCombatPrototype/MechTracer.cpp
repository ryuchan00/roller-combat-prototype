#include "MechTracer.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace { constexpr float TracerSpeed = 38000.f; }

AMechTracer::AMechTracer()
{
    PrimaryActorTick.bCanEverTick = true;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(TEXT("/Game/Materials/M_Tracer.M_Tracer"));
    UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Round"));
    RootComponent = Mesh;
    Mesh->SetStaticMesh(Cube.Object);
    Mesh->SetMaterial(0, Glow.Object);
    Mesh->SetRelativeScale3D(FVector(3.2f, .045f, .045f));
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);
    InitialLifeSpan = 1.f;
}
void AMechTracer::Fire(UWorld* World, const FVector& From, const FVector& To)
{
    const FVector Direction = (To - From).GetSafeNormal();
    if (!World || FVector::DistSquared(From, To) < FMath::Square(400.f)) return;
    if (AMechTracer* Tracer = World->SpawnActor<AMechTracer>(From + Direction * 160.f, Direction.Rotation()))
        Tracer->Destination = To;
}
void AMechTracer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float Step = TracerSpeed * DeltaSeconds;
    if (FVector::Dist(GetActorLocation(), Destination) <= Step + 160.f) Destroy();
    else AddActorWorldOffset(GetActorForwardVector() * Step);
}
