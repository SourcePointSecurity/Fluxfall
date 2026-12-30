#include "LessonPreview.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

namespace FluxLesson
{
 bool FWatch::Check(EPage Screen,AField& F,APlayerController& PC){
  if(Page!=Screen){Page=Screen;Armed=false;}
  if(Page==EPage::Off)return false;
  const bool Block=F.PadFeel.BlockLook||F.Rejoin.BlockPad;
  const float X=PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX);
  const float Y=PC.GetInputAnalogKeyState(EKeys::Gamepad_RightY);
  if(Block)Armed=false;
  else if(FMath::Abs(Y)<.28f&&FMath::Abs(X)<.28f)Armed=true;
  const auto Z=Bounds(Page);
  const bool Pad=Armed&&Y>.75f&&Y>FMath::Abs(X);
  if(!Pad&&!PC.WasInputKeyJustPressed(EKeys::J)&&!F.Pointer.Hit(Z.X,Z.Y,Z.W,Z.H))return false;
  Armed=false;
  return true;
 }

 bool FWatch::Spell(AField& F,APlayerController& PC){
  if(!F.P||F.Rituals.Review.Active()){*this={};return false;}
  const EPage Screen=F.Bonds.Open?EPage::Moonwell:!F.Rituals.Open?EPage::Book:
                         F.Insignia.Open?EPage::Sigils:EPage::Foci;
  if(!Check(Screen,F,PC))return false;
  const int K=Screen==EPage::Moonwell?3:Screen==EPage::Book?F.School:
              Screen==EPage::Sigils?F.Insignia.School:F.Rituals.Row;
  if(K<0||K>=UFluxSave::SchoolCount)return false;
  static constexpr const TCHAR* Tips[]={
   TEXT("Strike the middle foe to jump through a pack."),
   TEXT("Aim into the crowd. Recast across its escape route."),
   TEXT("Aim at the floor. Catch the frozen pack in a fan."),
   TEXT("Summon a pack. Aim at a foe to order a pounce."),
   TEXT("Aim along the lane. Lift incoming foes with a geyser."),
   TEXT("Land gun hits to launch blades. Recast near a foe."),
   TEXT("Plant pods across a lane. Recast to grow a turret."),
   TEXT("Hold aim to charge. Release aim to fire.")
  };
  static_assert(UE_ARRAY_COUNT(Tips)==UFluxSave::SchoolCount);
  const auto& Move=SpellRecast::Cards[K];
  const FString Binding=F.P->SpellSlot(0)==K?TEXT("LT + LB / 1. "):
                        F.P->SpellSlot(1)==K?TEXT("LT + RB / 2. "):TEXT("Bind to cast. ");
  FString Help=Binding+Tips[K]+TEXT(" At MK 2, tap again for ")+ANSI_TO_TCHAR(Move.Name)+TEXT(".");
  if(Screen==EPage::Book){
   const auto& N=F.P->SpellNode(K,FMath::Clamp(F.Node-60,0,8));
   Help+=FString(TEXT("   "))+N.Name+TEXT(" (")+N.Effect+TEXT(")");
  }else Help+=TEXT("   Base spell shown. Your equipment can change it.");
  if(F.P->VerseChoice(K))Help=FString::Printf(TEXT("Original demo. %s is equipped. "),*FluxVerses::Label(*F.P,K))+Help;
  F.Reel.Open(F,FReel::Spell(K),FString(F.P->SpellName(K))+TEXT("    /    ")+ANSI_TO_TCHAR(Move.Name),MoveTemp(Help));
  return true;
 }

 bool FWatch::Pet(AField& F,APlayerController& PC,int Id,int Skill){
  if(!FieldPet::Valid(Id)||!FieldPet::Node(Skill)||!Check(EPage::Pet,F,PC))return false;
  const auto& C=FieldPet::Card(Id);
  const auto& Art=FieldPet::Arts::Card(Id);
  const auto& T=FieldPet::Talent(Id,Skill);
  const FString Header=FString(ANSI_TO_TCHAR(C.Name))+TEXT("    /    ")+ANSI_TO_TCHAR(C.Signature);
  FString Help=FString(ANSI_TO_TCHAR(C.About))+TEXT(" Cast a spell for ")+ANSI_TO_TCHAR(FieldPet::Reply(Id))+
   TEXT(". At bond 2, charge ")+ANSI_TO_TCHAR(Art.Name)+TEXT(". ")+ANSI_TO_TCHAR(Art.Guide);
  if(FieldPet::Newcomer(Id)){
   const auto& Bonus=FieldPet::Match(Id);
   Help+=FString::Printf(TEXT(" %s or %s adds a bonus."),UFluxSave::SpellName(Bonus.First),UFluxSave::SpellName(Bonus.Second));
  }
  Help+=FString(TEXT("   Selected skill    "))+ANSI_TO_TCHAR(T.Label);
  F.Reel.Open(F,FReel::Pet(Id-1),Header,Help);
  return true;
 }

 void Draw(AFluxHUD& HUD,UCanvas& Canvas,const AField& F,EPage Page,int Id,FLinearColor Tone,const TCHAR* Detail){
  const bool Pet=Page==EPage::Pet;
  if(Pet?!FieldPet::Valid(Id):!SpellRecast::Valid(Id))return;
  const auto Z=Bounds(Page);
  const auto Key=Pet?FReel::Pet(Id-1):FReel::Spell(Id);
  const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
  const float X=.5f*(Canvas.SizeX-1280*U)+Z.X*U,Y=.5f*(Canvas.SizeY-720*U)+Z.Y*U;
  const bool Hot=F.Pointer.Over(Z.X,Z.Y,Z.W,Z.H);
  const FLinearColor Ink(.006f,.014f,.021f),White(.95f,.98f,1),Blue(.022f,.052f,.08f),Gold(1,.72f,.20f);
  if(Pet){
   const float Picture=Z.W*9/16;
   F.Reel.Draw(HUD,Canvas,F,Key,X,Y,Z.W*U);
   HUD.DrawRect(Hot?Tone:Ink,X,Y+Picture*U,Z.W*U,(Z.H-Picture)*U);
   HUD.DrawRect(Tone,X,Y+Picture*U,3*U,(Z.H-Picture)*U);
   FluxText(&Canvas,TEXT("RS up / J    Watch partner"),X+Z.W*.5f*U,Y+(Picture+5)*U,17*U,Hot?Ink:White,true);
   return;
  }
  const float W=80.f,PicX=X+(Z.W-W-5)*U,PicY=Y+(Z.H-45)*.5f*U;
  HUD.DrawRect(Hot?Tone:Blue,X,Y,Z.W*U,Z.H*U);
  HUD.DrawRect(Tone,X,Y,3*U,Z.H*U);
  if(!F.Reel.Draw(HUD,Canvas,F,Key,PicX,PicY,W*U)){
   HUD.DrawRect(Ink,PicX,PicY,80*U,45*U);
   HUD.DrawLine(PicX+35*U,PicY+14*U,PicX+47*U,PicY+22*U,Tone,2*U);
   HUD.DrawLine(PicX+35*U,PicY+30*U,PicX+47*U,PicY+22*U,Tone,2*U);
   HUD.DrawLine(PicX+35*U,PicY+14*U,PicX+35*U,PicY+30*U,Tone,2*U);
  }
  const float Mid=X+(Z.W-W-5)*.5f*U;
  FluxText(&Canvas,Detail?TEXT("RS up / J    Watch spell"):TEXT("RS up / J"),Mid,Y+(Z.H*.5f-21)*U,17*U,Hot?Ink:White,true);
  FluxText(&Canvas,Detail?Detail:TEXT("Watch spell"),Mid,Y+(Z.H*.5f+2)*U,(Detail?14:16)*U,Hot?Ink:Detail?Gold:Tone,true);
 }
}
