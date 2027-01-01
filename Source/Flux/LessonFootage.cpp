#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/StrongObjectPtr.h"

// Film eight real primary + recast sequences and twenty charged companion
// encounters. The only player state is a disposable unslotted test save.
// A single sector and one enemy pool avoid repeated scene streaming.
void FluxLessonFootage(AField& F,APlayerController& PC,float Before)
{
 constexpr int Spells=UFluxSave::SchoolCount,Total=Spells+FieldPet::Count;
 static_assert(Spells==8&&Total==28);
 constexpr float Intro=.32f,Period=5.46f,Lead=.29f;
 struct FTake {
  int First=0,Last=Total-1,Index=-1,Done=0,Starts=0,Recasts=0,Replies=0,Arts=0,Live=0;
  int Rounds=0,Shown=0,InFrame=0;
  float Next=0;
  bool Finished=false;
  TStrongObjectPtr<UFluxSave> Original;
  TArray<uint8> Prior;
 };
 static FTake R;
 if(R.Finished)return;
 auto Snapshot=[](UFluxSave* P){
  TArray<uint8> Bytes;
  if(P)UGameplayStatics::SaveGameToMemory(P,Bytes);
  return Bytes;
 };
 auto End=[&](bool Pass,const TCHAR* Label){
  if(R.Original.IsValid()){
   Pass&=R.Prior==Snapshot(R.Original.Get());
   F.P=R.Original.Get();R.Original.Reset();F.Ready=false;
  }
  F.TrialFail|=!Pass;
  R.Finished=true;
  UE_LOG(LogTemp,Display,TEXT("LessonFootage complete %s %s t=%.3f id=%d clips=%d casts=%d recasts=%d replies=%d arts=%d visible=%d"),
   F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Label,F.Clock,R.Index,R.Done,R.Starts,R.Recasts,R.Replies,R.Arts,R.Live);
  FPlatformMisc::RequestExit(false);
 };
 if(!FReel::Filming()||!F.Test||!F.TrialMode||F.Automation||F.Showcase||!F.P||F.P->SaveRevision()||
   F.P->GetOuter()!=GetTransientPackage()||F.SaveFail||F.TrialFail||F.Story||F.Practice||F.Proof.Active||F.Clock>=Intro+Period*(Total+1)){
  End(false,TEXT("isolated trial required"));return;
 }
 if(F.Clock<Intro)return;
 if(R.Index<0){
  FParse::Value(FCommandLine::Get(),TEXT("FluxLessonFrom="),R.First);
  FParse::Value(FCommandLine::Get(),TEXT("FluxLessonTo="),R.Last);
  if(R.First<0||R.Last>=Total||R.Last<R.First||F.Ready){End(false,TEXT("invalid selector"));return;}
  R.Original.Reset(F.P.Get());R.Prior=Snapshot(F.P.Get());
  F.P=FProofRoom::MakeLoan();F.Ready=true;
  F.P->JourneyId=0;F.P->CampaignSeed=F.Seed=757;F.P->Wave=1;F.P->Level=40;
  F.P->PetXP.Init(FieldPet::MaxXP,FieldPet::Count);
  F.P->PetTrees.Init(SpellGarden::Tree(),FieldPet::Count);
  F.P->PetSlot=0;F.P->Hero=2;F.P->Equipped=0;
  F.P->RitualSlot=INDEX_NONE;
  // Keep base spell forms, including the manual launch on Moon Gate
  // and manual aim release on Sun Lens. Mastery funds the recasts.
  for(int K=0;K<Spells;++K)for(int I:{0,1,2,3,4,5})F.P->SpellLearn(K,I);
  F.Tune[5]=0;F.Tune[6]=.72f;F.Tune[7]=0;
 }
 if(!R.Original.IsValid()||F.P==R.Original.Get()||F.P->ProfileSlot!=INDEX_NONE||!F.Ready){
  End(false,TEXT("lost isolated loan"));return;
 }
 const int Clip=FMath::FloorToInt((F.Clock-Intro)/Period);
 const int Id=R.First+Clip;
 const float Base=Intro+Clip*Period,Age=F.Clock-Base;
 const auto At=[&](float T){return Before<Base+T&&F.Clock>=Base+T;};
 const bool Partner=Id>=Spells;
 const int Pet=Partner?Id-Spells+1:0;
 const int School=Partner?FieldPet::Newcomer(Pet)?(Pet==FieldPet::Mica?FieldPet::Match(Pet).Second:FieldPet::Match(Pet).First):0:Id;
 if(R.Index!=Id){
  if(Clip!=R.Done){End(false,TEXT("missing clip"));return;}
  if(Id>R.Last){
   const int PetCount=FMath::Max(0,R.Last-FMath::Max(R.First,Spells)+1);
   End(R.Starts==Clip&&R.Recasts==Clip-PetCount&&R.Replies==PetCount&&
    R.Arts==PetCount&&R.Live==PetCount,TEXT("spell and companion reels"));return;
  }
  R.Index=Id;R.Next=0;R.Rounds=R.Shown=R.InFrame=0;
  auto& P=*F.P;
  P.PetSlot=Pet;
  P.EquipSpell(0,School);
  if(P.SpellSlot(0)!=School||P.SpellMK(School)<5){End(false,TEXT("invalid school kit"));return;}
  if(!Clip){
   F.Sector();F.AddBot(2);F.AddBot(1);F.AddBot(1);
  }else{
   F.PetEscort.Reset(F);F.Pets.Reset(F);F.Magic.Reset(F);
   F.ResetFX();F.Hit=F.Hurt=F.Cast=F.Kick=F.Shock=F.Roll=F.Landing=0;
   F.Heal=F.Pulse=F.Slide=F.DashCD=F.Evade=F.Walk=F.Turbo=F.Aim=0;
   F.Fire=F.Swap=F.Reload=F.Energy=F.Heat=F.BarrelSpeed=0;
   F.GetCharacterMovement()->StopMovementImmediately();
   F.GetCharacterMovement()->ClearAccumulatedForces();
   F.SetActorLocationAndRotation(FVector(0,0,98),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
  }
  F.HP=P.MaxHP()*((Pet==FieldPet::Nori||Pet==FieldPet::Lux)?.44f:.88f);
  F.Shield=0;F.Magic.Mana=F.Magic.MaxMana;
  F.Ammo=Pet==FieldPet::Gasket?8:P.Magazine();F.Mags.Add(0,F.Ammo);
  F.Spawn=999;F.Left=4;F.SavePending=false;
  if(F.Bots.Num()!=4){End(false,TEXT("expected four enemies"));return;}
  const float Front=Partner?1090.f:School==3?1120.f:School==6?642.f:School==5?710.f:860.f;
  const bool Wide=Pet==FieldPet::Faro||Pet==FieldPet::Rime;
  for(int J=0;J<F.Bots.Num();++J){
   auto& B=F.Bots[J];
   if(!IsValid(B.Actor)){End(false,TEXT("lost enemy rig"));return;}
   // Reserve the left lane for tall partners. Their silhouette guard
   // correctly stows the rig if a target walks behind their head.
   const float Lateral=Wide?(J==0?207.f:J==1?0.f:J==2?427.f:599.f):
    J==0?238.f:J==1?0.f:J==2?-259.f:420.f;
   const FVector Spot(Front+(J==0?84.f:J==3?185.f:0.f),Lateral,0);
   B.Pos=B.Prev=F.Nav.OnFloor(Spot);B.Actor->SetActorLocation(B.At(85));
   B.HP=B.Max=100000;B.Attack=.9f+.23f*J;B.Turn=180;B.Stun=Partner?1.3f:.46f;
   B.Wind=B.Dash=B.Strike=B.Marked=B.Burn=B.ChilledUntil=B.ArcUntil=B.SoakedUntil=B.Disrupt=B.HeatTick=B.Flash=0;
   B.Variant=Pet==FieldPet::Mica&&J==1?3:0;
   B.Pattern=0;B.Reaction={};
  }
  // Begin each pet take one pip below full. Only a real assist or a
  // qualifying weapon contact can pay the last pip and release the art.
  if(Partner)F.Pets.Art.Meter.Points=FieldPet::Arts::Capacity-1;
  UE_LOG(LogTemp,Display,TEXT("LessonFootage begin %02d %s"),Id,
   Partner?ANSI_TO_TCHAR(FieldPet::Card(Pet).Name):P.SpellName(School));
 }
 if(F.Dead||F.Clear||F.Menu||F.Bots.Num()!=4||F.P->PetSlot!=Pet||F.HP<=0){
  End(false,TEXT("interrupted fight"));return;
 }
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 const bool Lens=!Partner&&School==7;
 const bool Zoom=Lens&&((Age>.81f&&Age<1.82f)||(Age>2.97f&&Age<4.08f));
 PC.InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftTriggerAxis,Zoom?.84f:0.f,
  F.Clock-Before,1,FPlatformTime::Cycles64()));
 auto Tap=[&](FKey Key,float T){
  if(At(T)||At(T+.075f))PC.InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 const float First=Partner?1.06f:.64f,Again=Lens?2.35f:2.01f;
 const auto Eye=F.Eye->GetComponentLocation();
 int Focus=1;
 if(Partner&&F.Pets.Art.Aiming()){
  for(int J=0;J<F.Bots.Num();++J)if(F.Pets.Art.Subject.Get()==F.Bots[J].Actor)Focus=J;
 }else if(!Partner&&School==5&&Age>2.64f&&Age<3.55f)Focus=2;
 FVector Aim=F.Bots[Focus].At(108);
 if(!Partner&&(School==2||School==4||School==6)&&Age<2.28f)Aim.Z-=53.;
 if(!Partner&&School==3&&Age>.88f&&Age<1.54f&&F.Magic.WolfTime>0)
  Aim=FMath::Lerp(Aim,F.Magic.WolfAt,.22);
 if(Partner){
  const FVector Source=F.PetEscort.Source(F);
  if(!Source.IsNearlyZero()){
   ++R.Shown;
   const FVector Screen=PC.GetControlRotation().UnrotateVector(Source-Eye);
   if(Age>=Lead&&Age<Lead+84.f/18.f&&Screen.X>70&&FMath::Abs(Screen.Y)<.8*Screen.X&&FMath::Abs(Screen.Z)<.43*Screen.X)
    ++R.InFrame;
   if(Age<.68f||(Age>1.39f&&Age<2.37f&&Pet!=FieldPet::Cirrus&&Pet!=FieldPet::Faro&&Pet!=FieldPet::Rime)){
    const auto View=(Aim-Eye).GetSafeNormal();
    const auto ToPet=(Source-Eye).GetSafeNormal();
    if(FVector::DotProduct(View,ToPet)>.2)Aim=Eye+FMath::Lerp(View,ToPet,Pet==FieldPet::Faro||Pet==FieldPet::Rime?.50:.28)*540.;
   }
  }
 }
 const FRotator Angle=(Aim-Eye).Rotation();
 PC.SetControlRotation(Age<.16f?Angle:FMath::RInterpTo(PC.GetControlRotation(),Angle,F.Clock-Before,11.f));
 if(Age>2.64f&&!Zoom){
  const float Side=Partner?.19f:School==6?-.30f:.27f;
  F.AddMovementInput(FVector::RightVector,Side*FMath::Sin((Age-2.64f)*2.0f));
  if(FVector::Dist2D(Aim,Eye)<660.)F.AddMovementInput(-Angle.Vector().GetSafeNormal2D(),.40f);
 }
 Tap(EKeys::One,First);
 if(!Partner)Tap(EKeys::One,Again);
 if(At(First+.23f)){
  if(F.Magic.Casts[School]!=1){End(false,TEXT("rejected opening spell"));return;}
  ++R.Starts;
 }
 if(!Partner&&At(Again+.24f)){
  if(F.Magic.Recasts[0].Releases!=1){End(false,TEXT("rejected recast"));return;}
  ++R.Recasts;
 }
 if(Partner&&Pet==FieldPet::Faro){
  for(int I=0;I<5;++I)if(At(2.04f+I*.45f))F.Bolt(F.Bots[2+I%2].At(130),F.GetActorLocation(),1220,4);
 }
 const bool Shoot=Partner?Age>2.45f:School==5?Age>1.f:Age>3.54f;
 if(Shoot&&Age<4.97f&&Age>=R.Next&&!Zoom&&F.Fire<=0&&F.Reload<=0&&F.Ammo>0){
  F.Shoot();
  R.Next=Age+(School==5?.44f:Partner?.29f:.51f);++R.Rounds;
 }
 FReel::Capture(F,Partner?FReel::Pet(Pet-1):FReel::Spell(School),Age-Lead,84,18);
 if(At(Period-.21f)){
  const auto& Art=F.Pets.Art;
  UE_LOG(LogTemp,Display,TEXT("LessonFootage end id=%02d casts=%d hits=%d beams=%d recasts=%d beats=%d shots=%d assist=%d reply=%d arts=%d artBeats=%d shown=%d"),
   Id,F.Magic.Casts[School],F.Magic.Hits[School],F.Magic.Beams,F.Magic.Recasts[0].Releases,
   F.Magic.Recasts[0].Beats,R.Rounds,F.Pets.Assists,F.Pets.Answers,Art.Releases,Art.Beats,R.Shown);
  if(Partner){
   UE_LOG(LogTemp,Display,TEXT("LessonFootage partner composition id=%d onscreen=%d"),Id,R.InFrame);
   if(F.Pets.Answers&&F.Pets.Assists&&(!FieldPet::Newcomer(Pet)||F.Pets.Affinities>0))++R.Replies;
   if(Art.Releases&&Art.Beats)++R.Arts;
   if(R.Shown>12&&R.InFrame>36)++R.Live;
  }else if(!F.Magic.Recasts[0].Beats||!F.Magic.Hits[School]||(Lens&&!F.Magic.Beams)){
   End(false,TEXT("missing spell contact"));return;
  }
  ++R.Done;
 }
}
#endif
