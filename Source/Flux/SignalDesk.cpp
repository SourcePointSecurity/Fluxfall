#include "Lightkeeper.h"
#include "Field.h"
#include "Type.h"
#include "SignalPlan.h"
#include "Engine/Canvas.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"

namespace SignalDesk
{
 const FLinearColor Ink(.003f,.008f,.016f),Card(.012f,.027f,.046f),Selected(.024f,.052f,.074f),
  White(.94f,.98f,1),Faint(.55f,.69f,.77f),Grid(.07f,.16f,.20f),Gold(1,.70f,.25f),Mint(.23f,.99f,.83f);
 const FLinearColor Tone[3]={{1.f,.52f,.31f},{.2f,.98f,.84f},{.45f,.72f,1.f}};
 static const TCHAR* Deck(int I){
  return I==0?TEXT("Tide Garden"):I==1?TEXT("Windward Cloister"):I==2?TEXT("Lantern Crown"):TEXT("Palinor");
 }
 static const TCHAR* Note(int I){
  return I==0?TEXT("Bell"):I==1?TEXT("Needle"):I==2?TEXT("Wings"):TEXT("Done");
 }
 static UTexture2D* Portrait(int I){
  static TStrongObjectPtr<UTexture2D> Plates[3];
  static bool Tried[3]{};
  if(!BeaconBook::Valid(I))return nullptr;
  if(!Tried[I]){
   Tried[I]=true;
   const FString File=FPaths::ProjectContentDir()/FString::Printf(TEXT("Portraits/Beacon%d.png"),BeaconBook::Id(I));
   if(FPaths::FileExists(File))Plates[I].Reset(FImageUtils::ImportFileAsTexture2D(File));
  }
  return Plates[I].Get();
 }
 struct FSheet
 {
  AFluxHUD& H;UCanvas& C;float S,L,T;
  FSheet(AFluxHUD& HUD,UCanvas& Canvas,bool Pin=false):H(HUD),C(Canvas){
   S=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
   L=Pin?0:(C.SizeX-1280*S)*.5f;T=Pin?0:(C.SizeY-720*S)*.5f;
  }
  void Box(float X,float Y,float W,float Height,FLinearColor Tint){H.DrawRect(Tint,L+X*S,T+Y*S,W*S,Height*S);}
  void Line(float X,float Y,float A,float B,FLinearColor Tint,float Size=2.f){
   H.DrawLine(L+X*S,T+Y*S,L+A*S,T+B*S,Tint,FMath::Max(1.f,Size*S));
  }
  void Label(const FString& Text,float X,float Y,float Size,FLinearColor Tint,bool Center=false){
   FluxText(&C,Text,L+X*S,T+Y*S,Size*S,Tint,Center);
  }
  void Fit(const FString& Text,float X,float Y,float W,float Size,FLinearColor Tint,bool Center=false){
   const float Ht=FMath::Min(Size,W/(.545f*FMath::Max(1,Text.Len())));
   Label(Text,X,Y+.5f*(Size-Ht),Ht,Tint,Center);
  }
  void Plate(int I,float X,float Y,float W,float Height){
   if(auto* Image=Portrait(I)){
    const float Scale=FMath::Min(W/FMath::Max(Image->GetSizeX(),1),Height/FMath::Max(Image->GetSizeY(),1));
    const float A=Image->GetSizeX()*Scale,B=Image->GetSizeY()*Scale;
    H.DrawTexture(Image,L+(X+(W-A)*.5f)*S,T+(Y+(Height-B)*.5f)*S,A*S,B*S,0,0,1,1);
   }
  }
  void Rune(int I,float X,float Y,FLinearColor Tint){
   auto P=[&](float A,float B,float D,float E){Line(X+A,Y+B,X+D,Y+E,Tint,2.3f);};
   if(I==0){
    P(-8,5,-5,-6);P(-5,-6,0,-9);P(0,-9,5,-6);P(5,-6,8,5);P(8,5,-8,5);P(-2,8,2,8);
   }else if(I==1){
    P(-5,1,5,-9);P(5,-9,4,-1);P(4,-1,-5,9);P(-5,9,-5,1);P(-4,2,4,-2);
   }else{
    P(-10,-7,-2,-2);P(-10,-7,-7,2);P(-7,2,0,8);P(0,8,7,2);P(7,2,10,-7);P(10,-7,2,-2);
   }
  }
 };
}

