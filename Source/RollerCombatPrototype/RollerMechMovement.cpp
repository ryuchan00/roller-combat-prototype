#include "RollerMech.h"
#include "MechFx.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
constexpr float DashAcceleration = 2100.f;
constexpr float CoastDeceleration = 1000.f;
constexpr float BrakeDeceleration = 3200.f;
constexpr float DashSteerDegrees = 80.f;
constexpr float StickYawDegrees = 145.f;
constexpr float StickPitchDegrees = 85.f;
// Flight-style: pushing the stick up looks down.
constexpr bool bInvertStickPitch = true;
}

void ARollerMech::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("MoveForward", this, &ARollerMech::MoveForward);
    Input->BindAxis("MoveRight", this, &ARollerMech::MoveRight);
    Input->BindAxis("Turn", this, &ARollerMech::Turn);
    Input->BindAxis("LookUp", this, &ARollerMech::LookUp);
    Input->BindAxis("StickTurn", this, &ARollerMech::StickTurn);
    Input->BindAxis("StickLookUp", this, &ARollerMech::StickLookUp);
    Input->BindAction("Dash", IE_Pressed, this, &ARollerMech::StartDash);
    Input->BindAction("Dash", IE_Released, this, &ARollerMech::StopDash);
    Input->BindAction("PickLeft", IE_Pressed, this, &ARollerMech::PickLeft);
    Input->BindAction("PickLeft", IE_Released, this, &ARollerMech::ReleasePick);
    Input->BindAction("PickRight", IE_Pressed, this, &ARollerMech::PickRight);
    Input->BindAction("PickRight", IE_Released, this, &ARollerMech::ReleasePick);
    Input->BindAction("Fire", IE_Pressed, this, &ARollerMech::StartFire);
    Input->BindAction("Fire", IE_Released, this, &ARollerMech::StopFire);
    Input->BindAction("Missile", IE_Pressed, this, &ARollerMech::FireSalvo);
    Input->BindAction("Reload", IE_Pressed, this, &ARollerMech::Reload);
    Input->BindAction("Punch", IE_Pressed, this, &ARollerMech::Punch);
    Input->BindAction("LockOn", IE_Pressed, this, &ARollerMech::ToggleAssist);
    Input->BindAction("SwitchLock", IE_Pressed, this, &ARollerMech::SwitchLock);
    Input->BindAction("Zoom", IE_Pressed, this, &ARollerMech::CycleZoom);
}
void ARollerMech::Turn(float V) { if (V != 0.f) NoteLookInput(); if (IsAlive()) AddControllerYawInput(V / CombatRules::ZoomFactor(ZoomLevel)); }
void ARollerMech::LookUp(float V) { if (V != 0.f) NoteLookInput(); if (IsAlive()) AddControllerPitchInput(V / CombatRules::ZoomFactor(ZoomLevel)); }
void ARollerMech::NoteLookInput()
{
    if (Controller && !Controller->IsLookInputIgnored()) LookIdleTime = 0.f;
}
void ARollerMech::StickTurn(float V)
{
    if (V == 0.f || !IsAlive()) return;
    NoteLookInput();
    // Squared response gives fine aim near the centre. Input is scaled by the controller's 2.5 yaw factor.
    AddControllerYawInput(V * FMath::Abs(V) * StickYawDegrees * GetWorld()->GetDeltaSeconds() / (2.5f * CombatRules::ZoomFactor(ZoomLevel)));
}
void ARollerMech::StickLookUp(float V)
{
    if (V == 0.f || !IsAlive()) return;
    NoteLookInput();
    AddControllerPitchInput((bInvertStickPitch ? V : -V) * FMath::Abs(V) * StickPitchDegrees * GetWorld()->GetDeltaSeconds() / (2.5f * CombatRules::ZoomFactor(ZoomLevel)));
}
void ARollerMech::CycleZoom()
{
    if (!bCombatEnabled || !IsAlive()) return;
    ZoomLevel = (ZoomLevel + 1) % 3;
    Fx()->Play(EMechSound::Zoom, GetActorLocation(), .6f, 1.f + ZoomLevel * .15f);
}
void ARollerMech::StartDash()
{
    if (!bCombatEnabled || !IsAlive()) return;
    bDash = true;
    if (RollerSpeed > CombatRules::WalkSpeed) return;
    const FVector Velocity = GetVelocity();
    RollerDirection = Velocity.SizeSquared2D() > 10000.f ? Velocity.GetSafeNormal2D() : GetActorForwardVector();
    RollerSpeed = FMath::Max(Velocity.Size2D(), 300.f);
}
void ARollerMech::StartPick(float Direction)
{
    if (!bCombatEnabled || !IsAlive() || PickCooldown > 0.f || IsPicking() || !GetCharacterMovement()->IsMovingOnGround()) return;
    PickDirection = Direction;
    PickTime = PickFxTime = 0.f;
    bPickHeld = true;
    if (RollerSpeed < 50.f) RollerDirection = GetActorForwardVector();
    Fx()->Play(EMechSound::Pick, GetActorLocation(), .9f, FMath::FRandRange(.94f, 1.06f));
    AddShake(.35f);
    Rumble(.5f, .15f);
}
void ARollerMech::UpdatePick(float Dt)
{
    PickCooldown = FMath::Max(0.f, PickCooldown - Dt);
    if (!IsPicking()) return;
    // View, body and travel direction swing together, so controls stay camera relative.
    const float Yaw = PickDirection * CombatRules::PickYawStep(PickTime, Dt);
    RollerDirection = RollerDirection.RotateAngleAxis(Yaw, FVector::UpVector);
    AddActorWorldRotation(FRotator(0.f, Yaw, 0.f));
    if (Controller) Controller->SetControlRotation(Controller->GetControlRotation() + FRotator(0.f, Yaw, 0.f));
    RollerSpeed = CombatRules::ApproachSpeed(RollerSpeed, RollerSpeed * .75f, 700.f, Dt);
    PickTime += Dt;
    PickFxTime -= Dt;
    if (PickFxTime <= 0.f)
    {
        PickFxTime = .025f;
        const FVector Tip = GetActorLocation() + GetActorRightVector() * PickDirection * 86.f - FVector(0, 0, 188);
        Fx()->Burst(EMechFx::PickSparks, Tip, (FVector(0, 0, .35f) - RollerDirection).Rotation());
    }
    if (!CombatRules::PickContinues(PickTime, bPickHeld))
    {
        PickDirection = 0.f;
        PickCooldown = .18f;
    }
}
void ARollerMech::UpdateRoller(const FVector& Desired, float Dt)
{
    UCharacterMovementComponent* Move = GetCharacterMovement();
    const float Actual = Move->Velocity.Size2D();
    if (RollerSpeed > 700.f && Actual < RollerSpeed * .5f)
    {
        AddShake(RollerSpeed / 2500.f);
        RollerSpeed = Actual;
    }
    const bool bReversing = !Desired.IsNearlyZero() && FVector::DotProduct(Desired.GetSafeNormal(), RollerDirection) < -.5f;
    if (bReversing && RollerSpeed < 250.f) RollerDirection = Desired.GetSafeNormal();
    const bool bBrake = bReversing && RollerSpeed >= 250.f;
    const float Rate = bBrake ? BrakeDeceleration : (bDash ? DashAcceleration : CoastDeceleration);
    RollerSpeed = CombatRules::ApproachSpeed(RollerSpeed, bDash && !bBrake ? CombatRules::DashSpeed : 0.f, Rate, Dt);
    if (!Desired.IsNearlyZero() && !bBrake && !IsPicking())
        RollerDirection = FMath::VInterpNormalRotationTo(RollerDirection, Desired.GetSafeNormal(), Dt, DashSteerDegrees);
    Move->MaxWalkSpeed = CombatRules::DashSpeed + 100.f;
    Move->GroundFriction = .3f;
    Move->BrakingDecelerationWalking = 100.f;
    if (Move->IsMovingOnGround()) Move->Velocity = FVector(RollerDirection.X * RollerSpeed, RollerDirection.Y * RollerSpeed, Move->Velocity.Z);
    if (IsPicking()) return;
    // Rolling away from the view keeps the chassis facing forward.
    const FVector View = FRotator(0.f, GetControlRotation().Yaw, 0.f).Vector();
    const FVector Facing = FVector::DotProduct(View, RollerDirection) < -.3f ? -RollerDirection : RollerDirection;
    SetActorRotation(FMath::RInterpTo(GetActorRotation(), Facing.Rotation(), Dt, 6.f));
}
void ARollerMech::UpdateMovement(float Dt)
{
    UCharacterMovementComponent* Move = GetCharacterMovement();
    const FRotator CameraYaw(0.f, GetControlRotation().Yaw, 0.f);
    const FVector Desired = (CameraYaw.Vector() * ForwardInput + FRotationMatrix(CameraYaw).GetUnitAxis(EAxis::Y) * RightInput).GetClampedToMaxSize(1.f);
    UpdatePick(Dt);
    if (LungeTime >= 0.f)
    {
        UpdateLunge(Dt);
        return;
    }
    if (bDash || RollerSpeed > CombatRules::WalkSpeed)
    {
        UpdateRoller(Desired, Dt);
        return;
    }
    RollerSpeed = 0.f;
    Move->MaxWalkSpeed = CombatRules::WalkSpeed;
    Move->GroundFriction = 5.f;
    Move->BrakingDecelerationWalking = 1600.f;
    if (IsPicking()) return;
    AddMovementInput(Desired);
    // Walking keeps the chassis square to the view, so strafing and backing up read clearly.
    if (!Desired.IsNearlyZero()) SetActorRotation(FMath::RInterpTo(GetActorRotation(), CameraYaw, Dt, 4.f));
}
