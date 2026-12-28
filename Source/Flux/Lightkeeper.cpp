#include "Lightkeeper.h"
#include "Field.h"
#include "AudioFX.h"
#include "SignalPlan.h"
#include "SoundingRules.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

bool FLightkeeper::Signed(const AField& F)const
{
 return Active()&&F.Trek.Mode(F)&&!F.Story&&!F.P->ReadOnly()&&!F.Dungeon.Active()&&
  !F.Summit.Active()&&!F.P->PeakAt&&Ticket.Match(*F.P)&&SummitRules::Junction(*F.P);
}

void FLightkeeper::Fence(AField& F,APlayerController& PC)
{
 F.Trek.Leave(F,PC);F.Trek.Neutral=F.Trek.StickReady=false;
 Neutral=Centered=false;
}

void FLightkeeper::Browse(AField& F,APlayerController& PC)
{
 if(!F.Trek.Choosing(F)||F.Story||!SummitRules::Junction(*F.P)||F.P->PeakAt)return;
 auto& P=*F.P;
 BeaconBook::Repair(P);
 const bool Resume=BeaconBook::ValidTrip(P);
 Selection=Resume?P.BeaconPick-1:0;
 if(!Resume)for(int I=0;I<3;++I)if(!BeaconBook::Has(P,I)){Selection=I;break;}
 Grade=Resume?P.BeaconRisk:0;
 Reading=true;Confirm=0;Notice=0;
 F.Trek.Routes.Open=false;
 Fence(F,PC);FluxSound(F.GetWorld(),548);
}

void FLightkeeper::Leave(AField& F,APlayerController& PC)
{
 Travel=false;F.Store();F.Sector();Fence(F,PC);
}

bool FLightkeeper::Input(AField& F,APlayerController& PC,float Dt)
{
 if(!Reading&&!Active())return false;
 auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 auto Held=[&](FKey Pad,FKey Key){return PC.IsInputKeyDown(Pad)||PC.IsInputKeyDown(Key);};
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
 const bool Alt=Tap(EKeys::Gamepad_FaceButton_Top,EKeys::F);
 if(Active()){
  // Leave from the floor map or cancel a retry. Never swallow combat inputs.
  if((F.Dead&&Back&&F.Wait<2.25f)||(F.Menu&&F.Chart&&!F.Clear&&!F.Dead&&Alt)){
   Leave(F,PC);return true;
  }
  if(F.Menu&&F.Chart){
   if(Back||Tap(EKeys::Gamepad_DPad_Right,EKeys::M)){
    F.Chart=F.Menu=false;Fence(F,PC);
   }
   return true;
  }
  return false;
 }
 if(!F.Trek.Choosing(F)||F.Story||F.P->PeakAt||!SummitRules::Junction(*F.P)){
  Reading=false;Confirm=0;return false;
 }
 auto& P=*F.P;
 Notice-=Dt;
 if(!Neutral){
  Neutral=!Held(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)&&!PC.IsInputKeyDown(EKeys::Enter)&&
   !Held(EKeys::Gamepad_FaceButton_Left,EKeys::R)&&!Held(EKeys::Gamepad_FaceButton_Top,EKeys::F)&&
   !Held(EKeys::Gamepad_LeftShoulder,EKeys::Q)&&!Held(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
  return true;
 }
 if(Back){
  if(Confirm){Confirm=0;Neutral=false;}
  else{
   Reading=false;F.Trek.Routes.Open=true;
   F.Trek.Routes.Focus.Neutral=F.Trek.Routes.Focus.Centered=false;
   Fence(F,PC);
  }
  FluxSound(F.GetWorld(),13);return true;
 }
 const float Axis=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 if(FMath::Abs(Axis)<.32f)Centered=true;
 const int Stick=Centered&&FMath::Abs(Axis)>.60f?(Axis>0?1:-1):0;
 const int D=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||PC.WasInputKeyJustPressed(EKeys::D))-
  int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||PC.WasInputKeyJustPressed(EKeys::A));
 if(D||Stick){
  Selection=(Selection+3+(D?D:Stick))%3;Confirm=0;Notice=0;Centered=false;
  FluxSound(F.GetWorld(),551+Selection);return true;
 }
 const bool Locked=!BeaconBook::Available(P.JourneyId,P.Wave)||P.ReadOnly();
 const bool Resume=BeaconBook::ValidTrip(P);
 if(Alt){
  Confirm=0;Neutral=false;
  if(Resume&&P.BeaconRisk==0)MessageFor(TEXT("Finish this voyage before attempting the Veteran version."));
  else if(!P.BeaconIssued)MessageFor(TEXT("Complete any voyage to unlock Veteran."));
  else{Grade^=1;Notice=0;FluxSound(F.GetWorld(),549);}
  return true;
 }
 if(Tap(EKeys::Gamepad_FaceButton_Left,EKeys::R)){
  Confirm=0;Neutral=false;
  if(P.ReadOnly())MessageFor(TEXT("Read only. Frame changes are disabled."));
  else if(!BeaconBook::Has(P,Selection))MessageFor(TEXT("Earn this frame to change its appearance and perk."));
  else{
   P.BeaconActive^=BeaconBook::Flag(Selection);
   if(P.Equipped==BeaconBook::Id(Selection))F.RefreshSkin();
   F.Store();FluxSound(F.GetWorld(),549);Notice=0;
  }
  return true;
 }
 if(!Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)&&!PC.WasInputKeyJustPressed(EKeys::Enter))return true;
 Neutral=false;
 if(Locked){MessageFor(P.ReadOnly()?TEXT("Read only. Resolve the save issue before departing."):TEXT("Reach the Sector 5 junction in an Expedition profile."));return true;}
 if(Resume&&Selection!=P.BeaconPick-1){
  Selection=P.BeaconPick-1;Confirm=0;MessageFor(TEXT("Resume your saved frame first. The two other frames will wait."));return true;
 }
 if(!Confirm){Confirm=1;Notice=0;FluxSound(F.GetWorld(),548);return true;}
 BeaconBook::FTicket Stub;
 if(!BeaconBook::Reserve(P,Selection,Grade,Stub)){Confirm=0;MessageFor(TEXT("Voyage unavailable."));return true;}
 Reading=false;Travel=true;F.Store();
 F.Sector();Fence(F,PC);FluxSound(F.GetWorld(),550);
 return true;
}

