#include "MechMissile.h"
#include "CombatRules.h"
#include "MechFx.h"
#include "RollerMech.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr float BlastDamage = 48.f;
constexpr float BlastMinimum = 10.f;
constexpr float BlastInner = 150.f;
constexpr float BlastOuter = 520.f;
constexpr float TurnDegrees = 75.f;
}

AMechMissile::AMechMissile()
{
    PrimaryActorTick.bCanEverTick = true;
    Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
    RootComponent = Collision;
    Collision->InitSphereRadius(14.f);
    Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
    Collision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Ignore);
    Collision->OnComponentHit.AddDynamic(this, &AMechMissile::OnHit);
    UStaticMeshComponent* Shell = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shell"));
    Shell->SetupAttachment(Collision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Shell->SetStaticMesh(Mesh.Object);
    Shell->SetRelativeRotation(FRotator(90, 0, 0));
    Shell->SetRelativeScale3D(FVector(.13f, .13f, .7f));
    Shell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    UPointLightComponent* Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
    Glow->SetupAttachment(Collision);
    Glow->SetRelativeLocation(FVector(-45, 0, 0));
    Glow->SetLightColor(FLinearColor(1.f, .5f, .15f));
    Glow->SetIntensity(9000.f);
    Glow->SetAttenuationRadius(700.f);
    Glow->SetCastShadows(false);
    Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
    Movement->UpdatedComponent = Collision;
    Movement->InitialSpeed = 2600.f;
    Movement->MaxSpeed = 6500.f;
    Movement->ProjectileGravityScale = 0.f;
    Movement->bRotationFollowsVelocity = true;
    InitialLifeSpan = 7.f;
}
void AMechMissile::BeginPlay()
{
    Super::BeginPlay();
    if (GetInstigator()) Collision->IgnoreActorWhenMoving(GetInstigator(), true);
}
void AMechMissile::Guide(const FVector& Point, ARollerMech* Target)
{
    AimPoint = Point;
    Tracked = Target;
    bGuided = true;
}
void AMechMissile::Tick(float Dt)
{
    Super::Tick(Dt);
    if (Tracked.IsValid() && Tracked->IsAlive()) AimPoint = Tracked->GetActorLocation();
    const FVector ToAim = AimPoint - GetActorLocation();
    FVector Direction = Movement->Velocity.GetSafeNormal();
    // Stop steering once the aim point is behind, so a miss flies on instead of orbiting.
    if (bGuided && FVector::DotProduct(ToAim, Direction) <= 0.f) bGuided = false;
    if (bGuided) Direction = FMath::VInterpNormalRotationTo(Direction, ToAim.GetSafeNormal(), Dt, TurnDegrees);
    Movement->Velocity = Direction * FMath::Min(Movement->Velocity.Size() + 7000.f * Dt, Movement->MaxSpeed);
    TrailTime -= Dt;
    if (TrailTime > 0.f) return;
    TrailTime = .018f;
    if (UMechFx* Fx = GetWorld()->GetSubsystem<UMechFx>()) Fx->Burst(EMechFx::MissileTrail, GetActorLocation() - Direction * 45.f, (-Direction).Rotation());
}
void AMechMissile::OnHit(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, FVector, const FHitResult& Hit)
{
    if (Other != GetInstigator()) Explode(Hit.ImpactPoint + Hit.ImpactNormal * 15.f, Other);
}
void AMechMissile::Explode(const FVector& Center, AActor* Direct)
{
    if (bExploded) return;
    bExploded = true;
    for (TActorIterator<ARollerMech> It(GetWorld()); It; ++It)
    {
        ARollerMech* Mech = *It;
        if (Mech == GetInstigator() || !Mech->IsAlive()) continue;
        const float Distance = Mech == Direct ? 0.f : FVector::Dist(Center, Mech->GetActorLocation());
        const float Damage = CombatRules::BlastDamage(BlastDamage, BlastMinimum, Distance, BlastInner, BlastOuter);
        if (Damage <= 0.f) continue;
        FHitResult Cover;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(BlastCover), false, this);
        if (Mech != Direct && GetWorld()->LineTraceSingleByChannel(Cover, Center, Mech->GetActorLocation(), ECC_Visibility, Params)
            && Cover.GetActor() != Mech) continue;
        UGameplayStatics::ApplyDamage(Mech, Damage, GetInstigatorController(), this, nullptr);
    }
    if (UMechFx* Fx = GetWorld()->GetSubsystem<UMechFx>())
    {
        Fx->Burst(EMechFx::Explosion, Center, FRotator(90, 0, 0));
        Fx->Play(EMechSound::Explosion, Center, .9f, FMath::FRandRange(.9f, 1.1f));
    }
    if (auto* Player = Cast<ARollerMech>(UGameplayStatics::GetPlayerPawn(this, 0)))
        Player->AddShake(FMath::GetMappedRangeValueClamped(FVector2f(500.f, 5000.f), FVector2f(1.f, 0.f), float(FVector::Dist(Center, Player->GetActorLocation()))));
    Destroy();
}
