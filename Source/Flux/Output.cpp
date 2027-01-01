#include "OutputRules.h"
#include "AdaptiveLens.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "DynamicResolutionState.h"
#include "Aperture.h"
#include "OutputSettings.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"

namespace FluxOutput
{
 FLinearColor Ink(int32 Index,int Level)
 {
  static const FLinearColor Colors[]={FLinearColor(12,2,.08f),FLinearColor(.04f,4,7),FLinearColor(8,.1f,.28f),FLinearColor(4,.3f,8),FLinearColor(.2f,5,2)};
  return Colors[Index]*Signal(Level);
 }
 void Mix(UWorld* World,int Master,int Effects);
 void Sample(UWorld* World,int Master,int Effects);
 static TWeakObjectPtr<UWorld> AdjustedWorld;
 static float Impact=1;
 float WorldLamp(const UWorld* World)
 {
  return World&&AdjustedWorld.Get()==World?Impact:1.f;
 }
 static bool Live(const AField& F)
 {
  const UWorld* World=F.GetWorld();
  return World&&World->WorldType==EWorldType::Game&&!GIsEditor&&!IsRunningCommandlet()&&
   !GIsAutomationTesting&&!F.Test&&!F.Automation&&!F.TrialMode&&!FApp::IsUnattended()&&
   !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&
   !FParse::Param(FCommandLine::Get(),TEXT("NullRHI"));
 }
 static void SetOption(const TCHAR* Key,FOverride& O,bool Requested,int Value,int Units=1)
 {
  if(!Requested&&!O.Active)return;
  auto* CVar=IConsoleManager::Get().FindConsoleVariable(Key);
  if(!CVar||(CVar->GetFlags()&ECVF_ReadOnly))return;
  constexpr auto Priority=ECVF_SetByGameOverride;
  const uint32 Reason=uint32(CVar->GetFlags())&uint32(ECVF_SetByMask);
  if(Reason==uint32(ECVF_SetByDeviceProfile)&&!O.Active)return;
  if(O.Active&&Reason>uint32(Priority)){
   CVar->Unset(Priority);
   O.Active=false;
   return;
  }
  // t.MaxFPS and r.ScreenPercentage use float storage, r.VSync is an int.
  const bool Ours=Reason==uint32(Priority)&&CVar->GetFloat()==float(O.Last)/Units;
  switch(O.Next(Requested,Value,Reason<uint32(Priority),Ours)){
   case FOverride::EAction::Set:
    if(Units==1)CVar->Set(Value,Priority);
    else CVar->Set(float(Value)/Units,Priority);
    break;
   case FOverride::EAction::Restore:CVar->Unset(Priority);break;
   default:break;
  }
 }
 static bool MayAdjust(const TCHAR* Name,const FOverride& Item)
 {
  const auto* CV=IConsoleManager::Get().FindConsoleVariable(Name);
  if(!CV||CV->GetFlags()&ECVF_ReadOnly)return false;
  const uint32 Flags=uint32(CV->GetFlags())&uint32(ECVF_SetByMask);
  return (Flags<uint32(ECVF_SetByGameOverride)&&Flags!=uint32(ECVF_SetByDeviceProfile))||
   (Flags==uint32(ECVF_SetByGameOverride)&&Item.Active);
 }
 static void Resolution(AField& F,const FOutputSettings& S)
 {
  // Let Unreal use GPU timestamps. Never infer GPU cost from a loading
  // hitch, force the game to wait for a query, or resize the HUD.
  static FOverride Mode,Minimum,Maximum,TimeBudget,Scale;
  const bool Requested=FluxLens::Automatic(S.Scale);
  int32 Width=0,Height=0;
  if(Requested)if(auto* PC=Cast<APlayerController>(F.GetController()))PC->GetViewportSize(Width,Height);
  F.OutputCab.Viewport.Track(Width,Height,S.Scale);
  bool Supported=false;
  if(GEngine&&Requested)
  {
   FDynamicResolutionStateInfos Info;
   GEngine->GetDynamicResolutionCurrentStateInfos(Info);
   Supported=Info.Status!=EDynamicResolutionStatus::Unsupported&&Info.Status!=EDynamicResolutionStatus::DebugForceEnabled;
  }
  const bool Free=Requested&&MayAdjust(TEXT("r.DynamicRes.OperationMode"),Mode)&&
    MayAdjust(TEXT("r.ScreenPercentage"),Scale)&&MayAdjust(TEXT("r.DynamicRes.FrameTimeBudget"),TimeBudget)&&
    MayAdjust(TEXT("r.DynamicRes.MinScreenPercentage"),Minimum)&&MayAdjust(TEXT("r.DynamicRes.MaxScreenPercentage"),Maximum);
  const bool Adaptive=Free&&Supported;
  if(!Adaptive)SetOption(TEXT("r.DynamicRes.OperationMode"),Mode,false,0);
  const int Manual=Free&&!Supported?FluxLens::Fallback(Width,Height,S.Scale):S.Scale;
  SetOption(TEXT("r.ScreenPercentage"),Scale,ScaleSupported(Manual),Manual);
  SetOption(TEXT("r.DynamicRes.FrameTimeBudget"),TimeBudget,Adaptive,FluxLens::BudgetMicros(S.Scale,S.Cap),1000);
  SetOption(TEXT("r.DynamicRes.MinScreenPercentage"),Minimum,Adaptive,FluxLens::Floor(Width,Height,S.Scale));
  SetOption(TEXT("r.DynamicRes.MaxScreenPercentage"),Maximum,Adaptive,100);
  if(Adaptive)SetOption(TEXT("r.DynamicRes.OperationMode"),Mode,true,2);
 }
 static void Picture(AField& F,const FOutputSettings& Settings)
 {
  static FOverride AA;
  const int32 Policy=FluxAperture::Edges(FluxLens::EdgeChoice(Settings.Edges,Settings.Scale));
  Resolution(F,Settings);
  SetOption(TEXT("r.AntiAliasingMethod"),AA,Policy>=0,Policy);
  FluxAperture::Apply(F.GetWorld(),Settings.Lighting);
 }
 static void Comfort(AField& F,int Level)
 {
  AdjustedWorld=F.GetWorld();
  Impact=Lamp(Level);
  // BeginPlay may still be creating the palette. Rebase on authored colour,
  // never on a previously attenuated material. Ribbons and live beams share it.
  for(int32 I=0;I<5&&I<F.Paints.Num();++I){
   if(F.Paints[I])F.Paints[I]->SetVectorParameterValue(TEXT("Color"),Ink(I,Level));
  }
  if(Level<100){
   if(F.FlashLight)F.FlashLight->SetIntensity(0);
   if(F.SpellLight)F.SpellLight->SetIntensity(0);
  }
  if(!F.Eye)return;
  auto& Post=F.Eye->PostProcessSettings;
  static TWeakObjectPtr<UCameraComponent> Adjusted;
  static bool OldOverride=false;
  static float OldBloom=0;
  if(Level<100){
   if(Adjusted.Get()!=F.Eye.Get()){
    Adjusted=F.Eye.Get();OldOverride=Post.bOverride_BloomIntensity;OldBloom=Post.BloomIntensity;
   }
   Post.bOverride_BloomIntensity=true;
   Post.BloomIntensity=OldOverride?FMath::Min(OldBloom,Bloom(Level)):Bloom(Level);
  }else if(Adjusted.Get()==F.Eye.Get()){
   Post.bOverride_BloomIntensity=OldOverride;Post.BloomIntensity=OldBloom;
   Adjusted.Reset();
  }
 }
}

