#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CombatPlayerController.generated.h"

UCLASS()
class ROLLERCOMBATPROTOTYPE_API ACombatPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual bool InputKey(const FInputKeyParams& Params) override;
    /** The on-screen guide follows whichever device was touched last. */
    bool IsUsingGamepad() const { return bUsingGamepad; }
protected:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
private:
    void RestartMission();
    void TogglePause();
    bool bUsingGamepad = false;
};
