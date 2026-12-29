#include "RollerMech.h"
#include "MechFx.h"
#include "MechMissile.h"
#include "MechTracer.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"

namespace
{
constexpr float WeaponRange = 30000.f;
constexpr int32 SalvoSize = 4;
constexpr float SalvoInterval = .11f;
constexpr float SalvoCooldown = 5.f;
constexpr float ReloadDuration = 1.8f;
}

void ARollerMech::UpdateAim()
{
    if (LockedMech.IsValid() && !IsPicking())
    {
        LastAim = LockedMech->GetActorLocation() + FVector(0, 0, 25);
        AimedMech = LockedMech;
        return;
    }
    // Start past the mech so nothing between the camera and its back is targeted.
    const FVector Forward = Camera->GetForwardVector();
    const FVector Start = Camera->GetComponentLocation() + Forward * (Boom->TargetArmLength + 60.f);
    const FVector End = Start + Forward * WeaponRange;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(CameraAim), false, this);
    const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
    LastAim = bHit ? Hit.ImpactPoint : End;
    ARollerMech* Mech = bHit ? Cast<ARollerMech>(Hit.GetActor()) : nullptr;
    AimedMech = Mech && Mech->IsAlive() ? Mech : nullptr;
}
void ARollerMech::UpdateWeapons(float Dt)
{
    FireCooldown = FMath::Max(0.f, FireCooldown - Dt);
    MissileCooldown = FMath::Max(0.f, MissileCooldown - Dt);
    PunchCooldown = FMath::Max(0.f, PunchCooldown - Dt);
    if (ReloadTime > 0.f)
    {
        ReloadTime = FMath::Max(0.f, ReloadTime - Dt);
        if (ReloadTime == 0.f) Ammo = CombatRules::MagazineSize;
    }
    if (!bCombatEnabled) return;
    if (bFiring) FireAt(LastAim, IsDashing() ? .9f : .35f);
    NextMissileTime -= Dt;
    if (MissilesQueued > 0 && NextMissileTime <= 0.f) LaunchMissile();
    UpdatePunch(Dt);
}
FVector ARollerMech::GetMuzzleLocation() const
{
    return Gun->GetComponentTransform().TransformPosition(FVector(158.f, 0.f, 3.f));
}
void ARollerMech::FireAt(const FVector& Target, float SpreadDegrees)
{
    if (!bCombatEnabled || !CombatRules::CanFire(IsAlive(), IsReloading(), Ammo, FireCooldown)) return;
    LastAim = Target;
    --Ammo;
    FireCooldown = bEnemy ? .16f : .085f;
    Recoil = 1.f;
    const FVector Start = GetMuzzleLocation();
    const FVector Direction = FMath::VRandCone((Target - Start).GetSafeNormal(), FMath::DegreesToRadians(SpreadDegrees));
    FVector End = Start + Direction * WeaponRange;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(MachineGun), false, this);
    // The barrel may poke through cover, so the shot is first checked from the body to the muzzle.
    if (GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation() + FVector(0, 0, 60), Start, ECC_Visibility, Params)
        || GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
    {
        End = Hit.ImpactPoint;
        Fx()->Burst(EMechFx::BulletHit, End, Hit.ImpactNormal.Rotation());
        if (FMath::RandRange(0, 2) == 0) Fx()->Play(EMechSound::BulletHit, End, .5f);
        UGameplayStatics::ApplyPointDamage(Hit.GetActor(), bEnemy ? 5.f : 9.f, Direction, Hit, GetController(), this, nullptr);
    }
    AMechTracer::Fire(GetWorld(), Start, End);
    Fx()->Burst(EMechFx::MuzzleFlash, Start, Direction.Rotation());
    Fx()->Play(EMechSound::Cannon, Start, bEnemy ? .5f : .7f, FMath::FRandRange(.95f, 1.05f));
    if (!bEnemy)
    {
        AddShake(.13f);
        Rumble(.28f, .07f);
        const float Kick = 1.f / CombatRules::ZoomFactor(ZoomLevel);
        AddControllerPitchInput(-.045f * Kick);
        AddControllerYawInput(FMath::FRandRange(-.05f, .05f) * Kick);
    }
    if (Ammo == 0) Reload();
}
void ARollerMech::Reload()
{
    if (!bCombatEnabled || !IsAlive() || IsReloading() || Ammo >= CombatRules::MagazineSize) return;
    ReloadTime = ReloadDuration;
    Fx()->Play(EMechSound::Reload, GetActorLocation(), 1.f, .8f);
}
void ARollerMech::FireSalvo()
{
    if (!bCombatEnabled || !IsAlive() || MissileCooldown > 0.f || MissilesQueued > 0) return;
    MissilesQueued = SalvoSize;
    MissileCooldown = SalvoCooldown;
    NextMissileTime = 0.f;
}
void ARollerMech::LaunchMissile()
{
    const int32 Tube = SalvoSize - MissilesQueued--;
    NextMissileTime = SalvoInterval;
    const FVector Offset(60.f, Tube % 2 ? 12.f : -12.f, Tube < 2 ? 33.f : 15.f);
    FVector Start = MissilePod->GetComponentTransform().TransformPosition(Offset);
    FHitResult Blocked;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(MissileClearance), false, this);
    if (GetWorld()->LineTraceSingleByChannel(Blocked, GetActorLocation(), Start, ECC_Visibility, Query))
        Start = GetActorLocation() + FVector(0, 0, 100);
    // Leave the pod slightly fanned out, then curve onto the aim point.
    const FRotator Launch = (LastAim - Start).Rotation() + FRotator(4.f, Tube % 2 ? 4.f : -4.f, 0.f);
    FActorSpawnParameters Params;
    Params.Owner = Params.Instigator = this;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    if (AMechMissile* Missile = GetWorld()->SpawnActor<AMechMissile>(Start, Launch, Params)) Missile->Guide(LastAim, AimedMech.Get());
    Fx()->Burst(EMechFx::MissileLaunch, Start - Launch.Vector() * 110.f, (-Launch.Vector()).Rotation());
    Fx()->Play(EMechSound::MissileLaunch, Start, 1.f, FMath::FRandRange(.9f, 1.05f));
    AddShake(.4f);
    Rumble(.6f, .14f);
}
