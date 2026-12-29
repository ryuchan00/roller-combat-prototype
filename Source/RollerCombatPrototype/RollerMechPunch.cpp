#include "RollerMech.h"
#include "MechFx.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

namespace
{
constexpr float AssistRange = 2400.f;
constexpr float AssistHalfAngle = 45.f;
constexpr float StrikeRange = 400.f;
constexpr float ReachRange = 560.f;
constexpr float LungeSpeed = 3600.f;
constexpr float LungeMaxTime = .75f;
constexpr float WindUpTime = .12f;
constexpr float PunchDuration = .6f;
constexpr float PunchHitTime = .035f;
}

void ARollerMech::Punch()
{
    if (!bCombatEnabled || !IsAlive() || PunchCooldown > 0.f || IsPunching() || IsPicking()) return;
    ARollerMech* Target = LockedMech.IsValid() ? LockedMech.Get() : FindLockTarget(nullptr, AssistHalfAngle);
    if (Target && (!Target->IsAlive() || GetDistanceTo(Target) > AssistRange)) Target = nullptr;
    PunchTarget = Target;
    LungeTime = 0.f;
}
void ARollerMech::UpdateLunge(float Dt)
{
    LungeTime += Dt;
    const ARollerMech* Target = PunchTarget.IsValid() && PunchTarget->IsAlive() ? PunchTarget.Get() : nullptr;
    const float Distance = Target ? GetDistanceTo(Target) : 0.f;
    if (Target)
    {
        RollerDirection = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
        SetActorRotation(FMath::RInterpTo(GetActorRotation(), RollerDirection.Rotation(), Dt, 16.f));
    }
    UCharacterMovementComponent* Move = GetCharacterMovement();
    const bool bClosing = Target && Distance > StrikeRange;
    if (bClosing)
    {
        RollerSpeed = CombatRules::ApproachSpeed(FMath::Max(RollerSpeed, 1200.f), LungeSpeed, 14000.f, Dt);
        Move->MaxWalkSpeed = LungeSpeed;
        // Never travel past the strike distance within one frame.
        const float Speed = FMath::Min(RollerSpeed, (Distance - StrikeRange * .8f) / FMath::Max(Dt, .001f));
        Move->Velocity = FVector(RollerDirection.X * Speed, RollerDirection.Y * Speed, Move->Velocity.Z);
    }
    if (LungeTime < WindUpTime || (bClosing && LungeTime < LungeMaxTime)) return;
    LungeTime = -1.f;
    FirePunch();
}
void ARollerMech::FirePunch()
{
    UE_LOG(LogTemp, Log, TEXT("Arm punch fired: target=%s distance=%.0f speed=%.0f"), *GetNameSafe(PunchTarget.Get()),
        PunchTarget.IsValid() ? GetDistanceTo(PunchTarget.Get()) : -1.f, RollerSpeed);
    PunchTime = 0.f;
    PunchCooldown = 1.1f;
    bPunchLanded = false;
    PunchPower = CombatRules::PunchDamage(RollerSpeed);
    RollerSpeed = FMath::Min(RollerSpeed, 900.f);
    // The propellant charge goes off at the elbow and its case is thrown clear.
    const FTransform Arm = PunchForearm->GetComponentTransform();
    Fx()->Burst(EMechFx::PunchCharge, Arm.TransformPosition(FVector(-20, 0, 40)), (GetActorUpVector() - GetActorForwardVector() * .6f).Rotation());
    Fx()->Play(EMechSound::Punch, GetActorLocation(), 1.3f, FMath::FRandRange(.95f, 1.03f));
    EjectCartridge(Arm.TransformPosition(FVector(5, -20, 55)));
    AddShake(.8f);
    Rumble(.8f, .18f);
}
void ARollerMech::EjectCartridge(const FVector& Location)
{
    AStaticMeshActor* Case = GetWorld()->SpawnActor<AStaticMeshActor>(Location, GetActorRotation() + FRotator(70, 0, 0));
    if (!Case) return;
    UStaticMeshComponent* Shell = Case->GetStaticMeshComponent();
    Shell->SetMobility(EComponentMobility::Movable);
    Shell->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder")));
    Shell->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_MechAccent")));
    Shell->SetWorldScale3D(FVector(.13f, .13f, .34f));
    Shell->SetCollisionProfileName(TEXT("PhysicsActor"));
    for (const ECollisionChannel Channel : {ECC_Pawn, ECC_Visibility, ECC_Camera}) Shell->SetCollisionResponseToChannel(Channel, ECR_Ignore);
    Shell->SetSimulatePhysics(true);
    Shell->SetPhysicsLinearVelocity(GetVelocity() * .5f - GetActorRightVector() * 380.f + FVector(0, 0, 520));
    Shell->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * 900.f);
    Case->SetLifeSpan(5.f);
}
void ARollerMech::UpdatePunch(float Dt)
{
    if (PunchTime < 0.f) return;
    PunchTime += Dt;
    if (!bPunchLanded && PunchTime >= PunchHitTime) LandPunch();
    if (PunchTime >= PunchDuration) PunchTime = -1.f;
}
void ARollerMech::LandPunch()
{
    bPunchLanded = true;
    const FVector Start = GetActorLocation() + FVector(0, 0, 20);
    TArray<ARollerMech*> Victims;
    if (PunchTarget.IsValid() && GetDistanceTo(PunchTarget.Get()) < ReachRange) Victims.Add(PunchTarget.Get());
    TArray<FHitResult> Hits;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(Punch), false, this);
    const FVector Forward = PunchTarget.IsValid() ? RollerDirection : FVector((LastAim - GetActorLocation()).GetSafeNormal2D());
    GetWorld()->SweepMultiByObjectType(Hits, Start, Start + Forward * 360.f, FQuat::Identity,
        FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(130.f), Params);
    for (const FHitResult& Hit : Hits)
        if (ARollerMech* Mech = Cast<ARollerMech>(Hit.GetActor())) Victims.AddUnique(Mech);
    PunchTarget = nullptr;
    for (ARollerMech* Victim : Victims)
    {
        if (!Victim->IsAlive() || Victim->bEnemy == bEnemy) continue;
        FHitResult Wall;
        if (GetWorld()->LineTraceSingleByChannel(Wall, Start, Victim->GetActorLocation(), ECC_Visibility, Params) && Wall.GetActor() != Victim) continue;
        const FVector Direction = (Victim->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
        const FVector Contact = Victim->GetActorLocation() - Direction * 95.f + FVector(0, 0, 45);
        Fx()->Burst(EMechFx::PunchHit, Contact, (Direction + FVector(0, 0, .2f)).Rotation());
        Fx()->Play(EMechSound::Explosion, Contact, .9f, 1.35f);
        AddShake(2.2f);
        Rumble(1.f, .3f);
        UE_LOG(LogTemp, Log, TEXT("Arm punch hit %s for %.0f"), *Victim->GetName(), PunchPower);
        UGameplayStatics::ApplyDamage(Victim, PunchPower, GetController(), this, nullptr);
        if (Victim->IsAlive()) Victim->LaunchCharacter(Direction * 2300.f + FVector(0, 0, 420), true, true);
        // A few frozen frames sell the weight. The timer runs on dilated time.
        UGameplayStatics::SetGlobalTimeDilation(this, .05f);
        FTimerHandle Handle;
        GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this] { UGameplayStatics::SetGlobalTimeDilation(this, 1.f); }), .0045f, false);
    }
}
