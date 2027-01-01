#include "PetDesk.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

namespace PetIcons
{
 const TCHAR* Condition(FieldPet::EWhen When){
  using W=FieldPet::EWhen;
  switch(When){
   case W::Warning:return TEXT("Foe winding up");
   case W::Dodge:return TEXT("Within 4s of an evade");
   case W::Low:return TEXT("Below half health");
   case W::Hurt:return TEXT("Recently hit");
   case W::Pack:return TEXT("Another foe within 6 m");
   case W::Close:return TEXT("Target within 7 m");
   case W::Dry:return TEXT("Magazine at 35% or less");
   case W::Aim:return TEXT("While aiming");
   case W::Reload:return TEXT("Within 4s of a reload");
   case W::Cast:return TEXT("Within 4s of a cast");
   case W::Healthy:return TEXT("At 80% health or more");
   case W::Spent:return TEXT("At half mana or less");
   case W::Far:return TEXT("Target at least 14 m away");
   case W::Wounded:return TEXT("Target at 40% HP or less");
   case W::Boss:return TEXT("Against a boss");
   case W::Armor:return TEXT("Against an armored foe");
   default:return TEXT("Every assist");
  }
 }
 FString Description(const FieldPet::FTalent& T,int Rank){
  using S=FieldPet::EStat;
  const float V=T.Value*Rank;
  switch(T.Effect){
   case S::Power:return FString::Printf(TEXT("+%.0f%% pet damage"),100*V);
   case S::Stun:return FString::Printf(TEXT("+%.2fs stun on regular foes"),V);
   case S::Echo:return FString::Printf(TEXT("Second hit at %.0f%% damage"),100*V);
   case S::Guard:return FString::Printf(TEXT("+%.0f%% HP as shield floor"),V);
   case S::Screen:return FString::Printf(TEXT("Erase %.0f incoming %s"),V,V>1?TEXT("bolts"):TEXT("bolt"));
   case S::Mend:return FString::Printf(TEXT("Heal recovers %.1fs"),V);
   case S::Chain:return FString::Printf(TEXT("+%.0f nearby %s"),V,V>1?TEXT("targets"):TEXT("target"));
   case S::Evade:return FString::Printf(TEXT("Evade recovers %.2fs"),V);
   case S::Mark:return FString::Printf(TEXT("Mark for +%.0f%% damage"),V);
   case S::Rounds:return FString::Printf(TEXT("Fill +%.0f%% of magazine"),V);
   case S::Tempo:return FString::Printf(TEXT("Next assist %.2fs sooner"),V);
   case S::Cure:return FString::Printf(TEXT("Restore +%.0f%% max HP"),V);
   case S::Mana:return FString::Printf(TEXT("Restore +%.0f mana"),V);
   case S::Nova:return FString::Printf(TEXT("Nova recovers %.1fs"),V);
   case S::Duration:return FString::Printf(TEXT("Extend mark by %.1fs"),V);
   case S::Chill:return FString::Printf(TEXT("Extend chill by %.2fs"),V);
   case S::Cinders:return FString::Printf(TEXT("+%.0f fire %s"),V,V>1?TEXT("pulses"):TEXT("pulse"));
   case S::Soak:return FString::Printf(TEXT("Extend soak by %.2fs"),V);
   case S::Breach:return FString::Printf(TEXT("+%.0f%% mark vs armor"),V);
   case S::Daze:return FString::Printf(TEXT("+%.2fs blind on regular foes"),V);
   case S::Drain:return FString::Printf(TEXT("+%.1f%% HP on a landed hit"),V);
   default:return {};
  }
 }
 const TCHAR* Extra(FieldPet::EStat Effect){
  using S=FieldPet::EStat;
  switch(Effect){
   case S::Guard:return TEXT("Keeps a stronger shield.");
   case S::Mark:return TEXT("Main foe, 3.2s base duration.");
   case S::Screen:return TEXT("Within 5.4 m, line of sight.");
   case S::Chain:return TEXT("Six metres. 65% damage.");
   case S::Echo:return TEXT("After 0.62s. No extra healing.");
   case S::Stun:return TEXT("Cannot stop a warden.");
   case S::Power:return TEXT("Scales with weapon DPS.");
   case S::Tempo:return TEXT("Applies after a hit.");
   case S::Chill:return TEXT("Frozen targets count as chilled.");
   case S::Cinders:return TEXT("Hits every 0.46s along the trail.");
   case S::Soak:return TEXT("Wet foes take 20% more arc damage.");
   case S::Breach:return TEXT("An armored foe wears a deeper mark.");
   case S::Daze:return TEXT("Breaks aim. Foes can still move.");
   case S::Drain:return TEXT("Only the first target gives health.");
   default:return TEXT("Applies when the pet strikes.");
  }
 }
 const TCHAR* Rule(FieldPet::EGate G){
  using R=FieldPet::EGate;
  switch(G){
   case R::Ready:return TEXT("Costs 1 pet point");
   case R::Full:return TEXT("Talent fully trained");
   case R::OtherFork:return TEXT("Refund the other choice first");
   case R::NeedRoot:return TEXT("Train the first skill above");
   case R::NeedThree:return TEXT("Spend 3 points above");
   case R::NeedFive:return TEXT("Spend 5 points above");
   case R::NoPoint:return TEXT("Earn or refund a pet point");
   default:return TEXT("Select a skill");
  }
 }
}

