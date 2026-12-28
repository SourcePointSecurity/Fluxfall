#include "Redoubt.h"
#include "Field.h"
#include "WatchPlan.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"

namespace RedoubtCard
{
 const FLinearColor Ink(.003f,.008f,.018f),Slate(.015f,.026f,.046f),Rise(.031f,.054f,.081f),
  Dark(.005f,.013f,.023f,.955f),Rule(.105f,.167f,.223f),Mist(.59f,.74f,.84f),Paper(1.f,.975f,.91f),
  Mint(.18f,.954f,.73f),Rose(1.f,.36f,.45f),Gold(1.f,.684f,.21f),Iris(.69f,.55f,1.f);
 const FLinearColor Tone[]={Mint,Iris,Gold};
 struct FCard
 {
  AFluxHUD& H;UCanvas& C;float S,L,T;
  FCard(AFluxHUD& HUD,UCanvas& Canvas,bool Pin=false):H(HUD),C(Canvas){
   S=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
   L=Pin?0:(C.SizeX-1280*S)*.5f;T=Pin?0:(C.SizeY-720*S)*.5f;
  }
  void Box(float X,float Y,float W,float Height,FLinearColor Color){
   if(W>0&&Height>0)H.DrawRect(Color,L+X*S,T+Y*S,W*S,Height*S);
  }
  void Line(float X,float Y,float U,float V,float Width,FLinearColor Color){
   H.DrawLine(L+X*S,T+Y*S,L+U*S,T+V*S,Color,Width*S);
  }
  void Word(const FString& Text,float X,float Y,float W,float Size,FLinearColor Color,bool Center=false){
   const float Font=FMath::Min(Size,W/(.57f*FMath::Max(1,Text.Len())));
   FluxText(&C,Text,L+X*S,T+(Y+.5f*(Size-Font))*S,Font*S,Color,Center);
  }
  void Art(int Index,float X,float Y,float W,float Height){
   if(Index<0||Index>=9)return;
   static TStrongObjectPtr<UTexture2D> Images[9];
   static bool Seen[9]={};
   static const TCHAR* const IDs[]={TEXT("0"),TEXT("1"),TEXT("2"),TEXT("Turret"),TEXT("Snare"),TEXT("Decoy"),
    TEXT("Generator"),TEXT("Chest"),TEXT("Console")};
   if(!Seen[Index]){
    const FString File=FPaths::ProjectContentDir()/FString::Printf(TEXT("Portraits/Watch%s.png"),IDs[Index]);
    Seen[Index]=true;
    if(FPaths::FileExists(File))Images[Index].Reset(FImageUtils::ImportFileAsTexture2D(File));
   }
   if(auto* Picture=Images[Index].Get())H.DrawTexture(Picture,L+X*S,T+Y*S,W*S,Height*S,0,0,1,1);
   else Box(X,Y,W,Height,Rise);
  }
  void Page(){
   H.DrawRect(Ink,0,0,C.SizeX,C.SizeY);
   Box(40,104,1200,1,Rule);Box(40,639,1200,1,Rule);
  }
  void Track(int Wave,int Length,int Area,float Y){
   const float W=584.f/Length;
   for(int K=1;K<=Length;++K){
    const bool Major=RedoubtBank::Boss(K);
    const float X=40+(K-1)*W;
    Box(X,Y,W-4,6,K<Wave?Mint:K==Wave?Gold:Rule);
    if(Major)Box(X+W*.5f-6,Y-5,10,16,K<Wave?Mint:Gold);
    if(Wave==K&&K<=Length)Box(X,Y+9,W-4,2,Tone[Area]);
   }
  }
 };
 const TCHAR* const Tool[]={TEXT("Coil turret"),TEXT("Arc snare"),TEXT("Owl decoy"),TEXT("Repair")};
 const TCHAR* const Focus[]={TEXT("Scatter guns"),TEXT("Rapid fire"),TEXT("Single shot")};
 const TCHAR* const Line[]={TEXT("East"),TEXT("South"),TEXT("West"),TEXT("North")};
}

