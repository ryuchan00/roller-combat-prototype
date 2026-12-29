#include "MechFx.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

struct FMechFxPreset
{
    int32 Sparks; float SparkSpeed; float SparkLife; float SparkSize; float SparkCone;
    int32 Puffs; float PuffSpeed; float PuffLife; float PuffSize; float PuffGrowth; float PuffCone; float Heat; float Opacity;
    float Light; float LightRadius; float LightLife;
};

namespace
{
constexpr int32 SparkCount = 500;
constexpr int32 PuffCount = 500;
constexpr int32 LightCount = 8;

//                                 sparks: n speed  life  size cone | puffs: n speed life size grow cone heat opac | light
constexpr FMechFxPreset Muzzle        {3,  2600.f, .09f, 2.f, 14.f,   3, 900.f, .07f,  38.f, 300.f,  8.f, 1.f, .9f,        0.f,    0.f, 0.f};
constexpr FMechFxPreset BulletHit     {7,  1100.f, .28f, 1.6f, 55.f,  2, 180.f, .5f,   26.f, 130.f, 40.f, .12f, .45f,      0.f,    0.f, 0.f};
constexpr FMechFxPreset Launch        {8,  1200.f, .25f, 2.f, 30.f,   6, 700.f, .6f,   45.f, 160.f, 25.f, .55f, .5f,   9000.f, 1100.f, .12f};
constexpr FMechFxPreset Trail         {0,     0.f, 0.f,  0.f, 0.f,    1,  60.f, .8f,  26.f,  85.f, 40.f, .7f, .3f,        0.f,    0.f, 0.f};
constexpr FMechFxPreset Blast         {34, 2600.f, .7f,  4.f, 85.f,  15, 620.f, 1.0f,  95.f, 210.f, 95.f, 1.f, .85f,  75000.f, 2400.f, .35f};
constexpr FMechFxPreset Pick          {9,  1500.f, .4f,  2.4f, 32.f,  1, 200.f, .5f,   25.f,  90.f, 30.f, .1f, .25f,   16000.f,  600.f, .09f};
constexpr FMechFxPreset PunchImpact   {60, 3400.f, .5f,  4.2f, 65.f,  9, 420.f, .4f,   50.f, 190.f, 50.f, .8f, .7f,   40000.f, 1400.f, .16f};
constexpr FMechFxPreset Charge        {14, 1500.f, .25f, 2.4f, 35.f,  9, 800.f, .55f,  32.f, 210.f, 24.f, .75f, .6f,   26000.f,  900.f, .1f};
constexpr FMechFxPreset DustPuff      {0,     0.f, 0.f,  0.f, 0.f,    1, 160.f, 1.1f,  60.f, 170.f, 35.f, 0.f, .13f,        0.f,    0.f, 0.f};
constexpr FMechFxPreset Wreck         {1,   500.f, .8f,  2.f, 40.f,   1, 190.f, 2.4f,  48.f,  75.f, 14.f, .3f, .55f,       0.f,    0.f, 0.f};

const FMechFxPreset& GetPreset(EMechFx Effect)
{
    switch (Effect)
    {
    case EMechFx::MuzzleFlash: return Muzzle;
    case EMechFx::BulletHit: return BulletHit;
    case EMechFx::MissileLaunch: return Launch;
    case EMechFx::MissileTrail: return Trail;
    case EMechFx::Explosion: return Blast;
    case EMechFx::PickSparks: return Pick;
    case EMechFx::PunchHit: return PunchImpact;
    case EMechFx::PunchCharge: return Charge;
    case EMechFx::Dust: return DustPuff;
    default: return Wreck;
    }
}
struct FSoundPath { EMechSound Key; const TCHAR* Path; };
const FSoundPath SoundPaths[] = {
    {EMechSound::Cannon, TEXT("/Game/Audio/S_Cannon")},
    {EMechSound::BulletHit, TEXT("/Game/Sounds/Impacts/SCue_Impt_Bullet_Metal")},
    {EMechSound::MissileLaunch, TEXT("/Game/Sounds/Weapons/GrenadeLauncher/SCue_Launcher_Shoot")},
    {EMechSound::Explosion, TEXT("/Game/Sounds/Impacts/SCue_Impt_Launcher")},
    {EMechSound::Pick, TEXT("/Game/Audio/S_Pick")},
    {EMechSound::Punch, TEXT("/Game/Audio/S_Punch")},
    {EMechSound::Reload, TEXT("/Game/Sounds/Weapons/AssultRifle/SCue_AR_Reload")},
    {EMechSound::Step, TEXT("/Game/Audio/S_Step")},
    {EMechSound::Rollers, TEXT("/Game/Audio/S_Rollers")},
    {EMechSound::Zoom, TEXT("/Game/Audio/S_Zoom")},
};
// Parked instances sit underground at a tiny but invertible scale; zero scale breaks GPU culling maths.
const FTransform Hidden(FQuat::Identity, FVector(0, 0, -400), FVector(.001));
}

