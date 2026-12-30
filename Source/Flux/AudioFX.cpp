#include "AudioFX.h"
#include "AcousticBank.h"
#include "OutputRules.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"

namespace FluxPCM
{
    constexpr int32 SoundCount=FluxAcoustic::Total, Rate=48000;

    // Only called from the game thread. Never share procedural FIFOs.
    static const TArray<uint8>* Read(int32 Id)
    {
        static TArray<uint8> Samples[SoundCount];
        if(Id<0||Id>=SoundCount||Id==204||Id==435||Id==518)return nullptr;
        TArray<uint8>& Data=Samples[Id];
        if(Data.IsEmpty())
        {
            const FString File=FPaths::ProjectContentDir()/TEXT("Audio")/FString::Printf(TEXT("%02d.pcm"),Id);
            if(!FFileHelper::LoadFileToArray(Data,*File)||Data.IsEmpty()||Data.Num()%2)
            {
                Data.Reset();
                return nullptr;
            }
        }
        return &Data;
    }
    static USoundWaveProcedural* Make(UWorld* World,int32 Id,bool Loop=false)
    {
        if(!World||!World->AllowAudioPlayback())return nullptr;
        const auto* Data=Read(Id);
        if(!Data)return nullptr;
        auto* Wave=NewObject<USoundWaveProcedural>();
        Wave->SetSampleRate(Rate);
        Wave->NumChannels=1;
        Wave->Duration=Loop?INDEFINITELY_LOOPING_DURATION:float(Data->Num())/(Rate*sizeof(int16));
        Wave->QueueAudio(Data->GetData(),Data->Num());
        return Wave;
    }
    static FSoundAttenuationSettings Falloff(float Reach)
    {
        FSoundAttenuationSettings S;
        S.bAttenuate=true;
        S.bSpatialize=true;
        S.AttenuationShape=EAttenuationShape::Sphere;
        S.AttenuationShapeExtents=FVector(110.f,0.f,0.f);
        S.FalloffDistance=FMath::Max(1.f,Reach-110.f);
        return S;
    }
}

namespace FluxOutput
{
 // Game-thread only. Multipliers remain authored values, so changing the
 // slider repeatedly (even through zero) cannot compound rounding errors.
 struct FVoice
 {
  TWeakObjectPtr<UAudioComponent> Component;
  float Base=1;
  bool Room=false;
 };
 struct FBus
 {
  TWeakObjectPtr<UWorld> World;
  TArray<FVoice> Voices;
  FluxAcoustic::FSequence Takes;
  float Effects=1.f,Rooms=1.f;
  void Prepare(UWorld* Current)
  {
   if(World.Get()==Current)return;
   Voices.Reset();Takes.Reset();World=Current;Effects=Rooms=1.f;
  }
  void Trim()
  {
   Voices.RemoveAllSwap([](const FVoice& V){auto* C=V.Component.Get();return !C||!C->IsActive();},EAllowShrinking::No);
  }
  void Add(UAudioComponent* Audio,float Base,bool Room)
  {
   if(!Audio)return;
   if(Voices.Num()>=64&&Voices.Num()%32==0)Trim();
   FVoice& V=Voices.AddDefaulted_GetRef();V.Component=Audio;V.Base=Base;V.Room=Room;
  }
 };
 static FBus Bus;
 static TWeakObjectPtr<UAudioComponent> Preview;
 static void StopPreview()
 {
  if(auto* Old=Preview.Get())Old->Stop();
  Preview.Reset();
 }
 void Mix(UWorld* World,int Master,int Effects)
 {
  StopPreview();
  Bus.Prepare(World);
  Bus.Effects=Volume(Master,Effects,false);
  Bus.Rooms=Volume(Master,Effects,true);
  Bus.Trim();
  for(auto& Entry:Bus.Voices)if(auto* C=Entry.Component.Get())
   C->SetVolumeMultiplier(Entry.Base*(Entry.Room?Bus.Rooms:Bus.Effects));
 }
 void Sample(UWorld* World,int Master,int Effects)
 {
  StopPreview();
  const float Gain=.48f*Volume(Master,Effects,false);
  if(Gain<=0)return;
  if(auto* Voice=FluxPCM::Make(World,13))
   if(auto* C=UGameplayStatics::SpawnSound2D(World,Voice,Gain)){
    Preview=C;
    C->StopDelayed(Voice->Duration+.05f);
   }
 }
}