void FLightkeeper::Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace SignalDesk;
 const auto& P=*F.P;
 const FLinearColor Accent=Tone[Selection];
 const bool Locked=P.ReadOnly()||!BeaconBook::Available(P.JourneyId,P.Wave);
 const bool Resume=BeaconBook::ValidTrip(P);
 const bool Own=BeaconBook::Has(P,Selection);
 FSheet D(HUD,C);
 HUD.DrawRect(Ink,0,0,float(C.SizeX),float(C.SizeY));
 D.Box(0,0,1280,4,Accent);
 D.Label(TEXT("EXPEDITION      /      SECRET VOYAGE"),44,20,16,Gold);
 D.Label(TEXT("The Last Signal"),42,40,42,White);
 D.Label(TEXT("Silence the bells and bring one weapon frame home."),415,55,20,Faint);
 D.Box(1036,33,199,40,Grade?Gold:Mint);
 D.Label(Grade?TEXT("VETERAN"):TEXT("STANDARD"),1135,42,19,Ink,true);
 static const TCHAR* Triggers[]={TEXT("Tap again while pumping, then hit."),TEXT("Hit, aim as you cycle, then hit again."),TEXT("Land both shots in one burst.")};
 static const TCHAR* Gifts[]={TEXT("Stagger nearby lesser foes."),TEXT("Refresh your dash."),TEXT("Restore mana and hasten spell 1.")};
 static const TCHAR* Specs[]={TEXT("4.1 m radius    /    5s recovery"),TEXT("7s recovery"),TEXT("+12 mana    /    1s faster    /    5s recovery")};
 static const TCHAR* GoldSpecs[]={TEXT("5.2 m radius    /    4s recovery"),TEXT("5s recovery"),TEXT("+18 mana    /    1.5s faster    /    4s recovery")};
 for(int I=0;I<3;++I){
  const int Id=BeaconBook::Id(I);
  const bool Pick=I==Selection,Installed=BeaconBook::Worn(P,Id),Prime=BeaconBook::Mastered(P,I);
  const int Runs=BeaconBook::Wins(P,I);
  const float X=44+403*I;
  const auto Hue=Tone[I];
  D.Box(X,104,385,364,Pick?Hue:Grid);
  D.Box(X+2,Pick?110:106,381,Pick?356:360,Pick?Selected:Card);
  D.Rune(I,X+29,135,Hue);
  D.Label(BeaconBook::ClassName(I),X+51,125,17,Faint);
  D.Label(Resume&&P.BeaconPick==I+1?TEXT("SAVED"):Installed?TEXT("FITTED"):Runs?TEXT("OWNED"):TEXT("HUNT"),X+329,125,16,Hue,true);
  D.Plate(I,X+20,148,345,132);
  D.Label(BeaconBook::Name(I),X+20,283,31,White);
  D.Label(Prime?TEXT("MASTERED"):FString::Printf(TEXT("Wins   %d"),Runs),X+314,295,16,Prime?Gold:Faint,true);
  D.Fit(P.Gun(Id).Name,X+22,321,341,17,Faint);
  D.Box(X+20,350,345,1,Grid);
  D.Fit(Triggers[I],X+20,365,346,19,White);
  D.Fit(Gifts[I],X+20,393,345,20,Hue);
  D.Fit(Prime?GoldSpecs[I]:Specs[I],X+20,431,346,17,Faint);
 }
 D.Box(44,483,1192,106,Card);
 D.Box(44,483,4,106,Accent);
 const bool Drop=Resume&&P.BeaconRisk&&!Grade;
 const FString Start=P.ReadOnly()?FString(TEXT("Read only. You can inspect the voyage while changes are disabled.")):Locked?FString(TEXT("Finish your first Keep to unlock this route at Sector 5.")):
  Confirm?FString::Printf(TEXT("%s   /   %s   /   %s"),Resume?TEXT("Resume"):TEXT("Take voyage"),BeaconBook::Name(Selection),Grade?TEXT("Veteran"):TEXT("Standard")):
  Resume?FString::Printf(TEXT("Saved at %s     /     %s     /     %d of 3 charts"),Deck(P.BeaconStep),BeaconBook::Name(P.BeaconPick-1),BeaconBook::Bits(P.BeaconSecrets)):
  FString(TEXT("Three resonators. One keeper. Every floor saves your place."));
 D.Fit(Notice>0?Message:Start,65,497,1146,22,Notice>0?Gold:White);
 D.Fit(Drop?TEXT("Switching to Standard keeps your floor and charts. Veteran requires a new voyage."):
   Grade?TEXT("Veteran adds guards and shorter sweeps. Win to master the frame and earn Aurora quality."):
   TEXT("Find all three hidden charts to master the frame and earn Aurora quality. Six wins also guarantee Aurora."),65,531,1146,18,Faint);
 D.Fit(TEXT("Your sector stays open. A frame upgrades the listed weapon in place. Existing levels, rolls and pins stay with it."),65,557,1144,17,Faint);
 D.Label(TEXT("Left / Right     Select"),46,604,18,Faint);
 D.Label(P.BeaconIssued?TEXT("Y / F     Difficulty"):TEXT("Veteran opens after a win"),337,604,18,Faint);
 D.Label(P.ReadOnly()?TEXT("Frame changes disabled"):Own?(BeaconBook::Worn(P,BeaconBook::Id(Selection))?TEXT("X / R     Revert to base gun"):TEXT("X / R     Fit frame + perk")):TEXT("Your first frame fits automatically"),752,604,18,Faint);
 D.Box(44,640,735,50,Locked?Grid:Accent);
 D.Label(P.ReadOnly()?TEXT("Read only"):Locked?TEXT("Unlocks at Sector 5"):Confirm?TEXT("A / Enter     Confirm and depart"):TEXT("A / Enter     Review voyage"),411,653,21,Locked?Faint:Ink,true);
 D.Label(Confirm?TEXT("B / Esc     Cancel"):TEXT("B / Esc     Route atlas"),1178-95,653,20,White,true);
}

