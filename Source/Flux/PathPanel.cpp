#include "OperatorPaths.h"
#include "PathTree.h"
#include "Field.h"
#include "Hero.h"
#include "AudioFX.h"
#include "AcousticBank.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

void FOperatorPaths::Open(AField& F)
{
 if(!F.Menu||!F.HeroPage||!F.P||!SlipPaths::ValidHero(F.P->Hero)||F.Builds.Active||F.Ward.Active)return;
 Active=true;Notice.Reset();Confirm=false;Suggestion=INDEX_NONE;
 Across=Flick={};FocusAt=F.Clock;ChosenAt=-5;
 Node=FMath::Max(0,SlipPaths::Pick(Read(*F.P,F.P->Hero),0)-1);
 F.Vector.PinReady=false;F.Vector.PageHeld=0;F.PadFeel.Sprinting=false;F.BlockTrigger=true;
 FluxSoundAtGain(F.GetWorld(),FluxAcoustic::PathMove,.28f);
}

void FOperatorPaths::Input(AField& F,APlayerController& PC,bool Accept,bool Toggle)
{
 using namespace SlipPaths;
 if(!F.Menu||!F.HeroPage||!Active||!F.P||!ValidHero(F.P->Hero)||!ValidNode(Node)){
  Active=Confirm=false;Suggestion=INDEX_NONE;return;
 }
 auto& P=*F.P;
 const int H=P.Hero,Old=Read(P,H);
 const bool Block=F.Rejoin.BlockPad;
 const bool ReadOnly=F.Proof.Active||(!F.Practice&&P.ReadOnly());
 const bool Review=Suggestion!=INDEX_NONE;
 auto Press=[&](FKey Pad,FKey Key){return (!Block&&PC.WasInputKeyJustPressed(Pad))||PC.WasInputKeyJustPressed(Key);};
 auto Hit=[&](Tree::FZone Zone){return F.Pointer.Hit(Zone.X,Zone.Y,Zone.W,Zone.H);};
 auto Sound=[&](int Id,float Gain){FluxSoundAtGain(F.GetWorld(),Id,Gain);};
 auto Focus=[&](){FocusAt=F.Clock;Confirm=false;Notice.Reset();Sound(FluxAcoustic::PathMove,.28f);};
 auto Refuse=[&](const FString& Line){Notice=Line;Sound(FluxAcoustic::PathBlocked,.36f);};
 if((Toggle&&(!Block||PC.WasInputKeyJustPressed(EKeys::P)))||Hit(Tree::Back)||
    Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Press(EKeys::Gamepad_Special_Right,EKeys::Tab)||
    Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||Press(EKeys::Gamepad_RightThumbstick,EKeys::H)||PC.WasInputKeyJustPressed(EKeys::I)){
  Sound(FluxAcoustic::UiBack,.36f);
  if(Confirm||Review){
   Confirm=false;Suggestion=INDEX_NONE;Notice.Reset();FocusAt=F.Clock;return;
  }
  Active=false;F.BlockTrigger=true;F.PadFeel.Exit(F,PC);return;
 }
 const auto Stick=F.PadFeel.MoveRaw;
 const bool Vertical=FMath::Abs(Stick.Y)>=FMath::Abs(Stick.X);
 const int X=Across.Move(Vertical?0.f:float(-Stick.X),F.Clock,Block||F.PadFeel.BlockMove);
 const int Y=Flick.Move(Vertical?float(Stick.Y):0.f,F.Clock,Block||F.PadFeel.BlockMove);
 const bool L=Press(EKeys::Gamepad_DPad_Left,EKeys::Left)||X<0;
 const bool R=Press(EKeys::Gamepad_DPad_Right,EKeys::Right)||X>0;
 const bool D=Press(EKeys::Gamepad_DPad_Down,EKeys::Down)||Y>0;
 const bool U=Press(EKeys::Gamepad_DPad_Up,EKeys::Up)||Y<0;
 if(L||R||D||U){
  // Ambiguous or simultaneous inputs can move the focus, never equip.
  if(Review){
   if(L!=R)Suggestion=1-Suggestion;
   if(U!=D)Suggestion=INDEX_NONE;
  }else Node=Move(Node,int(R)-int(L),int(D)-int(U));
  Focus();return;
 }
 if(Press(EKeys::Gamepad_FaceButton_Top,EKeys::G)||Hit(Tree::Advice)||(Review&&(Hit(Tree::Previous)||Hit(Tree::Next)))){
  if(P.Level<Need[0]){Refuse(TEXT("Reach level 2 to try suggested builds."));return;}
  Suggestion=Review?1-Suggestion:NextSide(H,P.Level,Old);
  FocusAt=F.Clock;Confirm=false;Notice.Reset();Sound(FluxAcoustic::UiSuggest,.44f);return;
 }
 if(Block&&!PC.WasInputKeyJustPressed(EKeys::Enter)&&!PC.WasInputKeyJustPressed(EKeys::SpaceBar))Accept=false;
 if(F.Pointer.Pressed){
  const int Target=Tree::Hit(F.Pointer.X,F.Pointer.Y);
  if(Target>=0){
   if(Review||Target!=Node||Confirm){Suggestion=INDEX_NONE;Node=Target;Focus();return;}
   Accept=true;
  }
 }
 const bool Clear=!Review&&(Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)||Hit(Tree::Undo));
 Accept|=Hit(Tree::Apply);
 if(!Clear&&!Accept)return;
 if(ReadOnly){Refuse(F.Proof.Active?TEXT("Range preview only. Practice changes in the Gauntlet."):TEXT("This save is read only."));return;}
 if(Clear){
  if(!Pick(Old,Node/2)){Refuse(TEXT("Nothing selected on this row."));return;}
  if(Node<2){
   if(!Confirm)Sound(FluxAcoustic::PathBlocked,.33f);
   Confirm=true;Notice.Reset();return;
  }
 }
 if(!Review&&!SlipPaths::Open(Old,Node,P.Level)){
  Refuse(P.Level<Need[Node/2]?FString::Printf(TEXT("Reach level %d to unlock this row."),Need[Node/2]):FString(TEXT("Choose an opening first.")));return;
 }
 const int Next=Review?Suggest(H,Suggestion,P.Level):Confirm?0:Write(Old,Node,P.Level,Clear);
 Confirm=false;Suggestion=INDEX_NONE;
 if(Next==Old){Notice=TEXT("Already equipped. Browse freely.");return;}
 P.HeroPaths.SetNumZeroed(Heroes);
 P.HeroPaths[H]=Next;
 ChosenAt=F.Clock;
 if(Review)Node=ActionRow*2+int(Other(Next));
 Notice=Window.Alive(H,F.Age)?TEXT("Changes apply to your next power."):Review?TEXT("Suggested build equipped. Adjust any row."):
          Next?TEXT("Path updated. Switch freely between fights."):TEXT("Standard power restored.");
 if(!F.Practice)F.Store();
 Sound(FluxAcoustic::PathApply,.43f);
}

