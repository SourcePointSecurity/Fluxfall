#include "Lighthouse.h"
#include "Field.h"
#include "Mentor.h"
#include "Hero.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"

void FLighthouse::Begin(AField& F)
{
 SettingsFence=false;
 const auto& P=*F.P;
 Lessons.Enter(Book,P.JourneyId,!F.Practice&&!F.Proof.Active,P.Wave,P.Kills,P.Level,P.Owned.Num());
}
bool FLighthouse::Input(AField& F,APlayerController& PC)
{
 using namespace BeaconGuide;
 if(!Book.Active()&&F.Ready&&!F.Settings)return false;
 auto Tap=[&](FKey K){return PC.WasInputKeyJustPressed(K);};
 const Context C{F.Ready,F.Settings,F.PadFeel.Page,F.Menu,F.Practice||F.Proof.Active,
  F.ConfirmQuit||F.Proof.Picker||F.Proof.TitleLatch||F.Proof.Console||F.Proof.Leaving||F.Quick.Active||
  F.Wait>0||F.Dead||F.Clear||F.Ward.Active||F.RequestMenu.Active||F.Technique.Board};
 if(!Book.Active()&&(C.Blocked||C.Practice||C.Lab||(!C.Settings&&(C.Ready||C.Menu))))return false;
 if(Book.Active())for(int Page=0;Page<BeaconGuide::Pages;++Page){
  if(F.Pointer.Hit(611+205*Page,47,196,45)){Book.Page=Page;return true;}
 }
 const bool InRoom=F.Settings&&!F.PadFeel.Page&&!Book.Active();
 const Keys K{Tap(EKeys::Gamepad_DPad_Down),Tap(EKeys::Gamepad_FaceButton_Top),Tap(EKeys::L)||F.Pointer.Click(FluxTitle::EAction::Guide)||(InRoom&&F.Pointer.Hit(687,146,275,33)),
  Tap(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::Escape)||Tap(EKeys::Gamepad_Special_Right)||Tap(EKeys::Tab)||
  Tap(EKeys::Gamepad_Special_Left)||Tap(EKeys::O)||(Book.Active()&&F.Pointer.Hit(928,633,306,55)),
  Tap(EKeys::Gamepad_DPad_Left)||Tap(EKeys::Left)||Tap(EKeys::Gamepad_LeftShoulder),
  Tap(EKeys::Gamepad_DPad_Right)||Tap(EKeys::Right)||Tap(EKeys::Gamepad_RightShoulder),
  F.P->Wave<=3&&(Tap(EKeys::Gamepad_FaceButton_Left)||Tap(EKeys::R)||(Book.Active()&&F.Pointer.Hit(473,633,334,55)))};
 if(!Book.Input(C,K))return false;
 F.Menu=Book.Active()||F.Settings;
 if(!Book.Active()){
  F.PadFeel.Exit(F,PC);
  F.Quick.Fence(F,PC);
  SettingsFence=F.Settings;
 }
 return true;
}

void FLighthouse::Step(AField& F,float Dt)
{
 const auto* P=F.P.Get();
 if(!P||F.Practice||F.Proof.Active||!Book.Fresh||P->Wave>3||Book.Muted)return;
 BeaconGuide::Frame S;
 S.Wave=P->Wave;
 S.Moving=F.GetVelocity().SizeSquared2D()>100.*100.;
 S.Firing=F.Firing||F.Fire>0||P->Kills>0;
 S.NewGun=Lessons.NewGun(P->Owned.Num());
 for(int Count:F.Magic.Casts)S.Cast|=Count>0;
 S.Mark=P->GunLevel(P->Equipped)>1;
 S.Point=FluxMentor::Inspect(*P,0,0).Available();
 S.Danger=F.Dead||F.Clear||F.Wait>0||F.Hurt>0||F.Slide>0||F.Bind>0||F.Cabinet.Near||
  F.SpellAim||F.ToastTime>0||F.SaveFail||F.BossReportTime>0||F.Slip.Traveling()||F.Firing;
 for(const auto& B:F.Bots)if(B.Boss()||B.Wind>0||FVector::DistSquared2D(F.GetActorLocation(),B.Pos)<480.*480.){S.Danger=true;break;}
 for(const auto& Zone:F.Zones)if(FVector::Dist2D(F.GetActorLocation(),Zone.Pos)<Zone.Radius+220){S.Danger=true;break;}
 for(const auto& Item:F.Supplies)if(Item.Type==4&&FVector::DistSquared2D(Item.Pos,F.GetActorLocation())<850.*850.){S.Cache=true;break;}
 Book.Tick(S,Dt);
}

