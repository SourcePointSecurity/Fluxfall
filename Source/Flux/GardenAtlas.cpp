#include "EstuaryTravel.h"
#include "Field.h"
#include "BasinPlan.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "Components/CapsuleComponent.h"

namespace GardenAtlas
{
 const FLinearColor Ink(.003f,.011f,.016f),Panel(.015f,.038f,.048f),Selected(.034f,.073f,.084f),
   White(.95f,.98f,1),Mist(.60f,.75f,.79f),Rule(.11f,.21f,.26f),Gold(1,.72f,.23f),
   Mint(.26f,.98f,.76f),Risk(1,.43f,.79f);
 const FLinearColor Dye[3]={Mint,Gold,FLinearColor(.66f,.62f,1.f)};
 const TCHAR* const Word[3]={TEXT("Hold three rain plates"),TEXT("Relay pollen between pads"),TEXT("Shoot three suspended coils")};
 const TCHAR* const Boss[3]={TEXT("Tiller"),TEXT("Nectarion"),TEXT("Thundersilk")};
 const TCHAR* const Focus[3]={TEXT("Close range"),TEXT("Rapid fire"),TEXT("Deliberate fire")};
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
  void Photo(int I,float X,float Y){
   static TStrongObjectPtr<UTexture2D> View[3];
   static bool Tried[3]{};
   if(!Tried[I]){
    Tried[I]=true;
    const FString Name=FPaths::ProjectContentDir()/FString::Printf(TEXT("Portraits/Estuary%d.png"),I);
    if(FPaths::FileExists(Name))View[I].Reset(FImageUtils::ImportFileAsTexture2D(Name));
   }
   if(auto* Pic=View[I].Get())H.DrawTexture(Pic,L+X*S,T+Y*S,364*S,144*S,0,0,1,1);
   else Box(X,Y,364,144,Dye[I]*.21f);
  }
  void Album(const UFluxSave& P,int I,float X,float Y){
   const bool A=(P.EstuaryFinds&(1<<(I*2)))!=0,B=(P.EstuaryFinds&(1<<(I*2+1)))!=0;
   const bool V=(P.EstuaryViews&(1<<I))!=0;
   Box(X,Y+4,11,11,A?Mint:Rule);Box(X+16,Y+4,11,11,B?Mint:Rule);
   Fit(FString::Printf(TEXT("%d / 2 specimens"),int(A)+int(B)),X+36,Y,144,16,A&&B?Mint:Mist);
   Box(X+184,Y+4,11,11,V?Mint:Rule);
   Fit(V?TEXT("Overlook logged"):TEXT("Find overlook"),X+202,Y,134,16,V?Mint:Mist);
  }
 };
}

