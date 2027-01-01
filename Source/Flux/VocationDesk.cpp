#include "VocationDesk.h"
#include "VocationPages.h"
#include "VocationShapes.h"
#include "VocationTalents.h"
#include "VocationEchoes.h"
#include "VocationRoute.h"
#include "Field.h"
#include "Hero.h"
#include "AudioFX.h"
#include "AcousticBank.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

int32 FClassDesk::Move(int32 Current,int32 Wide,int32 Total,int32 X,int32 Y)
{
 // Wrap within the actual row or column. Vertical movement traverses pages.
 if(Wide<1||Total<1||Current<0||Current>=Total)return 0;
 const int Row=Current/Wide,Col=Current%Wide;
 if(Y){
  int Count=(Total-1-Col)/Wide+1;
  return ((Row+(Y>0?1:-1)+Count)%Count)*Wide+Col;
 }
 if(X){
  int Count=FMath::Min(Wide,Total-Row*Wide);
  return Row*Wide+(Col+(X>0?1:-1)+Count)%Count;
 }
 return Current;
}

void FClassDesk::Select(AField& F,int32 Class)
{
 Id=FluxClasses::Valid(Class)?Class:F.P->Calling();
 Draft=Original=F.P->Vocation.Code(Id);
 Pins=OriginalPins=F.P->Vocation.FocusOf(Id);
 Proposal=0;Index=0;FormPick=-1;Compare=false;ClearWatch();
 Prompt=EPrompt::None;Notice.Reset();
}
void FClassDesk::LoadEffects()
{
 if(!FApp::CanEverRender())return;
 if(!SeaGlyphs.IsValid()){
  const auto Atlas=FPaths::ProjectContentDir()/TEXT("Portraits/HighSeasGlyphs.png");
  if(FPaths::FileExists(Atlas))SeaGlyphs.Reset(FImageUtils::ImportFileAsTexture2D(Atlas));
 }
 if(!Glyphs.IsValid()){
  const auto Atlas=FPaths::ProjectContentDir()/TEXT("Portraits/CallingGlyphs.png");
  if(FPaths::FileExists(Atlas))Glyphs.Reset(FImageUtils::ImportFileAsTexture2D(Atlas));
 }
 if(!Actions.IsValid()){
  const auto Atlas=FPaths::ProjectContentDir()/TEXT("Portraits/CastActions.png");
  if(FPaths::FileExists(Atlas))Actions.Reset(FImageUtils::ImportFileAsTexture2D(Atlas));
 }
}
void FClassDesk::Open(AField& F)
{
 if(Active||!F.P||F.Dead||F.Clear)return;
 PriorMenu=F.Menu;F.Menu=Active=true;Editing=Armed=Equipment=false;
 Stick=0;NextStep=0;
 F.GetCharacterMovement()->StopMovementImmediately();
 F.FlashLight->SetIntensity(0);F.Firing=false;
 F.PadFeel.TriggerHeld=false;
 Select(F,F.P->Calling());
 const auto File=FPaths::ProjectContentDir()/TEXT("Portraits/CallingMarks.png");
 if(FPaths::FileExists(File))Marks.Reset(FImageUtils::ImportFileAsTexture2D(File));
 const auto Extra=FPaths::ProjectContentDir()/TEXT("Portraits/HighSeasMarks.png");
 if(FPaths::FileExists(Extra))SeaMarks.Reset(FImageUtils::ImportFileAsTexture2D(Extra));
 LoadEffects();
 FluxSoundAtGain(F.GetWorld(),959,.5f);
}
void FClassDesk::Close(AField& F,APlayerController& PC)
{
 Active=Editing=Compare=false;ClearWatch();FormPick=-1;F.Menu=PriorMenu;Prompt=EPrompt::None;Marks.Reset();SeaMarks.Reset();
 F.PadFeel.Exit(F,PC);F.Quick.Fence(F,PC);F.PadFeel.TriggerHeld=false;
 F.BlockTrigger=true;F.Firing=false;
 F.Deck.BrowseArmed=false;F.Deck.BrowseDirection=0;
 FluxSoundAtGain(F.GetWorld(),959,.38f);
}
void FClassDesk::Apply(AField& F,APlayerController& PC)
{
 auto& P=*F.P;
 if(P.ReadOnly()&&!F.Practice){Notice=TEXT("This save is read only.");return;}
 if(P.Calling()!=Id||P.CallingBuild()!=Draft||P.CallingFocus()!=Pins){
  const float Health=FMath::Clamp(F.HP/FMath::Max(1.f,float(P.MaxHP())),0.f,1.f);
  const float HealScale=P.Cooldown(),HeroScale=Crew::Cooldown(&P);
  const float OldReload=P.ReloadTime(),OldRate=P.IntervalFor(P.Equipped);
  if(!P.ChooseCalling(Id,Draft,Pins)){Notice=TEXT("Check your available training points.");return;}
  F.Calling.Bind(F);F.Arts.Bind(F);
  F.Technique.Change(F);
  const float Ratio=P.Cooldown()/FMath::Max(.01f,HealScale);
  if(F.Heal>0)F.Heal*=Ratio;
  if(F.Pulse>0)F.Pulse*=Ratio;
  if(F.HeroCD>0)F.HeroCD=Crew::Retimed(F.HeroCD,HeroScale,Crew::Cooldown(&P));
  if(F.Reload>0&&OldReload>0)F.Reload*=P.ReloadTime()/OldReload;
  if(F.Fire>0&&OldRate>0)F.Fire*=P.IntervalFor(P.Equipped)/OldRate;
  F.HP=Health*P.MaxHP();
  F.Ammo=FMath::Min(F.Ammo,P.Magazine());F.Mags.Add(P.Equipped,F.Ammo);
  Original=Draft;OriginalPins=Pins;
  F.Store();
 }else if(F.SaveFail&&!F.Practice)F.Store();
 if(F.SaveFail&&!F.Practice){Notice=TEXT("Save failed. Press Apply to retry.");return;}
 FluxSoundAtGain(F.GetWorld(),FluxAcoustic::PathApply,.43f);
 Close(F,PC);
}
FString FClassDesk::Milestone(const AField& F)const
{
 namespace C=FluxClasses;
 const auto& P=*F.P;
 if(P.ClassPoints(Id)>=C::Budget)return TEXT("All 20 points unlocked");
 const int Next=FluxMastery::Next(P.ClassRank(Id)),I=C::Points(P.ClassLevel());
 if(I>=C::Budget)return TEXT("All 20 points unlocked");
 if(Next)return FString::Printf(TEXT("Next point   /   Level %d or class rank %d"),C::Levels[I],Next);
 return FString::Printf(TEXT("Next point   /   Level %d"),C::Levels[I]);
}
void FClassDesk::ShowSignature(AField& F)
{
 if(!Active||!FluxClasses::Valid(Id))return;
 const auto& Class=FluxClasses::Roster[Id];
 if(FluxClasses::Extended(Id)){
  const auto& Chain=FluxAspects::Rule(Id);
  const auto Benefit=FluxTalents::GiftText({Chain.Gift,Chain.Amount});
  F.Reel.Open(F,FReel::Signature(Id),
   FString::Printf(TEXT("%s    /    %s"),ANSI_TO_TCHAR(Class.Name),ANSI_TO_TCHAR(Class.Power)),
   FString::Printf(TEXT("LT + Y or 3. %s %s   /   %s.%s"),ANSI_TO_TCHAR(Class.Summary),
                   ANSI_TO_TCHAR(Chain.Prompt),ANSI_TO_TCHAR(Benefit.c_str()),
                   FluxAspects::NeedsPet(Id)?TEXT(" Equip a pet for assists."):TEXT("")));
  return;
 }
 F.Reel.Open(F,FReel::Signature(Id),
  FString::Printf(TEXT("%s    /    %s"),ANSI_TO_TCHAR(Class.Name),ANSI_TO_TCHAR(Class.Power)),
  FString::Printf(TEXT("%s  Cast with LT + Y or 3. Your operator keeps a separate power."),ANSI_TO_TCHAR(Class.Summary)));
}
void FClassDesk::Show(AField& F,int Col,int Mode)
{
 const auto& Art=FluxEvolution::Read(Id,Col,Mode);
 const auto& Class=FluxClasses::Roster[Id];
 const auto KeyName=Col==0?TEXT("LB"):Col==1?TEXT("X"):TEXT("RB");
 const int Anchor=FluxClasses::Root(Col,Mode);
 F.Reel.Open(F,Mode?FReel::Form(Id,Col,Mode):FReel::Path(Id,Col),
  FString::Printf(TEXT("%s  /  %s  /  %s"),ANSI_TO_TCHAR(Class.Name),ANSI_TO_TCHAR(FluxTalents::Branch(Id,Col)),ANSI_TO_TCHAR(Art.Name)),
  FString::Printf(TEXT("Hold Y + %s or press %d. %s Shown with %s."),KeyName,4+Col,
     ANSI_TO_TCHAR(Art.Guide),ANSI_TO_TCHAR(FluxArts::FocusName(Id,Anchor))),Anchor);
}
void FClassDesk::ShowSkill(AField& F,int N)
{
 namespace C=FluxClasses;
 if(!Active||N<0||N>=C::AllNodes||!C::Valid(Id))return;
 const int Col=N%3;
 const auto& Class=FluxClasses::Roster[Id];
 const auto* PathName=FluxTalents::Branch(Id,Col);
 auto HeadingFor=[&](const char* Label){
  return FString::Printf(TEXT("%s  /  %s  /  %s"),ANSI_TO_TCHAR(Class.Name),ANSI_TO_TCHAR(PathName),ANSI_TO_TCHAR(Label));
 };
 if(N>=C::Nodes){
  const int Row=N/3-C::Rows;
  const auto& Encore=FluxEncore::Skill(Id,Col,Row);
  F.Reel.Open(F,FReel::Echo(Id,Col,Row),HeadingFor(Encore.Name),
    FString::Printf(TEXT("Cast with Y + %s or %d. Press again while active. %s"),Col==0?TEXT("LB"):Col==1?TEXT("X"):TEXT("RB"),
        Col+4,ANSI_TO_TCHAR(Encore.Guide)),N);
  return;
 }
 const auto& Action=FluxArts::Art(Id,Col);
 const auto Description=FluxArts::FocusText(Id,N,RecordedRank(N));
 F.Reel.Open(F,FReel::Skill(Id,N),HeadingFor(FluxArts::FocusName(Id,N)),
    FString::Printf(TEXT("%s  %s"),ANSI_TO_TCHAR(Action.Guide),ANSI_TO_TCHAR(Description.c_str())),N);
}
FString FClassDesk::Cost(const AField& F)const
{
 namespace C=FluxClasses;
 const int Limit=F.P->ClassPoints(Id),Row=Index/3;
 if(Index>=C::Nodes){
  const int Col=Index%3,Count=C::EchoPoints(F.P->ClassRank(Id));
  if(C::Trained(Draft,Index))return C::Echo(Draft,Col)==Row-C::Rows?TEXT("Active on your second press"):TEXT("Learned. Pin to activate.");
  if(C::Apex(Draft)<0)return TEXT("Learn one apex in any path first");
  if(!C::Gate(Draft,Col))return TEXT("Train row 5 of this path first");
  const int Need=Row-C::Rows+1-C::Depth(Draft,Col);
  if(Need+C::Used(Draft)>Count){
   if(Count>=C::MaxEcho)return TEXT("Refund mastery to make room");
   return FString::Printf(TEXT("More mastery at class rank %d"),3*(Count+1));
  }
  return FString::Printf(TEXT("Train %d for %d mastery"),Need,Need);
 }
 switch(C::Check(Draft,Index,Limit)){
 case C::EBlock::Full:return TEXT("Fully trained");
 case C::EBlock::Points:return Limit<C::Budget?Milestone(F):FString(TEXT("Refund a rank to make room"));
 case C::EBlock::Earlier:return C::Threshold[Row]==1?FString(TEXT("Spend 1 point in an earlier row")):FString::Printf(TEXT("Spend %d points in earlier rows"),C::Threshold[Row]);
 case C::EBlock::Link:return FString::Printf(TEXT("Needs %s"),ANSI_TO_TCHAR(FluxTalents::Node(Id,Index-3).Name));
 case C::EBlock::Bridge:return TEXT("Train row 2 in another branch");
 case C::EBlock::Apex:return TEXT("Only one apex can be equipped");
 case C::EBlock::None:return TEXT("Ready to learn for 1 point");
 default:return TEXT("Unavailable");
 }
}
FClassDesk::FWatch FClassDesk::ReadWatch(APlayerController& PC,bool Available,int32 Context,float Now)
{
 FWatch Result;
 if(!Available){ClearWatch();return Result;}
 if(WatchContext!=Context){ClearWatch();WatchContext=Context;}
 const auto& Top=EKeys::Gamepad_FaceButton_Top;
 const bool Down=PC.IsInputKeyDown(Top);
 if(PC.WasInputKeyJustPressed(Top)){WatchHeld=true;WatchSince=Now;}
 const bool Released=WatchHeld&&PC.WasInputKeyJustReleased(Top);
 // Holding Y to read the branch prompts is not a request to suggest a
 // build or change autoplay. Only the solo tap expires, never the chord.
 const bool Tap=Released&&Now>=WatchSince&&Now-WatchSince<.32f;
 if(!Down)WatchHeld=false;
 Result.Held=Down;
 const FKey* Options[]={&EKeys::Gamepad_LeftShoulder,&EKeys::Gamepad_FaceButton_Left,&EKeys::Gamepad_RightShoulder};
 int Pressed=WatchButton;
 for(int J=0;J<3;++J){
  if(!PC.WasInputKeyJustPressed(*Options[J]))continue;
  if(Pressed!=INDEX_NONE&&Pressed!=J){
   ClearWatch();Result.Blocked=true;return Result;
  }
  Pressed=J;
 }
 if(Pressed!=INDEX_NONE){
  if(Down||Released){
   Result.Path=Pressed;ClearWatch();return Result;
  }
  const FKey& Button=*Options[Pressed];
  if(PC.WasInputKeyJustReleased(Button))Result.Single=Pressed;
  WatchButton=PC.IsInputKeyDown(Button)&&Result.Single==INDEX_NONE?Pressed:INDEX_NONE;
 }
 Result.Tap=Tap;
 return Result;
}

