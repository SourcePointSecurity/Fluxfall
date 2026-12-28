#include "PassageTravel.h"
#include "Field.h"
#include "PassagePlan.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "Components/CapsuleComponent.h"

namespace TravelCards
{
 const FLinearColor Ink(.005f,.009f,.023f),Panel(.015f,.027f,.051f),Selected(.054f,.060f,.113f),
   Cream(1.f,.958f,.87f),Mist(.625f,.72f,.84f),Rule(.09f,.144f,.197f),Gold(1,.73f,.28f),
   Mint(.22f,.965f,.81f),Rose(1,.39f,.55f),Iris(.737f,.65f,1.f);
 const FLinearColor Hue[]={Mint,Gold,Iris};
 const TCHAR* const CutNames[]={TEXT("Upper cable"),TEXT("Freight yard"),TEXT("Crossover"),
   TEXT("West dig"),TEXT("East arm"),TEXT("Twin gullies"),TEXT("Midnight row"),TEXT("Overpass"),TEXT("Backwater")};
 const TCHAR* const Styles[]={TEXT("Lift Lines"),TEXT("Sun Clock"),TEXT("Rain Wire")};
 const TCHAR* const MainAction[]={TEXT("Dash through the last two relays or stand and aim."),
   TEXT("Follow the line and shoot three lenses in order."),TEXT("Cast on the last two relays or stand and aim.")};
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
  void Photo(int Key,float X,float Y,float W,float Ht){
   if(Key<0||Key>=27)return;
   static TStrongObjectPtr<UTexture2D> View[27];
   static bool Tried[27]={};
   if(!Tried[Key]){
    Tried[Key]=true;
    const FString File=Key<3?FString::Printf(TEXT("Portraits/Passage%d.png"),Key):
                             FString::Printf(TEXT("Portraits/Inlay%d.png"),Key-3);
    const FString Name=FPaths::ProjectContentDir()/File;
    if(FPaths::FileExists(Name))View[Key].Reset(FImageUtils::ImportFileAsTexture2D(Name));
   }
   if(auto* Pic=View[Key].Get())H.DrawTexture(Pic,L+X*S,T+Y*S,W*S,Ht*S,0,0,1,1);
   else Box(X,Y,W,Ht,Selected);
  }
 };
}

