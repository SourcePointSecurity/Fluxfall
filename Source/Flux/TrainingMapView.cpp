#include "TrainingMap.h"
#if FLUX_TRAINING_MAP
#include "Field.h"
#include "Hero.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace FluxTraining::View
{
 static const FLinearColor Ink(.003f,.009f,.019f),Base(.008f,.019f,.036f),Panel(.014f,.034f,.058f),
  Tile(.022f,.051f,.083f),Rail(.053f,.108f,.157f),Soft(.51f,.68f,.79f),Paper(.94f,.97f,1.f),
  Gold(1,.71f,.25f),Mint(.25f,1,.81f),Sky(.30f,.77f,1),Rose(1,.46f,.34f),Violet(.76f,.58f,1);
 static FLinearColor Hue(const FRow& R){
  const int Id=R.Bar.Key.Id;
  switch(Owner(R.Board())){
   case ESubject::Hero:return Crew::Color(Id);
   case ESubject::Spec:return Mint;
   case ESubject::Pet:return {.62f,.92f,.41f};
   case ESubject::Gun:return Gold;
   case ESubject::Armor:return Violet;
   case ESubject::Craft:return {.32f,.87f,.86f};
   case ESubject::Blade:return {1,.49f,.32f};
   case ESubject::Spell:case ESubject::Calling:{
    const unsigned Color=Owner(R.Board())==ESubject::Spell?FluxVerses::Page(Id).Color:
      FluxClasses::Valid(Id)?FluxClasses::Roster[Id].Color:0x64dffc;
    return {float((Color>>16)&255)/255.f,float((Color>>8)&255)/255.f,float(Color&255)/255.f};
   }
   default:return Sky;
  }
 }
 static FString Heading(const FRow& R,const UFluxSave& P){
  const auto Name=Label(R);
  if(Owner(R.Board())!=ESubject::Spell||!R.Reading.Active)return Name;
  return Name+(R.Bar.Key.Id==P.SpellSlot(0)?TEXT("   /   A"):TEXT("   /   B"));
 }
 static FString Percent(const FMeter& B){
  return FString::Printf(TEXT("%d%%"),B.Permille()/10);
 }
 struct FPaint
 {
  AFluxHUD& H;
  UCanvas& C;
  const AField& F;
  float U,OX,OY;
  FPaint(AFluxHUD& HUD,UCanvas& Canvas,const AField& Field):H(HUD),C(Canvas),F(Field){
   U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
   OX=(C.SizeX-1280*U)*.5f;OY=(C.SizeY-720*U)*.5f;
  }
  void Box(float X,float Y,float W,float Height,FLinearColor Color)const{
   if(W>0&&Height>0)H.DrawRect(Color,OX+X*U,OY+Y*U,W*U,Height*U);
  }
  void Path(float X,float Y,float A,float B,float Size,FLinearColor Color)const{
   H.DrawLine(OX+X*U,OY+Y*U,OX+A*U,OY+B*U,Color,Size*U);
  }
  bool Over(FRect R)const{return F.Pointer.Over(R.X,R.Y,R.W,R.H);}
  // Measure with the same font the canvas draws. The two-column layout
  // and its hit targets share a 1280 x 720 reference frame, even ultrawide.
  void Word(const FString& S,float X,float Y,float W,float Size,FLinearColor Color,int Align=0)const{
   if(S.IsEmpty())return;
   const float Width=FluxTextWidth(S,Size);
   const float Font=Width>W?Size*W/Width:Size;
   const float Begin=Align==2?X+W-FMath::Min(W,Width):Align==1?X+W*.5f:X;
   FluxText(&C,S,OX+Begin*U,OY+(Y+(Size-Font)*.5f)*U,Font*U,Color,Align==1);
  }
  void Pair(const FString& S,float X,float Y,float W,float Size,FLinearColor Color)const{
   if(FluxTextWidth(S,Size)<=W){Word(S,X,Y,W,Size,Color);return;}
   // Split on a space, keeping both complete lines even for long item names.
   int Cut=S.Len()/2;
   while(Cut>0&&S[Cut]!=' ')--Cut;
   if(!Cut){Word(S,X,Y,W,Size,Color);return;}
   for(int I=Cut+1;I<S.Len();++I){
    if(S[I]!=' ')continue;
    if(FluxTextWidth(S.Left(I),Size)>W)break;
    Cut=I;
   }
   Word(S.Left(Cut),X,Y,W,Size,Color);
   Word(S.Mid(Cut+1),X,Y+Size+4,W,Size,Color);
  }
  void Button(FRect R,const FString& S,FLinearColor Color,bool Solid=false,bool Enabled=true)const{
   const bool Hot=Enabled&&Over(R);
   Box(R.X,R.Y,R.W,R.H,Hot?Paper:Solid?Color:Enabled?Rail:Panel);
   Word(S,R.X+9,R.Y+(R.H-18)*.5f,R.W-18,18,Hot||Solid?Ink:Enabled?Color:Soft,1);
  }
  void Meter(float X,float Y,float Width,float Height,const FMeter& B,FLinearColor Color)const{
   if(!B.Need)return;
   const float Span=Width*B.Permille()*.001f;
   Box(X,Y,Width,Height,Rail);
   Box(X,Y,Span,Height,B.Ready()?Mint:Color);
   if(Height>3&&Span>0&&B.Permille()<1000)Box(X+Span-1,Y-2,2,Height+4,Paper);
  }
  void Gem(float X,float Y,float R,FLinearColor Color)const{
   Path(X-R,Y,X,Y-R,2,Color);Path(X,Y-R,X+R,Y,2,Color);
   Path(X+R,Y,X,Y+R,2,Color);Path(X,Y+R,X-R,Y,2,Color);
  }
  void Icon(ESubject Kind,float X,float Y,FLinearColor Color)const{
   auto L=[&](int A,int B,int D,int E){Path(X+A,Y+B,X+D,Y+E,2.2f,Color);};
   switch(Kind){
    case ESubject::Calling:
     L(-12,-4,-12,-11);L(-12,-11,-5,-5);L(-5,-5,0,-14);L(0,-14,5,-5);
     L(5,-5,12,-11);L(12,-11,12,-4);L(-12,-4,-8,7);L(12,-4,8,7);L(-8,7,8,7);L(-7,12,7,12);break;
    case ESubject::Spec:
     L(-12,-9,0,-14);L(0,-14,12,-9);L(-12,-9,-9,5);L(12,-9,9,5);
     L(-9,5,0,13);L(9,5,0,13);L(-6,-4,0,1);L(0,1,6,-4);break;
    case ESubject::Hero:
     Gem(X,Y-6,7,Color);L(-13,12,-10,6);L(-10,6,10,6);L(10,6,13,12);L(-13,12,13,12);break;
    case ESubject::Gun:
     for(int K=-1;K<=1;++K){
      const int M=K*9,N=K?-5:-10;
      L(M-3,10,M-3,N);L(M-3,N,M,N-4);L(M,N-4,M+3,N);L(M+3,N,M+3,10);L(M+3,10,M-3,10);
     }
     break;
    case ESubject::Spell:
     L(4,-14,-10,0);L(-10,0,0,0);L(0,0,-5,14);L(-5,14,10,-3);L(10,-3,1,-3);L(1,-3,4,-14);break;
    case ESubject::Blade:
     L(-6,1,6,-11);L(6,-11,13,-13);L(13,-13,11,-6);L(11,-6,-1,6);L(-10,-1,1,10);L(-5,5,-12,12);break;
    case ESubject::Armor:
     L(-6,-11,0,-7);L(0,-7,6,-11);L(-6,-11,-14,-8);L(6,-11,14,-8);
     L(14,-8,10,11);L(-14,-8,-10,11);L(-10,11,10,11);L(-7,0,7,0);L(-5,5,5,5);break;
    case ESubject::Pet:
     Gem(X,Y+6,7,Color);Gem(X-10,Y-4,3,Color);Gem(X,Y-10,3,Color);Gem(X+10,Y-4,3,Color);break;
    case ESubject::Craft:
     L(-12,4,-12,-4);L(-12,-4,-4,-12);L(-4,-12,9,-12);L(4,-6,10,-12);
     L(12,-4,12,4);L(12,4,4,12);L(4,12,-9,12);L(-4,6,-10,12);Gem(X,Y,4,Color);break;
    default:break;
   }
  }
  void Row(FRect R,const FRow& Item,bool On)const{
   const auto Color=Hue(Item);
   const bool Hot=Over(R);
   const float X=R.X,Y=R.Y;
   Box(X,Y,R.W,R.H,On?Paper:Hot?Soft:Panel);
   Box(X+2,Y+2,R.W-4,R.H-4,On?Rail:Hot?Tile:Panel);
   Box(X+2,Y+2,On?6:3,R.H-4,Color);
   Icon(Owner(Item.Board()),X+33,Y+29,Color);
   Word(Heading(Item,*F.P),X+61,Y+6,287,20,On?Paper:Color);
   Word(Subject(*F.P,Item),X+61,Y+30,291,16,Soft);
   Word(Allowance(Item),X+353,Y+7,143,18,Item.Spendable()?Mint:Paper,2);
   const FString State=Item.Bar.Ready()?FString(TEXT("GOAL MET")):Item.Bar.Tracked?FString(TEXT("PINNED")):
     Item.Bar.Key.Target?Percent(Item.Bar):FString();
   Word(State,X+363,Y+30,133,15,Item.Bar.Ready()?Mint:Item.Bar.Tracked?Gold:Soft,2);
   Meter(X+61,Y+50,R.W-77,3,Item.Bar,Color);
  }
  void Detail(const FRow& Item)const{
   const auto& P=*F.P;
   const auto Color=Hue(Item);
   const auto& B=Item.Bar;
   const bool Missing=!SubjectOK(Item.Board(),B.Key.Id,P.GunCount());
   Box(582,174,650,416,Panel);Box(582,174,650,3,Color);
   Word(Heading(Item,P).ToUpper(),605,189,366,16,Color);
   Word(Allowance(Item),975,187,233,19,Item.Spendable()?Mint:Soft,2);
   Word(Subject(P,Item),604,208,605,29,Paper);
   Pair(Role(P,Item),605,246,603,18,Paper);
   Box(605,295,603,1,Rail);
   Word(B.Ready()?TEXT("GOAL REACHED"):B.Tracked?TEXT("PINNED GOAL"):Missing?TEXT("FIRST STEP"):
       B.Need?TEXT("NEXT MILESTONE"):TEXT("TRAINING"),605,308,267,15,B.Tracked?Gold:Color);
   if(!Missing)Word(Rank(Item,Item.Reading.Rank),876,306,332,17,Soft,2);
   Word(GoalText(Item),605,329,525,23,Paper);
   if(B.Need)Word(Percent(B),1135,332,73,20,B.Ready()?Mint:Color,2);
   Meter(605,364,603,7,B,Color);
   Word(Needed(Item),605,381,603,17,B.Ready()?Mint:Paper);
   Word(!Item.Reading.Active?TEXT("RETURN TO THIS LOADOUT"):TEXT("HOW TO TRAIN"),605,416,603,15,Color);
   Pair(Earn(P,Item),605,438,603,18,Paper);
   Box(596,492,622,85,Tile);Box(596,492,3,85,Color);
   Word(TEXT("FIELD NOTE"),613,503,585,15,Color);
   Pair(Link(P,Item),613,524,585,17,Paper);
  }
 };
}

