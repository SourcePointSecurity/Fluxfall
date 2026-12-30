#include "TrainingMap.h"
#if FLUX_TRAINING_MAP
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

namespace FluxTraining
{
 static bool Button(const AField& F,FRect R){return F.Pointer.Hit(R.X,R.Y,R.W,R.H);}
 static void Fence(AField& F,APlayerController& PC){
  F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);F.PadFeel.TriggerHeld=false;
  F.Firing=false;F.BlockTrigger=true;
 }
 static bool Same(const FRow& A,const FRow& B){
  const auto& R=A.Reading;const auto& S=B.Reading;
  return A.Bar.Key.Exact(B.Bar.Key)&&A.Bar.Tracked==B.Bar.Tracked&&R.Free==S.Free&&R.Quality==S.Quality&&
    R.Active==S.Active&&R.Loan==S.Loan&&R.Rank==S.Rank&&R.XP==S.XP&&R.Level==S.Level&&R.LevelXP==S.LevelXP;
 }
}

bool FTrainingMap::Shortcut(FFluxTalentDesk& Hub,AField& F,APlayerController& PC,bool Other)
{
 // Follow Fieldcraft and Legacy's flick threshold in the opposite direction.
 // A held combat aim or reconnect must pass through center on the Skills page.
 if(Hub.Active||!F.Tree||!FFluxTalentDesk::Available(F)){
  Hub.MapStick={};return false;
 }
 const int Flick=Hub.MapStick.Flick(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX),
    PC.GetInputAnalogKeyState(EKeys::Gamepad_RightY),F.Rejoin.BlockPad||F.PadFeel.BlockLook);
 if(Other||(Flick!=2&&!PC.WasInputKeyJustPressed(EKeys::M)&&!FluxTraining::Button(F,FluxTraining::SkillButton)))return false;
 Hub.Enter(F,PC);
 if(Hub.Active)OpenMap(Hub,F,PC,true);
 return true;
}

bool FTrainingMap::Handle(FFluxTalentDesk& Hub,AField& F,APlayerController& PC,bool Accept,bool Finish,float Dt)
{
 if(Hub.Training){
  // Some destinations reset the enclosing Build Room. Keep this instance
  // alive until its final input has returned and cannot fall through.
  const auto Hold=Hub.Training;
  Hold->Input(Hub,F,PC,Dt);
  return true;
 }
 if(Hub.Editing)return false;
 const bool Top=PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Top);
 if(F.Rejoin.BlockPad)Hub.MapPad=false;else if(!Top)Hub.MapPad=true;
 if(!Hub.Neutral||!Hub.Active)return false;
 auto Tap=[&](FKey K){return PC.WasInputKeyJustPressed(K);};
 if((!Hub.MapPad||!Tap(EKeys::Gamepad_FaceButton_Top))&&!Tap(EKeys::C)&&!FluxTraining::Button(F,FluxTraining::MapButton))return false;
 if(Tap(EKeys::Escape)||Tap(EKeys::RightMouseButton)||Tap(EKeys::Tab)||Tap(EKeys::Gamepad_FaceButton_Right)||
    Tap(EKeys::Gamepad_Special_Right)||Tap(EKeys::Gamepad_LeftShoulder)||Tap(EKeys::Gamepad_RightShoulder))return false;
 if(Accept||Finish)return true;
 OpenMap(Hub,F,PC,false);
 return true;
}
void FTrainingMap::OpenMap(FFluxTalentDesk& Hub,AField& F,APlayerController& PC,bool FromSkills)
{
 Hub.Training=MakeShared<FTrainingMap>();
 auto& Map=*Hub.Training;
 Map.Direct=FromSkills;
 Map.Reader=F.P.Get();Map.Gather(*F.P);
 Hub.Neutral=Hub.Center=Hub.MapPad=false;Hub.Direction=0;Hub.Repeat=Hub.Until=0;
 FluxTraining::Fence(F,PC);
 if(!FromSkills)FluxSoundAtGain(F.GetWorld(),922,.46f);
}