void FEstuaryTravel::Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace GardenAtlas;
 const auto& P=*F.P;
 FPanel D(HUD,C);
 HUD.DrawRect(Ink,0,0,float(C.SizeX),float(C.SizeY));
 D.Fit(TEXT("EXPEDITION     /     OPEN REGION"),54,28,460,17,Mint);
 D.Fit(TEXT("Hanging Estuary"),51,53,518,46,White);
 const bool Finished=P.EstuaryPaid==7;
 const int Waiting=EstuaryBook::Ready(P)?P.EstuaryParcel-1:-1;
 D.Fit(FString::Printf(TEXT("Circuit %d    /    %d of 3 collected"),P.EstuaryCycle,EstuaryBook::Total(P.EstuaryPaid)),863,42,348,23,White);
 D.Fit(FString::Printf(TEXT("%d Heroic     /     No sector cost"),EstuaryBook::Total(P.EstuaryGold)),863,74,354,18,Risk);
 for(int I=0;I<3;++I){
  const bool At=I==Select;
  const float X=54+398.f*I;
  const bool Paid=(P.EstuaryPaid&EstuaryBook::Bit(I))!=0;
  const bool Rose=(P.EstuaryGold&EstuaryBook::Bit(I))!=0;
  const bool Have=P.Owned.Contains(Offer[I]);
  const auto Hue=Dye[I];
  D.Box(X,133,376,395,At?Selected:Panel);
  D.Photo(I,X+6,139);
  D.Box(X,129,376,At?6:2,At?Hue:Rule);
  D.Box(X+17,150,128,31,Ink);
  D.Fit(Paid?(Rose?TEXT("HEROIC PAID"):TEXT("COLLECTED")):I==Waiting?TEXT("SAVED CHEST"):At?TEXT("TRACKING"):TEXT("WARD ")+FString::FromInt(I+1),X+81,157,119,15,Paid?Mint:Hue,true);
  D.Fit(BasinPlan::Name(I),X+20,296,334,28,White);
  D.Fit(Word[I],X+20,333,335,19,Hue);
  D.Fit(FString::Printf(TEXT("%s    /    %d wins    /    %d Heroic"),Boss[I],EstuaryBook::Victories(P,I),EstuaryBook::Heroic(P,I)),X+20,360,337,16,Mist);
  D.Box(X+20,394,334,1,Rule);
  if(!Paid&&Offer[I]>=0){
   D.Fit(FString::Printf(TEXT("%s     /     %s bias"),Have?TEXT("Upgrade"):TEXT("New gear"),Focus[I]),X+20,410,337,16,Mist);
   D.Fit(P.Gun(Offer[I]).Name,X+20,432,337,24,Gold);
  }else{
   D.Fit(Paid?TEXT("Gift collected"):TEXT("No matching weapon"),X+20,412,337,21,Paid?Mint:Mist);
   D.Fit(Paid?TEXT("New gifts on the next circuit"):TEXT("Check your profile before departing."),X+20,444,337,17,Mist);
  }
  D.Album(P,I,X+20,484);
  if(At)D.Box(X,522,376,6,Hue);
 }
 D.Box(54,552,1172,75,Panel);
 if(Notice>0)D.Fit(NoticeText,75,577,1116,21,Gold);
 else{
  D.Fit(Waiting>=0?TEXT("Collect the saved chest before starting another ward. Your sector stays open."):
   Finished?TEXT("Visit to finish your survey, or open a fresh circuit with three new gifts."):
   TEXT("Visit any ward. Stand on its start pad and hold LT or right mouse to begin."),75,563,1120,20,White);
  D.Fit(TEXT("Step on the rose diamond before station three to go Heroic. Complete a ward survey for stronger gifts."),75,594,1120,18,Risk);
 }
 D.Fit(TEXT("LEFT / RIGHT     Track ward"),56,658,288,18,Mist);
 D.Fit(Waiting>=0?TEXT("A / Enter     Return to chest"):TEXT("A / Enter     Visit gardens"),368,658,308,18,Mint);
 D.Fit(TEXT("Y / F     New circuit"),726,658,268,18,Finished?Gold:Mist);
 D.Fit(TEXT("B / Esc     Atlas"),1031,658,191,18,White);
}

FString FEstuaryTravel::Task()const
{
 if(Chest)return TEXT("Step into the chest light");
 if(Guardian)return Area==0?TEXT("Jump the low wave"):Area==1?TEXT("Hold the gap in the ring"):TEXT("Sidestep bright lanes");
 if(Done>=3)return TEXT("Find the remaining guards");
 if(Area<0)return TEXT("Stand on a start pad");
 return Area==0?TEXT("Stay in the gold ring"):Area==1?TEXT("Touch the next pad"):TEXT("Shoot the bright coil");
}

FString FEstuaryTravel::Progress()const
{
 if(Area<0)return TEXT("EXPLORE THE WARDS");
 if(Chest)return TEXT("SAVED CHEST");
 if(Guardian)return Hard()?TEXT("HEROIC GUARDIAN"):TEXT("GUARDIAN");
 return FString::Printf(TEXT("%s    %d / 3     %d guards"),Hard()?TEXT("HEROIC"):TEXT("LIT"),Done,FMath::Max(0,Count-Defeated));
}

FString FEstuaryTravel::Direction(const AField& F)const
{
 const auto At=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 const bool TurnPoint=Path.Legs.Num()>2;
 const auto Aim=TurnPoint?Path.Legs[1]:Destination;
 const float Turn=FRotator::NormalizeAxis(float((Aim-At).Rotation().Yaw-F.GetControlRotation().Yaw));
 const double Range=FVector::Dist2D(Aim,At);
 const TCHAR* Dir=Range<165&&FMath::Abs(At.Z-Aim.Z)<120.?TEXT("Here"):FMath::Abs(Turn)>134?TEXT("Behind"):
   FMath::Abs(Turn)<20?TEXT("Ahead"):Turn>0?TEXT("Right"):TEXT("Left");
 const TCHAR* What=TurnPoint?(Aim.Z>At.Z+125.?TEXT("Ramp up"):Aim.Z<At.Z-125.?TEXT("Ramp down"):TEXT("Turn")):*TargetText;
 return FString::Printf(TEXT("%s   /   %s  %d m"),What,Dir,FMath::RoundToInt32(Range/100.));
}

