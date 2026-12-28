#include "SunforgeFX.h"
#include "Field.h"
#include "SunforgeMotion.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSunforgeLifeTest,"Flux.Effects.Sunforge",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FSunforgeLifeTest::RunTest(const FString&)
{
 using namespace Sunforge;
 int32 Count=0;
 for(float Size:{18.f,24.f,58.f,129.f,205.f})for(float Duration:{.29f,.44f,.65f,.78f})
 for(int Hz:{20,30,60,90,120,144,165,240})for(int J=0;J<Hz*2;++J){
  const float Age=float(J)/Hz;
  const auto P=Flight(Age,Duration,3.4f,2.7f,Size);
  const float U=Sat(Age/Duration);
  ++Count;
  if(!(FMath::IsFinite(P.Forward)&&FMath::IsFinite(P.Height)&&P.Opacity>=0&&P.Opacity<=1&&
   P.Forward>=0&&P.Forward<Size*3.4f*Duration&&P.Height>=0&&P.Height<Size*2.7f*Duration&&
   (Age<Duration||P.Opacity==0)&&Envelope(U)>=0&&Envelope(U)<=1&&Spark(U)>=0&&Spark(U)<=1)){
    AddError(FString::Printf(TEXT("Invalid sample size=%.1f time=%.4f hz=%d"),Size,Age,Hz));return false;
  }
 }
 UE_LOG(LogTemp,Display,TEXT("Sunforge motion samples=%d"),Count);
 return TestTrue(TEXT("Lamp limits"),Soft(0)==0&&Soft(50)<Soft(100)&&Soft(100)==1.f&&
   Width(0)==18.f&&Width(9999)==205.f&&Envelope(1)==0&&Spark(1)==0);
}
#endif