void FOutputCabinet::ResizeIfNeeded(AField& F,APlayerController& PC)
{
 // Armed only by the live renderer or an isolated optical test in Picture.
 // Never go through Init here, which would reset a pending menu draft.
 if(!Viewport.Applied)return;
 int32 X=0,Y=0;
 PC.GetViewportSize(X,Y);
 if(Viewport.Changed(X,Y,Applied.Scale))FluxOutput::Resolution(F,Applied);
}

void FluxApplyOutput(AField& F,const FOutputSettings& Settings)
{
 if(!FluxOutput::Live(F)){
#if WITH_EDITOR && !UE_BUILD_SHIPPING
  // Only the optical A/B comparison exercises the renderer in a disposable
  // editor world. Never read or write user settings here.
  if(F.Test&&F.TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxAperture"))&&
     FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
   FluxOutput::Picture(F,Settings);
#endif
  return;
 }
 FluxOutput::Picture(F,Settings);
 static FluxOutput::FOverride Frame,Sync;
 FluxOutput::SetOption(TEXT("t.MaxFPS"),Frame,FluxOutput::CapSupported(Settings.Cap),FMath::Max(0,Settings.Cap));
 FluxOutput::SetOption(TEXT("r.VSync"),Sync,Settings.Sync==1||Settings.Sync==2,Settings.Sync==2?1:0);
 FluxOutput::Mix(F.GetWorld(),Settings.Master,Settings.Effects);
 FluxOutput::Comfort(F,Settings.Flash);
}
int32 FluxRenderEstimate()
{
 if(!GEngine)return 0;
 FDynamicResolutionStateInfos Status;
 GEngine->GetDynamicResolutionCurrentStateInfos(Status);
 if(Status.Status!=EDynamicResolutionStatus::Enabled)return 0;
 const float Amount=Status.ResolutionFractionApproximations[GDynamicPrimaryResolutionFraction];
 return Amount>0&&Amount<=1.01f?FMath::RoundToInt(Amount*100.f):0;
}

void FluxPreviewSound(AField& F,const FOutputSettings& Settings)
{
 if(FluxOutput::Live(F))FluxOutput::Sample(F.GetWorld(),Settings.Master,Settings.Effects);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxOutputPolicy,"Flux.Production.Output",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxOutputPolicy::RunTest(const FString&)
{
 using namespace FluxOutput;
 FOverride Item;
 using E=FOverride::EAction;
 TestTrue(TEXT("stock no write"),Item.Next(false,0,true,false)==E::Keep);
 TestTrue(TEXT("respect command line"),Item.Next(true,60,false,false)==E::Keep);
 TestTrue(TEXT("apply"),Item.Next(true,60,true,false)==E::Set);
 TestTrue(TEXT("idempotent"),Item.Next(true,60,false,true)==E::Keep);
 TestTrue(TEXT("stock restores"),Item.Next(false,0,false,true)==E::Restore);
 TestTrue(TEXT("room survives effects mute"),Volume(100,0,true)==1.f&&Volume(100,0,false)==0.f);
 TestTrue(TEXT("mute all"),Volume(0,100,true)==0.f&&Volume(0,100,false)==0.f);
 TestTrue(TEXT("retain warnings"),Lamp(0)==0&&Signal(0)>0&&Corona(0,true,true)>Corona(0,false,true));
 TestTrue(TEXT("neutral"),Lamp(100)==1&&Signal(100)==1&&Corona(100,false,false)==1);
 return true;
}
#endif