void FEstuaryTravel::Guide(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace GardenAtlas;
 if(F.Dead||F.Clear)return;
 const auto* Site=BasinPlan::Read(F.GetWorld());
 if(!Site)return;
 FPanel D(HUD,C,true);
 const auto& P=*F.P;
 const float Y=F.OutputCab.Applied.Compact?98.f:125.f;
 const int I=Track(F);
 const auto Here=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 const bool AtFerry=FVector::Dist2D(Here,Site->Departure)<170.&&FMath::Abs(Here.Z)<142.;
 const bool Paid=(P.EstuaryPaid&EstuaryBook::Bit(I))!=0;
 const auto Hue=Boosted?Risk:Dye[I];
 const auto Floor=FLinearColor(.004f,.012f,.023f,.92f);
 D.Box(30,Y,266,135,Floor);
 D.Box(30,Y,3,135,Hue);
 D.Fit(AtFerry?TEXT("Return ferry"):Direction(F),47,Y+9,232,17,Mint);
 FString Main=Task(),Sub=BasinPlan::Name(I),Footer=TEXT("Right / M    Ward map");
 float Value=0;
 if(AtFerry){
  Main=TEXT("Hold LT or right mouse");Sub=TEXT("Leave the gardens");Value=Rest/.72f;
 }else if(Area<0){
  Main=Paid?TEXT("Survey or change pin"):FString::Printf(TEXT("%d   %s"),I+1,BasinPlan::Name(I));
  Sub=Paid?TEXT("This chest was collected"):TEXT("Hold LT or RMB on pad");
  Footer=TEXT("Right / M    Track a ward");Value=Charge/.55f;
 }else if(Chest){
  Sub=Ticket.Id>=0?FString(P.Gun(Ticket.Id).Name):FString(TEXT("Saved weapon"));
  Footer=TEXT("Saved across departures");
 }else if(Guardian){
  Sub=GardenAtlas::Boss[Area];Footer=TEXT("Interrupt the bright parts");
 }else if(Done<3){
  if(Area==0){Sub=TEXT("Hold for 1.65 seconds");Value=Charge/1.65f;}
  if(Area==1){
   Sub=Combo>0?FString::Printf(TEXT("%.1fs   /   Heal on arrival"),Combo):TEXT("Fast deliveries give HP");
   Value=Combo/8;
  }
  if(Area==2)Sub=TEXT("Aim at the orb within 28 m");
  Footer=Hard()?TEXT("Heroic   /   Watch the floor"):TEXT("Rose pad   /   Go Heroic");
 }
 D.Fit(Main,47,Y+36,232,21,White);D.Fit(Sub,47,Y+65,232,17,Mist);
 D.Box(47,Y+91,226,4,Rule);
 if(Value>0)D.Box(47,Y+91,226*FMath::Clamp(Value,0.f,1.f),4,Hue);
 D.Fit(Footer,47,Y+104,235,16,Hard()?Risk:Gold);
 if(Notice>0){
  const float L=C.SizeX/(2*D.S),T=C.SizeY/D.S-176;
  D.Box(L-303,T,606,37,Floor);
  D.Fit(NoticeText,L,T+9,586,17,Gold,true);
 }
}

