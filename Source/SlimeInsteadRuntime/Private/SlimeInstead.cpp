#include "JellyBell.h"
#include "Misc/CoreDelegates.h"
#include "Misc/PackageName.h"
#include "Creature/FGCreature.h"
#include "FGHealthComponent.h"
#include "Modules/ModuleManager.h"
#include "Patching/NativeHookManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Creature/FGCreatureDescriptor.h"
#include "UObject/UnrealType.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace {
struct FColony
{
    const TCHAR* Path;
    FLinearColor Body;
    FLinearColor Deep;
    FLinearColor Tip;
};
const FColony Colonies[] = {
    // Mint, amber and grape. Keep the first release's internal asset names.
    {TEXT("/SlimeInstead/SM_Dew.SM_Dew"),  {.054f,.74f,.391f}, {.005f,.111f,.138f}, {.38f,1.f,.53f}},
    {TEXT("/SlimeInstead/SM_Dusk.SM_Dusk"),{1.f,.226f,.007f},  {.209f,.023f,.004f}, {1.f,.57f,.031f}},
    {TEXT("/SlimeInstead/SM_Fern.SM_Fern"),{.39f,.042f,.82f}, {.033f,.006f,.113f},{.99f,.28f,.985f}}
};
const FBoolProperty* Arachnid=nullptr;
int32 Family(const AFGCreature* C)
{
    const FName N=C->GetClass()->GetFName();
    static const FName Names[]={TEXT("Char_Stinger_Child_C"),TEXT("Char_Stinger_C"),TEXT("Char_EliteStinger_C")};
    for(int32 i=0;i<3;++i)if(N==Names[i])return i;
    return INDEX_NONE;
}

// Check reflected inputs and mounted packages before taking over any part
// of the accessibility presentation. Content remains lazily loaded.
bool Compatible()
{
    auto* Class=AFGCreature::StaticClass();
    auto* Fn=Class->FindFunctionByName(TEXT("ConfigureArachnophobiaMode"));
    Arachnid=FindFProperty<FBoolProperty>(Class,TEXT("mIsArachnid"));
    if(!Arachnid || !Fn || Fn->NumParms!=1 || !Fn->HasAnyFunctionFlags(FUNC_Native) ||
        !FindFProperty<FBoolProperty>(Fn,TEXT("isArachnophobiaMode")) ||
        !FindFProperty<FObjectProperty>(Class,TEXT("mArachnophobia_Material")) ||
        !FindFProperty<FObjectProperty>(Class,TEXT("mArachnophobia_Sprite")) ||
        Class->GetStructureSize()!=sizeof(AFGCreature))return false;
    for(const TCHAR* Key:{TEXT("mSmallIconArachnophobiaMode"),TEXT("mBigIconArachnophobiaMode")}){
        auto* Field=FindFProperty<FObjectProperty>(UFGCreatureDescriptor::StaticClass(),Key);
        if(!Field || Field->PropertyClass!=UTexture2D::StaticClass())return false;
    }
    for(const TCHAR* Name:{TEXT("SM_Dew"),TEXT("SM_Dusk"),TEXT("SM_Fern"),TEXT("SM_Cone"),TEXT("SM_Tag"),TEXT("SM_Fizz"),
        TEXT("M_Pulp"),TEXT("M_Glow"),TEXT("M_Fizz"),TEXT("M_Lantern"),TEXT("T_Dew"),TEXT("T_Dusk"),TEXT("T_Fern"),
        TEXT("S_Step"),TEXT("S_Dew"),TEXT("S_Notice"),TEXT("S_Stretch"),TEXT("S_Jump"),TEXT("S_Land"),TEXT("S_Fizz"),TEXT("S_Pop")}){
        if(!FPackageName::DoesPackageExist(FString(TEXT("/SlimeInstead/"))+Name)){
            UE_LOG(LogTemp,Warning,TEXT("SlimeInstead: missing package %s"),Name);
            return false;
        }
    }
    return true;
}

