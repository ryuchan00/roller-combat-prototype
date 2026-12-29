#pragma once
#include "CoreMinimal.h"

namespace MechPerception
{
inline bool InView(const FVector& Observer, const FVector& Forward, const FVector& Target,
    float Range, float HalfAngleDegrees)
{
    const FVector Delta = Target - Observer;
    if (Range <= 0.f || Delta.SizeSquared() > FMath::Square(Range)) return false;
    if (Delta.IsNearlyZero()) return true;
    return FVector::DotProduct(Forward.GetSafeNormal(), Delta.GetSafeNormal()) >=
        FMath::Cos(FMath::DegreesToRadians(HalfAngleDegrees));
}
inline bool CanDetect(bool bInView, bool bUnobstructed)
{
    return bInView && bUnobstructed;
}
}