void FClassDesk::Input(AField& F,APlayerController& PC,bool Accept)
{
 namespace C=FluxClasses;
 // BlockPad follows RT until release. It must not trap a player in a
 // confirmation dialog or suppress a fresh Back press after refocusing.
 if(!F.Rejoin.Foreground){Compare=false;ClearWatch();Armed=false;Stick=0;return;}
 const bool PadReady=!F.PadLink.PreviewGuard;
 const bool LeftReady=PadReady&&!F.Rejoin.LensBlocked&&!F.PadFeel.BlockLeft;
 const bool RightReady=PadReady&&!F.Rejoin.BlockPad&&!F.PadFeel.BlockRight;
 auto Key=[&](FKey K){return PC.WasInputKeyJustPressed(K)&&(!K.IsGamepadKey()||PadReady);};
 // Accept arrives precombined from keyboard and pad in AField.
 if(!PadReady)Accept=Accept&&(Key(EKeys::SpaceBar)||Key(EKeys::Enter));
 auto Hit=[&](int X,int Y,int W,int H){return F.Pointer.Hit(X,Y,W,H);};
 auto Sound=[&](int Cue=FluxAcoustic::PathMove){FluxSoundAtGain(F.GetWorld(),Cue,Cue==FluxAcoustic::PathMove?.28f:.42f);};
 const int Limit=F.P->ClassPoints(Id);
 const bool Escape=Key(EKeys::Gamepad_FaceButton_Right)||Key(EKeys::Escape);
 const bool Browse=(RightReady&&Key(EKeys::Gamepad_RightTrigger))||Key(EKeys::C);
 const auto Preview=ReadWatch(PC,Editing&&FormPick<0&&Prompt==EPrompt::None&&!Escape&&
      RightReady,Index,F.Clock);
 const bool Suggest=Preview.Tap;
 Compare=Editing&&FormPick<0&&Prompt==EPrompt::None&&
  (PC.IsInputKeyDown(EKeys::LeftShift)||PC.IsInputKeyDown(EKeys::RightShift)||(LeftReady&&(PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger)||
    PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.45f)));
 if(Prompt!=EPrompt::None){
  if(Escape||Hit(648,388,214,48)){Prompt=EPrompt::None;Notice.Reset();Sound();}
  else if(Accept||Hit(418,388,214,48)){
   if(Prompt==EPrompt::Discard){Draft=Original;Pins=OriginalPins;Editing=false;}
   else Revise(Proposal);
   Notice.Reset();Prompt=EPrompt::None;Sound(FluxAcoustic::UiRank);
  }
  return;
 }
 if(FormPick>=0&&(Escape||Hit(1087,30,144,43)||Hit(459,605,355,49))){
  FormPick=-1;Notice.Reset();Sound(FluxAcoustic::UiBack);return;
 }
 if(Escape||Hit(1087,30,144,43)){
  if(!Editing){Close(F,PC);return;}
  if(Dirty())Prompt=EPrompt::Discard;
  else Editing=false;
  Notice.Reset();Sound();return;
 }
 if(Key(EKeys::Three)){ShowSignature(F);return;}
 if(!Editing){
  const bool Left=Key(EKeys::Four),Center=Key(EKeys::Five),Right=Key(EKeys::Six);
  if(int(Left)+int(Center)+int(Right)==1){
   const int Col=Left?0:Center?1:2;
   Show(F,Col,PreviewForm(Col));return;
  }
 }
 if(Editing&&FormPick<0){
  if(Preview.Blocked)return;
  const bool WatchA=Key(EKeys::Four)||Preview.Path==0;
  const bool WatchB=Key(EKeys::Five)||Preview.Path==1;
  const bool WatchC=Key(EKeys::Six)||Preview.Path==2;
  if(WatchA||WatchB||WatchC){
   ClearWatch();
   if(int(WatchA)+int(WatchB)+int(WatchC)==1){
    const int Col=WatchA?0:WatchB?1:2;
    Show(F,Col,C::Shape(Pins,Col));
   }
   return;
  }
  if(Preview.Held)return;
  if(Key(EKeys::Gamepad_Special_Left)||Key(EKeys::H)||Hit(48,607,754,24)){
   Index=(Index<C::Nodes?C::Nodes:15)+Index%3;
   Notice.Reset();Sound();return;
  }
  if(Browse||Hit(850,536,360,37)){
   FormPick=C::Shape(Pins,Index%3);Compare=false;Notice.Reset();Sound();return;
  }
  // The cast name, binding and See path affordance sit beside the film.
  // Only the moving thumbnail itself expands the visible skill or comparison.
  int Chosen=(Key(EKeys::Gamepad_RightThumbstick)||Key(EKeys::P)||Hit(1060,122,161,140))?Index%3:-1;
  for(int Col=0;Col<3;++Col)if(Hit(48+Col*254,99,240,46))Chosen=Col;
  if(Chosen>=0){
   Show(F,Chosen,C::Shape(Pins,Chosen));
   return;
  }
 }
 if(FormPick<0&&(Key(EKeys::Gamepad_LeftThumbstick)||Key(EKeys::J)||
    (Editing?Hit(837,122,223,140):!Equipment&&Hit(844,129,370,208)))){
  if(Editing)ShowSkill(F,SeenNode());
  else ShowSignature(F);
  return;
 }
 const bool ApplyKey=Key(EKeys::Gamepad_Special_Right)||Key(EKeys::F);
 if(FormPick<0&&(ApplyKey||Hit(829,634,402,50))){Apply(F,PC);return;}
 int X=int(Key(EKeys::Gamepad_DPad_Right)||Key(EKeys::Right)||Key(EKeys::D))-
       int(Key(EKeys::Gamepad_DPad_Left)||Key(EKeys::Left)||Key(EKeys::A));
 int Y=int(Key(EKeys::Gamepad_DPad_Down)||Key(EKeys::Down)||Key(EKeys::S)||Key(EKeys::MouseScrollDown))-
       int(Key(EKeys::Gamepad_DPad_Up)||Key(EKeys::Up)||Key(EKeys::W)||Key(EKeys::MouseScrollUp));
 const auto Axis=F.PadFeel.MoveRaw;
 if(!PadReady||F.PadFeel.BlockMove){Stick=0;Armed=false;}
 else if((Axis.X*Axis.X+Axis.Y*Axis.Y)<.36f*.36f){Stick=0;Armed=true;}
 else if(!X&&!Y&&Armed&&(Axis.X*Axis.X+Axis.Y*Axis.Y)>.64f*.64f){
  const int Dir=FMath::Abs(Axis.Y)>=FMath::Abs(Axis.X)?(Axis.Y>0?-2:2):(Axis.X>0?1:-1);
  if(Stick!=Dir||F.Clock>=NextStep){
   X=FMath::Abs(Dir)==1?Dir:0;Y=Dir/2;
   NextStep=F.Clock+(Stick==Dir?.165f:.38f);Stick=Dir;
  }
 }
 if(!Editing){
  if(Key(EKeys::Gamepad_FaceButton_Top)||Key(EKeys::G)||Hit(444,634,358,50)){Equipment=!Equipment;Notice.Reset();Sound();return;}
  // Triggers turn one sheet without moving the focused card. In the tree,
  // LT remains compare and RT remains the alternate form selector.
  const bool Earlier=(LeftReady&&Key(EKeys::Gamepad_LeftTrigger))||Key(EKeys::PageUp);
  const bool Later=(RightReady&&Key(EKeys::Gamepad_RightTrigger))||Key(EKeys::PageDown);
  if(Earlier||Later){
   if(Earlier!=Later){Select(F,CallingPages::Turn(Id,Later?1:-1));Sound();}
   return;
  }
  for(int Page=0;Page<C::Pages;++Page)if(Hit(CallingPages::TabLeft(Page),CallingPages::TabY,CallingPages::TabWidth,CallingPages::TabH)){
   if(Page!=CallingPages::Page(Id)){Select(F,CallingPages::On(Id,Page));Sound();}
   return;
  }
  const int Skip=int(Key(EKeys::Gamepad_RightShoulder)||Key(EKeys::E))-int(Key(EKeys::Gamepad_LeftShoulder)||Key(EKeys::Q));
  if(X||Y||Skip){
   Select(F,Skip?(Id+Skip+C::Count)%C::Count:Move(Id,4,C::Count,X,Y));Sound();return;
  }
  const int First=CallingPages::Start(Id);
  for(int I=First;I<First+C::PageSize;++I)if(Hit(CallingPages::Left(I),CallingPages::Top(I),181,74)){
   if(I!=Id)Select(F,I);else Editing=true;
   Sound();return;
  }
  if(Accept||Hit(48,634,388,50)){Editing=true;Sound();}
  return;
 }
 const int Branch=Index%3;
 if(FormPick>=0){
  const int Dir=X?X:Y;
  if(Dir){FormPick=(FormPick+3+(Dir<0?-1:1))%3;Notice.Reset();Sound();return;}
  if(Key(EKeys::Gamepad_LeftThumbstick)||Key(EKeys::J)||Hit(478,144,635,357)){
   Show(F,Branch,FormPick);return;
  }
  for(int I=0;I<3;++I)if(Hit(164,156+117*I,290,105)){
   if(FormPick!=I){FormPick=I;Notice.Reset();Sound();return;}
   Accept=true;
  }
  if(Accept||Hit(829,605,284,49)){
   if(!C::CanShape(Draft,Branch,FormPick)){
    const int N=C::Root(Branch,FormPick);
    Index=N;FormPick=-1;
    Notice=TEXT("Learn the marked skill for this form.");
   }else{
    Pins=C::PutShape(Pins,Branch,FormPick);FormPick=-1;
    Notice=TEXT("Cast form selected. Apply to keep.");
   }
   Sound();
  }
  return;
 }
 if(X||Y){Index=Move(Index,3,C::AllNodes,X,Y);Notice.Reset();Sound();return;}
 const int Offset=Index>=C::Nodes?15:0;
 const int Mastery=C::EchoPoints(F.P->ClassRank(Id));
 for(int I=Offset;I<Offset+C::Nodes;++I)if(Hit(48+254*(I%3),150+79*((I-Offset)/3),240,60)){
  if(Index!=I){Index=I;Notice.Reset();Sound();return;}
  Accept=true;break;
 }
 if(Preview.Single==2||Key(EKeys::V)||Hit(850,492,360,43)){
  const int Col=Index%3;
  if(Index>=C::Nodes){
   const int Step=Index/3-C::Rows;
   if(!C::Trained(Draft,Index))Notice=TEXT("Train this skill before pinning.");
   else{
    const bool Auto=C::Chosen(Draft,Col)==Step+1;
    Revise(C::SelectEcho(Draft,Col,Auto?-1:Step));
    Notice=Auto?TEXT("Auto uses your deepest skill."):TEXT("Second press pinned. Apply to keep.");
   }
  }else if(!C::Rank(Draft,Index))Notice=TEXT("Learn this skill to set its cast effect.");
  else if(C::Pin(Pins,Col)==Index/3+1){
   Pins=C::PutPin(Pins,Col,-1);Notice=TEXT("Auto follows the deepest learned skill.");
  }else{
   Pins=C::PutPin(Pins,Col,Index/3);Notice=TEXT("Effect pinned. Apply to keep.");
  }
  Sound(FluxAcoustic::UiPin);return;
 }
 if(Suggest||Key(EKeys::T)||Hit(429,634,209,50)){
  Proposal=Index>=C::Nodes?C::CompletePath(Index%3,Limit,Mastery):
   C::Trim(C::Plan(Index%3,Limit)|(Draft&~C::BaseMask),Limit,Mastery);
  if(Proposal==Draft)Notice=TEXT("This route is already in the draft.");
  else if(Draft)Prompt=EPrompt::Path;
  else{Revise(Proposal);Notice=TEXT("Suggested route ready. Apply to keep.");}
  Sound(FluxAcoustic::UiSuggest);return;
 }
 if(Preview.Single==0||Key(EKeys::Z)||Hit(646,634,156,50)){
  if(Draft){Proposal=0;Prompt=EPrompt::Clear;}else Notice=TEXT("The draft is empty.");
  Sound();return;
 }
 if(Preview.Single==1||Key(EKeys::R)||Hit(241,634,180,50)){
  Proposal=Index>=C::Nodes?C::Prune(Draft,Index):C::Refund(Draft,Index,Limit);
  if(Proposal==Draft)Notice=TEXT("No ranks to refund here.");
  else if(FluxRoutes::Diff(Draft,Pins,Proposal).Lost>1)Prompt=EPrompt::Refund;
  else{Revise(Proposal);Notice.Reset();}
  Sound();return;
 }
 if(Accept||Hit(48,634,185,50)){
  if(Index>=C::Nodes){
   const auto V=C::Grow(Draft,Index,Mastery);
   if(V!=Draft){Revise(V);Notice.Reset();}
   else{
    Proposal=C::Grow(Draft,Index,Mastery,true);
    if(Proposal!=Draft)Prompt=EPrompt::Extend;
    else Notice=Cost(F);
   }
   Sound(Notice.IsEmpty()?FluxAcoustic::UiRank:FluxAcoustic::PathBlocked);return;
  }
  auto After=C::Learn(Draft,Index,Limit);
  if(After!=Draft){Revise(After);Notice.Reset();}
  else{
   Proposal=FluxRoutes::Extend(Draft,Index);
   if(Proposal==Draft)Notice=Cost(F);
   else if(C::Spent(Proposal)>Limit)Notice=C::Spent(Proposal)==Limit+1?FString(TEXT("Needs 1 more point for this route")):FString::Printf(TEXT("Needs %d more points for this route"),C::Spent(Proposal)-Limit);
   else Prompt=EPrompt::Extend;
  }
  Sound(Notice.IsEmpty()?FluxAcoustic::UiRank:FluxAcoustic::PathBlocked);
 }
}

void FClassDesk::Promotion(AField& F)
{
 EarnedId=F.P->Calling();
 EarnedUntil=F.Age+3.4f;
 FluxSoundAtGain(F.GetWorld(),1215,.45f);
}
