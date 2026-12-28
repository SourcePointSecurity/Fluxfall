#include "OperatorPaths.h"
#include "Field.h"
#include "Hero.h"
#include "AudioFX.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

void FOperatorPaths::Open(AField& F)
{
 if(!F.Menu||!F.HeroPage||!F.P||!SlipPaths::ValidHero(F.P->Hero)||F.Builds.Active||F.Ward.Active)return;
 Active=true;Notice.Reset();Confirm=false;
 Node=FMath::Max(0,SlipPaths::Pick(Read(*F.P,F.P->Hero),0)-1);
 F.Vector.PinReady=false;F.Vector.PageHeld=0;F.PadFeel.Sprinting=false;F.BlockTrigger=true;
}
void FOperatorPaths::Input(AField& F,APlayerController& PC,bool Accept,bool Toggle)
{
 using namespace SlipPaths;
 if(!F.Menu||!F.HeroPage||!Active||!F.P||!ValidHero(F.P->Hero)||!ValidNode(Node)){Active=Confirm=false;return;}
 auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 if(Toggle||Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Press(EKeys::Gamepad_Special_Right,EKeys::Tab)||
    Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||Press(EKeys::Gamepad_RightThumbstick,EKeys::H)||PC.WasInputKeyJustPressed(EKeys::I)){
  if(Confirm){Confirm=false;return;}
  Active=false;F.BlockTrigger=true;F.PadFeel.Exit(F,PC);return;
 }
 const bool Left=Press(EKeys::Gamepad_DPad_Left,EKeys::Left),Right=Press(EKeys::Gamepad_DPad_Right,EKeys::Right);
 const bool Down=Press(EKeys::Gamepad_DPad_Down,EKeys::Down),Up=Press(EKeys::Gamepad_DPad_Up,EKeys::Up);
 if(Left||Right||Down||Up){
  Node=Move(Node,int(Right)-int(Left),int(Down)-int(Up));Confirm=false;Notice.Reset();return;
 }
 if(F.Proof.Active)return;
 auto& P=*F.P;
 const int H=P.Hero,Old=Read(P,H);
 const bool Clear=Press(EKeys::Gamepad_FaceButton_Left,EKeys::R);
 if(Clear){
  if(!Pick(Old,Node/2)){Notice=TEXT("Nothing selected on this row.");return;}
  if(Node<2&&Old>=3){Confirm=true;Notice.Reset();return;}
 }
 if(!Accept&&!Clear)return;
 if(!SlipPaths::Open(Old,Node,P.Level)){
  Notice=P.Level<Need[Node/2]?FString::Printf(TEXT("Reach level %d to choose here."),Need[Node/2]):FString(TEXT("Choose an opening first."));return;
 }
 const int Next=Confirm?0:Write(Old,Node,P.Level,Clear);Confirm=false;
 if(Next==Old){Notice=TEXT("Already equipped. Browse freely.");return;}
 P.HeroPaths.SetNumZeroed(Heroes);
 P.HeroPaths[H]=Next;
 Notice=Window.Alive(H,F.Age)?TEXT("Saved for your next power."):Next?TEXT("Path updated. Changes are free."):TEXT("Standard power restored.");
 if(!F.Practice)F.Store();
 FluxSound(F.GetWorld(),17);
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
 static const TCHAR* RowName(int Row){return Row==0?TEXT("OPENING"):Row==1?TEXT("STYLE"):TEXT("FINISH");}
}

