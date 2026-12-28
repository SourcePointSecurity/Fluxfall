#include "Proofroom.h"
#include "Field.h"
#include "Hero.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace ProofUI
{
 static const FLinearColor White(.94f,.98f,1),Mint(.19f,.95f,.8f),Gold(1,.64f,.24f),Soft(.56f,.71f,.8f),
    Ink(.005f,.011f,.021f,.96f),Panel(.021f,.039f,.062f,.99f),Line(.081f,.145f,.21f);
 struct FGrid {
  AFluxHUD* H;
  UCanvas* C;
  float U,X,Y;
  FGrid(AFluxHUD* HUD,UCanvas* Canvas):H(HUD),C(Canvas){
   U=FMath::Min(C->SizeX/1280.f,C->SizeY/720.f);X=(C->SizeX/U-1280)*.5f;Y=(C->SizeY/U-720)*.5f;
  }
  void Box(float A,float B,float W,float Height,FLinearColor Color)const{
   H->DrawRect(Color,(X+A)*U,(Y+B)*U,W*U,Height*U);
  }
  void Text(const FString& T,float A,float B,float Size,FLinearColor Color,bool Center=false)const{
   FluxText(C,T,(X+A)*U,(Y+B)*U,Size*U,Color,Center);
  }
 };
 static FString Number(double Amount){
  return Amount>=1000000?FString::Printf(TEXT("%.2fM"),Amount/1000000):
         Amount>=10000?FString::Printf(TEXT("%.1fk"),Amount/1000):FString::Printf(TEXT("%.0f"),Amount);
 }
 static FString Accuracy(const FProofScore& S){
  return S.Shots?FString::Printf(TEXT("%.0f%%"),S.Accuracy()):FString(TEXT("--"));
 }
 static FString Lane(const FProofSetup& S){return FString::Printf(TEXT("%s   /   %d m"),S.Name(),S.Meters());}
}

void FProofRoom::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas) const
{
 using namespace ProofUI;
 FGrid D(HUD,Canvas);
 HUD->DrawRect(FLinearColor(.001f,.004f,.012f,.72f),0,0,Canvas->SizeX,Canvas->SizeY);
 if(Exercise.Enabled){Exercise.Draw(*HUD,F,*Canvas);return;}
 if(Picker){
  D.Box(147,133,986,454,Ink);D.Box(147,133,986,4,Mint);
  D.Text(TEXT("PROOFROOM"),184,167,36,White);
  D.Text(TEXT("Choose a kit. Changes and results are discarded on exit."),184,221,21,Soft);
  for(int32 I=0;I<2;++I){
   const bool Chosen=Loan==(I==0);
   const int32 X=184+I*468;
   D.Box(X,286,440,172,Chosen?Mint:Panel);
   const FLinearColor Color=Chosen?Ink:White;
   D.Text(I?TEXT("My kit"):TEXT("Loan kit"),X+23,306,31,Color);
   D.Text(I?TEXT("A copy of your campaign loadout."):TEXT("All 480 guns at MK 3. Level 100."),X+23,366,19,Color);
   D.Text(I?TEXT("Keep your gear, spells and talents."):TEXT("MK 12 spells, all foci and catalysts."),X+23,398,18,Color);
  }
  if(F.P&&F.P->JourneyId==1)D.Text(TEXT("Y / R     THE REHEARSAL      35s combat drills with your Expedition kit"),184,472,19,Gold);
  D.Text(TEXT("D-PAD / ARROWS    Choose"),184,510,17,Soft);
  D.Text(TEXT("A / ENTER    Enter range"),565,510,17,Mint);
  D.Text(TEXT("B / ESC    Cancel"),933,510,17,White);
  return;
 }
 D.Box(50,32,1180,656,Ink);D.Box(50,32,1180,3,Mint);
 D.Text(TEXT("PROOFROOM"),82,57,32,White);
 D.Text(Loan?TEXT("LOAN KIT   /   UNSAVED"):TEXT("MY KIT   /   UNSAVED"),371,69,17,Mint);
 D.Text(TEXT("VIEW / BACKSPACE     Leave range"),880,68,17,Soft);
 D.Box(82,115,1116,111,Panel);
 D.Text(TEXT("LB / RB   or   Q / E     Weapon family"),103,130,16,Soft);
 D.Text(F.P->Gun(Preview).Name,103,161,25,White);
 D.Text(TEXT("UP / DOWN    Target pattern"),532,130,16,Soft);
 D.Text(Next.Name(),532,161,25,Mint);
 D.Text(TEXT("LEFT / RIGHT    Line distance"),895,130,16,Soft);
 D.Text(FString::Printf(TEXT("%d m"),Next.Meters()),895,161,25,Gold);
 D.Text(FString::Printf(TEXT("Active slot %s     /     %s     /     %s   +   %s     /     %s"),
    Slot?TEXT("B"):TEXT("A"),Crew::Name(F.P->Hero),F.P->SpellName(F.P->SpellSlot(0)),F.P->SpellName(F.P->SpellSlot(1)),F.P->RitualName(F.P->RitualSlot)),82,240,18,White);
 for(int32 I=0;I<2;++I){
  const auto& R=Runs[I];const auto& S=R.Score;
  const int32 X=82+566*I;
  const FLinearColor Tint=I==0?Mint:Gold;
  D.Box(X,281,550,206,Panel);D.Box(X,281,550,I==Slot?4:1,I==Slot?Tint:Line);
  D.Text(I?TEXT("B"):TEXT("A"),X+18,298,26,Tint);
  if(!S.Done||!F.ProofKits.IsValidIndex(I)||!F.ProofKits[I]){
   D.Text(TEXT("No completed sample"),X+64,300,22,White);
   D.Text(I==Slot?TEXT("Start a run, then fire or cast to begin timing."):TEXT("Switch here to compare your second build."),X+20,361,17,Soft);
   D.Text(TEXT("Only a full 10 seconds replaces this result."),X+20,407,17,Soft);
   continue;
  }
  auto* P=F.ProofKits[I].Get();
  D.Text(FString::Printf(TEXT("%s   /   MK %d"),P->Gun(R.Gun).Name,P->GunLevel(R.Gun)),X+59,300,20,White);
  D.Text(Lane(R.Setup),X+370,303,16,Tint);
  D.Text(FString(Crew::Name(R.Hero))+TEXT("   /   ")+R.Book,X+20,336,17,Soft);
  D.Text(FString::Printf(TEXT("%s    /    %s + %s"),P->RitualName(P->RitualSlot),P->CatalystName(P->Catalyst(P->SpellSlot(0))),P->CatalystName(P->Catalyst(P->SpellSlot(1)))),X+20,361,15,Soft);
  const TCHAR* Names[]={TEXT("FIRST 1s"),TEXT("10s DPS"),TEXT("ACCURACY"),TEXT("SPELL DMG")};
  const FString Values[]={Number(S.Burst),S.RateLabel(),Accuracy(S),Number(S.Spells)};
  for(int J=0;J<4;++J){D.Text(Names[J],X+20+J*132,394,14,Soft);D.Text(Values[J],X+20+J*132,416,22,White);}
  D.Text(FString::Printf(TEXT("%.0f total    /    %d of %d rounds hit    /    %d spell casts"),S.Damage,S.Hits,S.Shots,S.Casts),X+20,455,15,Tint);
 }
 FString Compare=TEXT("Timing starts on fire, charge or cast. Swap builds in the armory or spellbook between runs.");
 if(Runs[0].Score.Done&&Runs[1].Score.Done){
  Compare=Runs[0].Setup.Same(Runs[1].Setup)?
    FString::Printf(TEXT("B minus A     /     %+.1f DPS      %+.0f first second      %+.0f spell damage"),Runs[1].Score.DisplayRate()-Runs[0].Score.DisplayRate(),Runs[1].Score.Burst-Runs[0].Score.Burst,Runs[1].Score.Spells-Runs[0].Score.Spells):
    FString(TEXT("Different lane settings. Match pattern and distance before comparing scores."));
 }
 D.Text(Compare,83,505,18,Mint);
 D.Text(TEXT("Accuracy counts one direct hit per round. Splash and spells add damage. Late impacts after 10s are excluded."),83,543,16,Soft);
 D.Text(TEXT("A / ENTER    Start fresh"),83,592,18,White);
 D.Text(TEXT("X    Switch A or B"),405,592,18,White);
 D.Text(TEXT("Y / R    Replay slot"),725,592,18,Runs[Slot].Score.Done?White:Soft);
 D.Text(TEXT("B / ESC    Resume"),1015,592,18,White);
 D.Text(TEXT("Combat controls     /     MENU · TAB    Armory      LT + UP · G    Spellbook      RIGHT · M    Range desk"),83,642,16,Soft);
}

