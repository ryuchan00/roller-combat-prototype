#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CombatRules.h"
#include "RollerMech.generated.h"
class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UAudioComponent;

/** Roller-driven combat mech. Split across Movement, LockOn, Punch, Weapons and Visuals source files. */
UCLASS()
class ROLLERCOMBATPROTOTYPE_API ARollerMech : public ACharacter
{
    GENERATED_BODY()
public:
    ARollerMech();
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* InstigatorController, AActor* Causer) override;
    bool IsAlive() const { return Health > 0.f; }
    bool IsEnemy() const { return bEnemy; }
    float GetHealthFraction() const { return Health / MaxHealth; }
    int32 GetAmmo() const { return Ammo; }
    float GetMissileCooldown() const { return MissileCooldown; }
    bool IsReloading() const { return ReloadTime > 0.f; }
    bool IsDashing() const { return RollerSpeed > CombatRules::WalkSpeed && IsAlive(); }
    bool IsPunching() const { return PunchTime >= 0.f || LungeTime >= 0.f; }
    bool IsPunchFiring() const { return PunchTime >= 0.f; }
    bool IsPicking() const { return PickDirection != 0.f; }
    const ARollerMech* GetLockedMech() const { return LockedMech.Get(); }
    bool IsTargetAssistOn() const { return bTargetAssist; }
    int32 GetZoomLevel() const { return ZoomLevel; }
    float GetAimDistance() const { return FVector::Dist(LastAim, GetActorLocation()); }
    float GetHitMarkerTime() const { return HitMarkerTime; }
    float GetDamageFlash() const { return DamageFlash; }
    void ConfirmHit() { HitMarkerTime = .16f; }
    void AddShake(float Amount) { Shake = FMath::Min(Shake + Amount, 3.f); }
    void SetCombatEnabled(bool bEnabled);
protected:
    virtual void BeginPlay() override;
    virtual void OnDamaged(AActor* Attacker) {}
    void FireAt(const FVector& Target, float SpreadDegrees);
    void AimAt(const FVector& Target) { LastAim = Target; }
    void SetMaxHealth(float Value) { Health = MaxHealth = Value; }
    /** Drives rolling visuals and audio for AI, whose speed comes from character movement. */
    void SetRollerSpeed(float Speed) { RollerSpeed = Speed; }
    class UMechFx* Fx() const;
    bool bEnemy = false;
private:
    // Camera
    UPROPERTY() TObjectPtr<USpringArmComponent> Boom;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    // Body
    UPROPERTY() TObjectPtr<USceneComponent> Body;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Pelvis;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Torso;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Head;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Scope;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> MissilePod;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PunchArm;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> GunArm;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PunchForearm;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> GunForearm;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Fist;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Gun;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Thighs;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Shins;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Feet;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Picks;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
    UPROPERTY() TObjectPtr<UPointLightComponent> MuzzleLight;
    UPROPERTY() TObjectPtr<UAudioComponent> RollerAudio;

    UStaticMeshComponent* AddPart(const FString& Name, const TCHAR* MeshName, USceneComponent* Parent, const FVector& Position);
    void BuildVisuals();
    void ApplyPaint();
    void UpdateVisuals(float DeltaSeconds);
    void UpdateLegs(float DeltaSeconds);
    void UpdateArms();
    void UpdateCamera(float DeltaSeconds);
    void Collapse();

    // Movement
    void UpdateMovement(float DeltaSeconds);
    void UpdateRoller(const FVector& Desired, float DeltaSeconds);
    void UpdatePick(float DeltaSeconds);
    void MoveForward(float Value) { ForwardInput = Value; }
    void MoveRight(float Value) { RightInput = Value; }
    void Turn(float Value);
    void LookUp(float Value);
    void StickTurn(float Value);
    void StickLookUp(float Value);
    void StartDash();
    void StopDash() { bDash = false; }
    void PickLeft() { StartPick(-1.f); }
    void PickRight() { StartPick(1.f); }
    void ReleasePick() { bPickHeld = false; }
    void StartPick(float Direction);
    void CycleZoom();

    // Lock-on
    void ToggleAssist();
    void NoteLookInput();
    void UpdateSoftLock();
    float LockAngle(const ARollerMech* Target) const;
    void SwitchLock();
    void SetLock(ARollerMech* Target);
    void UpdateLock(float DeltaSeconds);
    bool CanSeeForLock(const ARollerMech* Target) const;
    ARollerMech* FindLockTarget(const ARollerMech* Ignored, float HalfAngle) const;

    // Arm punch: lunge, fire the propellant charge, connect
    void Punch();
    void UpdateLunge(float DeltaSeconds);
    void FirePunch();
    void UpdatePunch(float DeltaSeconds);
    void LandPunch();
    void EjectCartridge(const FVector& Location);
    void Rumble(float Strength, float Seconds);

    // Weapons
    void UpdateWeapons(float DeltaSeconds);
    void StartFire() { bFiring = bCombatEnabled && IsAlive(); }
    void StopFire() { bFiring = false; }
    void FireSalvo();
    void LaunchMissile();
    void Reload();
    void UpdateAim();
    FVector GetMuzzleLocation() const;
    void Die();

    float Health = 400.f;
    float MaxHealth = 400.f;
    int32 Ammo = CombatRules::MagazineSize;
    float FireCooldown = 0.f;
    float MissileCooldown = 0.f;
    int32 MissilesQueued = 0;
    float NextMissileTime = 0.f;
    float ReloadTime = 0.f;
    float PunchCooldown = 0.f;
    float PunchTime = -1.f;
    float LungeTime = -1.f;
    float PunchPower = 0.f;
    bool bPunchLanded = false;
    TWeakObjectPtr<ARollerMech> PunchTarget;
    float ForwardInput = 0.f;
    float RightInput = 0.f;
    float RollerSpeed = 0.f;
    float PickDirection = 0.f;
    float PickTime = 0.f;
    float PickCooldown = 0.f;
    float PickFxTime = 0.f;
    bool bPickHeld = false;
    bool bDash = false;
    bool bFiring = false;
    bool bCombatEnabled = true;
    int32 ZoomLevel = 0;
    FVector RollerDirection = FVector::ForwardVector;
    FVector LastAim = FVector::ZeroVector;
    TWeakObjectPtr<ARollerMech> AimedMech;
    TWeakObjectPtr<ARollerMech> LockedMech;
    float LockLostTime = 0.f;
    float LookIdleTime = 0.f;
    bool bTargetAssist = false;

    float GaitPhase = 0.f;
    float Crouch = 0.f;
    float Bank = 0.f;
    float Lean = 0.f;
    float LastYaw = 0.f;
    float LastSpeed = 0.f;
    float Recoil = 0.f;
    float Shake = 0.f;
    float HitMarkerTime = 0.f;
    float DamageFlash = 0.f;
    float DustTime = 0.f;
};
