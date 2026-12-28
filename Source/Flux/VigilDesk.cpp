#include "Vigil.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace VigilArt
{
 const FLinearColor Ink(.003f,.006f,.014f),Base(.011f,.023f,.041f),Raised(.021f,.047f,.073f),
  Line(.06f,.13f,.19f),Grey(.57f,.7f,.8f),White(.92f,.98f,1),Mint(.19f,.95f,.81f),Gold(1,.64f,.25f),
  Back(.004f,.012f,.023f,.91f);
 const TCHAR* Level(int Tier){
  return Tier==1?TEXT("Watch"):Tier==2?TEXT("Overcurrent"):TEXT("Standard");
 }
 const TCHAR* Boon(int Id){
  return Id==0?TEXT("Field medic"):Id==1?TEXT("Vanguard"):TEXT("Conduit");
 }
 const TCHAR* Role(int Index){
  return Index==0?TEXT("Shell"):Index==1?TEXT("Prism"):TEXT("Kiln");
 }
 const TCHAR* Action(int Index){
  return Index==0?TEXT("Hit within 10 m"):Index==1?TEXT("Land a critical hit"):TEXT("Cast in sight within 32 m");
 }
 const TCHAR* AwardLabel(int Score){
  constexpr const TCHAR* Title[]={TEXT("Copper"),TEXT("Silver"),TEXT("Gold"),TEXT("Radiant"),TEXT("Crown")};
  return Title[ZenithRun::Tier(Score)];
 }
}

FString FVigil::Preview()const
{
 return Tier?FString::Printf(TEXT("L3 / C    %s"),VigilArt::Level(Tier)):FString(TEXT("L3 / C    Scored keep"));
}

FString FVigil::Task()const
{
 if(Step==3)return Interrupted?TEXT("Guard opened   +50"):TEXT("Open the warden guard");
 if(Interrupted)return TEXT("Countered   +50");
 if(!Captain)return TEXT("Captain down");
 return VigilArt::Action(Role);
}

void FVigil::Desk(AFluxHUD& Board,const AField& F,UCanvas& C)const
{
 using namespace VigilArt;
 const auto& V=F.P->VigilRecord;
 const int Hall=Driftbound::Hall(F.P->Wave);
 const bool Available=ZenithRun::Unlocked(V.Wins,Hall,Threat);
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f),L=(C.SizeX-1280*U)*.5f,T=(C.SizeY-720*U)*.5f;
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){
  Board.DrawRect(Color,L+X*U,T+Y*U,W*U,H*U);
 };
 auto Label=[&](const FString& Text,float X,float Y,float Size,FLinearColor Color,bool Centered=false){
  FluxText(&C,Text,L+X*U,T+Y*U,Size*U,Color,Centered);
 };
 Board.DrawRect(Ink,0,0,float(C.SizeX),float(C.SizeY));
 Box(0,0,1280,4,Mint);
 Label(TEXT("EXPEDITION     /     OPTIONAL CHALLENGE"),56,25,18,Mint);
 Label(TEXT("Scored keep"),54,53,40,White);
 Label(FString::Printf(TEXT("CLEARS    %d       PERFECT    %d"),V.Wins,V.Crowns),965,53,19,Gold,true);
 for(int I=0;I<3;++I){
  const float X=54+398*I;
  const bool On=Threat==I,Locked=!ZenithRun::Unlocked(V.Wins,Hall,I);
  const auto Hue=Locked?Gold:Mint;
  Box(X,117,376,122,On?Hue:Line);
  Box(X+2,119,372,118,On?Raised:Base);
  Box(X+2,119,372,On?5:1,On?Hue:Line);
  Label(Level(I),X+18,134,25,On?Hue:White);
  Label(I==0?TEXT("Usual route and prize"):I==1?TEXT("One captain per district"):TEXT("Heavy guard and triple pulses"),X+18,174,18,Grey);
  const FString Best=I==0?TEXT("No score"):Locked?TEXT("Finish Watch or chapter one"):
   FString::Printf(TEXT("Best   %d / %d"),I==1?V.Best:V.Peak,I==1?800:1000);
  Label(Best,X+18,204,17,Hue);
 }
 Box(54,256,568,305,Base);Box(642,256,584,305,Base);
 Label(TEXT("PICK A RECOVERY BONUS"),78,276,17,Threat?Mint:Grey);
 constexpr const TCHAR* Lines[]={TEXT("A critical kill restores 9% health."),
  TEXT("A kill within 9 m gives 8% shield, up to 24%."),
  TEXT("Kill within 6s of casting for 16 mana.")};
 for(int I=0;I<3;++I){
  const float Y=311+72*I;
  const bool Chosen=Threat&&I==Aid;
  Box(74,Y,525,62,Chosen?Raised:Base);
  Box(74,Y,4,62,Chosen?Mint:Line);
  Label(Boon(I),92,Y+3,20,Chosen?Mint:Threat?White:Grey);
  Label(Lines[I],92,Y+31,17,Grey);
 }
 Label(Threat?TEXT("Activates at most once every 3.5s."):TEXT("Choose Watch or Overcurrent to add a bonus."),77,533,16,Threat?White:Grey);
 Label(TEXT("BREAK THEIR GUARD"),667,276,17,Gold);
 for(int I=0;I<3;++I){
  const int Kind=ZenithRun::Role(F.P->CampaignSeed,Hall,I);
  const float Y=311+36*I;
  Label(FString::Printf(TEXT("0%d    %s"),I+1,VigilArt::Role(Kind)),667,Y,19,White);
  Label(Action(Kind),862,Y,18,Mint);
 }
 Box(667,423,532,1,Line);
 Label(TEXT("Score for each clear, counter, seal and no-fall room."),667,437,17,White);
 Label(TEXT("At the warden, open its guard and bring three seals."),667,467,17,Grey);
 const int Max=Threat==2?1000:800;
 Label(Threat?FString::Printf(TEXT("Up to +%d gun XP, +%d Alloy and +%d spell XP."),ZenithRun::XP(Max),
  ZenithRun::Alloy(Max),ZenithRun::Study(Max)):FString(TEXT("Scored runs add a bonus to your chosen prize.")),667,501,17,Gold);
 Label(TEXT("You keep the original contract reward at every score."),667,530,16,Grey);
 Label(Warning||!Available?TEXT("Finish Watch or your first chapter to unlock Overcurrent."):
  TEXT("This choice applies when you sign a contract. During defeat, L3 / C returns to Standard."),
  640,581,18,Warning||!Available?Gold:White,true);
 Label(TEXT("Left / Right    Challenge                 Up / Down    Recovery"),640,617,18,Grey,true);
 Box(0,657,1280,63,Base);
 Label(TEXT("A / Enter    Apply to next keep"),58,675,20,Mint);
 Label(TEXT("B / Esc    Cancel"),1028,675,20,White);
}

