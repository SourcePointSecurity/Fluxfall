#include "EdgeFight.h"
#include "ControlHints.h"
#include "Field.h"
#include "EdgeTabs.h"
#include "AudioFX.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

void FFluxEdgeFight::Picture()
{
 if(Choice==PortraitId)return;
 const FString File=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("Tackle%02d.png"),Choice);
 Portrait.Reset(FPaths::FileExists(File)?FImageUtils::ImportFileAsTexture2D(File):nullptr);
 PortraitId=Choice;
}
void FFluxEdgeFight::Show(AField& F,APlayerController& PC,bool FromArmory)
{
 auto& B=F.P->Edges;
 B.Repair();
 Open=F.Menu=true;SkillPage=false;ReturnToArmory=FromArmory;
 Arts.Page=false;Arts.Flow.Cancel();Arts.Rune.Clear();Arts.Reply.Clear();Arts.EventTime=0.f;
 // Cancel unlanded swings on entering the locker. A different weapon cannot inherit them.
 Playback=1;Length=Buffered=DashTime=ChainTime=0;Repeating=false;F.Firing=false;
 Armed=false;Confirm=0;Notice.Reset();Node=0;
 Choice=B.Worn();Family=EdgeLaw::Family(Choice);Picture();
 F.GetCharacterMovement()->StopMovementImmediately();
 F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);F.FlashLight->SetIntensity(0);
 FluxSoundAtGain(F.GetWorld(),959,.38f);
}
void FFluxEdgeFight::End(AField& F,APlayerController& PC)
{
 F.Menu=ReturnToArmory;Open=SkillPage=Repeating=Armed=false;Confirm=0;
 Arts.Page=false;Arts.Badges.Reset();
 F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);F.PadFeel.TriggerHeld=false;
 Portrait.Reset();PortraitId=-1;
 FluxSoundAtGain(F.GetWorld(),959,.37f);
}
void FFluxEdgeFight::Input(AField& F,APlayerController& PC,bool Accept,bool ArtsKey)
{
 auto& B=F.P->Edges;
 auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 auto Hit=[&](float X,float Y,float W,float H){return F.Pointer.Hit(X,Y,W,H);};
 auto Clear=[&](){Confirm=0;Notice.Reset();FluxSoundAtGain(F.GetWorld(),959,.29f);};
 auto Save=[&](const FString& Message,int Snd){
  Confirm=0;Notice=Message;F.Store();if(F.SaveFail)Notice=TEXT("Could not save. Try again before leaving.");
  FluxSoundAtGain(F.GetWorld(),Snd,.53f);
 };
 const bool Exit=Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Press(EKeys::Gamepad_Special_Right,EKeys::B)||
  PC.WasInputKeyJustPressed(EKeys::Tab)||Hit(1070,30,161,42);
 const bool Toggle=ArtsKey||PC.WasInputKeyJustPressed(EKeys::F)||Hit(656,30,187,42);
 if(Arts.Page){Arts.Input(F,PC,*this,Accept,Exit||Toggle);return;}
 if(!Confirm&&!Exit&&Toggle){Arts.Open(F,*this);return;}
 if(Exit){
  if(Confirm)Clear();
  else if(SkillPage){SkillPage=false;Clear();}
  else End(F,PC);
  return;
 }
 const int DX=int(Press(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Press(EKeys::Gamepad_DPad_Left,EKeys::Left));
 const int DY=int(Press(EKeys::Gamepad_DPad_Down,EKeys::Down))-int(Press(EKeys::Gamepad_DPad_Up,EKeys::Up))+
  int(PC.WasInputKeyJustPressed(EKeys::MouseScrollDown))-int(PC.WasInputKeyJustPressed(EKeys::MouseScrollUp));
 const int Turn=int(Press(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Press(EKeys::Gamepad_LeftShoulder,EKeys::Q));
 const int Flip=int(PC.WasInputKeyJustPressed(EKeys::PageDown))-int(PC.WasInputKeyJustPressed(EKeys::PageUp));
 const int Pick=EdgeTabs::Pick(Family,Turn,Flip,Hit);
 if(Pick!=Family){
  Family=Pick;Node=0;Choice=B.Worn()/12==Family?B.Worn():Family*12;Clear();Picture();return;
 }
 if(Press(EKeys::Gamepad_FaceButton_Top,EKeys::Y)||Hit(48,633,224,48)){SkillPage=!SkillPage;Clear();return;}
 if(Press(EKeys::Gamepad_RightThumbstick,EKeys::L)||Hit(280,633,250,48)){
  B.Layout=(B.Layout+1)%3;
  const TCHAR* Stick=F.P->QuickEnabled&&!F.Proof.Active?TEXT("LT + R3"):TEXT("R3");
  Save(B.Layout==0?FString::Printf(TEXT("%s strikes. D-pad left opens Crew. RB casts Nova."),Stick):
   B.Layout==1?FString::Printf(TEXT("D-pad left strikes. %s opens Crew. RB casts Nova."),Stick):
   FString::Printf(TEXT("RB strikes. %s casts Nova. LT + RB casts the right spell."),Stick),1125);return;
 }
 if(Press(EKeys::Gamepad_LeftThumbstick,EKeys::T)||Hit(538,633,181,48)){
  B.Repeat=!B.Repeat;Save(B.Repeat?TEXT("Hold for a continuous combo."):TEXT("One attack per press."),1125);return;
 }
 if(DX||DY){
  Clear();
  if(SkillPage)Node=((Node/4+DX+3)%3)*4+((Node%4+DY+4)%4);
  else{Choice=Family*12+((Choice%12+DY+DX*6+12)%12);Picture();}
  return;
 }
 for(int I=0;I<12;I++){
  if(SkillPage?Hit(48+198*(I/4),212+80*(I%4),191,69):Hit(48,157+35*I,421,32)){
   if(SkillPage)Node=I;else{Choice=Family*12+I;Picture();}
   Clear();return;
  }
 }
 const bool Alt=Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)||Hit(727,633,245,48);
 const bool Act=Accept||Hit(980,633,251,48);
 if(!Act&&!Alt)return;
 if(Confirm&&!Act){Clear();return;}
 if(Alt){
  if(SkillPage){
   if(!B.Skill(Family)){Notice=TEXT("No points spent on this family.");return;}
   Confirm=2;Notice=TEXT("Return all points from this family for free?");
  }else{
   if(!B.Owned(Choice)){Notice=TEXT("Collect this weapon before tuning it.");return;}
   const int Cost=EdgeLaw::Cost(B.Temper(Choice));
   if(!Cost){Notice=TEXT("Already tuned to maximum.");return;}
   if(F.P->Alloy<Cost){Notice=FString::Printf(TEXT("Earn %d more Alloy."),Cost-F.P->Alloy);return;}
   Confirm=1;Notice=FString::Printf(TEXT("Spend %d Alloy on %s?  +3.6%% base damage."),Cost,EdgeText::Name(Choice));
  }
  return;
 }
 if(Confirm==2){B.Forms[Family]=0;Save(TEXT("All points returned."),1126);return;}
 if(Confirm==1){
  if(B.Adapt(Choice,F.P->Alloy))Save(TEXT("Tempered. Base power increased."),1127);else Clear();
  return;
 }
 if(SkillPage){
  if(B.Learn(Family,Node))Save(FString::Printf(TEXT("%s upgraded."),EdgeText::Skill(Node)),1126);
  else if(EdgeLaw::Rank(B.Skill(Family),Node)>=EdgeLaw::Cap(Node))Notice=TEXT("Skill at maximum rank.");
  else if(Node%4&&EdgeLaw::Rank(B.Skill(Family),Node-1)<2)Notice=FString::Printf(TEXT("First train %s to rank 2."),EdgeText::Skill(Node-1));
  else Notice=TEXT("Earn a point by landing more hits in this family.");
 }else if(B.Equip(Choice)){
  Boost=0;Save(FString::Printf(TEXT("%s equipped."),EdgeText::Name(Choice)),1125);
 }else Notice=FString::Printf(TEXT("Drops from level %d. Bosses favor new high-tier gear."),EdgeLaw::Lock(Choice));
}

void FFluxEdgeFight::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)
{
 if(Arts.Page){Arts.Draw(HUD,F,Canvas,*this);return;}
 const auto& B=F.P->Edges;
 const auto& Pointer=F.Pointer;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float X0=(Canvas.SizeX-1280*U)*.5f,Y0=(Canvas.SizeY-720*U)*.5f;
 const FLinearColor Ink(.004f,.009f,.016f),Deep(.009f,.019f,.032f),Sheet(.018f,.04f,.069f),
  Line(.045f,.093f,.133f),White(.94f,.97f,1),Faint(.52f,.69f,.78f),Dull(.27f,.38f,.46f),
  Gold(1,.64f,.24f),Mint(.22f,.93f,.78f),Pick(.03f,.14f,.173f);
 const auto Tint=EdgeText::Color(Choice);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor C){HUD.DrawRect(C,X0+X*U,Y0+Y*U,W*U,H*U);};
 auto Label=[&](const FString& S,float X,float Y,float Size,FLinearColor C,bool Center=false){
  FluxText(&Canvas,S,X0+X*U,Y0+Y*U,Size*U,C,Center);
 };
 auto Btn=[&](float X,float Y,float W,float H,const FString& S,FLinearColor C,bool Active=false){
  const bool Hot=Pointer.Over(X,Y,W,H);
  Box(X,Y,W,H,Active||Hot?Pick:Sheet);
  if(Active||Hot)Box(X,Y+H-3,W,3,C);
  const float Size=FMath::Min(16.f,16.f*(W-12.f)/FMath::Max(1.f,FluxTextWidth(S,16.f)));
  Label(S,X+W*.5f,Y+(H-Size)*.45f,Size,C,true);
 };
 HUD.DrawRect(Ink,0,0,Canvas.SizeX,Canvas.SizeY);
 Box(48,29,5,47,Mint);Label(SkillPage?TEXT("MELEE   /   SKILLS"):TEXT("MELEE   /   ARMORY"),68,31,32,White);
 Label(FString::Printf(TEXT("%d / %d   FOUND    %d ALLOY"),B.Total(),EdgeLaw::Count,F.P->Alloy),377,41,16,Gold);
 if(!Confirm)Btn(656,30,187,42,TEXT("RT / F   Techniques"),Mint);
 Btn(EdgeTabs::FlipX,EdgeTabs::FlipY,EdgeTabs::FlipW,EdgeTabs::FlipH,
  FString::Printf(TEXT("LB / RB    %d/%d    PgDn  >"),1+EdgeTabs::Page(Family),EdgeTabs::Pages),Faint);
 Btn(1070,30,161,42,Confirm?TEXT("B / Esc   Cancel"):TEXT("B / Esc   Back"),White);
 for(int J=0;J<EdgeTabs::Columns;++J){
  const int I=EdgeTabs::Slot(Family,J);
  if(!EdgeTabs::Valid(I))continue;
  Btn(EdgeTabs::X+EdgeTabs::Pitch*J,EdgeTabs::Top,EdgeTabs::Width,EdgeTabs::Height,
   EdgeText::Tab(I),Family==I?Mint:White,Family==I);
 }
 const int XP=B.Marks(Family),Bits=B.Skill(Family),Level=EdgeLaw::Points(XP);
 const int Points=Level-EdgeLaw::Spent(Bits);
 const FString Progress=Level>=EdgeLaw::LastRank?TEXT("  MAX"):FString::Printf(TEXT("  %d / %d XP"),XP,EdgeLaw::Ranks[Level]);
 if(!SkillPage){
  for(int I=0;I<12;I++){
   const int Item=Family*12+I;
   const float Y=157+35*I;
   const bool Hot=Pointer.Over(48,Y,421,32),Owned=B.Owned(Item);
   const auto C=EdgeText::Color(Item);
   Box(48,Y,421,32,Choice==Item?Pick:Hot?Line:Deep);Box(48,Y,Choice==Item?6:3,32,C);
   Label(FString::Printf(TEXT("%02d"),I+1),64,Y+6,15,C);
   Label(EdgeText::Name(Item),105,Y+6,16,Choice==Item?White:Owned?C:Dull);
   Label(B.Worn()==Item?TEXT("EQUIPPED"):Owned?FString::Printf(TEXT("+%d"),B.Temper(Item)):
    FString::Printf(TEXT("LV %d"),EdgeLaw::Lock(Item)),363,Y+7,14,B.Worn()==Item?Mint:Owned?Gold:Faint);
  }
  Box(487,157,744,416,Deep);Box(487,157,3,416,Tint);
  Label(EdgeText::Name(Choice),513,172,26,White);
  Label(FString::Printf(TEXT("%s     /     +%d     /     %d %s"),EdgeText::Grade(Choice),B.Temper(Choice),B.Copies(Choice),B.Copies(Choice)==1?TEXT("copy"):TEXT("copies")),940,181,16,Tint);
  for(int N=0;N<6;++N)Box(514,227+N*34,386,1,Sheet);
  if(Portrait.IsValid())HUD.DrawTexture(Portrait.Get(),501*U+X0,208*U+Y0,410*U,205*U,0,0,1,1);
  if(!Confirm){
   const bool Over=Pointer.Over(501,208,410,205);
   Box(509,380,158,31,Over?Pick:Sheet);
   Label(TEXT("LT / U    View 3D"),520,387,16,Over?White:Mint);
  }
  const auto S=B.Stats(Choice,F.P->Level);
  auto Stat=[&](int I,const TCHAR* K,FString V){Label(K,924,220+I*32,15,Faint);Label(V,1070,218+I*32,18,White);};
  Stat(0,TEXT("Power"),FString::Printf(TEXT("%.0f"),S.Power));
  Stat(1,TEXT("Recovery"),FString::Printf(TEXT("%.2f s"),S.Seconds));
  Stat(2,TEXT("Reach"),FString::Printf(TEXT("%.2f m"),S.Reach*.01f));
  Stat(3,TEXT("Arc / hits"),FString::Printf(TEXT("%.0f deg  /  %d"),S.Degrees*2,S.Targets));
  Stat(4,TEXT("Crit chance"),FString::Printf(TEXT("%d%%"),S.Crit));
  Stat(5,TEXT("Stagger"),FString::Printf(TEXT("%.2f s"),S.Stagger));
  Box(513,420,694,1,Line);
  Label(EdgeText::Trait(Family),514,434,17,Mint);
  Label(EdgeText::Perk(Choice),514,460,17,Tint);
  Label(FString::Printf(TEXT("MASTERY    %d   %s       /       %d unspent point%s"),Level,*Progress,Points,Points==1?TEXT(""):TEXT("s")),514,498,16,Faint);
  Label(TEXT("Finish with strike three or attack right after a dash for 1.7x power."),514,531,16,White);
 }else{
  static const TCHAR* Trees[]={TEXT("POWER"),TEXT("FORTITUDE"),TEXT("RESONANCE")};
  for(int T=0;T<3;T++){Label(Trees[T],143+T*198,172,18,Mint,true);}
  for(int N=0;N<12;N++){
   const int X=48+198*(N/4),Y=212+80*(N%4),Rank=EdgeLaw::Rank(Bits,N);
   const bool Sel=Node==N,Enabled=!bool(N%4)||EdgeLaw::Rank(Bits,N-1)>=2;
   if(N%4)Box(X+94,Y-11,3,11,Enabled?Mint:Line);
   Box(X,Y,191,69,Sel?Pick:Pointer.Over(X,Y,191,69)?Line:Sheet);
   if(Sel)Box(X,Y,4,69,Mint);
   Label(EdgeText::Skill(N),X+14,Y+10,17,Enabled?White:Dull);
   for(int J=0;J<EdgeLaw::Cap(N);J++)Box(X+15+J*53,Y+46,46,6,Rank>J?Gold:Line);
  }
  Box(664,157,567,375,Deep);Box(664,157,3,375,Gold);
  Label(FString::Printf(TEXT("%s    /    MK %d"),EdgeText::Family(Family),Level),692,177,23,White);
  Label(Progress,688,217,17,Faint);Label(FString::Printf(TEXT("%d POINT%s FREE"),Points,Points==1?TEXT(""):TEXT("S")),984,217,17,Gold);
  Label(EdgeText::Skill(Node),692,276,26,White);
  Label(FString::Printf(TEXT("Rank %d / %d"),EdgeLaw::Rank(Bits,Node),EdgeLaw::Cap(Node)),1053,284,16,Gold);
  Label(EdgeText::SkillInfo(Node),692,319,17,Mint);
  Label(!(Node%4)?TEXT("Base skill"):FString::Printf(TEXT("Requires %s at rank 2."),EdgeText::Skill(Node-1)),692,354,16,Faint);
  Label(TEXT("All weapons in this family share points."),692,427,17,White);
  Label(TEXT("Gain XP on hits, heavy attacks and takedowns."),692,456,16,Faint);
  Label(TEXT("Your preset saves your equipped skill choices."),692,484,16,Faint);
  Label(TEXT("Reach rank 2 to open the next row. Choose your routes or reset this family at any time."),48,552,17,Faint);
 }
 const FString Attack=B.Layout==0&&F.P->QuickEnabled&&!F.Proof.Active?TEXT("LT + R3"):EdgeText::Layout(B.Layout);
 const FString Hint=SkillPage?TEXT("D-pad / arrows   Select a skill"):TEXT("D-pad / arrows   Browse weapons");
 Label(Notice.IsEmpty()?Hint:Notice,51,594,17,Confirm?Gold:White);
 Label(FString::Printf(TEXT("Strike    %s  /  X      %s"),*Attack,B.Repeat?TEXT("Hold to repeat"):TEXT("Tap")),860,594,16,Mint);
 Btn(48,633,224,48,SkillPage?TEXT("Y   Weapons"):FString::Printf(TEXT("Y   Skills   +%d"),Points),Mint);
 Btn(280,633,250,48,FString::Printf(TEXT("R3 / L    Bind    %s"),*Attack),Faint);
 Btn(538,633,181,48,B.Repeat?TEXT("L3 / T   Repeat"):TEXT("L3 / T   Single"),Faint);
 Btn(727,633,245,48,SkillPage?TEXT("X / R   Reset"):EdgeLaw::Cost(B.Temper(Choice))?
   FString::Printf(TEXT("X / R   Tune   %d Alloy"),EdgeLaw::Cost(B.Temper(Choice))):FString(TEXT("Tuned to max")),Gold);
 Btn(980,633,251,48,Confirm?TEXT("A / Enter    Confirm"):SkillPage?TEXT("A / Enter    Train"):TEXT("A / Enter    Equip"),Confirm?Gold:Mint,true);
}
void FFluxEdgeFight::Status(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const
{
 if(F.Menu||F.Dead||F.Clear||F.Wait>0||!F.Ready||F.Proof.Console)return;
 Arts.Meter(HUD,F,Canvas,*this);
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f),CX=Canvas.SizeX*.5f,CY=Canvas.SizeY*.5f;
 const auto& B=F.P->Edges;
 auto Label=[&](const FString& S,float Y,FLinearColor C){
  FluxText(&Canvas,S,CX,CY+Y*U,16*U,C,true);
 };
 if(Active()){
  const float Width=89*U;
  HUD.DrawRect({.01f,.02f,.04f,.92f},CX-Width,CY+80*U,Width*2,3*U);
  HUD.DrawRect(EdgeText::Color(Id),CX-Width,CY+80*U,Width*2*Playback,3*U);
  if(Arts.Flow.Swing.Live()){
   const FString ArtName=ANSI_TO_TCHAR(Arts.Flow.Swing.Move().Name);
   Label(Arts.Flow.Swing.Counter()?FString(TEXT("COUNTER   /   "))+ArtName:ArtName,56,{.33f,1.f,.86f});
  }else Label(Heavy?TEXT("HEAVY"):FString::Printf(TEXT("%s    %d / 3"),EdgeText::Name(Id),Combo+1),56,EdgeText::Color(Id));
 }else if(Boost>0&&Source==B.Worn())
  Label(FString::Printf(TEXT("GUN  +%.0f%%     %.1f s"),BoostPower*100,Boost),64,{1,.72f,.29f});
 if(ActionTime>0)Label(FString::Printf(TEXT("MASTERY    /    %s   MK %d"),EdgeText::Family(EdgeLaw::Family(Id)),EdgeLaw::Points(B.Marks(EdgeLaw::Family(Id)))),101,{.23f,1,.84f});
 if(F.Proof.Active||F.SpellNoteTime>0||F.Insignia.Flash>0||F.Insignia.Prime.Live(F.Age)||
    F.OutputCab.Applied.Compact||F.Aim>.55f)return;
 FString NoticeText;
 auto C=FLinearColor(.65f,.88f,.96f);
 if(DropTime>0){
  NoticeText=FString::Printf(TEXT("%s    /    %s      +%d      LT + LEFT / B"),Found?TEXT("NEW MELEE"):TEXT("COPY"),EdgeText::Name(LastFind),B.Copies(LastFind)-1);
  C=EdgeText::Color(LastFind);
 }else if(F.BenchFX.Visible<=0&&!F.Arts.Grip.Open()&&!F.Arts.Active()&&F.Arts.Notice<=0&&F.Arts.EchoTime<=0&&
          !F.Magic.Canticle.Clock.Open()&&F.Magic.Canticle.Banner<=0&&
          ControlHints::For(F,F.Lighthouse.Book.Showing!=BeaconGuide::Tip::None).Melee){
  const FString Action=B.Layout==0&&F.P->QuickEnabled?TEXT("LT + R3"):EdgeText::Layout(B.Layout);
  NoticeText=FString::Printf(TEXT("%s / X    Strike      LT + LEFT / B    Melee"),*Action);
 }
 if(DropTime<=0&&F.BenchFX.Visible<=0&&!F.Arts.Grip.Open()&&!F.Arts.Active()&&F.Arts.Notice<=0&&F.Arts.EchoTime<=0&&
    !F.Magic.Canticle.Clock.Open()&&F.Magic.Canticle.Banner<=0){
  const FString ReadyLine=Arts.Cue(F);
  if(!ReadyLine.IsEmpty()){NoticeText=ReadyLine;C=FLinearColor(.29f,1.f,.82f);}
 }
 if(!NoticeText.IsEmpty()){
  HUD.DrawRect({.003f,.011f,.022f,.86f},CX-209*U,CY+156*U,418*U,30*U);
  Label(NoticeText,161,C);
 }
}
