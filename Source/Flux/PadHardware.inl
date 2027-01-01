// Included by PadCheck.cpp in development builds only, to exercise the
// very same route query as the title. No platform-device or slot writes.
#include "PadHardware.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace PadDiagnostic
{
 using FluxRoute::EState;
 static constexpr int32 Samples=120;
 struct FEvidence
 {
  EState Route=EState::Waiting;
  int32 Player=INDEX_NONE,Connected=0,XInput=0,Routed=0;
  int32 Device=INDEX_NONE,Owner=INDEX_NONE;
  FString Detail;
  bool Same(const FEvidence& B)const{
   return Route==B.Route&&Player==B.Player&&Connected==B.Connected&&Detail==B.Detail;
  }
 };
 struct FWindow
 {
  FEvidence Current;
  int32 Frames=0,Observed=0,Ready=0,First=0,Changes=0,Drain=0;
  // Measure wall time independently of the editor's fixed simulation tick.
  double Start=0.,Previous=0.,Elapsed=0.,PeakInterval=0.,LostAt=0.,LongestDrop=0.;
  int32 Seconds=0,Losses=0,Restores=0;
  bool Done=false,Shots=false,Complete=false;
 };
 static FWindow Run;

 bool Selected()
 {
  static const bool Active=FParse::Param(FCommandLine::Get(),TEXT("FluxPadHardware"));
  return Active;
 }
 static const TCHAR* Name(EState State)
 {
  switch(State){
   case EState::Ready:return TEXT("ROUTED");
   case EState::Other:return TEXT("OTHER_USER");
   case EState::Unassigned:return TEXT("UNASSIGNED");
   case EState::Missing:return TEXT("NO_XINPUT");
   default:return TEXT("NO_LOCAL_PLAYER");
  }
 }
 static FEvidence Observe(APlayerController* PC)
 {
  FEvidence E;
  if(PC)E.Route=FluxRoute::Query(*PC);
  auto* Local=PC?PC->GetLocalPlayer():nullptr;
  if(Local&&Local->GetPlatformUserId().IsValid())E.Player=Local->GetPlatformUserId().GetInternalId();
  auto& Mapper=IPlatformInputDeviceMapper::Get();
  TArray<FInputDeviceId> IDs;
  Mapper.GetAllConnectedInputDevices(IDs);E.Connected=IDs.Num();
  static const FName Source(TEXT("XInputInterface")),Model(TEXT("XInputController"));
  for(auto Id:IDs){
   const auto Descriptor=FInputDeviceRegistry::FindDescriptor(Id);
   if(!Descriptor.IsSet()||Descriptor->InputDeviceName!=Source||Descriptor->HardwareDeviceIdentifier!=Model||
      Mapper.GetInputDeviceConnectionState(Id)!=EInputDeviceConnectionState::Connected)continue;
   const auto User=Mapper.GetUserForInputDevice(Id);
   const int32 Owner=User.IsValid()?User.GetInternalId():INDEX_NONE;
   const bool Routed=Local&&E.Player>=0&&User.IsValid()&&User!=Mapper.GetUserForUnpairedInputDevices()&&
    User==Local->GetPlatformUserId()&&GEngine&&PC->GetWorld()&&GEngine->GetLocalPlayerFromInputDevice(PC->GetWorld(),Id)==Local;
   if(!E.XInput||(Routed&&!E.Routed)){E.Device=Id.GetId();E.Owner=Owner;}
   ++E.XInput;if(Routed)++E.Routed;
   E.Detail+=FString::Printf(TEXT(" [engineId=%d owner=%d local=%d]"),Id.GetId(),Owner,int(Routed));
  }
  return E;
 }
 void Sample(AField& Field,APlayerController* PC)
 {
  if(Run.Done)return;
  const TCHAR* Cmd=FCommandLine::Get();
  if(!Field.Test||!Field.TrialMode||Field.Automation||!FParse::Param(Cmd,TEXT("FluxTrial"))||
     !FParse::Param(Cmd,TEXT("RenderOffscreen"))||FParse::Param(Cmd,TEXT("FluxPadCheck"))||
     FParse::Param(Cmd,TEXT("FluxResume"))||FParse::Param(Cmd,TEXT("FluxFirstLight"))){
   UE_LOG(LogTemp,Error,TEXT("FluxPadHardware invalid invocation: manual -FluxTrial -FluxPadHardware -RenderOffscreen required without other trials"));
   Run.Done=true;FPlatformMisc::RequestExit(false);return;
  }
  static SignalPad::FDiscovery Search;
  static int32 Refresh=0;
  if(!Run.Complete){
   const double At=FPlatformTime::Seconds();
   if(!Run.Frames){
    Run.Start=Run.Previous=At;
    FParse::Value(Cmd,TEXT("FluxObserveSeconds="),Run.Seconds);
    Run.Seconds=FMath::Clamp(Run.Seconds,0,600);
    Run.Shots=FParse::Param(Cmd,TEXT("FluxShots"));
    UE_LOG(LogTemp,Display,TEXT("FluxPadHardware manual observer begin samples=120 input=ignored simulation=off source=FInputDeviceRegistry mapper=IPlatformInputDeviceMapper"));
   }
   auto E=Observe(PC);
   Run.Elapsed=At-Run.Start;
   Run.PeakInterval=FMath::Max(Run.PeakInterval,At-Run.Previous);
   Run.Previous=At;
   if(Run.Frames&&Run.Current.Route==EState::Ready&&E.Route!=EState::Ready){
    Run.LostAt=At;++Run.Losses;
   }
   if(Run.Losses>Run.Restores){
    Run.LongestDrop=FMath::Max(Run.LongestDrop,At-Run.LostAt);
    if(E.Route==EState::Ready)++Run.Restores;
   }
   if(Search.Due(At)&&Search.Sample(At,E.Route==EState::Ready)&&FluxRoute::RequestRefresh())++Refresh;
   const bool Changed=Run.Frames&&!Run.Current.Same(E);
   ++Run.Frames;
   if(Changed)++Run.Changes;
   if(E.XInput)++Run.Observed;
   if(E.Route==EState::Ready){++Run.Ready;if(!Run.First)Run.First=Run.Frames;}
   Run.Complete=Run.Frames>=Samples&&Run.Elapsed>=Run.Seconds;
   if(Changed||Run.Frames==1||Run.Complete||Run.Frames%(Run.Seconds?300:30)==0)
    UE_LOG(LogTemp,Display,TEXT("FluxPadHardware frame=%d state=%s player=%d allConnected=%d xinput=%d routed=%d source=%s%s"),
     Run.Frames,Name(E.Route),E.Player,E.Connected,E.XInput,E.Routed,E.XInput?TEXT("XInputInterface/XInputController"):TEXT("none"),*E.Detail);
   Run.Current=MoveTemp(E);
   if(Run.Complete&&Run.Shots)
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("PadHardwareRoute.png"),false,false);
   return;
  }
  // Allow screenshot delivery without counting any additional samples.
  if(Run.Shots&&++Run.Drain<6)return;
  const auto& E=Run.Current;
  const auto Policy=IPlatformInputDeviceMapper::Get().GetCurrentDeviceMappingPolicy();
  UE_LOG(LogTemp,Display,TEXT("FluxPadHardware Win64 policy=%d refreshRequests=%d"),int32(Policy),Refresh);
  if(int32(Policy)!=3||(!Run.Observed&&Refresh<=0))
   UE_LOG(LogTemp,Error,TEXT("FluxPadHardware FAIL primary player policy or native rescan"));
  UE_LOG(LogTemp,Display,TEXT("FluxPadHardware window seconds=%d wallMs=%lld largestIntervalMs=%.2f losses=%d recovered=%d longestGapMs=%.2f"),
   Run.Seconds,static_cast<long long>(Run.Elapsed*1000.),Run.PeakInterval*1000.,Run.Losses,Run.Restores,Run.LongestDrop*1000.);
  UE_LOG(LogTemp,Display,TEXT("FluxPadHardware complete frames=%d observedFrames=%d routedFrames=%d firstRouted=%d transitions=%d final=%s player=%d engineId=%d owner=%d xinput=%d local=%d"),
   Run.Frames,Run.Observed,Run.Ready,Run.First,Run.Changes,Name(E.Route),E.Player,E.Device,E.Owner,E.XInput,E.Routed);
  Run.Done=true;
  FPlatformMisc::RequestExit(false);
 }
 void Draw(AFluxHUD& HUD,UCanvas& Canvas)
 {
  const auto& E=Run.Current;
  const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f),X=Canvas.SizeX*.5f,Y=Canvas.SizeY*.5f;
  const FLinearColor Ink(.004f,.012f,.023f),Panel(.012f,.036f,.061f),Cool(.55f,.72f,.84f),White(.94f,.98f,1.f);
  const FLinearColor Accent=E.Route==EState::Ready?FLinearColor(.13f,.94f,.83f):FLinearColor(1,.66f,.25f);
  auto Line=[&](const FString& Text,float Offset,float Size,FLinearColor C){
   FluxText(&Canvas,Text,X,Y+Offset*U,Size*U,C,true);
  };
  HUD.DrawRect(Ink,0,0,Canvas.SizeX,Canvas.SizeY);
  HUD.DrawRect(Panel,X-458*U,Y-219*U,916*U,438*U);
  const float Progress=FMath::Min(float(Run.Frames)/Samples,Run.Seconds?float(Run.Elapsed/Run.Seconds):1.f);
  HUD.DrawRect(Accent,X-458*U,Y-219*U,916*U*FMath::Min(Progress,1.f),4*U);
  Line(TEXT("FLUXFALL     /     LIVE ENGINE ROUTE     /     READ ONLY"),-181,19,Cool);
  Line(Name(E.Route),-129,41,Accent);
  Line(E.XInput?TEXT("XInputInterface     /     XInputController"):TEXT("No connected XInput descriptor"),-62,24,White);
  Line(FString::Printf(TEXT("Player  %d     /     Engine device  %d     /     Assigned user  %d"),E.Player,E.Device,E.Owner),-16,20,Cool);
  Line(FString::Printf(TEXT("Routed frames  %d of %d     /     Active local pads  %d"),Run.Ready,Run.Frames,E.Routed),33,23,White);
  Line(TEXT("Unreal device mapper and registry only. No controller events consumed."),100,18,Cool);
  if(Run.Seconds)
   Line(FString::Printf(TEXT("%.1f s   /   %d s      Route lost  %d      Restored  %d"),Run.Elapsed,Run.Seconds,Run.Losses,Run.Restores),136,18,Cool);
  else Line(TEXT("Button response and physical identity are untested."),136,18,Cool);
 }
}
