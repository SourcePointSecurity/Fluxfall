#include "OperaTravel.h"
#include "Field.h"
#include "TheatrePlan.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "Components/CapsuleComponent.h"

namespace HouseCards
{
 const FLinearColor Ink(.005f,.009f,.023f),Panel(.015f,.027f,.051f),Selected(.054f,.060f,.113f),
   Cream(1.f,.958f,.87f),Mist(.625f,.72f,.84f),Rule(.09f,.144f,.197f),Gold(1,.73f,.28f),
   Mint(.22f,.965f,.81f),Rose(1,.39f,.55f),Iris(.737f,.65f,1.f);
 const FLinearColor Hue[]={Mint,Rose,Iris};
 const TCHAR* const Title[]={TEXT("Amber Tide"),TEXT("Velvet Squall"),TEXT("Moonlit Spire")};
 const TCHAR* const Bias[]={TEXT("Rapid fire"),TEXT("Scatter fire"),TEXT("Precision fire")};
 const TCHAR* const Guards[]={TEXT("Armored sentries and hovering scouts"),TEXT("Heavy guards, assassins and healers"),TEXT("Sappers, skirmishers and drones")};
 const TCHAR* const Medal[]={TEXT("Bronze"),TEXT("Silver"),TEXT("Gold"),TEXT("Pearl")};
 struct FPanel
 {
  AFluxHUD& H;UCanvas& C;float S,L,T;
  FPanel(AFluxHUD& HUD,UCanvas& Canvas,bool Pin=false):H(HUD),C(Canvas){
   S=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
   L=Pin?0:(C.SizeX-1280*S)*.5f;T=Pin?0:(C.SizeY-720*S)*.5f;
  }
  void Box(float X,float Y,float W,float Height,FLinearColor Tint){
   H.DrawRect(Tint,L+X*S,T+Y*S,W*S,Height*S);
  }
  void Fit(const FString& Text,float X,float Y,float Width,float Size,FLinearColor Tint,bool Center=false){
   const float Height=FMath::Min(Size,Width/(.56f*FMath::Max(1,Text.Len())));
   FluxText(&C,Text,L+X*S,T+(Y+.5f*(Size-Height))*S,Height*S,Tint,Center);
  }
  void Photo(float X,float Y,float W,float Ht){
   static TStrongObjectPtr<UTexture2D> View;
   static bool Tried=false;
   if(!Tried){
    Tried=true;
    const FString Name=FPaths::ProjectContentDir()/TEXT("Portraits/Departure6.png");
    if(FPaths::FileExists(Name))View.Reset(FImageUtils::ImportFileAsTexture2D(Name));
   }
   if(auto* Pic=View.Get())H.DrawTexture(Pic,L+X*S,T+Y*S,W*S,Ht*S,0,0,1,1);
   else Box(X,Y,W,Ht,Selected);
  }
 };
}

