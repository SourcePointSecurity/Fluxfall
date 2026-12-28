#include "OperaTravel.h"
#include "Field.h"
#include "AudioFX.h"
#include "TheatrePlan.h"
#include "SoundingRules.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"

bool FOperaTravel::Unlocked(const UFluxSave& P)
{
 return Playbill::Allowed(P);
}

int32 FOperaTravel::Checkpoint(const UFluxSave& P)
{
 return Playbill::Held(P)?Playbill::Still(P):-1;
}

FString FOperaTravel::Reward(const UFluxSave& P)
{
 return Checkpoint(P)==4?TEXT("Choose your saved weapon"):Playbill::Permit(P)?
  TEXT("Weapon + up to 2 insights"):TEXT("Weapon + family insight");
}

bool FOperaTravel::Signed(const AField& F)const
{
 return F.P&&F.Trek.Mode(F)&&!F.Story&&!F.P->ReadOnly()&&!F.P->PeakAt&&SummitRules::Junction(*F.P)&&
  !F.Dungeon.Active()&&!F.Summit.Active()&&!F.Lantern.Active()&&!F.Estuary.Active()&&!F.Passage.Active()&&Pass.Matches(*F.P);
}

void FOperaTravel::Fence(AField& F,APlayerController& PC)
{
 F.Trek.Leave(F,PC);
 F.Trek.Neutral=F.Trek.StickReady=false;
 Neutral=Center=false;
}

void FOperaTravel::Selection(const UFluxSave& P)
{
 if(Playbill::Held(P)){Show=P.OperaShow;Risk=P.OperaHard;}
 Offer=Playbill::Choices(P,Show);
}

void FOperaTravel::Browse(AField& F,APlayerController& PC)
{
 if(!F.Trek.Choosing(F)||F.Story||!SummitRules::Junction(*F.P)||F.P->PeakAt)return;
 *this=FOperaTravel{};
 auto& P=*F.P;
 Playbill::Repair(P);
 Show=Playbill::Sat(P.OperaSeason)%3;Selection(P);
 Board=true;F.Trek.Routes.Open=false;
 Fence(F,PC);FluxSound(F.GetWorld(),614);
}

void FOperaTravel::Leave(AField& F,APlayerController& PC)
{
 F.Chart=F.Menu=Choosing=Travel=false;
 F.Store();F.Sector();Fence(F,PC);
 FluxSound(F.GetWorld(),13);
}