FString FLightkeeper::Task()const
{
 if(Won)return TEXT("Voyage complete");
 if(Ticket.Stage==3)return Secured?TEXT("Collect the frame"):TEXT("Silence the keeper");
 if(!Arrived)return FString(TEXT("Reach "))+SignalDesk::Deck(Ticket.Stage);
 if(Secured<SignalRiddle::Forces(Ticket.Stage,Hard()))return TEXT("Clear the sentries");
 if(!Puzzle.Live())return TEXT("Signal received");
 return FString::Printf(TEXT("Shoot   /   %s"),SignalDesk::Note(Puzzle.Target()));
}

FString FLightkeeper::Progress()const
{
 if(Won)return TEXT("Frame collected");
 if(Ticket.Stage==3)return Secured?TEXT("Step into the light"):TEXT("Break both bells");
 if(!Arrived)return TEXT("Follow brass arrows");
 if(Secured<SignalRiddle::Forces(Ticket.Stage,Hard()))
  return FString::Printf(TEXT("Sentries    %d / %d"),Secured,SignalRiddle::Forces(Ticket.Stage,Hard()));
 return FString::Printf(TEXT("Notes    %d / %d"),Puzzle.Cursor,Puzzle.Size);
}

FString FLightkeeper::Direction(const AField& F)const
{
 if(Won)return TEXT("Returning to junction");
 const auto* Site=SignalPlan::Read(F.GetWorld());
 if(!Site||!Active())return TEXT("Signal lost");
 const auto At=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 auto Target=Ticket.Stage==3?(Secured?Site->Escape:Site->Boss):Site->Goal[Ticket.Stage];
 const TCHAR* Name=Ticket.Stage==3?(Secured?TEXT("Cache"):TEXT("Keeper")):TEXT("Receiver");
 const FVector Destination=Target;
 double Best=1.e18;
 if(FMath::Abs(Destination.Z-At.Z)>90.){
  const bool Ascend=Destination.Z>At.Z;
  for(const auto& R:Site->Ramps){
   if(R.High.Z<At.Z-54.||R.Low.Z>At.Z+54.)continue;
   const FVector From=Ascend?R.Low:R.High,To=Ascend?R.High:R.Low;
   if(Ascend?(To.Z>Destination.Z+54.||To.Z<At.Z+55.):(To.Z<Destination.Z-54.||To.Z>At.Z-55.))continue;
   const FVector Along=(To-From).GetSafeNormal2D();
   const double U=FMath::Clamp((At-From)|Along,0.,2048.);
   const FVector Foot=From+(To-From)*(U/2048.);
   const bool OnRamp=FVector::Dist2D(Foot,At)<414.&&FMath::Abs(At.Z-Foot.Z)<85.;
   const double Score=(OnRamp?-8192.:FVector::Dist2D(At,From))+.26*FVector::Dist2D(To,Destination);
   if(Score>=Best)continue;
   Target=OnRamp?To:From;
   Best=Score;Name=Ascend?TEXT("Ramp up"):TEXT("Ramp down");
  }
 }
 const double Range=FVector::Dist2D(At,Target);
 const float Turn=FRotator::NormalizeAxis(float((Target-At).Rotation().Yaw-F.GetControlRotation().Yaw));
 const TCHAR* Dir=Range<150?TEXT("Here"):FMath::Abs(Turn)>134?TEXT("Behind"):FMath::Abs(Turn)<22?TEXT("Ahead"):Turn>0?TEXT("Right"):TEXT("Left");
 return FString::Printf(TEXT("%s    /    %s   %d m"),Name,Dir,FMath::RoundToInt32(Range/100.));
}

