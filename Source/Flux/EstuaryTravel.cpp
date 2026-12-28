#include "EstuaryTravel.h"
#include "Field.h"
#include "AudioFX.h"
#include "BasinPlan.h"
#include "SoundingRules.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"

bool FEstuaryTravel::Legal(const AField& F)const
{
 return F.Trek.Mode(F)&&!F.Story&&!F.P->ReadOnly()&&!F.P->PeakAt&&
  !F.Dungeon.Active()&&!F.Summit.Active()&&!F.Lantern.Active()&&SummitRules::Junction(*F.P);
}

void FEstuaryTravel::Fence(AField& F,APlayerController& PC)
{
 F.Trek.Leave(F,PC);F.Trek.Neutral=F.Trek.StickReady=false;
 Neutral=Centered=false;
}

void FEstuaryTravel::Offers(const UFluxSave& P)
{
 const auto Plan=EstuaryBook::Choose(P);
 for(int I=0;I<3;++I)Offer[I]=Plan.Id[I];
 if(EstuaryBook::Ready(P))Select=P.EstuaryParcel-1;
 else if(P.EstuaryPaid!=7)for(int I=0;I<3;++I){
  if(!(P.EstuaryPaid&EstuaryBook::Bit(Select)))break;
  Select=(Select+1)%3;
 }
}

void FEstuaryTravel::Browse(AField& F,APlayerController& PC)
{
 if(!F.Trek.Choosing(F)||F.Story||!SummitRules::Junction(*F.P)||F.P->PeakAt)return;
 *this=FEstuaryTravel{};
 auto& P=*F.P;
 EstuaryBook::Repair(P);Offers(P);
 Board=true;F.Trek.Routes.Open=false;
 Fence(F,PC);FluxSound(F.GetWorld(),584);
}

void FEstuaryTravel::Leave(AField& F,APlayerController& PC)
{
 Request=false;F.Store();F.Sector();Fence(F,PC);
 FluxSound(F.GetWorld(),589);
}

bool FEstuaryTravel::Input(AField& F,APlayerController& PC,float Dt)
{
 if(!Board&&!Active())return false;
 auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 auto Held=[&](FKey Pad,FKey Key){return PC.IsInputKeyDown(Pad)||PC.IsInputKeyDown(Key);};
 auto Cycle=[&](){
  if(FMath::Abs(PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX))<.3f)Centered=true;
  const float Axis=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
  const int Stick=Centered&&FMath::Abs(Axis)>.64f?(Axis>0?1:-1):0;
  const int D=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||PC.WasInputKeyJustPressed(EKeys::D))-
   int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||PC.WasInputKeyJustPressed(EKeys::A));
  if(D||Stick){
   Select=(Select+3+(D?D:Stick))%3;Centered=false;Notice=0;
   FluxSound(F.GetWorld(),13);
  }
 };
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
 const bool Alt=Tap(EKeys::Gamepad_FaceButton_Top,EKeys::F);
 if(Active()){
  if(F.Dead&&F.Wait<2.25f&&Back){Leave(F,PC);return true;}
  if(F.Menu&&F.Chart&&!F.Clear&&!F.Dead){
   if(Alt)Leave(F,PC);
   else if(Back||Tap(EKeys::Gamepad_DPad_Right,EKeys::M)){
    F.Chart=F.Menu=false;Fence(F,PC);
   }else if(Area<0){
    if(Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q)){Select=(Select+2)%3;Route(F);FluxSound(F.GetWorld(),13);}
    if(Tap(EKeys::Gamepad_RightShoulder,EKeys::E)){Select=(Select+1)%3;Route(F);FluxSound(F.GetWorld(),13);}
   }
   return true;
  }
  return false;
 }
 if(!F.Trek.Choosing(F)||F.Story||F.P->PeakAt||!SummitRules::Junction(*F.P)){
  Board=false;return false;
 }
 auto& P=*F.P;
 Notice-=Dt;
 if(!Neutral){
  Neutral=!Held(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)&&!PC.IsInputKeyDown(EKeys::Enter)&&
   !Held(EKeys::Gamepad_FaceButton_Left,EKeys::R)&&!Held(EKeys::Gamepad_FaceButton_Top,EKeys::F)&&
   !Held(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
  return true;
 }
 if(Back){
  Board=false;F.Trek.Routes.Open=true;
  F.Trek.Routes.Focus.Neutral=F.Trek.Routes.Focus.Centered=false;
  Fence(F,PC);FluxSound(F.GetWorld(),13);return true;
 }
 Cycle();
 const bool Go=Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)||PC.WasInputKeyJustPressed(EKeys::Enter);
 if(!Go&&!Alt)return true;
 Neutral=false;
 if(!Legal(F)){Note(TEXT("Read only. Resolve the save issue before travelling."));return true;}
 if(Alt){
  if(!EstuaryBook::Fresh(P)){Note(TEXT("Collect all three chests to open a new circuit."));return true;}
  F.Store();Offers(P);FluxSound(F.GetWorld(),588);
  Note(TEXT("Fresh gifts posted. The photo album and all victories carry over."));
  return true;
 }
 Offers(P);Board=false;Request=true;
 F.Sector();Fence(F,PC);FluxSound(F.GetWorld(),584);return true;
}