#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"
void FluxSunforgeTrial(AField& F,float Previous)
{
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  int32 Checks=0,Views=0,Peak=0,Ticks=0,Frames=0,High=0;
  float HP=0,EnemyHP=0;
  double Last=0,Total=0;
  bool Finished=false;
  TArray<double> Sample;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Finished)return;
 const float T=F.Clock;
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Flags=FCommandLine::Get();
 auto& FX=F.Pyro;
 const auto Stats=FX.Check();
 auto End=[&](bool Good){
  S.Finished=true;F.TrialFail|=!Good;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Sunforge complete FAIL checks=%d t=%.2f"),S.Checks,T);}
  else{
   S.Sample.Sort();
   const double P95=S.Sample.Num()?S.Sample[FMath::Min(S.Sample.Num()-1,int(S.Sample.Num()*.95))]:0.;
   UE_LOG(LogTemp,Display,TEXT("Sunforge complete PASS checks=%d views=%d peak=%d dropped=%d frames=%d p95WallMs=%.3f meanWallMs=%.3f"),
    S.Checks,S.Views,S.Peak,S.High,S.Frames,P95,S.Total/FMath::Max(1,S.Sample.Num()));
  }
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||!PC||!F.P||
    F.Dead||T>12||F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||
    !FParse::Param(Flags,TEXT("FluxSunforge"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
    !FParse::Param(Flags,TEXT("RenderOffscreen"))){End(false);return;}
 auto At=[&](float Time){return Previous<Time&&Time<=T;};
 auto Test=[&](bool Pass,const TCHAR* Text){
  ++S.Checks;
  if(!Pass){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Sunforge FAIL %s t=%.2f live=%d sheet=%d light=%d quads=%d hot=%d arcs=%d built=%d"),
    Text,T,Stats.Live,Stats.Sheet,Stats.Light,Stats.Quads,Stats.Hot,Stats.Arcs,Stats.Built);
  }
  return Pass;
 };
 auto Photo=[&](const TCHAR* Name){
  ++S.Views;
  if(FParse::Param(Flags,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Sunforge"))+Name+TEXT(".png")),false,false);
 };
 if(At(.18f)){
  auto& P=*F.P;
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=12;P.Wave=1;
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.Aim=0;
  if(!Test(F.Bots.Num()==1,TEXT("arena bootstrap")))return;
  auto& V=F.Bots[0];V.Stun=88;V.Attack=99;
  V.Pos=V.Prev=F.Nav.OnFloor(FVector(1220,320,0));V.Turn=180;F.Anim(V,.016f,0);
  S.HP=F.HP;S.EnemyHP=V.HP;
  F.Tune[6]=1;F.OutputCab.Applied.Flash=100;
  PC->SetControlRotation(FRotator(-2,0,0));
 }
 if(T<.25f)return;
 ++S.Frames;
 if(!Test(Stats.Built<=1&&Stats.Live>=0&&Stats.Live<=FSunforgeFX::MaxLive&&Stats.Quads<=FSunforgeFX::MaxQuads,
   TEXT("render budget")))return;
 S.Peak=FMath::Max(S.Peak,Stats.Peak);
 S.High=FMath::Max(S.High,Stats.Dropped);
 const FVector West(775,-215,9),East(960,158,9),Head(818,-58,362);
 auto CastPair=[&](){
  FX.Fire(F,West,128);
  FX.Arc(F,Head,West+FVector(0,0,53),1.52f);
  FX.Arc(F,Head,East+FVector(0,0,17),1.84f,true);
 };
 if(At(.40f)){
  Test(!Stats.Built&&!Stats.Live&&!Stats.Light,TEXT("lazy"));
  FX.Fire(F,West,131);
 }
 if(At(.61f)){
  Test(Stats.Hot==1&&Stats.Sheet&&Stats.Light&&Stats.Quads>10,TEXT("ignition"));
  Photo(TEXT("Plume"));
 }
 if(At(1.51f)){
  Test(Stats.Live==0&&!Stats.Sheet&&!Stats.Light,TEXT("effect complete"));
  FX.Arc(F,West+FVector(0,0,113),East+FVector(0,0,156),1.34f);
  FX.Hit(F,East,120,Sunforge::EMark::Storm);
 }
 if(At(1.62f)){
  Test(Stats.Arcs>=2&&Stats.Quads>20&&Stats.Light,TEXT("return stroke"));
  Photo(TEXT("Storm"));
 }
 if(At(2.58f))CastPair();
 if(At(2.71f)){
  Test(Stats.Live==3&&Stats.Sheet&&Stats.Quads>30,TEXT("paired arcs"));
  Photo(TEXT("Mix"));
 }
 if(At(3.70f)){
  F.OutputCab.Applied.Flash=25;F.Tune[6]=0;
  CastPair();
 }
 if(At(3.84f)){
  Test(!Stats.Light&&Stats.Live==3&&Stats.Sheet&&Stats.Quads<Stats.Peak,TEXT("reduced motion"));
  Photo(TEXT("Quiet"));
 }
 if(At(4.03f)){
  F.OutputCab.Applied.Flash=0;CastPair();
 }
 if(At(4.18f)){
  Test(!Stats.Light&&!Stats.Live&&!Stats.Sheet&&Stats.Quads==0,TEXT("disable flash"));
  Photo(TEXT("Off"));
 }
 if(At(4.45f)){
  F.OutputCab.Applied.Flash=100;F.Tune[6]=1;
  for(int J=0;J<45;++J)FX.Fire(F,West+FVector((J/6)*270,(J%6)*105,0),64);
 }
 if(At(4.63f)){
  Test(Stats.Live==FSunforgeFX::MaxLive&&Stats.Dropped==27&&Stats.Peak==FSunforgeFX::MaxQuads,TEXT("stress bound"));
  Photo(TEXT("Limit"));
 }
 if(T>=5.7f&&T<=8.f){
  if(S.Ticks++%4==0)CastPair();
  const double Now=FPlatformTime::Seconds();
  if(S.Last>0){const double Ms=1000.*(Now-S.Last);S.Sample.Add(Ms);S.Total+=Ms;}
  S.Last=Now;
 }
 if(At(9.23f)){
  Test(Stats.Live==0&&!Stats.Light&&!Stats.Sheet&&Stats.Built==1&&Stats.Hot>8,TEXT("reuse and fade"));
  Test(F.Bots.Num()==1&&F.Bots[0].HP==S.EnemyHP&&F.HP==S.HP,TEXT("no additional combat hits"));
  F.Sector();F.Spawn=999;
  const auto Clean=F.Pyro.Check();
  Test(!Clean.Built&&!Clean.Live&&!Clean.Sheet&&!Clean.Light,TEXT("travel cleanup"));
  End(true);
 }
}
#endif
