#pragma once
#include "CoreMinimal.h"

/** Pure combat maths, kept free of engine state so it can be unit tested. */
namespace CombatRules
{
inline constexpr int32 MagazineSize = 60;
inline constexpr float WalkSpeed = 520.f;
inline constexpr float DashSpeed = 2300.f;
inline constexpr float PickDegreesPerSecond = 300.f;
inline constexpr float PickMinTime = .2f;
inline constexpr float PickMaxTime = .6f;

inline float ApproachSpeed(float Current, float Target, float Rate, float DeltaTime)
{
    return FMath::FInterpConstantTo(Current, Target, FMath::Max(0.f, DeltaTime), FMath::Max(0.f, Rate));
}
inline bool CanFire(bool bAlive, bool bReloading, int32 Ammo, float Cooldown)
{
    return bAlive && !bReloading && Ammo > 0 && Cooldown <= 0.f;
}
/** A tap always completes the minimum swing; holding extends it up to a half turn. */
inline bool PickContinues(float Elapsed, bool bHeld)
{
    return Elapsed < PickMinTime || (bHeld && Elapsed < PickMaxTime);
}
/** Yaw for this frame, never swinging past the maximum pick time. */
inline float PickYawStep(float Elapsed, float DeltaTime)
{
    return PickDegreesPerSecond * FMath::Clamp(PickMaxTime - Elapsed, 0.f, FMath::Max(0.f, DeltaTime));
}
/** Enemy gunnery is worse against a target crossing at speed, which rewards dashing. */
inline float EnemySpreadDegrees(float TargetSpeed)
{
    return FMath::GetMappedRangeValueClamped(FVector2f(0.f, DashSpeed), FVector2f(1.f, 4.5f), TargetSpeed);
}
inline float PunchDamage(float Speed)
{
    return FMath::GetMappedRangeValueClamped(FVector2f(WalkSpeed, DashSpeed), FVector2f(90.f, 160.f), Speed);
}
inline float BlastDamage(float Base, float Minimum, float Distance, float Inner, float Outer)
{
    if (Distance >= Outer) return 0.f;
    return FMath::GetMappedRangeValueClamped(FVector2f(Inner, Outer), FVector2f(Base, Minimum), Distance);
}
/** Gamepad rumble is off for now; set to true to enable it everywhere. */
inline constexpr bool bRumbleEnabled = false;
/** Lower is better: what the pilot looks at matters more than what is close. */
inline float LockScore(float AngleDegrees, float Distance)
{
    return AngleDegrees + Distance / 400.f;
}
inline float ZoomFactor(int32 Level)
{
    return Level <= 0 ? 1.f : (Level == 1 ? 2.5f : 5.f);
}
inline float ZoomFov(float BaseFov, int32 Level)
{
    const float HalfTan = FMath::Tan(FMath::DegreesToRadians(BaseFov * .5f)) / ZoomFactor(Level);
    return FMath::RadiansToDegrees(FMath::Atan(HalfTan)) * 2.f;
}
}