void FEstuaryTravel::Bind(AField& F)
{
 const bool Depart=Request;
 const int Pin=Select;
 *this=FEstuaryTravel{};
 if(!Depart||!F.Ready||!F.Trek.Pending||!Legal(F))return;
 auto& P=*F.P;
 EstuaryBook::Repair(P);
 Request=Visiting=true;
 Select=Pin;Offers(P);
 F.Trek.Pending=false;F.Trek.Room=0;F.HasBoss=F.BossPending=false;F.NextBoss=P.Wave;F.BossType=33;
 F.Dice.Initialize(int32(uint32(P.CampaignSeed)^uint32(P.EstuaryCycle)*778253u^904331u));
 Ticket=EstuaryBook::Parcel(P);
 if(Ticket.Area>=0){
  Area=Select=Ticket.Area;Boosted=P.EstuaryPlus!=0;Chest=true;Done=3;
 }
}

void FEstuaryTravel::Start(AField& F)
{
 F.Left=0;F.BossPending=false;F.Spawn=99999;
 const auto* Site=BasinPlan::Read(F.GetWorld());
 if(!Legal(F)||!Site){Empty(F);return;}
 const FVector Aim=(Chest?Site->Ward[Select].Chest:Site->Ward[Select].Start)-Site->Arrival;
 const FRotator View(0,Aim.Rotation().Yaw,0);
 F.SetActorLocationAndRotation(Site->Arrival+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),View,
    false,nullptr,ETeleportType::TeleportPhysics);
 if(F.Controller)F.Controller->SetControlRotation(View);
 F.GetCharacterMovement()->StopMovementImmediately();SignalWorld(F);Route(F);
 if(Chest)Note(TEXT("Saved chest ready. Follow the gold marker."),4);
}

void FEstuaryTravel::Empty(AField& F)
{
 Request=false;Returning=true;F.Clear=true;F.Wait=2.4f;F.Magic.EndPack();
 Note(TEXT("Returning to the junction"),3);
}

bool FEstuaryTravel::Pay(UFluxSave& P,const EstuaryBook::FTicket& Attempt,EstuaryBook::FAward& Out)
{
 if(P.ReadOnly()||P.PeakAt||!SummitRules::Junction(P)||!EstuaryBook::Pay(P,Attempt,Out))return false;
 const int Id=Out.Gun;
 if(!Out.Owned)P.Owned.Add(Id);
 auto& R=P.Rolls[Id];
 const int A=R.FirstValue,B=R.SecondValue;
 R.Quality=Out.Grade;
 if(!A&&!B){
  const unsigned Key=Driftbound::Mix(unsigned(P.CampaignSeed)^unsigned(Id)*3395437u);
  R.Primary=int(Key%8u);R.Secondary=(R.Primary+1+int((Key>>8)%7u))%8;
 }
 R.ItemLevel=FMath::Max(P.Level,FMath::Min(EstuaryBook::Ceiling-int(Out.Owned),R.ItemLevel)+int(Out.Owned));
 const int Minimum=3+2*R.Quality,Limit=Sounding::Cap(R.Quality,P.Level);
 auto Lift=[&](int V){return FMath::Max(V,FMath::Min(Limit,FMath::Max(Minimum,V+1+int(Out.Special&&Out.Hard))));};
 R.FirstValue=Lift(A);R.SecondValue=Lift(B);
 Out.WeaponXP=FMath::Min(MAX_int32-P.GunXP[Id],Out.WeaponXP);
 Out.Alloy=FMath::Min(MAX_int32-P.Alloy,Out.Alloy);
 P.GunXP[Id]+=Out.WeaponXP;P.GrantAlloy(Out.Alloy);
 P.Findings.Push({Id,P.Wave,VaultTrail::ESource::Estuary,!Out.Owned,false,Out.Old,R.Quality,A,B,
   R.FirstValue,R.SecondValue,R.Primary,R.EffectiveSecondary(),Out.WeaponXP,Out.Alloy,0});
 return true;
}