void FLightkeeper::Bind(AField& F)
{
 const bool Requested=Travel;
 *this=FLightkeeper{};
 if(!F.Trek.Mode(F)||F.Story)return;
 auto& P=*F.P;
 BeaconBook::Repair(P);
 if(!Requested||!F.Ready||!F.Trek.Pending||F.Dungeon.Active()||F.Summit.Active()||
    P.ReadOnly()||P.PeakAt||!BeaconBook::ValidTrip(P)||!SummitRules::Junction(P))return;
 Ticket={P.BeaconPick-1,P.BeaconRisk,P.BeaconEpoch,P.CampaignSeed,P.BeaconStep};
 Travel=true;
 F.Trek.Pending=false;F.Trek.Room=0;F.HasBoss=Ticket.Stage==3;
 F.NextBoss=P.Wave;F.BossPending=false;F.BossType=33;
 F.Dice.Initialize(int32(uint32(Ticket.Seed)^uint32(Ticket.Epoch)*83411u^uint32(Ticket.Frame+1)*62591u^uint32(Ticket.Stage)*60703u));
}

void FLightkeeper::Start(AField& F)
{
 F.Left=0;F.BossPending=false;F.Spawn=99999;
 const auto* Site=SignalPlan::Read(F.GetWorld());
 if(!Signed(F)||!Site){Error(F);return;}
 const int Deck=FMath::Min(Ticket.Stage,2);
 const auto& At=Site->Landing[Deck];
 const FVector Aim=(Ticket.Stage==3?Site->Boss:Site->Goal[Deck])-At;
 const FRotator View(0,Aim.Rotation().Yaw,0);
 F.SetActorLocationAndRotation(At+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),View,
     false,nullptr,ETeleportType::TeleportPhysics);
 if(F.Controller)F.Controller->SetControlRotation(View);
 F.GetCharacterMovement()->StopMovementImmediately();
 Set(F,true);
}

void FLightkeeper::Error(AField& F)
{
 Unbound=true;Travel=false;F.Left=0;F.Spawn=99999;F.BossPending=false;
 F.Clear=true;F.Wait=3.2f;F.Magic.EndPack();
 F.Message(TEXT("Signal lost   /   Returning to Expedition"),554);
}

bool FLightkeeper::Pay(UFluxSave& P,const BeaconBook::FTicket& Attempt,BeaconBook::FReceipt& Out)
{
 if(P.ReadOnly()||P.PeakAt||!SummitRules::Junction(P)||!BeaconBook::Settle(P,Attempt,Out))return false;
 const int Id=Out.Gun;
 if(!Out.Owned)P.Owned.Add(Id);
 auto& R=P.Rolls[Id];
 const int Old=R.Quality,A=R.FirstValue,B=R.SecondValue;
 R.Quality=FMath::Max(Old,Out.Grade);
 if(!A&&!B){
  const unsigned Key=Driftbound::Mix(unsigned(P.CampaignSeed)^unsigned(Id)*3458239u);
  R.Primary=int(Key%8u);R.Secondary=(R.Primary+1+int((Key>>8)%7u))%8;
 }
 R.ItemLevel=FMath::Max(P.Level,FMath::Min(BeaconBook::Limit-int(Out.Owned),R.ItemLevel)+int(Out.Owned));
 const int Minimum=3+2*R.Quality,Limit=Sounding::Cap(R.Quality,P.Level);
 auto Lift=[&](int V){return FMath::Max(V,FMath::Min(Limit,FMath::Max(Minimum,V+1+int(Out.Perfected))));};
 R.FirstValue=Lift(A);R.SecondValue=Lift(B);
 const int Gain=FMath::Min(MAX_int32-P.GunXP[Id],220+60*Out.Windows+100*Attempt.Risk);
 const int Metal=FMath::Min(MAX_int32-P.Alloy,40+15*Out.Windows+20*Attempt.Risk);
 Out.WeaponXP=Gain;Out.Alloy=Metal;
 P.GunXP[Id]+=Gain;P.GrantAlloy(Metal);
 if(Out.Perfected){
  P.AwardSpellXP(P.SpellSlot(0),110);P.AwardSpellXP(P.SpellSlot(1),110);
 }
 P.Findings.Push({Id,P.Wave,VaultTrail::ESource::Lighthouse,!Out.Owned,false,Old,R.Quality,A,B,
   R.FirstValue,R.SecondValue,R.Primary,R.EffectiveSecondary(),Gain,Metal,0});
 return true;
}