UInstancedStaticMeshComponent* UMechFx::AddPool(AActor* Owner, const TCHAR* MeshPath, const TCHAR* MaterialPath, int32 Count)
{
    auto* Pool = NewObject<UInstancedStaticMeshComponent>(Owner);
    Pool->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, MeshPath));
    if (auto* Material = LoadObject<UMaterialInterface>(nullptr, MaterialPath)) Pool->SetMaterial(0, Material);
    else UE_LOG(LogTemp, Warning, TEXT("Missing combat asset: %s"), MaterialPath);
    Pool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Pool->SetCastShadow(false);
    Pool->SetAffectDistanceFieldLighting(false);
    Pool->SetAffectDynamicIndirectLighting(false);
    Pool->NumCustomDataFloats = 2;
    Pool->SetupAttachment(Owner->GetRootComponent());
    Pool->RegisterComponent();
    TArray<FTransform> Instances;
    Instances.Init(Hidden, Count);
    Pool->AddInstances(Instances, false);
    return Pool;
}
void UMechFx::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (!World.IsGameWorld()) return;
    AActor* Owner = World.SpawnActor<AActor>();
    auto* Root = NewObject<USceneComponent>(Owner);
    Owner->SetRootComponent(Root);
    Root->RegisterComponent();
    SparkMesh = AddPool(Owner, TEXT("/Engine/BasicShapes/Cube"), TEXT("/Game/Materials/M_Tracer"), SparkCount);
    PuffMesh = AddPool(Owner, TEXT("/Engine/BasicShapes/Plane"), TEXT("/Game/Materials/M_Puff"), PuffCount);
    Sparks.SetNum(SparkCount);
    Puffs.SetNum(PuffCount);
    Flashes.SetNum(LightCount);
    for (int32 Index = 0; Index < LightCount; ++Index)
    {
        auto* Light = NewObject<UPointLightComponent>(Owner);
        Light->SetupAttachment(Root);
        Light->SetCastShadows(false);
        Light->SetLightColor(FLinearColor(1.f, .5f, .16f));
        Light->SetIntensity(0.f);
        Light->RegisterComponent();
        Lights.Add(Light);
    }
    for (const FSoundPath& Entry : SoundPaths)
    {
        if (auto* Asset = LoadObject<USoundBase>(nullptr, Entry.Path)) Sounds.Add(uint8(Entry.Key), Asset);
        else UE_LOG(LogTemp, Warning, TEXT("Missing combat asset: %s"), Entry.Path);
    }
    Attenuation = NewObject<USoundAttenuation>(this);
    Attenuation->Attenuation.AttenuationShapeExtents = FVector(900.f);
    Attenuation->Attenuation.FalloffDistance = 14000.f;
}
void UMechFx::Burst(EMechFx Effect, const FVector& Location, const FRotator& Rotation)
{
    if (!SparkMesh) return;
    if (Effect == EMechFx::WreckSmoke) Emitters.Add({Location, 14.f, 0.f});
    else Spray(GetPreset(Effect), Location, Rotation.Vector());
}
void UMechFx::Spray(const FMechFxPreset& P, const FVector& Location, const FVector& Direction)
{
    for (int32 Index = 0; Index < P.Sparks; ++Index)
    {
        FParticle& Spark = Sparks[NextSpark];
        NextSpark = (NextSpark + 1) % SparkCount;
        Spark = FParticle();
        Spark.Position = Location;
        Spark.Velocity = FMath::VRandCone(Direction, FMath::DegreesToRadians(P.SparkCone)) * P.SparkSpeed * FMath::FRandRange(.35f, 1.f);
        Spark.Life = P.SparkLife * FMath::FRandRange(.5f, 1.f);
        Spark.Size = P.SparkSize;
    }
    for (int32 Index = 0; Index < P.Puffs; ++Index)
    {
        FParticle& Puff = Puffs[NextPuff];
        NextPuff = (NextPuff + 1) % PuffCount;
        Puff.Velocity = FMath::VRandCone(Direction, FMath::DegreesToRadians(P.PuffCone)) * P.PuffSpeed * FMath::FRandRange(.3f, 1.f);
        Puff.Position = Location + Puff.Velocity * .02f;
        Puff.Age = 0.f;
        Puff.Life = P.PuffLife * FMath::FRandRange(.65f, 1.f);
        Puff.Size = P.PuffSize * FMath::FRandRange(.7f, 1.2f);
        Puff.Growth = P.PuffGrowth;
        Puff.Heat = P.Heat;
        Puff.Opacity = P.Opacity;
        Puff.Spin = FMath::FRandRange(0.f, 360.f);
    }
    if (P.Light > 0.f) Flash(Location + Direction * 60.f, P.Light, P.LightRadius, P.LightLife);
}
void UMechFx::Flash(const FVector& Location, float Intensity, float Radius, float Life)
{
    Lights[NextFlash]->SetWorldLocation(Location);
    Lights[NextFlash]->SetAttenuationRadius(Radius);
    Flashes[NextFlash] = {0.f, Life, Intensity};
    NextFlash = (NextFlash + 1) % LightCount;
}
void UMechFx::UpdateSparks(float Dt)
{
    TArray<FTransform> Transforms;
    Transforms.Init(Hidden, SparkCount);
    for (int32 Index = 0; Index < SparkCount; ++Index)
    {
        FParticle& Spark = Sparks[Index];
        if (Spark.Age >= Spark.Life) continue;
        Spark.Age += Dt;
        Spark.Velocity = Spark.Velocity * FMath::Exp(-2.f * Dt) - FVector(0, 0, 1500.f * Dt);
        Spark.Position += Spark.Velocity * Dt;
        const float Fade = FMath::Max(0.f, 1.f - Spark.Age / Spark.Life);
        const float Length = FMath::Clamp(Spark.Velocity.Size() * .022f, 6.f, 70.f) * Fade;
        Transforms[Index] = FTransform(Spark.Velocity.Rotation(), Spark.Position, FVector(FMath::Max(Length, .1f), FMath::Max(Spark.Size * Fade, .1f), FMath::Max(Spark.Size * Fade, .1f)) / 100.f);
    }
    SparkMesh->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
}
void UMechFx::UpdatePuffs(float Dt)
{
    const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
    const FVector Eye = Camera ? Camera->GetCameraLocation() : FVector::ZeroVector;
    TArray<FTransform> Transforms;
    Transforms.Init(Hidden, PuffCount);
    for (int32 Index = 0; Index < PuffCount; ++Index)
    {
        FParticle& Puff = Puffs[Index];
        if (Puff.Age >= Puff.Life) continue;
        Puff.Age += Dt;
        Puff.Velocity = Puff.Velocity * FMath::Exp(-2.6f * Dt) + FVector(0, 0, 90.f * Dt);
        Puff.Position += Puff.Velocity * Dt;
        const float Age = FMath::Min(1.f, Puff.Age / Puff.Life);
        const float Size = (Puff.Size + Puff.Growth * FMath::Sqrt(Age) * Puff.Life) * 2.f;
        const FQuat Facing = FRotationMatrix::MakeFromZ(Eye - Puff.Position).ToQuat() * FQuat(FVector::UpVector, FMath::DegreesToRadians(Puff.Spin));
        Transforms[Index] = FTransform(Facing, Puff.Position, FVector(Size / 100.f));
        PuffMesh->SetCustomDataValue(Index, 0, Puff.Opacity * FMath::Square(1.f - Age), false);
        PuffMesh->SetCustomDataValue(Index, 1, Puff.Heat * FMath::Square(FMath::Max(0.f, 1.f - Age * 2.2f)), false);
    }
    PuffMesh->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
}
void UMechFx::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!SparkMesh) return;
    for (FEmitter& Emitter : Emitters)
    {
        Emitter.TimeLeft -= Dt;
        Emitter.Next -= Dt;
        if (Emitter.Next > 0.f) continue;
        Emitter.Next = .16f;
        Spray(Wreck, Emitter.Position + FMath::VRand() * 40.f, FVector::UpVector);
    }
    Emitters.RemoveAll([](const FEmitter& Emitter) { return Emitter.TimeLeft <= 0.f; });
    UpdateSparks(Dt);
    UpdatePuffs(Dt);
    for (int32 Index = 0; Index < LightCount; ++Index)
    {
        FFlash& Current = Flashes[Index];
        if (Current.Life <= 0.f) continue;
        Current.Age += Dt;
        const float Fade = FMath::Max(0.f, 1.f - Current.Age / Current.Life);
        Lights[Index]->SetIntensity(Current.Intensity * Fade);
        if (Fade <= 0.f) Current.Life = 0.f;
    }
}
void UMechFx::Play(EMechSound Sound, const FVector& Location, float Volume, float Pitch) const
{
    if (USoundBase* Asset = GetSound(Sound))
        UGameplayStatics::PlaySoundAtLocation(this, Asset, Location, FRotator::ZeroRotator, Volume, Pitch, 0.f, Attenuation);
}
USoundBase* UMechFx::GetSound(EMechSound Sound) const
{
    const auto* Found = Sounds.Find(uint8(Sound));
    return Found ? Found->Get() : nullptr;
}