void FTrainingMap::Badge(AFluxHUD& HUD,const AField& F,UCanvas& C)
{
 using namespace FluxTraining;
 using namespace FluxTraining::View;
 if(!F.P)return;
 const FPaint A(HUD,C,F);
 const auto Pin=Goal(*F.P);
 if(Pin.Board==EBoard::Empty||!CanPin(F)){
  A.Button(SkillButton,TEXT("RS UP / M   Training map"),Mint,true);return;
 }
 const auto R=Read(*F.P,Pin.Board,Pin.Id,Pin);
 const auto Copy=R.Bar.Ready()?FString(TEXT("RS UP / M   Goal met")):FString(TEXT("RS UP / M   Map   "))+Percent(R.Bar);
 A.Button(SkillButton,Copy,R.Bar.Ready()?Gold:Mint,true);
}

void FTrainingMap::Invitation(AFluxHUD& HUD,const AField& F,UCanvas& C)
{
 using namespace FluxTraining;
 using namespace FluxTraining::View;
 if(!F.P)return;
 const FPaint A(HUD,C,F);
 A.Button(MapButton,TEXT("Y / C   Training map"),Gold,true);
 const auto Pin=Goal(*F.P);
 if(Pin.Board==EBoard::Empty||!CanPin(F)){
  A.Word(TEXT("Find points or pin your next unlock"),451,664,371,17,Soft);return;
 }
 const auto R=Read(*F.P,Pin.Board,Pin.Id,Pin);
 const FString Status=R.Bar.Ready()?FString(TEXT("Goal met")):Percent(R.Bar);
 A.Word(Label(R)+TEXT("   /   ")+Rank(R,Pin.Target)+TEXT("    ")+Status,451,663,370,18,R.Bar.Ready()?Mint:Paper);
 A.Meter(451,690,353,3,R.Bar,Gold);
}