namespace PathDisplay
{
 using namespace SlipPaths;
 static FString GoalText(const FGoal& G){
  if(G.Count==1)return Goal(G.Event);
  return FString::Printf(TEXT("%s   x%d"),Goal(G.Event),G.Count);
 }
 static const TCHAR* Tip(EGoal Kind){
  switch(Kind){
   case EGoal::AirHit:case EGoal::AirCast:return TEXT("Jumping or riding a tether counts.");
   case EGoal::Aimed:return TEXT("Raise sights before firing.");
   case EGoal::Steady:return TEXT("Stay grounded below 0.6 m/s.");
   case EGoal::MovingCast:return TEXT("Move at least 1.8 m/s as you cast.");
   case EGoal::Guarded:return TEXT("Check your shield as you fire.");
   case EGoal::Swap:return TEXT("Use a gun other than your first.");
   case EGoal::Reload:return TEXT("Wait until the magazine refills.");
   case EGoal::Linked:return TEXT("Stay inside the kite's signal.");
   case EGoal::Loom:return TEXT("Repeat hits on one mark count.");
   case EGoal::Hit:case EGoal::Close:case EGoal::Far:case EGoal::Burn:case EGoal::Crit:
    return TEXT("One credit per shot, even with pellets.");
   case EGoal::Bell:case EGoal::Net:return TEXT("Beams and hazards do not count.");
   case EGoal::Parry:return TEXT("Face an incoming bolt during guard.");
   case EGoal::Spin:return TEXT("Shoot twice before the disc returns.");
   case EGoal::Shell:return TEXT("Keep foes near the landing ring.");
   case EGoal::Crossing:return TEXT("Step through even at full charge.");
   case EGoal::Spell:return TEXT("A failed cast never counts.");
   case EGoal::Pulse:return TEXT("At least one hit per pulse.");
   default:return TEXT("Use before the countdown ends.");
  }
 }
 static const TCHAR* GiftTip(EGift Kind){
  switch(Kind){
   case EGift::Guard:return TEXT("Stacks up to 25% HP. Keeps larger shields.");
   case EGift::Scorch:return TEXT("Ordinary foes only. Lasts 2.1s.");
   case EGift::Flash:return TEXT("Stuns ordinary foes for 0.85s.");
   case EGift::Erase:return TEXT("Prioritizes the closest visible bolt.");
   case EGift::Rack:return TEXT("Rounds up. Cannot overfill a magazine.");
   case EGift::Evade:case EGift::Purge:return TEXT("Keeps a longer evade already in progress.");
   default:return TEXT("Applies immediately on the second press.");
  }
 }