void FPassageTravel::Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace TravelCards;
 const auto& P=*F.P;FPanel D(HUD,C);
 if(!PassageBook::Map(Cut)||!PassageBook::Place(Area))return;
 const auto Saved=PassageBook::Read(P);
 const bool Resume=Saved.Room>0;
 const auto Gift=Choosing?PassageBook::Quote(P,Ticket):PassageBook::FPrize{};
 const int Target=Choosing?Gift.Part:Focus;
 const auto Color=Hue[Area];
 const int Best=PassageBook::Best(P,Cut);
 const bool Locked=!PassageBook::Eligible(P);
 const int Won=PassageBook::Wins(P,Area),Golds=PassageBook::Gold(P,Area);
 const int Bag=PassageBook::Bag(P);
 int N=0;
 for(int I=0;I<24;++I)if(PassageBook::Known(Bag,I))++N;
 const int Chain=PassageBook::Chain(P);
 const bool Tour=(Chain|(1<<Area))==7;
 HUD.DrawRect(Ink,0,0,float(C.SizeX),float(C.SizeY));
 D.Fit(Choosing?TEXT("PASSAGES      /      CLAIM YOUR ORDER"):TEXT("EXPEDITION      /      PASSAGES"),44,27,583,20,Color);
 D.Fit(FString::Printf(TEXT("%d / 24    INLAYS"),N),742,29,178,17,Mist);
 D.Fit(FString::Printf(TEXT("%d / 3    TOUR     +300 XP    +75 ALLOY"),PassageBook::Bits(Chain)),928,29,315,17,Gold);
 for(int I=0;I<3;++I){
  const float X=42+403.f*I;
  const bool This=I==Area;
  D.Box(X,72,390,56,This?Selected:Panel);
  D.Box(X,125,390,3,This?Hue[I]:Rule);
  D.Fit(Name(I),X+16,87,275,23,This?Cream:Mist);
  D.Fit(Chain&1<<I?TEXT("STAMPED"):This?TEXT("NEXT"):TEXT(""),X+298,91,81,15,Hue[I]);
 }
 D.Box(42,149,616,437,Panel);
 D.Photo(Area,42,149,616,346.5f);
 D.Box(42,398,616,98,FLinearColor(.002f,.008f,.017f,.87f));
 D.Fit(Name(Area),64,411,404,33,Cream);
 D.Fit(FString::Printf(TEXT("%s    /    %s"),CutNames[Cut],Guardian(Area)),66,458,400,20,Color);
 D.Fit(FString::Printf(TEXT("Best    %s"),*Timer(Best)),476,423,166,18,Gold);
 D.Fit(FString::Printf(TEXT("%d wins   %d Heroic"),Won,Golds),478,457,160,17,Mist);
 if(Choosing){
  D.Fit(FString::Printf(TEXT("%s      %s     %s     %s"),Heroic()?TEXT("Heroic"):TEXT("Standard"),
   *Timer(Gift.TimeMs),Gift.Fast?TEXT("Pace bonus"):TEXT(""),Gift.Clean?TEXT("Clean clear"):TEXT("")),
   66,511,566,20,Cream);
  D.Fit(Gift.Trio?TEXT("Finishes unlocked    /    Rain, sun and cable set complete    +    Star Charter"):
   Gift.Finish?FString::Printf(TEXT("Weapon finish unlocked    /    %s"),Styles[Area]):
   Gift.Record?FString(TEXT("New best time on this route")):TEXT("Saved chest. Inspect the order before collecting."),66,547,565,18,Gold);
 }else{
  D.Fit(MainAction[Area],66,511,566,20,Cream);
  D.Fit(Resume?FString::Printf(TEXT("Saved   /   %s   %s"),Saved.Room==3?TEXT("Chest"):Saved.Room==2?Guardian(Area):TEXT("Entrance"),
    Saved.Hero?TEXT("Heroic"):TEXT("")):FString::Printf(TEXT("Find the secret before relay 3   /   Heroic finish    %s"),Styles[Area]),66,547,565,18,Gold);
 }
 D.Box(677,149,561,437,Panel);
 D.Box(699,169,175,174,Ink);
 if(Target>=0)D.Photo(3+Target,702,172,169,169);
 else D.Fit(TEXT("24 / 24"),786,231,150,32,Gold,true);
 D.Fit(Target<0?TEXT("BONUS"):TEXT("TARGET INLAY"),899,182,307,17,Mist);
 D.Fit(Part(Target),898,218,315,31,Cream);
 D.Fit(Target<0?TEXT("+175 XP    +30 alloy"):TEXT("Permanent    /    Crew"),899,268,308,19,Mint);
 if(Target>=0){
  const int Group=Target/4;
  for(int I=0;I<4;++I){
   const int ID=Group*4+I;
   D.Box(900+I*73,311,62,5,ID==Target?Gold:PassageBook::Known(Bag,ID)?Mint:Rule);
  }
 }else D.Fit(TEXT("All six sets complete"),899,302,303,17,Gold);
 D.Box(699,365,515,1,Rule);
 if(PassageBook::Owned(P,Gun)){
  D.Fit(TEXT("WEAPON TRAINING"),701,388,290,16,Mist);
  D.Fit(P.RarityName(Gun),1007,389,197,16,P.GradeColor(P.Rarity(Gun)));
  D.Fit(FString(P.Gun(Gun).Name),700,419,511,26,Cream);
 }
 D.Fit(Choosing?FString::Printf(TEXT("+%d weapon XP    +%d alloy    /    %s"),Gift.XP,Gift.Alloy,P.GradeText(Gift.Grade)):
  Target<0?TEXT("385 XP    +70 alloy    before bonuses"):TEXT("210 XP    +40 alloy    before bonuses"),700,462,510,19,Mint);
 D.Box(700,503,516,60,Locked?Rule:Color);
 const auto Action=Locked?TEXT("REACH SECTOR 5"):Choosing?(Confirm?TEXT("A    /    CONFIRM ORDER"):TEXT("A    /    COLLECT")):
    Resume?TEXT("A    /    RESUME"):TEXT("A    /    DEPART");
 D.Fit(Action,958,519,473,23,Locked?Mist:Ink,true);
 const auto Info=Notice>0?Text:Confirm?FString(TEXT("Press A or Enter again to claim. B or Esc returns to the preview.")):
  Tour?FString(TEXT("Tour bonus included on clear    /    All three destinations, any order. Death keeps your stamps.")):
   FString(TEXT("Collect one stamp from each destination. A tour pays 300 extra weapon XP and 75 alloy."));
 D.Fit(Info,44,609,1192,20,Gold);D.Box(42,650,1196,1,Rule);
 if(Choosing||Resume){
  D.Fit(Choosing?TEXT("A / Enter     Claim order"):TEXT("A / Enter    Resume checkpoint"),44,672,596,20,Cream);
  D.Fit(Choosing?TEXT("B / Esc    Back"):TEXT("B / Esc    Departures"),1006,672,223,20,Mist);
 }else{
  D.Fit(TEXT("Left Right    Place"),43,672,210,19,Cream);
  D.Fit(TEXT("Up Down    Inlay"),277,672,205,19,Cream);
  D.Fit(TEXT("LB RB / Q E    Weapon"),487,672,236,19,Cream);
  D.Fit(TEXT("Y / F    Reset"),758,672,153,19,Mist);
  D.Fit(TEXT("A / Enter    Go"),929,672,151,19,Color);
  D.Fit(TEXT("B / Esc    Back"),1092,672,149,19,Cream);
 }
}