void FOperatorPaths::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas,UTexture2D* Portrait)const
{
 using namespace SlipPaths;
 if(!HUD||!Canvas||!F.P||!ValidHero(F.P->Hero)||!ValidNode(Node))return;
 const auto& P=*F.P;const int H=P.Hero,Code=Read(P,H),Row=Node/2,Side=Node%2;
 const auto& D=Deck[H];
 const bool Equipped=Pick(Code,Row)==1+Side,Unlocked=SlipPaths::Open(Code,Node,P.Level);
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float X0=(Canvas->SizeX-1280*U)*.5f,Y0=(Canvas->SizeY-720*U)*.5f;
 const FLinearColor Ink(.003f,.009f,.021f),Panel(.011f,.024f,.041f),Line(.052f,.104f,.145f),
  White(.95f,.98f,1),Grey(.51f,.65f,.75f),Gold(1,.69f,.31f),Accent=Crew::Color(H);
 auto Rect=[&](float X,float Y,float W,float Height,FLinearColor C){HUD->DrawRect(C,X0+X*U,Y0+Y*U,W*U,Height*U);};
 auto Text=[&](const FString& S,float X,float Y,float Size,FLinearColor C,bool Center=false){FluxText(Canvas,S,X0+X*U,Y0+Y*U,Size*U,C,Center);};
 HUD->DrawRect(Ink,0,0,Canvas->SizeX,Canvas->SizeY);
 Rect(44,31,1192,130,Panel);Rect(44,31,5,130,Accent);
 if(Portrait)HUD->DrawTexture(Portrait,X0+60*U,Y0+33*U,112*U,128*U,0,0,1,1);
 Text(FString::Printf(TEXT("CREW    /    %s    /    PATHS"),Crew::Name(H)),190,44,17,Accent);
 Text(D.Action,188,70,36,White);
 Text(D.Effect,190,119,18,Grey);
 Rect(710,51,1,90,Line);
 Text(FString::Printf(TEXT("DOWN / Z    %s"),Crew::Power(H)),742,48,20,White);
 Text(TEXT("Complete the opening in 8s."),742,81,17,Grey);
 Text(H==Crew::Rill?TEXT("Recall first, then DOWN / Z within 4s."):TEXT("Press DOWN / Z again within 4s."),742,109,17,Accent);
 Text(FString::Printf(TEXT("LV  %d"),P.Level),1149,50,20,Gold,true);
 Text(F.Proof.Active?TEXT("PREVIEW"):F.Practice?TEXT("PRACTICE"):TEXT("CAMPAIGN"),1149,95,15,Grey,true);
 Text(TEXT("Choose one per row. Mix either side."),45,183,19,White);
 Text(Code?TEXT("ONE PATH ACTIVE"):TEXT("STANDARD"),663,187,15,Code?Accent:Grey,true);
 for(int I=0;I<3;++I){
  const float Y=228+I*119;
  const int Picked=Pick(Code,I);
  const bool Available=SlipPaths::Open(Code,I*2,P.Level);
  Text(PathDisplay::RowName(I),45,Y+20,16,Available?Accent:Grey);
  Text(FString::Printf(TEXT("LV %d"),Need[I]),45,Y+49,17,Available?White:Grey);
  for(int C=0;C<2;++C){
   const float X=149+C*305;
   const bool Hover=Node==I*2+C,Chosen=Picked==C+1;
   if(I>0)Rect(X+140,Y-18,3,18,Chosen?Accent:Line);
   Rect(X,Y,292,101,Hover?Accent:Chosen?Line:Panel);
   if(Hover)Rect(X+3,Y+3,286,95,Panel);
   if(Chosen)Rect(X+9,Y+14,4,73,Accent);
   Text(Label(H,I*2+C),X+22,Y+11,22,Available?White:Grey);
   Text(Chosen?TEXT("EQUIPPED"):Available?TEXT("AVAILABLE"):P.Level<Need[I]?TEXT("LEVEL LOCK"):TEXT("NEEDS OPENING"),X+22,Y+44,14,Chosen?Gold:Grey);
   const FString Summary=I==0?PathDisplay::GoalText(D.Gates[C]):I==1?FString(Gift(D.Styles[C].Gift)):FString(Goal(D.Finals[C].Event));
   Text(Summary,X+22,Y+68,15,Available?White:Grey);
  }
 }
 Rect(776,183,460,384,Panel);Rect(776,183,460,3,Accent);
 Text(FString::Printf(TEXT("%s     /     %s"),PathDisplay::RowName(Row),Equipped?TEXT("EQUIPPED"):Unlocked?TEXT("PREVIEW"):TEXT("LOCKED")),800,205,16,Accent);
 Text(Label(H,Node),798,234,29,White);
 if(Row==0){
  Text(PathDisplay::GoalText(D.Gates[Side]),800,281,20,Gold);
  Text(PathDisplay::Tip(D.Gates[Side].Event),800,314,17,Grey);
  Text(FString(TEXT("Then use     /     "))+D.Action,800,362,19,White);
  Text(D.Detail,800,392,16,Grey);
 }else if(Row==1){
  Text(Gift(D.Styles[Side].Gift),800,281,20,Gold);
  Text(PathDisplay::GiftTip(D.Styles[Side].Gift),800,314,17,Grey);
  Text(FString(TEXT("Added to     /     "))+D.Action,800,362,19,White);
  Text(D.Detail,800,392,16,Grey);
 }else{
  Text(Goal(D.Finals[Side].Event),800,281,20,Gold);
  Text(TEXT("Within 5s of your second press"),800,314,17,Grey);
  Text(Gift(D.Finals[Side].Gift),800,362,19,White);
  Text(PathDisplay::Tip(D.Finals[Side].Event),800,392,16,Grey);
 }
 Rect(800,433,409,1,Line);
 Text(TEXT("CURRENT PATH"),800,450,14,Grey);
 for(int I=0;I<3;++I){
  Text(PathDisplay::RowName(I),800,475+I*25,15,Grey);
  Text(Choice(H,Code,I),923,472+I*25,18,Pick(Code,I)?White:Grey);
 }
 FString Hint;
 if(F.SaveFail&&!F.Practice)Hint=TEXT("Save failed. Check disk space and retry.");
 else if(Confirm)Hint=TEXT("Clearing the opening resets this operator's full path. Confirm?");
 else if(!Notice.IsEmpty())Hint=Notice;
 else if(F.Proof.Active)Hint=TEXT("Preview only. Test any path in the Gauntlet.");
 else if(P.Level<Need[Row])Hint=FString::Printf(TEXT("Unlocks at level %d. Current level %d."),Need[Row],P.Level);
 else if(!Unlocked)Hint=TEXT("Choose an opening in the first row to enable this branch.");
 else if(Window.Alive(H,F.Age))Hint=TEXT("This power keeps its original path. Changes apply next time.");
 else Hint=TEXT("Change your path freely. Only the first row is required.");
 Text(Hint,46,590,19,Confirm?Gold:White);
 Rect(44,630,1192,1,Line);
 Text(TEXT("D-PAD / ARROWS   Browse"),45,657,17,White);
 if(!F.Proof.Active){
  Text(Confirm?TEXT("A / ENTER   Reset path"):Equipped?TEXT("Selected"):Unlocked?TEXT("A / ENTER   Choose"):TEXT("Locked"),390,657,17,Accent);
  if(!Confirm)Text(Row==0?TEXT("X / R   Reset path"):TEXT("X / R   Clear row"),739,657,17,Gold);
 }
 Text(Confirm?TEXT("B / ESC   Cancel"):TEXT("B / ESC   Crew"),1055,657,17,White);
}

