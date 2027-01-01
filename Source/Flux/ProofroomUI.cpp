#include "Proofroom.h"
#include "Glasswing.h"
#include "VocationTalents.h"
#include "VocationArts.h"
#include "RangeHouseDesk.h"
#include "PetTraits.h"
#include "Field.h"
#include "Hero.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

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
 if(GardenActive()){GardenView(HUD,F,Canvas,true);return;}
 if(ClassLabActive()){ClassLabView(HUD,F,Canvas,true);return;}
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
   D.Text(I?FString(TEXT("A copy of your current loadout.")):
    FString::Printf(TEXT("All %s guns at MK 3. Level 100."),*FString::FormatAsNumber(UFluxSave::GunCount())),X+23,366,19,Color);
   D.Text(I?TEXT("Keep your gear, spells and talents."):TEXT("MK 12 spells, all foci and catalysts."),X+23,398,18,Color);
  }
  if(F.P&&F.P->JourneyId==1)D.Text(TEXT("Y / R     THE REHEARSAL      35s combat drills with your Expedition kit"),184,472,19,Gold);
  D.Text(TEXT("D-PAD / ARROWS    Choose"),184,510,17,Soft);
  D.Text(TEXT("A / ENTER    Enter range"),565,510,17,Mint);
  D.Text(TEXT("B / ESC    Cancel"),933,510,17,White);
  return;
 }
 D.Box(45,29,1190,660,Ink);D.Box(45,29,1190,3,Mint);
 D.Text(TEXT("PRACTICE RANGE"),70,47,32,White);
 D.Text(Loan?FString::Printf(TEXT("LOAN   /   %d GUNS   /   UNSAVED"),F.P->Owned.Num()):FString(TEXT("MY KIT   /   UNSAVED")),370,59,16,Mint);
 auto Button=[&](FluxTitle::FRect R,const FString& Word,FLinearColor Hue,bool Pick=false,float Size=17){
  const bool Hot=RangeDesk::Inside(F.Pointer,R);
  D.Box(R.X,R.Y,R.W,R.H,Pick?Hue:Hot?Line:Panel);
  D.Box(R.X,R.Y,3,R.H,Hot||Pick?Hue:Line);
  D.Text(Word,R.Center(),R.Y+(R.H-Size*1.25f)*.5f,Size,Pick?Ink:Hot?White:Hue,true);
 };
 Button(RangeDesk::Leave,TEXT("VIEW / BACKSPACE    Exit range"),White);
 Button(RangeDesk::ClassLab,TEXT("START / C    Class Lab"),Gold);
 D.Text(TEXT("UP / DOWN     ACTIVITY"),70,98,15,Soft);
 for(int I=0;I<RangeHouse::Lanes;++I){
  const auto Rect=RangeDesk::Lane(I);
  const bool Pick=!Next.Wing&&I==Next.Lane,Hover=RangeDesk::Inside(F.Pointer,Rect);
  const FProofSetup Row{I,Next.Distance};
  const auto Hue=Row.Drill()?Mint:Gold;
  D.Box(Rect.X,Rect.Y,Rect.W,Rect.H,Pick?Hue:Hover?Line:Panel);
  D.Text(FString::Printf(TEXT("%02d"),I+1),84,Rect.Y+11,15,Pick?Ink:Hue);
  D.Text(Row.Name(),120,Rect.Y+8,20,Pick?Ink:White);
  D.Text(Row.Drill()?TEXT("20 s"):TEXT("10 s"),300,Rect.Y+11,15,Pick?Ink:Soft,true);
 }
 if(Loan)Button(RangeDesk::Garden,TEXT("R3 / G     Spell Garden"),Mint,false,16);
 D.Text(TEXT("LB / RB    Q / E     FAMILY"),365,104,15,Soft);
 D.Text(TEXT("Stick left or right    /    PgUp or PgDn    Skip 8"),573,104,14,Soft);
 const auto& Gun=F.P->Gun(Preview);
 const TCHAR* EditTexts[]={TEXT("-8"),TEXT("<"),TEXT(">"),TEXT("+8")};
 for(int I=0;I<4;++I)Button(RangeDesk::Model(I),EditTexts[I],White);
 const FString GunName=Gun.Name;
 D.Text(GunName,621,143,GunName.Len()>22?17:21,White,true);
 Button(RangeDesk::Variant(0),TEXT("<"),Soft);
 Button(RangeDesk::Variant(1),TEXT(">"),Soft);
 int K=0,N=0;
 for(int Id:F.P->Owned)if(F.P->Gun(Id).Model==Gun.Model){++N;if(Id==Preview)K=N;}
 D.Text(FString::Printf(TEXT("L3 / V    Variant %d of %d     /     Family %d"),K,N,Gun.Model+1),481,194,16,Mint);
 D.Text(Next.Lane==RangeHouse::Close?TEXT("FIXED MELEE DISTANCE"):TEXT("LEFT / RIGHT    STARTING LINE"),908,104,15,Soft);
 if(Next.Lane==RangeHouse::Close){
  D.Box(908,137,301,42,Panel);D.Text(TEXT("2 m    /    Close quarters"),1059,145,18,Gold,true);
 }else for(int I=0;I<3;++I){
  const FProofSetup Row{Next.Lane,I};
  Button(RangeDesk::Distance(I),FString::Printf(TEXT("%d m"),Row.Meters()),Gold,I==Next.Distance);
 }
 D.Text(FString::Printf(TEXT("%d base mag   /   %d %s   /   %.1f s reload"),Gun.Mag,Gun.Pellets,
   Gun.Pellets==1?TEXT("pellet"):TEXT("pellets"),Gun.Reload),908,194,15,Soft);
 D.Box(365,234,845,70,Panel);
 D.Text(Next.Tip(),380,241,18,White);
 D.Text(FString::Printf(TEXT("Kit %s    /    %s    /    %s  +  %s    /    %s"),
   Slot?TEXT("B"):TEXT("A"),Crew::Name(F.P->Hero),F.P->SpellName(F.P->SpellSlot(0)),
   F.P->SpellName(F.P->SpellSlot(1)),F.P->RitualName(F.P->RitualSlot)),380,272,16,Soft);
 for(int I=0;I<2;++I){
  const int X=365+428*I;
  const auto Tint=I?Gold:Mint;
  D.Box(X,319,417,183,Panel);D.Box(X,319,417,I==Slot?4:1,I==Slot?Tint:Line);
  D.Text(I?TEXT("B"):TEXT("A"),X+16,331,24,Tint);
  const auto& R=Runs[I];const auto& S=R.Score;
  if(!S.Done||!F.ProofKits.IsValidIndex(I)||!F.ProofKits[I]){
   D.Text(I==Slot?TEXT("Active kit"):TEXT("Comparison kit"),X+51,334,20,White);
   D.Text(I==Slot?TEXT("Start a run, then fire, cast or strike."):TEXT("Switch kits to test a different build."),X+16,382,17,Soft);
   D.Text(TEXT("A complete run saves a result until exit."),X+16,419,16,Soft);
   continue;
  }
  const auto* P=F.ProofKits[I].Get();
  D.Text(FString::Printf(TEXT("%s    /    MK %d"),P->Gun(R.Gun).Name,P->GunLevel(R.Gun)),X+51,334,18,White);
  D.Text(Lane(R.Setup)+TEXT("    /    ")+Crew::Name(R.Hero),X+16,363,15,Tint);
  const bool Drill=R.Setup.Drill();
  const FString MarksLabel=FString::Printf(TEXT("%d / %d"),R.Marks.Points,RangeHouse::Total(R.Setup.Lane));
  const TCHAR* Names[]={Drill?TEXT("TAGS"):TEXT("BURST"),TEXT("DPS"),TEXT("AIM"),Drill?TEXT("STREAK"):TEXT("SPELLS")};
  const FString Values[]={Drill?MarksLabel:Number(S.Burst),S.RateLabel(),Accuracy(S),
    Drill?FString::FromInt(R.Marks.Best):Number(S.Spells)};
  for(int J=0;J<4;++J){
   D.Text(Names[J],X+16+99*J,395,14,Soft);
   D.Text(Values[J],X+16+99*J,416,20,White);
  }
  D.Text(FString::Printf(TEXT("%d / %d direct    /    %d crits    /    %d casts"),S.Hits,S.Shots,S.Crits,S.Casts),X+16,464,15,Soft);
 }
 FString Compare=TEXT("Match activity and distance to compare two builds. Timing starts on your first attack.");
 if(Runs[0].Score.Done&&Runs[1].Score.Done){
  if(!Runs[0].Setup.Same(Runs[1].Setup))Compare=TEXT("Match activity and distance before comparing results.");
  else Compare=FString::Printf(TEXT("B minus A     /     %+.1f DPS     /     %+.1f%% accuracy     /     %+.0f spell damage"),
   Runs[1].Score.DisplayRate()-Runs[0].Score.DisplayRate(),Runs[1].Score.Accuracy()-Runs[0].Score.Accuracy(),
   Runs[1].Score.Spells-Runs[0].Score.Spells);
 }
 D.Text(Compare,365,518,17,Mint);
 Button(RangeDesk::Wings,Next.Wing==Glasswing::Glass?TEXT("GLASSWING    /    RT or H for Bellwing    /    UP or DOWN for activities"):
  Next.Wing==Glasswing::Bell?TEXT("BELLWING    /    RT or H to restore plates    /    UP or DOWN for activities"):
  TEXT("RT / H    Train against Glasswing and Bellwing"),Mint,Next.Wing!=0,15);
 Button(RangeDesk::Begin,TEXT("A / ENTER     Start fresh"),Mint,true,19);
 Button(RangeDesk::Switch,TEXT("X     Switch A or B"),White);
 Button(RangeDesk::Again,TEXT("Y / R     Replay kit"),Runs[Slot].Score.Done?White:Soft);
 Button(RangeDesk::Resume,TEXT("B / ESC     Resume"),White);
 D.Text(TEXT("ON THE LINE       RIGHT / M    Range desk       MENU / TAB    Armory       LT + RIGHT / N    Gunsmith       LT + LEFT / B    Melee"),640,651,15,Soft,true);
}

