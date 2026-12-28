#include "PassageTravel.h"
#include "Field.h"
#include "AudioFX.h"
#include "PassagePlan.h"
#include "SoundingRules.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"

const TCHAR* FPassageTravel::Name(int32 Region)
{
 return Region==0?TEXT("Bellweather Rise"):Region==1?TEXT("Ochre Falls"):Region==2?TEXT("Neon Night Market"):TEXT("Passages");
}

const TCHAR* FPassageTravel::Guardian(int32 Region)
{
 return Region==0?TEXT("Ridgehook"):Region==1?TEXT("The Gnomon"):Region==2?TEXT("Raincut"):TEXT("Custodian");
}

FString FPassageTravel::Timer(int32 Millis)
{
 if(Millis<1||Millis>=PassageBook::Limit)return TEXT("--:--");
 return FString::Printf(TEXT("%d:%02d.%d"),Millis/60000,(Millis/1000)%60,(Millis/100)%10);
}

bool FPassageTravel::Signed(const AField& F)const
{
 return F.P&&F.Trek.Mode(F)&&!F.Story&&!F.P->ReadOnly()&&!F.P->PeakAt&&SummitRules::Junction(*F.P)&&
  !F.Dungeon.Active()&&!F.Summit.Active()&&!F.Lantern.Active()&&!F.Estuary.Active()&&!F.Opera.Active()&&
  Ticket.Current(*F.P);
}

void FPassageTravel::Fence(AField& F,APlayerController& PC)
{
 F.Trek.Leave(F,PC);F.Trek.Neutral=F.Trek.StickReady=false;
 Neutral=Center=false;
}

void FPassageTravel::Selection(const UFluxSave& P)
{
 const auto Saved=PassageBook::Read(P);
 if(Saved.Room){
  Cut=Saved.Venue;Area=PassageBook::Kind(Cut);Focus=Saved.Target;Gun=Saved.Gun;
  if(Focus!=-1&&!PassageBook::Known(PassageBook::Bag(P),Focus))return;
 }else Cut=PassageBook::Next(P,Area);
 Focus=PassageBook::Default(PassageBook::Bag(P),PassageBook::Pin(P),Area,P.CampaignSeed);
}

void FPassageTravel::Browse(AField& F,APlayerController& PC)
{
 if(!F.Trek.Choosing(F)||F.Story||!F.P||!SummitRules::Junction(*F.P)||F.P->PeakAt)return;
 *this=FPassageTravel{};
 auto& P=*F.P;
 PassageBook::Repair(P);
 Gun=P.Equipped;
 for(int I=0;I<3;++I)if(!(P.PassageChain&PassageBook::Flag(I))){Area=I;break;}
 Selection(P);Board=true;F.Trek.Routes.Open=false;
 Fence(F,PC);FluxSound(F.GetWorld(),614);
}

void FPassageTravel::Leave(AField& F,APlayerController& PC)
{
 F.Chart=F.Menu=Choosing=Travel=false;
 F.Store();F.Sector();Fence(F,PC);
 FluxSound(F.GetWorld(),13);
}