void FOperatorPaths::Status(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
 using namespace SlipPaths;
 if(!HUD||!Canvas||!F.P||F.Menu||F.Proof.Active||F.Wait>0||F.Dead||F.Clear||F.P->Hero!=Window.Hero||!ValidHero(Window.Hero))return;
 const bool Note=F.Age<ResultUntil&&!Result.IsEmpty();
 if(!Note&&!Window.Alive(F.P->Hero,F.Age))return;
 const auto& D=Deck[Window.Hero];
 const bool Armed=Window.Phase==EPhase::Armed;
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float Height=Canvas->SizeY/U;
 const float Y=Height-(F.PowerTime>0||F.Mobility.Launch||Window.Hero==Crew::Rill||Window.Hero==Crew::Orris||Window.Hero==Crew::Suri||Window.Hero==Crew::Kest?301:271);
 const FLinearColor Accent=Crew::Color(Window.Hero),Ink(.003f,.008f,.016f,.96f),White(.94f,.98f,1);
 HUD->DrawRect(Ink,30*U,Y*U,310*U,37*U);
 HUD->DrawRect(Accent,30*U,Y*U,4*U,37*U);
 FString Line;
 const bool Progress=Window.Phase==EPhase::Building;
 if(Note)Line=Result;
 else if(Armed&&Window.Hero==Crew::Rill&&F.Firefly.Active())Line=TEXT("DOWN / Z    Recall fox");
 else if(Armed)Line=FString(TEXT("DOWN / Z    "))+D.Action;
 else if(Progress&&NeedCount(Window.Hero,Window.Code)>1)
  Line=FString::Printf(TEXT("%s   %d/%d"),Goal(Window.GoalNow()),Window.Count,NeedCount(Window.Hero,Window.Code));
 else Line=FString(Progress?TEXT(""):TEXT("Finish   /   "))+Goal(Window.GoalNow());
 FluxText(Canvas,Line,44*U,(Y+7)*U,16*U,Armed?Accent:White);
 if(!Note){
  const float Left=FMath::Max(0.f,Window.Until-F.Age);
  FluxText(Canvas,FString::Printf(TEXT("%.1fs"),Left),291*U,(Y+7)*U,15*U,White);
  HUD->DrawRect(Accent,34*U,(Y+34)*U,306*U*FMath::Clamp(Left/(Armed?4.f:Progress?8.f:5.f),0.f,1.f),3*U);
 }
}