void FTrainingMap::Close(FFluxTalentDesk& Hub,AField& F,APlayerController& PC,bool Leave)
{
 Hub.Training.Reset();
 Hub.Neutral=Hub.Center=Hub.MapPad=false;Hub.Direction=0;Hub.Repeat=Hub.Until=0;
 if(Leave||Direct){Hub.Back(F,PC,Leave);return;}
 FluxTraining::Fence(F,PC);FluxSoundAtGain(F.GetWorld(),924,.45f);
}
void FTrainingMap::Say(AField& F,const FString& What,bool Warn)
{
 Message=What;Warning=Warn;Until=F.Clock+2.8f;
 FluxSoundAtGain(F.GetWorld(),Warn?822:925,.47f);
}
void FTrainingMap::Visit(FFluxTalentDesk& Hub,AField& F,APlayerController& PC,FluxTraining::FRow Row)
{
 using namespace FluxTraining;
 const auto Board=Row.Board();const int Id=Row.Bar.Key.Id;
 const auto& P=*F.P;
 if(Board==EBoard::Gunsmith&&Row.Reading.Active&&(!P.Owned.Contains(Id)||!P.Bench.Assembled.IsValidIndex(Id))){
  Say(F,TEXT("This weapon is unavailable. Return to the Armory."),true);return;
 }
 Hub.Training.Reset();Hub.Neutral=Hub.Center=Hub.MapPad=false;
 Fence(F,PC);
 auto Open=[&](int Item){Hub.Index=Item;Hub.Open(F,PC);};
 auto Classes=[&](int Which,bool Edit){
  Hub={};F.Node=0;F.Classes.Open(F);
  if(F.Classes.Active&&Which!=F.Classes.Id)F.Classes.Select(F,Which);
  F.Classes.Editing=Edit&&F.Classes.Active;
 };
 if(!Row.Reading.Active){
  // Inspect the correct collection without silently applying another kit.
  switch(Owner(Board)){
   case ESubject::Calling:Classes(Id,false);return;
   case ESubject::Spec:Classes(Id,false);return;
   case ESubject::Hero:Open(13);return;
   case ESubject::Pet:Open(12);if(F.PetDesk.Active)F.PetDesk.Pet=Id;return;
   case ESubject::Gun:
    Open(17);F.LootFilter=0;F.Cursor=F.P->Owned.IndexOfByKey(Id);return;
   case ESubject::Spell:Open(10);F.School=Id;return;
   case ESubject::Blade:
    Open(17);F.Blades.Show(F,PC,true);
    F.Blades.Family=Id;F.Blades.Choice=Id*EdgeLaw::Variants;F.Blades.Picture();return;
   case ESubject::Armor:Open(15);F.Ward.Row=Id;F.Ward.Style=0;return;
   default:break;
  }
 }
 switch(Board){
  case EBoard::Calling:Classes(Id,true);return;
  case EBoard::Core:Open(6);return;
  case EBoard::Ascension:Open(7);return;
  case EBoard::Doctrine:Open(8);return;
  case EBoard::Gun:Open(9);return;
  case EBoard::School:Open(10);F.School=Id;return;
  case EBoard::Technique:Open(11);return;
  case EBoard::Specialty:Open(0);return;
  case EBoard::HeroBoard:Open(1);return;
  case EBoard::GunBoard:Open(2);return;
  case EBoard::SchoolBoard:Open(P.SpellSlot(0)==Id?3:4);return;
  case EBoard::Armor:Open(5);return;
  case EBoard::Pet:Open(12);return;
  case EBoard::Hero:Open(13);return;
  case EBoard::HeroFork:Open(13);F.CrewMenu.Advanced=true;return;
  case EBoard::PowerPath:Open(14);return;
  case EBoard::Blade:case EBoard::BladeArt:
   Open(17);F.Blades.Show(F,PC,true);
   if(Board==EBoard::Blade)F.Blades.SkillPage=true;else F.Blades.Arts.Open(F,F.Blades);
   return;
  case EBoard::Gunsmith:
   Open(17);F.LootFilter=0;F.Cursor=P.Owned.IndexOfByKey(Id);F.BenchDesk.Enter(F,PC,Id,true);return;
  case EBoard::Fieldcraft:{
   Open(6);
   auto& D=F.Craft.Desk;
   D={};D.Open=true;D.Select(F,Id);
   break;
  }
  case EBoard::Legacy:{
   Open(9);
   auto& T=F.GunTrack;
   T.Desk.Show(Id,P.LegacyMK(Id),P.LegacyCode(Id),P.ReadOnly());
   T.Reader=F.P.Get();T.Entry={};T.Notice.Reset();
   break;
  }
  case EBoard::Evolution:case EBoard::Verse:{
   Open(10);F.School=Id;
   auto& E=F.Magic.Evolution;auto& V=F.Magic.Verses;
   F.Rituals.Flick={};F.Rituals.Lesson={};
   E.Notice.Reset();E.OpenStick={};E.Reader=F.P.Get();
   E.Desk.Show(Id,P.EvolutionMK(Id),P.EvolutionCode(Id),P.ReadOnly());
   V.Desk={};V.Reader.Reset();V.Notice.Reset();
   if(Board==EBoard::Verse&&E.Desk.Open()){
    V.Desk.Show(Id,P.VerseMK(Id),P.VerseChoice(Id),P.ReadOnly());V.Reader=F.P.Get();
   }
   break;
  }
  default:return;
 }
 FluxSoundAtGain(F.GetWorld(),922,.46f);
}

