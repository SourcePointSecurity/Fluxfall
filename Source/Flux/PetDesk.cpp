#include "PetDesk.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

bool FPetDesk::Enabled(const AField& F)
{
 return F.P&&F.Ready&&F.Menu&&F.Tree&&F.Node<60&&((!F.Practice&&!F.Proof.Active)||F.Proof.PowersActive())&&
  !F.Proof.Leaving&&!F.Settings&&!F.Dead&&!F.Clear&&F.Wait<=0&&!F.Technique.Board;
}

void FPetDesk::Open(AField& F,APlayerController& PC)
{
 if(!Enabled(F))return;
 *this={};Active=true;
 Reader=F.P.Get();Journey=F.P->JourneyId;SaveSlot=F.P->ProfileSlot;Seed=F.P->CampaignSeed;
 Pet=FieldPet::Valid(F.P->PetSlot)?F.P->PetSlot:FieldPet::Faro;
 F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);
 FluxSoundAtGain(F.GetWorld(),FPetTeam::Voice(Pet,0),.46f);
}

void FPetDesk::Close(AField& F,APlayerController& PC,bool Combat)
{
 if(Combat){F.Menu=F.Tree=false;F.Node=0;}
 F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);
 F.PadFeel.TriggerHeld=false;F.Firing=false;
 *this={};
 FluxSoundAtGain(F.GetWorld(),820,.6f);
}

void FPetDesk::Say(AField& F,const FString& What,int32 Cue)
{
 Message=What;Until=F.Clock+2.2f;
 FluxSoundAtGain(F.GetWorld(),Cue,.55f);
}

void FPetDesk::SetTree(AField& F,int32 Set,int32 Bond,const TCHAR* Success,int32 Cue)
{
 auto& P=*F.P;
 if(P.ReadOnly())return;
 FieldPet::Repair(P);
 P.PetTrees[Pet-1]=FieldPet::Canon(Set,Bond);
 F.Pets.Sync(F);
 F.Store();
 Say(F,F.SaveFail?TEXT("Save failed. Changes are in memory."):Success,Cue);
}

