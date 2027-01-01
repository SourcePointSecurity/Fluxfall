#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GearRehearsal.h"
#include "Finish.h"
#include "HighwaterBook.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"

// Editor-only rehearsal. One arena, three reusable live hostiles and ordinary
// controller input. Every spark, projectile, strike and reload is the game's.
void FluxGearFootage(AField& F,APlayerController& PC,float Before)
{
 namespace Plan=GearRehearsal;
 static_assert(Plan::Models==Highwater::ModelCount);
 constexpr float Start=.32f;
 struct FRun {
  bool Done=false,Heavy=false,Visible=false;
  int Index=-1,First=0,Take=0,Completed=0,Guns=0,Blades=0,Contacts=0;
  int Weapon=INDEX_NONE,Shots=0,PriorAmmo=0,InitialLaunches=0,MaxTargets=0;
  float Step=0;
  TWeakObjectPtr<UFluxSave> Original;
  TArray<uint8> Image;
 };
 static FRun R;
 if(R.Done)return;
 auto Bytes=[](UFluxSave* P){
  TArray<uint8> Data;
  if(P)UGameplayStatics::SaveGameToMemory(P,Data);
  return Data;
 };
 auto End=[&](bool Ok,const TCHAR* Reason){
  F.TrialFail|=!Ok;R.Done=true;
  UE_LOG(LogTemp,Display,TEXT("GearFootage complete %s first=%d takes=%d guns=%d melee=%d contacts=%d saves=%d t=%.3f index=%d %s"),
   F.TrialFail?TEXT("FAIL"):TEXT("PASS"),R.First,R.Completed,R.Guns,R.Blades,R.Contacts,
   F.P?int(F.P->SaveRevision()):-1,F.Clock,R.Index,Reason);
  FPlatformMisc::RequestExit(false);
 };
 if(!FReel::Filming()||!F.Test||!F.TrialMode||F.Automation||!F.P||F.P->SaveRevision()||
    F.P->GetOuter()!=GetTransientPackage()||F.SaveFail||F.TrialFail||
    F.Clock>Start+Plan::Count*Plan::Period+1.f){
  End(false,TEXT("isolated offscreen filming required"));return;
 }
 if(F.Clock<Start)return;
 if(R.Index<0){
  FParse::Value(FCommandLine::Get(),TEXT("FluxFirst="),R.First);
  if(Plan::Valid(R.First))R.Take=Plan::Count-R.First;
  FParse::Value(FCommandLine::Get(),TEXT("FluxTake="),R.Take);
  if(!Plan::ValidRange(R.First,R.Take)||F.Ready||F.Practice||F.Story||F.Proof.Active){
   End(false,TEXT("bad range or title state"));return;
  }
  R.Original=F.P.Get();R.Image=Bytes(F.P.Get());
  if(R.Image.IsEmpty()){End(false,TEXT("could not verify profile"));return;}
  F.Story=F.P;
  F.Practice=F.Ready=true;
  F.P=FProofRoom::MakeLoan();
  F.P->Level=50;F.P->Wave=1;F.P->JourneyId=0;
  F.P->CampaignSeed=F.Seed=757;
  F.P->Hero=F.P->Spec=0;
  F.P->QuickEnabled=false;F.P->Edges.Layout=0;F.P->Edges.Repeat=true;
  F.P->PetSlot=0;F.P->Equipped=0;
  F.Tune[5]=0;F.Tune[6]=.65f;F.Tune[7]=0;
 }
 if(!R.Original.IsValid()||F.Story.Get()!=R.Original.Get()||F.P==F.Story||
    F.P->ProfileSlot!=INDEX_NONE||!F.Practice||!F.Ready||F.Proof.Active){
  End(false,TEXT("lost loan isolation"));return;
 }
 const int Slot=FMath::FloorToInt((F.Clock-Start)/Plan::Period);
 const int N=R.First+Slot;
 const bool Blade=Plan::Edge(N);
 const float Base=Start+Slot*Plan::Period;
 const float Age=F.Clock-Base;
 const float T=Age-Plan::Lead;
 const float Dt=F.Clock-Before;
 if(R.Index!=N){
  if(R.Completed!=Slot){End(false,TEXT("incomplete take"));return;}
  if(Slot==R.Take){
   F.P=F.Story;F.Story=nullptr;F.Ready=F.Practice=false;
   End(R.Completed==R.Guns+R.Blades&&R.Completed==R.Contacts&&!F.P->SaveRevision()&&
       R.Image==Bytes(F.P.Get()),TEXT("all selected demonstrations"));
   return;
  }
  R.Index=N;R.Shots=R.MaxTargets=0;R.Visible=R.Heavy=false;
  auto& P=*F.P;
  if(!Slot){
   F.Sector();
   F.AddBot(1);F.AddBot(1);
  }else{
   // Clear pools before changing the weapon, so delayed shots cannot count in
   // the next take. No world reload or repeated arena construction.
   F.Blades.Reset(F);
   F.LineOps.Reset(F);F.Vector.Reset(F);F.Kiln.Reset(F);
   F.Atelier.Reset();F.Glass.Reset(F);F.Lode.Reset(F);F.Brass.Reset();F.Aurora.Reset();F.Afterstorm.Reset();
   F.ResetFX();
   F.Hit=F.Hurt=F.Evade=F.DashCD=F.Roll=F.Shock=F.Landing=F.Slide=0;
   F.Heat=F.BarrelSpeed=F.Energy=F.Pulse=F.Heal=F.Echo=0;
   F.Walk=F.Turbo=F.Bind=0;
   F.SetActorLocationAndRotation(FVector(0,0,98),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
   F.GetCharacterMovement()->StopMovementImmediately();
   F.GetCharacterMovement()->ClearAccumulatedForces();
   F.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
   F.StopJumping();
  }
  R.Weapon=Blade?0:Plan::Gun(N,P.GunCount(),[](int Id){return UFluxSave::Gun(Id).Model;});
  if(!P.Equip(R.Weapon)||(!Blade&&P.Gun().Model!=N)||
     (Blade&&(!P.Edges.Equip(Plan::Example(N))||P.Edges.Worn()!=Plan::Example(N)))){
   End(false,TEXT("missing demonstration item"));return;
  }
  const int Coat=Blade?0:N%12;
  if(P.Skins.IsValidIndex(R.Weapon)&&Enamel::Owned(&P,Coat))P.Skins[R.Weapon]=Coat;
  F.Equip();F.FillMag();
  F.Swap=F.Reload=F.Fire=F.Kick=F.Aim=0;F.BlockTrigger=false;
  R.Step=P.IntervalFor(R.Weapon);R.PriorAmmo=F.Ammo;
  R.InitialLaunches=F.Atelier.Launched;
  F.Spawn=999;F.Left=3;F.HP=P.MaxHP();F.Shield=0;F.Anomaly=0;
  if(F.Bots.Num()<3||R.Step<=0||R.PriorAmmo<=0){End(false,TEXT("no live encounter"));return;}
  for(int J=0;J<F.Bots.Num();++J){
   auto& B=F.Bots[J];
   if(!IsValid(B.Actor)){End(false,TEXT("hostile unavailable"));return;}
   const auto Mark=Plan::Mark(N,J);
   const FVector Point=J<3?FVector(Mark.X,Mark.Y,0):FVector(1350,510+144*J,0);
   B.Pos=B.Prev=F.Nav.OnFloor(Point);
   B.Actor->SetActorLocation(B.At(85));B.Turn=180;
   B.HP=B.Max=500000.f;B.Attack=B.Stun=99;
   B.Wind=B.Dash=B.Strike=B.Marked=B.Burn=B.ChilledUntil=B.ArcUntil=B.HeatTick=B.Flash=0;
   B.Pattern=0;B.Reaction={};
   F.Anim(B,.016f,0);
  }
  UE_LOG(LogTemp,Display,TEXT("GearFootage start index=%02d name=%s mag=%d interval=%.3f"),
   N,Blade?EdgeText::Name(Plan::Example(N)):P.Gun().Name,R.PriorAmmo,R.Step);
 }
 if(F.Dead||F.Clear||F.Menu||F.Bots.Num()<3||F.P->Equipped!=R.Weapon||F.HP<=0||
   (Blade&&F.P->Edges.Worn()!=Plan::Example(N))){
  End(false,TEXT("interrupted encounter"));return;
 }
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Axis=[&](FKey Key,bool Held){
  PC.InputKey(FInputKeyEventArgs(nullptr,Device,Key,Held?1.f:0.f,Dt,1,FPlatformTime::Cycles64()));
 };
 auto Button=[&](FKey Key,float Press,float Release){
  const auto At=[&](float A){const float C=Base+Plan::Lead+A;return Before<C&&F.Clock>=C;};
  if(At(Press)||At(Release))PC.InputKey(FInputKeyEventArgs(nullptr,Device,Key,
    At(Press)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 // Work the sights, track a second target on spray weapons, and use a low
 // bounce for Hailstone's opening shot before returning to center mass.
 const auto& B=F.Bots[Plan::Target(N,T)];
 const FVector Eye=F.Eye->GetComponentLocation();
 FVector Point=B.At(Blade?113:Plan::Far(N)&&T>1.28f?127:106);
 if(Arsenal::Handles(N)){
  const auto& D=Arsenal::Design(N);
  if(D.Pump==Arsenal::EPump::Crit)Point=B.At(128);
  if(D.Pump==Arsenal::EPump::Land)Button(EKeys::Gamepad_FaceButton_Bottom,.26f,.49f);
  if(N>=Arsenal::TideModel){
   using K=Arsenal::EPump;
   const float Loop=T>1.68f?T-1.52f:T;
   const bool First=Plan::During(Loop,.17f,1.f);
   const bool Second=Plan::During(Loop,1.f,1.59f);
   const float Sign=T>1.68f?-1.f:1.f;
   if(D.Pump==K::Glide){
    Button(EKeys::Gamepad_FaceButton_Bottom,.34f,.58f);
    Button(EKeys::Gamepad_FaceButton_Bottom,1.84f,2.08f);
   }
   if(D.Pump==K::Hitch&&First)F.AddMovementInput(FVector::ForwardVector,.92f);
   if(D.Pump==K::Haul&&(First||Second))F.AddMovementInput(FVector::ForwardVector,First?-.73f:.88f);
   if(D.Pump==K::Crack&&Second)F.AddMovementInput(FVector::ForwardVector,-.78f);
   if(D.Pump==K::Tack&&(First||Second))F.AddMovementInput(FVector::ForwardVector,.51f);
   if((D.Pump==K::Reef||D.Pump==K::Glide||D.Pump==K::Tack)&&(First||Second))
    F.AddMovementInput(FVector::RightVector,.62f*Sign);
   if(D.Pump==K::Scull&&(First||Second))
    F.AddMovementInput(FVector::RightVector,Plan::During(Loop,.48f,.94f)?-.91f:.91f);
  }
  if(Plan::During(T,.37f,.94f)){
   const float Forward=D.Pump==Arsenal::EPump::Forward?.68f:D.Pump==Arsenal::EPump::Back?-.68f:0.f;
   if(Forward)F.AddMovementInput(FVector::ForwardVector,Forward);
  }
 }
 if(N==36&&T<.76f)Point=F.Nav.OnFloor(FVector(420,0,0));
 const FRotator View=(Point-Eye).Rotation();
 PC.SetControlRotation(Age<.16f?View:FMath::RInterpTo(PC.GetControlRotation(),View,Dt,10.5f));
 if(Plan::During(T,.39f,3.29f))
  F.AddMovementInput(FVector::RightVector,Plan::Side(N)*FMath::Sin((T-.39f)*2.1666f));
 Axis(EKeys::Gamepad_LeftTriggerAxis,Plan::Sight(N,T));
 Axis(EKeys::Gamepad_RightTriggerAxis,Plan::Pull(N,T,R.Step));
 if(Blade){
  Button(EKeys::Gamepad_RightThumbstick,.24f,3.12f);
  R.Visible|=F.BladeView.Visible();
  R.Heavy|=F.Blades.Active()&&F.Blades.Heavy&&F.Blades.Contacted;
 }else{
  Button(EKeys::Gamepad_FaceButton_Left,3.43f,3.53f);
  // A hit can return ammunition in the very same frame (e.g. Carrick).
  // Count confirmed trigger launches independently of net magazine loss.
  // The hostile damage check below is still mandatory for every clip.
  if(Arsenal::Handles(N))R.Shots=F.Atelier.Launched-R.InitialLaunches;
  else R.Shots+=FMath::Max(0,R.PriorAmmo-F.Ammo);
  R.PriorAmmo=F.Ammo;
 }
 int Landed=0;
 for(int I=0;I<3;++I)if(F.Bots[I].HP<F.Bots[I].Max)++Landed;
 R.MaxTargets=FMath::Max(R.MaxTargets,Landed);
 const FName Key=Blade?FReel::Edge(Plan::Family(N)):FReel::Gun(N);
 FReel::Capture(F,Key,T,Plan::Frames,Plan::Rate);
 if(T>=Plan::Length+.105f&&R.Completed==Slot){
  const bool Live=Blade?(R.Visible&&R.Heavy&&F.Blades.Hits>=3&&F.Blades.Serial>=3):R.Shots>0;
  UE_LOG(LogTemp,Display,TEXT("GearFootage end index=%02d key=%s rounds=%d contacts=%d swings=%d heavy=%d hits=%d visible=%d"),
    N,*Key.ToString(),R.Shots,R.MaxTargets,F.Blades.Serial,int(R.Heavy),F.Blades.Hits,int(R.Visible));
  if(!Live||!R.MaxTargets){End(false,TEXT("no confirmed action"));return;}
  ++R.Completed;++R.Contacts;
  if(Blade)++R.Blades;else ++R.Guns;
 }
}
#endif
