#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MechFx.generated.h"
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USoundAttenuation;
class USoundBase;

enum class EMechFx : uint8 { MuzzleFlash, BulletHit, MissileLaunch, MissileTrail, Explosion, PickSparks, PunchHit, PunchCharge, Dust, WreckSmoke };
enum class EMechSound : uint8 { Cannon, BulletHit, MissileLaunch, Explosion, Pick, Punch, Reload, Step, Rollers, Zoom };

/** Combat effects drawn from two pooled instanced meshes (sparks and puffs), a few lights, and sounds. */
UCLASS()
class ROLLERCOMBATPROTOTYPE_API UMechFx : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UMechFx, STATGROUP_Tickables); }
    /** Rotation's forward vector is the direction the effect sprays toward. */
    void Burst(EMechFx Effect, const FVector& Location, const FRotator& Rotation = FRotator::ZeroRotator);
    void Play(EMechSound Sound, const FVector& Location, float Volume = 1.f, float Pitch = 1.f) const;
    USoundBase* GetSound(EMechSound Sound) const;
private:
    struct FParticle
    {
        FVector Position = FVector::ZeroVector;
        FVector Velocity = FVector::ZeroVector;
        float Age = 0.f;
        float Life = 0.f;
        float Size = 0.f;
        float Growth = 0.f;
        float Heat = 0.f;
        float Opacity = 0.f;
        float Spin = 0.f;
    };
    struct FFlash { float Age = 1.f; float Life = 0.f; float Intensity = 0.f; };
    struct FEmitter { FVector Position; float TimeLeft; float Next; };
    void Spray(const struct FMechFxPreset& Preset, const FVector& Location, const FVector& Direction);
    void Flash(const FVector& Location, float Intensity, float Radius, float Life);
    void UpdateSparks(float DeltaTime);
    void UpdatePuffs(float DeltaTime);
    UInstancedStaticMeshComponent* AddPool(AActor* Owner, const TCHAR* MeshPath, const TCHAR* MaterialPath, int32 Count);
    TArray<FParticle> Sparks;
    TArray<FParticle> Puffs;
    TArray<FFlash> Flashes;
    TArray<FEmitter> Emitters;
    int32 NextSpark = 0;
    int32 NextPuff = 0;
    int32 NextFlash = 0;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> SparkMesh;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> PuffMesh;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lights;
    UPROPERTY() TMap<uint8, TObjectPtr<USoundBase>> Sounds;
    UPROPERTY() TObjectPtr<USoundAttenuation> Attenuation;
};