void FProofRoom::DrawScore(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
 using namespace ProofUI;
 FGrid D(HUD,Canvas);
 if(Exercise.Enabled){Exercise.Score(*HUD,F,*Canvas);return;}
 if(GardenActive()){GardenView(HUD,F,Canvas,false);return;}
 if(ClassLabActive()){ClassLabView(HUD,F,Canvas,false);return;}
 const float X=30-D.X,Y=28-D.Y;
 const auto& S=Current;
 const auto Tint=Slot?Gold:Mint;
 const bool Drill=Setup.Drill();
 // Distant metal signal blades can disappear against the turbine wheels.
 // Keep a fixed-size high contrast pointer over the active signal.
 if(Drill&&!S.Done&&Setup.Lane!=RangeHouse::Close){
  for(int I=0;I<FMath::Min(RangeHouse::MaxBots,F.Bots.Num());++I){
   const int Event=Shown[I];
   if(Event<0||F.Bots[I].Pos.Z< -1400.)continue;
   const FVector Point=HUD->Project(F.Bots[I].At(221));
   if(Point.Z<=0.||Point.X<20*D.U||Point.X>Canvas->SizeX-20*D.U||
      Point.Y<31*D.U||Point.Y>Canvas->SizeY-45*D.U)continue;
   const bool Tagged=Marks.Won(Event);
   const auto W=RangeHouse::Window(Setup.Lane,Event);
   const float Fill=Tagged?1.f:FMath::Clamp(1.f-float(W.Phase(S.Elapsed)),0.f,1.f);
   const float A=float(Point.X),B=float(Point.Y)-18*D.U;
   const auto Signal=Tagged?Mint:Gold;
   HUD->DrawRect(Ink,A-16*D.U,B-9*D.U,32*D.U,6*D.U);
   HUD->DrawRect(Signal,A-15*D.U,B-8*D.U,30*D.U*Fill,4*D.U);
   for(int Pass=0;Pass<2;++Pass){
    const float Stroke=(Pass?2.8f:5.f)*D.U;
    const auto Hue=Pass?Signal:Ink;
    const float Pick=Tagged?-2.f:0.f;
    HUD->DrawLine(A-(Tagged?6.f:8.f)*D.U,B+(Tagged?3.f:1.f)*D.U,A+Pick*D.U,B+8*D.U,Hue,Stroke);
    HUD->DrawLine(A+Pick*D.U,B+8*D.U,A+8*D.U,B+(Tagged?-1.f:1.f)*D.U,Hue,Stroke);
   }
  }
 }
 D.Box(X,Y,300,213,Ink);D.Box(X,Y,4,213,Tint);
 D.Text(FString(Slot?TEXT("B    /    "):TEXT("A    /    "))+Lane(Setup),X+17,Y+12,18,Tint);
 FString Status=!S.Started?FString(TEXT("ATTACK TO BEGIN")):S.Done?FString(TEXT("RUN COMPLETE")):
    FString::Printf(TEXT("%.1f   /   %.0f s"),S.Elapsed,S.Limit);
 if(Drill&&S.Done&&Marks.Perfect(Setup.Lane))Status=TEXT("PERFECT RUN");
 else if(!S.Done&&S.Started&&Setup.Lane==RangeHouse::Horde)Status+=FString::Printf(TEXT("   /   Rush %d of 5"),1+int(S.Elapsed/4.));
 D.Text(Status,X+17,Y+41,17,White);
 D.Box(X+17,Y+69,264,4,Line);D.Box(X+17,Y+69,264*float(S.Elapsed/S.Limit),4,Tint);
 D.Text(Drill?TEXT("TAGS"):TEXT("FIRST 1s"),X+17,Y+85,14,Soft);
 D.Text(Drill?TEXT("BEST STREAK"):S.Done?TEXT("10s DPS"):TEXT("TOTAL"),X+162,Y+85,14,Soft);
 D.Text(Drill?FString::Printf(TEXT("%d / %d"),Marks.Points,RangeHouse::Total(Setup.Lane)):Number(S.Burst),X+17,Y+105,24,White);
 D.Text(Drill?FString::FromInt(Marks.Best):S.Done?S.RateLabel():Number(S.Damage),X+162,Y+105,24,White);
 D.Text(FString::Printf(TEXT("Direct   %d / %d   (%s)"),S.Hits,S.Shots,*Accuracy(S)),X+17,Y+144,17,White);
 FString Lower=FString::Printf(TEXT("Spells    %d casts    /    %s dmg"),S.Casts,*Number(S.Spells));
 if(Drill){
  if(!S.Started){
   const TCHAR* Hints[]={TEXT("Hit the pop-ups"),TEXT("Aim for the head"),TEXT("Follow the amber signal"),TEXT("Stop each rush"),TEXT("R3 / X    Melee strike")};
   Lower=Hints[Setup.Lane-RangeHouse::Reflex];
  }else if(!S.Done&&S.Elapsed-MarkTime<.42&&!Note.IsEmpty())Lower=Note;
  else if(Setup.Lane==RangeHouse::Reflex&&Marks.Points)Lower=FString::Printf(TEXT("Mean reaction    %d ms"),Marks.MeanMs());
  else Lower=FString::Printf(TEXT("Missed   %d   /   Crits   %d"),Marks.Missed,S.Crits);
 }
 if(Setup.Wing&&F.Bots.Num())Lower=Glasswing::Progress(F.Bots[0],S.Started,S.Done);
 D.Text(Lower,X+17,Y+176,16,Drill?Tint:Soft);
 D.Box(X,Y+218,300,33,Ink);
 D.Text(S.Done?TEXT("RIGHT / M    Compare or reset"):TEXT("RIGHT / M    Range desk"),X+17,Y+225,16,Tint);
 const auto& Deck=F.SkySteps;
 if(Deck.Lesson&&!Pending&&!S.Interrupted)
 {
  const bool Started=Deck.Targets>0||Deck.Last>=0;
  const bool Faced=F.GetActorLocation().X< -159.||F.GetControlRotation().Vector().X<-.45;
  if(Started||Faced)
  {
   const int32 StepsHit=FMath::Clamp(Deck.Targets,0,3);
   const bool Done=StepsHit==3;
   const bool Ready=Deck.Last==StepsHit;
   const FLinearColor Lamp=Done?Gold:Mint;
   D.Box(X,Y+256,300,69,Ink);
   D.Box(X,Y+256,4,69,Lamp);
   const auto Line1=Done?FString::Printf(TEXT("SKYSTEP   /   3 HITS      %.2fs"),Deck.FinishAt):
     FString::Printf(TEXT("SKYSTEP    /    %d OF 3"),StepsHit);
   D.Text(Line1,X+17,Y+262,16,Lamp);
   const auto Hint=Done?FString(TEXT("All three platforms cleared")):S.Done?FString(TEXT("Try again from the range desk")):
     Ready?FString(TEXT("Shoot the plate from here")):FString::Printf(TEXT("A / SPACE    Jump to step %d"),StepsHit+1);
   D.Text(Hint,X+17,Y+284,15,White);
   for(int I=0;I<3;++I)D.Box(X+17+I*90,Y+311,84,4,I<StepsHit?Lamp:I==StepsHit&&Ready?Gold:Line);
  }
 }
}