void FVigil::Hud(AFluxHUD& Board,const AField& F,UCanvas& C)const
{
 using namespace VigilArt;
 if(!Active||F.Dead||F.Clear)return;
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
 const float Y=(F.Anomaly?159.f:125.f)-(F.OutputCab.Applied.Compact?27.f:0.f);
 Board.DrawRect(Back,30*U,Y*U,266*U,54*U);
 const auto Top=FString::Printf(TEXT("%s   /   %d pts"),Level(Threat),Points);
 FluxText(&C,Top,48*U,(Y+6)*U,16*U,White);
 FluxText(&C,Task(),48*U,(Y+29)*U,15*U,Interrupted?Mint:Gold);
 if(!Captain||F.Aim>.75f)return;
 for(const auto& B:F.Bots)if(B.Captain>=0&&B.HP>0){
  const auto At=Board.Project(B.At(273));
  if(At.Z<=0||At.X<93*U||At.X>C.SizeX-93*U||At.Y<(Y+70)*U||At.Y>C.SizeY-150*U)continue;
  const FString Title=Interrupted?(Plate.Remain>0?TEXT("EXPOSED"):TEXT("DISARMED")):FString(VigilArt::Role(Role)).ToUpper()+TEXT("   /   CAPTAIN");
  Board.DrawRect(Back,float(At.X)-87*U,float(At.Y)-13*U,174*U,26*U);
  FluxText(&C,Title,float(At.X),float(At.Y)-10*U,15*U,Interrupted?Mint:Gold,true);
  break;
 }
}

void FVigil::Results(AFluxHUD& Board,const AField& F,UCanvas& C)const
{
 using namespace VigilArt;
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
 const float X=C.SizeX*.5f,Y=C.SizeY*.5f-141*U;
 FString Line1;
 if(F.Dead)Line1=TEXT("Retry for score     /     L3 or C to continue on Standard with the original reward");
 else if(Step==3)Line1=FString::Printf(TEXT("%s   %d pts      +%d gun XP      +%d Alloy      +%d XP per active spell"),
    AwardLabel(Points),Points,Grant,Coins,Lesson);
 else Line1=FString::Printf(TEXT("%s     /     %d pts banked    /    %s"),Level(Threat),Points,*Task());
 Board.DrawRect(Back,X-410*U,Y,820*U,42*U);
 FluxText(&C,Line1,X,Y+9*U,18*U,F.Dead?White:Mint,true);
}
