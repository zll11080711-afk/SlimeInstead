#include "JellyBell.h"
#include "Creature/FGCreature.h"
#include "FGGameUserSettings.h"
#include "AI/FGCreatureController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/Pawn.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"
#include "AkAudioEvent.h"
#include "Patching/NativeHookManager.h"

enum class EJellySound : uint8 { Step, Dew, Notice, Stretch, Jump, Land, Fizz, Pop };
namespace {
using ESound=EJellySound;
int32 VoiceCount=0;
// Exact names from this game's audio registry. Do not include gear, VO,
// ambient hazards, stop events or the AudioBus as a whole.
bool IsStinger(FName Event)
{
    static const TSet<FName> Cues={
        TEXT("Play_BabyStinger_Attack"),
        TEXT("Play_BabyStinger_Die"),
        TEXT("Play_BabyStinger_Footsteps"),
        TEXT("Play_BabyStinger_Footsteps_Slither"),
        TEXT("Play_BabyStinger_Hurt"),
        TEXT("Play_Stinger_Attack_02"),
        TEXT("Play_Stinger_Die_01"),
        TEXT("Play_Stinger_FootstepTest"),
        TEXT("Play_Stinger_FootstepTest_Slither"),
        TEXT("Play_Stinger_Hurt"),
        TEXT("Play_Stinger_Leap_Attack"),
        TEXT("Play_Stinger_Leap_Attack_Land"),
        TEXT("Play_AlphaStinger_Attack"),
        TEXT("Play_AlphaStinger_Die"),
        TEXT("Play_AlphaStinger_Footsteps"),
        TEXT("Play_AlphaStinger_Footsteps_Slither"),
        TEXT("Play_AlphaStinger_Gas_Cloud"),
        TEXT("Play_AlphaStinger_GasAttack"),
        TEXT("Play_AlphaStinger_Hurt"),
        TEXT("Play_AlphaStinger_Leap_Attack"),
        TEXT("Play_AlphaStinger_Leap_Land"),
        TEXT("Play_AlphaStinger_Leap_Scream")
    };
    return Cues.Contains(Event);
}
float Gain(){
    auto* User=UFGGameUserSettings::GetFGGameUserSettings();
    if(!User||!User->HasInitialized())return 0.f;
    float Result=1.f;
    for(const TCHAR* Key:{TEXT("RTPC.Menu_Volume_Master"),TEXT("RTPC.Menu_Volume_SoundEffects"),TEXT("RTPC.Menu_Volume_Creatures")}){
        if(User->FindUserSetting(Key))Result*=FMath::Clamp(User->GetFloatOptionValue(Key),0.f,1.f);
    }
    return Result;
}
}

void UJellyBell::Listen()
{
#if !WITH_EDITOR
    SUBSCRIBE_METHOD_VIRTUAL(UAkAudioEvent::PostOnGameObjectID,GetMutableDefault<UAkAudioEvent>(),
        [](auto& Scope,UAkAudioEvent* Event,AkGameObjectID,const FOnAkPostEventCallback*,AkCallbackFunc,void*,AkCallbackType,FWaitEndOfEventAction* Wait,EAkAudioContext){
            if(!IsInGameThread()||VoiceCount<=0||!IsValid(Event)||Wait||!IsStinger(Event->GetFName()))return;
            static auto* Mode=IConsoleManager::Get().FindConsoleVariable(TEXT("FG.ArachnophobiaMode"));
            if(Mode&&Mode->GetInt())Scope.Override(AkPlayingID(0));
        });
#endif
}

void UJellyBell::SetupVoice()
{
    if(!GetWorld()||!GetWorld()->AllowAudioPlayback())return;
    for(const TCHAR* Key:{TEXT("Step"),TEXT("Dew"),TEXT("Notice"),TEXT("Stretch"),TEXT("Jump"),TEXT("Land"),TEXT("Fizz"),TEXT("Pop")}){
        FString Path=FString::Printf(TEXT("/SlimeInstead/S_%s.S_%s"),Key,Key);
        auto* Clip=LoadObject<USoundWave>(nullptr,*Path);
        if(!Clip){Clips.Reset();return;}
        Clips.Add(Clip);
    }
    Voice=NewObject<UAudioComponent>(GetOwner(),NAME_None,RF_Transient);
    Voice->bAutoActivate=false;
    Voice->bAutoDestroy=false;
    Voice->bStopWhenOwnerDestroyed=true;
    Voice->bAllowSpatialization=true;
    Voice->SetOverrideAttenuation(true);
    Voice->AttenuationOverrides.bAttenuate=true;
    Voice->AttenuationOverrides.bSpatialize=true;
    Voice->AttenuationOverrides.AttenuationShape=EAttenuationShape::Sphere;
    Voice->AttenuationOverrides.AttenuationShapeExtents=FVector(240.f,0.f,0.f);
    Voice->AttenuationOverrides.FalloffDistance=2510.f;
    Voice->SetupAttachment(GetAttachParent());
    Voice->RegisterComponent();
    if(Voice->IsRegistered())++VoiceCount;
    else{Voice->DestroyComponent();Voice=nullptr;}
}