void FProofRoom::DrawScore(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
 using namespace ProofUI;
 FGrid D(HUD,Canvas);
 if(Exercise.Enabled){Exercise.Score(*HUD,F,*Canvas);return;}
 const float X=30-D.X,Y=28-D.Y;
 const auto& S=Current;
 const auto Tint=Slot?Gold:Mint;
 D.Box(X,Y,300,206,Ink);D.Box(X,Y,4,206,Tint);
 D.Text(FString(Slot?TEXT("B    /    "):TEXT("A    /    "))+Lane(Setup),X+17,Y+12,18,Tint);
 D.Text(S.Done?TEXT("10 s COMPLETE"):!S.Started?TEXT("FIRE OR CAST TO BEGIN"):FString::Printf(TEXT("%.1f   /   10.0 s"),S.Elapsed),X+17,Y+41,17,White);
 D.Box(X+17,Y+69,264,4,Line);D.Box(X+17,Y+69,264*float(S.Elapsed/10.),4,Tint);
 D.Text(TEXT("FIRST 1s"),X+17,Y+85,14,Soft);
 D.Text(S.Done?TEXT("10s DPS"):TEXT("TOTAL"),X+162,Y+85,14,Soft);
 D.Text(Number(S.Burst),X+17,Y+105,24,White);
 D.Text(S.Done?S.RateLabel():Number(S.Damage),X+162,Y+105,24,White);
 D.Text(FString::Printf(TEXT("Direct   %d / %d   (%s)"),S.Hits,S.Shots,*Accuracy(S)),X+17,Y+147,17,White);
 D.Text(FString::Printf(TEXT("Spells    %d casts    /    %s dmg"),S.Casts,*Number(S.Spells)),X+17,Y+174,16,Soft);
 D.Box(X,Y+211,300,33,Ink);
 D.Text(S.Done?TEXT("RIGHT / M    Compare or reset"):TEXT("RIGHT / M    Range desk"),X+17,Y+218,16,Tint);
}