namespace LightText
{
 static const FLinearColor Paper(.94f,.98f,1),Soft(.64f,.77f,.83f),Mint(.18f,.96f,.84f),Amber(1,.68f,.21f),
  Ink(.004f,.011f,.02f),Panel(.016f,.036f,.056f),Edge(.055f,.115f,.16f);
 struct Screen{
  AFluxHUD& HUD;UCanvas& Canvas;float U,L,T;
  Screen(AFluxHUD& H,UCanvas& C):HUD(H),Canvas(C){
   U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
   L=(C.SizeX/U-1280)*.5f;T=(C.SizeY/U-720)*.5f;
  }
  void Box(float X,float Y,float W,float Height,FLinearColor Color)const{
   HUD.DrawRect(Color,(X+L)*U,(Y+T)*U,W*U,Height*U);
  }
  void Text(const FString& Value,float X,float Y,float Size,FLinearColor Color,bool Center=false)const{
   FluxText(&Canvas,Value,(X+L)*U,(Y+T)*U,Size*U,Color,Center);
  }
 };
}
bool FLighthouse::Tip(AFluxHUD& HUD,AField& F,UCanvas& Canvas,float Top)const
{
 using namespace LightText;
 using ET=BeaconGuide::Tip;
 if(F.Practice||F.Proof.Active||F.Wait>0||F.Dead||F.Clear||F.Menu||F.P->Wave>3||F.SaveFail)return false;
 const TCHAR* A;FString B;
 auto SkillPath=[&](int Board){
  // Skills resumes the last board. L3/T cycles through the spellbook too.
  const int Presses=(Board+5-FMath::Clamp(F.Node/15,0,3))%5;
  return Presses?FString::Printf(TEXT("Up / K  then L3 / T x%d"),Presses):FString(TEXT("Up / K   Skills"));
 };
 switch(Book.Showing){
  case ET::Walk:A=TEXT("Move   LS / WASD");B=TEXT("Look   RS / Mouse");break;
  case ET::Aim:A=TEXT("Aim   LT / RMB");B=TEXT("Fire   RT / LMB");break;
  case ET::Find:A=TEXT("New gun stored");B=TEXT("Menu / Tab   Equip");break;
  case ET::Magic:A=TEXT("Mana refills itself");B=TEXT("LB alone   /   E   Heal");break;
  case ET::Mastery:
   if(FluxMentor::Inspect(*F.P,3,0).Available()){A=TEXT("Weapon Arts ready");B=SkillPath(3);}
   else{A=TEXT("Gun mastery up");B=TEXT("Kills earn gun XP");}
   break;
  case ET::Skill:if(!FluxMentor::Inspect(*F.P,0,0).Available())return false;A=TEXT("Core point ready");B=SkillPath(0);break;
  case ET::Cache:A=TEXT("GEAR cache nearby");B=TEXT("Walk up to collect");break;
  default:return false;
 }
 const Screen D(HUD,Canvas);
 float X=1020+D.L,Y=Top-D.T;
 D.Box(X+10,Y,210,53,Panel);D.Box(X+10,Y,3,53,Mint);
 D.Text(A,X+23,Y+4,17,Mint);D.Text(B,X+23,Y+28,16,Paper);
 return true;
}

