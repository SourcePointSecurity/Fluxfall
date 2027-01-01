#include "Lighthouse.h"
#include "Field.h"
#include "FieldSpecies.h"
#include "BreakshoreCrestRules.h"
#include "VocationArts.h"
#include "VocationPages.h"
#include "VocationTalents.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

namespace ContactBook
{
 // Both range recordings and live rehearsals are read-only. The guide
 // owns its inspector, so browsing never spends points or edits a draft.
 struct FEntry { const TCHAR *Style,*Anticipate,*Response; };
 static constexpr FEntry Creatures[]={
  {TEXT("Aerial skirmisher"),TEXT("Dips a wing before firing a stinger or a three-shot fan."),
   TEXT("Strafe across the aim line. Shoot its eyes during the dive to break the attack.")},
  {TEXT("Ground ambusher"),TEXT("Folds its legs before leaping along a fixed lane."),
   TEXT("Dodge across the arrow. Leave the hot patch after its second bite.")},
  {TEXT("Aerial artillery"),TEXT("Banks overhead and drops a string of lightning marks."),
   TEXT("Move sideways across the row. Watch for two outer strikes and a center bolt on the next pass.")},
  {TEXT("Transforming artillery"),TEXT("Raises its armored hull on two legs and unfolds rocket pods."),
   TEXT("Shoot the exposed body as it unfolds. Two lens hits during the warning cancel the salvo.")},
  {TEXT("Transforming duelist"),TEXT("Rolls into range, opens its wheel and extends twin scythes."),
   TEXT("Step out of the charge lane or hit the lens as it winds up. Wait out the return sweep.")},
  {TEXT("Aerial interceptor"),TEXT("Two needles converge at different speeds. The next pass splits around a storm mark."),
   TEXT("Keep strafing after the first needle. Shoot the glowing eye before it fires to stop both bolts.")},
  {TEXT("Flying bombardier"),TEXT("Three fire rings bloom in a line. Its next attack forks around a gap."),
   TEXT("Step sideways out of the trail. On the fork, hold the center and avoid the late third ring.")},
  {TEXT("Ground charger"),TEXT("Lowers its horns for a straight rush. A three-ring stomp follows."),
   TEXT("Cross the arrows sideways or jump over the horns. Fire into the eye as the head dips.")},
  {TEXT("Armored gunner"),TEXT("Covers both exits with arcs and fires down the middle. Then the two prongs split."),
   TEXT("Shoot the eye during the warning or wait for the plates to open after its volley.")},
  {TEXT("Melee striker"),TEXT("The twin ram horns pitch forward just before a close punch."),
   TEXT("Backstep as the horns dip. Aim between them while the striking arm swings past.")},
  {TEXT("Precision gunner"),TEXT("Two violet rails rise upright as the rifle settles on a line."),
   TEXT("Strafe across the line as the rails lift. The gun fires one fast bolt at the marked spot.")},
  {TEXT("Armored bruiser"),TEXT("The cheek pistons lift high and drop as a shock ring appears."),
   TEXT("Move beyond the ring. It stays centered where the Bulwark struck, even if it follows you.")},
  {TEXT("Hover gunner"),TEXT("Blue rudders swing out to brake before a single shot."),
   TEXT("Keep moving sideways past the bolt. Aim between the rudders while the Wisp steadies itself.")},
  {TEXT("Flying bombardier"),TEXT("An ivory cam turns on each side as a blast locks to your position."),
   TEXT("Leave the painted circle. Turn and hit the center eye while the blast counts down.")},
  {TEXT("Aerial pursuit"),TEXT("The two hooked prongs close to aim a volley of three bolts."),
   TEXT("Change direction as the prongs line up. The faster bolts lead your last movement.")}
 };
 constexpr int Rows=UE_ARRAY_COUNT(Creatures);
 constexpr int Classics=FluxLife::Number(FluxLife::EKind::Roller);
 constexpr FluxLife::EKind Species(int Row){
  return static_cast<FluxLife::EKind>(Row<Classics?Row+1:BreakshoreFauna::Slipfin+Row-Classics);
 }
 constexpr int Window=8;
 constexpr const TCHAR* Regulars[]={TEXT("VANGUARD"),TEXT("LANCER"),TEXT("BULWARK"),TEXT("WISP"),TEXT("HORNET"),TEXT("WASP")};
 static_assert(Species(BreakshoreCrest::FirstFilm-1)==FluxLife::EKind::Forkfin);
 static_assert(UE_ARRAY_COUNT(Regulars)==BreakshoreCrest::Kinds&&Rows==BreakshoreCrest::FirstFilm+BreakshoreCrest::Kinds);
 static const TCHAR* TitleAt(int Row){
  return Row<BreakshoreCrest::FirstFilm?FluxLife::Name(Species(Row)):Regulars[Row-BreakshoreCrest::FirstFilm];
 }
 static int TopRow(int Pick){return FMath::Clamp(Pick-Window/2,0,Rows-Window);}
 static const TCHAR* Pad(int I){
  return I==0?TEXT("Watch     /     3"):I==1?TEXT("Y + LB     /     4"):I==2?TEXT("Y + X       /     5"):TEXT("Y + RB     /     6");
 }
 static FName Film(const FLighthouse& G){
  if(G.Book.Page==BeaconGuide::EnemyPage)return FReel::Foe(G.Foe);
  return G.Ability==0?FReel::Signature(G.Browse):FReel::Path(G.Browse,G.Ability-1);
 }
 static FString Caption(const FLighthouse& G){
  if(G.Book.Page==BeaconGuide::EnemyPage)return TitleAt(G.Foe);
  const auto& Role=FluxClasses::Roster[G.Browse];
  return FString(ANSI_TO_TCHAR(G.Ability==0?Role.Power:FluxArts::Art(G.Browse,G.Ability-1).Name));
 }
 static FString Help(const FLighthouse& G){
  if(G.Book.Page==BeaconGuide::EnemyPage)return Creatures[G.Foe].Response;
  if(G.Ability==0)return FString(ANSI_TO_TCHAR(FluxClasses::Roster[G.Browse].Summary));
  return FString(ANSI_TO_TCHAR(FluxArts::Art(G.Browse,G.Ability-1).Guide));
 }
}
void FLighthouse::OpenAction(AField& F,int Row,bool Skill)
{
 if(Book.Page!=BeaconGuide::ArtsPage||!FluxClasses::Valid(Browse)||Row<0||Row>3||F.Reel.Active||F.Classes.Active)return;
 Sheets={};Inspector.Id=Browse;Inspector.Index=FMath::Max(0,Row-1);Inspector.FormPick=-1;
 Inspector.Compare=false;Inspector.ClearWatch();Inspector.LoadEffects();
 Inspector.Active=Inspector.Editing=true;
 if(Row==0)Inspector.ShowSignature(F);
 else if(Skill)Inspector.ShowSkill(F,Row-1);
 else Inspector.Show(F,Row-1,0);
 if(!F.Reel.Active)Inspector.Active=Inspector.Editing=false;
}