 static const TCHAR* RowName(int Row){
  return Row==0?TEXT("OPENING"):Row==1?TEXT("STYLE"):Row==2?TEXT("FINISH"):TEXT("ACTION");
 }
 static const TCHAR* Beat(int Row){return Row==0?TEXT("8s"):Row==1?TEXT("On use"):Row==2?TEXT("5s"):TEXT("4s");}
 void Diagram(AFluxHUD& HUD,float X,float Y,float U,int H,bool Alt,float Elapsed,bool Motion);
 static float Fit(const FString& Text,float Max,float Size){
  static TWeakObjectPtr<UFont> Face;
  if(!Face.IsValid())Face=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/RobotoDistanceField.RobotoDistanceField"));
  UFont* Font=Face.IsValid()?Face.Get():GEngine->GetLargeFont();
  if(!Font||Text.IsEmpty())return Size;
  const float Scale=Size/FMath::Max(Font->GetMaxCharHeight(),1.f);
  int32 W=0,H=0;
  UCanvas::ClippedStrLen(Font,Scale,Scale,W,H,FStringView(Text));
  return Size*FMath::Min(1.f,Max/FMath::Max(1.f,float(W)));
 }
}

void FOperatorPaths::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas,UTexture2D* Portrait)const
{
 using namespace SlipPaths;
 using PathDisplay::Fit;
 using PathDisplay::GoalText;
 if(!HUD||!Canvas||!F.P||!ValidHero(F.P->Hero)||!ValidNode(Node)||!Canvas->SizeX||!Canvas->SizeY)return;
 const auto& P=*F.P;
 const int H=P.Hero,Current=Read(P,H);
 const bool Review=Suggestion!=INDEX_NONE,Motion=F.Tune[6]>.5f&&F.OutputCab.Applied.Flash>25;
 const bool ReadOnly=F.Proof.Active||(!F.Practice&&P.ReadOnly());
 const int Code=Review?Suggest(H,Suggestion,P.Level):Current;
 const int Row=Review?ActionRow:Node/2,Side=Review?Suggestion:Node%2;
 const int FocusNode=Row*2+Side;
 const auto& D=Deck[H];const auto& Alt=Second[H];
 const bool PreviewAlt=Row==ActionRow?Side!=0:Other(Code);
 const bool Equipped=Pick(Code,Row)==1+Side,Unlocked=SlipPaths::Open(Code,FocusNode,P.Level);
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float X0=(Canvas->SizeX-1280.f*U)*.5f,Y0=(Canvas->SizeY-720.f*U)*.5f;
 const FLinearColor Ink(.003f,.009f,.021f),Panel(.011f,.024f,.041f),Tile(.019f,.042f,.066f),Wire(.074f,.16f,.215f),
  White(.95f,.98f,1),Grey(.53f,.66f,.75f),Dim(.32f,.45f,.54f),Gold(1,.69f,.31f),Accent=Crew::Color(H);
 const auto ActiveInk=FMath::Lerp(Tile,Accent,.075f);
 const auto FitInk=Review?Gold:Accent;
 const auto Teal=FLinearColor(.35f,.94f,.8f);
 auto Box=[&](float X,float Y,float W,float Height,FLinearColor C){HUD->DrawRect(C,X0+X*U,Y0+Y*U,W*U,Height*U);};
 auto Stroke=[&](float A,float B,float C,float E,FLinearColor InkColor,float Size=2.f){
  HUD->DrawLine(X0+U*A,Y0+U*B,X0+U*C,Y0+U*E,InkColor,FMath::Max(1.f,U*Size));
 };
 auto Text=[&](const FString& S,float X,float Y,float Size,float Limit,FLinearColor C,bool Center=false){
  const float Actual=Fit(S,Limit,Size);
  FluxText(Canvas,S,X0+X*U,Y0+(Y+.5f*(Size-Actual))*U,Actual*U,C,Center);
 };
 auto Tick=[&](float A,float B,FLinearColor C){
  Stroke(A-6,B,A-1,B+5,C,2.7f);Stroke(A-1,B+5,A+8,B-6,C,2.7f);
 };
 auto Over=[&](Tree::FZone Zone){return F.Pointer.Cursor&&F.Pointer.Over(Zone.X,Zone.Y,Zone.W,Zone.H);};
 auto Control=[&](Tree::FZone Zone,const FString& S,FLinearColor Color,bool Emphasis=false){
  Box(Zone.X,Zone.Y,Zone.W,Zone.H,Emphasis?FitInk:Over(Zone)?Wire:Tile);
  if(Over(Zone))Box(Zone.X,Zone.Y+Zone.H-3,Zone.W,3,White);
  Text(S,Zone.Center(),Zone.Middle()-10,18,Zone.W-20,Emphasis?Ink:Color,true);
 };
 const float Elapsed=FMath::Max(0.f,F.Clock-FocusAt);
 HUD->DrawRect(Ink,0,0,Canvas->SizeX,Canvas->SizeY);
 // Header shows the currently equipped move even while inspecting a draft.
 Box(39,26,1200,93,Panel);
 Box(39,26,4,93,Accent);
 if(Portrait)HUD->DrawTexture(Portrait,X0+48*U,Y0+26*U,81.375f*U,93*U,0,0,1,1);
 Text(FString::Printf(TEXT("CREW     /     %s     /     LV %d"),Crew::Name(H),P.Level),150,38,16,295,Accent);
 Text(TEXT("Power paths"),149,58,37,300,White);
 Box(465,43,1,59,Wire);
 Text(FString::Printf(TEXT("DOWN / Z      %s"),Crew::Power(H)),494,36,20,366,White);
 Text(Current?FString::Printf(TEXT("Follow up with %s"),ActionName(H,Current)):FString(TEXT("Choose an opening to add a second move.")),494,65,18,366,Current?Accent:Grey);
 Text(H==Crew::Rill?TEXT("Recall Foxfire before the follow-up."):TEXT("The second press keeps your cooldown."),494,91,15,366,Grey);
 Box(890,43,1,59,Wire);
 const float Cooldown=Crew::Cooldown(F.P.Get());
 Text(FString::Printf(TEXT("%.1fs  COOLDOWN"),Cooldown),918,36,16,280,Grey);
 Text(F.HeroCD>.05f?FString::Printf(TEXT("Ready in %.1fs"),F.HeroCD):FString(TEXT("Power ready")),918,57,22,279,F.HeroCD>.05f?White:Teal);
 Box(919,94,285,4,Wire);
 Box(919,94,285*(1.f-FMath::Clamp(F.HeroCD/FMath::Max(.01f,Cooldown),0.f,1.f)),4,Accent);

 Text(Review?TEXT("SUGGESTED BUILD"):TEXT("CHOOSE ONE PER ROW"),41,136,16,280,Review?Gold:White);
 Text(Review?TEXT("Compare both routes before applying"):TEXT("Mix either side. Style and finish are optional."),317,136,16,445,Grey);
 // A shared link at each junction makes every permitted cross-tree move
 // visible. An unchosen style is a pass-through, never a hidden prerequisite.
 for(int J=0;J<Rows-1;++J){
  const int A=StageRow(J),B=StageRow(J+1);
  const auto Left=Tree::PickBox(A*2),Right=Tree::PickBox(A*2+1);
  const float Bottom=Left.Y+Left.H,Mid=Bottom+12.5f,Next=Bottom+25.f;
  for(const auto Z:{Left,Right})Stroke(Z.Center(),Bottom,Z.Center(),Next,Wire,1.4f);
  Stroke(Left.Center(),Mid,Right.Center(),Mid,Wire,1.4f);
  const int Above=Pick(Code,A),Below=Pick(Code,B);
  if(Above||Below){
   const float In=Above?Tree::PickBox(A*2+Above-1).Center():450.f;
   const float Out=Below?Tree::PickBox(B*2+Below-1).Center():450.f;
   if(Above)Stroke(In,Bottom,In,Mid,FitInk,2.4f);
   if((Above&&Below)||(!Above&&Below&&J==2)||(Above&&!Below&&J==1&&Pick(Code,2)))Stroke(In,Mid,Out,Mid,FitInk,2.4f);
   if(Below)Stroke(Out,Mid,Out,Next,FitInk,2.4f);
   if(Above&&Below&&Motion){
    const auto V=FMath::Frac(Elapsed*.75f+2.f-J*.12f);
    const float X=FMath::Lerp(In,Out,FMath::Clamp(2.f*V-.5f,0.f,1.f));
    const float Y=V<.25f?Bottom+50.f*V:V>.75f?Mid+(V-.75f)*50.f:Mid;
    Box(X-2.5f,Y-2.5f,5,5,White);
   }
  }
 }
 if(Code&&!Pick(Code,1)&&Pick(Code,2))Stroke(450,365.5f,450,467.5f,FitInk,2.4f);
 for(int J=0;J<Rows;++J){
  const int I=StageRow(J),Picked=Pick(Code,I);
  const float Y=Tree::PickBox(I*2).Y;
  const bool Available=SlipPaths::Open(Code,I*2,P.Level);
  Text(PathDisplay::RowName(I),41,Y+7,16,102,Available?White:Grey);
  Text(FString::Printf(TEXT("LV %d"),Need[I]),41,Y+29,15,96,Available?Accent:Grey);
  Text(PathDisplay::Beat(I),41,Y+49,15,96,Grey);
  for(int C=0;C<2;++C){
   const int N=2*I+C;
   const auto Cell=Tree::PickBox(N);
   const bool Focused=N==FocusNode,Chosen=Picked==C+1;
   const float X=Cell.X,W=Cell.W;
   const auto Ground=Chosen?ActiveInk:Available?Tile:Panel;
   Box(X,Y,W,Cell.H,Focused?Gold:Over(Cell)?Grey:Chosen?FitInk:Wire);
   const float Border=Focused?2.5f:1.f;
   Box(X+Border,Y+Border,W-2*Border,Cell.H-2*Border,Ground);
   if(Chosen){
    Box(X+6,Y+11,3,55,FitInk);
    Tick(X+W-25,Y+24,Motion&&F.Clock-ChosenAt<.28f?White:FitInk);
   }else if(!Available){
    Box(X+W-31,Y+20,12,10,Dim);
    Stroke(X+W-29,Y+22,X+W-29,Y+15,Dim);
    Stroke(X+W-21,Y+22,X+W-21,Y+15,Dim);
    Stroke(X+W-29,Y+15,X+W-21,Y+15,Dim);
   }else if(Focused)Box(X+W-28,Y+19,8,8,Gold);
   if(Focused)Box(X+12,Y-2,Motion?17+19*FMath::Min(1.f,Elapsed*7.f):36,4,Gold);
   const FString Summary=I==0?GoalText(D.Gates[C]):I==ActionRow?FString(C?Alt.Short:Routes[H].Summary):
                          I==1?FString(Gift(D.Styles[C].Gift)):FString(Goal(D.Finals[C].Event));
   Text(Label(H,N),X+19,Y+10,21,W-61,Available?White:Grey);
   Text(Summary,X+19,Y+42,16,W-34,Chosen?FitInk:Available?Grey:Dim);
  }
 }
 Box(781,132,458,431,Panel);Box(781,132,458,3,Review?Gold:Accent);
 Text(Review?FString::Printf(TEXT("BUILD %d OF 2   /   PREVIEW"),Suggestion+1):
   FString::Printf(TEXT("%s   /   %s"),PathDisplay::RowName(Row),Equipped?TEXT("EQUIPPED"):Unlocked?TEXT("PREVIEW"):TEXT("LOCKED")),
   806,144,15,405,Review?Gold:Accent);
 Text(PreviewAlt?Alt.Name:D.Action,804,164,30,407,White);
 PathDisplay::Diagram(*HUD,X0+1010*U,Y0+258*U,U,H,PreviewAlt,Elapsed,Motion);
 Text(PreviewAlt?Alt.Effect:D.Effect,805,323,18,410,White);
 Text(PreviewAlt?Alt.Detail:D.Detail,805,348,16,410,Grey);
 Box(805,377,410,1,Wire);
 if(Review){
  Text(FString(TEXT("1    "))+GoalText(D.Gates[Pick(Code,0)-1]),806,391,17,410,White);
  Text(FString::Printf(TEXT("2    DOWN / Z     %s"),ActionName(H,Code)),806,416,17,410,Accent);
  Text(Pick(Code,1)?FString(TEXT("3    "))+Gift(D.Styles[Pick(Code,1)-1].Gift):FString(TEXT("3    Style unlocks at level 8")),806,441,17,410,Pick(Code,1)?White:Grey);
  Text(Pick(Code,2)?FString::Printf(TEXT("4    %s    /    %s"),Goal(D.Finals[Pick(Code,2)-1].Event),Gift(D.Finals[Pick(Code,2)-1].Gift)):
       FString(TEXT("4    Finish unlocks at level 18")),806,466,17,410,Pick(Code,2)?White:Grey);
  Control(Tree::Previous,TEXT("<"),White);Control(Tree::Next,TEXT(">"),White);
  Text(TEXT("Compare builds"),1015,523,17,270,Gold,true);
 }else{
  Text(Row==ActionRow?(Side?TEXT("ALTERNATE ACTION"):TEXT("STANDARD ACTION")):Label(H,Node),805,391,22,408,Gold);
  if(Row==0){
   Text(FString(TEXT("Within 8s    /    "))+GoalText(D.Gates[Side]),805,424,18,410,White);
   Text(PathDisplay::Tip(D.Gates[Side].Event),805,452,16,410,Grey);
  }else if(Row==ActionRow){
   Text(FString(TEXT("Other option    /    "))+(Side?D.Action:Alt.Name),805,424,18,410,White);
   Text(Side?D.Effect:Alt.Effect,805,452,16,410,Grey);
  }else if(Row==1){
   Text(Gift(D.Styles[Side].Gift),805,424,18,410,White);
   Text(PathDisplay::GiftTip(D.Styles[Side].Gift),805,452,16,410,Grey);
  }else{
   Text(FString(TEXT("Within 5s    /    "))+Goal(D.Finals[Side].Event),805,424,18,410,White);
   Text(Gift(D.Finals[Side].Gift),805,452,17,410,Accent);
  }
  Text(Row==2?PathDisplay::Tip(D.Finals[Side].Event):Row==1?TEXT("Granted when you use the follow-up."):
       H==Crew::Rill?TEXT("Recall the fox. Then use DOWN / Z within 4s."):TEXT("After the opening, press DOWN / Z within 4s."),805,506,17,410,Grey);
 }
 FString Hint;
 if(F.SaveFail&&!F.Practice)Hint=TEXT("Save failed. Check disk space and retry.");
 else if(Confirm)Hint=TEXT("Reset this operator's opening, action, style and finish?");
 else if(!Notice.IsEmpty())Hint=Notice;
 else if(ReadOnly)Hint=F.Proof.Active?TEXT("Range preview only. Practice paths in the Gauntlet."):TEXT("This save is read only.");
 else if(Review)Hint=TEXT("Applying this build replaces the unlocked rows for this operator only.");
 else if(P.Level<Need[Row])Hint=FString::Printf(TEXT("This row opens at level %d. You are level %d."),Need[Row],P.Level);
 else if(!Unlocked)Hint=TEXT("Choose an opening to enable this branch.");
 else if(Window.Alive(H,F.Age))Hint=TEXT("Your current power keeps its path. Changes apply next time.");
 else Hint=TEXT("Press DOWN / Z to cast. Complete your opening, then press it again.");
 Text(Hint,42,586,19,940,Confirm||Review?Gold:White);
 Text(F.Practice?TEXT("PRACTICE ONLY"):ReadOnly?TEXT("READ ONLY"):TEXT("FREE TO CHANGE"),1116,588,16,220,ReadOnly?Grey:Teal,true);
 Box(40,620,1200,1,Wire);
 Text(Review?TEXT("LEFT / RIGHT    Compare"):TEXT("STICK / ARROWS    Browse"),41,653,17,240,White);
 Control(Tree::Apply,ReadOnly?TEXT("Preview only"):Review?TEXT("A / ENTER   Apply build"):Confirm?TEXT("A / ENTER   Reset path"):
    Equipped?TEXT("Equipped"):Unlocked?TEXT("A / ENTER   Choose"):TEXT("Locked"),Unlocked?Accent:Grey,!ReadOnly&&(Review||Confirm||(!Equipped&&Unlocked)));
 if(!Review&&!Confirm)Control(Tree::Undo,Row==0?TEXT("X / R   Reset path"):Row==ActionRow?TEXT("X / R   Default"):TEXT("X / R   Clear row"),Gold);
 if(!Confirm)Control(Tree::Advice,Review?TEXT("Y / G   Other build"):TEXT("Y / G   Suggest build"),White);
 Control(Tree::Back,Confirm||Review?TEXT("B / ESC   Cancel"):TEXT("B / ESC   Crew"),White);
}

