#include "VocationCast.h"
#include "VocationShapes.h"
#include "VocationEchoes.h"
#include "VocationEchoFX.h"
#include "Field.h"
#include "AudioFX.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "Misc/Paths.h"
#include "VocationSeasCast.inl"

FString FPathCast::FollowTag(bool ShowClock)const
{
 const auto Offer=FollowOffer();
 if(!Offer.Pending())return FString();
 if(!Offer.Ready())return ShowClock?FString::Printf(TEXT("in %d.%ds"),Offer.Wait/10,Offer.Wait%10):FString(TEXT("Wait"));
 FString Stage=Offer.ReplyOnly()?TEXT("2 only"):Offer.Press==2?TEXT("2/3"):Offer.Charged?TEXT("3/3+"):TEXT("3/3");
 if(ShowClock)Stage+=FString::Printf(TEXT("  %d.%ds"),Offer.Left/10,Offer.Left%10);
 return Stage;
}

void FPathCombat::Cancel()
{
 for(auto& Slot:Slots)Slot.Hide();
 Grip.Cancel();Recent=-1;Notice=0;Tip.Reset();EchoTime=0;EchoSlot=-1;
}
void FPathCombat::Reset()
{
 for(auto& Slot:Slots)Slot.Destroy();
 *this=FPathCombat{};
}
void FPathCombat::Bind(AField& F)
{
 if(!F.P)return;
 const auto& P=*F.P;
 if(Owner.Get()!=&P){Reset();Owner=F.P.Get();}
 const int Role=P.Calling();
 const int64 Code=P.CallingBuild();
 const int Focus=P.CallingFocus();
 if(Id==Role&&Build==Code&&Focus==Pins&&Loan==P.Bench.Loan)return;
 Id=Role;Build=Code;Pins=Focus;Loan=P.Bench.Loan;
 Cancel();
 for(int Col=0;Col<3;++Col){
  auto& Slot=Slots[Col];
  const float Owed=FMath::Clamp(Slot.CD/Slot.Period,0.f,1.f);
  Slot.Plan=FluxEvolution::Resolve(Id,Col,Build,Focus);
  Slot.Extra=FluxClasses::Echo(Build,Col);
  if(!Slot.Plan.Valid())continue;
  Slot.Period=Slot.Art().CD;Slot.CD=Owed*Slot.Period;
  constexpr unsigned Materials[int(FluxArts::ETone::Count)]={0xffb871,0xff6226,0x68eaff,0x8491ff,0xffeaa0,0xd985ff,0x6efa92,0x42ffd3,0x47caff};
  const uint32 V=Materials[int(Slot.Tone())];
  Slot.Color=FLinearColor::FromSRGBColor(FColor((V>>16)&255,(V>>8)&255,V&255));
 }
 F.Classes.LoadEffects();
}
void FPathCombat::Tick(AField& F,float Dt)
{
 if(!F.Calling.Valid(F)||Dt<=0)return;
 Bind(F);Notice=FMath::Max(0.f,Notice-Dt);EchoTime=FMath::Max(0.f,EchoTime-Dt);
 for(auto& Slot:Slots)Slot.Tick(F,Dt);
}
float FPathCombat::Guard(AField& F,float Power)
{
 if(Power<=0||!F.Calling.Valid(F)||F.Calling.Resolving)return Power;
 float Mult=1;
 for(auto& Slot:Slots)if(Slot.Up)Mult*=Slot.Guard(F);
 return FMath::Max(.29f,Mult)*Power;
}
bool FPathCombat::Launch(AField& F,int Col)
{
 if(Col<0||Col>=3||!F.Calling.Valid(F)||F.Proof.Pending||F.Calling.Resolving||!F.Eye)return false;
 F.Calling.Bind(F);Bind(F);
 auto& S=Slots[Col];
 if(!S.Plan.Valid())return false;
 auto Fail=[&](FString Reason){
  if(S.Alert<=0){FluxSoundAtGain(F.GetWorld(),958,.16f);S.Alert=.32f;}
  Tip=MoveTemp(Reason);Notice=1.56f;Recent=Col;return false;
 };
 if(!S.Plan.CanCast(Loan)){
  return Fail(FString::Printf(TEXT("Learn %s first"),ANSI_TO_TCHAR(FluxTalents::Node(Id,Col).Name)));
 }
 if(S.CanReturn()){
  const auto Here=F.GetActorLocation();
  const double Gap=FVector::Dist2D(Here,S.Origin);
  if(Gap<55.)return Fail(TEXT("Step away from your anchor"));
  if(Gap>S.Art().Reach||FMath::Abs(Here.Z-S.Origin.Z)>90.||!F.Calling.Visible(F,Here,S.Origin))
   return Fail(TEXT("Move closer to your anchor"));
  if(F.Slip.Traveling()||F.Slip.IsTethered()||F.Mobility.Launch||F.Mobility.Airborne||F.Mobility.Deployed())
   return Fail(TEXT("Land before returning"));
  S.Dismiss=true;
  Recent=Col;Notice=1.1f;Tip.Reset();
  return true;
 }
 if(S.Up&&FluxSeas::Path(S.Plan.Icon)){
  if(S.FollowReady())return S.FollowUp(F);
  const auto Offer=S.FollowOffer();
  if(Offer.Pending())return Fail(FString::Printf(TEXT("%s    in %d.%ds"),ANSI_TO_TCHAR(S.FollowName()),Offer.Wait/10,Offer.Wait%10));
  if(S.Sea.Done==1)return Fail(TEXT("Too late for a third press"));
 }
 if(S.Armed()&&S.Form()!=FluxArts::EForm::Recall)return S.Recast(F);
 if(S.Up||S.CD>0)return Fail(FString::Printf(TEXT("%s    %.1fs"),ANSI_TO_TCHAR(S.Art().Label),S.CD));
 if(S.Form()==FluxArts::EForm::Evade&&(F.Slip.Traveling()||F.Slip.IsTethered()||F.Mobility.Airborne||F.Mobility.Launch||F.Evade>0))
  return Fail(TEXT("Finish your move first"));
 if(F.Proof.Active)F.Proof.Start(F);
 S.Begin(F);
 if(FluxSeas::Path(S.Plan.Icon))F.Calling.Signal(F,FluxTalents::EWhen::Opener);
 F.Duets.Arm(F,&S.Plan,Loan);
 Recent=Col;Notice=1.48f;Tip.Reset();if(EchoSlot!=Col)EchoTime=0;
 return true;
}
FluxPathKeys::FAction FPathCombat::Read(AField& F,APlayerController& PC,bool Aiming,float Dt)
{
 using namespace FluxPathKeys;
 auto Tap=[&](FKey K){return PC.WasInputKeyJustPressed(K)&&!F.Quick.Blocked(K);};
 FluxPathKeys::FFrame Poll;
 const auto Y=EKeys::Gamepad_FaceButton_Top;
 Poll.Available=LivePad(F.Rejoin.Foreground,F.Rejoin.BlockPad,F.Rejoin.LensBlocked,
    F.PadLink.PreviewGuard,F.PadLink.Status.Suspect)&&!F.Quick.Blocked(Y)&&F.Calling.Valid(F);
 Poll.Aiming=Aiming;Poll.TopPressed=Tap(Y);Poll.TopHeld=PC.IsInputKeyDown(Y);
 Poll.TopReleased=PC.WasInputKeyJustReleased(Y);
 Poll.Left=Tap(EKeys::Gamepad_LeftShoulder);Poll.Middle=Tap(EKeys::Gamepad_FaceButton_Left);
 Poll.Right=Tap(EKeys::Gamepad_RightShoulder);Poll.Delta=Dt;
 auto Out=Grip.Step(Poll);
 if(!F.Calling.Valid(F)||!F.Rejoin.Foreground)return {};
 if(!Out.Signature&&Out.Branch<0&&!Out.Mask){
  const bool Left=Tap(EKeys::Four),Middle=Tap(EKeys::Five),Right=Tap(EKeys::Six);
  if(int(Left)+int(Middle)+int(Right)==1){
   Out.Branch=Left?0:Middle?1:2;
   Out.Swap=false;
  }
 }
 return Out;
}
// Each trained extension supplies a voluntary second press. It never starts
// another timer or replaces the main or pinned effects. Recall pays only
// after a successful sweep, so an obstructed return remains retryable.
bool FPathCast::Recast(AField& F)
{
 if(!Armed()||!Plan.Valid()||F.Calling.Resolving)return false;
 const auto& Skill=FluxEncore::Skill(Plan.Id,Plan.Col,Extra);
 if(!Skill.First.Any()||!Skill.Second.Any())return false;
 SpentExtra=true;++Recasts;
 const auto Spot=Point(F,Skill.First.Site);
 Resolve(F,Skill.First,false,true);
 Resolve(F,Skill.Second,false,true);
 FluxEncore::Animate(F,*this,Extra,Spot);
 F.Arts.Recent=Plan.Col;F.Arts.Tip=ANSI_TO_TCHAR(Skill.Name);F.Arts.Notice=1.21f;
 return true;
}
void FPathCast::Hide()
{
 Up=Dismiss=false;GuardTime=0;Lock.Reset();Prior.Reset();Sea={};
 Plate.Hide();Body.Hide();
}
void FPathCast::Destroy(){Hide();Plate.Destroy();Body.Destroy();}
void FPathCast::Begin(AField& F)
{
 Hide();
 const auto& D=Art();
 Up=true;CD=Period;Elapsed=Paint=Wind=Grip=GuardTime=Signal=Next=Stride=0;
 Count=Hits=Deflect=Applied=Fired=Stamps=Set=Discharges=0;
 LastBeat=-1;Auxiliary=false;SpentExtra=false;
 ++Starts;
 const auto Eye=F.Eye->GetComponentLocation();
 Origin=F.GetActorLocation();Anchor=F.Nav.OnFloor(Origin)+FVector(0,0,9);
 Forward=F.GetControlRotation().Vector().GetSafeNormal2D();
 if(Forward.IsNearlyZero())Forward=F.GetActorForwardVector().GetSafeNormal2D();
 if(Forward.IsNearlyZero())Forward=FVector::ForwardVector;
 Side=FVector::CrossProduct(FVector::UpVector,Forward);
 Course=Plan.Icon==55?Side:Forward;
 const int I=F.Calling.Look(F,D.Reach,.73f);
 if(I>=0){
  Lock=F.Bots[I].Actor;Aim=Wildhunt::Body(F.Bots[I]);
 }else{
  const auto Dir=F.GetControlRotation().Vector();
  const float Reach=FMath::Min(D.Reach,1520.f);
  FVector To=Eye+Dir*Reach;
  FHitResult Hit;
  FCollisionQueryParams Query(NAME_None,false,&F);
  if(F.GetWorld()->LineTraceSingleByChannel(Hit,Eye,To,ECC_Visibility,Query))To=Hit.ImpactPoint-Dir*15.;
  Aim=To;
 }
 Target=Last=Aim;
 Seat=F.Calling.Place(F,Aim);Post=Seat;
 Trail=Origin;
 for(auto& Spot:Spots)Spot=Seat;
 switch(Form()){
 case EForm::Recall:case EForm::Ward:case EForm::Retaliate:
  Post=Seat=Anchor;break;
 case EForm::Evade:
  F.Evade=FMath::Max(F.Evade,.24f);F.Slide=.28f;F.Bind=0;F.Roll=Plan.Col==2?1:-1;
  F.Blades.DashTime=.56f;
  F.Calling.Signal(F,FluxTalents::EWhen::Dash);break;
 case EForm::Summon:
  Post=F.Calling.Place(F,Anchor+Forward*230.-Side*112.);
  if(Plan.Icon==5||Plan.Icon==31)Post.Z+=142.;break;
 case EForm::Turret:
  Post=F.Calling.Place(F,Anchor+(Seat-Anchor).GetClampedToMaxSize(474.)+Side*131.);break;
 case EForm::Mines:case EForm::Bombard:
  for(int J=0;J<D.Count&&J<5;++J){
   const double Turn=360.*J/D.Count+22.*Plan.Col;
   Spots[J]=F.Calling.Place(F,Seat+Forward.RotateAngleAxis(Turn,FVector::UpVector)*D.Radius*(Form()==EForm::Bombard?.36:.56));
  }
  break;
 default:break;
 }
 F.Hands.Cue(Form()==EForm::Blade?FFluxHandRig::Cup:Plan.Col==1?FFluxHandRig::Point:FFluxHandRig::CastOpen,Spellhand::Operator);
 FluxSoundAtGain(F.GetWorld(),FluxClasses::Extended(Plan.Id)?FluxAspects::Cue(Plan.Id,Plan.Col):1269+Plan.Icon,.59f);
 Signal=.24f;
 Trigger(F,EBeat::Open);
 if(Form()==EForm::Mines||Form()==EForm::Trap)Next=D.Span-(D.Count*.39f);
 if(Form()==EForm::Bombard||Form()==EForm::Shatter)Next=.46f;
 if(Form()==EForm::Summon||Form()==EForm::Turret)Next=.29f;
 if(Form()==EForm::Retaliate)Next=D.Span*.36f;
 if(Form()==EForm::Recall)Next=.22f;
 if(Next==0){Fire(F,Count++);Next=D.Span/(D.Count+.38f);}
 if(Hits>0)Trigger(F,EBeat::Impact);
 UpdateArt(F);
}
void FPathCast::Tick(AField& F,float Dt)
{
 auto Decay=[&](float& Time){Time=FMath::Max(0.f,Time-Dt);};
 Decay(CD);Decay(Alert);
 if(!Up)return;
 const auto& D=Art();
 const float Was=Elapsed;
 Elapsed+=Dt;Paint-=Dt;
 Decay(Grip);Decay(Signal);Decay(GuardTime);Decay(Wind);
 Travel(F,Dt,Was);
 Dismiss=false;
 const bool Mine=Form()==EForm::Mines||Form()==EForm::Trap;
 const bool Counter=Form()==EForm::Retaliate;
 if(Mine&&Elapsed>=.37f&&Grip<=0&&Count<D.Count){
  const FVector Base=(Form()==EForm::Mines?Spots[Count]:Seat)+FVector(0,0,82);
  if(Pick(F,Base,D.Radius)>=0)Next=Elapsed;
 }
 // A late frame repays outstanding pulses once. Mines without a target
 // ripple out near expiry. Guard replies have priority over timed shots.
 for(int Safe=0;Safe<10&&Count<D.Count&&(Elapsed>=Next||Elapsed>=D.Span);++Safe){
  Fire(F,Count++);
  if(Mine){Grip=.34f;Next=FMath::Max(Elapsed+.34f,D.Span-(D.Count-Count)*.39f);}
  else if(Counter)Next=Elapsed+FMath::Max(.35f,(D.Span-Elapsed)/(D.Count-Count+.6f));
  else Next+=D.Span/(D.Count+.38f);
  if(Hits>0)Trigger(F,EBeat::Impact);
 }
 if(Elapsed>=D.Span*.5f)Trigger(F,EBeat::Half);
 if(Elapsed>=D.Span){Finish(F);return;}
 UpdateArt(F);
}
void FPathCast::Finish(AField& F)
{
 if(!Up)return;
 Trigger(F,EBeat::Impact);
 Trigger(F,EBeat::Half);
 Trigger(F,EBeat::End);
 Impact(F,Form()==EForm::Recall?Origin:Last,1.16f);
 FluxSoundAtGain(F.GetWorld(),FluxClasses::Extended(Plan.Id)?FluxAspects::Cue(Plan.Id,3):1338+Plan.Icon,.38f);
 ++Exits;Hide();
}