void FLightkeeper::Guide(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace SignalDesk;
 if(F.Clear||F.Dead)return;
 FSheet D(HUD,C,true);
 const float Y=F.OutputCab.Applied.Compact?98.f:125.f;
 D.Box(30,Y,266,133,FLinearColor(.004f,.013f,.023f,.94f));
 D.Box(30,Y,3,133,Tone[Ticket.Frame]);
 D.Fit(Direction(F),47,Y+8,232,17,Mint);
 const bool Tune=Puzzle.Live()&&Arrived&&Secured==SignalRiddle::Forces(Ticket.Stage,Hard());
 if(Tune){
  for(int I=0;I<Puzzle.Size;++I){
   const float X=48+I*46;
   if(I==Puzzle.Cursor)D.Box(X,Y+40,39,32,Puzzle.Listening()?Tone[Puzzle.Target()]:Faint);
   D.Rune(Puzzle.Code[I],X+19,Y+56,I==Puzzle.Cursor?Ink:I<Puzzle.Cursor?Mint:Faint);
  }
  if(Ticket.Stage>0){
   D.Box(48,Y+83,226,7,Grid);
   D.Box(48,Y+83,226*Puzzle.Duration()/Puzzle.Period(),7,Mint);
   D.Box(48+224*Puzzle.Clock/Puzzle.Period(),Y+80,3,13,White);
  }
  D.Fit(Ticket.Stage==0?TEXT("Shoot the marked symbol"):Puzzle.Listening()?TEXT("FIRE NOW"):TEXT("Wait for the green sweep"),47,Y+100,232,17,Puzzle.Listening()?Gold:Faint);
 }else{
  const TCHAR* Lead=Arrived?TEXT("Defend the landing"):TEXT("Use the marked ramp");
  const TCHAR* Advice=TEXT("Right / M    Floor map");
  if(Ticket.Stage==3){
   Lead=Secured?TEXT("Reach the marked chest"):TEXT("The keeper is rising");
   if(!Secured)for(const auto& B:F.Bots)if(B.CrownFight&&B.CrownFight->Keeper){
    const auto& Beat=B.CrownFight->Beat;
    using E=SummitDuel::EPlay;
    if(Beat.Play==E::Roam&&B.CrownFight->Foyer)Lead=TEXT("Get within 11 m in view");
    else if(Beat.Play==E::Open)Lead=TEXT("Fire into the core");
    else if(Beat.Play==E::Tell)Lead=Beat.Broken==3?TEXT("Wave interrupted"):TEXT("Shoot the lit bells");
    else if(Beat.Play==E::Cast)Lead=Beat.Stage==0?TEXT("Step through the gap"):Beat.Stage==1?TEXT("Jump the wave"):TEXT("Step between bands");
    else Lead=TEXT("Watch the bells");
    Advice=Beat.Play==E::Open?TEXT("Extra damage while open"):TEXT("Safe outside 9 m");
    break;
   }
  }
  D.Fit(Lead,47,Y+42,230,18,White);
  const FString Wake=F.Trek.Wake.Status(F,F.Bots.Num());
  D.Fit(Wake.IsEmpty()?FString(Advice):Wake,47,Y+68,229,16,Faint);
  D.Fit(FString::Printf(TEXT("Charts   %d / 3    /    %s"),BeaconBook::Bits(F.P->BeaconSecrets),BeaconBook::Name(Ticket.Frame)),47,Y+98,232,17,Gold);
 }
 if(Notice>0){
  D.Box(30,Y+136,266,46,Card);
  const int Split=Message.Len()>29?Message.Find(TEXT(" "),ESearchCase::CaseSensitive,ESearchDir::FromStart,Message.Len()/2-5):INDEX_NONE;
  if(Split>0){
   D.Fit(Message.Left(Split),44,Y+141,238,15,Gold);
   D.Fit(Message.Mid(Split+1),44,Y+161,238,15,Gold);
  }else D.Fit(Message,44,Y+149,238,17,Gold);
 }
}