bool FOperaTravel::Input(AField& F,APlayerController& PC,float Dt)
{
 if(!Board&&!Active())return false;
 auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 auto Held=[&](FKey Pad,FKey Key){return PC.IsInputKeyDown(Pad)||PC.IsInputKeyDown(Key);};
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
 const bool Alt=Tap(EKeys::Gamepad_FaceButton_Top,EKeys::F);
 const bool Go=Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)||PC.WasInputKeyJustPressed(EKeys::Enter);
 if(Active()&&!Choosing){
  if(F.Dead&&F.Wait<2.25f&&Back){Leave(F,PC);return true;}
  if(F.Menu&&F.Chart&&!F.Clear&&!F.Dead){
   if(Alt)Leave(F,PC);
   else if(Back||Tap(EKeys::Gamepad_DPad_Right,EKeys::M)){
    F.Chart=F.Menu=false;Fence(F,PC);
   }else{
    const int Dir=int(Tap(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q));
    if(Dir){
     // -1 is the live mission objective. Only search opened rooms.
     const int Limit=FMath::Min(Pass.Stage,3)+2;
     for(int K=0;K<Limit;++K){
      Pin=(Pin+1+Dir+Limit)%Limit-1;
      if(Pin<0||!(F.P->OperaFound&Playbill::Flag(Pin)))break;
     }
     AimPoint(F);FluxSound(F.GetWorld(),13);
    }
   }
   return true;
  }
  return false;
 }
 if(Board&&(!F.Trek.Choosing(F)||F.Story||F.P->PeakAt||!SummitRules::Junction(*F.P))){
  Board=false;return false;
 }
 auto& P=*F.P;
 Notice=FMath::Max(0.f,Notice-Dt);
 const float Axis=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 if(FMath::Abs(Axis)<.3f)Center=true;
 // Require a complete release when coming from the atlas or holding aim
 // at the chest. A second press confirms an irreversible reward choice.
 if(!Neutral){
  Neutral=!Held(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)&&!PC.IsInputKeyDown(EKeys::Enter)&&
   !Held(EKeys::Gamepad_FaceButton_Left,EKeys::R)&&!Held(EKeys::Gamepad_FaceButton_Top,EKeys::F)&&
   !Held(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)&&
   !Held(EKeys::Gamepad_LeftTrigger, EKeys::L)&&PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)<.23f&&
   !PC.IsInputKeyDown(EKeys::RightMouseButton);
  if(!Back)return true;
 }
 if(Back){
  if(Confirm){Confirm=false;Neutral=false;Notice=0;return true;}
  if(Choosing){
   Choosing=F.Menu=F.Chart=false;CastGate=true;
   Fence(F,PC);FluxSound(F.GetWorld(),13);return true;
  }
  Board=false;F.Trek.Routes.Open=true;
  F.Trek.Routes.Focus.Neutral=F.Trek.Routes.Focus.Centered=false;
  Fence(F,PC);FluxSound(F.GetWorld(),13);return true;
 }
 const int Nudge=Center&&FMath::Abs(Axis)>.64f?(Axis>0?1:-1):0;
 const int Key=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||PC.WasInputKeyJustPressed(EKeys::D))-
    int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||PC.WasInputKeyJustPressed(EKeys::A));
 const int Dir=Key?Key:Nudge;
 if(Dir&&!Confirm){
  Center=false;Notice=0;FluxSound(F.GetWorld(),13);
  if(Choosing)Pick=(Pick+3+Dir)%3;
  else if(Playbill::Held(P))Note(TEXT("Finish your saved run before switching routes."));
  else{Show=(Show+3+Dir)%3;Selection(P);}
  return true;
 }
 if(Choosing){
  if(!Go)return true;
  Neutral=false;
  if(!Confirm){
   Confirm=true;FluxSound(F.GetWorld(),13);return true;
  }
  const auto TraceSlip=Confluence::Observe(*F.P,Confluence::Opera);
  if(!Signed(F)||!Pay(P,Pass,Pick,Paid)){
   Confirm=false;Note(TEXT("Unable to save. Back out and check the checkpoint."));return true;
  }
  F.Trek.BonusCard.Deposit(F,TraceSlip);
  Confirm=Choosing=F.Chart=F.Menu=Travel=false;Collected=true;
  F.Store();F.Magic.EndPack();F.Clear=true;F.Wait=5.7f;
  FluxSound(F.GetWorld(),615);Fence(F,PC);
  return true;
 }
 if(Tap(EKeys::Gamepad_FaceButton_Left,EKeys::R)){
  if(Playbill::Held(P))Note(TEXT("Complete this run before changing the difficulty."));
  else if(!Playbill::Permit(P))Note(TEXT("Clear any route on Story to unlock Veteran."));
  else{Risk=1-Risk;Notice=0;FluxSound(F.GetWorld(),13);}
  return true;
 }
 if(!Go)return true;
 Neutral=false;
 if(!Unlocked(P)){Note(TEXT("Reach Expedition sector 5 to enter."));return true;}
 if(P.ReadOnly()){Note(TEXT("Read only. Resolve the save issue before travelling."));return true;}
 auto Receipt=Playbill::Read(P);
 if(!Receipt.Matches(P)&&!Playbill::Sign(P,Show,Risk,Receipt)){
  Note(TEXT("No eligible reward. Check your loadout."));return true;
 }
 F.Store();
 if(F.SaveFail){Selection(P);Note(TEXT("Checkpoint write failed. Retry to continue."));return true;}
 Travel=true;Board=false;
 F.Sector();Fence(F,PC);return true;
}