// The descriptor's ordinary icons stay untouched. The game itself decides
// between the normal and accessibility fields for the local player.
void InstallScannerIcons(const UWorld::FActorsInitializedParams& Context)
{
    UWorld* W=Context.World;
    if(!W||!W->IsGameWorld()||W->GetNetMode()==NM_DedicatedServer||!W->GetMapName().Contains(TEXT("Persistent_Level")))return;
    auto* Type=UFGCreatureDescriptor::StaticClass();
    auto* Small=FindFProperty<FObjectProperty>(Type,TEXT("mSmallIconArachnophobiaMode"));
    auto* Large=FindFProperty<FObjectProperty>(Type,TEXT("mBigIconArachnophobiaMode"));
    if(!Small||!Large)return;
    struct FEntry { const TCHAR* Desc; const TCHAR* Icon; };
    const FEntry Icons[]={{TEXT("StingerSmall"),TEXT("Dew")},{TEXT("StingerAlpha"),TEXT("Dusk")},{TEXT("StingerElite"),TEXT("Fern")}};
    for(const FEntry& E:Icons){
        const FString Path=FString::Printf(TEXT("/Game/FactoryGame/Character/Creature/CreatureDescriptors/Desc_%s.Desc_%s_C"),E.Desc,E.Desc);
        const FString Picture=FString::Printf(TEXT("/SlimeInstead/T_%s.T_%s"),E.Icon,E.Icon);
        UClass* Descriptor=LoadClass<UFGCreatureDescriptor>(nullptr,*Path);
        auto* Image=LoadObject<UTexture2D>(nullptr,*Picture);
        if(!Image||!Descriptor)continue;
        auto* Defaults=Descriptor->GetDefaultObject();
        Small->SetObjectPropertyValue_InContainer(Defaults,Image);
        Large->SetObjectPropertyValue_InContainer(Defaults,Image);
    }
}

void Colour(UMaterialInstanceDynamic* Layer,int32 Type,float Seed,float Span)
{
    const FColony& Dye=Colonies[Type];
    Layer->SetVectorParameterValue(TEXT("Body"),Dye.Body);
    Layer->SetVectorParameterValue(TEXT("Tip"),Dye.Tip);
    Layer->SetScalarParameterValue(TEXT("Seed"),Seed);
    Layer->SetScalarParameterValue(TEXT("ScaleCM"),Span);
}

UStaticMeshComponent* Detail(AActor* Owner,USceneComponent* Parent,const TCHAR* Path)
{
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,Path);
    if(!Mesh||!Mesh->GetMaterial(0))return nullptr;
    auto* Part=NewObject<UStaticMeshComponent>(Owner,NAME_None,RF_Transient);
    Part->SetupAttachment(Parent);
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetCollisionProfileName(TEXT("NoCollision"));
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCastShadow(false);
    Part->SetStaticMesh(Mesh);
    Part->ComponentTags.Add(TEXT("SlimeInsteadDetail"));
    return Part;
}

void HideBillboards(AFGCreature* C)
{
    for(auto* Component:C->GetComponents()){
        auto* S=Cast<USceneComponent>(Component);
        if(S && (S->GetFName()==TEXT("ArachnophobiaMaterial") ||
                 S->GetFName()==TEXT("ArachnophobiaSprite") ||
                 S->GetFName()==TEXT("ArachnophobiaParticle"))){
            S->SetVisibility(false);
        }
    }
}
}

UJellyBell::UJellyBell()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=true;
    PrimaryComponentTick.TickGroup=TG_PostPhysics;
    SetCollisionProfileName(TEXT("NoCollision"));
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetGenerateOverlapEvents(false);
    SetCanEverAffectNavigation(false);
    bAffectDynamicIndirectLighting=false;
    bAffectDistanceFieldLighting=false;
}

