#include "Pairings.h"
#include "Loadout.h"
#include "Field.h"
#include "Hero.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

namespace PairingDesk
{
 static bool Board(const AField& F)
 {
  return F.Trek.Routes.Hub.Dressing&&F.Trek.Mode(F)&&F.Trek.Pending&&F.Trek.Plan.Room==0&&
   F.Trek.Room==F.P->Wave&&!Driftbound::Signed(*F.P);
 }
 static CrewPairings::FProposal Read(const AField& F,bool Boss)
 {
  return CrewPairings::Read(*F.P,Boss,Board(F),F.Trek.Find);
 }
}

void FLoadoutMenu::PairPreview(AField& F)
{
 PairMode=true;PairPage=CrewPairings::EView::Fit;
 PairOwner=F.P.Get();Page=0;Confirm=Armed=false;Binding.Begin();
 F.LoadoutPreview=nullptr;Notice.Reset();Problem.Reset();Changes.Reset();
 PairOffer=PairingDesk::Read(F,BossPlan);
 if(!CrewPairings::Pilot(PairOffer.Hero)){Problem=TEXT("No Expedition fit available. Return to Loadouts.");return;}
 Original=FLoadoutRules::Capture(*F.P,0);
 Proposed=Original;Proposed.InlayCode=PairOffer.Fit.After;
 // Preview the exact preset that a later recall would replay.
 Compare(F,Proposed);
}