FString FPassageTravel::Task(const AField& F)const
{
 if(Pin&&!Found&&Done<3)return TEXT("Hold aim at the secret");
 if(Passing)return TEXT("Cross the open gate");
 if(Ticket.Room==3)return TEXT("Hold aim near chest");
 if(Ticket.Room==2){
  if(Ready)return TEXT("Clear the last guards");
  for(const auto& B:F.Bots)if(B.Type==33+Area&&B.HP>0&&B.CrownFight){
   const auto& Beat=B.CrownFight->Beat;
   if(Beat.Play==SummitDuel::EPlay::Open)return TEXT("Shoot the core");
   if(Beat.Lit())return Beat.Lit()==3?TEXT("Break both gold joints"):TEXT("Break the gold joint");
   if(Beat.Live())return TEXT("Dodge the attack");
  }
  return TEXT("Watch the joints");
 }
 if(Done==3)return TEXT("Clear the last guards");
 if(!Done||Area==1)return TEXT("Shoot the lit disc");
 return Area==0?TEXT("Dash through or aim"):TEXT("Cast here or hold aim");
}

FString FPassageTravel::Progress()const
{
 if(Ticket.Room==3)return TEXT("ORDER READY");
 if(Passing)return TEXT("GATE OPEN");
 if(Ticket.Room==2)return Heroic()?TEXT("HEROIC DUEL"):TEXT("CUSTODIAN");
 return FString::Printf(TEXT("Relay   %d / 3     %d guards"),Done,FMath::Max(0,PassageBook::Residents-Dropped));
}

FString FPassageTravel::Brief(const AField& F)const
{
 return FString::Printf(TEXT("%s   /   %s"),Heroic()?TEXT("Heroic"):TEXT("Standard"),*Timer(Elapsed()));
}

FString FPassageTravel::Direction(const AField& F)const
{
 const auto At=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 const bool Turn=Path.Legs.Num()>2;
 const auto Aim=Turn?Path.Legs[1]:Objective;
 const double Offset=FRotator::NormalizeAxis((Aim-At).Rotation().Yaw-F.GetControlRotation().Yaw);
 const double Metres=FVector::Dist2D(At,Aim)*.01;
 const TCHAR* Dir=Metres<1.65&&FMath::Abs(At.Z-Aim.Z)<120.?TEXT("Here"):FMath::Abs(Offset)>136?TEXT("Behind"):
   FMath::Abs(Offset)<19?TEXT("Ahead"):Offset>0?TEXT("Right"):TEXT("Left");
 const TCHAR* What=Turn?(Aim.Z>At.Z+124.?TEXT("Ramp up"):Aim.Z<At.Z-124.?TEXT("Ramp down"):TEXT("Turn")):
    Pin?TEXT("Secret"):Passing?TEXT("Gate"):Ticket.Room==3?TEXT("Chest"):Ticket.Room==2?TEXT("Duel"):
    Done==3?TEXT("Guard"):TEXT("Relay");
 return FString::Printf(TEXT("%s   /   %s  %d m"),What,Dir,FMath::RoundToInt32(Metres));
}

