#include "RollerMech.h"
#include "MechFx.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"

ARollerMech::ARollerMech()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(100.f, 195.f);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    bUseControllerRotationYaw = false;
    UCharacterMovementComponent* Move = GetCharacterMovement();
    Move->bOrientRotationToMovement = false;
    Move->MaxWalkSpeed = CombatRules::WalkSpeed;
    Move->MaxStepHeight = 45.f;
    Move->GravityScale = 1.8f;
    Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    Boom->SetupAttachment(RootComponent);
    Boom->TargetArmLength = 880.f;
    Boom->bUsePawnControlRotation = true;
    Boom->bEnableCameraLag = true;
    Boom->CameraLagSpeed = 12.f;
    Boom->CameraLagMaxDistance = 220.f;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Boom);
    BuildVisuals();
}
void ARollerMech::BeginPlay()
{
    Super::BeginPlay();
    LastYaw = GetActorRotation().Yaw;
    LastAim = GetActorLocation() + GetActorForwardVector() * 2000.f;
    ApplyPaint();
}
void ARollerMech::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsAlive()) return;
    HitMarkerTime = FMath::Max(0.f, HitMarkerTime - Dt);
    DamageFlash = FMath::Max(0.f, DamageFlash - Dt * 2.f);
    if (!bEnemy)
    {
        if (bCombatEnabled) UpdateMovement(Dt);
        UpdateLock(Dt);
        UpdateAim();
        UpdateCamera(Dt);
    }
    UpdateWeapons(Dt);
    UpdateVisuals(Dt);
}
void ARollerMech::Rumble(float Strength, float Seconds)
{
    if (!CombatRules::bRumbleEnabled) return;
    if (auto* Player = Cast<APlayerController>(Controller)) Player->PlayDynamicForceFeedback(Strength, Seconds, true, true, true, true);
}
UMechFx* ARollerMech::Fx() const
{
    return GetWorld()->GetSubsystem<UMechFx>();
}
float ARollerMech::TakeDamage(float Damage, const FDamageEvent& Event, AController* InstigatorController, AActor* Causer)
{
    if (!bCombatEnabled || !IsAlive() || !FMath::IsFinite(Damage) || Damage <= 0.f) return 0.f;
    ARollerMech* Attacker = Cast<ARollerMech>(Causer);
    if (!Attacker && Causer) Attacker = Cast<ARollerMech>(Causer->GetInstigator());
    if (Attacker && Attacker != this && Attacker->bEnemy == bEnemy) return 0.f;
    const float Applied = FMath::Min(Health, Damage);
    Health -= Applied;
    DamageFlash = FMath::Min(1.f, DamageFlash + Applied / 40.f);
    AddShake(Applied / 30.f);
    Rumble(FMath::Min(1.f, .3f + Applied / 40.f), .12f);
    if (Attacker && !Attacker->bEnemy) Attacker->ConfirmHit();
    if (IsAlive()) OnDamaged(Attacker);
    else Die();
    return Applied;
}
void ARollerMech::SetCombatEnabled(bool bEnabled)
{
    bCombatEnabled = bEnabled;
    if (bEnabled) return;
    bFiring = bDash = false;
    MissilesQueued = 0;
    PickDirection = RollerSpeed = 0.f;
    LungeTime = PunchTime = -1.f;
    ZoomLevel = 0;
    GetCharacterMovement()->StopMovementImmediately();
}
void ARollerMech::Die()
{
    SetCombatEnabled(false);
    GetCharacterMovement()->DisableMovement();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Fx()->Burst(EMechFx::Explosion, GetActorLocation(), FRotator(90, 0, 0));
    Fx()->Burst(EMechFx::Explosion, GetActorLocation() + FVector(0, 0, 110), FRotator(90, 0, 0));
    Fx()->Burst(EMechFx::WreckSmoke, GetActorLocation() - FVector(0, 0, 90), FRotator(90, 0, 0));
    Fx()->Play(EMechSound::Explosion, GetActorLocation(), 1.4f, .75f);
    Collapse();
}