void FProofRoom::GardenView(AFluxHUD* HUD,AField& F,UCanvas* Canvas,bool Desk)const
{
 using namespace ProofUI;
 if(!F.P)return;
 FGrid D(HUD,Canvas);
 if(!Desk){
  const float X=30-D.X,Y=28-D.Y;
  const auto& M=F.Magic;
  const auto& Clock=M.Canticle.Clock;
  int Paid=0;
  for(int N:M.Casts)Paid+=N;
  D.Box(X,Y,300,213,Ink);D.Box(X,Y,4,213,Mint);
  D.Text(TEXT("SPELL GARDEN     /     FREE PLAY"),X+16,Y+11,16,Mint);
  D.Text(FString(TEXT("LT + LB / 1    "))+F.P->SpellName(F.P->SpellSlot(0)),X+16,Y+39,17,White);
  D.Text(FString(TEXT("LT + RB / 2    "))+F.P->SpellName(F.P->SpellSlot(1)),X+16,Y+64,17,White);
  const bool CanLink=Clock.Open()&&(Clock.Ready||F.HeroCD<Clock.Left);
  const FString Prompt=CanLink?FString::Printf(TEXT("%s    %.1f s"),Clock.Ready?F.P->SpellName(Clock.Finish):TEXT("Power   DOWN / Z"),Clock.Left):
   F.HeroCD>0?FString(TEXT("Repeat a cast for a recast")):FString(TEXT("Cast  >  Power  >  Other spell"));
  D.Text(Prompt,X+16,Y+92,18,Gold);
  D.Box(X+16,Y+119,264,3,Line);
  if(CanLink)D.Box(X+16,Y+119,264*float(Clock.Left/Canticles::Window),3,Gold);
  D.Text(FString::Printf(TEXT("%d casts    /    %d recasts"),Paid,M.Recasts[0].Releases+M.Recasts[1].Releases),X+16,Y+134,17,White);
  D.Text(FString::Printf(TEXT("%d canticles    /    %d bond arts"),M.Canticle.Releases,F.Pets.Art.Releases),X+16,Y+158,17,White);
  D.Text(FString::Printf(TEXT("%d pet hits    /    %d spell links"),F.Pets.Contacts,F.Pets.Answers),X+16,Y+183,16,Soft);
  D.Box(X,Y+218,300,33,Ink);D.Text(TEXT("RIGHT / M    Change spells or pet"),X+16,Y+225,16,Mint);
  return;
 }
 const auto& Pick=Garden.Draft;
 if(!Pick.Valid())return;
 const auto& Pet=FieldPet::Card(Pick.Pet);
 const auto& Art=FieldPet::Arts::Card(Pick.Pet);
 const auto& Pair=Canticles::Cards[Pick.Right];
 D.Box(45,29,1190,660,Ink);D.Box(45,29,1190,3,Mint);
 D.Text(TEXT("SPELL GARDEN"),70,47,32,White);
 D.Text(TEXT("UNSCORED    /    MK 12 SPELLS    /    BOND 12"),371,59,16,Mint);
 D.Text(TEXT("Pick two spells and a partner. Your range kits and records stay on the desk."),70,99,20,Soft);
 auto Button=[&](FluxTitle::FRect R,const FString& Word,FLinearColor Hue,bool ActiveKey=false,float Size=17){
  const bool Hot=RangeDesk::Inside(F.Pointer,R);
  D.Box(R.X,R.Y,R.W,R.H,ActiveKey?Hue:Hot?Line:Panel);
  D.Box(R.X,R.Y,3,R.H,ActiveKey||Hot?Hue:Line);
  D.Text(Word,R.Center(),R.Y+(R.H-Size*1.25f)*.5f,Size,ActiveKey?Ink:Hot?White:Hue,true);
 };
 Button(RangeDesk::Leave,TEXT("VIEW / BACKSPACE    Exit range"),White);
 D.Text(TEXT("UP / DOWN    Choose row       LEFT / RIGHT    Change"),80,143,16,Soft);
 const TCHAR* Labels[]={TEXT("LT + LB    /    1"),TEXT("LT + RB    /    2"),TEXT("PARTNER"),TEXT("FIVE TARGETS")};
 const TCHAR* Layouts[]={TEXT("Cluster    /    8 m"),TEXT("Close    /    3 m"),TEXT("Moving flanks    /    10 m")};
 for(int Row=0;Row<SpellGarden::Rows;++Row){
  const bool Selected=Garden.Cursor==Row;
  const auto Rect=RangeDesk::Plot(Row,0);
  const auto Hue=Selected?Mint:Soft;
  D.Box(138,Rect.Y,389,Rect.H,Selected?Line:Panel);
  Button(Rect,TEXT("<"),Hue,Selected,21);
  Button(RangeDesk::Plot(Row,1),TEXT(">"),Hue,Selected,21);
  D.Text(Labels[Row],156,Rect.Y+6,15,Hue);
  const FString Value=Row<2?FString(F.P->SpellName(Row?Pick.Right:Pick.Left)):
   Row==2?FString::Printf(TEXT("%s   /   %s"),ANSI_TO_TCHAR(Pet.Name),ANSI_TO_TCHAR(Pet.Type)):FString(Layouts[Pick.Layout]);
  D.Text(Value,156,Rect.Y+26,24,White);
  if(Row==2){
   const auto InkPet=FPetTeam::Ink(Pick.Pet);
   D.Box(452,Rect.Y+2,70,64,Ink);
   D.Box(452,Rect.Y+2,2,64,InkPet);
   if(auto* Portrait=FPetDesk::Picture(Pick.Pet))
    HUD->DrawTexture(Portrait,(D.X+457)*D.U,(D.Y+Rect.Y+4)*D.U,60*D.U,60*D.U,0,0,1,1);
  }
 }
 D.Box(617,143,593,389,Panel);
 D.Text(TEXT("RECAST    /    Tap the same spell again after 0.45 s"),640,157,17,Mint);
 for(int I=0;I<2;++I){
  const auto& Card=SpellRecast::Cards[I?Pick.Right:Pick.Left];
  const float Y=190+59.f*I;
  D.Text(FString::Printf(TEXT("%d    %s     /     %d mana"),I+1,ANSI_TO_TCHAR(Card.Name),Card.Mana),640,Y,19,White);
  D.Text(ANSI_TO_TCHAR(Card.Effect),677,Y+25,17,Soft);
 }
 D.Box(640,309,541,2,Line);
 D.Text(TEXT("CANTICLE    /    1   >   DOWN or Z   >   2"),640,322,17,Gold);
 D.Text(ANSI_TO_TCHAR(Pair.Name),640,350,21,White);
 D.Text(ANSI_TO_TCHAR(Pair.Effect),640,379,17,Soft);
 D.Box(640,411,541,2,Line);
 D.Text(TEXT("BOND ART    /    Start one charge from full"),640,424,17,Mint);
 D.Text(ANSI_TO_TCHAR(Art.Name),640,451,21,White);
 D.Text(ANSI_TO_TCHAR(Art.Guide),640,481,17,Soft);
 Button(RangeDesk::Garden,TEXT("R3 / G     Back to range"),Mint,false,16);
 Button(RangeDesk::Begin,TEXT("A / ENTER     Start fresh"),Mint,true,19);
 Button(RangeDesk::Switch,TEXT("X     Swap spells"),White);
 Button(RangeDesk::Again,TEXT("Y / R     Defaults"),White);
 Button(RangeDesk::Resume,TEXT("B / ESC     Resume"),White);
 D.Text(TEXT("ON THE LINE       RIGHT / M    Garden desk       LT + UP / G    Spellbook       UP / K   then   RT / P    Pet skills"),640,651,16,Soft,true);
}