void FLoadoutMenu::PairInput(AField& F,APlayerController& PC,bool Accept)
{
 using CrewPairings::EView;
 auto Press=[&](FKey Pad,FKey Key){
  return (!F.Rejoin.BlockPad&&PC.WasInputKeyJustPressed(Pad))||PC.WasInputKeyJustPressed(Key);
 };
 auto Held=[&](FKey Pad,FKey Key){return PC.IsInputKeyDown(Pad)||PC.IsInputKeyDown(Key);};
 auto Exit=[&](){
  PairMode=Armed=Guided=false;PairOwner.Reset();Binding.Begin();
  Refresh(F);FluxSound(F.GetWorld(),13);
 };
 if(PairOwner.Get()!=F.P.Get()||!F.Trek.Mode(F)||!F.Menu||!F.HeroPage){Reset(F);return;}
 const bool Back=Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||
  Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||Press(EKeys::Gamepad_Special_Right,EKeys::Tab)||
  Press(EKeys::Gamepad_LeftThumbstick,EKeys::T);
 if(Back){
  if(Armed||PairPage!=EView::Fit){Armed=false;PairPage=EView::Fit;Notice.Reset();Binding.Begin();return;}
  Exit();return;
 }
 const bool OK=Accept||PC.WasInputKeyJustPressed(EKeys::Enter);
 if(!Binding.Neutral){
  Binding.Neutral=!OK&&!Held(EKeys::Gamepad_FaceButton_Bottom,EKeys::Enter)&&!PC.IsInputKeyDown(EKeys::SpaceBar)&&
   !Held(EKeys::Gamepad_DPad_Up,EKeys::Up)&&!Held(EKeys::Gamepad_DPad_Down,EKeys::Down)&&
   !Held(EKeys::Gamepad_RightThumbstick,EKeys::G)&&!Held(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
  return;
 }
 const bool GuideKey=Press(EKeys::Gamepad_DPad_Up,EKeys::Up)||Press(EKeys::Gamepad_DPad_Down,EKeys::Down);
 const int Flick=Binding.Flick(PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX));
 const bool Left=Press(EKeys::Gamepad_DPad_Left,EKeys::Left)||Flick<0;
 const bool Right=Press(EKeys::Gamepad_DPad_Right,EKeys::Right)||Flick>0;
 const bool Focus=Press(EKeys::Gamepad_RightThumbstick,EKeys::G);
 const bool Other=Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)||Press(EKeys::Gamepad_FaceButton_Top,EKeys::C);
 if(GuideKey){Binding.Begin();Guide(F);FluxSound(F.GetWorld(),13);return;}
 if(Left||Right){
  if(Left!=Right)BossPlan=Right;
  PairPreview(F);FluxSound(F.GetWorld(),13);return;
 }
 if(Other||(OK&&Focus)){
  Armed=false;PairPage=EView::Fit;Binding.Begin();
  Notice=TEXT("Nothing changed. Return to Loadouts to save a slot.");return;
 }
 if(!Focus&&!OK)return;
 if(!CrewPairings::Pilot(PairOffer.Hero)||PairingDesk::Read(F,BossPlan)!=PairOffer||
    !FLoadoutRules::Same(Original,FLoadoutRules::Capture(*F.P,0))){
  PairPreview(F);Notice=TEXT("Your collection or build changed. Check the new preview.");return;
 }
 Binding.Begin();Notice.Reset();
 if(Focus){
  Armed=false;
  PairPage=PairPage==EView::Gun?EView::Fit:PairPage==EView::Piece||!PairOffer.CanPin()?EView::Gun:EView::Piece;
  FluxSound(F.GetWorld(),13);return;
 }
 auto& P=*F.P;
 if(F.SaveFail||P.ReadOnly()||F.Dead||F.Clear||!F.Ready||F.Wait>0||F.HP<=0){
  Notice=TEXT("Return to a writable Expedition to make changes.");Armed=false;return;
 }
 if(PairPage==EView::Piece){
  if(!PairOffer.CanPin()||Filigree::Pin(P.InlayBag,PairOffer.Fit.Missing)!=PairOffer.Fit.Missing){
   Notice=TEXT("No new Atelier target available.");return;
  }
  P.InlayPin=PairOffer.Fit.Missing;
  F.Store();PairPreview(F);
  Notice=F.SaveFail?TEXT("Pin changed. Save failed. Retry before leaving."):
   FString(TEXT("Atelier target   /   "))+FInlay::Item(P.InlayPin)+TEXT("     Fit unchanged.");
  FluxSound(F.GetWorld(),13);return;
 }
 if(PairPage==EView::Gun){
  const int Id=PairOffer.Guns.Target;
  if(!PairOffer.CanOffer()||!PairingDesk::Board(F)||!P.CanFind(Id)||P.Owned.Contains(Id)){
   Notice=PairOffer.Board?TEXT("No different eligible Discovery offer right now."):
    TEXT("Open Loadouts from Departures at an unsigned keep to choose a Discovery offer.");return;
  }
  // Transient preview only. The existing board still requires a separate
  // signature, keeps its fallback when found early, and pays the usual reward.
  F.Trek.Find=Id;
  PairPreview(F);
  Notice=FString(TEXT("Offer changed   /   "))+P.Gun(Id).Name+TEXT("     Sign Discovery on the board to pursue it.");
  FluxSound(F.GetWorld(),13);return;
 }
 if(!F.LoadoutPreview||!Problem.IsEmpty()){Armed=false;return;}
 if(PairOffer.Fit.After==PairOffer.Fit.Worn){
  Notice=PairOffer.Fit.Have==4?TEXT("This pairing is already fitted."):TEXT("Keep your active bonuses. Collect another matching piece first.");
  Armed=false;return;
 }
 Notice=FLoadoutRules::Blocked(F);
 if(!Notice.IsEmpty()){Armed=false;return;}
 if(!Armed){Armed=true;FluxSound(F.GetWorld(),13);return;}
 // Recheck the proposed preset but apply only the inspected fit. Keep live
 // weapon, spell, path and movement state intact, as in the Atelier.
 const auto* Draft=FLoadoutRules::Preview(P,Proposed,Notice);
 if(!Draft||Filigree::Kit(*Draft)!=PairOffer.Fit.After){Armed=false;return;}
 F.Inlay.Change={P.Hero,PairOffer.Fit.Worn,PairOffer.Fit.After};F.Inlay.Redo=false;
 P.InlayFits[P.Hero]=PairOffer.Fit.After;
 F.Inlay.Bind(F);F.BlockTrigger=true;F.Store();
 PairPreview(F);
 Notice=F.SaveFail?TEXT("Fit changed. Save failed. Retry before leaving."):
  TEXT("Fitted. Your saved slots and pin are untouched. Use Atelier to undo.");
 FluxSound(F.GetWorld(),639);
}