void FOperatorPaths::Status(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
 using namespace SlipPaths;
 if(!HUD||!Canvas||!F.P||F.Menu||F.Proof.Active||F.Wait>0||F.Dead||F.Clear||F.P->Hero!=Window.Hero||!ValidHero(Window.Hero))return;
 const bool Note=F.Age<ResultUntil&&!Result.IsEmpty();
 const bool Effect=Window.Phase==EPhase::Off&&Action.Duration>1.f&&Action.Playing(F.P->Hero,F.Age);
 if(!Note&&!Effect&&!Window.Alive(F.P->Hero,F.Age))return;
 const bool Armed=Window.Phase==EPhase::Armed;
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float Height=Canvas->SizeY/U;
 const float Y=Height-(F.PowerTime>0||F.Mobility.Launch||Window.Hero==Crew::Rill||Window.Hero==Crew::Orris||Window.Hero==Crew::Suri||Window.Hero>=Crew::Kest?301:271);
 const FLinearColor Accent=Crew::Color(Window.Hero),Ink(.003f,.008f,.016f,.96f),White(.94f,.98f,1);
 HUD->DrawRect(Ink,30*U,Y*U,310*U,37*U);
 HUD->DrawRect(Accent,30*U,Y*U,4*U,37*U);
 FString Line;
 const bool Progress=Window.Phase==EPhase::Building;
 const bool Timer=!Note||Armed||Effect;
 if(Note)Line=Result;
 else if(Effect){
  Line=ActionName(Window.Hero,Window.Code);
  if(Window.Hero==1)Line+=FString::Printf(TEXT("    %d / 4 pulses"),Action.Pulses);
  else if(Window.Hero==4||Window.Hero==Crew::Rill)Line+=FString::Printf(TEXT("    %d drawn"),Action.Blocks);
  else if(Window.Hero==Crew::Briar||Window.Hero==Crew::Echo||Window.Hero==Crew::Vale)
   Line+=FString::Printf(TEXT("    %d blocks left"),Action.Remaining);
  else if(Window.Hero==2||Window.Hero==Crew::Lyra)Line+=Window.Hero==2?TEXT("    +18% gunfire"):TEXT("    +22% gunfire");
  else if(Window.Hero==3)Line+=FString::Printf(TEXT("    %d / 6 hits"),Action.Hits);
 }
 else if(Armed&&Window.Hero==Crew::Rill&&F.Firefly.Active())Line=TEXT("DOWN / Z    Recall fox");
 else if(Armed)Line=FString(TEXT("DOWN / Z    "))+ActionName(Window.Hero,Window.Code);
 else if(Progress&&NeedCount(Window.Hero,Window.Code)>1)
  Line=FString::Printf(TEXT("%s   %d/%d"),Goal(Window.GoalNow()),Window.Count,NeedCount(Window.Hero,Window.Code));
 else Line=FString(Progress?TEXT(""):TEXT("Finish   /   "))+Goal(Window.GoalNow());
 const float Size=PathDisplay::Fit(Line,Timer?234.f:283.f,16.f);
 FluxText(Canvas,Line,44*U,(Y+7+(16.f-Size)*.5f)*U,Size*U,Armed?Accent:White);
 if(Timer){
  const float Left=FMath::Max(0.f,(Effect?Action.Started+Action.Duration:Window.Until)-F.Age);
  FluxText(Canvas,FString::Printf(TEXT("%.1fs"),Left),291*U,(Y+7)*U,15*U,White);
  HUD->DrawRect(Accent,34*U,(Y+34)*U,306*U*FMath::Clamp(Left/(Effect?Action.Duration:Armed?4.f:Progress?8.f:5.f),0.f,1.f),3*U);
 }
}