void FProofRoom::ClassLabView(AFluxHUD* HUD,AField& F,UCanvas* Canvas,bool Desk)const
{
 using namespace ProofUI;
 namespace C=FluxClasses;
 namespace L=FluxClassLab;
 namespace T=FluxTalents;
 using S=T::EStat;
 FGrid D(HUD,Canvas);
 const auto& Work=Lab.Desk;
 const auto& Pick=Desk?Work.Current():Lab.Running;
 const auto& Role=C::Roster[Pick.Role];
 const int Allow=F.P->ClassPoints(Pick.Role);
 const auto Tree=Pick.Build(Allow);
 auto Label=[](const char* Value){return FString(ANSI_TO_TCHAR(Value));};
 const auto Tint=Work.Seat?Gold:Mint;
 const TCHAR* Seat=Work.Seat?TEXT("B"):TEXT("A");
 if(!Desk){
  const float X=30-D.X,Y=28-D.Y;
  const auto& M=Lab.Round.Feedback;
  const auto& Run=Current;
  D.Box(X,Y,300,213,Ink);D.Box(X,Y,4,213,Tint);
  D.Text(FString::Printf(TEXT("CLASS LAB %s   /   %s"),Seat,*Label(Role.Name)),X+16,Y+11,17,Tint);
  const FString Title=Run.Done?FString(TEXT("15 s sample saved")):!Run.Started?FString(TEXT("Attack to start    /    15 s")):
   FString::Printf(TEXT("%.1f s    /    %s"),Run.Limit-Run.Elapsed,*Label(L::Title(Pick.Layout)));
  D.Text(Title,X+16,Y+39,17,White);
  D.Box(X+16,Y+66,266,4,Line);
  D.Box(X+16,Y+66,266*float(Run.Elapsed/Run.Limit),4,Tint);
  D.Text(Run.Done?TEXT("DPS"):TEXT("DAMAGE"),X+16,Y+82,14,Soft);
  D.Text(TEXT("COMBOS"),X+124,Y+82,14,Soft);
  D.Text(TEXT("APEX"),X+224,Y+82,14,Soft);
  D.Text(Run.Done?Run.RateLabel():Number(Run.Damage),X+16,Y+100,23,White);
  D.Text(FString::FromInt(M.Links),X+124,Y+100,23,White);
  D.Text(FString::FromInt(M.Apex),X+224,Y+100,23,White);
  const bool Recent=M.Last>=0&&Run.Elapsed-M.LastTime<1.75;
  D.Text(Recent?FString(TEXT("Triggered    /    "))+Label(T::Node(Pick.Role,M.Last).Name):
   FString::Printf(TEXT("Activations  %d   /   Breaks  %d"),M.Procs,M.Breaks),X+16,Y+136,16,Recent?Tint:Soft);
  D.Text(TEXT("Hold Y + LB / X / RB    or    4 / 5 / 6"),X+16,Y+160,15,White);
  const bool Warn=Pick.Layout==L::Close&&Run.Live()&&Lab.Round.Next<Run.Limit;
  D.Text(Warn?FString::Printf(TEXT("Guard test in %.1f s   /   M   Desk"),FMath::Max(0.,Lab.Round.Next-Run.Elapsed)):
    FString(TEXT("RIGHT / M    Class Lab desk")),X+16,Y+184,15,Warn?Gold:Soft);
  return;
 }
 auto Button=[&](FluxTitle::FRect R,const FString& Word,FLinearColor Hue,bool Picked=false,float Size=17){
  const bool Hot=RangeDesk::Inside(F.Pointer,R);
  D.Box(R.X,R.Y,R.W,R.H,Picked?Hue:Hot?Line:Panel);
  D.Box(R.X,R.Y,3,R.H,Hot||Picked?Hue:Line);
  D.Text(Word,R.Center(),R.Y+(R.H-Size*1.25f)*.5f,Size,Picked?Ink:Hot?White:Hue,true);
 };
 D.Box(45,29,1190,660,Ink);D.Box(45,29,1190,3,Tint);
 D.Text(FString(TEXT("CLASS LAB    /    "))+Seat,70,47,32,White);
 D.Text(TEXT("15 s samples    /    No XP or loot"),370,58,16,Tint);
 Button(RangeDesk::ClassLab,TEXT("START / C   Back to range"),Gold,false,16);
 Button(RangeDesk::Leave,TEXT("VIEW / BACKSPACE    Exit range"),White);
 D.Text(TEXT("UP / DOWN    Choose row         LEFT / RIGHT    Change         Page keys or left stick to skip eight operators or classes"),76,104,17,Soft);
 const bool Saved=SavedBuild(F)&&SavedBuild(F)->ProfileSlot!=INDEX_NONE;
 const TCHAR* Source=Saved?TEXT("Slot gear and class rank"):TEXT("Starter gear and class rank");
 const TCHAR* Labels[]={TEXT("KIT"),TEXT("OPERATOR    /    DOWN OR Z"),TEXT("CLASS    /    LT + Y OR 3"),TEXT("TRAINING"),TEXT("TARGETS")};
 for(int I=0;I<L::Rows;++I){
  const bool Here=Work.Cursor==I;
  const auto Hue=Here?Tint:Soft;
  const auto Frame=RangeDesk::LabArrow(I,0);
  Button(Frame,TEXT("<"),Hue,Here,21);
  Button(RangeDesk::LabArrow(I,1),TEXT(">"),Hue,Here,21);
  D.Box(130,Frame.Y,394,Frame.H,Here?Line:Panel);
  D.Text(Labels[I],146,Frame.Y+7,14,Hue);
  FString Display;
  switch(I){
   case 0:Display=Work.Loan()?FString(TEXT("Loan    /    Rank 30, 20 points")):FString(Source);break;
   case 1:Display=FString::Printf(TEXT("%s    /    %s"),Crew::Name(Pick.Hero),Crew::Power(Pick.Hero));break;
   case 2:Display=Label(Role.Name);break;
   case 3:Display=FString::Printf(TEXT("%s    /    %d of %d"),Pick.Branch==L::Custom?TEXT("My tree"):*Label(T::Branch(Pick.Role,Pick.Branch)),C::Spent(Tree),Allow);break;
   default:Display=FString::Printf(TEXT("%s    /    %d"),*Label(L::Title(Pick.Layout)),L::Count(Pick.Layout));break;
  }
  D.Text(Display,146,Frame.Y+27,Display.Len()>29?19:22,White);
 }
 D.Box(608,148,602,161,Panel);D.Box(608,148,602,3,Tint);
 const float ActiveTime=Role.Duration*(1+.01f*T::Stat(Pick.Role,Tree,S::Life));
 const float Cool=Role.Cooldown*(1-.01f*T::Stat(Pick.Role,Tree,S::Haste));
 const int Grade=F.P->ClassRank(Pick.Role);
 const int Power=FluxMastery::Strength(Grade)+T::Stat(Pick.Role,Tree,S::Power);
 D.Text(Label(Role.Power),623,161,23,White);
 D.Text(FString::Printf(TEXT("Rank %d    /    +%d%% power"),Grade,Power),982,165,17,Tint);
 D.Text(Label(Role.Summary),623,195,17,Soft);
 const int Free=Allow-C::Spent(Tree);
 D.Text(FString::Printf(TEXT("%.1f s active     /     %.1f s cooldown     /     %d training point%s free"),
  ActiveTime,Cool,Free,Free==1?TEXT(""):TEXT("s")),623,222,16,White);
 const int XP=SavedBuild(F)?SavedBuild(F)->Vocation.XP(Pick.Role):0;
 const int Actual=FluxMastery::Rank(XP);
 D.Text(FString::Printf(TEXT("%s    /    Rank %d    /    %d class XP    /    Read only"),Saved?TEXT("Your slot"):TEXT("Starter"),Actual,XP),623,250,16,Tint);
 D.Text(Label(L::Tip(Pick.Layout)),623,278,16,Gold);
 for(int I=0;I<L::Seats;++I){
  const auto& R=Lab.Results[I];
  const auto Hue=I?Gold:Mint;
  const int X=608+I*306;
  D.Box(X,321,296,177,Panel);D.Box(X,321,296,Work.Seat==I?4:1,Hue);
  D.Text(I?TEXT("B"):TEXT("A"),X+14,333,22,Hue);
  if(!R.Score.Done){
   D.Text(TEXT("No sample yet"),X+46,336,18,White);
   D.Text(I?TEXT("Compare another setup."):TEXT("Attack to start the timer."),X+14,380,17,Soft);
   D.Text(TEXT("Complete all 15 seconds."),X+14,410,16,Soft);
   continue;
  }
  D.Text(FString::Printf(TEXT("%s   /   %s"),*Label(C::Roster[R.Role].Name),Crew::Name(R.Hero)),X+46,336,17,White);
  D.Text(FString::Printf(TEXT("%s    /    Rank %d    /    %d points"),R.Loan?TEXT("Loan"):TEXT("Base"),R.Grade,R.Points),X+14,364,15,Soft);
  D.Text(Label(L::Title(R.Pattern)),X+14,390,16,Hue);
  int CountPins=0;
  for(int C0=0;C0<C::Cols;++C0)if(C::Pin(R.Focus,C0))++CountPins;
  D.Text(CountPins?FString::Printf(TEXT("%d pinned"),CountPins):FString(TEXT("Auto")),X+207,390,14,Soft);
  D.Text(R.Score.RateLabel()+TEXT(" DPS"),X+14,412,23,White);
  D.Text(FString::Printf(TEXT("Combos  %d    /    Apex triggers  %d"),R.Feedback.Links,R.Feedback.Apex),X+14,443,15,Soft);
  D.Text(FString::Printf(TEXT("Activations  %d    /    Breaks  %d"),R.Feedback.Procs,R.Feedback.Breaks),X+14,466,15,Soft);
 }
 const auto& A=Lab.Results[0];const auto& B=Lab.Results[1];
 const FString Compare=!A.Score.Done||!B.Score.Done?FString(TEXT("Samples stay in this lab. The main range keeps its own A and B.")):
  A.Pattern!=B.Pattern?FString(TEXT("Use the same target layout to compare both samples.")):
  FString::Printf(TEXT("B minus A     /     DPS  %+.1f     /     Combos  %+d     /     Apex triggers  %+d"),
   B.Score.DisplayRate()-A.Score.DisplayRate(),B.Feedback.Links-A.Feedback.Links,B.Feedback.Apex-A.Feedback.Apex);
 D.Text(Compare,609,513,16,Tint);
 // The strip previews the same sane, trained pins that ClassLoad will
 // apply. Untrained loan columns have only a base cast, never a free pin.
 const int Pins=Pick.Focus(Allow);
 constexpr const TCHAR* Keys[]={TEXT("Y+LB / 4"),TEXT("Y+X / 5"),TEXT("Y+RB / 6")};
 for(int J=0;J<C::Cols;++J){
  const int X=75+380*J,N=C::FocusNode(Tree,Pins,J);
  const auto& Art=FluxArts::Art(Pick.Role,J);
  const auto Color=N>=0?Tint:Soft;
  D.Box(X,541,374,26,Panel);
  D.Text(Keys[J],X+8,546,14,Color);
  D.Text(Label(Art.Label),X+82,545,15,N>=0||Work.Loan()?White:Soft);
  D.Text(N>=0?Label(FluxArts::FocusName(Pick.Role,N)):FString(Work.Loan()?TEXT("Loan preview"):TEXT("Locked")),
    X+235,546,14,C::Pin(Pins,J)>0?Gold:Soft);
 }
 Button(RangeDesk::Begin,TEXT("A / ENTER    Start fresh"),Tint,true,19);
 Button(RangeDesk::Switch,TEXT("X    Switch A or B"),White);
 Button(RangeDesk::Again,TEXT("Y / R    Edit skill tree"),White);
 Button(RangeDesk::Resume,TEXT("B / ESC    Resume"),White);
 D.Text(TEXT("RIGHT / M    Lab desk       MENU / TAB    Armory       LT + Y / 3    Class power       DOWN / Z    Hero       RB / V    Pin in tree"),640,651,15,Soft,true);
}
