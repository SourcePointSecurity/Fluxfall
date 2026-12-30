#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "ShotCredit.h"
#include "Counterpoint.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "Kismet/GameplayStatics.h"

// Exercises the trigger stamp and the common contact path used by hitscan,
// expanding cones, piercing bolts and delayed launchers. No player slot.
void FluxBenchEventsTrial(AField& F,APlayerController& PC,float Before)
{
 namespace B=BenchRules;
 static int Tests=0,View=0;
 static bool Closed=false;
 if(Closed)return;
 auto Stop=[&](bool OK){
  Closed=true;F.TrialFail|=!OK;
  UE_LOG(LogTemp,Display,TEXT("BenchEvents complete %s checks=%d captures=%d"),OK?TEXT("PASS"):TEXT("FAIL"),Tests,View);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool OK,const TCHAR* Reason){
  if(!OK){UE_LOG(LogTemp,Error,TEXT("BenchEvents FAIL %s t=%.3f checks=%d"),Reason,F.Clock,Tests);Stop(false);}
  ++Tests;return OK;
 };
 const auto* Args=FCommandLine::Get();
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.SaveFail||F.P->SaveRevision()||
   !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))){Stop(false);return;}
 auto At=[&](float T){return Before<T&&F.Clock>=T;};
 auto Snap=[&](const TCHAR* Name){
  if(!FParse::Param(Args,TEXT("FluxShots")))return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Part"))+Name+TEXT(".png")),false,false);
  ++View;
 };
 auto& P=*F.P;
 auto& Bench=P.Bench;
 auto& FX=F.BenchFX;
 if(At(.14f)){
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=46;P.PetSlot=0;P.Spec=0;P.Wave=1;P.Hero=0;
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.Swap=0;F.Aim=0;
  PC.SetControlRotation(FRotator::ZeroRotator);
  if(!Check(F.Bots.Num()>0&&Bench.Total()==20,TEXT("first slot")))return;
  for(auto& Bot:F.Bots)Bot.Attack=99;
  auto& Target=F.Bots[0];
  Target.Pos=Target.Prev=F.Nav.OnFloor(F.GetActorLocation()+FVector(960,0,0));Target.HP=Target.Max=200000;Target.Turn=180;
  F.Anim(Target,.017f,0);
  P.Kills=2;FX.Credit(F,false);
  if(!Check(!FX.Last.Found()&&Bench.Receipts==0,TEXT("no early award")))return;
  P.Kills=3;FX.Credit(F,false);
  if(!Check(FX.Last.New()&&Bench.Total()==21&&FX.Visible>0&&Bench.Receipts==1&&Bench.Spares==1,TEXT("seeded kill drop")))return;
  F.Practice=true;FX.Credit(F,true);F.Practice=false;
  if(!Check(Bench.Receipts==1,TEXT("practice cannot earn gear")))return;
  P.Kills=4;FX.Credit(F,true);
  if(!Check(FX.Last.New()&&FX.Last.Tier>=5&&Bench.Total()==22&&Bench.Receipts==2,TEXT("boss bonus grade")))return;
  Bench.Collection.Init(B::Tiers,B::Inventory);
  P.GunXP[0]=1800;P.GunXP[1]=1800;
 }
 if(F.Clock<.22f||!F.Bots.Num())return;
 auto& Target=F.Bots[0];
 Target.Pos=Target.Prev=F.Nav.OnFloor(F.GetActorLocation()+FVector(960,0,0));Target.Attack=99;
 auto Fit=[&](int Gun,int64 Code){
  return Check(Bench.Fit(P,Gun,Code),TEXT("legal sockets"));
 };
 auto Match=[](float A,float Other){return FMath::IsNearlyEqual(A,Other,.001f);};
 if(At(.48f)){
  Snap(TEXT("Pickup"));
  if(!Fit(0,B::Set(B::Set(0,B::Ammunition,5),B::Magazine,7)))return;
  const auto Stamp=FFluxShotCredit::Capture(F);
  if(!Check(B::Has(Stamp.BenchMask,B::Scorch)&&B::Has(Stamp.BenchMask,B::Steal),TEXT("capture parts at launch")))return;
  if(!Fit(0,B::Set(0,B::Ammunition,4)))return;
  P.Equip(1);
  F.Magic.Mana=10;Target.Burn=0;Target.ChilledUntil=0;
  bool Paid=false;FX.Contact(F,Target,Stamp,false,900,0,false,Paid);
  if(!Check(Paid&&Target.Burn>0&&Target.ChilledUntil==0&&Target.HeatSource==0&&F.Magic.Mana==10,TEXT("delayed shot preserves old elemental source without paying new gun")))return;
  P.Equip(0);
  Paid=false;
  if(!Check(Match(FX.Contact(F,Target,Stamp,false,900,0,true,Paid),1.1f)&&Match(F.Magic.Mana,14),TEXT("burned enemy and mana grant")))return;
  FX.AidUntil=0;
  FX.Contact(F,Target,Stamp,false,900,0,true,Paid);
  if(!Check(Match(F.Magic.Mana,14),TEXT("multiple pellets pay once")))return;
 }
 if(At(.68f)){
  Target.Burn=0;Target.Stun=0;
  FFluxOffense Stamp=FFluxShotCredit::Capture(F);
  bool Paid=false;
  FX.Contact(F,Target,Stamp,false,900,0,true,Paid);
  if(!Check(Target.ChilledUntil>F.Age&&Target.Stun>0&&Target.Burn==0,TEXT("chill without burn")))return;
  if(!Fit(0,B::Set(B::Set(0,B::Ammunition,7),B::Laser,7)))return;
  const auto Shock=FFluxShotCredit::Capture(F);
  Paid=false;
  const float Cold=FX.Contact(F,Target,Shock,false,900,0,true,Paid);
  if(!Check(Match(Cold,1.22f)&&Target.ArcUntil>F.Age&&Match(FX.Contact(F,Target,Shock,false,900,0,true,Paid),1.36f),TEXT("chill breaks and next arc amplifies")))return;
 }
 if(At(.93f)){
  Target.Burn=Target.Stun=Target.ChilledUntil=Target.ArcUntil=0;
  if(!Fit(0,B::Set(B::Set(B::Set(0,B::Muzzle,8),B::Laser,7),B::Receiver,7)))return;
  const auto Mix=FFluxShotCredit::Capture(F);
  bool Paid=false;FX.Contact(F,Target,Mix,false,962,0,true,Paid);
  if(!Check(Target.Burn>0&&Target.ChilledUntil>F.Age&&Target.ArcUntil>F.Age&&FX.Links>0,TEXT("fire frost lightning combination")))return;
 }
 if(At(1.02f))Snap(TEXT("Reactions"));
 if(At(1.3f)){
  const int64 Support=B::Set(B::Set(B::Set(B::Set(0,B::Grip,5),B::Stock,7),B::Magazine,8),B::Core,3);
  if(!Fit(0,Support))return;
  const auto Stamp=FFluxShotCredit::Capture(F);
  F.Pets.Cooldown=5.f;F.Shield=0;F.HP=.23f*P.MaxHP();F.Magic.Cooldown[0]=2.1f;FX.AidUntil=0;
  bool Paid=false;
  FX.Contact(F,Target,Stamp,true,900,0,true,Paid);
  if(!Check(Match(F.HP,P.MaxHP()*.27f)&&Match(F.Shield,P.MaxHP()*.06f)&&Match(F.Pets.Cooldown,4.2f)&&Match(F.Magic.Cooldown[0],1.8f),TEXT("shield medicine summon and cooldown")))return;
  Paid=false;FX.Contact(F,Target,Stamp,true,900,0,true,Paid);
  if(!Check(Match(F.Pets.Cooldown,4.2f)&&Match(F.HP,P.MaxHP()*.27f),TEXT("automatic weapon shares cooldown")))return;
 }
 if(At(1.65f)){
  FFluxOffense Shot;Shot.Mag=30;
  auto Scale=[&](B::EEvent Trigger,float Distance,bool Crit,int Ammo){
   Shot.BenchMask=1u<<Trigger;
   bool Paid=false;
   return FX.Contact(F,Target,Shot,Crit,Distance,Ammo,true,Paid);
  };
  if(!Check(Match(Scale(B::Close,790,false,0),1.18f)&&Match(Scale(B::Close,800,false,0),1.f)&&
   Match(Scale(B::Far,1810,false,0),1.18f)&&Match(Scale(B::Head,790,true,0),1.16f),TEXT("distance and precision")))return;
  Shot.BenchStill=true;Shot.BenchRiposte=true;
  if(!Check(Match(Scale(B::Tempo,600,false,10),1.f)&&Match(Scale(B::Tempo,600,false,9),1.15f)&&
   Match(Scale(B::SteadyHands,600,false,0),1.12f)&&Match(Scale(B::Cut,600,false,0),1.24f),TEXT("ammo motion and melee")))return;
  const int Kind=Target.Type;const float HP=Target.HP;
  Target.Type=5;Target.HP=.3f*Target.Max;
  const bool Checks=Match(Scale(B::Duel,500,false,1),1.18f)&&Match(Scale(B::Finish,500,false,1),1.2f);
  Target.Type=Kind;Target.HP=HP;
  if(!Check(Checks,TEXT("boss and wounded")))return;
  if(!Check(Match(Scale(B::FirstRound,610,false,29),1.09f)&&Match(Scale(B::FirstRound,610,false,28),1.f)&&
      Match(Scale(B::Measured,1201,false,21),1.09f)&&Match(Scale(B::Measured,1200,false,21),1.f)&&
      Match(Scale(B::SideSight,899,false,21),1.09f)&&Match(Scale(B::SideSight,900,false,21),1.f),
      TEXT("first shot, sight distance and hip threshold")))return;
  {
   TGuardValue<float> Aim(F.Aim,.9f),Evading(F.Evade,.21f),Dash(F.DashCD,2.f),Shield(F.Shield,0.f),
     Aid(FX.AidUntil,0.f),Mark(Target.Marked,1.f),Wind(Target.Wind,.4f),Arc(Target.ArcUntil,F.Age+2.f);
   TGuardValue<BenchTiming::FClock> PriorTime(FX.Timing,BenchTiming::FClock{});
   if(!Check(Match(Scale(B::Overwatch,910,false,0),1.12f)&&Match(Scale(B::Predator,910,false,0),1.11f)&&
      Match(Scale(B::Grounded,910,false,0),1.10f)&&Match(Scale(B::AirTime,910,false,0),1.09f),TEXT("counter and mobility effects")))return;
   const auto Plan=B::Set(B::Set(B::Set(B::Set(B::Set(0,B::TriggerGroup,3),B::Sling,5),B::Spring,5),B::Sensor,5),B::ThrowLever,3);
   if(!Fit(0,Plan))return;
   const auto Press=FFluxShotCredit::Capture(F);
   F.Aim=F.Evade=0;
   const auto Hip=FFluxShotCredit::Capture(F);
   if(!Check(B::Has(Press.BenchMask,B::RollShot)&&B::Has(Press.BenchMask,B::Measured)&&
      !B::Has(Press.BenchMask,B::SideSight)&&B::Has(Hip.BenchMask,B::SideSight)&&
      !B::Has(Hip.BenchMask,B::Measured)&&!B::Has(Hip.BenchMask,B::RollShot),TEXT("launch decisions before impact")))return;
   bool Used=false;
   if(!Check(Match(FX.Contact(F,Target,Press,true,1500,4,false,Used),1.18f)&&Match(F.DashCD,2.f),
      TEXT("delayed capped damage without swap credit")))return;
   Used=false;
   FX.Contact(F,Target,Press,true,1500,4,true,Used);
   FX.Contact(F,Target,Press,true,1500,4,true,Used);
   if(!Check(Match(F.DashCD,1.4f)&&FX.AidUntil>F.Age,TEXT("arc brake once per trigger")))return;
   FX.Reload(F,0);
   if(!Check(!F.Shield,TEXT("no payment on full magazine")))return;
   FX.Reload(F,P.Magazine());
   if(!Check(Match(F.Shield,P.MaxHP()*.04f),TEXT("deep reload shield")))return;
   F.Shield=0;FX.Reload(F,P.Magazine());
   if(!Check(!F.Shield,TEXT("shield recovery shared across reloads")))return;
  }
  if(!Fit(0,B::Set(B::Set(0,B::Laser,7),B::Ammunition,4)))return;
  P.Equip(0);F.Equip();F.Swap=0;F.Fire=0;
 }
 if(At(1.98f)){
  F.Firing=false;F.Fire=0;F.Ammo=P.Magazine();
  PC.SetControlRotation((Target.At(110)-F.Eye->GetComponentLocation()).Rotation());
  Target.Burn=Target.ChilledUntil=Target.ArcUntil=0;
  const float HP=Target.HP;
  F.Shoot();
  if(!Check(Target.ChilledUntil>F.Age&&Target.ArcUntil>F.Age&&HP>Target.HP&&F.Ammo==P.Magazine()-1,TEXT("physical shot reaches real enemy")))return;
 }
 if(At(2.07f))Snap(TEXT("Hit"));
 if(At(2.73f)){
  if(!Check(Counterpoint::Stats(F).Hits>=2,TEXT("rendered elemental impacts")))return;
  Stop(true);
 }
}
#endif