void FLighthouse::BrowseInput(AField& F,APlayerController& PC)
{
 using namespace ContactBook;
 const bool Enemies=Book.Page==BeaconGuide::EnemyPage;
 auto Tap=[&](FKey K){return PC.WasInputKeyJustPressed(K)&&(!K.IsGamepadKey()||!F.Rejoin.BlockPad);};
 const int Total=Enemies?Rows:4;
 const int Top=Enemies?128:203,Size=Enemies?43:79;
 int& Pick=Enemies?Foe:Ability;
 if(!Enemies){
  const bool Skill=Tap(EKeys::Gamepad_LeftThumbstick)||Tap(EKeys::J);
  if(Skill||Tap(EKeys::P)||Tap(EKeys::Gamepad_RightThumbstick)){OpenAction(F,Ability,Skill);return;}
  int Shortcut=INDEX_NONE;
  const FKey* Keys[]={&EKeys::Three,&EKeys::Four,&EKeys::Five,&EKeys::Six};
  for(int J=0;J<4;++J)if(Tap(*Keys[J])||F.Pointer.Hit(398,Top+J*Size,215,Size-5)){
   if(Shortcut!=INDEX_NONE)return;
   Shortcut=J;
  }
  if(Shortcut!=INDEX_NONE){OpenAction(F,Shortcut);return;}
  // Use the same neutral gate as the Skills desk. A held seek, lost focus
  // or gamepad reconnect must pass through center before another page turn.
  const int Page=Sheets.Flick(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX),
    PC.GetInputAnalogKeyState(EKeys::Gamepad_RightY),F.Rejoin.BlockPad||F.PadLink.PreviewGuard||!F.Rejoin.Foreground);
  const bool PreviousPage=Page==-1||Tap(EKeys::PageUp)||F.Pointer.Hit(164,126,45,62);
  const bool NextPage=Page==1||Tap(EKeys::PageDown)||F.Pointer.Hit(454,126,45,62);
  if(PreviousPage||NextPage){
   if(PreviousPage!=NextPage)Browse=CallingPages::Turn(Browse,NextPage?1:-1);
   return;
  }
  const bool Prev=Tap(EKeys::Gamepad_LeftTrigger)||Tap(EKeys::Q)||F.Pointer.Hit(50,126,108,62);
  const bool Next=Tap(EKeys::Gamepad_RightTrigger)||Tap(EKeys::E)||F.Pointer.Hit(505,126,108,62);
  if(Prev||Next){Browse=(Browse+FluxClasses::Count+int(Next)-int(Prev))%FluxClasses::Count;return;}
 }
 if(Enemies){
  const bool Prev=Tap(EKeys::PageUp)||Tap(EKeys::Gamepad_LeftTrigger)||F.Pointer.Hit(50,472,158,38);
  const bool Next=Tap(EKeys::PageDown)||Tap(EKeys::Gamepad_RightTrigger)||F.Pointer.Hit(455,472,158,38);
  if(Prev||Next){
   if(Prev!=Next)Pick=Next?(Pick==Total-1?0:FMath::Min(Pick+Window,Total-1)):(Pick==0?Total-1:FMath::Max(Pick-Window,0));
   return;
  }
 }
 const bool Prior=Tap(EKeys::Up)||Tap(EKeys::Gamepad_DPad_Up)||(Enemies&&Tap(EKeys::MouseScrollUp));
 const bool NextRow=Tap(EKeys::Down)||Tap(EKeys::Gamepad_DPad_Down)||(Enemies&&Tap(EKeys::MouseScrollDown));
 if(Prior||NextRow){Pick=(Pick+Total+int(NextRow)-int(Prior))%Total;return;}
 const int Offset=Enemies?TopRow(Pick):0;
 for(int J=0;J<(Enemies?Window:Total);++J){
  if(F.Pointer.Hit(50,Top+J*Size,563,Size-5)){Pick=Offset+J;return;}
 }
 if(Tap(EKeys::Gamepad_FaceButton_Bottom)||Tap(EKeys::Enter)||Tap(EKeys::SpaceBar)||F.Pointer.Hit(632,126,597,394)||
    F.Pointer.Hit(948,547,282,58)){
  if(!Enemies){OpenAction(F,Ability);return;}
  F.Reel.Open(F,Film(*this),Caption(*this),FString(Creatures[Foe].Anticipate)+TEXT(" ")+Help(*this));
 }
}
void FLighthouse::Gallery(AFluxHUD& H,AField& F,UCanvas& Canvas)const
{
 using namespace ContactBook;
 const bool Enemies=Book.Page==BeaconGuide::EnemyPage;
 const int Total=Enemies?Rows:4;
 const int Top=Enemies?128:203,Size=Enemies?43:79;
 const int Pick=Enemies?Foe:Ability;
 const float Unit=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float L=(Canvas.SizeX-1280*Unit)*.5f,T=(Canvas.SizeY-720*Unit)*.5f;
 const FLinearColor Panel(.016f,.036f,.056f),Mid(.037f,.084f,.11f),Paper(.96f,.98f,1),
   Ink(.009f,.017f,.023f),Mint(.18f,.96f,.84f),Amber(1,.68f,.21f),Soft(.67f,.79f,.85f);
 auto Box=[&](float X,float Y,float W,float HT,FLinearColor C){H.DrawRect(C,L+X*Unit,T+Y*Unit,W*Unit,HT*Unit);};
 auto Text=[&](FString S,float X,float Y,float Height,FLinearColor C,bool Center=false){
  FluxText(&Canvas,S,L+X*Unit,T+Y*Unit,Height*Unit,C,Center);
 };
 if(!Enemies){
  for(int J=0;J<2;++J){
   const int X=J?505:50;
   Box(X,126,108,62,F.Pointer.Over(X,126,108,62)?Mid:Panel);
   Text(J?TEXT("RT / E   >"):TEXT("<   LT / Q"),X+54,146,18,Mint,true);
   const int Leaf=J?454:164;
   Box(Leaf,126,45,62,F.Pointer.Over(Leaf,126,45,62)?Mid:Panel);
   Text(J?TEXT("+24"):TEXT("-24"),Leaf+22,147,16,Amber,true);
  }
  Text(FString::Printf(TEXT("CLASS    %02d  /  %02d"),Browse+1,int(FluxClasses::Count)),331,129,14,Soft,true);
  const FString Title=ANSI_TO_TCHAR(FluxClasses::Roster[Browse].Name);
  const float SizeLabel=FMath::Min(27.f,27.f*231.f/FMath::Max(1.f,FluxTextWidth(Title,27.f)));
  Text(Title,331,149,SizeLabel,Paper,true);
 }
 const int Offset=Enemies?TopRow(Pick):0;
 for(int J=Offset;J<Offset+(Enemies?Window:Total);++J){
  const float Y=Top+(J-Offset)*Size;
  const bool Current=J==Pick;
  const bool Hover=F.Pointer.Over(50,Y,563,Size-5);
  const auto Accent=Enemies?Amber:Mint;
  Box(50,Y,563,Size-5,Current||Hover?Mid:Panel);
  if(Current)Box(50,Y,5,Size-5,Accent);
  const FString Name=Enemies?FString(TitleAt(J)):
       FString(ANSI_TO_TCHAR(J==0?FluxClasses::Roster[Browse].Power:FluxArts::Art(Browse,J-1).Name));
  Text(Name,70,Y+(Enemies?7:9),Enemies?19:22,Current?Accent:Paper);
  const FString Label=Enemies?FString(Creatures[J].Style):J==0?FString(TEXT("Class signature")):
   FString::Printf(TEXT("%s    /    11 skills"),ANSI_TO_TCHAR(FluxTalents::Branch(Browse,J-1)));
  if(Enemies)Text(Label,298,Y+9,16,Soft);
  else Text(Label,70,Y+39,16,Soft);
  if(!Enemies){
   const bool Over=F.Pointer.Over(398,Y,215,Size-5);
   const auto Color=Over?Ink:Current?Accent:Soft;
   Box(398,Y+12,201,49,Over?Mint:Ink);
   for(int I=0;I<6;++I)Box(415+2*I,Y+30+I,2,13-2*I,Color);
   Text(Pad(J),511,Y+25,17,Color,true);
  }
  else Text(FString::Printf(TEXT("%02d"),J+1),579,Y+7,19,Current?Accent:Soft,true);
 }
 if(Enemies){
  for(int Side=0;Side<2;++Side){
   const int X=Side?455:50;
   const bool Over=F.Pointer.Over(X,472,158,38);
   Box(X,472,158,38,Over?Mid:Panel);
   Text(Side?TEXT("Next   >"):TEXT("<   Previous"),X+79,480,17,Over?Paper:Amber,true);
  }
  Text(FString::Printf(TEXT("%02d  /  %02d"),Pick+1,Rows),331,478,20,Paper,true);
 }
 Box(632,126,598,390,Panel);
 if(!F.Reel.Draw(H,Canvas,F,Film(*this),L+636*Unit,T+130*Unit,590*Unit))
  Text(TEXT("Preview unavailable"),930,270,22,Soft,true);
 const auto Description=Enemies?FString(Creatures[Foe].Anticipate):
  Ability==0?TEXT("Watch with A, Enter or 3. In combat, use LT + Y or 3 to cast. Your operator keeps a separate power."):
  TEXT("Press the action shown to compare the cast, its forms and all 11 skills. You can watch locked skills too.");
 // The caption and tactical hint are both outside the frame for easy reading.
 auto Lines=[&](const FString& Value,int X,int Y,int Length,int Height,FLinearColor Color){
  TArray<FString> Words;Value.ParseIntoArrayWS(Words);
  FString Line;
  for(const auto& Word:Words){
   if(!Line.IsEmpty()&&Line.Len()+1+Word.Len()>Length){Text(Line,X,Y,Height,Color);Line.Reset();Y+=Height+3;}
   if(!Line.IsEmpty())Line+=TEXT(" ");
   Line+=Word;
  }
  if(!Line.IsEmpty())Text(Line,X,Y,Height,Color);
 };
 Lines(Description,648,468,63,16,Soft);
 Text(Enemies?TEXT("Up / down or wheel    Choose enemy"):TEXT("Up / down    Choose power"),52,520,16,Soft);
 if(Enemies)Text(TEXT("LT / RT or PgUp / PgDn    Turn page"),337,520,15,Amber);
 if(!Enemies)Text(TEXT("Right stick or PgUp / PgDn    Turn sheet"),269,520,15,Amber);
 Text(Enemies?TEXT("Watch the windup. RB / V jumps to the attack in the player."):
   TEXT("LT / RT or Q / E    Change class         3 / 4 / 5 / 6    Watch power"),636,520,16,Soft);
 Box(50,547,880,58,Panel);Box(50,547,5,58,Amber);
 const auto Hint=Help(*this);
 Lines(Hint,70,Hint.Len()>83?555:565,83,17,Paper);
 const bool Hover=F.Pointer.Over(948,547,282,58)||F.Pointer.Over(632,126,597,394);
 Box(948,547,282,58,Hover?Paper:Mint);
 Text(TEXT("A / Enter    Watch full size"),1089,565,18,Ink,true);
}
