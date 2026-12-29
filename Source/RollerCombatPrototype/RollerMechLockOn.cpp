#include "RollerMech.h"
#include "MechFx.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
constexpr float LockRange = 12000.f;
constexpr float LockHalfAngle = 50.f;
constexpr float SoftHalfAngle = 14.f;
constexpr float SoftLockBias = 4.f;
constexpr float AssistResumeDelay = .3f;
constexpr float LockMemory = 2.5f;
constexpr float LockTurnSpeed = 11.f;
}

bool ARollerMech::CanSeeForLock(const ARollerMech* Target) const
{
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(LockSight), false, this);
    const FVector Eye = GetActorLocation() + FVector(0, 0, 130);
    // Checking the head as well keeps the lock on enemies behind low cover.
    for (const float Height : {0.f, 150.f})
        if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Target->GetActorLocation() + FVector(0, 0, Height), ECC_Visibility, Params)
            || Hit.GetActor() == Target) return true;
    return false;
}
float ARollerMech::LockAngle(const ARollerMech* Target) const
{
    const FVector ToTarget = (Target->GetActorLocation() - Camera->GetComponentLocation()).GetSafeNormal();
    return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Camera->GetForwardVector(), ToTarget), -1.0, 1.0)));
}
ARollerMech* ARollerMech::FindLockTarget(const ARollerMech* Ignored, float HalfAngle) const
{
    ARollerMech* Best = nullptr;
    float BestScore = TNumericLimits<float>::Max();
    for (TActorIterator<ARollerMech> It(GetWorld()); It; ++It)
    {
        if (*It == this || *It == Ignored || It->bEnemy == bEnemy || !It->IsAlive()) continue;
        const float Angle = LockAngle(*It);
        const float Distance = GetDistanceTo(*It);
        if (Angle > HalfAngle || Distance > LockRange) continue;
        const float Score = CombatRules::LockScore(Angle, Distance);
        if (Score >= BestScore || !CanSeeForLock(*It)) continue;
        Best = *It;
        BestScore = Score;
    }
    return Best;
}
void ARollerMech::SetLock(ARollerMech* Target)
{
    if (Target && Target != LockedMech) Fx()->Play(EMechSound::Zoom, GetActorLocation(), bTargetAssist ? .7f : .3f, 1.6f);
    LockedMech = Target;
    LockLostTime = 0.f;
}
void ARollerMech::ToggleAssist()
{
    if (!bCombatEnabled || !IsAlive()) return;
    bTargetAssist = !bTargetAssist;
    LookIdleTime = AssistResumeDelay;
    if (bTargetAssist && !LockedMech.IsValid()) SetLock(FindLockTarget(nullptr, LockHalfAngle));
}
void ARollerMech::SwitchLock()
{
    if (!bCombatEnabled || !IsAlive()) return;
    ARollerMech* Next = FindLockTarget(LockedMech.Get(), 180.f);
    if (!Next) return;
    bTargetAssist = true;
    LookIdleTime = AssistResumeDelay;
    SetLock(Next);
}
void ARollerMech::UpdateSoftLock()
{
    // Whatever enters the area around the reticle is locked; the current target is favoured so the lock does not flicker.
    const float HalfAngle = SoftHalfAngle / CombatRules::ZoomFactor(ZoomLevel);
    ARollerMech* Best = FindLockTarget(nullptr, HalfAngle);
    if (Best && LockedMech.IsValid() && Best != LockedMech && LockedMech->IsAlive() && CanSeeForLock(LockedMech.Get()))
    {
        const float Current = LockAngle(LockedMech.Get());
        if (Current < HalfAngle && CombatRules::LockScore(Current, GetDistanceTo(LockedMech.Get()))
            < CombatRules::LockScore(LockAngle(Best), GetDistanceTo(Best)) + SoftLockBias) return;
    }
    if (Best != LockedMech.Get()) SetLock(Best);
}
void ARollerMech::UpdateLock(float Dt)
{
    LookIdleTime += Dt;
    if (!bCombatEnabled)
    {
        LockedMech = nullptr;
        return;
    }
    // Moving the view always wins over the assist, and picks the target it settles on.
    if (!bTargetAssist || LookIdleTime < AssistResumeDelay || LockedMech.IsExplicitlyNull())
    {
        UpdateSoftLock();
        return;
    }
    // A destroyed target hands the lock to the next visible enemy.
    if (!LockedMech.IsValid() || !LockedMech->IsAlive()) SetLock(FindLockTarget(nullptr, 180.f));
    if (!LockedMech.IsValid()) return;
    LockLostTime = CanSeeForLock(LockedMech.Get()) ? 0.f : LockLostTime + Dt;
    if (LockLostTime > LockMemory || GetDistanceTo(LockedMech.Get()) > LockRange * 1.15f)
    {
        LockedMech = nullptr;
        return;
    }
    // A turn pick swings the view freely; tracking resumes when it ends.
    if (!Controller || IsPicking()) return;
    FRotator Aim = (LockedMech->GetActorLocation() + FVector(0, 0, 25) - Camera->GetComponentLocation()).Rotation();
    Aim.Pitch = FMath::Clamp(Aim.Pitch, -45.f, 30.f);
    Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), Aim, Dt, LockTurnSpeed));
}