void FLighthouse::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const
{
 using namespace LightText;
 const Screen D(HUD,Canvas);
 const auto* P=F.P.Get();
 const int I=Book.Page;
 static const TCHAR* Titles[]={TEXT("First contact"),TEXT("Powers and spells"),TEXT("Loot and growth")};
 if(!P||I<0||I>=BeaconGuide::Pages)return;
 D.Box(-D.L,-D.T,1280+2*D.L,720+2*D.T,Ink);
 D.Box(50,32,5,67,Mint);
 D.Text(TEXT("LIGHTHOUSE    /    FIELD GUIDE"),72,32,17,Mint);
 D.Text(Titles[I],70,53,37,Paper);
 for(int J=0;J<3;J++){
  D.Box(611+205*J,47,196,45,J==I?Mint:Panel);
  D.Text(Titles[J],709+205*J,58,18,J==I?Ink:Soft,true);
 }
 auto Row=[&](int N,const FString& Name,const FString& Pad,const FString& Key,const FString& Help){
  const float Y=173+N*60;
  D.Box(50,Y,1180,58,N%2?Ink:Panel);
  D.Text(Name,72,Y+16,20,Paper);D.Text(Pad,282,Y+18,18,Amber);
  D.Text(Key,480,Y+18,18,Mint);D.Text(Help,674,Y+18,18,Soft);
 };
 D.Box(50,126,1180,43,Edge);
 D.Text(TEXT("ACTION"),72,138,16,Paper);D.Text(TEXT("GAMEPAD"),282,138,16,Amber);
 D.Text(TEXT("KEYBOARD"),480,138,16,Mint);D.Text(TEXT("IN THE FIELD"),674,138,16,Paper);
 FString Goal;
 if(I==0){
  const bool Trek=F.Trek.Mode(F);
  const bool Toggle=F.PadFeel.Config.V[FluxPad::ToggleSprint]>.5f;
  FString Jump=Toggle?TEXT("Click left stick to toggle sprint. Aiming stops it."):TEXT("Hold the left stick button to sprint. Aim to slow down.");
  if(Trek&&!FParse::Param(FCommandLine::Get(),TEXT("ClassicWindstep"))){
   const TCHAR* Move=P->Spec==0?TEXT("Sidejet"):P->Spec==1?TEXT("Brake"):TEXT("Lift");
   Jump=FString::Printf(TEXT("%s L3. Jump, release, tap again for %s."),Toggle?TEXT("Click"):TEXT("Hold"),Move);
  }
  Row(0,TEXT("Move and look"),TEXT("Left / right stick"),TEXT("WASD / mouse"),TEXT("Strafe to break a firing line. Keep an exit in view."));
  Row(1,TEXT("Sprint and jump"),TEXT("L3  /  A"),TEXT("Shift  /  Space"),Jump);
  Row(2,TEXT("Aim and fire"),TEXT("LT  /  RT"),TEXT("RMB  /  LMB"),TEXT("Hold aim for accuracy. Try short bursts at range."));
  Row(3,TEXT("Reload"),TEXT("X"),TEXT("R"),TEXT("Empty magazines reload automatically."));
  Row(4,TEXT("Evade"),TEXT("B + direction"),TEXT("Ctrl + move"),TEXT("Dodge out of danger or break a bind."));
  Row(5,TEXT("Map"),TEXT("D-pad right"),TEXT("M"),Trek?TEXT("In combat, check your goal, foes and gear."):TEXT("Locate enemies and gear. Contracts are optional."));
  Goal=Trek?TEXT("Sign a contract. Clear 3 districts, then the warden. Optional seals extend its guard break."):
   TEXT("Clear the horde and boss to advance. Death restarts the sector with your gear and XP.");
 }else if(I==1){
  const int Hero=!F.Ready&&Crew::Valid(F.Deck.Selected)?F.Deck.Selected:P->Hero;
  Row(0,Crew::Power(Hero),TEXT("D-pad down"),TEXT("Z"),FString::Printf(TEXT("%s    /    %.0fs base cooldown. Customize in Crew."),Crew::Name(Hero),Crew::CooldownFromRank(P->HeroRanks.IsValidIndex(Hero*Crew::Nodes)?P->HeroRanks[Hero*Crew::Nodes]:0)));
  Row(1,TEXT("Heal"),TEXT("LB alone"),TEXT("E"),TEXT("Release LT first. Healing needs no mana."));
  Row(2,TEXT("Nova"),TEXT("RB alone"),TEXT("F"),TEXT("Burst around you. This also needs no mana."));
  for(int J=0;J<2;J++){
   const int School=P->SpellSlot(J);
   const auto S=P->Spell(School);
   Row(J+3,P->SpellName(School),J?TEXT("Hold LT + RB"):TEXT("Hold LT + LB"),J?TEXT("2"):TEXT("1"),
    FString::Printf(TEXT("%.1f mana    /    %.1fs cooldown    /    MK %d"),S.Cost,S.Cooldown,P->SpellMK(School)));
  }
  Row(5,TEXT("Spellbook"),TEXT("LT + D-pad up"),TEXT("G"),TEXT("Level spells by casting. Set two spells and talents."));
  Goal=TEXT("Mana refills automatically. Open the book and press Y or C to cycle schools.");
  for(int J=0;J<UFluxSave::SchoolCount;++J){
   const int Which=(P->SpellSlot(0)+J)%UFluxSave::SchoolCount;
   const auto Step=FluxMentor::Inspect(*P,4,Which);
   if(!Step.Available())continue;
   Goal=FString::Printf(TEXT("Mana refills automatically.    %s    +%d     /     %s"),P->SpellName(Which),Step.Balance,
    J?TEXT("In the book, cycle schools with Y or C."):TEXT("Open the book and learn with A or Enter."));
   break;
  }
 }else{
  const int Id=P->Equipped;
  const int XP=FMath::Max(0,P->GunNextXP(Id)-P->GunXP[Id]);
  Row(0,TEXT("Collect"),TEXT("Automatic"),TEXT("Automatic"),TEXT("Kills bank finds. Walk up to GEAR caches."));
  Row(1,TEXT("Armory"),TEXT("Menu"),TEXT("Tab"),TEXT("Equip a gun. Duplicates improve it or give materials."));
  Row(2,TEXT("Switch gun"),TEXT("Y"),TEXT("Q"),TEXT("Pin two or more guns to cycle only your favorites."));
  Row(3,TEXT("Skills"),TEXT("D-pad up"),TEXT("K"),FString::Printf(TEXT("%s    /    %d core points free. A or Enter to learn."),P->SpecName(),P->Points()));
  Row(4,TEXT("Crew"),TEXT("D-pad left"),TEXT("J"),TEXT("Choose an operator. Wardens unlock more choices."));
  Row(5,TEXT("Practice"),TEXT("Title    X or Y"),TEXT("Title    T or G"),TEXT("Range or Gauntlet. Your campaign stays untouched."));
  // Combat reopens the last visited board. Never assume a fresh cursor here.
  const auto Step=FluxMentor::Route(*P,FMath::Clamp(F.Node/15,0,3));
  const TCHAR* Names[]={TEXT("Core"),TEXT("Ascension"),TEXT("Doctrines"),TEXT("Weapon Arts"),TEXT("Spellbook")};
  FString Action=TEXT("Kills advance both you and your gun.");
  if(Step.Board==4)Action=TEXT("LT + D-pad up or G opens spell talents.");
  else if(Step.Available()){
   Action=Step.Presses?FString::Printf(TEXT("Skills   /   L3 or T  %d %s for %s."),Step.Presses,
    Step.Presses==1?TEXT("time"):TEXT("times"),Names[Step.Board]):
    FString::Printf(TEXT("Skills   /   %s   /   A or Enter to learn."),Names[Step.Board]);
  }
  Goal=FString::Printf(TEXT("LV %d    /    %s    MK %d    /    %d XP to next mark     /     %s"),
    P->Level,P->Gun(Id).Name,P->GunLevel(Id),XP,*Action);
 }
 D.Box(50,548,1180,60,Panel);D.Box(50,548,5,60,Amber);
 D.Text(Goal,72,566,19,Paper);
 D.Text(TEXT("D-pad left / right    or    arrows       Page"),52,650,17,Soft);
 D.Text(TEXT("Reopen during combat    /    View or O for Settings, then Y or L"),640,612,15,Soft,true);
 if(Book.Fresh&&P->Wave<=3)D.Text(Book.Muted?TEXT("X / R     Enable tips this session"):TEXT("X / R     Mute tips this session"),640,650,17,Mint,true);
 D.Text(Book.Room?TEXT("B / Esc     Back to settings"):TEXT("B / Esc     Back to title"),1080,650,18,Paper,true);
}