void FOperaTravel::Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace HouseCards;
 const auto& P=*F.P;
 const bool Resume=Playbill::Held(P);
 const int At=Checkpoint(P),Key=Show+Risk*3;
 const int Score=Playbill::Points(FMath::Max(0,At),Risk,P.OperaFound,P.OperaFast);
 const auto Dye=Hue[Show];
 FPanel D(HUD,C);
 HUD.DrawRect(Ink,0,0,float(C.SizeX),float(C.SizeY));
 D.Fit(TEXT("EXPEDITION       /       FOUR ACTS       /       THE PEARL QUAY"),54,27,718,16,Dye);
 D.Fit(Choosing?TEXT("Choose one weapon"):TEXT("The Flooded Theatre"),51,55,749,43,Cream);
 D.Fit(Choosing?FString::Printf(TEXT("%s    /    %d points"),Medal[Playbill::Band(Risk,Score)],Score):
  FString::Printf(TEXT("%s    /    %d wins"),Risk?TEXT("Veteran"):TEXT("Story"),Playbill::Clears(P,Key)),837,37,385,26,Risk?Rose:Gold);
 D.Fit(FString::Printf(TEXT("Personal best   %d      /      %d possible"),Playbill::Best(P,Key),Playbill::MaxScore(Risk)),838,79,388,18,Mist);
 D.Photo(54,125,534,218);
 D.Box(54,342,534,3,Dye);
 D.Box(54,345,534,218,Panel);
 D.Fit(Title[Show],74,361,302,29,Cream);
 D.Fit(Bias[Show],405,368,161,19,Dye);
 D.Fit(Choosing?TEXT("One selection only. Your other equipment is safe."):Guards[Show],75,407,492,19,Mist);
 if(Choosing){
  const auto Prize=Playbill::Preview(P,Pass,Pick);
  D.Fit(FString::Printf(TEXT("%d pearls     /     %d pace bonuses"),
   Playbill::Number(P.OperaFound),Playbill::Number(P.OperaFast)),75,444,489,19,Mint);
  D.Fit(FString::Printf(TEXT("+%d weapon XP      +%d alloy"),Prize.XP,Prize.Alloy),75,478,490,23,Gold);
  D.Fit(Prize.Prints?FString::Printf(TEXT("+%d insight for this weapon family"),Prize.Prints):
   TEXT("All insights learned. Extra 140 XP included."),75,521,490,18,Iris);
 }else{
  for(int I=0;I<3;++I){
   D.Box(75+165.f*I,450,159,38,I==Show?Selected:Ink);
   D.Fit(Title[I],154+165.f*I,461,146,16,I==Show?Dye:Mist,true);
   if(I==Show)D.Box(75+165.f*I,488,159,3,Dye);
  }
  D.Fit(!Unlocked(P)?TEXT("Opens at Expedition sector 5"):Resume?
    (At==4?FString(TEXT("Chest saved   /   Return for your reward")):FString::Printf(TEXT("Continue at %s   /   %d points"),TheatrePlan::Name(At),Score)):
    FString(TEXT("Four checkpoints   /   Finish at the Cathedral Stage")),75,517,487,19,Gold);
 }
 D.Fit(Choosing?TEXT("FINAL OFFERS"):TEXT("PICK ONE AFTER THE FINALE"),628,122,535,17,Dye);
 for(int I=0;I<3;++I){
  const float Y=160+137.f*I;
  const int Gun=Offer.Id[I];
  const bool Focus=Choosing&&Pick==I;
  D.Box(625,Y,599,125,Focus?Selected:Panel);
  D.Box(625,Y,Focus?6:3,125,Focus?Gold:Rule);
  if(Gun<0||Gun>=P.GunCount()||!P.Rolls.IsValidIndex(Gun)){
   D.Fit(TEXT("No eligible gear"),653,Y+46,543,22,Mist);continue;
  }
  const auto& W=P.Gun(Gun);
  const auto Prize=Choosing?Playbill::Preview(P,Pass,I):Playbill::FPrize{};
  const bool Owned=P.Owned.Contains(Gun);
  D.Fit(W.Name,652,Y+15,357,24,Cream);
  D.Fit(Owned?TEXT("UPGRADE"):TEXT("NEW WEAPON"),1043,Y+19,159,17,Owned?Gold:Mint);
  D.Fit(UFluxSave::WeaponBehavior(Gun),653,Y+51,543,17,Mist);
  const int Model=W.Model;
  if(Choosing){
   D.Fit(FString::Printf(TEXT("%s    /    %s"),Owned?P.RarityName(Gun):TEXT("New"),P.GradeText(Prize.Grade)),653,Y+85,307,18,P.GradeColor(Prize.Grade));
  }else D.Fit(I==2?TEXT("Current weapon"):I==1?TEXT("Featured style"):TEXT("Collection pick"),653,Y+85,302,18,Dye);
  const int Prints=P.OperaProof.IsValidIndex(Model)?P.OperaProof[Model]:0;
  D.Fit(FString::Printf(TEXT("Insight   %d / 3"),Prints),981,Y+86,143,16,Mist);
  for(int J=0;J<3;++J)D.Box(1131+J*22.f,Y+89,15,11,J<Prints?Iris:J<Prints+Prize.Prints?Gold:Rule);
 }
 D.Box(54,582,1170,52,Panel);
 const FString Tip=Notice>0?Text:Confirm?FString::Printf(TEXT("Keep %s?   Press A or Enter again to take it. B or Esc returns to selection."),*FString(P.Gun(Offer.Id[Pick]).Name)):
  Choosing?TEXT("Back out to find any missing pearls. Your three offers stay saved until you choose."):
  Risk?TEXT("Veteran adds more guards and timed blasts. Earn up to two family insights per clear."):
  TEXT("Find a pearl in each room for bonus score, XP and alloy. Every act also offers a pace bonus.");
 D.Fit(Tip,76,599,1127,19,Notice>0||Confirm?Gold:Cream);
 D.Fit(Confirm?TEXT("Review selection"):Choosing?TEXT("LEFT / RIGHT    Weapon"):Resume?TEXT("Saved route"):TEXT("LEFT / RIGHT    Route"),55,663,284,18,Mist);
 if(!Choosing&&!Resume)D.Fit(TEXT("X / R    Difficulty"),371,663,229,18,Playbill::Permit(P)?Iris:Mist);
 D.Fit(Choosing?(Confirm?TEXT("A / Enter    Confirm"):TEXT("A / Enter    Select")):Resume?TEXT("A / Enter    Resume"):TEXT("A / Enter    Deploy"),652,663,321,18,Mint);
 D.Fit(Choosing?TEXT("B / Esc    Back"):TEXT("B / Esc    Atlas"),1042,663,182,18,Cream);
}

