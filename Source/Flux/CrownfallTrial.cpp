#include "Crownfall.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "PolarGallery.h"
#include "CausewayRules.h"
#include "Wildcoast.h"
#include "Wildhunt.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

namespace Crownfall::Rehearsal
{
// Located through Art/CrownfallStudy.cpp. These real regular contract seeds
// isolate the same Seraph across six different courts and regional layouts.
struct FFixture {int Wave,Seed,Lane,Z,District;};
constexpr FFixture Route[]={
 {20,917,1,0,0},{24,1052,2,1,21},{36,6488,1,4,2},
 {40,1713,2,5,20},{52,3768,1,2,10},{56,1982,2,3,19}};
struct FWatch
{
 TWeakObjectPtr<AField> Host;
 TWeakObjectPtr<UFluxSave> Profile;
 TWeakObjectPtr<USceneComponent> Lens;
 TWeakPtr<FStage> Prior;
 bool Done=false,Photo=false;
 float Since=0.,Health=0.;
 int N=0,Phase=0,Act=0,Shots=0,Original=0,Before=0;
 int Signed=0,Hunt=0,Coast=0,Zones=0,Gates=0,Warnings=0,Crits=0,Cuts=0,Evades=0,Quiet=0,Paid=0,Retired=0,Views=0,Checks=0;
 FVector Home=FVector::ZeroVector,Heart=FVector::ZeroVector;
};
void Empty(AField& F){
 for(auto& B:F.Bots){
  StormWarden::Silence(B);
  if(IsValid(B.Actor))B.Actor->Destroy();
 }
 F.Bots.Reset();F.Squad.Reset();F.Packs.Reset();F.Orders.Reset(F);F.ClearHazards();
}
bool PaidCopy(AField& F,int Z){
 TArray<uint8> Data;
 if(!UGameplayStatics::SaveGameToMemory(F.P.Get(),Data))return false;
 auto* Value=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 if(!Value||Value==F.P.Get()||Here(*Value)!=Z||Value->GetOuter()!=GetTransientPackage())return false;
 int32 XP=0,Metal=0;bool Fresh=false;
 if(Value->TrekPay(XP,Metal,Fresh)<0)return false;
 const auto& Record=F.Trek.Crown.Score;
 const auto Prize=Reward(Value->Level,Value->Astral.Stars,Z,Record);
 const auto Worn=Value->Attire.Worn;
 const auto Before=Value->Alloy;
 if(!Settle(*Value,Z,Record,false,true).IsEmpty()||!Settle(*Value,Z,Record,true,false).IsEmpty())return false;
 const auto Receipt=Settle(*Value,Z,Record,true,true);
 return !Receipt.IsEmpty()&&Value->Attire.Worn==Worn&&Value->Attire.Tier(Prize.Id)>=Prize.Tier&&
  Value->Attire.Experience(Prize.Id)>0&&Value->Astral.Stars==Prize.Book&&Value->Alloy==Before+Prize.Alloy&&
  Settle(*Value,Z,Record,true,true).IsEmpty();
}
}

