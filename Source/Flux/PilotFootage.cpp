#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Hero.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"

// Only the director is scripted. Real operator powers, enemies, weapon fire,
// projectile interception and camera tracking run through the normal game.
void FluxPilotFootage(AField& F,APlayerController& PC,float Before)
{
 struct FRun{
  bool Done=false;
  int Index=-1,First=0,Last=Crew::Count-1,Casts=0,Rounds=0,Salvos=0,Reached=0;
  int PerClip=0;
  float Period=0;
  FVector CastTarget=FVector::ZeroVector;
  TWeakObjectPtr<UFluxSave> Original;
  TArray<uint8> Image;
 };
 static FRun R;
 if(R.Done)return;
 constexpr float Start=.32f,Duration=5.04f,Lead=.18f;
 auto Bytes=[](UFluxSave* P){
  TArray<uint8> Data;
  if(P)UGameplayStatics::SaveGameToMemory(P,Data);
  return Data;
 };
 auto End=[&](bool Ok,const TCHAR* Reason){
  F.TrialFail|=!Ok;R.Done=true;
  UE_LOG(LogTemp,Display,TEXT("PilotFootage complete %s %s t=%.3f id=%d casts=%d rounds=%d salvos=%d shots=%d"),
   F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Reason,F.Clock,R.Index,R.Casts,R.Rounds,R.Salvos,R.PerClip);
  FPlatformMisc::RequestExit(false);
 };
 if(!FReel::Filming()||!F.Test||!F.TrialMode||F.Automation||!F.P||F.P->SaveRevision()||
   F.P->GetOuter()!=GetTransientPackage()||F.SaveFail||F.TrialFail||F.Clock>Start+Duration*Crew::Count+14.f){
  End(false,TEXT("isolated offscreen filming required"));return;
 }
 if(F.Clock<Start)return;
 if(R.Index<0){
  FParse::Value(FCommandLine::Get(),TEXT("FluxPilotFrom="),R.First);
  FParse::Value(FCommandLine::Get(),TEXT("FluxPilotTo="),R.Last);
  if(!Crew::Valid(R.First)||!Crew::Valid(R.Last)||R.First>R.Last||F.Ready||F.Practice||F.Story||F.Proof.Active){
   End(false,TEXT("bad range or title state"));return;
  }
  R.Original=F.P.Get();R.Image=Bytes(F.P.Get());
  F.Story=F.P;
  F.Practice=F.Ready=true;
  F.P=FProofRoom::MakeLoan();
  F.P->Level=50;F.P->Wave=1;
  F.P->JourneyId=0;F.P->CampaignSeed=F.Seed=757;
  F.P->HeroRanks.Init(0,Crew::RankSlots);F.P->HeroChoices.Init(0,Crew::ChoiceSlots);
  F.P->HeroPaths.Init(0,Crew::Count);
  F.P->PetSlot=0;F.P->Equipped=0;
  F.Tune[5]=0;F.Tune[6]=.65f;F.Tune[7]=0;
 }
 if(F.Story.Get()!=R.Original.Get()||F.P==F.Story||!F.Practice||!F.Ready||F.Proof.Active){
  End(false,TEXT("lost loan isolation"));return;
 }
 // Two long powers need an edit between their opening and release.
 // Omit the wait in the middle. Every recorded frame is still live play.
 const auto Cut=[](int Hero){return Hero==Crew::Lyra||Hero==Crew::Orris?2.62f:0.f;};
 float Base=Start;
 int H=R.First;
 while(H<=R.Last&&F.Clock>=Base+Duration+Cut(H)){
  Base+=Duration+Cut(H);
  ++H;
 }
 const int Clip=H-R.First;
 const float Age=F.Clock-Base;
 auto At=[&](float T){return Before<Base+T&&F.Clock>=Base+T;};
 // Stage the last twelve around the volume they actually affect. A
 // support spring needs opponents near the player and a falling pin
 // needs clear space above a more distant pack. No visual is authored
 // by the director. Its inputs are aim, movement and normal actions.
 struct FSignalStage{float Range,Wings,Lag,Pause,Stride;};
 static constexpr FSignalStage Staging[]={
  {970,314,135,.44f,.14f}, // Dawn fan
  {889,225,159,.38f,.32f}, // Bell return
  {745,306, 45,.72f,.06f}, // Wellspring
  {990,284,184,.41f,.36f}, // Scissor rail
  {918,285,106,.72f,.16f}, // Bathysphere
  {929,312, 92,.46f,.18f}, // Outriders
  {972,358, 76,.57f,.07f}, // Breakwater
  {940,213,164,.40f,.34f}, // Wake drum
  {1020,217,94,.76f,.14f}, // Pin rain
  {653,190, 52,.55f,.09f}, // Moon pool
  {1114,302,92,.59f,.29f}, // Long convoy
  {954,252,181,.79f,.13f}  // Vortex
 };
 static_assert(UE_ARRAY_COUNT(Staging)==Crew::Yara-Crew::Aris+1);
 const FSignalStage* Signal=H>=Crew::Aris&&H<=Crew::Yara?&Staging[H-Crew::Aris]:nullptr;
 if(R.Index!=H){
  if(R.Index>=0&&(!R.PerClip||R.Reached!=Clip)){End(false,TEXT("no live action"));return;}
  if(H>R.Last){
   F.P=F.Story;F.Story=nullptr;F.Ready=F.Practice=false;
   End(R.Casts==R.Last-R.First+1&&R.Image==Bytes(F.P.Get()),TEXT("all operator reels"));return;
  }
  R.Index=H;R.PerClip=0;R.Period=0;
  auto& P=*F.P;
  if(Clip){
   // A single arena and a single pool of hostile rigs for the whole roll.
   // Reset the previous hero before rebinding the next operator's badge.
   F.Paths.Cancel();
   F.Mobility.Reset(F);
   F.Magic.Reset(F);
   F.ResetFX();
   F.ActiveCrew=Crew::FCast{};
   F.PowerTime=F.HeroCD=F.LastCast=F.Cast=0;
   F.OrbitTime=F.BarrierPulse=F.FieldTick=0;
   F.Hit=F.Hurt=F.Evade=F.DashCD=F.Kick=F.Roll=F.Shock=F.Landing=F.Slide=0;
   F.Heat=F.BarrelSpeed=F.Energy=F.Pulse=F.Heal=F.Echo=0;
   F.Walk=F.Turbo=F.Bind=0;
   F.SetActorLocationAndRotation(FVector(0,0,98),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
   F.GetCharacterMovement()->StopMovementImmediately();
   F.GetCharacterMovement()->ClearAccumulatedForces();
   F.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
   F.StopJumping();
  }
  P.Hero=H;
  // One real rank in the recommended skill, with its prerequisites.
  const int Skill=OperatorCards::Note(H).Talent;
  for(int J=Skill;J>=0;J-=2)P.HeroRanks[H*Crew::Nodes+J]=1;
  if(!Clip){
   F.Sector();
   F.AddBot(1);F.AddBot(1);
  }else F.BadgeSwap();
  F.Spawn=999;F.Left=3;
  if(F.Bots.Num()<3){End(false,TEXT("encounter unavailable"));return;}
  // A different formation for the chase, support field and long shots.
  const float Stage=Signal?Signal->Range:H==Crew::Ivo?274.f:H==Crew::Ione?317.f:H==Crew::Opia?355.f:
   H==Crew::Seya?329.f:H==Crew::Nox?668.f:H==Crew::Neve?601.f:
   H==Crew::Zeno||H==Crew::Doro?1195.f:H==Crew::Omar?1050.f:825.f;
  const float Front=H==Crew::Tern?1150.f:H==4?1030.f:H==2?715.f:H==Crew::Kora?825.f:OperatorRules::Valid(H)?Stage:885.f;
  for(int J=0;J<F.Bots.Num();++J){
   auto& B=F.Bots[J];
   const float Wing=Signal?Signal->Wings:258.f;
   const float Offset=J==0?0.f:J==1?-Wing:Wing;
   const double Formation=H==Crew::Zeno||H==Crew::Voss?J*135.:J==2?(Signal?Signal->Lag:92.):0.;
   const double Sideways=H==Crew::Zeno?.24:H==Crew::Voss?.52:Front<375.f?.54:1.;
   // Keep the heavy behind the three vents. The wings approach from
   // each side of the spring, where the second and third pulses land.
   const float RankRange=H==Crew::Ceto&&J!=0?458.f:Front;
   const FVector Mark(RankRange+Formation,Offset*Sideways,0);
   B.Pos=B.Prev=F.Nav.OnFloor(Mark);
   B.Actor->SetActorLocation(B.At(85));
   // The cast must have enough time to complete even at point-blank range.
   B.HP=B.Max=100000.f;
   B.Attack=.78f+.27f*J;B.Stun=.14f;
   B.Wind=B.Dash=B.Strike=B.Marked=B.Burn=B.ChilledUntil=B.ArcUntil=B.HeatTick=B.Flash=0;
   B.Pattern=0;B.Reaction={};
   if(OperatorRules::Valid(H)){
    B.Cloaked=B.StitchProtected=false;
    B.Actor->SetActorHiddenInGame(false);
    B.PushCD=B.Readiness=0;
    B.Stun=Signal?Signal->Pause:H==Crew::Ivo?.74f:H==Crew::Zeno?1.23f:.35f;
   }
  }
  R.CastTarget=F.Bots[0].At(105);
  F.HP=P.MaxHP()*(H==1||H==Crew::Ione||H==Crew::Myra||H==Crew::Ceto||H==Crew::Lumi?.46f:.93f);F.Shield=0;
  F.Magic.Mana=F.Magic.MaxMana;F.Swap=F.Reload=F.Fire=0;
  F.Ammo=H==0?3:H==Crew::Tycho||H==Crew::Voss||H==Crew::Pax?9:P.Magazine();F.Mags.Add(0,F.Ammo);
  PC.SetControlRotation((F.Bots[0].At(108)-F.Eye->GetComponentLocation()).Rotation());
  UE_LOG(LogTemp,Display,TEXT("PilotFootage start %02d %s %s"),H,Crew::Name(H),Crew::Power(H));
 }
 if(F.Dead||F.Clear||F.Menu||!F.Bots.Num()||F.P->Hero!=H||F.HP<=0){
  End(false,TEXT("interrupted encounter"));return;
 }
 const float Stamp=H==Crew::Echo?1.22f:H==0?.87f:H==Crew::Orris?.34f:.55f;
 const float Active=Age-Stamp;
 const bool Painting=H==Crew::Lyra;
 const bool Holding=H==6||H==Crew::Kora||H==Crew::Beryl||
  (OperatorRules::Valid(H)&&OperatorRules::Blocks(OperatorRules::At(H).Form));
 // Keep the target under the real sights. For the loom, sweep both wings
 // then return to center in time to see the marked pack discharge.
 int Target=0;
 if(Painting&&Active>.58f&&Active<2.24f)Target=Active<1.36f?1:2;
 if(H==Crew::Echo&&Age<.71f)Target=1;
 if(H==Crew::Tycho&&Active>.47f&&Active<1.65f)Target=Active<.99f?1:2;
 if(H==Crew::Reko&&Active>.33f&&Active<1.68f)Target=Active<1.f?2:1;
 if(H==Crew::Faye&&Active>.39f&&Active<1.20f)Target=Active<.82f?1:2;
 const auto& Center=F.Bots[Target%F.Bots.Num()];
 const FVector Eye=F.Eye->GetComponentLocation();
 FVector Aim=Center.At(105);
 if(Signal&&Active<=0.f)R.CastTarget=Aim;
 if(Signal&&Active>=0.f&&F.OperatorArt.Active())
 {
  // Keep the planted center in view after its target moves. Give the
  // arc of the bell, rising blades and falling pins their own headroom.
  const float T=FMath::Clamp(Active/FMath::Max(.1f,F.OperatorArt.Kit.Duration),0.f,1.f);
  const float Ease=FMath::Sin(PI*T);
  if(H==Crew::Aris)Aim+=FVector(0,52.*FMath::Sin(T*PI*2.),-17.+39.*T);
  if(H==Crew::Beck)Aim+=FVector(0,102.*FMath::Sin(T*PI*2.),16.*Ease);
  if(H==Crew::Ceto)
  {
   // Follow the rising water. Glance toward each wing at eruption.
   Aim.Y+=Ease*FMath::Sin((T-.43f)*PI*3.f)*156.;
   Aim.Z+=Ease*23.;
  }
  if(H==Crew::Dian||H==Crew::Pax)Aim=FMath::Lerp(Aim,R.CastTarget,.34*Ease);
  if(H==Crew::Goro)Aim.Z-=23.*Ease;
  if(H==Crew::Hali)Aim.Z-=56.*Ease;
  if(H==Crew::Lumi)Aim+=FVector(0,67.*FMath::Sin(T*PI*2.),-31.*Ease);
  if(H==Crew::Ivar||H==Crew::Yara||H==Crew::Enzo)
  {
   Aim=FMath::Lerp(Aim,R.CastTarget,.83*Ease);
   Aim.Z+=Ease*(H==Crew::Ivar?132.:H==Crew::Enzo?74.:39.);
  }
 }
 if(H==Crew::Briar&&Active<.1f)Aim=F.Nav.OnFloor(FVector(368,0,0));
 if(H==Crew::Vale&&Active<.1f)Aim=F.Nav.OnFloor(FVector(680,0,0));
 if(H==Crew::Cairn&&Active>.15f&&Active<1.4f)
  Aim=FMath::Lerp(Aim,FVector(322,-95,93),.54);
 if(H==Crew::Rill&&Active>.18f&&Active<1.7f&&F.Firefly.Active())
  Aim=FMath::Lerp(Aim,F.Firefly.Fox+FVector(0,0,50),.53);
 if(H==Crew::Beryl&&Active>.24f&&Active<2.56f)
  Aim=FMath::Lerp(Aim,F.Constellation.Anchor,.42);
 const FRotator View=(Aim-Eye).Rotation();
 PC.SetControlRotation(Age<.12f?View:FMath::RInterpTo(PC.GetControlRotation(),View,F.Clock-Before,Painting?12.f:8.5f));
 // Smooth, short strafes keep the camera moving without making the
 // preview nauseating. The disc bends back and the pressure rig recharges.
 if(Age>1.05f&&Age<3.82f&&H!=Crew::Tern&&H!=Crew::Beryl&&H!=Crew::Kora&&H!=Crew::Rill){
  const float Side=Signal?Signal->Stride:H==Crew::Juno?.65f:H==Crew::Kest?.90f:H==Crew::Neve||H==Crew::Seya?.53f:H==Crew::Ivo?.08f:.25f;
  F.AddMovementInput(FVector::RightVector,Side*FMath::Sin((Age-1.05f)*2.27f));
 }
 if(H==Crew::Ceto&&Active>.29f&&Active<1.78f)
  F.AddMovementInput(-FVector::ForwardVector,.19f);
 else if(H==Crew::Ivo&&Active>.35f&&Active<2.15f)
  F.AddMovementInput(-View.Vector().GetSafeNormal2D(),.31f);
 else if(Age>1.8f&&H!=Crew::Tern&&FVector::Dist2D(Eye,Aim)<420.)
  F.AddMovementInput(-View.Vector().GetSafeNormal2D(),.52f);
 auto Tap=[&](FKey Key,float T){
  if(At(T)||At(T+.068f))PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
    Key,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 Tap(EKeys::Z,Stamp);
 if(H==Crew::Rill)Tap(EKeys::Z,Stamp+1.58f);
 if(H==Crew::Suri||H==Crew::Kest)Tap(EKeys::One,Stamp+1.06f);
 if(At(Stamp+.23f)){
  if(F.HeroCD<=0||F.ActiveCrew.Hero!=H){
   UE_LOG(LogTemp,Error,TEXT("PilotFootage FAIL rejected %s at %s, %s"),Crew::Power(H),*F.GetActorLocation().ToString(),*F.Toast);
   End(false,TEXT("operator cast"));return;
  }
  if(OperatorRules::Valid(H)&&(!F.OperatorArt.Active()||F.OperatorArt.Kit.Hero!=H||!F.OperatorArt.Device.IsValid())){
   End(false,TEXT("missing operator mechanism"));return;
  }
  ++R.Casts;
 }
 // Standard live projectiles showcase the three different guard timings.
 if(Holding){
  for(int J=0;J<(H==Crew::Kora?3:H==Crew::Beryl?10:7);++J){
   const float When=Stamp+(H==Crew::Kora?-.1f:.18f)+J*(H==6?.47f:.31f);
   if(!At(When))continue;
   const FVector From=F.Bots[J%F.Bots.Num()].At(120);
   F.Bolt(From,F.GetActorLocation(),H==Crew::Kora?2290.f:1340.f,5.f);
   ++R.Salvos;
  }
 }
 const bool Primer=(H==Crew::Echo||H==0)&&Age>.28f&&Active<-.18f;
 const float RifleAfter=Signal?F.OperatorArt.Kit.Duration+.13f:Holding?1.40f:H==Crew::Juno?.21f:.49f;
 const bool CanShoot=Active>RifleAfter&&Age<(Painting?6.1f:4.68f);
 const bool Chime=H==Crew::Orris&&F.Firefly.Active()&&F.Firefly.Window();
 if((Primer||(H==Crew::Orris?Chime:CanShoot))&&Age>=R.Period&&F.Fire<=0&&F.Reload<=0&&F.Ammo>0){
  F.Shoot();
  ++R.Rounds;++R.PerClip;
  R.Period=Age+(H==0?.14f:H==Crew::Orris?.56f:Holding?.45f:.32f);
 }
 const float ReelTime=Age-Lead-FMath::Clamp(Age-2.75f,0.f,Cut(H));
 FReel::Capture(F,FReel::Hero(H),ReelTime,84,18);
 if(At(Duration+Cut(H)-.12f)){
  if(OperatorRules::Valid(H)){
   const auto& Skill=F.OperatorArt;
   UE_LOG(LogTemp,Display,TEXT("PilotFootage power %02d %s pulses=%d/%d hits=%d catches=%d"),
     H,Crew::Power(H),Skill.Pulses,Skill.Kit.Shots,Skill.Hits,Skill.Blocks);
   if(Signal)
   {
    const auto& Ink=Skill.Wake;
    UE_LOG(LogTemp,Display,TEXT("PilotFootage contour %02d visible=%d/%d motifs=%d contacts=%d peak=%d area=%.6f rifle=%.2f"),
       H,Ink.VisibleFrames,Ink.Frames,Ink.Signatures,Ink.Contacts,Ink.Peak,Ink.PeakArea,RifleAfter);
    if(Ink.Ready()||Ink.VisibleFrames<6||Ink.Signatures<Skill.Pulses||!Ink.Contacts||Ink.PeakArea>.0361f)
    {End(false,TEXT("incomplete operator contour"));return;}
   }
   if(Skill.Active()||Skill.Device.IsValid()||Skill.Kit.Hero!=H||
     Skill.Pulses!=Skill.Kit.Shots||!Skill.Hits||(Holding&&!Skill.Blocks)){
    End(false,TEXT("incomplete operator demonstration"));return;
   }
  }
  ++R.Reached;
  UE_LOG(LogTemp,Display,TEXT("PilotFootage end %02d %s rounds=%d cooldown=%.1f health=%.0f"),
   H,Crew::Name(H),R.PerClip,F.HeroCD,F.HP);
 }
}
#endif
