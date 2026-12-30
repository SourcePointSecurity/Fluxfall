#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "AudioFX.h"
#include "AcousticBank.h"
#include "AudioDevice.h"
#include "AudioDeviceHandle.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "ISubmixBufferListener.h"
#include "Misc/ScopeLock.h"
#include "Sound/SoundWaveProcedural.h"

// A non-realtime master-submix observer. No recording is saved and no samples
// are sent to the output device. Check actual mixer output and procedural FIFO
// consumption rather than inferring playback from the existence of PCM files.
namespace FluxMixCheck
{
 struct FLevel {
  int64 Total=0,Clip=0,Pulses=0;
  double Energy=0;
  float Peak=0;
  int Channels=0,Rate=0;
  bool OK=true;
 };
 struct FProbe final:ISubmixBufferListener
 {
  FCriticalSection Access;
  FLevel Levels;
  bool IsRenderingAudio()const override{return true;}
  const FString& GetListenerName()const override{static const FString Id(TEXT("FluxSoundCheck"));return Id;}
  void OnNewSubmixBuffer(const USoundSubmix*,float* Data,int32 Size,int32 Channels,const int32 Rate,double) override
  {
   FScopeLock Guard(&Access);
   Levels.Rate=Rate;Levels.Channels=Channels;
   float High=0;
   for(int I=0;I<Size;++I){
    const float X=Data[I];Levels.OK&=FMath::IsFinite(X);
    High=FMath::Max(High,FMath::Abs(X));Levels.Clip+=FMath::Abs(X)>=.9999f;
    Levels.Energy+=double(X)*X;
   }
   Levels.Peak=FMath::Max(Levels.Peak,High);Levels.Total+=Size;Levels.Pulses+=High>.0001f;
  }
  FLevel Read(){FScopeLock Guard(&Access);return Levels;}
 };
 struct FListen {
  TStrongObjectPtr<USoundWaveProcedural> Wave;
  int Queued=0;
  bool Cleared=false;
 };
}
void FluxSoundTrial(AField& F,float Before)
{
 using namespace FluxMixCheck;
 struct FState {
  TSharedPtr<FProbe,ESPMode::ThreadSafe> Probe;
  TArray<FListen> Checks;
  int Voices=0,Drained=0,Miss=0,Next=928;
  bool Closed=false;
 };
 static FState R;
 if(R.Closed)return;
 const TCHAR* Args=FCommandLine::Get();
 auto Device=F.GetWorld()->GetAudioDevice();
 auto Stop=[&](bool OK){
  const auto L=R.Probe.IsValid()?R.Probe->Read():FLevel{};
  if(Device.IsValid()&&R.Probe.IsValid())Device->UnregisterSubmixBufferListener(R.Probe.ToSharedRef(),Device->GetMainSubmixObject());
  R.Closed=true;R.Checks.Reset();R.Probe.Reset();F.TrialFail|=!OK;
  UE_LOG(LogTemp,Display,TEXT("FluxSoundCheck complete %s launched=%d drained=%d missed=%d Hz=%d channels=%d samples=%lld activeBuffers=%lld peak=%.5f rms=%.5f clipped=%lld"),
   OK?TEXT("PASS"):TEXT("FAIL"),R.Voices,R.Drained,R.Miss,L.Rate,L.Channels,L.Total,L.Pulses,L.Peak,FMath::Sqrt(L.Energy/FMath::Max<int64>(L.Total,1)),L.Clip);
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.SaveFail||!Device.IsValid()||
  !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||
  !FParse::Param(Args,TEXT("DeterministicAudio"))||Device->GetRenderMode()!=Audio::EDeviceRenderMode::Deterministic){
  Stop(false);return;
 }
 if(!R.Probe.IsValid()){
  R.Probe=MakeShared<FProbe,ESPMode::ThreadSafe>();
  Device->RegisterSubmixBufferListener(R.Probe.ToSharedRef(),Device->GetMainSubmixObject());
 }
 for(auto& Watch:R.Checks)if(!Watch.Cleared&&Watch.Wave.IsValid()&&Watch.Wave->GetAvailableAudioByteCount()<Watch.Queued){
  Watch.Cleared=true;++R.Drained;Watch.Wave.Reset();
 }
 const float T=F.Clock;
 const float End=.4f+float(FluxAcoustic::Total-928)*.06f;
 const int Request=FMath::Clamp(928+FMath::FloorToInt((T-.4f)/.06f),928,FluxAcoustic::Total);
 while(R.Next<Request){
  const int Id=R.Next++;
  UAudioComponent* C=nullptr;
  if((Id>=1048&&Id<1068)||(Id>=FluxAcoustic::Fauna(1,0)&&Id<=FluxAcoustic::Morph(5)))
   C=FluxWorldSound(F.GetWorld(),Id,F.GetActorLocation()+FVector(210,80,60),.23f);
  else C=FluxSoundAtGain(F.GetWorld(),Id,.33f);
  auto* Wave=C?Cast<USoundWaveProcedural>(C->GetSound()):nullptr;
  if(!Wave){++R.Miss;UE_LOG(LogTemp,Warning,TEXT("FluxSoundCheck missing voice %d"),Id);continue;}
  auto& Watch=R.Checks.AddDefaulted_GetRef();Watch.Queued=Wave->GetAvailableAudioByteCount();Watch.Wave.Reset(Wave);
  ++R.Voices;
 }
 if(T>End+2.f){
  const auto L=R.Probe->Read();
  Stop(R.Drained==FluxAcoustic::Total-928&&!R.Miss&&R.Voices==R.Drained&&L.Total>200000&&L.OK&&L.Pulses>30&&L.Peak>.01f&&
    L.Rate>=32000&&L.Channels>=1&&L.Clip*1000<L.Total);
 }
}
#endif
