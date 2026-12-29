#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CombatHUD.generated.h"
class ARollerMech;
class ACityCombatGameMode;

UCLASS()
class ROLLERCOMBATPROTOTYPE_API ACombatHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    /** Layout is authored at 1600x900; Unit converts to real pixels. */
    float Unit = 1.f;
    bool IsUsingGamepad() const;
    float Width() const;
    float Height() const;
    void Box(float X, float Y, float W, float H, FLinearColor Color);
    void Label(const FString& Text, float X, float Y, float Size, FLinearColor Color, float Align = 0.f);
    void KeyCap(const FString& Key, float X, float Y, float W);
    void DrawMission(const ACityCombatGameMode* Mission);
    void DrawControls(const ARollerMech* Mech);
    void DrawWeapons(const ARollerMech* Mech);
    void DrawReticle(const ARollerMech* Mech);
    void DrawScope(const ARollerMech* Mech);
    void DrawRadar();
    void DrawEnemyMarkers();
    void DrawLock(const ARollerMech* Mech);
    void DrawDamage(const ARollerMech* Mech);
    void DrawOverlay(const ACityCombatGameMode* Mission);
};