FString FRedoubt::Title()const{return WatchPlan::Name(Area);}
FString FRedoubt::Progress()const
{
 return FString::Printf(TEXT("CORE   %d%%    /    %d LEFT"),Core,FMath::Max(0,Plan.Total-Downed));
}
FString FRedoubt::Task()const
{
 return FString::Printf(TEXT("REDOUBT    %02d / %02d"),Ticket.Wave,Length);
}
FString FRedoubt::Brief(const AField& F)const
{
 return Threat?FString::Printf(TEXT("BREACH    %d incoming"),Threat):
    Plan.Warden()?FString(TEXT("Commander wave")):FString::Printf(TEXT("Stopped    %d"),Stops);
}
FString FRedoubt::Direction(const AField& F)const
{
 if(Threat)return TEXT("Break the red line");
 if(!Issued)return TEXT("Watch the marked lanes");
 if(Issued<Plan.Total)return FString::Printf(TEXT("Next     %s gate"),RedoubtCard::Line[Plan.Lane(Issued)]);
 return TEXT("Clear all lanes");
}

void FRedoubt::Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace RedoubtCard;
 if(!F.P||!RedoubtBank::Location(Area))return;
 const auto& P=*F.P;FCard D(HUD,C);D.Page();
 const auto Accent=Tone[Area];
 const bool Saved=Ticket.Wave>0,Legal=RedoubtBank::AtDesk(P);
 D.Word(Shop?TEXT("REDOUBT    /    FORTIFY"):TEXT("EXPEDITION    /    REDOUBT"),40,23,565,17,Accent);
 D.Word(Title().ToUpper(),40,48,605,37,Paper);
 D.Word(Shop?FString::Printf(TEXT("%03d   SCRAP"),Ticket.Scrap):Length==6?TEXT("SHORT    /    06 WAVES"):TEXT("LONG    /    18 WAVES"),
   683,46,374,29,Gold);
 D.Box(1087,39,153,46,Slate);
 D.Word(Saved?Task():FString::Printf(TEXT("SITE    %02d / 03"),Area+1),1164,50,143,19,Accent,true);
 if(Board){
  D.Art(Area,40,126,576,360);
  D.Box(40,438,576,48,Dark);
  D.Word(FString::Printf(TEXT("%s    /    %d commanders    /    %d long clears"),
    RedoubtCard::Focus[Area],RedoubtBank::Wins(P,Area),RedoubtBank::LongWins(P,Area)),57,451,546,19,Paper);
  D.Word(TEXT("Defend the generator. Spend scrap between waves."),40,503,575,20,Paper);
  D.Word(TEXT("A fall restarts one wave. Keep all XP and banked weapons."),40,535,576,18,Mist);
  D.Track(Saved?Ticket.Wave:1,Length,Area,587);
  D.Word(Length==6?TEXT("Wave 6 pays your focus."):TEXT("Cash out at 6 or 12, or hold to 18 for the focus."),40,601,577,17,Gold);
  D.Box(647,126,593,177,Slate);D.Box(647,126,4,177,Accent);
  D.Word(Saved?TEXT("RESUME    /    TARGET LOCKED"):TEXT("CHOOSE YOUR WEAPON"),674,145,541,18,Accent);
  D.Word(Focus>=0&&Focus<P.GunCount()?FString(P.Gun(Focus).Name):TEXT("Reach sector 5 to choose"),674,181,532,32,Paper);
  D.Word(Saved?FString::Printf(TEXT("Wave %d    /    %d%% core    /    %d scrap"),Ticket.Wave,Ticket.Core,Ticket.Scrap):
     TEXT("LB RB / Q E    Browse all      X / R    Quick picks"),674,229,528,18,Mist);
  D.Word(Focus>=0&&P.Owned.Contains(Focus)?TEXT("Owned     Upgrade in place. Keep parts and progress."):
   TEXT("New     Added to your armory permanently."),674,261,534,17,Gold);
  D.Word(TEXT("COMMANDER REWARDS"),649,332,520,18,Mist);
  for(int I=0;I<Length/6;++I){
   const float Top=367+I*68;
   const int Wave=6+I*6;
   const bool Done=Saved&&Wave<Ticket.Wave;
   const auto Gift=Saved?RedoubtBank::Detail::Quote(P,Ticket,Wave):RedoubtBank::Forecast(P,Area,Length,Focus,Wave);
   D.Box(647,Top,593,60,Slate);
   D.Word(FString::Printf(TEXT("%02d"),Wave),683,Top+14,48,24,Done?Mint:Gold,true);
   if(Gift.Id>=0){
    D.Word(FString(P.Gun(Gift.Id).Name),721,Top+6,343,20,Paper);
    D.Word(Done?TEXT("Already banked"):FString::Printf(TEXT("+%d gun XP    /    +%d alloy"),Gift.XP,Gift.Alloy),721,Top+33,342,16,Mist);
    D.Word(Done?TEXT("PAID"):P.GradeText(Gift.Grade),1154,Top+17,134,19,Done?Mint:P.GradeColor(Gift.Grade),true);
   }else D.Word(TEXT("Reach an unsigned keep at sector 5."),722,Top+17,465,19,Mist);
  }
  if(Length==6){
   D.Box(647,447,593,110,Rise);D.Art(7,661,451,102,102);
   D.Word(TEXT("Try the long defense"),787,467,422,21,Paper);
   D.Word(TEXT("Two local drops before your chosen gun."),787,503,423,17,Mist);
  }
  if(Hint>0||!Legal)D.Word(Hint>0?Message:TEXT("Reach Expedition sector 5 first."),648,589,587,19,Gold);
  else D.Word(Saved?TEXT("Return to the same site with your current gear."):
    TEXT("Current reward grades. Higher grades always stay."),648,589,579,17,Mist);
  if(!Saved){
   D.Word(TEXT("Left / Right    Site"),40,668,230,18,Paper);
   D.Word(TEXT("Up / Down    Length"),308,668,250,18,Paper);
  }
  D.Word(Saved?TEXT("A    Resume"):TEXT("A    Review"),854,665,183,22,Legal?Accent:Mist);
  D.Word(TEXT("B / Esc    Back"),1067,668,178,18,Mist);
 }else{
  const auto Next=RedoubtBank::Preview(P,Ticket);
  const TCHAR* Notes[]={TEXT("Targets nearby raiders. Higher ranks fire faster."),
   TEXT("Stuns groups and interrupts their charges."),
   TEXT("Diverts a charging raider and stuns it."),
   TEXT("Restores up to 25 core. Never exceeds 100.")};
  D.Box(40,126,578,116,Slate);D.Art(6,50,130,108,108);
  D.Word(FString::Printf(TEXT("Generator    %d%%"),Core),176,143,406,27,Core<36?Rose:Paper);
  D.Box(176,190,409,9,Rule);D.Box(176,190,4.09f*Core,9,Core<36?Rose:Mint);
  D.Word(FString::Printf(TEXT("%d attackers    /    %d lanes    /    %s"),Plan.Total,Plan.Doors,
      Plan.Warden()?TEXT("commander"):Plan.Bonus>=0?TEXT("gold runner"):TEXT("standard")),176,210,416,16,Mist);
  D.Box(40,256,578,195,Slate);D.Art(3+Pick,48,257,190,190);
  D.Word(Tool[Pick],241,286,360,30,Paper);
  D.Word(Pick==0?TEXT("Best near the east gate"):Pick==1?TEXT("Covers the southern flank"):
     Pick==2?TEXT("Bait at the northwest post"):TEXT("Recovery between waves"),241,338,355,21,Accent);
  D.Word(Pick==3?TEXT("Repairs cost 12 scrap"):TEXT("Upgrade costs    30    45    65"),241,383,356,19,Mist);
  D.Word(Notes[Pick],40,465,572,19,Paper);
  D.Track(Ticket.Wave,Length,Area,524);
  D.Word(Receipt.Wave?FString::Printf(TEXT("Wave %d held    /    +%d scrap    /    +%d bonus included"),Receipt.Wave,Receipt.Scrap,Receipt.Extra):
     TEXT("Unspent scrap carries into the next wave."),40,550,573,18,Gold);
  D.Word(Hint>0?Message:F.SaveFail?TEXT("Save failed. Retry before launch."):TEXT("A fall restores this checkpoint, including upgrades."),40,594,573,18,Hint>0||F.SaveFail?Gold:Mist);
  D.Word(TEXT("DEFENSE STATIONS"),647,136,550,17,Mist);
  for(int I=0;I<4;++I){
   const float Y=173+I*80;const bool Selected=I==Pick;
   const int Price=RedoubtBank::Cost(Ticket,I);
   D.Box(647,Y,593,72,Selected?Rise:Slate);
   if(Selected)D.Box(647,Y,4,72,Accent);
   D.Art(3+I,657,Y+1,70,70);
   D.Word(Tool[I],746,Y+20,222,22,Selected?Paper:Mist);
   if(I<3)for(int J=0;J<3;++J)D.Box(963+J*28,Y+30,21,11,J<Ticket.Rank[I]?Accent:Rule);
   D.Word(Price<0?FString(TEXT("Full")):FString::Printf(TEXT("%d scrap"),Price),1141,Y+21,153,21,
      Price<0?Mint:Price<=Ticket.Scrap?Gold:Mist,true);
  }
  D.Box(647,509,593,107,Slate);D.Art(7,651,512,100,100);
  if(Next.Id>=0){
   D.Word(FString::Printf(TEXT("WAVE %02d    /    %s    /    +%d XP"),Next.Wave,P.GradeText(Next.Grade),Next.XP),767,527,452,17,Gold);
   D.Word(FString(P.Gun(Next.Id).Name),767,561,452,23,Paper);
  }
  D.Word(TEXT("D-pad    Select"),40,668,200,18,Mist);
  D.Word(TEXT("A / Enter    Buy"),247,668,196,18,Paper);
  D.Word(TEXT("X / R    Start wave"),467,662,251,24,Mint);
  if(RedoubtBank::CanEnd(Ticket))D.Word(TEXT("Y / F    End run"),786,668,194,18,Gold);
  D.Word(TEXT("B / Esc    Save & exit"),1012,668,231,18,Paper);
 }
 if(Discard){
  HUD.DrawRect(FLinearColor(.002f,.006f,.014f,.8f),0,0,C.SizeX,C.SizeY);
  D.Box(283,232,714,253,Slate);D.Box(283,232,714,4,Accent);
  D.Art(Shop?7:8,308,260,146,146);
  D.Word(Shop?TEXT("End defense here?"):TEXT("Lock this target?"),477,265,498,31,Paper);
  D.Word(Shop?TEXT("Keep the weapons and alloy already banked."):FString(P.Gun(Focus).Name),477,320,494,21,Accent);
  D.Word(Shop?TEXT("Your fortifications and scrap will reset."):
    FString::Printf(TEXT("Hold %d waves at %s."),Length,*Title()),477,357,494,19,Mist);
  D.Box(306,409,666,1,Rule);
  D.Word(Shop?TEXT("A / Enter    Finish"):TEXT("A / Enter    Sign & fortify"),477,430,309,19,Gold);
  D.Word(TEXT("B / Esc    Back"),810,430,165,19,Paper);
 }
}

