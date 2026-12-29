#include "EnemyMech.h"
#include "AIController.h"
#include "CityCombatGameMode.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "PerceptionRules.h"

namespace
{
constexpr float DetectRange = 7000.f;
constexpr float DetectHalfAngle = 60.f;
constexpr float CloseSenseRange = 900.f;
constexpr float FireRange = 6500.f;
constexpr float PreferredRange = 2600.f;
constexpr float SquadCallRange = 3500.f;
constexpr float ReactionTime = .7f;
constexpr float SearchDuration = 14.f;
}

AEnemyMech::AEnemyMech()
{
    bEnemy = true;
    AIControllerClass = AAIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}
void AEnemyMech::BeginPlay()
{
    Super::BeginPlay();
    SetMaxHealth(110.f);
    HomeYaw = GetActorRotation().Yaw;
    WatchPhase = FMath::FRandRange(0.f, 2.f * PI);
    GetCharacterMovement()->MaxAcceleration = 1700.f;
    GetCharacterMovement()->BrakingDecelerationWalking = 1500.f;
    GetCharacterMovement()->GroundFriction = 2.f;
    if (!Controller) SpawnDefaultController();
}
void AEnemyMech::Alert(const FVector& ThreatPosition, bool bCallSquad)
{
    LastSeenPosition = ThreatPosition;
    LostSightTime = 0.f;
    if (bAlerted) return;
    bAlerted = true;
    AlertAge = 0.f;
    StrafeSide = FMath::RandBool() ? 1.f : -1.f;
    UE_LOG(LogTemp, Log, TEXT("%s noticed the player"), *GetName());
    if (!bCallSquad) return;
    for (TActorIterator<AEnemyMech> It(GetWorld()); It; ++It)
        if (*It != this && It->IsAlive() && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < SquadCallRange)
            It->Alert(ThreatPosition, false);
}
void AEnemyMech::OnDamaged(AActor* Attacker)
{
    if (Attacker) Alert(Attacker->GetActorLocation(), true);
}
bool AEnemyMech::HasSight(const ARollerMech* Target) const
{
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemySight), false, this);
    const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation() + FVector(0, 0, 130), Target->GetActorLocation(), ECC_Visibility, Params);
    return !bHit || Hit.GetActor() == Target;
}
void AEnemyMech::Face(const FVector& Point, float Dt)
{
    const FRotator Aim(0.f, (Point - GetActorLocation()).Rotation().Yaw, 0.f);
    SetActorRotation(FMath::RInterpTo(GetActorRotation(), Aim, Dt, 3.5f));
}
void AEnemyMech::Drive(const FVector& Wanted, float Speed)
{
    FVector Direction = Wanted.GetSafeNormal2D();
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemySteer), false, this);
    const FVector Start = GetActorLocation();
    if (GetWorld()->SweepSingleByChannel(Hit, Start, Start + Direction * 650.f, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(110.f), Params))
    {
        const FVector Tangent = FVector::CrossProduct(Hit.ImpactNormal, FVector::UpVector).GetSafeNormal2D();
        const float Dot = FVector::DotProduct(Tangent, Direction);
        if (FMath::Abs(Dot) < .2f) Direction = Tangent * StrafeSide;
        else Direction = Dot > 0.f ? Tangent : -Tangent;
        Direction = (Direction + Hit.ImpactNormal.GetSafeNormal2D() * .25f).GetSafeNormal();
    }
    GetCharacterMovement()->MaxWalkSpeed = Speed;
    AddMovementInput(Direction);
}
void AEnemyMech::KeepWatch(const ARollerMech* Player, float Dt)
{
    // Sweep the view from side to side so standing sentries still cover the street.
    WatchPhase += Dt * .5f;
    SetActorRotation(FRotator(0.f, HomeYaw + FMath::Sin(WatchPhase) * 40.f, 0.f));
    AimAt(GetActorLocation() + GetActorForwardVector() * 2000.f);
    const FVector Target = Player->GetActorLocation();
    const bool bInCone = MechPerception::InView(GetActorLocation(), GetActorForwardVector(), Target, DetectRange, DetectHalfAngle);
    const bool bClose = FVector::Dist2D(GetActorLocation(), Target) < CloseSenseRange;
    if ((bInCone || bClose) && MechPerception::CanDetect(true, HasSight(Player))) Alert(Target, true);
}
void AEnemyMech::Engage(const ARollerMech* Player, float Dt)
{
    LastSeenPosition = Player->GetActorLocation();
    LostSightTime = 0.f;
    const FVector ToPlayer = LastSeenPosition - GetActorLocation();
    const float Distance = ToPlayer.Size2D();
    AimAt(LastSeenPosition);
    Face(LastSeenPosition, Dt);

    // One second of fire, then a pause the player can punish.
    BurstTime += Dt;
    const float Cycle = FMath::Fmod(BurstTime, 2.3f);
    if (AlertAge > ReactionTime && Distance < FireRange && Cycle < 1.f)
        FireAt(LastSeenPosition + FVector(0, 0, 30), CombatRules::EnemySpreadDegrees(Player->GetVelocity().Size2D()));

    StrafeTime -= Dt;
    if (StrafeTime <= 0.f)
    {
        StrafeTime = FMath::FRandRange(1.4f, 2.8f);
        StrafeSide = -StrafeSide;
    }
    const FVector Toward = ToPlayer.GetSafeNormal2D();
    const FVector Sideways = FVector::CrossProduct(FVector::UpVector, Toward) * StrafeSide;
    const float Close = FMath::Clamp((Distance - PreferredRange) / 1200.f, -.8f, 1.5f);
    Drive(Sideways + Toward * Close, Distance > PreferredRange * 1.6f ? 1500.f : 850.f);
}
void AEnemyMech::Search(float Dt)
{
    LostSightTime += Dt;
    AimAt(LastSeenPosition);
    if (FVector::Dist2D(GetActorLocation(), LastSeenPosition) > 400.f)
    {
        Drive(LastSeenPosition - GetActorLocation(), 1500.f);
        Face(GetActorLocation() + GetVelocity(), Dt);
    }
    else AddActorWorldRotation(FRotator(0.f, 70.f * StrafeSide * Dt, 0.f));
    if (LostSightTime < SearchDuration) return;
    bAlerted = false;
    HomeYaw = GetActorRotation().Yaw;
    WatchPhase = 0.f;
}
void AEnemyMech::Tick(float Dt)
{
    Super::Tick(Dt);
    const auto* Mode = GetWorld()->GetAuthGameMode<ACityCombatGameMode>();
    const auto* Player = Cast<ARollerMech>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!IsAlive() || !Player || !Player->IsAlive() || !Mode || !Mode->IsMissionActive()) return;
    SetRollerSpeed(GetVelocity().Size2D());
    if (!bAlerted)
    {
        KeepWatch(Player, Dt);
        return;
    }
    AlertAge += Dt;
    if (HasSight(Player)) Engage(Player, Dt);
    else Search(Dt);
}