FString FOperaTravel::Task(const AField& F)const
{
 if(Pin>=0)return TEXT("Find the pinned pearl");
 if(Passing)return TEXT("Cross the open gate");
 if(Pass.Stage==4)return TEXT("Hold LT / RMB at chest");
 if(House==3){
  if(Ready)return TEXT("Finish the chorus");
  for(const auto& B:F.Bots)if(B.Type==35&&B.HP>0&&B.CrownFight){
   const auto& Beat=B.CrownFight->Beat;
   if(Beat.Play==SummitDuel::EPlay::Open)return TEXT("Shoot the heart");
   if(Beat.Lit())return TEXT("Break gold batons");
   if(Beat.Live())return TEXT("Dodge the attack");
  }
  return TEXT("Watch the batons");
 }
 if(House==0&&!Ready)return TEXT("Clear the jetty");
 if(Knots>=Playbill::Knock(House))return TEXT("Defeat the last guards");
 return House==1?TEXT("Aim on the lit mirror"):TEXT("Shoot the green chime");
}

FString FOperaTravel::Progress()const
{
 if(Pass.Stage==4)return TEXT("SAVED CHEST");
 if(Passing)return FString::Printf(TEXT("ACT %d  /  COMPLETE"),House+1);
 if(House==3)return Hard()?TEXT("VETERAN FINALE"):TEXT("FINALE");
 return FString::Printf(TEXT("ACT %d  /  %d of %d     %d guards"),House+1,Knots,Playbill::Knock(House),
   FMath::Max(0,Playbill::Size(House,Pass.Hard)-Downed));
}

FString FOperaTravel::Direction(const AField& F)const
{
 const auto At=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 const bool Turn=Path.Legs.Num()>2;
 const auto Aim=Turn?Path.Legs[1]:Objective;
 const double Offset=FRotator::NormalizeAxis((Aim-At).Rotation().Yaw-F.GetControlRotation().Yaw);
 const double Metres=FVector::Dist2D(At,Aim)*.01;
 const TCHAR* Dir=Metres<1.65&&FMath::Abs(At.Z-Aim.Z)<120.?TEXT("Here"):FMath::Abs(Offset)>136?TEXT("Behind"):
   FMath::Abs(Offset)<19?TEXT("Ahead"):Offset>0?TEXT("Right"):TEXT("Left");
 const TCHAR* What=Turn?(Aim.Z>At.Z+124.?TEXT("Ramp up"):Aim.Z<At.Z-124.?TEXT("Ramp down"):TEXT("Turn")):
    Pin>=0?TEXT("Pearl"):Passing?TEXT("Gate"):Pass.Stage==4?TEXT("Chest"):House==3?TEXT("Stage"):
    (House==0&&!Ready)||Knots>=Playbill::Knock(House)?TEXT("Guard"):House==1?TEXT("Mirror"):TEXT("Chime");
 return FString::Printf(TEXT("%s   /   %s  %d m"),What,Dir,FMath::RoundToInt32(Metres));
}

void FOperaTravel::Guide(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace HouseCards;
 if(F.Dead||F.Clear)return;
 const auto* Site=TheatrePlan::Read(F.GetWorld());if(!Site)return;
 FPanel D(HUD,C,true);
 const auto& P=*F.P;
 const float Y=F.OutputCab.Applied.Compact?98.f:125.f;
 const auto Dye=Pin>=0?Gold:Hue[Show];
 const auto Floor=FLinearColor(.005f,.009f,.023f,.92f);
 D.Box(30,Y,274,139,Floor);D.Box(30,Y,3,139,Dye);
 D.Fit(Direction(F),47,Y+10,239,17,Mint);
 D.Fit(Task(F),47,Y+37,239,21,Cream);
 const int GoalTime=Playbill::Fast(House,Pass.Hard);
 const int Remain=FMath::Max(0,GoalTime-FMath::FloorToInt32(Clock));
 const float Fill=Hold>0?Hold/(Pass.Stage==4?.54f:.85f):Passing||Pass.Stage==4?1.f:
    FMath::Max(0.f,1-Clock/GoalTime);
 const FString Sub=Pin>=0?(Pin==2?FString(TEXT("Take the lower path")):FString(TheatrePlan::Name(Pin))):
  Passing?FString(TheatrePlan::Name(Pass.Stage)):Pass.Stage==4?FString(TEXT("Take one of three gifts")):
  Hold>0?FString(TEXT("Keep aiming")):Remain>0?FString::Printf(TEXT("%ds to earn pace bonus"),Remain):
  FString(TEXT("Keep going at your pace"));
 D.Fit(Sub,47,Y+66,239,17,Mist);
 D.Box(47,Y+93,234,4,Rule);
 if(Fill>0)D.Box(47,Y+93,234*FMath::Clamp(Fill,0.f,1.f),4,Hold>0?Gold:Dye);
 D.Fit(FString::Printf(TEXT("%d / 4 pearls    Right / M    Map"),Playbill::Number(P.OperaFound)),47,Y+107,239,16,Gold);
 if(Notice>0){
  const float L=C.SizeX/(2*D.S),T=C.SizeY/D.S-176;
  D.Box(L-321,T,642,37,Floor);
  D.Fit(Text,L,T+9,616,17,Gold,true);
 }
}