void FRedoubt::Guide(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace RedoubtCard;
 if(F.Dead||F.Clear||Shop)return;
 const float Y=F.OutputCab.Applied.Compact?98.f:125.f;
 FCard D(HUD,C,true);
 D.Box(30,Y,272,132,Dark);D.Box(30,Y,3,132,Threat?Rose:Mint);
 D.Word(Direction(F),48,Y+10,235,19,Threat?Rose:Paper);
 // A small north-up lane indicator leaves the reticle clear during zoom.
 for(int I=0;I<4;++I){
  const bool Next=Issued<Plan.Total&&Plan.Lane(Issued)==I;
  const bool Hot=F.Bots.ContainsByPredicate([&](const FHostile& B){return B.Breach.Door==I;});
  D.Box(47+I*60,Y+43,53,28,Next?Gold:Hot?Rise:Slate);
  D.Word(RedoubtCard::Line[I],73+I*60,Y+48,49,15,Next?Ink:Hot?Paper:Mist,true);
 }
 D.Word(Hint>0?Message:Threat?TEXT("Stun, burst or intercept"):Plan.Warden()?TEXT("Defeat the commander"):TEXT("Guard the center"),48,Y+79,237,17,Hint>0?Gold:Mint);
 D.Word(TEXT("RIGHT / M    Defense map"),48,Y+105,236,15,Mist);
}

