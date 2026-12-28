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
 const FLinearColor Tones[]={{1.f,.65f,.26f},{.60f,.93f,.25f},{1.f,.50f,.69f},{.28f,.86f,1.f},{.72f,.56f,1.f}};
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
 auto Art=[&](int Id,float X,float Y,float Size){
  if(auto* Pic=Picture(Id))HUD.DrawTexture(Pic,X0+X*U,Y0+Y*U,Size*U,Size*U,0,0,1,1);
  else Label(FString(ANSI_TO_TCHAR(FieldPet::Card(Id).Type)),X+Size*.5f,Y+Size*.43f,FMath::Min(Size*.15f,23.f),FPetTeam::Ink(Id),true);
 };
 auto Over=[&](float X,float Y,float W,float H){
  return Prompt==EPrompt::None&&F.Pointer.Over(X,Y,W,H);
 };
 HUD.DrawRect(Ink,0,0,Canvas.SizeX,Canvas.SizeY);
 Box(0,0,1280,720,Base);
 Label(TEXT("SKILLS     /     PETS"),47,18,16,Mint);
 Label(TEXT("Field partners"),45,35,40,White);
 Label(TEXT("LB / RB    or    Q / E    Change pet"),396,39,20,Pale);
 if(Prompt==EPrompt::None){
  const auto& R=PetPairsUI::Shortcut;
  const bool Hover=R.Over(F.Pointer);
  const int Marks=PetLaurel::Medals(P,Pet),Fit=PetLaurel::Route(Code);
  const bool On=Live&&Fit>=0&&Marks>0;
  Box(R.X,R.Y,R.W,R.H,Hover?White:Panel);
  Box(R.X,R.Y,171,R.H,Hover?White:Tone);
  Label(TEXT("L3 / T    Pairs"),R.X+85,R.Y+16,22,Ink,true);
  Label(Fit>=0?FString(ANSI_TO_TCHAR(PetLaurel::Gift(Pet,Fit).Name)):FString(TEXT("Build a finisher pair")),
   R.X+188,R.Y+6,19,Hover?Ink:White);
  Label(FString::Printf(TEXT("%d %s    /    %s"),Marks,Marks==1?TEXT("medal"):TEXT("medals"),On?TEXT("Perk active"):TEXT("Preview perks")),
   R.X+188,R.Y+32,17,Hover?Ink:On?Mint:Pale);
 }else{
  Label(TEXT("One active pet   /   Automatic assists"),820,25,18,White);
  Label(TEXT("Each pet has its own points and three skill trees."),820,51,17,Pale);
 }

 for(int Id=1;Id<=FieldPet::Count;Id++){
  const float X=46+(Id-1)*239;
  const bool Chosen=Pet==Id,InPlay=Id==P.PetSlot;
  const auto Key=FPetTeam::Ink(Id);
  Box(X,88,231,65,Chosen?Key:Over(X,88,231,65)?Line:Panel);
  Box(X,88,4,65,Key);Box(X+6,91,59,59,Ink);
  Art(Id,X+6,91,59);
  Label(ANSI_TO_TCHAR(FieldPet::Card(Id).Name),X+75,97,23,Chosen?Ink:White);
  Label(ANSI_TO_TCHAR(FieldPet::Card(Id).Type),X+75,127,16,Chosen?Ink:Pale);
  if(InPlay){
   Box(X+159,97,63,23,Ink);Label(TEXT("ACTIVE"),X+190,101,14,Key,true);
  }
  Label(FString::Printf(TEXT("Lv %d"),FieldPet::Level(FieldPet::XP(P,Id))),X+192,127,15,Chosen?Ink:Key,true);
 }

 Box(46,168,292,435,Panel);
 Box(46,168,292,3,Tone);
 // Rings are behind the painted portrait to keep reaction cues readable.
 for(int R=0;R<3;R++)for(int J=0;J<64;J++){
  const float Angle=2*PI*J/64,Next=Angle+2*PI/64;
  const float Radius=86+R*17;
  if(R<2||J%4!=0)Rule(192+Radius*FMath::Cos(Angle),301+Radius*FMath::Sin(Angle),
   192+Radius*FMath::Cos(Next),301+Radius*FMath::Sin(Next),R==1?2.f:1.f,Line);
 }
 Art(Pet,68,177,248);
 Box(59,426,266,2,Line);
 Label(FString::Printf(TEXT("BOND   %d / %d"),Bond,FieldPet::MaxBond),64,440,16,Tone);
 Label(Max?FString(TEXT("MAX")):FString::Printf(TEXT("%d XP left"),FieldPet::Threshold(Bond+1)-XP),262,440,16,White,true);
 const float Part=Max?1.f:float(XP-FieldPet::Threshold(Bond))/(FieldPet::Threshold(Bond+1)-FieldPet::Threshold(Bond));
 Box(64,466,254,5,Line);Box(64,466,254*Part,5,Tone);
 Label(Max?TEXT("All 12 points earned."):TEXT("8 XP per kill. 40 per boss."),64,487,18,White);
 Label(TEXT("Resting pets learn to bond 4."),64,513,17,Pale);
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
   Label(ANSI_TO_TCHAR(FieldPet::Talent(Pet,I).Label),X+88,Y+7,18,Color,true);
   if(Ready||R){
    for(int J=0;J<Cap;J++){
     const float CX=X+88-(Cap==2?29:14)+J*31;
     Box(CX,Y+35,27,5,J<R?(Selected?Ink:Tint):Selected?FLinearColor(.14f,.21f,.26f):Line);
    }
   }else Label(TEXT("LOCKED"),X+88,Y+31,14,Selected?Ink:Gray,true);
  }
  const int Spent=FieldPet::Spent(Code,Col);
  Label(FString::Printf(TEXT("%d / 6 points"),Spent),X+88,579,16,Spent?Tone:Gray,true);
 }

 const auto& Skill=FieldPet::Talent(Pet,Index);
 const int Rank=FieldPet::Rank(Code,Index),Cap=FieldPet::Cap(Index);
 const auto Gate=FieldPet::Gate(Code,Bond,Index);
 const bool Closing=Index%5==4;
 Box(913,168,321,437,Panel);Box(913,168,321,3,Closing?Gold:Tone);
 Label(FString::Printf(TEXT("%d   PET %s LEFT"),Balance,Balance==1?TEXT("POINT"):TEXT("POINTS")),932,188,18,Balance?Tone:Pale);
 Label(ANSI_TO_TCHAR(Skill.Label),931,218,27,White);
 Label(FString::Printf(TEXT("%s    /    Rank %d of %d"),Closing?TEXT("Finisher"):Index%5==1||Index%5==2?TEXT("Choose one"):TEXT("Talent"),Rank,Cap),932,252,17,Pale);
 Label(PetIcons::Condition(Skill.When),932,292,18,Tone);
 Label(PetIcons::Description(Skill,Rank<Cap?Rank+1:Rank),932,318,19,White);
 Label(Rank>0&&Rank<Cap?FString(TEXT("Now   "))+PetIcons::Description(Skill,Rank):
  FString(PetIcons::Extra(Skill.Effect)),932,346,16,Pale);
 Label(PetIcons::Rule(Gate),932,387,17,Gate==FieldPet::EGate::Ready?Mint:Gold);
 Box(930,423,286,2,Line);
 Label(ANSI_TO_TCHAR(PetCard.Signature),932,444,23,Tone);
 Label(FString::Printf(TEXT("Base   %.1fs    /    %.0f m"),Signal.Period,Signal.Range),932,479,17,Pale);
 const TCHAR* A[]={TEXT("Interrupts ordinary enemies."),TEXT("Returns 12% of a magazine."),TEXT("Heals 7% HP and adds 11 mana."),TEXT("Marks a target for 3.2s."),TEXT("Shocks up to three enemies.")};
 const TCHAR* B[]={TEXT("Grants at least 7% shield."),TEXT("Spare rounds stay in the gun."),TEXT("No wasted shots through walls."),TEXT("Deal 12% more to the mark."),TEXT("Stuns regular foes briefly.")};
 Label(A[Pet-1],932,515,18,White);Label(B[Pet-1],932,545,18,Pale);
 if(Prompt==EPrompt::None){
  Label(Until>F.Clock?Message:P.ReadOnly()?FString(TEXT("Protected profile. You can browse pets.")):
    FString(TEXT("Choose one of the middle pair. Refund for free to switch. You can finish two trees or mix all three.")),
    48,620,17,Until>F.Clock?Gold:Pale);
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