UAudioComponent* FluxSound(UWorld* World,int32 Id)
{
    return FluxSoundAtGain(World,Id,.58f);
}

UAudioComponent* FluxSoundAtGain(UWorld* World,int32 Id,float Gain)
{
    if(!World||Gain<=0)return nullptr;
    FluxOutput::Bus.Prepare(World);
    if(FluxOutput::Bus.Effects<=0||!World->AllowAudioPlayback())return nullptr;
    const int Take=FluxOutput::Bus.Takes.Choose(Id,World->GetTimeSeconds());
    if(Take<0)return nullptr;
    auto* Voice=FluxPCM::Make(World,Take);
    if(!Voice&&Take!=Id)Voice=FluxPCM::Make(World,Id);
    if(!Voice)return nullptr;
    const float Pitch=Id<10||Id==14||(Id>=FluxAcoustic::Hard&&Id<=FluxAcoustic::Dash)?
      .973f+.054f*float(FluxOutput::Bus.Takes.State>>16)/65535.f:1.f;
    if(auto* Audio=UGameplayStatics::SpawnSound2D(World,Voice,Gain*FluxOutput::Bus.Effects,Pitch))
    {
        FluxOutput::Bus.Add(Audio,Gain,false);
        Audio->StopDelayed(Voice->Duration/Pitch+.05f);
        return Audio;
    }
    return nullptr;
}

UAudioComponent* FluxWorldSound(UWorld* World,int32 Id,FVector Location,float Gain,float Reach)
{
    if(!World||Gain<=0||Reach<=0)return nullptr;
    FluxOutput::Bus.Prepare(World);
    if(FluxOutput::Bus.Effects<=0||!World->AllowAudioPlayback())return nullptr;
    const int Take=Id>=FluxAcoustic::Hard&&Id<=FluxAcoustic::Dash?
        FluxOutput::Bus.Takes.Choose(Id,World->GetTimeSeconds()):Id;
    auto* Voice=FluxPCM::Make(World,Take);
    if(!Voice)return nullptr;
    auto* Settings=NewObject<USoundAttenuation>(Voice);
    Settings->Attenuation=FluxPCM::Falloff(Reach);
    auto* Audio=UGameplayStatics::SpawnSoundAtLocation(World,Voice,Location,FRotator::ZeroRotator,Gain*FluxOutput::Bus.Effects,1.f,0.f,Settings);
    FluxOutput::Bus.Add(Audio,Gain,false);
    if(Audio)Audio->StopDelayed(Voice->Duration+.05f);
    return Audio;
}

void FFluxRoomLoop::Begin(AActor* Anchor,int32 Id,FVector Location,float Gain,float Reach)
{
    if(!IsValid(Anchor)||!Anchor->GetRootComponent()||Voice.IsValid()||Gain<=0)return;
    auto* Wave=FluxPCM::Make(Anchor->GetWorld(),Id,true);
    if(!Wave)return;
    auto* Source=NewObject<UAudioComponent>(Anchor);
    Source->SetAutoActivate(false);
    Source->bStopWhenOwnerDestroyed=true;
    Source->bAutoDestroy=true;
    Source->bAllowSpatialization=true;
    Source->SetOverrideAttenuation(true);
    Source->SetAttenuationOverrides(FluxPCM::Falloff(Reach));
    Source->SetupAttachment(Anchor->GetRootComponent());
    Source->SetRelativeLocation(Anchor->GetActorTransform().InverseTransformPosition(Location));
    FluxOutput::Bus.Prepare(Anchor->GetWorld());
    Wave->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
    Source->SetVolumeMultiplier(FluxOutput::Bus.Rooms);
    Source->SetSound(Wave);
    Source->RegisterComponent();
    Source->FadeIn(.45f,Gain);
    FluxOutput::Bus.Add(Source,1.f,true);
    Voice=Wave;
    Cue=Id;
}

void FFluxRoomLoop::Feed()
{
    // Keep at least 2s available. A single refill serves the next ~7s.
    auto* Wave=Voice.Get();
    if(!Wave||Wave->GetAvailableAudioByteCount()>=4*FluxPCM::Rate)return;
    if(const auto* Data=FluxPCM::Read(Cue))Wave->QueueAudio(Data->GetData(),Data->Num());
}