void FRedoubt::Map(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace RedoubtCard;
 auto* Site=WatchPlan::Read(F.GetWorld());if(!Site)return;
 FCard D(HUD,C);D.Page();
 D.Word(Title(),40,34,572,36,Paper);D.Word(Task(),721,39,480,27,Gold);
 D.Box(40,123,628,494,Slate);
 const auto Point=[](const FVector& V){return FVector2D(354.+V.X*.028,369.+V.Y*.028);};
 auto Spot=[&](FVector V,float W,const FLinearColor& Color){
  const auto Q=Point(V);D.Box(float(Q.X)-W*.5f,float(Q.Y)-W*.5f,W,W,Color);
 };
 for(auto At:Site->Spawn){
  const auto Q=Point(At);
  D.Line(354,369,float(Q.X),float(Q.Y),2,Rule);
  Spot(At,7,Mist);
 }
 for(int I=0;I<4;++I){
  const auto Q=Point((Site->Spawn[I*2]+Site->Spawn[I*2+1])*.56);
  D.Word(RedoubtCard::Line[I],float(Q.X),float(Q.Y)-11,80,17,(Plan.Lanes&(1<<I))?Gold:Mist,true);
 }
 for(int I=0;I<Site->Springs;++I)Spot(Site->SpringAt[I],11,Iris);
 for(int I=0;I<3;++I){Spot(Site->Defense[I],17,Ticket.Rank[I]?Mint:Rule);Spot(Site->Defense[I],7,Slate);}
 Spot(Site->Center,22,Mint);
 Spot(Site->Center,12,Core>35?Ink:Rose);
 for(const auto& B:F.Bots)Spot(B.Pos,B.Boss()?20:B.Breach.Active>0?14:9,
   B.Breach.Role==RedoubtWave::Carrier?Gold:B.Breach.Heading()?Rose:Mist);
 const auto P=F.GetActorLocation();
 const auto Here=Point(P),Facing=Point(P+F.GetControlRotation().Vector().GetSafeNormal2D()*768.);
 D.Line(float(Here.X),float(Here.Y),float(Facing.X),float(Facing.Y),4,Paper);
 Spot(P,12,Paper);
 D.Word(TEXT("Generator"),713,140,474,23,Mint);
 D.Word(Progress(),713,176,495,31,Paper);
 D.Word(TEXT("Rose raiders attack the core."),714,243,495,20,Rose);
 D.Word(TEXT("Stun the charge or step into the bolt."),714,276,495,20,Mist);
 D.Word(TEXT("A gold runner is worth six extra scrap."),714,309,495,20,Gold);
 D.Word(TEXT("Destroy it before its first shot."),714,342,495,20,Mist);
 D.Word(TEXT("Violet    Return spring"),714,395,495,20,Iris);
 D.Word(TEXT("Stand on it. Jump without aiming."),714,428,495,20,Mist);
 D.Word(TEXT("Mint    Generator and active defenses"),714,465,495,20,Mint);
 D.Word(TEXT("White line    Your position and heading"),714,499,495,20,Paper);
 D.Word(TEXT("Schematic    /    Walls and floors hidden"),714,574,495,18,Mist);
 D.Word(TEXT("B / Esc    Resume"),40,663,285,21,Mint);
 D.Word(TEXT("Y / F    Leave and restart this wave later"),746,663,496,19,Paper);
}