FLinearColor FPetTeam::Ink(int32 Species)
{
 static const FLinearColor Tones[]={{1.f,.65f,.26f},{.60f,.93f,.25f},{1.f,.50f,.69f},{.28f,.86f,1.f},{.72f,.56f,1.f},
  {.165f,.716f,1.f},{1.f,.246f,.076f},{.078f,.799f,.584f},{.807f,.402f,.142f},{.905f,.328f,1.f},
  {.14f,.93f,.82f},{.81f,.44f,1.f},{1.f,.73f,.31f},{.20f,.75f,1.f},{1.f,.38f,.23f},{.25f,.92f,1.f},{.99f,.55f,.26f},{.66f,.54f,1.f},{1.f,.33f,.11f},{.32f,1.f,.70f}};
 static_assert(UE_ARRAY_COUNT(Tones)==FieldPet::Count);
 return Tones[FieldPet::Valid(Species)?Species-1:0];
}

UTexture2D* FPetDesk::Picture(int32 Id)
{
 if(!FieldPet::Valid(Id))return nullptr;
 static TStrongObjectPtr<UTexture2D> Pictures[FieldPet::Count];
 static bool Tried[FieldPet::Count]={};
 if(!Tried[Id-1]){
  Tried[Id-1]=true;
  const FString File=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("Pet%d.png"),Id);
  if(FPaths::FileExists(File))Pictures[Id-1].Reset(FImageUtils::ImportFileAsTexture2D(File));
 }
 return Pictures[Id-1].Get();
}