void FPassageTravel::Guide(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace TravelCards;
 if(F.Dead||F.Clear)return;
 FPanel D(HUD,C,true);
 const float Y=F.OutputCab.Applied.Compact?98.f:125.f;
 const auto Dye=Pin?Gold:Hue[Area];
 const auto Floor=FLinearColor(.005f,.009f,.023f,.92f);
 D.Box(30,Y,274,139,Floor);D.Box(30,Y,3,139,Dye);
 D.Fit(Direction(F),47,Y+10,239,17,Mint);
 D.Fit(Task(F),47,Y+37,239,21,Cream);
 const int GoalTime=PassageBook::Pace(Area,Heroic());
 const int Remain=FMath::Max(0,GoalTime-Elapsed()/1000);
 const float Fill=Hold>0?Hold/(Ticket.Room==3?.54f:Pin?.78f:1.05f):Passing||Ticket.Room==3?1.f:
    float(Remain)/GoalTime;
 const FString Sub=Ticket.Room==3?Part(Focus):Passing?FString(Guardian(Area)):
  Hold>0?FString(TEXT("Keep aiming")):Remain>0?FString::Printf(TEXT("%ds for pace bonus"),Remain):
  FString(TEXT("Keep going at your pace"));
 D.Fit(Sub,47,Y+66,239,17,Mist);
 D.Box(47,Y+93,234,4,Rule);
 if(Fill>0)D.Box(47,Y+93,234*FMath::Clamp(Fill,0.f,1.f),4,Hold>0?Gold:Dye);
 D.Fit(Heroic()?TEXT("HEROIC      Right / M   Map"):Ticket.Room==1&&Done<3?
   TEXT("Find secret    Right / M   Map"):TEXT("Right / M    Passage map"),47,Y+107,239,16,Gold);
 if(Notice>0){
  const float L=C.SizeX/(2*D.S),T=C.SizeY/D.S-176;
  D.Box(L-321,T,642,37,Floor);
  D.Fit(Text,L,T+9,616,17,Gold,true);
 }
}