void FEstuaryTravel::Map(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace GardenAtlas;
 FPanel D(HUD,C);
 const auto& P=*F.P;
 const int T=Track(F);
 const float Scale=548.f/(FluxWorldHalf*2.f);
 HUD.DrawRect(FLinearColor(.001f,.006f,.012f,.92f),0,0,float(C.SizeX),float(C.SizeY));
 D.Box(44,46,1192,628,Panel);D.Box(54,56,500,608,Ink);
 D.Fit(TEXT("HANGING ESTUARY     /     WARD MAP"),78,79,441,20,Mint);
 D.Fit(FString::Printf(TEXT("Circuit %d     /     %d collected"),P.EstuaryCycle,EstuaryBook::Total(P.EstuaryPaid)),78,111,439,17,Mist);
 for(int I=0;I<3;++I){
  const float Y=156+66.f*I;
  const bool Paid=(P.EstuaryPaid&EstuaryBook::Bit(I))!=0;
  D.Box(78,Y,450,58,T==I?Selected:Panel);
  D.Box(78,Y,4,58,T==I?Dye[I]:Rule);
  D.Fit(FString::Printf(TEXT("%d    %s"),I+1,BasinPlan::Name(I)),94,Y+5,281,21,T==I?White:Mist);
  D.Fit(Paid?TEXT("Collected"):Area==I?Chest?TEXT("Chest ready"):Hard()?TEXT("Heroic"):TEXT("In progress"):TEXT("Open"),390,Y+9,123,16,Paid?Mint:Area==I?Gold:Mist);
  D.Album(P,I,100,Y+32);
 }
 D.Fit(Area<0?FString(TEXT("Begin on a numbered pad")):Task(),79,372,452,23,White);
 D.Fit(Direction(F),79,404,451,18,Gold);
 D.Fit(TEXT("Arrows climb ramps. The white pointer is you."),79,448,449,17,Mist);
 D.Fit(TEXT("Diamond    Overlook          Square    Station"),79,476,449,17,Mist);
 D.Fit(TEXT("Rose diamond    Trigger Heroic before the third"),79,504,449,17,Risk);
 D.Fit(Area<0?TEXT("LB / RB    or    Q / E      Change tracked ward"):Chest?TEXT("Your chest is safe if you leave."):TEXT("Leaving resets this unfinished event."),79,553,442,17,Mint);
 D.Box(78,592,451,1,Rule);
 D.Fit(TEXT("B / M    Close"),79,612,163,18,White);
 D.Fit(TEXT("Y / F    Return to junction"),266,612,254,18,Gold);

 const float A=640+220,M=360;
 const FLinearColor Tile[4]={{.16f,.25f,.29f},Mist,{.025f,.13f,.17f},{.074f,.102f,.136f}};
 D.Box(A-274,M-274,548,548,FLinearColor(.021f,.034f,.06f));
 auto X=[&](FVector At){return A+float(At.Y)*Scale;};
 auto Y=[&](FVector At){return M-float(At.X)*Scale;};
 auto Line=[&](FVector Start,FVector End,FLinearColor Hue,float Thick){
  HUD.DrawLine(D.L+X(Start)*D.S,D.T+Y(Start)*D.S,D.L+X(End)*D.S,D.T+Y(End)*D.S,Hue,FMath::Max(1.f,Thick*D.S));
 };
 for(int Pass=0;Pass<2;++Pass)for(const auto& R:FluxMap(F.GetWorld())){
  if((R.Kind<2)!=bool(Pass)||int32(R.Kind)>3)continue;
  D.Box(A+float(R.Center.Y-R.Half.Y)*Scale,M-float(R.Center.X+R.Half.X)*Scale,
    FMath::Max(1.f,float(2*R.Half.Y)*Scale),FMath::Max(1.f,float(2*R.Half.X)*Scale),Tile[R.Kind]);
 }
 BasinPlan::Chart(HUD,F,A+D.L/D.S,M+D.T/D.S,D.S);
 for(int I=1;I<Path.Legs.Num();++I){
  Line(Path.Legs[I-1],Path.Legs[I],FLinearColor(.04f,.1f,.08f,.77f),4);
  Line(Path.Legs[I-1],Path.Legs[I],Gold,1.5f);
 }
 for(const auto& B:F.Bots)if(B.HP>0&&!B.Cloaked){
  const int R=B.Boss()?6:4;
  D.Box(X(B.Pos)-R,Y(B.Pos)-R,2*R,2*R,FLinearColor(1,.15f,.1f));
 }
 const FVector Here=F.GetActorLocation(),Forward=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
 const auto Side=FVector(-Forward.Y,Forward.X,0);
 for(int Sign:{-1,1}){
  Line(Here+Forward*304.,Here-Forward*159.+Side*(Sign*176.),Ink,6.f);
  Line(Here+Forward*304.,Here-Forward*159.+Side*(Sign*176.),White,3.f);
 }
}

void FEstuaryTravel::Results(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace GardenAtlas;
 FPanel D(HUD,C);
 D.Box(180,270,920,178,Ink);D.Box(180,270,920,3,Mint);
 D.Fit(F.Dead?TEXT("RETURNING TO THE GARDENS"):TEXT("RETURNING TO THE JUNCTION"),640,296,870,32,White,true);
 D.Fit(EstuaryBook::Ready(*F.P)?TEXT("Your unclaimed chest is waiting."):TEXT("All collected gear, surveys and experience are safe."),640,351,870,20,Mint,true);
 if(F.Dead)D.Fit(TEXT("B / Esc     Return to junction instead"),640,395,870,18,Gold,true);
}
