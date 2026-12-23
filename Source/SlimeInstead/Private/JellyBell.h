#pragma once
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "JellyBell.generated.h"

class AFGCreature;
class UAudioComponent;
class USoundWave;
enum class EJellySound : uint8;
class UMaterialInstanceDynamic;

UCLASS(Transient, NotBlueprintable)
class UJellyBell final : public UStaticMeshComponent
{
    GENERATED_BODY()
public:
    UJellyBell();
    static void Listen();
    virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;
    static void Configure(AFGCreature* Animal, bool Enabled);
    virtual void TickComponent(float Dt, ELevelTick Kind, FActorComponentTickFunction* Tick) override;
private:
    TArray<TWeakObjectPtr<USceneComponent>> HiddenDroplets;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Pulp;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Charm;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Spray;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Skin;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Bubbles;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Voice;
    UPROPERTY(Transient) TArray<TObjectPtr<USoundWave>> Clips;
    void SetupVoice();
    void PlayCue(EJellySound Clip);
    void TickVoice(AFGCreature* Creature,bool Airborne,bool Died);
    double BusyUntil=0,NoticeAfter=0,NextSense=0,LastGas=-5;
    FName LastAction;
    double StretchAt=0;
    bool Aware=false;
    bool Popped=false;
    bool Alternate=false;
    void AddSpray(float Burst);
    void PoseExtras(const FRotator& Tilt,const FVector& Offset,float Spread,float Height);
    int32 Type=0;
    float SpanCM=100.f;
    float HeartZ=0.f;
    float Seed=0.f;
    float LastLid=0.f;
    FVector Size = FVector::OneVector;
    float Foot = 0.f;
    float Phase = 0.f;
    float Deform = 0.f;
    float Bob = 0.f;
    float Health = 0.f;
    float Impact = 0.f;
    float Deflate = 0.f;
    bool WasAirborne = false;
};