void FPetDesk::Input(AField& F,APlayerController& PC,bool Accept)
{
 if(!Enabled(F)||!FieldPet::Valid(Pet)||!FieldPet::Node(Index)||Reader.Get()!=F.P.Get()||
    F.P->ProfileSlot!=SaveSlot||F.P->JourneyId!=Journey||F.P->CampaignSeed!=Seed){Close(F,PC,false);return;}
 if(Pairs){Lesson={};PairInput(F,PC);return;}
 auto& P=*F.P;
 auto Held=[&](FKey Key){return PC.IsInputKeyDown(Key);};
 auto Tap=[&](FKey Key){return PC.WasInputKeyJustPressed(Key);};
 auto Pad=[&](FKey Key){return !F.Rejoin.BlockPad&&Tap(Key);};
 auto Hit=[&](float X,float Y,float W,float H){return F.Pointer.Hit(X,Y,W,H);};
 if(!Neutral){
  Neutral=!Held(EKeys::Gamepad_FaceButton_Bottom)&&!Held(EKeys::SpaceBar)&&!Held(EKeys::Enter)&&
   !Held(EKeys::Gamepad_FaceButton_Right)&&!Held(EKeys::Escape)&&!Held(EKeys::Gamepad_FaceButton_Left)&&
   !Held(EKeys::Gamepad_FaceButton_Top)&&!Held(EKeys::C)&&!Held(EKeys::R)&&!Held(EKeys::P)&&
   !Held(EKeys::Gamepad_Special_Right)&&!Held(EKeys::Gamepad_Special_Left)&&!Held(EKeys::BackSpace)&&
   !Held(EKeys::Gamepad_RightShoulder)&&!Held(EKeys::Gamepad_LeftShoulder)&&!Held(EKeys::LeftMouseButton)&&
   !Held(EKeys::Gamepad_LeftThumbstick)&&!Held(EKeys::Gamepad_RightThumbstick)&&!Held(EKeys::T)&&
   !Held(EKeys::PageUp)&&!Held(EKeys::PageDown)&&!Held(EKeys::Q)&&!Held(EKeys::E);
  return;
 }
 const bool Exit=Pad(EKeys::Gamepad_Special_Right)||Tap(EKeys::Tab)||Hit(885,652,174,46);
 const bool Return=Pad(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::Escape)||Tap(EKeys::P)||Tap(EKeys::RightMouseButton)||Hit(1070,652,166,46);
 if(Return||Exit){
  if(Prompt!=EPrompt::None){
   Prompt=EPrompt::None;Neutral=false;Say(F,TEXT("Your build is unchanged."));return;
  }
  Close(F,PC,Exit);return;
 }
 if(Prompt!=EPrompt::None)Lesson={};
 else if(Lesson.Pet(F,PC,Pet,Index)){Centered=false;Neutral=false;return;}
 if(Pad(EKeys::Gamepad_LeftThumbstick)||Tap(EKeys::T)||PetPairsUI::Shortcut.Hit(F.Pointer)){
  if(Prompt==EPrompt::None)PairInput(F,PC);
  return;
 }
 const int32 Old=FieldPet::Code(P,Pet),Bond=FieldPet::Level(FieldPet::XP(P,Pet));
 auto Editable=[&](){
  if(!P.ReadOnly())return true;
  Say(F,TEXT("Profile protected. Preview only."));return false;
 };
 auto Save=[&](int32 Set,const TCHAR* Success,int32 Cue){
  SetTree(F,Set,Bond,Success,Cue);
 };
 // Only explicit confirmation on an unchanged profile can remove dependent
 // ranks. A repeat, a held trigger or movement cannot approve this prompt.
 Accept|=Tap(EKeys::Enter)||Hit(46,652,193,46);
 if(Prompt!=EPrompt::None){
  if(Pad(EKeys::Gamepad_RightShoulder)||Pad(EKeys::Gamepad_LeftShoulder)||Tap(EKeys::Q)||Tap(EKeys::E)||
     Pad(EKeys::Gamepad_RightThumbstick)||Tap(EKeys::PageUp)||Tap(EKeys::PageDown)||
     (F.Pointer.Pressed&&!Hit(46,652,193,46))){Neutral=false;return;}
  if(Accept){
   Prompt=EPrompt::None;Neutral=false;
   if(Old!=AtCode||Bond!=AtBond){Say(F,TEXT("Review the current points."));return;}
   if(Editable())Save(Preview,TEXT("Pet points returned."),822);
  }
  return;
 }
 const float X=F.Rejoin.BlockPad?0.f:PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 const float Y=F.Rejoin.BlockPad?0.f:PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
 if(FMath::Abs(X)<.31f&&FMath::Abs(Y)<.31f)Centered=true;
 const bool ToX=FMath::Abs(X)>FMath::Abs(Y);
 const bool Prev=Pad(EKeys::Gamepad_LeftShoulder)||Tap(EKeys::Q)||Tap(EKeys::MouseScrollUp);
 const bool Next=Pad(EKeys::Gamepad_RightShoulder)||Tap(EKeys::E)||Tap(EKeys::MouseScrollDown);
 const bool Skip=Pad(EKeys::Gamepad_RightThumbstick)||Tap(EKeys::PageUp)||Tap(EKeys::PageDown);
 const bool Left=Pad(EKeys::Gamepad_DPad_Left)||Tap(EKeys::Left)||Tap(EKeys::A)||(Centered&&ToX&&X<-.62f);
 const bool Right=Pad(EKeys::Gamepad_DPad_Right)||Tap(EKeys::Right)||Tap(EKeys::D)||(Centered&&ToX&&X>.62f);
 const bool Up=Pad(EKeys::Gamepad_DPad_Up)||Tap(EKeys::Up)||Tap(EKeys::W)||(Centered&&!ToX&&Y>.62f);
 const bool Down=Pad(EKeys::Gamepad_DPad_Down)||Tap(EKeys::Down)||Tap(EKeys::S)||(Centered&&!ToX&&Y<-.62f);
 int32 To=FieldPet::Pick(Pet,Skip?FieldPet::Count/2:int(Next)-int(Prev));
 const bool Moved=Left||Right||Up||Down;
 int32 Slot=FieldPet::Navigate(Index,int(Right)-int(Left),int(Down)-int(Up));
 bool Pointed=false;
 for(int Id=1;Id<=FieldPet::Count;++Id){
  const auto Tab=FieldPet::RosterTab(Id);
  if(Hit(Tab.X,Tab.Y,Tab.W,Tab.H)){To=Id;Pointed=true;}
 }
 for(int I=0;I<FieldPet::Nodes;I++)if(Hit(351+187*(I/5),216+72*(I%5),177,56)){
  Slot=I;Pointed=true;
 }
 if(Moved||Next||Prev||Pointed||Skip){
  Centered=false;Until=0;
  if(To!=Pet){
   Pet=To;Index=0;
   FluxSoundAtGain(F.GetWorld(),FPetTeam::Voice(Pet,0),.44f);
  }else if(Index!=Slot){Index=Slot;FluxSoundAtGain(F.GetWorld(),820,.46f);}
  return;
 }
 const bool Call=Pad(EKeys::Gamepad_FaceButton_Top)||Tap(EKeys::C)||Hit(46,552,292,53)||Hit(449,652,199,46);
 const bool Refund=Pad(EKeys::Gamepad_FaceButton_Left)||Tap(EKeys::R)||Hit(246,652,196,46);
 const bool Reset=Pad(EKeys::Gamepad_Special_Left)||Tap(EKeys::BackSpace)||Hit(655,652,222,46);
 const int Requests=int(Call)+int(Refund)+int(Reset)+int(Accept);
 if(Requests!=1||!Editable())return;
 if(Call){
  const bool Dismiss=P.PetSlot==Pet;
  FieldPet::Repair(P);
  P.PetSlot=Dismiss?FieldPet::Alone:Pet;
  F.Pets.Sync(F);
  F.Store();
  Say(F,F.SaveFail?TEXT("Save failed. Selection remains in memory."):
   Dismiss?TEXT("Travelling solo. Skills and bond kept."):TEXT("Pet called. Automatic assists in combat."),
   Dismiss?822:FPetTeam::Voice(Pet,3));
  return;
 }
 if(Refund||Reset){
  Preview=FieldPet::Refund(Old,Bond,Index,Reset);
  const int Released=FieldPet::Spent(Old)-FieldPet::Spent(Preview);
  if(!Released){Say(F,TEXT("Nothing to refund."));return;}
  if(Reset||Released>1){
   AtCode=Old;AtBond=Bond;Neutral=false;
   Prompt=Reset?EPrompt::ClearTree:EPrompt::Refund;
   return;
  }
  Save(Preview,TEXT("One point returned."),822);return;
 }
 const int Upgraded=FieldPet::Upgrade(Old,Bond,Index);
 if(Old==Upgraded){
  Say(F,FieldPet::Gate(Old,Bond,Index)==FieldPet::EGate::Full?
    TEXT("This talent is at its limit."):TEXT("Check the requirements for this talent."));return;
 }
 Save(Upgraded,TEXT("Talent learned. Your character points are intact."),821);
}