void FLightkeeper::Map(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace SignalDesk;
 const auto* Site=SignalPlan::Read(F.GetWorld());
 FSheet D(HUD,C);
 HUD.DrawRect(Ink,0,0,C.SizeX,C.SizeY);
 D.Label(TEXT("EXPEDITION    /    BEACON REACH"),45,27,16,Mint);
 D.Label(TEXT("The Last Signal"),43,46,39,White);
 D.Label(Grade||Hard()?TEXT("VETERAN"):TEXT("STANDARD"),43,115,19,Gold);
 D.Label(Task(),43,149,27,White);
 D.Label(Direction(F),44,185,20,Mint);
 D.Label(FString::Printf(TEXT("Objective floor    /    %s"),Deck(FMath::Min(Ticket.Stage,2))),44,220,17,Faint);
 D.Label(TEXT("CHARTS    /    OPTIONAL"),44,269,17,Faint);
 static const TCHAR* Clues[]={TEXT("Search the broken cutter."),TEXT("Listen behind the chimes."),TEXT("Look under the chart table.")};
 for(int I=0;I<3;++I){
  const bool Found=(F.P->BeaconSecrets&(1<<I))!=0;
  D.Box(44,308+I*71,5,51,Found?Mint:Grid);
  D.Label(Deck(I),66,310+I*71,18,Found?Mint:White);
  D.Label(Found?TEXT("Recovered"):Clues[I],66,335+I*71,17,Faint);
 }
 D.Label(TEXT("All three master your weapon frame."),44,537,17,Gold);
 D.Label(TEXT("Y / F     Save floor and return to junction"),44,632,19,White);
 D.Label(TEXT("B / Esc    Close map"),44,666,18,Mint);
 if(!Site)return;
 D.Box(500,32,730,622,Card);
 for(int J=1;J<13;++J)D.Line(540+J*46,55,540+J*46,627,Selected,1);
 for(int J=1;J<13;++J)D.Line(521,53+J*45,1208,53+J*45,Selected,1);
 constexpr float S=.038f;
 auto X=[](FVector V){return 835.f+.038f*float(V.Y);};
 auto Y=[](FVector V){return 449.f-.038f*float(V.X);};
 D.Box(606,285,458,339,FLinearColor(.015f,.053f,.068f));
 D.Label(TEXT("N"),1181,51,18,Faint,true);
 for(const auto& At:Site->Tiles)
  D.Box(X(At)-512*S,Y(At)-512*S,1024*S-1,1024*S-1,At.Z>900?FLinearColor(.068f,.15f,.22f):FLinearColor(.033f,.095f,.14f));
 for(const auto& Ramp:Site->Ramps){
  D.Line(X(Ramp.Low),Y(Ramp.Low),X(Ramp.High),Y(Ramp.High),Gold,5);
  D.Box(X(Ramp.High)-5,Y(Ramp.High)-5,10,10,Gold);
 }
 for(int I=0;I<3;++I){
  const auto& At=Site->Goal[I];
  const FLinearColor Dot=I<Ticket.Stage?Mint:I==Ticket.Stage?Gold:Faint;
  D.Box(X(At)-12,Y(At)-12,24,24,Dot);
  D.Label(FString::FromInt(I+1),X(At),Y(At)-10,17,Ink,true);
  D.Label(Deck(I),1072,Y(At)-9,16,Dot);
  const auto& Hide=Site->Secret[I];
  if(F.P->BeaconSecrets&(1<<I))D.Rune(1,X(Hide),Y(Hide),Mint);
 }
 if(Ticket.Stage==3){
  D.Rune(0,X(Site->Boss),Y(Site->Boss),Gold);
  if(Secured)D.Box(X(Site->Escape)-10,Y(Site->Escape)-10,20,20,Mint);
 }
 for(const auto& B:F.Bots)D.Box(X(B.Pos)-4,Y(B.Pos)-4,8,8,FLinearColor(1,.14f,.17f));
 auto Me=F.GetActorLocation();
 Me.X=FMath::Clamp(Me.X,-4590.,10260.);Me.Y=FMath::Clamp(Me.Y,-6820.,6820.);
 const auto Facing=F.GetControlRotation().Vector().GetSafeNormal2D();
 auto Tip=Me+Facing*300.;
 D.Box(X(Me)-6,Y(Me)-6,12,12,White);
 D.Line(X(Me),Y(Me),X(Tip),Y(Tip),White,4);
 D.Label(TEXT("You"),520,668,16,White);D.Label(TEXT("Ramp"),612,668,16,Gold);
 D.Label(TEXT("Threat"),727,668,16,FLinearColor(1,.27f,.29f));
 D.Label(TEXT("Secured"),845,668,16,Mint);
 D.Label(TEXT("Numbers mark receivers"),985,668,16,Faint);
}