void FOperaTravel::Map(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace HouseCards;
 const auto* Site=TheatrePlan::Read(F.GetWorld());if(!Site)return;
 FPanel D(HUD,C);const auto& P=*F.P;
 const int Score=Playbill::Points(Pass.Stage,Pass.Hard,P.OperaFound,P.OperaFast);
 HUD.DrawRect(FLinearColor(.002f,.006f,.013f,.94f),0,0,float(C.SizeX),float(C.SizeY));
 D.Box(44,46,1192,628,Panel);D.Box(54,56,502,608,Ink);
 D.Fit(TEXT("THE FLOODED THEATRE       /       STAGE MAP"),78,84,450,17,Mint);
 D.Fit(Title[Show],76,117,449,38,Cream);
 D.Fit(FString::Printf(TEXT("%s     /     %d points    /    %d pearls"),Hard()?TEXT("Veteran"):TEXT("Story"),Score,Playbill::Number(P.OperaFound)),78,171,448,19,Gold);
 D.Fit(TEXT("ROOM"),118,223,196,15,Mist);
 D.Fit(TEXT("PEARL"),362,223,71,15,Mist);D.Fit(TEXT("PACE"),464,223,67,15,Mist);
 for(int I=0;I<4;++I){
  const float Y=250+41.f*I;
  const bool Found=(P.OperaFound&Playbill::Flag(I))!=0,Fast=(P.OperaFast&Playbill::Flag(I))!=0;
  D.Box(76,Y,456,36,I==Pin||((I==Pass.Stage||(Pass.Stage==4&&I==3))&&Pin<0)?Selected:Panel);
  D.Fit(FString::FromInt(I+1),88,Y+9,28,17,I<=Pass.Stage?Gold:Mist);
  D.Fit(TheatrePlan::Name(I),117,Y+8,234,19,I<=Pass.Stage?Cream:Mist);
  D.Fit(Found?TEXT("+430"):I>Pass.Stage?TEXT("Locked"):Pin==I?TEXT("Pin"):TEXT("Open"),363,Y+9,79,17,Found?Mint:Pin==I?Gold:Mist);
  D.Fit(Fast?TEXT("+210"):I<Pass.Stage?TEXT("-"):FString::Printf(TEXT("%ds"),Playbill::Fast(I,Pass.Hard)),464,Y+9,63,17,Fast?Mint:Mist);
 }
 D.Fit(Pin>=0?TEXT("Pearl pinned   /   Follow the gold line"):Task(F),76,437,454,20,Cream);
 D.Fit(Pin==2?TEXT("Use the lower passage under the Fly Gallery."):Direction(F),76,469,454,17,Gold);
 D.Fit(TEXT("LB / RB     or     Q / E       Pin pearl or objective"),77,517,451,18,Mint);
 D.Fit(Pass.Stage==4?TEXT("Your unclaimed chest stays here if you leave."):
  TEXT("Leaving saves pearls and restarts this act."),77,555,451,17,Mist);
 D.Box(78,592,451,1,Rule);
 D.Fit(TEXT("B / M    Close"),79,612,163,18,Cream);
 D.Fit(TEXT("Y / F    Return to junction"),266,612,254,18,Gold);

 const float A=897,M=360,Scale=548.f/(FluxWorldHalf*2.f);
 const FLinearColor Tile[4]={{.14f,.22f,.31f},Mist,{.026f,.14f,.19f},{.10f,.09f,.17f}};
 D.Box(A-274,M-274,548,548,FLinearColor(.014f,.022f,.049f));
 auto X=[&](FVector At){return A+float(At.Y)*Scale;};
 auto Y=[&](FVector At){return M-float(At.X)*Scale;};
 auto Line=[&](FVector Start,FVector End,FLinearColor Tint,float Thick){
  HUD.DrawLine(D.L+X(Start)*D.S,D.T+Y(Start)*D.S,D.L+X(End)*D.S,D.T+Y(End)*D.S,Tint,FMath::Max(1.f,Thick*D.S));
 };
 for(int Layer=0;Layer<2;++Layer)for(const auto& R:FluxMap(F.GetWorld())){
  if((R.Kind<2)!=bool(Layer)||int32(R.Kind)>3)continue;
  D.Box(X(R.Center)-float(R.Half.Y)*Scale,Y(R.Center)-float(R.Half.X)*Scale,
    FMath::Max(1.f,float(2*R.Half.Y)*Scale),FMath::Max(1.f,float(2*R.Half.X)*Scale),Tile[R.Kind]);
 }
 for(int I=0;I<3;++I){
  const auto Axis=I==1?FVector(520,0,0):FVector(0,520,0);
  Line(Site->Gate[I]+Axis,Site->Gate[I]-Axis,I<Pass.Stage?Mint:Rose,3);
 }
 for(int I=1;I<Path.Legs.Num();++I){
  Line(Path.Legs[I-1],Path.Legs[I],Ink,4);
  Line(Path.Legs[I-1],Path.Legs[I],Gold,1.7f);
 }
 for(int I=0;I<4;++I){
  if(I>Pass.Stage)continue;
  const auto At=Site->Secret[I];
  const auto Tint=P.OperaFound&Playbill::Flag(I)?Mint:Pin==I?Gold:Iris;
  for(int S:{-1,1})for(int V:{-1,1})Line(At+FVector(0,265*S,0),At+FVector(265*V,0,0),Tint,2);
 }
 for(const auto& B:F.Bots)if(B.HP>0&&!B.Cloaked){
  const int R=B.Boss()?6:4;
  D.Box(X(B.Pos)-R,Y(B.Pos)-R,2*R,2*R,Rose);
 }
 D.Box(X(Objective)-5,Y(Objective)-5,10,10,Gold);
 const FVector Here=F.GetActorLocation(),Forward=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
 const auto Side=FVector(-Forward.Y,Forward.X,0);
 for(int Sign:{-1,1}){
  Line(Here+Forward*304.,Here-Forward*159.+Side*(Sign*176.),Ink,6.f);
  Line(Here+Forward*304.,Here-Forward*159.+Side*(Sign*176.),Cream,3.f);
 }
 D.Fit(TEXT("PLUM    Pearl           GREEN    Found           GOLD    Target"),622,638,551,16,Mist);
}