bool FPassageTravel::Input(AField& F,APlayerController& PC,float Dt)
{
 if(!Board&&!Active())return false;
 auto Tap=[&](FKey Pad,FKey Key){return (!F.Rejoin.BlockPad&&PC.WasInputKeyJustPressed(Pad))||PC.WasInputKeyJustPressed(Key);};
 auto Held=[&](FKey Pad,FKey Key){return PC.IsInputKeyDown(Pad)||PC.IsInputKeyDown(Key);};
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
 const bool Alt=Tap(EKeys::Gamepad_FaceButton_Top,EKeys::F);
 const bool Go=Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)||PC.WasInputKeyJustPressed(EKeys::Enter);
 if(Active()&&!Choosing){
  if(F.Dead&&F.Wait<2.25f&&Back){Leave(F,PC);return true;}
  if(F.Menu&&F.Chart&&!F.Clear&&!F.Dead){
   if(Back||Tap(EKeys::Gamepad_DPad_Right,EKeys::M)){
    F.Chart=F.Menu=false;Fence(F,PC);
   }else if(Alt)Leave(F,PC);
   else if(Ticket.Room==1&&!Found&&Done<3&&Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q)){
    Pin=!Pin;AimPoint(F);FluxSound(F.GetWorld(),13);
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
 const float AX=F.Rejoin.BlockPad?0.f:PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 const float AY=F.Rejoin.BlockPad?0.f:PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
 const float X=FMath::Abs(AX),Y=FMath::Abs(AY);
 const bool Quiet=X<.32f&&Y<.32f;
 if(Quiet)Center=true;
 if(!Neutral){
  Neutral=!Held(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)&&!PC.IsInputKeyDown(EKeys::Enter)&&
   !Held(EKeys::Gamepad_FaceButton_Left,EKeys::R)&&!Held(EKeys::Gamepad_FaceButton_Top,EKeys::F)&&
   !Held(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)&&
   !Held(EKeys::Gamepad_LeftTrigger,EKeys::L)&&PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)<.23f&&
   !Held(EKeys::Gamepad_LeftShoulder,EKeys::Q)&&!Held(EKeys::Gamepad_RightShoulder,EKeys::E)&&
   !PC.IsInputKeyDown(EKeys::RightMouseButton);
  if(!Back)return true;
 }
 if(Back){
  if(Confirm){Confirm=false;Neutral=false;Notice=0;return true;}
  if(Choosing){
   Choosing=F.Menu=F.Chart=false;CastGate=true;Fence(F,PC);FluxSound(F.GetWorld(),13);return true;
  }
  Board=false;F.Trek.Routes.Open=true;
  F.Trek.Routes.Hub.Open(F.Trek.Routes,F,PC);
  Fence(F,PC);return true;
 }
 const int KeyX=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||PC.WasInputKeyJustPressed(EKeys::D))-
   int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||PC.WasInputKeyJustPressed(EKeys::A));
 const int KeyY=int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||PC.WasInputKeyJustPressed(EKeys::S))-
   int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||PC.WasInputKeyJustPressed(EKeys::W));
 const int DX=KeyX?KeyX:Center&&X>.64f&&X>=Y?(AX>0?1:-1):0;
 const int DY=KeyY?KeyY:Center&&Y>.64f&&Y>X?(AY<0?1:-1):0;
 const int GunStep=int(Tap(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q));
 if(DX||DY||GunStep||Alt){
  Center=false;
  if(Choosing||Confirm)return true;
  if(PassageBook::Held(P)){Note(TEXT("Resume your saved route to finish this order."));return true;}
  Notice=0;
  if(DX){Area=(Area+3+DX)%3;Selection(P);}
  else if(DY)Focus=PassageBook::Seek(PassageBook::Bag(P),Focus,DY);
  else if(Alt){Gun=P.Equipped;Selection(P);}
  else if(P.Owned.Num()){
   int G=P.Owned.Find(Gun);
   G=(G+P.Owned.Num()+GunStep)%P.Owned.Num();
   Gun=P.Owned[G];
  }
  FluxSound(F.GetWorld(),13);return true;
 }
 if(!Go)return true;
 Neutral=false;
 if(Choosing){
  if(!Confirm){Confirm=true;FluxSound(F.GetWorld(),13);return true;}
  const auto TraceSlip=Confluence::Observe(*F.P,Confluence::Wardrobe);
  if(!Signed(F)||!Pay(P,Ticket,Paid)){
   Confirm=false;Note(TEXT("Cannot collect. Check the saved route."));return true;
  }
  // The receipt now counts toward the atelier. Display what it actually granted.
  Paid.Part=F.Inlay.Settle(F,Paid.Part);
  F.Trek.BonusCard.Deposit(F,TraceSlip);
  Confirm=Choosing=F.Chart=F.Menu=Travel=false;Collected=true;
  F.Store();F.Magic.EndPack();F.Clear=true;F.Wait=5.9f;
  FluxSound(F.GetWorld(),615);Fence(F,PC);return true;
 }
 if(!PassageBook::Eligible(P)){Note(TEXT("Reach Expedition sector 5 to enter."));return true;}
 if(P.ReadOnly()){Note(TEXT("Read only. Check the save before travelling."));return true;}
 if(!PassageBook::Held(P)&&!PassageBook::Sign(P,Area,Focus,Gun)){
  Selection(P);Note(TEXT("Check the current loadout before entering."));return true;
 }
 F.Store();
 if(F.SaveFail){Selection(P);Note(TEXT("Checkpoint write failed. Retry to continue."));return true;}
 Travel=true;Board=false;F.Sector();Fence(F,PC);return true;
}

