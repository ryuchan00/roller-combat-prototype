#include "Misc/AutomationTest.h"
#include "PerceptionRules.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMechVisionTest, "RollerCombat.AI.VisionCone",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMechVisionTest::RunTest(const FString& Parameters)
{
    using namespace MechPerception;
    const FVector Origin = FVector::ZeroVector;
    const FVector Forward = FVector::ForwardVector;
    TestTrue(TEXT("Front target within range"), InView(Origin, Forward, FVector(900,0,0), 1000, 50));
    TestFalse(TEXT("Target behind observer"), InView(Origin, Forward, FVector(-100,0,0), 1000, 50));
    TestFalse(TEXT("Target beyond detection range"), InView(Origin, Forward, FVector(1001,0,0), 1000, 50));
    TestFalse(TEXT("Target outside cone"), InView(Origin, Forward, FVector(100,900,0), 1000, 50));
    TestFalse(TEXT("Wall prevents acquisition"), CanDetect(true, false));
    TestFalse(TEXT("Clear line outside cone does not acquire"), CanDetect(false, true));
    TestTrue(TEXT("Visible target acquires"), CanDetect(true, true));
    return true;
}