void FPetDesk::Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const
{
 if(!F.P||!FieldPet::Valid(Pet)||!FieldPet::Node(Index))return;
 if(Pairs){PairView(HUD,F,Canvas);return;}
 const auto& P=*F.P;
 const auto& PetCard=FieldPet::Card(Pet);
 const int Code=FieldPet::Code(P,Pet),XP=FieldPet::XP(P,Pet),Bond=FieldPet::Level(XP);
 const int Balance=Bond-FieldPet::Spent(Code);
 const auto& Move=FieldPet::Arts::Card(Pet);
 const bool Learned=Bond>=FieldPet::Arts::Unlock;
 const auto Signal=FieldPet::Call(Pet);
 const bool Live=Pet==P.PetSlot,Max=Bond==FieldPet::MaxBond;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float X0=(Canvas.SizeX-1280*U)*.5f,Y0=(Canvas.SizeY-720*U)*.5f;
 const FLinearColor Ink(.003f,.009f,.018f),Base(.008f,.021f,.04f),Panel(.018f,.043f,.076f),
  Line(.045f,.098f,.15f),White(.94f,.98f,1),Pale(.58f,.74f,.83f),Gray(.34f,.50f,.61f),
  Gold(1,.67f,.22f),Mint(.18f,.96f,.82f),Tone=FPetTeam::Ink(Pet);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){HUD.DrawRect(Color,X0+X*U,Y0+Y*U,W*U,H*U);};
 auto Rule=[&](float X,float Y,float A,float B,float W,FLinearColor Color){
  HUD.DrawLine(X0+X*U,Y0+Y*U,X0+A*U,Y0+B*U,Color,W*U);
 };
 auto Label=[&](const FString& S,float X,float Y,float Size,FLinearColor Color,bool Center=false){
  FluxText(&Canvas,S,X0+X*U,Y0+Y*U,Size*U,Color,Center);
 };
 auto Fit=[&](const FString& S,float X,float Y,float W,float Size,FLinearColor Color,bool Center=false){
  const float Width=FluxTextWidth(S,Size),Height=Width>W?Size*W/Width:Size;
  Label(S,X,Y+(Size-Height)*.5f,Height,Color,Center);
 };
 auto Art=[&](int Id,float X,float Y,float Size){
  if(auto* Pic=Picture(Id))HUD.DrawTexture(Pic,X0+X*U,Y0+Y*U,Size*U,Size*U,0,0,1,1);
  else Label(FString(ANSI_TO_TCHAR(FieldPet::Card(Id).Type)),X+Size*.5f,Y+Size*.43f,FMath::Min(Size*.15f,23.f),FPetTeam::Ink(Id),true);
 };
 auto Over=[&](float X,float Y,float W,float H){
  return Prompt==EPrompt::None&&F.Pointer.Over(X,Y,W,H);
 };
 HUD.DrawRect(Ink,0,0,Canvas.SizeX,Canvas.SizeY);
 Box(0,0,1280,720,Base);
 const auto Context=F.Proof.ClassLabActive()?TEXT("CLASS LAB   /   UNSAVED"):F.Proof.GardenActive()?TEXT("SPELL GARDEN   /   UNSAVED"):TEXT("SKILLS   /   FIELD PARTNERS");
 Fit(FString::Printf(TEXT("%s    %02d / %02d"),Context,Pet,FieldPet::Count),47,16,313,16,Mint);
 Fit(FString::Printf(TEXT("%s   /   %s"),ANSI_TO_TCHAR(PetCard.Name),ANSI_TO_TCHAR(PetCard.Type)),45,39,314,30,White);
 Fit(TEXT("LB / RB   or   Q / E    Browse pets"),383,20,392,20,Pale);
 Fit(TEXT("R3 / PgDn    Switch row    +    Unspent points"),383,51,392,16,White);
 if(Prompt==EPrompt::None){
  const auto& R=PetPairsUI::Shortcut;
  const bool Hover=R.Over(F.Pointer);
  const int Marks=PetLaurel::Medals(P,Pet),PairId=PetLaurel::Route(Code);
  const bool On=Live&&PairId>=0&&Marks>0;
  Box(R.X,R.Y,R.W,R.H,Hover?White:Panel);
  Box(R.X,R.Y,171,R.H,Hover?White:Tone);
  Label(TEXT("L3 / T    Pairs"),R.X+85,R.Y+16,22,Ink,true);
  Label(PairId>=0?FString(ANSI_TO_TCHAR(PetLaurel::Gift(Pet,PairId).Name)):FString(TEXT("Build a finisher pair")),
   R.X+188,R.Y+6,19,Hover?Ink:White);
  Label(FString::Printf(TEXT("%d %s    /    %s"),Marks,Marks==1?TEXT("medal"):TEXT("medals"),On?TEXT("Perk active"):TEXT("Preview perks")),
   R.X+188,R.Y+32,17,Hover?Ink:On?Mint:Pale);
 }else{
  Label(TEXT("One active pet   /   Automatic assists"),820,25,18,White);
  Label(TEXT("Each pet has its own points and three skill trees."),820,51,17,Pale);
 }

 for(int Id=1;Id<=FieldPet::Count;Id++){
  const auto Tab=FieldPet::RosterTab(Id);
  const float X=Tab.X;
  const bool Chosen=Pet==Id,InPlay=Id==P.PetSlot;
  const auto Key=FPetTeam::Ink(Id);
  const int Level=FieldPet::Level(FieldPet::XP(P,Id));
  const bool Waiting=Level>FieldPet::Spent(FieldPet::Code(P,Id));
  const bool Hover=Over(Tab.X,Tab.Y,Tab.W,Tab.H);
  Box(X,Tab.Y,Tab.W,Tab.H,Chosen?Key:Hover?Line:Panel);
  const auto Fore=Chosen?Ink:White;
  Box(X,Tab.Y,3,Tab.H,InPlay?Mint:Chosen?White:Key);
  Box(X+4,Tab.Y+2,29,29,Ink);
  Art(Id,X+4,Tab.Y+2,29);
  Fit(ANSI_TO_TCHAR(FieldPet::Card(Id).Name),X+36,Tab.Y+7,50,16,Fore);
  const FString Number=FString::Printf(TEXT("%d%s"),Level,Waiting?TEXT("+"):TEXT(""));
  Fit(Number,X+89,Tab.Y+8,23,14,Chosen?Ink:Waiting?Gold:Pale);
  if(InPlay){
   Box(X+4,Tab.Y+22,29,10,Ink);
   Label(TEXT("LIVE"),X+18,Tab.Y+21,10,Mint,true);
  }
 }

 Box(46,168,292,435,Panel);
 Box(46,168,292,3,Tone);
 // Rings are behind the painted portrait to keep reaction cues readable.
 for(int R=0;R<3;R++)for(int J=0;J<64;J++){
  const float Angle=2*PI*J/64,Next=Angle+2*PI/64;
  const float Radius=68+R*10;
  if(R<2||J%4!=0)Rule(192+Radius*FMath::Cos(Angle),267+Radius*FMath::Sin(Angle),
   192+Radius*FMath::Cos(Next),267+Radius*FMath::Sin(Next),R==1?2.f:1.f,Line);
 }
 Art(Pet,113,176,158);
 if(Prompt==EPrompt::None)FluxLesson::Draw(HUD,Canvas,F,FluxLesson::EPage::Pet,Pet,Tone);
 const int Pips=Live?F.Pets.Art.Meter.Points:0;
 for(int J=0;J<FieldPet::Arts::Capacity;++J)Box(123+36*J,359,31,4,J<Pips?Tone:Line);
 const FString Unlock=Learned?FString::Printf(TEXT("Art   /   %s    %.0fs"),ANSI_TO_TCHAR(Move.Name),FieldPet::Arts::Cooldown(Bond)):
  FString::Printf(TEXT("Bond 2   /   %s"),ANSI_TO_TCHAR(Move.Name));
 Label(Unlock,192,371,18,Learned?Tone:Gold,true);
 Fit(ANSI_TO_TCHAR(Move.Guide),192,396,270,16,White,true);
 Box(59,426,266,2,Line);
 Label(FString::Printf(TEXT("BOND   %d / %d"),Bond,FieldPet::MaxBond),64,440,16,Tone);
 Label(Max?FString(TEXT("MAX")):FString::Printf(TEXT("%d XP left"),FieldPet::Threshold(Bond+1)-XP),262,440,16,White,true);
 const float Part=Max?1.f:float(XP-FieldPet::Threshold(Bond))/(FieldPet::Threshold(Bond+1)-FieldPet::Threshold(Bond));
 Box(64,466,254,5,Line);Box(64,466,254*Part,5,Tone);
 if(FieldPet::Newcomer(Pet)){
  Fit(Max?TEXT("Spell bonus   /   Bond complete"):TEXT("Spell bonus   /   8 XP per kill"),64,482,255,18,Tone);
  // Match the school name to an actual cast, independent of its slot.
  const auto& Match=FieldPet::Match(Pet);
  Fit(FString::Printf(TEXT("%s or %s"),P.SpellName(Match.First),P.SpellName(Match.Second)),64,505,255,17,White);
  Fit(ANSI_TO_TCHAR(Match.Effect),64,526,255,16,Pale);
 }else{
  Label(Max?TEXT("All 12 points earned."):TEXT("8 XP per kill. 40 per boss."),64,487,18,White);
  Label(TEXT("Resting pets learn to bond 4."),64,513,17,Pale);
 }
 Box(46,552,292,53,Over(46,552,292,53)?White:Tone);
 Label(Live?TEXT("Y / C    Travel solo"):FString::Printf(TEXT("Y / C    Call %s"),ANSI_TO_TCHAR(PetCard.Name)),192,566,21,Ink,true);

 // Five rows per path. The fork shares a side rail and an OR join.
 for(int Col=0;Col<3;Col++){
  const float X=351+187*Col;
  const bool Chosen=Col==Index/5;
  Label(ANSI_TO_TCHAR(PetCard.Branch[Col]),X+88,180,20,Chosen?Tone:White,true);
  for(int Row=0;Row<5;Row++){
   const int I=5*Col+Row,R=FieldPet::Rank(Code,I),Cap=FieldPet::Cap(I);
   const float Y=216+72*Row;
   const bool Selected=Index==I,Ready=FieldPet::Available(Code,I);
   const FLinearColor Tint=Row==4?Gold:Tone;
   const FLinearColor Color=Selected?Ink:R?Tint:Ready?White:Gray;
   if(Row>0)Box(X+87,Y-16,3,16,Ready?Tint:Line);
   if(Row==2){
    Box(X+67,Y-16,43,16,Base);
    Label(TEXT("OR"),X+89,Y-16,13,Chosen?Tone:Pale,true);
   }
   Box(X,Y,177,56,Selected?Tint:Over(X,Y,177,56)?Line:Panel);
   if(!Selected&&R)Box(X,Y,4,56,Tint);
   Fit(ANSI_TO_TCHAR(FieldPet::Talent(Pet,I).Label),X+88,Y+7,164,18,Color,true);
   if(Ready||R){
    for(int J=0;J<Cap;J++){
     const float CX=X+88-(Cap==2?29:14)+J*31;
     Box(CX,Y+35,27,5,J<R?(Selected?Ink:Tint):Selected?FLinearColor(.14f,.21f,.26f):Line);
    }
   }else Label(TEXT("LOCKED"),X+88,Y+31,14,Selected?Ink:Gray,true);
  }
  const int Spent=FieldPet::Spent(Code,Col);
  Label(FString::Printf(TEXT("%d / 6   %s"),Spent,Spent==6?TEXT("TECHNIQUE"):Spent>=3?TEXT("ART ON"):TEXT("points")),X+88,579,16,Spent>=3?Mint:Spent?Tone:Gray,true);
 }

 const auto& Skill=FieldPet::Talent(Pet,Index);
 const int Rank=FieldPet::Rank(Code,Index),Cap=FieldPet::Cap(Index);
 const auto Gate=FieldPet::Gate(Code,Bond,Index);
 const bool Closing=Index%5==4;
 Box(913,168,321,437,Panel);Box(913,168,321,3,Closing?Gold:Tone);
 Label(FString::Printf(TEXT("%d   PET %s LEFT"),Balance,Balance==1?TEXT("POINT"):TEXT("POINTS")),932,188,18,Balance?Tone:Pale);
 Fit(ANSI_TO_TCHAR(Skill.Label),931,218,286,27,White);
 Label(FString::Printf(TEXT("%s    /    Rank %d of %d"),Closing?TEXT("Finisher"):Index%5==1||Index%5==2?TEXT("Choose one"):TEXT("Talent"),Rank,Cap),932,252,17,Pale);
 Label(PetIcons::Condition(Skill.When),932,292,18,Tone);
 Fit(PetIcons::Description(Skill,Rank<Cap?Rank+1:Rank),932,318,286,19,White);
 Fit(Rank>0&&Rank<Cap?FString(TEXT("Now   "))+PetIcons::Description(Skill,Rank):
  FString(PetIcons::Extra(Skill.Effect)),932,346,286,16,Pale);
 Label(PetIcons::Rule(Gate),932,387,17,Gate==FieldPet::EGate::Ready?Mint:Gold);
 Box(930,423,286,2,Line);
 if(Closing){
  const int Branch=FieldPet::Branch(Index);
  const auto& Tech=PetTraining::Rule(Pet,Branch);
  const auto& Track=F.Pets.Training.Tracks[Branch];
  FString Status=Rank?TEXT("LEARNED"):TEXT("PREVIEW");
  if(Live&&Rank){
   if(Track.Left>0)Status=FString::Printf(TEXT("%.1fs LEFT"),Track.Left);
   else if(Track.Loaded)Status=TEXT("LOADED");
   else if(Track.Rest>0)Status=FString::Printf(TEXT("%.1fs REST"),Track.Rest);
   else Status=TEXT("READY");
  }
  Label(TEXT("TECHNIQUE"),932,436,17,Gold);
  Label(Status,1149,436,16,Rank?Mint:Pale,true);
  Label(ANSI_TO_TCHAR(Tech.Pattern),932,462,19,White);
  Fit(ANSI_TO_TCHAR(Tech.Result),932,489,286,16,Tone);
  Box(930,521,286,1,Line);
  Label(TEXT("5s to finish   /   12s to recover"),932,529,17,White);
  Label(TEXT("Gold bar drains as you act."),932,555,16,Pale);
  Label(TEXT("Gray refills. Mint means ready."),932,578,16,Pale);
 }else{
 Label(ANSI_TO_TCHAR(PetCard.Signature),932,431,22,Tone);
 Label(FString::Printf(TEXT("Base   %.1fs    /    %.0f m"),Signal.Period,Signal.Range),932,458,16,Pale);
 const TCHAR* A[]={TEXT("Interrupts ordinary enemies."),TEXT("Returns 12% of a magazine."),TEXT("Heals 7% HP and adds 11 mana."),TEXT("Marks a target for 3.2s."),TEXT("Shocks up to three enemies."),
  TEXT("Leap and chill a foe for 2.4s."),TEXT("Burn a lane for 3 pulses."),TEXT("Soak and shock up to 3 foes."),TEXT("Roll under a foe and mark it."),TEXT("Drain 5% HP on a landed hit."),
  TEXT("Blocks 2 incoming bolts."),TEXT("Soaks 2 enemies for 3s."),TEXT("Chills a foe for 1.65s."),TEXT("Marks for +8% damage."),TEXT("Stuns regular foes for 0.85s."),TEXT("Marks a foe for +10% damage."),TEXT("Marks a foe. +18% vs armor."),TEXT("Drains 4% HP and adds 10 mana."),TEXT("Burns a lane for 3 pulses."),TEXT("Soaks up to 3 foes for 2.5s.")};
 const TCHAR* B[]={TEXT("Grants at least 7% shield."),TEXT("Spare rounds stay in the gun."),TEXT("No wasted shots through walls."),TEXT("Deal 12% more to the mark."),TEXT("Stuns regular foes briefly."),
  TEXT("Freeze regular foes for 0.65s."),TEXT("Each pulse hits up to 4 foes."),TEXT("Wet foes take +20% from Fin."),TEXT("+8% damage, +20% vs armor."),TEXT("Blind regular foes for 1.05s."),
  TEXT("Grants at least 7% shield."),TEXT("Blinds regular foes for 0.8s."),TEXT("Refills 10% of your magazine."),TEXT("+7% vs armor. Drains 2% HP."),TEXT("Blocks one incoming bolt."),TEXT("Evade recharges 0.75s sooner."),TEXT("Nova recharges 0.95s sooner."),TEXT("Blinds regular foes for 0.55s."),TEXT("Stuns regular foes briefly."),TEXT("+25% on wet foes. 4% shield.")};
 static_assert(UE_ARRAY_COUNT(A)==FieldPet::Count&&UE_ARRAY_COUNT(B)==FieldPet::Count);
 Fit(A[Pet-1],932,481,286,17,White);Fit(B[Pet-1],932,504,286,17,Pale);
 Box(930,531,286,1,Line);
 Label(FString::Printf(TEXT("Spell link   /   %s"),ANSI_TO_TCHAR(FieldPet::Reply(Pet))),932,536,16,Tone);
 Fit(ANSI_TO_TCHAR(FieldPet::ReplyHelp(Pet)),932,557,286,17,White);
 Label(TEXT("Cast to prime for 5s. Recharges in 10s."),932,580,15,Pale);
 }
 if(Prompt==EPrompt::None){
  const int Tree=FieldPet::Branch(Index);
  const FString Bonus=Closing?FString(TEXT("Six points teach one technique. Two can run together at bond 12. No medal required.   /   L3 or T to preview pairs.")):
   FString::Printf(TEXT("%s    /    3 points in %s     %s    /    4 charges to release. Bond 8 cuts recovery by 2s."),
   ANSI_TO_TCHAR(Move.Name),ANSI_TO_TCHAR(PetCard.Branch[Tree]),ANSI_TO_TCHAR(Move.Gift[Tree]));
  // Show the actual pairing before recruiting. Keep the class challenge,
  // branch route and bond art distinct even when the screen is scaled down.
  const int Role=P.Calling();
  const auto Duet=WildDuet::SignaturePlan(Pet,Role);
  if(Duet.Valid()){
   Fit(FString::Printf(TEXT("%s   /   %s   %s"),ANSI_TO_TCHAR(FluxClasses::Roster[Role].Name),
    ANSI_TO_TCHAR(Duet.Accent().Name),ANSI_TO_TCHAR(Duet.Move().Name)),48,607,334,17,Tone);
   Fit(FString::Printf(TEXT("LT + Y / 3    4s    %s"),ANSI_TO_TCHAR(WildDuet::Style(Role).Challenge)),398,607,491,17,White);
   const auto Prize=WildDuet::Encore::Share(Role);
   Fit(Prize.Pay.Value?FString::Printf(TEXT("DUET +20%%    /    %s"),ANSI_TO_TCHAR(Prize.Label)):
    FString(TEXT("DUET +20% damage on contact")),905,607,329,17,Gold);
  }
  Fit(Until>F.Clock?Message:P.ReadOnly()?FString(TEXT("Protected profile. You can browse pets.")):
    Bonus,48,629,840,16,Until>F.Clock?Gold:FieldPet::Arts::Improved(Code,Tree)?Mint:Pale);
  Fit(FString::Printf(TEXT("Branch %d   /   3 pet points here for +20%%"),Tree+1),
   905,629,329,16,FieldPet::Spent(Code,Tree)>=3?Mint:Pale);
 }else{
  Box(46,610,1188,39,Gold);
  const int Back=FieldPet::Spent(Code)-FieldPet::Spent(Preview);
  Label(FString::Printf(TEXT("%s    /    Return %d %s?     A / Enter    Confirm          B / Esc    Cancel"),
    Prompt==EPrompt::ClearTree?TEXT("Reset this branch"):TEXT("Dependent ranks will also be removed"),
    Back,Back==1?TEXT("point"):TEXT("points")),64,619,18,Ink);
 }
 auto Button=[&](float X,float Width,const TCHAR* S,FLinearColor Color){
  const bool ActiveHover=F.Pointer.Over(X,652,Width,46);
  Box(X,652,Width,46,ActiveHover?Color:Panel);
  Label(S,X+Width*.5f,665,17,ActiveHover?Ink:Color,true);
 };
 Button(46,193,Prompt!=EPrompt::None?TEXT("A / Enter    Confirm"):TEXT("A / Enter    Learn"),Mint);
 if(Prompt==EPrompt::None){
  Button(246,196,TEXT("X / R    Refund"),White);
  Button(449,199,Live?TEXT("Y / C    Dismiss"):TEXT("Y / C    Call pet"),Tone);
  Button(655,222,TEXT("View / Bksp    Reset tree"),White);
  Label(TEXT("Menu / Tab    Play"),974,665,17,Pale,true);
 }
 Button(1070,166,Prompt==EPrompt::None?TEXT("B / Esc    Skills"):TEXT("B / Esc    Cancel"),White);
}