void UJellyBell::Configure(AFGCreature* C,bool Enabled)
{
    if(!IsValid(C)||!Arachnid || !Arachnid->GetPropertyValue_InContainer(C)||C->GetNetMode()==NM_DedicatedServer||C->IsActorBeingDestroyed())return;
    // The stock game has just set the correct mesh, AI and sound state.
    // Its OFF path already restores visibility. Never override normal mode.
    UJellyBell* Bell=C->FindComponentByClass<UJellyBell>();
    if(!Enabled){
        if(Bell){
            for(auto& Droplet:Bell->HiddenDroplets)
                if(auto* S=Droplet.Get())S->SetHiddenInGame(false);
            if(IsValid(Bell->Pulp))Bell->Pulp->DestroyComponent();
            if(IsValid(Bell->Charm))Bell->Charm->DestroyComponent();
            if(IsValid(Bell->Spray))Bell->Spray->DestroyComponent();
            Bell->DestroyComponent();
        }
        return;
    }
    if(Bell){HideBillboards(C);return;}
    auto* Capsule=C->GetCapsuleComponent();
    if(!Capsule)return;
    const int32 Index=Family(C);
    if(Index==INDEX_NONE || !C->GetMesh())return;
    bool Target=false;
    for(auto* Part:C->GetComponents())
        if(Part && (Part->GetFName()==TEXT("ArachnophobiaMaterial") ||
                    Part->GetFName()==TEXT("ArachnophobiaSprite"))){Target=true;break;}
    if(!Target)return;
    const FColony& Dye=Colonies[Index];
    auto* Model=LoadObject<UStaticMesh>(nullptr,Dye.Path);
    if(!Model||!Model->GetMaterial(0)){
        UE_LOG(LogTemp,Error,TEXT("SlimeInstead: missing %s, retaining vanilla accessibility visuals."),Dye.Path);
        return;
    }
    Bell=NewObject<UJellyBell>(C,NAME_None,RF_Transient);
    Bell->SetupAttachment(Capsule);
    Bell->SetStaticMesh(Model);
    Bell->Type=Index;
    Bell->Skin=Bell->CreateDynamicMaterialInstance(0);
    if(!Bell->Skin){Bell->DestroyComponent();return;}
    Bell->Phase=Bell->Seed=static_cast<float>(C->GetUniqueID()%1031)*.067f;
    const float H=Capsule->GetUnscaledCapsuleHalfHeight();
    const float R=Capsule->GetUnscaledCapsuleRadius();
    const float Span=FMath::Max(R*1.032f,H*(Index==0?1.04f:1.008f))/100.f;
    Bell->SpanCM=Span*100.f*Capsule->GetComponentScale().X;
    Bell->Size=FVector(Span);
    Bell->Foot=-H-1.f;
    Bell->HeartZ=Span*(Index==0?82.f:Index==1?86.f:92.f);
    Colour(Bell->Skin,Index,Bell->Seed,Bell->SpanCM);
    Bell->Skin->SetVectorParameterValue(TEXT("Deep"),Dye.Deep);
    Bell->Skin->SetScalarParameterValue(TEXT("TypeID"),float(Index));
    if(auto* HP=C->GetHealthComponent()) Bell->Health=HP->GetCurrentHealth();
    Bell->SetRelativeLocation(FVector(0,0,Bell->Foot));
    Bell->SetRelativeScale3D(Bell->Size);
    Bell->RegisterComponent();
    if(!Bell->IsRegistered()){Bell->DestroyComponent();return;}
    // A smaller lit body inside the clear shell catches the day's colours,
    // gives a contact shadow and hides high-contrast grass behind the eyes.
    if(auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/SlimeInstead/M_Pulp.M_Pulp"))){
        if(auto* Inside=Detail(C,Bell,Dye.Path)){
            Bell->Pulp=Inside;
            Inside->SetRelativeScale3D(FVector(.91,.91,.92));
            Inside->SetRelativeLocation(FVector(0,0,-.5));
            Inside->SetForcedLodModel(2);
            Inside->SetCastShadow(true);
            if(auto* Fill=Inside->CreateDynamicMaterialInstance(0,M)){
                Fill->SetVectorParameterValue(TEXT("Body"),Dye.Body);
                Inside->RegisterComponent();
            }else{Inside->DestroyComponent();Bell->Pulp=nullptr;}
        }
    }
    if(Index>0){
        const TCHAR* Item=Index==1?TEXT("/SlimeInstead/SM_Cone.SM_Cone"):TEXT("/SlimeInstead/SM_Tag.SM_Tag");
        Bell->Charm=Detail(C,Capsule,Item);
        if(Bell->Charm){
            Bell->PoseExtras(FRotator::ZeroRotator,FVector(0,0,Bell->Foot),1.f,1.f);
            Bell->Charm->RegisterComponent();
        }
    }
    if(Index==2)Bell->AddSpray(-1.f);
    // These are cosmetic mouth drips. Keep attack gas and gameplay effects intact.
    for(auto* Component:C->GetComponents()){
        if(auto* S=Cast<USceneComponent>(Component); S&&!S->bHiddenInGame&&S->GetName().StartsWith(TEXT("NoseGoo_"))){
            Bell->HiddenDroplets.Add(S);
            S->SetHiddenInGame(true);
        }
    }
    Bell->SetupVoice();
    HideBillboards(C);
}