void FPassageTravel::Bind(AField& F)
{
 const bool Requested=Travel;
 *this=FPassageTravel{};
 if(!Requested||!F.Ready||!F.Trek.Pending||!F.P)return;
 auto& P=*F.P;
 PassageBook::Repair(P);Ticket=PassageBook::Read(P);
 if(!Signed(F)){Ticket={};return;}
 Selection(P);Travel=true;F.Trek.Pending=false;F.Trek.Room=0;
 Found=Ticket.Hero!=0;Done=Ticket.Room>=2?3:0;Mask=Done?7:0;
 F.HasBoss=Ticket.Room==2;F.BossPending=false;F.BossType=33+Area;F.NextBoss=P.Wave;
 F.Dice.Initialize(int32(uint32(P.CampaignSeed)^uint32(Ticket.Serial)*3101261u^uint32(Ticket.Venue)*86771u));
}

void FPassageTravel::Start(AField& F)
{
 F.Left=0;F.BossPending=false;F.Spawn=99999;
 const auto* Site=PassagePlan::Read(F.GetWorld());
 if(!Signed(F)||!Site||Site->Id!=Ticket.Venue){Abort(F);return;}
 const int I=Ticket.Room>1?1:0;
 const FRotator View(0,Site->Yaw[I],0);
 const FVector At=I?Site->Landing:Site->Arrive;
 F.SetActorLocationAndRotation(At+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),View,
   false,nullptr,ETeleportType::TeleportPhysics);
 if(F.Controller)F.Controller->SetControlRotation(View);
 F.GetCharacterMovement()->StopMovementImmediately();
 Set(F);Begin(F);AimPoint(F);
}

void FPassageTravel::Abort(AField& F)
{
 Travel=false;Leaving=true;F.Clear=true;F.Wait=2.4f;
 F.Magic.EndPack();Note(TEXT("Your Passage is on hold. Returning to the junction."),3);
}

void FPassageTravel::Fail(AField& F)
{
 if(Signed(F))PassageBook::Fall(*F.P,Ticket);
}

bool FPassageTravel::Pay(UFluxSave& P,const PassageBook::FTicket& Tix,PassageBook::FPrize& Out)
{
 if(P.ReadOnly()||P.PeakAt||!SummitRules::Junction(P))return false;
 const auto Preview=PassageBook::Quote(P,Tix);
 if(Preview.Gun<0)return false;
 auto& R=P.Rolls[Preview.Gun];
 const int Before=R.Quality,A=R.FirstValue,B=R.SecondValue;
 if(A<0||B<0||A>500||B>500||R.ItemLevel<0||R.ItemLevel>PassageBook::Ceiling)return false;
 if(!PassageBook::Settle(P,Tix,Out))return false;
 const int Id=Out.Gun;
 R.Quality=Out.Grade;
 if(!A&&!B){
  const unsigned Key=Driftbound::Mix(unsigned(P.CampaignSeed)^unsigned(Id)*84791u^unsigned(Tix.Serial));
  R.Primary=int(Key%8u);R.Secondary=(R.Primary+1+int((Key>>8)%7u))%8;
 }
 R.ItemLevel=FMath::Max(P.Level,FMath::Min(PassageBook::Ceiling,R.ItemLevel+1));
 const int Minimum=2+2*R.Quality,MaxStat=Sounding::Cap(R.Quality,P.Level);
 auto Lift=[&](int V){return FMath::Max(V,FMath::Min(MaxStat,FMath::Max(Minimum,V+1+int(Out.Tour&&Tix.Hero))));};
 R.FirstValue=Lift(A);R.SecondValue=Lift(B);
 P.GunXP[Id]+=Out.XP;P.GrantAlloy(Out.Alloy);
 P.Findings.Push({Id,P.Wave,VaultTrail::ESource::Passage,false,false,Before,R.Quality,A,B,
  R.FirstValue,R.SecondValue,R.Primary,R.EffectiveSecondary(),Out.XP,Out.Alloy,0});
 return true;
}

FString FPassageTravel::Part(int32 Id)
{
 if(!PassageBook::Unique(Id))return TEXT("Full set bonus");
 return FInlay::Item(Id);
}