void FOperaTravel::Results(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace HouseCards;
 FPanel D(HUD,C);
 if(Collected){
  D.Box(186,211,908,291,Ink);D.Box(186,211,908,4,Gold);
  D.Fit(FString::Printf(TEXT("%s    /    %s    /    %d points%s"),Title[Show],Medal[Paid.Rank],Paid.Score,Paid.Record?TEXT("    PERSONAL BEST"):TEXT("")),640,241,855,22,Gold,true);
  D.Fit(F.P->Gun(Paid.Id).Name,640,288,838,40,Cream,true);
  D.Fit(FString::Printf(TEXT("%s   /   %s"),F.P->RarityName(Paid.Id),Paid.Owned?TEXT("Upgraded"):TEXT("New weapon")),640,346,843,22,F.P->LootColor(Paid.Id),true);
  D.Fit(FString::Printf(TEXT("+%d weapon XP      +%d alloy      +%d family insight"),Paid.XP,Paid.Alloy,Paid.Prints),640,396,850,21,Mint,true);
  D.Fit(F.SaveFail?TEXT("Save failed. Retry from the junction before quitting."):TEXT("Returning to the expedition junction"),640,452,848,18,F.SaveFail?Rose:Mist,true);
  return;
 }
 D.Box(180,270,920,178,Ink);D.Box(180,270,920,3,Mint);
 D.Fit(F.Dead?TEXT("RESTARTING THE ACT"):TEXT("RETURNING TO THE JUNCTION"),640,296,870,32,Cream,true);
 D.Fit(F.SaveFail?TEXT("Save failed. Keep playing to retry the write."):Pass.Stage==4?
   TEXT("Your chest is waiting."):TEXT("Your pearls and completed acts carry over."),640,351,870,20,F.SaveFail?Rose:Mint,true);
 if(F.Dead)D.Fit(TEXT("B / Esc     Return to junction instead"),640,395,870,18,Gold,true);
}