// Keep the props rigid. Their points of contact follow the deforming gel.
void UJellyBell::PoseExtras(const FRotator& Tilt,const FVector& Offset,float Spread,float Height)
{
    if(Charm){
        const bool Hat=Type==1;
        const FVector Pin=Hat?FVector(29,38,153):FVector(52,-43,151);
        const FVector Anchor=Pin*Size*FVector(Spread,Spread,Height);
        const float Wiggle=(Spread-1.f)*18.f;
        const FRotator Angle=Hat?FRotator(-23.f+Wiggle,9.f,26.f+Wiggle):FRotator(26.f,-32.f,8.f+Wiggle);
        Charm->SetRelativeTransform(FTransform(Tilt.Quaternion()*Angle.Quaternion(),Offset+Tilt.RotateVector(Anchor),Size*(Hat?1.055:1.12)));
    }
    if(Spray){
        Spray->SetRelativeLocation(Offset+Tilt.RotateVector(FVector(0,0,HeartZ*Height)));
    }
}

void UJellyBell::AddSpray(float Burst)
{
    if(!Spray){
        Spray=Detail(GetOwner(),GetAttachParent(),TEXT("/SlimeInstead/SM_Fizz.SM_Fizz"));
        if(!Spray)return;
        Bubbles=Spray->CreateDynamicMaterialInstance(0);
        if(!Bubbles){Spray->DestroyComponent();Spray=nullptr;return;}
        Colour(Bubbles,Type,Seed,SpanCM);
        Spray->SetBoundsScale(2.4f);
        Spray->SetTranslucentSortPriority(1);
        Spray->SetRelativeLocation(FVector(0,0,Foot+HeartZ));
        Spray->SetRelativeScale3D(Size);
        Spray->RegisterComponent();
    }
    Bubbles->SetScalarParameterValue(TEXT("Burst"),Burst);
}

