#include "RollerMech.h"
#include "MechFx.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
constexpr float ThighLength = 68.f;
constexpr float ShinLength = 64.f;
constexpr float BaseFov = 80.f;
const FVector FistRest(80.f, 0.f, 0.f);
const FVector GunRest(75.f, 0.f, -16.f);
const FVector PickRest(-10.f, 44.f, 32.f);
}

UStaticMeshComponent* ARollerMech::AddPart(const FString& Name, const TCHAR* MeshName, USceneComponent* Parent, const FVector& Position)
{
    UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(*Name);
    Part->SetupAttachment(Parent);
    Part->SetRelativeLocation(Position);
    const FString Path = FString::Printf(TEXT("/Game/Mech/SM_Mech_%s.SM_Mech_%s"), MeshName, MeshName);
    Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *Path));
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);
    Parts.Add(Part);
    return Part;
}
void ARollerMech::BuildVisuals()
{
    // Joint offsets match ASSEMBLY in Art/build_mech.py (UE's Y axis is mirrored).
    Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
    Body->SetupAttachment(RootComponent);
    Pelvis = AddPart(TEXT("Pelvis"), TEXT("Pelvis"), Body, FVector(0, 0, -17));
    Torso = AddPart(TEXT("Torso"), TEXT("Torso"), Body, FVector::ZeroVector);
    Head = AddPart(TEXT("Head"), TEXT("Head"), Torso, FVector(12, 0, 110));
    Scope = AddPart(TEXT("Scope"), TEXT("Scope"), Head, FVector(53, 12, 17));
    MissilePod = AddPart(TEXT("MissilePod"), TEXT("MissilePod"), Torso, FVector(-10, 62, 117));
    PunchArm = AddPart(TEXT("PunchArm"), TEXT("UpperArm"), Torso, FVector(0, -98, 81));
    GunArm = AddPart(TEXT("GunArm"), TEXT("UpperArm"), Torso, FVector(0, 98, 81));
    PunchForearm = AddPart(TEXT("PunchForearm"), TEXT("ForearmPunch"), PunchArm, FVector(0, 0, -62));
    Fist = AddPart(TEXT("Fist"), TEXT("Fist"), PunchForearm, FistRest);
    GunForearm = AddPart(TEXT("GunForearm"), TEXT("ForearmGun"), GunArm, FVector(0, 0, -62));
    Gun = AddPart(TEXT("Gun"), TEXT("Gun"), GunForearm, GunRest);
    for (const float Side : {-1.f, 1.f})
    {
        const TCHAR* Tag = Side < 0 ? TEXT("Left") : TEXT("Right");
        Thighs.Add(AddPart(FString(Tag) + TEXT("Thigh"), TEXT("Thigh"), Pelvis, FVector(0, Side * 42, -6)));
        Shins.Add(AddPart(FString(Tag) + TEXT("Shin"), TEXT("Shin"), Thighs.Last(), FVector(0, 0, -ThighLength)));
        Feet.Add(AddPart(FString(Tag) + TEXT("Foot"), TEXT("Foot"), Shins.Last(), FVector(0, 0, -ShinLength)));
        Wheels.Add(AddPart(FString(Tag) + TEXT("WheelFront"), TEXT("Wheel"), Feet.Last(), FVector(42, 0, -27)));
        Wheels.Add(AddPart(FString(Tag) + TEXT("WheelRear"), TEXT("Wheel"), Feet.Last(), FVector(-30, 0, -27)));
        Picks.Add(AddPart(FString(Tag) + TEXT("Pick"), TEXT("Pick"), Feet.Last(), PickRest * FVector(1, Side, 1)));
    }
    MuzzleLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleLight"));
    MuzzleLight->SetupAttachment(Gun, NAME_None);
    MuzzleLight->SetRelativeLocation(FVector(185, 0, 10));
    MuzzleLight->SetLightColor(FLinearColor(1.f, .62f, .25f));
    MuzzleLight->SetAttenuationRadius(1100.f);
    MuzzleLight->SetCastShadows(false);
    MuzzleLight->SetIntensity(0.f);
    RollerAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("RollerAudio"));
    RollerAudio->SetupAttachment(RootComponent);
    RollerAudio->bAutoActivate = false;
}
void ARollerMech::ApplyPaint()
{
    const FLinearColor Armor = bEnemy ? FLinearColor(.13f, .17f, .24f) : FLinearColor(.36f, .29f, .18f);
    const FLinearColor Accent = bEnemy ? FLinearColor(.55f, .02f, .02f) : FLinearColor(.85f, .22f, .02f);
    const FLinearColor Lens = bEnemy ? FLinearColor(1.f, .05f, .03f) : FLinearColor(.25f, 1.f, .5f);
    for (UStaticMeshComponent* Part : Parts)
        for (const FName Slot : Part->GetMaterialSlotNames())
        {
            const FString Name = Slot.ToString();
            const bool bLens = Name == TEXT("Lens");
            if (Name != TEXT("Armor") && Name != TEXT("Accent") && !bLens) continue;
            if (UMaterialInstanceDynamic* Paint = Part->CreateDynamicMaterialInstance(Part->GetMaterialIndex(Slot)))
                Paint->SetVectorParameterValue(TEXT("Color"), bLens ? Lens : (Name == TEXT("Armor") ? Armor : Accent));
        }
}
void ARollerMech::UpdateVisuals(float Dt)
{
    const float Speed = GetVelocity().Size2D();
    const float Yaw = GetActorRotation().Yaw;
    const float YawRate = Dt > 0.f ? FMath::FindDeltaAngleDegrees(LastYaw, Yaw) / Dt : 0.f;
    const float Forward = FVector::DotProduct(GetVelocity(), GetActorForwardVector());
    const float Acceleration = Dt > 0.f ? (Forward - LastSpeed) / Dt : 0.f;
    LastYaw = Yaw;
    LastSpeed = Forward;
    const float TargetBank = IsPicking() ? PickDirection * 17.f : FMath::Clamp(YawRate * Speed / 14000.f, -13.f, 13.f);
    Bank = FMath::FInterpTo(Bank, TargetBank, Dt, IsPicking() ? 14.f : 6.f);
    Lean = FMath::FInterpTo(Lean, FMath::Clamp(-Acceleration / 260.f, -9.f, 9.f) - (IsDashing() ? 5.f : 0.f), Dt, 6.f);
    Recoil = FMath::FInterpTo(Recoil, 0.f, Dt, 18.f);
    UpdateLegs(Dt);
    Body->SetRelativeRotation(FRotator(Lean, 0.f, Bank));
    UpdateArms();
    MuzzleLight->SetIntensity(Recoil > .6f ? 30000.f : 0.f);

    if (!RollerAudio->Sound) RollerAudio->SetSound(Fx()->GetSound(EMechSound::Rollers));
    const float Drive = Speed / CombatRules::DashSpeed;
    if (IsDashing() && !RollerAudio->IsPlaying()) RollerAudio->Play();
    else if (!IsDashing() && RollerAudio->IsPlaying()) RollerAudio->FadeOut(.25f, 0.f);
    RollerAudio->SetPitchMultiplier(.55f + Drive * .75f);
    RollerAudio->SetVolumeMultiplier((bEnemy ? .25f : .45f) * FMath::Clamp(Drive + .3f, 0.f, 1.f));
    DustTime -= Dt;
    if (Speed > 1400.f && DustTime <= 0.f)
    {
        DustTime = .03f;
        Fx()->Burst(EMechFx::Dust, GetActorLocation() - GetVelocity().GetSafeNormal() * 90.f - FVector(0, 0, 185), (-GetVelocity()).Rotation());
    }
}
void ARollerMech::UpdateLegs(float Dt)
{
    const float Speed = GetVelocity().Size2D();
    const bool bRolling = IsDashing() || IsPicking();
    const float Direction = FVector::DotProduct(GetVelocity(), GetActorForwardVector()) < -50.f ? -1.f : 1.f;
    const float Walk = bRolling ? 0.f : FMath::Clamp(Speed / CombatRules::WalkSpeed, 0.f, 1.f);
    const float OldStep = FMath::Sin(GaitPhase);
    if (!bRolling) GaitPhase += Speed * Dt / 62.f * Direction;
    if (Walk > .3f && OldStep * FMath::Sin(GaitPhase) < 0.f) Fx()->Play(EMechSound::Step, GetActorLocation() - FVector(0, 0, 190), .5f, FMath::FRandRange(.9f, 1.1f));
    Crouch = FMath::FInterpTo(Crouch, bRolling ? 1.f : 0.f, Dt, 7.f);

    float Drop = TNumericLimits<float>::Max();
    for (int32 Leg = 0; Leg < 2; ++Leg)
    {
        const float Phase = GaitPhase + Leg * PI;
        const float Stagger = (Leg ? -1.f : 1.f) * Crouch * 9.f;
        const float ThighPitch = 8.f + Crouch * 28.f + Stagger + FMath::Sin(Phase) * 24.f * Walk;
        const float KneePitch = -16.f - Crouch * 44.f - FMath::Max(0.f, FMath::Cos(Phase)) * 38.f * Walk;
        const float ShinPitch = ThighPitch + KneePitch;
        Thighs[Leg]->SetRelativeRotation(FRotator(ThighPitch, 0, 0));
        Shins[Leg]->SetRelativeRotation(FRotator(KneePitch, 0, 0));
        // Soles stay level with the road, cancelling body bank and lean.
        Feet[Leg]->SetRelativeRotation(FRotator(-ShinPitch - Lean, 0, -Bank));
        const float Reach = ThighLength * FMath::Cos(FMath::DegreesToRadians(ThighPitch)) + ShinLength * FMath::Cos(FMath::DegreesToRadians(ShinPitch));
        Drop = FMath::Min(Drop, ThighLength + ShinLength - Reach);
        const bool bPlanted = IsPicking() && (Leg ? 1.f : -1.f) == PickDirection;
        const FVector PickSpot = PickRest * FVector(1, Leg ? 1 : -1, 1) - FVector(0, 0, bPlanted ? 34.f : 0.f);
        Picks[Leg]->SetRelativeLocation(FMath::VInterpTo(Picks[Leg]->GetRelativeLocation(), PickSpot, Dt, 28.f));
    }
    Body->SetRelativeLocation(FVector(0, 0, -Drop));
    if (bRolling)
        for (UStaticMeshComponent* Wheel : Wheels) Wheel->AddLocalRotation(FRotator(-FMath::Min(Speed * Dt / 13.f * 57.3f, 80.f) * Direction, 0, 0));
}
void ARollerMech::UpdateArms()
{
    const FVector ToAim = LastAim - Torso->GetComponentLocation();
    const FRotator Aim = ToAim.Rotation();
    const float Yaw = FMath::Clamp(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, Aim.Yaw), -110.f, 110.f);
    const float Pitch = FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch) - Lean, -40.f, 45.f);
    // Cocked back during the lunge, then thrown forward the instant the charge fires.
    const float Cock = LungeTime >= 0.f ? FMath::Clamp(LungeTime / .1f, 0.f, 1.f) : 0.f;
    const float Swing = PunchTime < 0.f ? 0.f : (PunchTime < .03f ? PunchTime / .03f : 1.f - FMath::SmoothStep(.22f, .6f, PunchTime));
    Torso->SetRelativeRotation(FRotator(Pitch * .2f, Yaw - Cock * 32.f + Swing * 34.f, 0));
    Head->SetRelativeRotation(FRotator(Pitch * .4f, 0, 0));
    Scope->SetRelativeLocation(FVector(53.f + ZoomLevel * 7.f, 12.f, 17.f));
    GunArm->SetRelativeRotation(FRotator(Pitch * .8f, 0, 0));
    const float ReloadDip = IsReloading() ? -28.f : 0.f;
    GunForearm->SetRelativeRotation(FRotator(ReloadDip + Recoil * 2.5f, 0, 0));
    Gun->SetRelativeLocation(GunRest - FVector(Recoil * 13.f, 0, 0));
    PunchArm->SetRelativeRotation(FRotator(Pitch * .8f - Cock * 48.f + Swing * 72.f, 0, 0));
    PunchForearm->SetRelativeRotation(FRotator(Cock * 40.f - Swing * 68.f, Swing * 10.f, 0));
    const float Piston = Swing * 135.f - Cock * 14.f;
    Fist->SetRelativeLocation(FistRest + FVector(Piston, 0, 0));
}
void ARollerMech::UpdateCamera(float Dt)
{
    const bool bZoomed = ZoomLevel > 0;
    const float DashBlend = FMath::Clamp(GetVelocity().Size2D() / CombatRules::DashSpeed, 0.f, 1.f);
    const float TargetFov = bZoomed ? CombatRules::ZoomFov(BaseFov, ZoomLevel) : BaseFov + DashBlend * 10.f;
    Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, TargetFov, Dt, 12.f));
    Boom->TargetArmLength = bZoomed ? 0.f : FMath::FInterpTo(FMath::Max(Boom->TargetArmLength, 500.f), 880.f + DashBlend * 120.f, Dt, 5.f);
    Boom->TargetOffset = FVector(0, 0, bZoomed ? 128.f : 130.f);
    Boom->SocketOffset = bZoomed ? FVector(75, 12, 0) : FVector(0, 185, 95);
    Boom->bEnableCameraLag = !bZoomed;
    // Backing into a wall pulls the camera inside the mech, so hide it there as well.
    const bool bHide = bZoomed || FVector::Dist(Camera->GetComponentLocation(), GetActorLocation()) < 430.f;
    if (Torso->bOwnerNoSee != bHide)
        for (UStaticMeshComponent* Part : Parts) Part->SetOwnerNoSee(bHide);
    Shake = FMath::FInterpTo(Shake, 0.f, Dt, 7.f);
    const float Time = GetWorld()->GetTimeSeconds() * 28.f;
    const float Strength = Shake * 1.5f / CombatRules::ZoomFactor(ZoomLevel);
    Camera->SetRelativeRotation(FRotator(FMath::PerlinNoise1D(Time) * Strength, FMath::PerlinNoise1D(Time + 50.f) * Strength,
        FMath::PerlinNoise1D(Time + 90.f) * Strength + (bZoomed ? 0.f : Bank * .12f)));
}
void ARollerMech::Collapse()
{
    RollerAudio->Stop();
    MuzzleLight->SetIntensity(0.f);
    for (UStaticMeshComponent* Part : Parts) Part->SetOwnerNoSee(false);
    Body->SetRelativeLocationAndRotation(FVector(0, 0, -62), FRotator(-14.f, 0.f, 11.f));
    for (UStaticMeshComponent* Part : {Head.Get(), PunchArm.Get(), GunArm.Get(), MissilePod.Get()})
    {
        Part->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        Part->SetCollisionProfileName(TEXT("PhysicsActor"));
        Part->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
        Part->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
        Part->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
        Part->SetSimulatePhysics(true);
        const FVector Away = (Part->GetComponentLocation() - GetActorLocation()).GetSafeNormal() + FVector(0, 0, 1.1f);
        Part->AddImpulse(Away * FMath::FRandRange(350.f, 700.f), NAME_None, true);
        Part->AddAngularImpulseInDegrees(FMath::VRand() * 260.f, NAME_None, true);
    }
}