void FLightkeeper::Results(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace SignalDesk;
 FSheet D(HUD,C);
 D.Box(129,225,1022,272,Ink);
 D.Box(129,225,1022,5,Won?Mint:Gold);
 if(!Won){
  D.Label(Unbound?TEXT("SIGNAL LOST"):TEXT("REDEPLOYING"),640,266,36,Gold,true);
  D.Label(Unbound?TEXT("Returning to Expedition"):FString::Printf(TEXT("Checkpoint   /   %s"),Deck(Ticket.Stage)),640,334,25,White,true);
  D.Label(TEXT("Gear, XP and charts retained"),640,377,20,Faint,true);
  if(!Unbound&&F.Wait<2.25f)D.Label(TEXT("B / Esc   Return to junction instead"),640,436,19,Mint,true);
  return;
 }
 D.Plate(Ticket.Frame,155,260,354,190);
 D.Label(Reward.NewRank?TEXT("FRAME MASTERED"):Reward.NewFrame?TEXT("FRAME UNLOCKED"):TEXT("WEAPON IMPROVED"),550,250,18,Mint);
 D.Label(BeaconBook::Name(Ticket.Frame),548,278,39,Tone[Ticket.Frame]);
 D.Fit(FString::Printf(TEXT("%s    /    %s"),F.P->Gun(Reward.Gun).Name,F.P->RarityName(Reward.Gun)),550,332,567,22,White);
 D.Fit(FString::Printf(TEXT("%d / 3 charts     +%d weapon XP     +%d Alloy"),Reward.Windows,Reward.WeaponXP,Reward.Alloy),550,370,552,19,Gold);
 D.Label(Reward.Perfected?TEXT("Each equipped spell also earned 110 XP."):TEXT("Win on Veteran or bring all three charts to master it."),550,407,17,Faint);
 D.Label(F.SaveFail?TEXT("Save failed. Rewards are in memory only."):TEXT("Returning to your junction"),550,449,17,F.SaveFail?Gold:Mint);
}
