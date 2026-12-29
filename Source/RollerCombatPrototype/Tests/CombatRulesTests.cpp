#include "Misc/AutomationTest.h"
#include "CombatRules.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRollerInertiaTest, "RollerCombat.Movement.Inertia", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRollerInertiaTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("Acceleration is limited"), CombatRules::ApproachSpeed(0.f, 1200.f, 400.f, .5f), 200.f);
    TestEqual(TEXT("Braking retains momentum"), CombatRules::ApproachSpeed(1000.f, 0.f, 400.f, .5f), 800.f);
    TestEqual(TEXT("Cannot overshoot target"), CombatRules::ApproachSpeed(90.f, 100.f, 400.f, .5f), 100.f);
    TestEqual(TEXT("Negative time cannot accelerate"), CombatRules::ApproachSpeed(90.f, 100.f, 400.f, -1.f), 90.f);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRollerWeaponTest, "RollerCombat.Weapons.FireGate", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRollerWeaponTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("Ready weapon fires"), CombatRules::CanFire(true, false, 1, 0.f));
    TestFalse(TEXT("Empty weapon blocked"), CombatRules::CanFire(true, false, 0, 0.f));
    TestFalse(TEXT("Reload blocked"), CombatRules::CanFire(true, true, 20, 0.f));
    TestFalse(TEXT("Dead mech blocked"), CombatRules::CanFire(false, false, 20, 0.f));
    TestFalse(TEXT("Fire rate enforced"), CombatRules::CanFire(true, false, 20, .01f));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRollerPickTest, "RollerCombat.Movement.TurnPick", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRollerPickTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("Tap completes minimum swing"), CombatRules::PickContinues(.1f, false));
    TestFalse(TEXT("Tap ends after minimum"), CombatRules::PickContinues(.21f, false));
    TestTrue(TEXT("Hold extends swing"), CombatRules::PickContinues(.5f, true));
    TestFalse(TEXT("Hold is limited"), CombatRules::PickContinues(.61f, true));
    for (const float Step : {1.f / 144.f, 1.f / 30.f, 1.f / 11.f})
    {
        float Yaw = 0.f;
        for (float T = 0.f; CombatRules::PickContinues(T, true); T += Step) Yaw += CombatRules::PickYawStep(T, Step);
        TestTrue(TEXT("Held pick is a half turn at any frame rate"), FMath::IsNearlyEqual(Yaw, 180.f, .5f));
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRollerDamageTest, "RollerCombat.Weapons.Damage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRollerDamageTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("Standing punch"), CombatRules::PunchDamage(0.f), 90.f);
    TestEqual(TEXT("Dash punch"), CombatRules::PunchDamage(CombatRules::DashSpeed), 160.f);
    TestEqual(TEXT("Direct blast"), CombatRules::BlastDamage(50.f, 10.f, 0.f, 100.f, 500.f), 50.f);
    TestEqual(TEXT("Blast falloff"), CombatRules::BlastDamage(50.f, 10.f, 300.f, 100.f, 500.f), 30.f);
    TestEqual(TEXT("Outside blast"), CombatRules::BlastDamage(50.f, 10.f, 500.f, 100.f, 500.f), 0.f);
    TestTrue(TEXT("Dashing spoils enemy aim"), CombatRules::EnemySpreadDegrees(CombatRules::DashSpeed) > CombatRules::EnemySpreadDegrees(0.f));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRollerLockTest, "RollerCombat.Sight.LockPriority", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRollerLockTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("Centred target beats an off-centre one at equal range"), CombatRules::LockScore(2.f, 3000.f) < CombatRules::LockScore(20.f, 3000.f));
    TestTrue(TEXT("Nearer target wins at equal angle"), CombatRules::LockScore(5.f, 1500.f) < CombatRules::LockScore(5.f, 6000.f));
    TestTrue(TEXT("Aimed distant target beats a near one at the screen edge"), CombatRules::LockScore(1.f, 6000.f) < CombatRules::LockScore(35.f, 1000.f));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRollerZoomTest, "RollerCombat.Sight.Zoom", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRollerZoomTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("No zoom keeps FOV"), FMath::IsNearlyEqual(CombatRules::ZoomFov(80.f, 0), 80.f, .01f));
    const float Tan1 = FMath::Tan(FMath::DegreesToRadians(40.f));
    const float Tan5 = FMath::Tan(FMath::DegreesToRadians(CombatRules::ZoomFov(80.f, 2) * .5f));
    TestTrue(TEXT("Second level magnifies five times"), FMath::IsNearlyEqual(Tan1 / Tan5, 5.f, .01f));
    return true;
}
#endif