// Visual spring only. The original actor, hit shapes, montages and timings
// remain authoritative, including gas attacks, death and item drops.
void UJellyBell::TickComponent(float Dt,ELevelTick Kind,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,Kind,Tick);
    auto* C=Cast<AFGCreature>(GetOwner());
    if(!IsValid(C)||C->IsHidden())return;
    auto* HP=C->GetHealthComponent();
    const bool Dead=HP&&HP->IsDead();
    const auto* Move=C->GetCharacterMovement();
    const bool Air=Move&&Move->IsFalling();
    if(Voice)TickVoice(C,Air,Dead);
    if(!Dead&&!WasRecentlyRendered(.28f)){WasAirborne=Air;return;}
    if(Dead){
        // Pop once. Only the elite has bubbles when alive.
        if(Deflate==0.f){
            if(Charm)Charm->SetVisibility(false);
            AddSpray(0.f);
            if(Spray){
                const FTransform Stop=Spray->GetComponentTransform();
                Spray->SetAbsolute(true,true,true);
                Spray->SetWorldTransform(Stop);
            }
        }
        Deflate=FMath::Min(1.f,Deflate+Dt*1.48f);
        if(Bubbles)Bubbles->SetScalarParameterValue(TEXT("Burst"),Deflate);
        if(Deflate>=1.f){
            if(Spray)Spray->SetVisibility(false);
            SetVisibility(false,true);
            SetComponentTickEnabled(false);
            return;
        }
        if(Deflate>=.235f){SetVisibility(false,true);return;}
        Skin->SetScalarParameterValue(TEXT("Squint"),1.f);
        SetRelativeScale3D(Size*FVector(1.+Deflate*.64,1.+Deflate*.64,FMath::Max(.025f,1.f-4.26f*Deflate)));
        return;
    }
    if(HP){
        float Now=HP->GetCurrentHealth();
        if(Now<Health)Impact=1.f;
        Health=Now;
    }
    if(WasAirborne&&!Air)Impact=1.f;
    WasAirborne=Air;
    const FVector V=C->GetVelocity();
    const float Run=FMath::Clamp(float(V.Size2D())/740.f,0.f,1.f);
    const float D=FMath::Min(.06f,Dt);
    Phase+=D*(2.55f+10.5f*Run);
    Impact=FMath::Max(0.f,Impact-D*4.7f);
    float Lean=Run*3.0f;
    float Stretch=(.026f+.122f*Run)*FMath::Sin(Phase);
    float Hop=Run*FMath::Square(FMath::Max(.0f,FMath::Sin(Phase)))*.188f;
    if(Air){
        Stretch=.188f;
        Hop=.035f;
        Lean=FMath::Clamp(float(V.Z)*.007f,-10.f,10.f);
    }else if(auto* Montage=C->GetCurrentMontage()){
        auto* Anim=C->GetMesh()?C->GetMesh()->GetAnimInstance():nullptr;
        if(Anim&&Montage->GetPlayLength()>.001f){
            float T=FMath::Clamp(Anim->Montage_GetPosition(Montage)/Montage->GetPlayLength(),0.f,1.f);
            float Drive=FMath::Sin(PI*T);
            Stretch+=Drive*(T<.38f?-.29f:.15f);
            Lean+=Drive*(T<.38f?6.f:-13.f);
        }
    }
    Stretch-=Impact*.26f;
    Deform=FMath::FInterpTo(Deform,Stretch,D,19.f);
    Bob=FMath::FInterpTo(Bob,Hop,D,19.f);
    const float Lid=FMath::SmoothStep(.055f,.169f,-Deform);
    if(Lid!=LastLid){Skin->SetScalarParameterValue(TEXT("Squint"),Lid);LastLid=Lid;}
    const float Flat=FMath::Max(.52f,1.f+Deform);
    const float Broad=FMath::InvSqrt(Flat);
    const FRotator R(FMath::FInterpTo(GetRelativeRotation().Pitch,Lean,D,17.f),0.f,Run*2.5f*FMath::Cos(.5f*Phase));
    const FVector Offset(0,0,Foot*(1.f-Bob));
    SetRelativeTransform(FTransform(R,Offset,Size*FVector(Broad,Broad,Flat)));
    PoseExtras(R,Offset,Broad,Flat);
}

class FSlimeInsteadModule final:public FDefaultModuleImpl
{
public:
    virtual void StartupModule() override
    {
#if !WITH_EDITOR
        if(!IsRunningDedicatedServer())
            FCoreDelegates::OnFEngineLoopInitComplete.AddStatic(&Enable);
#endif
    }
    static void Enable()
    {
#if !WITH_EDITOR
        if(!FModuleManager::Get().IsModuleLoaded(TEXT("AkAudio")) || !Compatible()){
            UE_LOG(LogTemp,Warning,TEXT("SlimeInstead: vanilla mode (creature schema, content or Wwise unavailable)"));
            return;
        }
        SUBSCRIBE_METHOD_VIRTUAL_AFTER(AFGCreature::ConfigureArachnophobiaMode_Implementation,
            GetMutableDefault<AFGCreature>(),&UJellyBell::Configure);
        UJellyBell::Listen();
        FWorldDelegates::OnWorldInitializedActors.AddStatic(&InstallScannerIcons);
        UE_LOG(LogTemp,Display,TEXT("SlimeInstead: creature and content checks passed, mode handler ready"));
#endif
    }
};
IMPLEMENT_MODULE(FSlimeInsteadModule,SlimeInsteadRuntime)