void FOperaTravel::Bind(AField& F)
{
 const bool Requested=Travel;
 *this=FOperaTravel{};
 if(!Requested||!F.Ready||!F.Trek.Pending||!F.P)return;
 auto& P=*F.P;
 Playbill::Repair(P);Pass=Playbill::Read(P);
 if(!Signed(F)){Pass={};return;}
 Selection(P);
 Travel=true;F.Trek.Pending=false;F.Trek.Room=0;
 House=FMath::Min(Pass.Stage,Playbill::Finale);
 F.HasBoss=Pass.Stage==Playbill::Finale;F.BossPending=false;F.BossType=35;F.NextBoss=P.Wave;
 F.Dice.Initialize(int32(uint32(P.CampaignSeed)^uint32(Pass.Serial)*268699u^uint32(Pass.Show)*91721u));
}

void FOperaTravel::Start(AField& F)
{
 F.Left=0;F.BossPending=false;F.Spawn=99999;
 const auto* Site=TheatrePlan::Read(F.GetWorld());
 if(!Signed(F)||!Site||Site->Variant!=Pass.Show){Abort(F);return;}
 const FRotator View(0,Site->Yaw[House],0);
 F.SetActorLocationAndRotation(Site->Landing[House]+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),View,
   false,nullptr,ETeleportType::TeleportPhysics);
 if(F.Controller)F.Controller->SetControlRotation(View);
 F.GetCharacterMovement()->StopMovementImmediately();
 Set(F);BeginAct(F);AimPoint(F);
}

void FOperaTravel::Abort(AField& F)
{
 Travel=false;Leaving=true;F.Clear=true;F.Wait=2.4f;
 F.Magic.EndPack();Note(TEXT("Your run is on hold. Returning to the junction."),3);
}

bool FOperaTravel::Pay(UFluxSave& P,const Playbill::FPass& Ticket,int Picked,Playbill::FPrize& Out)
{
 if(P.ReadOnly()||P.PeakAt||!SummitRules::Junction(P))return false;
 const auto Preview=Playbill::Preview(P,Ticket,Picked);
 if(Preview.Id<0||P.GunXP[Preview.Id]<0||P.Alloy<0)return false;
 auto& R=P.Rolls[Preview.Id];
 const int Before=R.Quality,A=R.FirstValue,B=R.SecondValue;
 if(Before<0||Before>11||A<0||B<0||A>500||B>500||R.ItemLevel<0||R.ItemLevel>Playbill::Cap)return false;
 if(!Playbill::Settle(P,Ticket,Picked,Out))return false;
 const int Id=Out.Id;
 if(!Out.Owned)P.Owned.Add(Id);
 R.Quality=Out.Grade;
 if(!A&&!B){
  const unsigned Key=Driftbound::Mix(unsigned(P.CampaignSeed)^unsigned(Id)*153349u^unsigned(Ticket.Serial));
  R.Primary=int(Key%8u);R.Secondary=(R.Primary+1+int((Key>>8)%7u))%8;
 }
 R.ItemLevel=FMath::Max(P.Level,FMath::Min(Playbill::Cap,R.ItemLevel+int(Out.Owned)));
 const int Minimum=3+2*R.Quality,Limit=Sounding::Cap(R.Quality,P.Level);
 auto Lift=[&](int V){return FMath::Max(V,FMath::Min(Limit,FMath::Max(Minimum,V+1+int(Out.Rank>=2&&Ticket.Hard))));};
 R.FirstValue=Lift(A);R.SecondValue=Lift(B);
 Out.XP=FMath::Min(MAX_int32-P.GunXP[Id],Out.XP);
 Out.Alloy=FMath::Min(MAX_int32-P.Alloy,Out.Alloy);
 P.GunXP[Id]+=Out.XP;P.GrantAlloy(Out.Alloy);
 P.Findings.Push({Id,P.Wave,VaultTrail::ESource::Theatre,!Out.Owned,false,Before,R.Quality,A,B,
  R.FirstValue,R.SecondValue,R.Primary,R.EffectiveSecondary(),Out.XP,Out.Alloy,0});
 return true;
}
