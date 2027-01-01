#include "TitleActions.h"
#include "ArmoryPointer.h"
#include "Field.h"
#include "GameFramework/PlayerController.h"

namespace FluxTitle
{
 void FPointer::Locate(float ScreenX,float ScreenY,int32 W,int32 H,bool Down,bool Confirm,bool Trouble,bool Settings)
 {
  Hover=Clicked=EAction::None;Pressed=false;X=Y=-1;
  if(W<=0||H<=0||ScreenX<0||ScreenY<0||ScreenX>=W||ScreenY>=H)return;
  const float U=FMath::Min(W/1280.f,H/720.f);
  X=(ScreenX-W*.5f)/U+640.f;
  Y=(ScreenY-H*.5f)/U+360.f;
  Pressed=Down;
  auto Hit=[&](EAction Action){if(Bounds(Action).Has(X,Y))Hover=Action;};
  if(Confirm){
   Hit(EAction::Stay);Hit(EAction::Save);
   if(Trouble)Hit(EAction::Discard);
  }else if(Settings){
   Hit(EAction::Apply);
  }else{
   for(auto Action:{EAction::Deploy,EAction::Practice,EAction::Range,EAction::Modes,EAction::Guide,
     EAction::Previous,EAction::Next,EAction::Settings,EAction::Invert,EAction::Exit})Hit(Action);
  }
  if(Pressed)Clicked=Hover;
 }

 void FPointer::Update(AField& F,APlayerController& PC)
 {
  Hover=Clicked=EAction::None;Pressed=false;X=Y=-1;
  const bool ForgePage=FBossBrands::CanView(F)&&!F.ArmoryDesk.Active&&!F.Prism.Active&&!F.Workshop.Active&&
   !F.Patterns.Board.Active&&!F.TrainingDesk.Active;
  const bool PlatePage=F.Menu&&F.HeroPage&&F.Ward.Active&&!F.Inlay.Active;
  const bool BookPage=F.Ready&&F.Menu&&F.Tree&&F.Node>=60&&!F.Settings&&!F.HeroPage&&!F.Chart&&
   !F.Technique.Board&&!F.Proof.Console&&!F.PetDesk.Active&&!F.Dead&&!F.Clear;
  if(!BookPage||F.Bonds.Open||F.Rituals.Open){F.Rituals.Flick={};F.Rituals.Review={};}
  if(!BookPage)F.Rituals.Lesson={};
  const bool CrewPage=F.Menu&&F.HeroPage&&!F.Builds.Active&&!F.Ward.Active;
  const bool IslandPage=F.Trek.Choosing(F)&&(F.IsleRun.Open||F.IsleRun.Offer(F));
  // The finish studio owns its clicks while the shelf beneath it stays inactive.
  const bool FinishPage=F.Ready&&F.Menu&&F.StyleView>=0&&F.ForgeRow<0&&!F.Tree&&!F.HeroPage&&!F.Chart&&
   !F.Dead&&!F.Clear&&!F.Settings&&!F.Proof.Console&&!F.Proof.Leaving&&F.P&&F.P->Owned.IsValidIndex(F.Cursor);
  const bool JourneyChart=F.Chart&&F.Menu&&F.P&&(F.P->JourneyId==FluxJourney::Outlands||F.P->JourneyId==FluxJourney::Lifeline)&&!F.Practice&&!F.Proof.Active;
  const bool SkillPage=JourneyChart||FinishPage||F.AfterAction.Visible(F)||IslandPage||CrewPage||F.Reel.Active||F.Classes.Active||BookPage||PlatePage||FPetDesk::Enabled(F)||F.AirGate.Open||ForgePage||
   FluxShelf::Active(F)||F.ArmoryDesk.Active||F.Blades.Open||F.GearStudio.Active||F.BenchDesk.Active||F.KitBag.Active;
  const bool RangeDesk=F.Proof.Active&&F.Proof.Console&&!F.Proof.Exercise.Enabled;
  const bool Active=(!F.Ready||F.Settings||SkillPage||RangeDesk)&&(!F.Deck.Fitting||PlatePage)&&!F.Quick.Active;
  const bool Modal=RangeDesk||SkillPage||F.Deck.Roster.Open||F.Lighthouse.Book.Active()||F.Journey.Screen.Open||F.Proof.Picker||F.Proof.TitleLatch||
   F.OutputCab.Active||F.PadFeel.Page;
  auto Read=[&](float A,float B,int32 WidthPx,int32 HeightPx,bool Press){
   Locate(A,B,WidthPx,HeightPx,Press,F.ConfirmQuit,F.SaveFail,F.Settings);
   // Popups consume the pointer exclusively. They may overlap the buttons
   // on the screen below, especially when switching back to the title.
   if(Modal)Hover=Clicked=EAction::None;
  };
#if !UE_BUILD_SHIPPING
  if(F.Test||F.Automation||GIsAutomationTesting||IsRunningCommandlet()){
   if(Active&&F.Test&&F.TrialMode&&Synthetic)
    Read(Px,Py,Width,Height,Inject);
   Inject=false;return;
  }
#endif
  if(!Initialized||Active!=Cursor){
   Initialized=true;Cursor=Active;
   PC.SetShowMouseCursor(Active);
   if(Active){
    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC.SetInputMode(Mode);
   }else{
    FInputModeGameOnly Mode;Mode.SetConsumeCaptureMouseDown(false);PC.SetInputMode(Mode);
    F.Quick.CloseLook=true;
   }
  }
  if(!Cursor)return;
  float MouseX,MouseY;
  if(!PC.GetMousePosition(MouseX,MouseY))return;
  int32 WidthPx,HeightPx;
  PC.GetViewportSize(WidthPx,HeightPx);
  Read(MouseX,MouseY,WidthPx,HeightPx,PC.WasInputKeyJustPressed(EKeys::LeftMouseButton)&&
    !F.Quick.Blocked(EKeys::LeftMouseButton));
 }
}