void FRedoubt::Results(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace RedoubtCard;
 FCard D(HUD,C);
 const bool Lost=F.Dead||!Cashed;
 const auto ToneNow=Lost?Rose:Receipt.Id>=0?Gold:Mint;
 D.Box(304,241,672,226,Dark);D.Box(304,241,672,4,ToneNow);
 D.Art(Lost?6:7,318,270,157,157);
 D.Word(F.Dead?(Core<=0?TEXT("Generator down"):TEXT("Regroup")):!Cashed?TEXT("Return to the Atlas"):
    Receipt.Final?TEXT("Redoubt held"):FString::Printf(TEXT("Wave %02d held"),Ticket.Wave),479,267,475,34,ToneNow);
 if(Lost){
  D.Word(F.Dead?TEXT("XP and gear kept. Retry this wave."):TEXT("This checkpoint remains open."),480,338,468,20,Paper);
  D.Word(F.Dead?TEXT("B / Esc    Return to your keep"):Message,480,384,469,18,Mist);
 }else{
  const bool Gear=Receipt.Id>=0;
  D.Word(Gear?FString(F.P->Gun(Receipt.Id).Name):FString::Printf(TEXT("Generator    %d%%    /    %d counters"),Core,Stops),479,320,472,21,Paper);
  D.Word(Gear?FString::Printf(TEXT("%s    +%d XP    +%d alloy"),F.P->GradeText(Receipt.Grade),Receipt.XP,Receipt.Alloy):
    FString::Printf(TEXT("+%d scrap    /    +%d bonus included"),Receipt.Scrap,Receipt.Extra),479,357,475,20,ToneNow);
  D.Word(F.SaveFail?TEXT("Save failed. Check available space."):Receipt.Final?TEXT("Returning to your keep"):TEXT("Next    Spend scrap and fortify"),479,411,473,17,F.SaveFail?Rose:Mist);
 }
}