void UJellyBell::OnComponentDestroyed(bool Destroying)
{
    if(Voice){
        --VoiceCount;
        if(IsValid(Voice)){Voice->Stop();Voice->DestroyComponent();}
        Voice=nullptr;
    }
    Super::OnComponentDestroyed(Destroying);
}

void UJellyBell::PlayCue(ESound Which)
{
    if(!IsValid(Voice)||Popped||!Clips.IsValidIndex(int32(Which))||!IsValid(Clips[int32(Which)]))return;
    const double Now=GetWorld()->GetTimeSeconds();
    if(Which==ESound::Step){
        Alternate=!Alternate;
        if(Alternate)Which=ESound::Dew;
    }
    if(Which==ESound::Fizz){
        if(Now-LastGas<1.65)return;
        LastGas=Now;
    }
    if(Which==ESound::Pop)Popped=true;
    auto* Clip=Clips[int32(Which)].Get();
    if(Voice->IsPlaying()&&Voice->Sound==Clip&&Now<BusyUntil)return;
    // Nearby groups get one alert. Only movement and alerts are shared.
    const bool Footfall=Which==ESound::Step||Which==ESound::Dew;
    if(Footfall)BusyUntil=Now+.43;
    const double Real=FPlatformTime::Seconds();
    static double AlertTime=0.,StepTime=0.;
    if((Which==ESound::Notice&&Real<AlertTime)||(Footfall&&Real<StepTime))return;
    if(!UGameplayStatics::AreAnyListenersWithinRange(this,GetComponentLocation(),2850.f))return;
    const float Level=Gain();
    if(Level<.001f)return;
    if(Which==ESound::Notice)AlertTime=Real+1.65;
    if(Footfall)StepTime=Real+.21;
    const float Pitch=(Type==0?1.1f:Type==1?1.f:.87f)+.021f*FMath::Sin(Seed+float(Now)*2.31f);
    BusyUntil=Now+(Footfall?.43:FMath::Max(.23,double(Clip->GetDuration()/Pitch)-.04));
    Voice->Stop();
    Voice->SetSound(Clip);
    Voice->SetVolumeMultiplier(Level*(Footfall?.245f:Which==ESound::Fizz?.607f:.44f));
    Voice->SetPitchMultiplier(Pitch);
    Voice->Play();
}

void UJellyBell::TickVoice(AFGCreature* Creature,bool Airborne,bool Died)
{
    if(Died){PlayCue(ESound::Pop);return;}
    const double Now=GetWorld()->GetTimeSeconds();
    // The animals themselves supply the position. No camera-based guesses
    // or searches over nearby actors, even when several share one cave.
    auto* Motion=Creature->GetCurrentMontage();
    const FName Action=Motion?Motion->GetFName():NAME_None;
    if(Action!=LastAction){
        LastAction=Action;
        StretchAt=0;
        if(Motion){
            const FString Name=Action.ToString();
            if(Name.Contains(TEXT("Gas")))PlayCue(ESound::Fizz);
            else if(Name.Contains(TEXT("Leap"))&&Name.Contains(TEXT("Start")))StretchAt=Now+.37;
            else if(Name.Contains(TEXT("Leap"))&&Name.Contains(TEXT("Loop")))PlayCue(ESound::Jump);
            else if(Name.StartsWith(TEXT("Attack_")))PlayCue(ESound::Jump);
        }
    }
    if(StretchAt>0.&&Now>=StretchAt){PlayCue(ESound::Stretch);StretchAt=0.;}
    if(Airborne&&!WasAirborne&&Creature->GetVelocity().Z>75.f)PlayCue(ESound::Jump);
    // LeapAttack_Land can start well above a ledge. Only actual contact gets a thump.
    if(!Airborne&&WasAirborne)PlayCue(ESound::Land);
    if(!Airborne&&!Motion&&Now>=BusyUntil&&Creature->GetVelocity().SizeSquared2D()>22500.)
        PlayCue(ESound::Step);
    if(Now<NextSense)return;
    NextSense=Now+.12;
    if(Voice->IsPlaying()&&Gain()<.001f)Voice->FadeOut(.045f,0.f);
    auto* Brain=Creature->GetCreatureController();
    const auto* Target=Brain?Cast<APawn>(Brain->GetCurrentTarget()):nullptr;
    const bool SeesPlayer=Target&&Target->IsPlayerControlled();
    if(SeesPlayer&&!Aware&&Now>=NoticeAfter){
        if(Now>BusyUntil||Voice->Sound==Clips[0]||Voice->Sound==Clips[1])PlayCue(ESound::Notice);
        NoticeAfter=Now+6.;
    }
    Aware=SeesPlayer;
}