// -FluxTrial -FluxCrownfall -FluxSiege -NoGamepad -RenderOffscreen
// -UseFixedTimeStep -FPS=60 [-FluxShots]. Only transient profiles are used.
void FluxCrownfallTrial(AField& F,APlayerController& PC,float Before)
{
 namespace Lab=Crownfall::Rehearsal;
 static Lab::FWatch T;
 if(T.Host.Get()!=&F||Before<=0){T={};T.Host=&F;T.Profile=F.P.Get();}
 if(T.Done)return;
 auto& Run=F.Trek.Crown;
 const auto& Sample=Lab::Route[T.N];
 const auto* Args=FCommandLine::Get();
 const float Clock=F.Clock,Elapsed=Clock-T.Since;
 auto Check=[&](bool OK,const TCHAR* Note){
  ++T.Checks;
  if(!OK){
   T.Done=F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Crownfall complete FAIL %s t=%.3f case=%d phase=%d act=%d zone=%d sign=%d hunt=%d wave=%d bots=%d warnings=%d crit=%d tests=%d"),
    Note,Clock,T.N,T.Phase,T.Act,Run.Zone,T.Signed,T.Hunt,F.P?F.P->Wave:0,F.Bots.Num(),T.Warnings,T.Crits,T.Checks);
   FPlatformMisc::RequestExit(false);
  }
  return OK;
 };
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Story&&!F.Showcase&&!F.Dead&&!F.Practice&&!F.Proof.Active&&
    !F.TrialFail&&!F.SaveFail&&F.P&&F.P.Get()==T.Profile.Get()&&F.P->GetOuter()==GetTransientPackage()&&
    !F.P->ReadOnly()&&!F.P->SaveRevision()&&F.GetWorld()&&F.Eye&&Elapsed<9.f&&Clock<120.f&&
    FParse::Param(Args,TEXT("FluxCrownfall"))&&FParse::Param(Args,TEXT("FluxSiege"))&&
    FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen")),TEXT("isolated fixture")))return;
 auto& P=*F.P;
 auto& Pact=F.BossPact;
 auto Next=[&](int Phase){T.Phase=Phase;T.Since=Clock;T.Photo=false;};
 auto Tap=[&](float When,FKey Key){
  const float At=T.Since+When;
  const auto Pad=FInputDeviceId::CreateFromInternalId(0);
  if(Before<At&&Clock>=At)PC.InputKey(FInputKeyEventArgs(nullptr,Pad,Key,IE_Pressed,FPlatformTime::Cycles64()));
  if(Before<At+.068f&&Clock>=At+.068f)PC.InputKey(FInputKeyEventArgs(nullptr,Pad,Key,IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](const FVector& Direction){
  const auto Pad=FInputDeviceId::CreateFromInternalId(0);
  PC.InputKey(FInputKeyEventArgs(nullptr,Pad,EKeys::Gamepad_LeftX,float(Direction.Y),Clock-Before,1,FPlatformTime::Cycles64()));
  PC.InputKey(FInputKeyEventArgs(nullptr,Pad,EKeys::Gamepad_LeftY,float(Direction.X),Clock-Before,1,FPlatformTime::Cycles64()));
 };
 auto Go=[&](FVector Pos){
  F.GetCharacterMovement()->StopMovementImmediately();
  F.SetActorLocation(Pos,false,nullptr,ETeleportType::TeleportPhysics);
 };
 auto Capture=[&](const TCHAR* Name){
  ++T.Views;
  if(!FParse::Param(Args,TEXT("FluxShots")))return;
  const auto File=FString::Printf(TEXT("Crownfall%d_%s.png"),Sample.Z,Name);
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
 };
 F.Spawn=800.f;
 if(!T.Phase){
  if(Elapsed<.12f)return;
  F.Ready=true;F.Menu=F.Chart=F.Dead=F.Clear=false;F.Wait=0;
  P.Level=45;P.Equipped=0;P.PetSlot=0;P.Spec=0;P.JourneyId=1;
  P.Wave=Sample.Wave-3;P.CampaignSeed=F.Seed=Sample.Seed;
  P.CacheWave=P.TrekLane=P.TrekHall=P.TrekSeals=0;P.TrekGun=-1;
  P.TrekPaid=Driftbound::Hall(P.Wave)-1;
  P.Isles={};P.Astral={};P.Attire.Repair(P.Kills);
  F.Sector();F.Spawn=800.f;
  if(T.N){
   if(!Check(!T.Prior.IsValid()&&!T.Lens.IsValid(),TEXT("previous court and weak point retired")))return;
   ++T.Retired;
  }
  if(!Check(F.Trek.Choosing(F)&&F.IsleRun.Offer(F)&&!Run.Active()&&
     Crownfall::Offer(P,Sample.Lane)==Sample.Z&&!Crownfall::Preview(P,Sample.Lane).IsEmpty(),TEXT("two ordinary route cards")))return;
  Next(1);return;
 }
 if(T.Phase==1){
  if(Sample.Lane==Driftbound::Temper)Tap(.11f,EKeys::Gamepad_DPad_Right);
  Tap(.28f,EKeys::I);
  Tap(.56f,EKeys::Gamepad_FaceButton_Bottom);
  if(!T.Photo&&Elapsed>.78f){
   if(!Check(!F.IsleRun.Open&&F.IsleRun.Selected&&F.Trek.Pending&&F.Trek.Lane==Sample.Lane&&
     !P.Astral.Hall&&!P.Isles.Hall,TEXT("no hidden commitment from the hunt board")))return;
   T.Photo=true;Capture(TEXT("Offer"));
  }
  Tap(.98f,EKeys::Gamepad_FaceButton_Bottom);
  if(Elapsed<1.17f)return;
  if(!Check(Driftbound::Signed(P)&&!F.Trek.Pending&&P.TrekLane==Sample.Lane&&Crownfall::SignedCourt(P)==Sample.Z&&
    BrassIsles::Booked(P)&&!Run.Active()&&F.Opening.Siege.Enabled,TEXT("signed regular and Brass Isles together")))return;
  ++T.Signed;
  for(int I=0;I<3;++I){
   P.Wave=Sample.Wave-3+I;
   if(!Check(Driftbound::Record(P,true)&&!Crownfall::Valid(Crownfall::Here(P)),TEXT("opening seals preserved")))return;
   if(I>0){
    const int Hunt=BrassIsles::Here(P);
    if(!Check(BrassIsles::CanPay(P,Hunt),TEXT("both Brass Isles slots remain available")))return;
    ++T.Hunt;
   }
  }
  P.Wave=Sample.Wave;PolarGallery::Restore192(P);
  F.Sector();F.Spawn=800.f;F.ToastTime=0;
  auto* Region=Wildcoast::Find(F.GetWorld());
  if(!Check(F.HasBoss&&F.BossType==6&&Run.Zone==Sample.Z&&Run.Inspect(F)&&!F.IsleRun.Active()&&
    Causeway::Card(uint32(F.LayoutSeed),P.Wave)==Sample.District&&Region&&Region->SitesPlan.Kind()==Sample.Z&&
    Region->Crossings.Open()&&!F.Vigil.Active&&P.TrekSeals==7,TEXT("regional arena with connected stations and Coast Run")))return;
  ++T.Coast;T.Zones|=1<<Sample.Z;
  Lab::Empty(F);
  F.Left=1;F.BossPending=false;
  F.Opening.Siege.Round=F.Opening.Siege.Total;
  F.AddBot(F.BossType);
  if(!Check(F.Bots.Num()==1&&F.Left==0&&Pact.Warden&&Pact.Main&&Pact.Score.Goal==2&&Run.Awake&&!Run.Defeated,
      TEXT("single actual Warden and attached colossus")))return;
  auto& B=F.Bots[0];
  T.Home=FVector(0,0,98);T.Original=Wildhunt::SampleCount(B);T.Act=0;T.Shots=0;
  B.Pos=B.Prev=F.Nav.OnFloor(FVector(1510,0,0));B.Attack=99;B.Turn=180;
  F.Anim(B,0.f,0.f);
  PC.SetControlRotation((Run.Site[T.N%3]+FVector(0,0,113.)-F.Eye->GetComponentLocation()).Rotation());
  Next(2);return;
 }
 if(T.Phase==9){
  if(Elapsed<.14f)return;
  if(!Check(F.Clear&&P.Wave==Sample.Wave+1&&P.TrekPaid==Sample.Wave/4&&P.Astral.Paid==0&&
     Run.Receipt.IsEmpty()&&!Run.Score.Live&&Pact.Defeated&&Pact.Paid,TEXT("existing Keep payout, zero test profile grants")))return;
  if(T.N<5){++T.N;Next(0);return;}
  P.JourneyId=0;P.Wave=1;P.CacheWave=0;F.Wait=0;F.Sector();
  if(!Check(!Run.Active()&&!T.Prior.IsValid()&&!T.Lens.IsValid(),TEXT("switching mode clears the last visit")))return;
  ++T.Retired;
  if(!Check(T.Signed==6&&T.Hunt==12&&T.Coast==6&&T.Zones==63&&T.Gates==12&&T.Warnings==12&&
    T.Crits==18&&T.Cuts==6&&T.Evades==6&&T.Paid==6&&T.Retired==6&&T.Quiet==6&&T.Views==30,TEXT("rehearsal coverage")))return;
  T.Done=true;
  UE_LOG(LogTemp,Display,TEXT("Crownfall complete PASS routes=6 hunts=12 coasts=6 gates=12 warnings=12 crits=18 interrupts=6 dodges=6 payouts=6 quiet=6 retire=6 views=30 saves=0 checks=%d"),T.Checks);
  FPlatformMisc::RequestExit(false);return;
 }
 if(!Check(F.Bots.Num()==1&&F.Bots[0].HP>0&&Run.Active()&&Run.Awake&&!F.Clear,TEXT("single living Warden")))return;
 auto& B=F.Bots[0];
 B.Pos=B.Prev=F.Nav.OnFloor(FVector(1510,0,0));B.Attack=99.f;B.Turn=180.f;
 const int Station=(T.N+T.Act)%3;
 if(T.Phase==2){
  if(!T.Photo&&Elapsed>.16f){T.Photo=true;Capture(TEXT("Station"));}
  Tap(.31f,EKeys::Gamepad_DPad_Right);
  if(Before<T.Since+.52f&&Elapsed>=.52f){
   if(!Check(F.Chart&&Run.Score.Open(),TEXT("controller map and unspent charge")))return;
   Capture(TEXT("Map"));
  }
  Tap(.68f,EKeys::Gamepad_DPad_Right);
  if(Elapsed<.87f)return;
  if(!Check(!F.Chart&&!F.Menu,TEXT("return from gate chart")))return;
  Next(3);return;
 }
 if(T.Phase==3){
  if(!Check(Run.Score.Open(),TEXT("station ready")))return;
  Go(Run.Site[Station]+FVector(0,0,98));
  F.Magic.Mana=22.f;F.HP=P.MaxHP()*.64f;F.DashCD=4.f;F.Ammo=FMath::Max(1,P.Magazine()/3);
  {
   TGuardValue<bool> Reading(F.Chart,true);
   for(int I=0;I<9;++I)Run.Visit(F,.05f);
   if(!Check(Run.Score.Open(),TEXT("map cannot choose for player")))return;
  }
  for(int I=0;I<8;++I)Run.Visit(F,.05f);
  const bool Refilled=Station==0?F.Ammo>P.Magazine()/3:Station==1?F.Magic.Mana>22.f:F.DashCD<4.f;
  if(!Check(Refilled&&Run.Score.Selected()==Station&&!Run.Score.Open(),TEXT("deliberate dwell refills and locks")))return;
  if(Station==0&&!Check(Run.Scale(F,B,true)>1.f&&Run.Scale(F,B,false)==1.f,TEXT("Salvo needs a critical")))return;
  if(Station==1){
   F.HeroCD=10.f;F.Trek.Spell(F);const auto After=F.HeroCD;F.Trek.Spell(F);
   if(!Check(After<10.f&&F.HeroCD==After,TEXT("Arc respects cadence")))return;
  }
  if(Station==2){
   TGuardValue<bool> Contact(F.Blades.Applying,true);
   if(!Check(Run.Scale(F,B,false)>1.f,TEXT("Lance improves committed melee")))return;
  }
  Go(Run.Site[(Station+1)%3]+FVector(0,0,98));
  for(int I=0;I<10;++I)Run.Visit(F,.05f);
  if(!Check(Run.Score.Selected()==Station,TEXT("gate cannot refire mid-phase")))return;
  ++T.Gates;
  Go(T.Home);F.HP=P.MaxHP();F.DashCD=0;F.ToastTime=0;
  PC.SetControlRotation(FRotator::ZeroRotator);
  B.Enraged=T.Act==1;B.HP=B.Max*(T.Act?.29f:.68f);
  B.Wind=B.Dash=B.Stun=B.Strike=B.Disrupt=B.Exposure=0.f;
  Pact.ReadyAt=F.Age;
  Next(4);return;
 }
 if(T.Phase==4){
  if(!Pact.Score.Live){Check(Elapsed<3.f,TEXT("natural Warden warning"));return;}
  if(!Check(Run.Score.Live&&Run.Score.Act==T.Act&&Run.EscapeReady&&B.AstralLens.IsValid()&&
     Wildhunt::SampleCount(B)==T.Original+1&&Pact.Score.Need==3,TEXT("coordinated heart exposed")))return;
  T.Heart=B.AstralLens->GetComponentLocation();T.Lens=B.AstralLens;
  const auto Focus=Wildhunt::Sample(B,T.Original);
  if(!Check(Focus.Center.Equals(T.Heart,.02)&&Focus.Critical&&Focus.Radius>7.f&&F.Zones.Num()>=1&&
     F.Zones.Num()<=BossPact::Lanes(P.Wave,true,T.Act),TEXT("critical contact follows mesh and no extra threats")))return;
  const auto Safe=Run.Origin+Run.Escape*219.;
  for(const auto& Area:F.Zones){
   if(!Check(Area.BossStrike&&Pact.Live(Area.PactId)&&FVector::Dist2D(Area.Pos,Safe)>Area.Radius+9.,
      TEXT("all rings share one affordable escape")))return;
  }
  if(!T.Act){
   TGuardValue<int32> Flash(F.OutputCab.Applied.Flash,25);
   Run.Animate(F,B,0.f);
   if(!Check(Run.Inspect(F)&&T.Heart.Equals(B.AstralLens->GetComponentLocation(),.02),TEXT("low flash keeps the target")))return;
   ++T.Quiet;
  }
  ++T.Warnings;T.Health=F.HP;
  Next(5);return;
 }
 if(T.Phase==5){
  if(!Pact.Score.Live){
   Axis(FVector::ZeroVector);
   if(!Check(!Run.Score.Live&&Run.Score.Act==T.Act+1&&Run.Score.Won==T.Act+1&&
     !B.AstralLens.IsValid()&&Wildhunt::SampleCount(B)==T.Original&&Run.Score.Cuts==1,TEXT("single locked outcome per signal")))return;
   if(!T.Act){++T.Cuts;T.Act=1;Next(6);return;}
   if(!Check(FVector::Dist2D(F.GetActorLocation(),T.Home)>175.&&F.HP>=T.Health&&Run.Score.Travel()&&
      Run.Score.Stars()==3,TEXT("controller escape and switched attunement")))return;
   ++T.Evades;Next(7);return;
  }
  if(!Check(Elapsed<3.f&&B.AstralLens.IsValid()&&B.AstralLens->GetComponentLocation().Equals(T.Heart,.02),
           TEXT("heart anchored throughout charge")))return;
  if(!T.Photo&&Elapsed>.18f){
   T.Photo=true;Capture(T.Act?TEXT("Finale"):TEXT("First"));
  }
  if(!T.Act&&Elapsed>.38f+.16f*T.Shots&&T.Shots<3){
   PC.SetControlRotation((T.Heart-F.Eye->GetComponentLocation()).Rotation());
   const auto HP=B.HP;
   F.Aim=1.f;F.ConfirmCrit=0;F.Shoot();F.Aim=0;
   ++T.Shots;++T.Crits;
   if(!Check(B.HP<HP&&F.ConfirmCrit>0&&Pact.Score.Marks==T.Shots,TEXT("live rifle shot interrupts through heart")))return;
  }
  if(T.Act){
   PC.SetControlRotation(FRotator::ZeroRotator);
   Axis(Elapsed>.25f&&Elapsed<.97f?Run.Escape*.91:FVector::ZeroVector);
  }
  return;
 }
 if(T.Phase==6){
  if(Elapsed<.29f)return;
  if(!Check(F.Zones.IsEmpty(),TEXT("interrupted blast retired")))return;
  Next(3);return;
 }
 if(T.Phase==7){
  if(Elapsed<.1f)return;
  if(!Check(Pact.Score.Clean()&&F.Zones.IsEmpty()&&!P.Astral.Paid,TEXT("clear windows do not pay early")))return;
  T.Prior=Run.Stage;
  F.Damage(0,B.Max*5.f,true,P.Equipped);
  if(!Check(Pact.Defeated&&Run.Defeated&&F.Bots.IsEmpty()&&Lab::PaidCopy(F,Sample.Z)&&!P.Astral.Paid,
     TEXT("isolated copy earns and deduplicates promised ring")))return;
  ++T.Paid;Next(9);
 }
}
#endif
