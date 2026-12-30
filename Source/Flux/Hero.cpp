#include "Hero.h"
#include "LootLens.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "AudioFX.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ConfigCacheIni.h"

#if !UE_BUILD_SHIPPING
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
const FString& FluxControlTestIni()
{
 static const FString File=FConfigCacheIni::NormalizeConfigIniPath(FPaths::ConvertRelativePathToFull(
  FPaths::ProjectSavedDir()/TEXT("Verification")/(TEXT("SignalControls-")+FGuid::NewGuid().ToString()+TEXT(".ini"))));
 return File;
}
#endif

void AField::Options(bool Save){
 static const TCHAR* Keys[]={TEXT("Yaw"),TEXT("Pitch"),TEXT("Mouse"),TEXT("DeadZone"),TEXT("InvertY"),TEXT("Assist"),TEXT("Shake"),TEXT("Vibration")};
 if(Proof.Active||Proof.Leaving)return;
 const FString* Target=&GGameUserSettingsIni;
 if(Test||Automation){
#if !UE_BUILD_SHIPPING
  if(!Test||!TrialMode||Automation||!FParse::Param(FCommandLine::Get(),TEXT("FluxExitReplay")))return;
  Target=&FluxControlTestIni();
#else
  return;
#endif
 }
 const FString& Ini=*Target;
 if(Save)Tune[4]=Tune[4]<0.f?-1.f:1.f;
 PadFeel.Options(Save,Ini);
 for(int I=0;I<8;I++){
  if(Save)GConfig->SetFloat(TEXT("Flux.Controls"),Keys[I],Tune[I],Ini);
  else GConfig->GetFloat(TEXT("Flux.Controls"),Keys[I],Tune[I],Ini);
 }
 for(int I=0;I<3;I++)Tune[I]=FMath::Clamp(Tune[I],.3f,2.5f);
 Tune[3]=FMath::Clamp(Tune[3],.01f,.35f);
 Tune[4]=Tune[4]<0.f?-1.f:1.f;
 Tune[7]=FMath::Clamp(Tune[7],0.f,1.f);
 if(Save)GConfig->Flush(false,Ini);
}
void AField::HeroCast(){
 if(!Crew::CanCast(*this)||!Mobility.Prepare(*this)||
    (OperatorRules::Valid(P->Hero)?!OperatorArt.CanBegin(*this):P->Hero>=Crew::Suri?PilotRites.Active():P->Hero>=Crew::Rill?!Firefly.CanPlace(*this):P->Hero>=Crew::Juno?!Furnace.CanPlace(*this):P->Hero>=Crew::Kora?!Sol.CanPlace(*this):P->Hero>=Crew::Echo?!After.CanPlace(*this):!Constellation.CanPlace(*this)))return;
 AdvanceContract(2);int H=P->Hero;
 HeroCD=Crew::Cooldown(P);Cast=.4f;LastCast=.7f;
 Calling.Signal(*this,FluxTalents::EWhen::Hero);
 Crew::Start(*this);
 Magic.Canticle.Power(*this);
 const FVector Origin=GetActorLocation();
 SpellLight->SetLightColor(Crew::Color(H));
 if(H<Crew::Tern)FluxSound(GetWorld(),H==0?15:H==1?10:11);
 if(OperatorRules::Valid(H))OperatorArt.Begin(*this);
 else if(H>=Crew::Suri)PilotRites.Begin(*this);
 else if(H>=Crew::Rill)Firefly.Begin(*this);
 else if(H>=Crew::Juno)Furnace.Begin(*this);
 else if(H>=Crew::Kora)Sol.Begin(*this);
 else if(H>=Crew::Echo)After.Begin(*this);
 else if(H>=Crew::Lyra)Constellation.Begin(*this);
 else if(H>=Crew::Tern)Mobility.Begin(*this);
 else if(H>=3)StartPower(H);
 if(H==0){FillMag();PowerTime=ActiveCrew.Duration;}
 if(H==1){
  const float Barrier=ActiveCrew.Mode?P->MaxHP()*ActiveCrew.Shield:55.f+15*ActiveCrew.Rank(2);
  Shield=FMath::Max(Shield,Barrier);PowerTime=ActiveCrew.Duration;
 }
 if(H==2){
  FVector Focus=Origin+GetControlRotation().Vector().GetSafeNormal2D()*570;
  FHitResult Wall;
  if(GetWorld()->LineTraceSingleByChannel(Wall,Origin,Focus,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))Focus=Wall.Location+Wall.Normal*70;
  for(int I=Bots.Num()-1;I>=0;I--){
   auto& B=Bots[I];FVector D=Focus-FluxWeakspot::Center(B,105);
   if(D.Size()>1240*ActiveCrew.Radius*(1+.12f*ActiveCrew.Rank(1)))continue;
   if(GetWorld()->LineTraceTestByChannel(Focus,FluxWeakspot::Center(B,105),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))continue;
   Particle(FluxWeakspot::Center(B,105)+.5*D,D.GetSafeNormal(),FVector(D.Size(),4,4),.3f,true);
   if(!B.Boss()){
    for(int Step=0;Step<12;Step++){
     FVector Next=B.Pos+D.GetSafeNormal2D()*55;
     if(!Nav.Walkable(Next)||FVector::Dist2D(Next,Focus)<115)break;
     B.Pos=Nav.OnFloor(Next);
    }
   }
   B.Stun=(2+.6f*ActiveCrew.Rank(3))*(B.Boss()?.2f:1);
   Damage(I,(112+P->Level*5)*ActiveCrew.Hit*(1+.25f*ActiveCrew.Rank(2)));
  }
  Burst(Focus,40,true);
 }
 Paths.Begin(*this);
 FluxTalent::Activated(*this,FluxTalent::Operator,H);
 if(H>=Crew::Rill)return; // Their deployable carries the visual cue.
 for(int I=0;I<32;I++){
  FVector V=FVector(730,0,200+I*4).RotateAngleAxis(I*11.25,FVector::UpVector);
  auto* S=Sprite(H==0||H==3||H==5?0:H==1||H==6?4:H==4?1:3,Origin,FVector(30,3,3));
  S->SetWorldRotation(V.Rotation());Sparks.Add({S,V,.58f});
 }
}
void AField::Prize(int32 Id,FVector At){
 if(!P||Id<0||Id>=P->GunCount()||At.ContainsNaN())return;
 const auto Report=Practice||Proof.Active?FluxLootLens::FToast{}:FluxLootLens::Receipt(*P,Id);
 const auto RarityTint=P->LootColor(Id);
 if(!Report.Match.Quieted){
  Message(Report.Applies?Report.Title:P->LootNotice(Id),P->Rarity(Id)>=10?477:P->Rarity(Id)>=8?(P->Rarity(Id)==9?216:215):17);
  NoticeColor=Report.Applies?Report.Color:RarityTint;
  if(!Practice&&!Proof.Active)Cabinet.DropLine=Report.Applies?Report.Line:P->DropDetail(Id);
  if(Report.Match.Active())ToastTime=3.1f;
 }
 const bool Casts=FIntaglio::Enabled();
 const float Light=FluxOutput::Lamp(OutputCab.Applied.Flash);
 if(Light>0){
  Flare(At,RarityTint*(Light*(Casts?1.55f:2.f)),Casts?64:85,Casts?.36f:.66f,2,Casts?1.44f:2.1f);
  if(P->Rarity(Id)>=5){
   Flare(At,RarityTint*(Light*(Casts?1.14f:2.8f)),Casts?129:207,Casts?.43f:.78f,1,1.62f);
   if(Light>=.55f)TraceLight(At,At+FVector(0,0,Casts?195:341),P->Rarity(Id)>=7?3:1,Casts?4:7,Casts?.29f:.42f);
  }
 }
 if(Mint.Print(*this,At,Id)){
  // Preserve the random stream across fidelity settings. Visual choices
  // must not alter the next roll or a later shot pattern.
  for(int I=0;I<10;I++){
   const FVector Scatter=FMath::VRand()*28;
   if(I>=FMath::RoundToInt((Casts?5.f:10.f)*Light)||Sparks.Num()>=282)continue;
   auto* S=Sprite(P->Rarity(Id)>=4?3:1,At+Scatter,FVector(2,2,Casts?9:15));
   Sparks.Add({S,FVector(0,0,240+I*28),Casts?.44f:.7f});
  }
 }
}
void AField::SpecialFX(float Dt){
 Powers(Dt);Mobility.Update(*this,Dt);Constellation.Update(*this,Dt);After.Update(*this,Dt);Sol.Update(*this,Dt);Furnace.Update(*this,Dt);Firefly.Update(*this,Dt);PilotRites.Update(*this,Dt);OperatorArt.Update(*this,Dt);HeroCD-=Dt;LastCast-=Dt;
 Paths.Step(*this);
 SpellLight->SetIntensity(FMath::Max(0.f,LastCast)*4700*FluxOutput::Lamp(OutputCab.Applied.Flash));
 if(P->Hero==1&&PowerTime>0)HP=FMath::Min(P->MaxHP(),HP+FMath::Min(Dt,PowerTime)*P->MaxHP()*ActiveCrew.Regen);
 PowerTime=FMath::Max(0.f,PowerTime-Dt);
 for(int I=Trails.Num()-1;I>=0;I--){
  auto& T=Trails[I];T.Life-=Dt;
  if(T.Life<0)Trails.RemoveAtSwap(I);
 }
}
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCrewTest,"Flux.Crew.Builds",EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FCrewTest::RunTest(const FString& Parameters){
 auto* P=NewObject<UFluxSave>();P->Shards=14;
 for(int H=0;H<Crew::Count;H++){
  P->Hero=H;
  TestFalse(TEXT("prerequisite"),Crew::Learn(P,4));
  for(int I=0;I<6;I++)TestTrue(TEXT("all nodes"),Crew::Learn(P,I));
  for(int I=0;I<3;I++)TestTrue(TEXT("ranks"),Crew::Learn(P,I));
  TestFalse(TEXT("budget"),Crew::Learn(P,5));
 }
 Crew::Reset(P);P->Hero=0;TestEqual(TEXT("independent reset"),Crew::Rank(P,1),2);
 return true;
}
#endif