void FTrainingMap::Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace FluxTraining;
 using namespace FluxTraining::View;
 if(!F.P||C.SizeX<=0||C.SizeY<=0)return;
 const auto& P=*F.P;
 const FPaint A(HUD,C,F);
 HUD.DrawRect(FLinearColor(.001f,.004f,.012f,.86f),0,0,C.SizeX,C.SizeY);
 A.Box(26,20,1228,688,Ink);A.Box(27,23,1226,586,Base);
 A.Box(26,20,1228,2,Rail);A.Box(26,20,246,3,Mint);
 A.Gem(73,63,24,Sky);A.Gem(73,63,6,Mint);
 A.Path(73,32,73,48,3,Gold);A.Path(73,78,73,94,2,Sky);
 A.Path(45,63,59,63,2,Sky);A.Path(87,63,101,63,2,Sky);
 A.Word(TEXT("TRAINING MAP"),115,32,488,35,Paper);
 A.Word(FString::Printf(TEXT("LEVEL %d    /    %s    /    %s"),P.Level,Crew::Name(P.Hero),*P.CallingName().ToUpper()),117,73,476,16,Soft);
 const bool HasPin=PinRow>=0&&PinRow<Count;
 const bool Writable=CanPin(F);
 if(HasPin){
  const auto& R=Rows[PinRow];
  const auto Color=R.Bar.Ready()?Mint:Gold;
  A.Word(R.Bar.Ready()?TEXT("GOAL REACHED"):!R.Reading.Active?TEXT("PINNED   /   OFF KIT"):TEXT("PINNED GOAL"),629,35,273,15,Color);
  A.Word(Label(R)+TEXT("   /   ")+Rank(R,R.Bar.Key.Target),629,57,468,21,Paper);
  A.Word(Percent(R.Bar),1100,52,127,25,Color,2);
  A.Meter(629,84,598,4,R.Bar,Color);
 }else{
  A.Word(FString::Printf(TEXT("%d SKILL BOARDS    /    %d READY NOW"),Boards,Ready),610,39,620,19,Mint,2);
  A.Word(!Writable?P.ReadOnly()?TEXT("Protected profile. Pins are read only."):TEXT("Practice session. Your saved goal stays unchanged."):
    TEXT("Open a board to train. Pin a milestone to follow its progress."),610,68,620,17,Soft,2);
 }
 const TCHAR* Names[]={TEXT("First steps"),TEXT("Spend now"),TEXT("Milestones")};
 const TCHAR* Notes[]={TEXT("Start with your equipped gear"),TEXT("Open points and choices"),TEXT("All boards by progress")};
 const FLinearColor Hues[]={Sky,Mint,Gold};
 for(int I=0;I<Pages;++I){
  const bool Active=int(Order.Page)==I;
  const auto Rect=Tabs(I);
  const bool Hot=A.Over(Rect);
  const auto Hue=Hues[I];
  A.Box(Rect.X,Rect.Y,Rect.W,Rect.H,Active?Hue:Hot?Rail:Tile);
  A.Box(Rect.X,Rect.Y,4,Rect.H,Hue);
  A.Word(Names[I],Rect.X+18,107,226,22,Active?Ink:Paper);
  A.Word(Notes[I],Rect.X+18,134,270,15,Active?Ink:Soft);
  int Total=0;
  for(int J=0;J<Count;++J)Total+=int(Rows[J].Shows(EPage(I)));
  A.Word(FString::Printf(TEXT("%02d"),Total),Rect.X+299,117,65,26,Active?Ink:Hue,2);
 }
 const FRow* Selected=Order.Row()>=0?&Rows[Order.Row()]:nullptr;
 if(Selected){
  A.Word(FString::Printf(TEXT("%02d / %02d    UP + DOWN   Select"),Order.At+1,Order.Count),51,174,376,17,Soft);
  A.Button(Earlier,TEXT("<<"),Paper);
  A.Button(Later,TEXT(">>"),Paper);
  for(int I=0;I<Visible&&I+Order.Top<Order.Count;++I)
   A.Row(Line(I),Rows[Order.Items[Order.Top+I]],Order.At==Order.Top+I);
  A.Detail(*Selected);
 }else{
  A.Box(48,177,1184,413,Panel);A.Gem(640,263,31,Mint);A.Gem(640,263,10,Paper);
  A.Word(TEXT("No points waiting"),95,325,1090,32,Paper,1);
  A.Word(TEXT("See Milestones to find your next unlock or revisit a trained board."),95,380,1090,22,Soft,1);
  A.Word(TEXT("A / Enter   Show all boards"),95,441,1090,20,Mint,1);
 }
 const bool CanMark=Writable&&Selected&&Selected->Bar.Key.Valid(P.GunCount());
 const FString MarkText=!Writable?TEXT("Pins locked"):!CanMark?TEXT("No new goal"):Selected->Bar.Tracked?
  TEXT("X / R   Clear pin"):HasPin?TEXT("X / R   Replace pin"):TEXT("X / R   Pin goal");
 const bool SeekSpend=Order.Page!=EPage::Spend;
 A.Button(Jump,Selected?FString(TEXT("A / Enter   "))+Destination(*Selected):FString(TEXT("A / Enter   Milestones")),Mint,true);
 A.Button(Mark,MarkText,Gold,false,CanMark);
 A.Button(Locate,HasPin?TEXT("Y / C   Find pin"):SeekSpend?TEXT("Y / C   Spend now"):TEXT("Y / C   All boards"),Paper);
 A.Button(Resume,TEXT("Menu / Tab   Resume"),Paper);
 A.Button(Back,Direct?TEXT("B / Esc   Skills"):TEXT("B / Esc   Build room"),Paper);
 if(Until>F.Clock)A.Word(Message,49,596,1183,18,Warning?Rose:Mint);
 else A.Word(TEXT("LB / RB  or  Q / E   Switch lists        LEFT / RIGHT   Skip six        Wheel or arrows   Browse"),50,597,1180,17,Soft);
 A.Word(Writable?TEXT("One goal per save slot. Opening a board spends no points."):
   P.ReadOnly()?TEXT("Protected profile. Pin changes are unavailable."):TEXT("Practice. This session cannot change your campaign goal."),
   49,684,1182,15,Soft,1);
}
#endif