void FPassageTravel::Map(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace TravelCards;
 const auto* Site=PassagePlan::Read(F.GetWorld());if(!Site)return;
 FPanel D(HUD,C);const auto& P=*F.P;
 HUD.DrawRect(FLinearColor(.002f,.006f,.013f,.94f),0,0,float(C.SizeX),float(C.SizeY));
 D.Box(44,46,1192,628,Panel);D.Box(54,56,502,608,Ink);
 D.Fit(TEXT("PASSAGES       /       ROUTE MAP"),78,84,450,17,Mint);
 D.Fit(Name(Area),76,117,449,38,Cream);
 D.Fit(FString::Printf(TEXT("%s    /    %s"),CutNames[Cut],*Brief(F)),78,171,448,19,Gold);
 D.Box(78,219,450,1,Rule);
 D.Fit(Task(F),77,239,442,26,Cream);
 D.Fit(Direction(F),78,282,443,19,Gold);
 D.Fit(Ticket.Room==1?MainAction[Area]:Ticket.Room==3?TEXT("Open your saved order and check the upgrade."):
   Area==0?TEXT("Jump the cables. Get outside the diving wings."):
   Area==1?TEXT("Move to the small hub on the floor."):
   TEXT("Cross the blades, then step out of the echo."),78,320,450,17,Mist);
 D.Fit(FString::Printf(TEXT("Time to beat    %s    /    Pace under %ds"),*Timer(PassageBook::Best(P,Cut)),
    PassageBook::Pace(Area,Heroic())),78,363,450,18,Mint);
 D.Box(78,411,450,1,Rule);
 D.Fit(Part(Focus),78,432,439,23,Cream);
 D.Fit(FString(P.Gun(Gun).Name),78,470,439,20,Mist);
 if(Ticket.Room==1&&!Found&&Done<3){
  D.Fit(Pin?TEXT("LB / Q    Return to objective"):TEXT("LB / Q    Pin secret"),77,518,451,18,Mint);
  D.Fit(TEXT("Hold aim at the secret to make the fight Heroic."),77,553,450,17,Gold);
 }else{
  D.Fit(Heroic()?FString::Printf(TEXT("Heroic finish     /     %s"),Styles[Area]):FString(TEXT("Standard route")),77,517,451,19,Gold);
  D.Fit(Ticket.Down?TEXT("Retry    /    Rewards retained"):TEXT("Clean so far    /    +80 XP    +15 alloy"),77,553,450,17,Mist);
 }
 D.Box(77,594,451,1,Rule);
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

 const auto Axis=Area==0?FVector(635,0,0):FVector(0,635,0);
 Line(Site->Gate+Axis,Site->Gate-Axis,Ticket.Room>=2?Mint:Rose,3);
 for(int I=1;I<Path.Legs.Num();++I){
  Line(Path.Legs[I-1],Path.Legs[I],Ink,4);
  Line(Path.Legs[I-1],Path.Legs[I],Gold,1.7f);
 }
 for(int I=0;I<3;++I){
  const auto At=Site->Switch[I];
  D.Box(X(At)-5,Y(At)-5,10,10,(Mask&(1<<I))?Mint:Mist);
 }
 if(Found||Pin){
  for(int S:{-1,1})for(int V:{-1,1})Line(Site->Secret+FVector(0,265*S,0),Site->Secret+FVector(265*V,0,0),Found?Mint:Iris,2);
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
 D.Fit(TEXT("WHITE    Relay           GREEN    Complete           GOLD    Target"),622,638,551,16,Mist);
}

void FPassageTravel::Results(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace TravelCards;
 FPanel D(HUD,C);
 if(Collected){
  D.Box(190,163,900,369,Ink);D.Box(190,163,900,4,Hue[Area]);
  if(Paid.Part>=0)D.Photo(3+Paid.Part,213,221,237,237);
  else D.Fit(TEXT("24 / 24"),332,300,214,36,Gold,true);
  D.Fit(FString::Printf(TEXT("%s    /    %s    %s"),Name(Area),*Timer(Paid.TimeMs),
   Paid.Record?TEXT("PERSONAL BEST"):TEXT("")),478,203,566,20,Gold);
  D.Fit(Part(Paid.Part),476,246,569,36,Cream);
  D.Fit(FString::Printf(TEXT("%s    /    %s"),*FString(F.P->Gun(Paid.Gun).Name),F.P->RarityName(Paid.Gun)),
   477,302,562,21,F.P->LootColor(Paid.Gun));
  D.Fit(FString::Printf(TEXT("+%d weapon XP     +%d alloy    %s"),Paid.XP,Paid.Alloy,
    Paid.Tour?TEXT("TOUR COMPLETE"):TEXT("")),477,348,570,21,Mint);
  D.Fit(Paid.Finish?FString::Printf(TEXT("New weapon finish     /    %s%s"),Styles[Area],Paid.Trio?TEXT(" + Star Charter"):TEXT("")):
   FString::Printf(TEXT("Next tour   /   %d of 3 stamps"),PassageBook::Bits(F.P->PassageChain)),477,400,579,18,Gold);
  D.Fit(F.SaveFail?TEXT("Save failed. Retry from the junction before quitting."):TEXT("Returning to the expedition junction"),640,479,848,18,F.SaveFail?Rose:Mist,true);
  return;
 }
 D.Box(180,270,920,178,Ink);D.Box(180,270,920,3,Mint);
 D.Fit(F.Dead?TEXT("RETRYING THE ROOM"):TEXT("RETURNING TO THE JUNCTION"),640,296,870,32,Cream,true);
 D.Fit(F.SaveFail?TEXT("Save failed. Keep playing to retry the write."):Ticket.Room==3?
   TEXT("Your chest is waiting."):TEXT("Your order and completed rooms carry over."),640,351,870,20,F.SaveFail?Rose:Mint,true);
 if(F.Dead)D.Fit(TEXT("B / Esc     Return to junction instead"),640,395,870,18,Gold,true);
}