void FTrainingMap::Input(FFluxTalentDesk& Hub,AField& F,APlayerController& PC,float Dt)
{
 using namespace FluxTraining;
 if(!F.P||!Hub.Active||Hub.Editing||Reader.Get()!=F.P.Get()){
  Close(Hub,F,PC,false);return;
 }
 auto& P=*F.P;
 const auto Now=FKit::Of(P);
 if(!Kit.Same(Now)){
  if(Kit.Journey!=Now.Journey||Kit.Slot!=Now.Slot||Kit.Seed!=Now.Seed){Close(Hub,F,PC,false);return;}
  Gate={};Gather(P,Order.Page);
  Say(F,TEXT("Loadout changed. Review your updated choices."),true);return;
 }
 auto Held=[&](FKey K){return PC.IsInputKeyDown(K);};
 const bool PadHeld=Held(EKeys::Gamepad_FaceButton_Bottom)||Held(EKeys::Gamepad_FaceButton_Left)||
   Held(EKeys::Gamepad_FaceButton_Right)||Held(EKeys::Gamepad_FaceButton_Top)||
   Held(EKeys::Gamepad_DPad_Left)||Held(EKeys::Gamepad_DPad_Right)||
   Held(EKeys::Gamepad_DPad_Up)||Held(EKeys::Gamepad_DPad_Down)||
   Held(EKeys::Gamepad_LeftShoulder)||Held(EKeys::Gamepad_RightShoulder)||Held(EKeys::Gamepad_Special_Right);
 const bool KeyHeld=Held(EKeys::SpaceBar)||Held(EKeys::Enter)||Held(EKeys::C)||Held(EKeys::R)||Held(EKeys::M)||Held(EKeys::Escape)||
   Held(EKeys::Tab)||Held(EKeys::LeftMouseButton)||Held(EKeys::RightMouseButton)||Held(EKeys::Q)||Held(EKeys::E);
 const float X=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX),Y=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
 Gate.Arm(F.Rejoin.BlockPad,PadHeld,KeyHeld,X,Y);
 auto Key=[&](FKey K){return Gate.Keys&&PC.WasInputKeyJustPressed(K);};
 auto Pad=[&](FKey K){return Gate.Pad&&PC.WasInputKeyJustPressed(K);};
 auto Hit=[&](FluxTraining::FRect Rect){return Gate.Keys&&Button(F,Rect);};
 const bool Exit=Key(EKeys::Escape)||Key(EKeys::RightMouseButton)||Pad(EKeys::Gamepad_FaceButton_Right)||Hit(Back);
 const bool Leave=Key(EKeys::Tab)||Pad(EKeys::Gamepad_Special_Right)||Hit(Resume);
 if(Exit||Leave){Close(Hub,F,PC,Leave&&!Exit);return;}
 const int Turn=int(Key(EKeys::E)||Pad(EKeys::Gamepad_RightShoulder))-int(Key(EKeys::Q)||Pad(EKeys::Gamepad_LeftShoulder));
 int Page=Cycle(int(Order.Page)+Turn,Pages);
 for(int I=0;I<Pages;++I)if(Hit(Tabs(I)))Page=I;
 const bool Seek=Key(EKeys::C)||Pad(EKeys::Gamepad_FaceButton_Top)||Hit(Locate);
 const bool Pin=Key(EKeys::R)||Pad(EKeys::Gamepad_FaceButton_Left)||Hit(Mark);
 const bool Go=Key(EKeys::Enter)||Key(EKeys::SpaceBar)||Pad(EKeys::Gamepad_FaceButton_Bottom)||Hit(Jump);
 const int Move=int(Pad(EKeys::Gamepad_DPad_Down)||Key(EKeys::Down)||Key(EKeys::S)||Key(EKeys::MouseScrollDown))-
   int(Pad(EKeys::Gamepad_DPad_Up)||Key(EKeys::Up)||Key(EKeys::W)||Key(EKeys::MouseScrollUp));
 const int Skip=int(Pad(EKeys::Gamepad_DPad_Right)||Key(EKeys::Right)||Key(EKeys::D)||Key(EKeys::PageDown)||Hit(Later))-
   int(Pad(EKeys::Gamepad_DPad_Left)||Key(EKeys::Left)||Key(EKeys::A)||Key(EKeys::PageUp)||Hit(Earlier));
 const int Stick=Gate.Read(X,Y,Dt);
 const int Delta=Skip?Skip*Visible:Move?Move:Stick;
 int Click=-1;
 for(int I=0;I<Visible&&Order.Top+I<Order.Count;++I)if(Hit(Line(I)))Click=Order.Top+I;
 if(int(Go)+int(Pin)+int(Seek)>1)return;
 if(Page!=int(Order.Page)||Click>=0||Delta||Seek){
  if(Seek){
   const auto Target=PinRow>=0?EPage::Milestones:Order.Page==EPage::Spend?EPage::Milestones:EPage::Spend;
   Order.Build(Target,Rows,Count,PinRow);
  }else if(Page!=int(Order.Page))Order.Build(EPage(Page),Rows,Count);
  else if(Click>=0)Order.Pick(Click);
  else Order.Step(Delta);
  Until=0;FluxSoundAtGain(F.GetWorld(),820,.36f);return;
 }
 if(!Go&&!Pin)return;
 if(Order.Row()<0){
  if(Go)Order.Build(EPage::Milestones,Rows,Count);
  return;
 }
 const auto R=Rows[Order.Row()];
 const auto Marked=R.Bar.Key;
 if(!Same(R,Read(P,R.Board(),Marked.Id,Kit.Loan?FGoal{}:Kit.Pin))){
  Gate={};Gather(P,Order.Page,Marked);Say(F,TEXT("Progress changed. Check this goal again."),true);return;
 }
 if(Go){Visit(Hub,F,PC,R);return;}
 if(!CanPin(F)){
  Say(F,P.ReadOnly()?TEXT("Protected profile. Pins cannot be changed."):TEXT("Practice keeps your campaign pin unchanged."),true);
  return;
 }
 if(!Marked.Valid(P.GunCount())){
  Say(F,TEXT("Select a board with an upcoming rank to pin it."),true);return;
 }
 const bool Clear=R.Bar.Tracked;
 P.TrainingGoal=SaveKey(Clear?FGoal{}:Marked);
 F.Store();
 Gather(P,Order.Page,Marked);
 if(F.SaveFail)Say(F,TEXT("Save failed. This pin change is active in memory."),true);
 else Say(F,Clear?TEXT("Pin cleared. All training is unchanged."):TEXT("Goal pinned to this save slot. Y / C finds it on the map."));
}
#endif
