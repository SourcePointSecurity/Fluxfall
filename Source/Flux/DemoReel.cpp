#include "DemoReel.h"
#include "VocationEchoes.h"
#include "VocationCinema.h"
#include "VocationSeas.h"
#include "VocationShapes.h"
#include "VocationTalents.h"
#include "SignatureMoments.h"
#include "Field.h"
#include "Type.h"
#include "AudioFX.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "HAL/FileManager.h"

namespace FluxReels
{
 static bool Still(const AField& F){return F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25;}
 template<class FieldType> static auto& Desk(FieldType& F){
  return F.Lighthouse.Book.Page==BeaconGuide::ArtsPage&&!F.Classes.Active?F.Lighthouse.Inspector:F.Classes;
 }
 static bool BrowseActions(const AField& F){
  const auto& D=Desk(F);
  return D.Active&&FluxClasses::Valid(D.Id)&&D.Prompt==FClassDesk::EPrompt::None;
 }
 static constexpr int FirstTab=782,Pitch=133,Size=127;
 static constexpr int SlotX(int Row){return 288+59*Row+(Row>=FluxClasses::Rows?23:0);}
 static bool Individual(FName Key,int Id,int N){
  if(N<0||N>=FluxClasses::AllNodes)return false;
  const int Col=N%3;
  return Key==(N<FluxClasses::Nodes?FReel::Skill(Id,N):FReel::Echo(Id,Col,N/3-FluxClasses::Rows));
 }
 // Individual effects were filmed with the base cast. Never imply that a
 // recording depicts a particular player's points or an unfilmed pairing.
 static int FormNumber(FName Key,int Id,int Col){
  if(Key==FReel::Form(Id,Col,2))return 2;
  return Key==FReel::Form(Id,Col,1)?1:0;
 }
 static bool Plausible(const FString& Name){
  if(Name.Len()<4||Name.Len()>15)return false;
  for(const auto C:Name)if(!FChar::IsAlnum(C))return false;
  return true;
 }
}
void FReel::Reset(){
 Active=Paused=Freeze=SeekReady=Dragging=false;SpeedStep=0;
 Playing=Chosen=NAME_None;Heading.Reset();Hint.Reset();ClipNode=INDEX_NONE;HintLines.Reset();
 Offsets.Empty();Data.Empty();Frame=Cue=-1;Stamp=Cursor=0;Surface.Reset();AlternateSurface.Reset();
}
bool FReel::Load(FName Key)const
{
 if(Key.IsNone())return false;
 auto SizeLiveSurface=[&](){
  const int Wide=Active?CallingCinema::Width:CallingCinema::TileWidth;
  const int Tall=Active?CallingCinema::Height:CallingCinema::TileHeight;
  if(W!=Wide||H!=Tall){Frame=INDEX_NONE;W=Wide;H=Tall;}
 };
 if(Playing==Key){
  if(Data.IsEmpty()&&Count()==CallingCinema::Frames)SizeLiveSurface();
  return Count()>0;
 }
 Playing=Key;Offsets.Reset();Data.Reset();Cursor=0;Frame=Cue=-1;
 const auto Name=Key.ToString().ToLower();
 if(!FluxReels::Plausible(Name))return false;
 // One texture, one frame and the existing controls. The new academy
 // rehearsals require no decoder files or background simulation.
 if(CallingCinema::Find(TCHAR_TO_UTF8(*Name)).Valid()){
  SizeLiveSurface();Rate=CallingCinema::Hz;
  Cue=CallingCinema::Cue;Offsets.SetNumZeroed(CallingCinema::Frames+1);
  ++Installs;return true;
 }
 const FString File=FPaths::ProjectContentDir()/TEXT("Reels")/(Name+TEXT(".ffr"));
 const int64 Bytes=IFileManager::Get().FileSize(*File);
 if(Bytes<150||Bytes>24*1024*1024||!FFileHelper::LoadFileToArray(Data,*File)||Data.Num()!=Bytes)return false;
 FMemoryReader Src(Data);
 uint32 Format=0;
 int32 Width=0,Height=0,Frames=0,Hz=0;
 Src<<Format<<Width<<Height<<Hz<<Frames;
 if((Format!=Tag&&Format!=Marked)||Frames<2||Frames>Limit||Hz<6||Hz>30||Width<256||Width>1280||Height<144||
    Height>720||Width*9!=Height*16||Bytes<20+4*Frames)return false;
 int32 Next=20+4*Frames;
 TArray<int32> Table;
 Table.Reserve(Frames+1);Table.Add(Next);
 for(int I=0;I<Frames;++I){
  int32 Size=0;Src<<Size;
  if(Size<128||Size>524288||Next>Bytes-Size||Data[Next]!=255||Data[Next+1]!=216||
    Data[Next+Size-2]!=255||Data[Next+Size-1]!=217)return false;
  Next+=Size;Table.Add(Next);
 }
 if(Format==Marked){
  if(Next+4!=Bytes)return false;
  int32 Moment=INDEX_NONE;
  Src.Seek(Next);Src<<Moment;
  if(Moment<0||Moment>=Frames)return false;
  Cue=Moment;
 }else if(Next!=Bytes)return false;
 if(Src.IsError())return false;
 Offsets=MoveTemp(Table);W=Width;H=Height;Rate=Hz;++Installs;
 return true;
}
bool FReel::Decode(int Index)const
{
 if(Index<0||Index>=Count())return false;
 if(Index==Frame&&Surface.IsValid())return true;
 const int Offset=Offsets[Index],Size=Offsets[Index+1]-Offset;
 FImage Pixels;
 if(Data.IsEmpty()){
  const bool Large=W==CallingCinema::Width&&H==CallingCinema::Height;
  const bool Tile=W==CallingCinema::TileWidth&&H==CallingCinema::TileHeight;
  if((!Large&&!Tile)||Count()!=CallingCinema::Frames)return false;
  const FString Clip=Playing.ToString().ToLower();
  const auto Selected=CallingCinema::Find(TCHAR_TO_UTF8(*Clip));
  if(!Selected.Valid())return false;
  Pixels.RawData.SetNumUninitialized(int64(W)*H*4);
  if(!CallingCinema::Render(Selected,Index,Pixels.RawData.GetData(),size_t(Pixels.RawData.Num())))return false;
 }else{
  if(!FImageUtils::DecompressImage(Data.GetData()+Offset,Size,Pixels)||Pixels.SizeX!=W||Pixels.SizeY!=H||Pixels.NumSlices!=1)return false;
  if(Pixels.Format!=ERawImageFormat::BGRA8||Pixels.GammaSpace!=EGammaSpace::sRGB)
   Pixels.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
 }
 if(Pixels.RawData.Num()!=int64(W)*H*4)return false;
 // A live selection changes size twice per visit. Reuse the other texture
 // instead of creating two new UObjects for every trip through the player.
 if(Surface.IsValid()&&(Surface->GetSizeX()!=W||Surface->GetSizeY()!=H)){
  Swap(Surface,AlternateSurface);
 }
 if(!Surface.IsValid()||Surface->GetSizeX()!=W||Surface->GetSizeY()!=H){
  Surface.Reset(UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,Pixels.RawData));
  if(!Surface.IsValid())return false;
  Surface->NeverStream=true;Surface->SRGB=true;Surface->Filter=TF_Bilinear;
  Surface->UpdateResource();
 }else{
  // Keep the current frame data alive until the render
  // thread has finished the copy, even when the player moves to another row.
  auto* Rect=new FUpdateTextureRegion2D(0,0,0,0,W,H);
  auto* Bytes=new TArray64<uint8>(MoveTemp(Pixels.RawData));
  Surface->UpdateTextureRegions(0,1,Rect,W*4,4,Bytes->GetData(),
   [Bytes](uint8*,const FUpdateTextureRegion2D* Region){delete Bytes;delete Region;});
 }
 ++Decoded;Frame=Index;
 return true;
}
bool FReel::Draw(AFluxHUD& HUD,UCanvas& Canvas,const AField& F,FName Key,float X,float Y,float Width)const
{
 if(Width<40||!F.P||Key.IsNone())return false;
 const bool New=Playing!=Key;
 if(!Load(Key))return false;
 const float Dt=F.Clock-Stamp;
 const bool Automatic=!Active&&(FluxReels::Still(F)||Freeze);
 // A slow frame or focus change should never lose a paused effect marker.
 if(New||(!Active&&(Dt<0||Dt>.3f)))Cursor=Automatic?float(EffectFrame()):0;
 else if(!Automatic&&(!Active||!Paused)&&Dt>=0&&Dt<=.3f)Cursor=FMath::Fmod(Cursor+Dt*Rate*(Active?PlayRate():1.f),float(Count()));
 Stamp=F.Clock;
 const int Index=FMath::Clamp(FMath::FloorToInt(Cursor),0,Count()-1);
 if(!Decode(Index)){Offsets.Reset();return false;}
 const float Height=Width*9/16;
 HUD.DrawTexture(Surface.Get(),X,Y,Width,Height,0,0,1,1,FLinearColor::White,BLEND_Opaque);
 const float Rail=FMath::Max(2.f,Width/230);
 HUD.DrawRect(FLinearColor(.02f,.035f,.043f,.76f),X,Y+Height-Rail,Width,Rail);
 HUD.DrawRect(FLinearColor(.08f,.96f,.79f),X,Y+Height-Rail,Width*PositionOf(Frame),Rail);
 if(Cue>=0){
  const float Tick=FMath::Max(3.f,Rail*1.52f);
  const float Center=Active?Width*(EffectX()-107.f)/846.f:Width*PositionOf(EffectFrame());
  HUD.DrawRect(FLinearColor(1,.66f,.18f),X+FMath::Clamp(Center-Tick*.5f,0.f,Width-Tick),Y+Height-3*Rail,Tick,3*Rail);
 }
 return true;
}

void FReel::Open(AField& F,FName Key,FString Title,FString Help,int32 Node)
{
 if(Active||Key.IsNone()||!F.P||F.Dead||F.Clear)return;
 if(FluxReels::Desk(F).Active)FluxReels::Desk(F).ClearWatch();
 Chosen=Key;Heading=MoveTemp(Title);Hint=MoveTemp(Help);ClipNode=Node;
 // Reflow using the actual typeface once per selection. Long descriptions
 // must fit above the marker control, including at narrow aspect ratios.
 HintLines.Reset();
 TArray<FString> Words;
 Hint.ParseIntoArrayWS(Words);
 FString Line;
 for(const auto& Term:Words){
  FString Next=Line.IsEmpty()?Term:Line+TEXT(" ")+Term;
  if(!Line.IsEmpty()&&FluxTextWidth(Next,17)>170.f){
   HintLines.Add(MoveTemp(Line));Line=Term;
  }else Line=MoveTemp(Next);
 }
 if(!Line.IsEmpty())HintLines.Add(MoveTemp(Line));
 Active=true;Paused=Freeze||FluxReels::Still(F);SeekReady=Dragging=false;
 Cursor=0;
 if(Load(Chosen)&&Paused)Cursor=float(EffectFrame());
 Stamp=F.Clock;
 F.BlockTrigger=true;F.PadFeel.BlockLeft=true;F.PadFeel.BlockRight=true;
 F.PadFeel.TriggerHeld=false;F.Firing=false;
 FluxSoundAtGain(F.GetWorld(),959,.34f);
}
void FReel::Input(AField& F,APlayerController& PC)
{
 if(!Active)return;
 // Keep playback fenced until RT rests. A fresh Back press can still
 // leave the clip after focus and the controller connection are stable.
 const bool Linked=F.Rejoin.Foreground&&!F.PadLink.PreviewGuard;
 const bool BackPressed=Linked&&PC.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right);
 const bool PadReady=Linked&&!F.Rejoin.BlockPad;
 auto Key=[&](FKey K){return PC.WasInputKeyJustPressed(K)&&(!K.IsGamepadKey()||PadReady);};
 auto Hit=[&](int32 X,int32 Width){return F.Pointer.Hit(X,633,Width,52);};
 if(BackPressed||Key(EKeys::Escape)||Key(EKeys::BackSpace)||
    Key(EKeys::RightMouseButton)||Hit(986,191)||F.Dead||F.Clear){
  if(FluxReels::Desk(F).Active)FluxReels::Desk(F).ClearWatch();
  F.Lighthouse.Inspector.Active=F.Lighthouse.Inspector.Editing=false;
  Active=false;Paused=SeekReady=Dragging=false;Chosen=NAME_None;Heading.Reset();Hint.Reset();ClipNode=INDEX_NONE;HintLines.Reset();
  F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);F.BlockTrigger=true;
  FluxSoundAtGain(F.GetWorld(),959,.26f);return;
 }
 // An open stick on entry, loss of focus or reconnection must not
 // move the playhead. Wait for a fresh neutral reading for this clip.
 const float Stick=PadReady?FMath::Clamp(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX),-1.f,1.f):0.f;
 if(!PadReady)SeekReady=false;
 else if(FMath::Abs(Stick)<.18f)SeekReady=true;
 if(!F.Rejoin.Foreground||!PC.IsInputKeyDown(EKeys::LeftMouseButton))Dragging=false;
 // While comparing actions, reuse the combat chord. A bare tap of Y
 // changes autoplay, while the modifier never alters any draft or focus.
 const bool Tabs=FluxReels::BrowseActions(F);
 bool Toggle=Key(EKeys::Gamepad_FaceButton_Top);
 bool Locate=Key(EKeys::Gamepad_RightShoulder),Restart=Key(EKeys::Gamepad_FaceButton_Left);
 if(Tabs){
  auto& D=FluxReels::Desk(F);
  const auto Preview=D.ReadWatch(PC,PadReady,FluxClasses::AllNodes+ClipNode,F.Clock);
  if(Preview.Blocked)return;
  Toggle=Preview.Tap;Locate=Preview.Single==2;Restart=Preview.Single==1;
  // Preserve an uncommitted form through clip comparisons. Return to
  // the highlighted form on its own branch and use the draft on others.
  if(Key(EKeys::Three)||Key(EKeys::Gamepad_Special_Left)||(ClipNode>=0&&F.Pointer.Hit(986,491,180,40))){
   D.ClearWatch();Active=false;D.ShowSignature(F);return;
  }
  int Choice=-1;
  for(int Col=0;Col<3;++Col){
   if(Key(Col==0?EKeys::Four:Col==1?EKeys::Five:EKeys::Six)||Preview.Path==Col||
      F.Pointer.Hit(FluxReels::FirstTab+Col*FluxReels::Pitch,28,FluxReels::Size,48)){
    if(Choice>=0){D.ClearWatch();return;}
    Choice=Col;
   }
  }
  if(Choice>=0){
   D.ClearWatch();Active=false;
   D.Show(F,Choice,D.PreviewForm(Choice));
   return;
  }
  if(Preview.Held)return;
  if(ClipNode>=0&&ClipNode<FluxClasses::AllNodes){
   const int Col=ClipNode%3;
   if(Key(EKeys::Gamepad_RightThumbstick)||Key(EKeys::P)||F.Pointer.Hit(973,581,204,43)){
    D.ClearWatch();Active=false;
    D.Show(F,Col,D.PreviewForm(Col));return;
   }
   const int Change=int(Key(EKeys::Gamepad_RightTrigger)||Key(EKeys::E)||F.Pointer.Hit(1080,386,86,41))-
     int(Key(EKeys::Gamepad_LeftTrigger)||Key(EKeys::Q)||F.Pointer.Hit(986,386,86,41));
   if(Change){
    const int NextMode=(FluxReels::FormNumber(Chosen,D.Id,Col)+Change+3)%3;
    D.ClearWatch();Active=false;D.Show(F,Col,NextMode);return;
   }
   const int Delta=int(Key(EKeys::Gamepad_DPad_Down)||Key(EKeys::Down)||Key(EKeys::MouseScrollDown))-
      int(Key(EKeys::Gamepad_DPad_Up)||Key(EKeys::Up)||Key(EKeys::MouseScrollUp));
   int Next=INDEX_NONE;
   if(Delta){
    const int Rows=FluxClasses::AllRows;
    const int Current=FluxReels::Individual(Chosen,D.Id,ClipNode)?ClipNode/3:Delta>0?-1:0;
    Next=((Current+Delta+Rows)%Rows)*3+Col;
   }
   for(int Row=0;Row<FluxClasses::AllRows;++Row)
    if(F.Pointer.Hit(FluxReels::SlotX(Row),581,54,43))Next=Row*3+Col;
   if(Key(EKeys::Gamepad_LeftThumbstick)||Key(EKeys::J))Next=D.Index;
   if(Next>=0){
    D.ClearWatch();Active=false;D.ShowSkill(F,Next);return;
   }
  }
 }
 // The rail consumes its own click before the video can toggle play.
 // Dragging beyond either end clamps to the first or last decoded frame.
 const bool Rail=F.Pointer.Hit(107,552,846,17);
 if(Count()&&F.Rejoin.Foreground&&(Rail||Dragging)){
  if(Rail)Dragging=PC.IsInputKeyDown(EKeys::LeftMouseButton);
  if(F.Pointer.X>=0){
   Cursor=float(FrameAt(F.Pointer.X));
   Paused=true;
  }
  return;
 }
 if(Key(EKeys::Gamepad_Special_Right)||Key(EKeys::K)||F.Pointer.Hit(766,105,174,39)){
  SpeedStep=(SpeedStep+1)%3;
 }else if(Cue>=0&&(Locate||Key(EKeys::V)||F.Pointer.Hit(986,436,180,46))){
  Cursor=float(EffectFrame());Paused=true;
 }else if(Restart||Key(EKeys::R)||Hit(326,186)){
  Cursor=0;Paused=false;
 }else if(Toggle||Key(EKeys::M)||Hit(522,256)){
  if(!FluxReels::Still(F)){Freeze=!Freeze;Paused=Freeze;}
 }else if(Key(EKeys::Gamepad_FaceButton_Bottom)||Key(EKeys::SpaceBar)||Key(EKeys::Enter)||Hit(103,213)||F.Pointer.Hit(107,93,846,476)){
  Paused=!Paused;
 }else{
  const int Move=int(Key(EKeys::Gamepad_DPad_Right)||Key(EKeys::Right)||Hit(885,91))-
   int(Key(EKeys::Gamepad_DPad_Left)||Key(EKeys::Left)||Hit(788,91));
  const int Fine=int(Key(EKeys::Period))-int(Key(EKeys::Comma));
  if((Fine||Move)&&Count()>0){
   const int Frames=Fine?Fine:Move*(SpeedStep==2?1:FMath::Max(1,Rate/4));
   Paused=true;Cursor=FMath::Clamp(FMath::FloorToFloat(Cursor)+Frames,0.f,float(Count()-1));
  }else if(SeekReady&&FMath::Abs(Stick)>.26f&&Count()>0){
   const float Depth=(FMath::Abs(Stick)-.26f)/.74f;
   const float Seconds=FMath::Clamp(F.Clock-Stamp,0.f,.10f);
   const float Travel=(.18f+1.92f*Depth*Depth)*Rate*Seconds;
   Paused=true;Cursor=FMath::Clamp(Cursor+(Stick>0?Travel:-Travel),0.f,float(Count()-1));
  }
 }
}
void FReel::Large(AFluxHUD& HUD,UCanvas& Canvas,const AField& F)const
{
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float L=(Canvas.SizeX-1280*U)*.5f,T=(Canvas.SizeY-720*U)*.5f;
 const FLinearColor Mint(.15f,.95f,.81f),Soft(.52f,.72f,.82f),White(.94f,.98f,1),
  Gold(1,.67f,.22f),Slate(.017f,.038f,.061f),Line(.061f,.118f,.163f);
 auto Box=[&](float X,float Y,float Width,float High,FLinearColor Ink){
  HUD.DrawRect(Ink,L+X*U,T+Y*U,Width*U,High*U);
 };
 auto Text=[&](const FString& V,float X,float Y,float Height,FLinearColor Tint,bool Mid=false){
  FluxText(&Canvas,V,L+X*U,T+Y*U,U*Height,Tint,Mid);
 };
 HUD.DrawRect(FLinearColor(.003f,.009f,.017f),0,0,Canvas.SizeX,Canvas.SizeY);
 const bool Tabs=FluxReels::BrowseActions(F);
 Box(103,32,5,43,Mint);
 const float Font=FMath::Min(32.f,(Tabs?640.f:873.f)*32.f/FMath::Max(1.f,FluxTextWidth(Heading,32)));
 Text(Heading,122,52-Font*.6f,Font,White);
 if(Tabs){
  const auto& D=FluxReels::Desk(F);
  for(int Col=0;Col<3;++Col){
   const int X=FluxReels::FirstTab+Col*FluxReels::Pitch,W0=FluxReels::Size;
   const int Mode=D.PreviewForm(Col);
   const bool Select=Chosen==(Mode?Form(D.Id,Col,Mode):Path(D.Id,Col));
   const bool Over=F.Pointer.Over(X,28,W0,48);
   const bool Match=ClipNode>=0&&ClipNode%3==Col;
   const auto Color=Select?Gold:Match||Over?Mint:Soft;
   Box(X,28,W0,48,Match||Over?Line:Slate);
   Box(X,73,W0,3,Match||Over?Color:Line);
   const FString Branch=ANSI_TO_TCHAR(FluxTalents::Branch(D.Id,Col));
   const float Size=FMath::Min(16.f,(W0-9)*16.f/FMath::Max(1.f,FluxTextWidth(Branch,16)));
   Text(Branch,X+W0*.5f,39-Size*.5f,Size,Match?White:Color,true);
   for(int J=0;J<5;++J)Box(X+17+2*J,55+J,2,10-2*J,Color);
   Text(FString::Printf(TEXT("Y + %s   / %d"),Col==0?TEXT("LB"):Col==1?TEXT("X"):TEXT("RB"),Col+4),X+71,51,15,Color,true);
  }
 }else Text(TEXT("FIELD PREVIEW"),1177-157,45,17,Mint);
 Box(103,89,854,484,Line);
 const bool PlayingNow=Draw(HUD,Canvas,F,Chosen,L+107*U,T+93*U,846*U);
 if(!PlayingNow)Text(TEXT("Preview unavailable"),530,320,23,Soft,true);
 Box(973,89,204,484,Slate);Box(973,89,204,3,Mint);
 Text(PlayingNow&&Data.IsEmpty()?TEXT("LIVE PREVIEW"):TEXT("HOW IT WORKS"),989,111,16,Mint);
 const auto& Viewer=FluxReels::Desk(F);
 const bool Signature=ClipNode<0&&Viewer.Active&&FluxClasses::Valid(Viewer.Id)&&Chosen==FReel::Signature(Viewer.Id);
 const bool SwitchForm=Tabs&&ClipNode>=0&&ClipNode<FluxClasses::AllNodes;
 const float StepY=FMath::Min(23.f,(SwitchForm?204.f:Cue>=0?274.f:322.f)/FMath::Max(1,HintLines.Num()));
 for(int Row=0;Row<HintLines.Num();++Row){
  const auto& LineText=HintLines[Row];
  const float Height=FMath::Min(17.f,FMath::Min(StepY*.82f,174.f*17/FMath::Max(1.f,FluxTextWidth(LineText,17))));
  Text(LineText,989,150+Row*StepY,Height,White);
 }
 if(SwitchForm){
  const int Id=FluxReels::Desk(F).Id;
  const int Mode=FluxReels::FormNumber(Chosen,Id,ClipNode%3);
  const auto Individual=FluxReels::Individual(Chosen,Id,ClipNode);
  Box(986,386,86,41,F.Pointer.Over(986,386,86,41)?Line:FLinearColor(.009f,.02f,.036f));
  Box(1080,386,86,41,F.Pointer.Over(1080,386,86,41)?Line:FLinearColor(.009f,.02f,.036f));
  Text(TEXT("< LT / Q"),1029,396,16,Mint,true);
  Text(TEXT("RT / E >"),1123,396,16,Mint,true);
  if(!Individual)Box(986+61*Mode,424,57,3,Gold);
  FString TakeLabel;
  if(!Individual)TakeLabel=FString::Printf(TEXT("FORM  %d / 3"),Mode+1);
  else if(ClipNode>=FluxClasses::Nodes)TakeLabel=TEXT("SECOND PRESS");
  else TakeLabel=FString::Printf(TEXT("BASE   /   RANK %d"),Viewer.RecordedRank(ClipNode));
  Text(TakeLabel,1076,360,15,Gold,true);
 }
 if(Cue>=0){
  // The animated branch player shows a full three-press example. Isolated
  // skills and mastery clips retain their own action and timing badges.
  const int Sequence=PlayingNow&&SwitchForm&&FluxSeas::Active(Viewer.Id)&&
   !FluxReels::Individual(Chosen,Viewer.Id,ClipNode)?
   FluxSeas::PreviewStep(Viewer.Id*3+ClipNode%3,Frame,Count()):-1;
  if(Signature&&PlayingNow){
   const auto& Moment=FluxSignatures::Highlights[Viewer.Id];
   const bool Lit=Frame>=Cue&&Frame<=Cue+Rate/2;
   const FString Caption=ANSI_TO_TCHAR(Moment.Caption);
   const float Wide=FMath::Max(217.f,FluxTextWidth(Caption,18)+37);
   Box(120,105,Wide,56,FLinearColor(.003f,.010f,.025f,.94f));
   Box(120,105,4,56,Lit?Gold:Mint);
   Text(TEXT("LT + Y  /  3      SIGNATURE"),135,109,13,Lit?Gold:Mint);
   Text(Caption,135,130,18,White);
  }else if(Sequence>=0){
   const int Col=ClipNode%3;
   const auto& Chain=FluxSeas::Read(Viewer.Id*3+Col);
   const auto& StartArt=FluxEvolution::Read(Viewer.Id,Col,FluxReels::FormNumber(Chosen,Viewer.Id,Col));
   const auto* Stage=Sequence==0?TEXT("OPEN"):Sequence==1?TEXT("REPLY"):TEXT("FINISH");
   const auto* Move=Sequence?Chain.Title(Sequence-1):StartArt.Label;
   const auto* Effect=Sequence?FluxSeas::Effect(Chain.Move(Sequence-1)):FluxArts::FormName(StartArt.Form);
   const auto Shade=Sequence==2?Gold:Mint;
   const auto Label=FString::Printf(TEXT("%d / 3    %s       Y + %s  /  %d"),Sequence+1,Stage,
    Col==0?TEXT("LB"):Col==1?TEXT("X"):TEXT("RB"),4+Col);
   const auto Detail=FString::Printf(TEXT("%s    /    %s"),ANSI_TO_TCHAR(Move),ANSI_TO_TCHAR(Effect));
   const float Span=FMath::Min(420.f,FMath::Max(248.f,FluxTextWidth(Detail,17.f)+29.f));
   const float Pt=FMath::Min(17.f,(Span-27.f)*17.f/FMath::Max(1.f,FluxTextWidth(Detail,17.f)));
   Box(120,105,Span,56,FLinearColor(.003f,.01f,.025f,.94f));
   Text(Label,134,110,14,Shade);
   Text(Detail,134,130,Pt,White);
   for(int J=0;J<3;++J)Box(120+J*Span/3.f,158,Span/3.f-2.f,3,J==Sequence?Shade:Line);
  }else if(Viewer.Actions.IsValid()&&Viewer.Active&&PlayingNow&&ClipNode>=0&&ClipNode<FluxClasses::AllNodes){
   const int Id=Viewer.Id;
   const int N=ClipNode;
   const bool Repeat=N>=FluxClasses::Nodes;
   const auto Event=Repeat?FluxEncore::Skill(Id,N%3,N/3-FluxClasses::Rows).First:FluxArts::Focus(Id,N);
   const int Cell=int(Event.Action);
   if(Cell>0){
    const bool Highlight=Frame>=Cue&&Frame<=Cue+Rate/2;
    Box(120,105,219,45,FLinearColor(.003f,.01f,.025f,.94f));
    HUD.DrawTexture(Viewer.Actions.Get(),L+124*U,T+109*U,37*U,37*U,(Cell%6)/6.f,(Cell/6)/5.f,1/6.f,.2f);
    Text(Repeat?TEXT("Second press"):ANSI_TO_TCHAR(FluxArts::BeatText(Event.At)),171,117,16,Highlight?Gold:White);
    if(Highlight)Box(120,148,219,2,Gold);
   }
  }
  const bool Here=Frame>=Cue&&Frame<=Cue+Rate/2;
  Box(986,436,180,46,F.Pointer.Over(986,436,180,46)||Here?Line:FLinearColor(.009f,.02f,.036f));
  Text(Chosen.ToString().StartsWith(TEXT("foe"))?TEXT("RB / V   See attack"):TEXT("RB / V   Find effect"),1076,448,16,Here?Gold:Mint,true);
 }
 if(PlayingNow){
  const bool OverSpeed=F.Pointer.Over(766,105,174,39);
  const FLinearColor Backdrop(.003f,.01f,.025f,.91f);
  Box(766,105,174,39,OverSpeed?Line:Backdrop);
  Box(766,105,3,39,SpeedStep?Gold:Mint);
  Text(SpeedStep==2?TEXT("Menu / K    0.25x"):SpeedStep?TEXT("Menu / K    0.5x"):TEXT("Menu / K    1x"),853,114,16,SpeedStep?Gold:White,true);
  const bool OverRail=F.Pointer.Over(107,552,846,17);
  if(Paused||OverRail||Dragging){
   const float Handle=107+840.f*Frame/FMath::Max(1,Count()-1);
   Box(Handle,559,6,10,White);
   Box(766,144,174,29,Backdrop);
   Text(FString::Printf(TEXT("RS  Seek     %d / %d"),Frame+1,Count()),853,149,14,Soft,true);
   if(OverRail||Dragging){
    const float Position=FMath::Clamp((F.Pointer.X-107.f)/845.f,0.f,1.f);
    const int Target=FrameAt(F.Pointer.X);
    const float TargetX=FMath::Clamp(107.f+Position*845.f,206.f,854.f);
    Box(107+Position*843,552,3,17,Mint);
    Box(TargetX-96,515,192,33,Backdrop);
    Text(FString::Printf(TEXT("Seek to frame %d   %.2fs"),Target+1,float(Target)/Rate),TargetX,522,15,Mint,true);
   }
  }
 }
 if(SwitchForm){
  Box(986,491,180,40,F.Pointer.Over(986,491,180,40)?Line:FLinearColor(.009f,.02f,.036f));
  Text(TEXT("View / 3   Signature"),1076,500,16,Mint,true);
  if(Count()&&Rate>0)Text(FString::Printf(TEXT("%s   %.1f / %.1fs"),Paused?TEXT("Paused"):TEXT("Playing"),
    Cursor/Rate,float(Count())/Rate),1076,537,15,Paused?Gold:Soft,true);
 }else{
  Box(990,492,170,1,Line);
  Text(Paused?TEXT("PAUSED"):TEXT("REPLAY"),989,505,15,Paused?Gold:Mint);
  if(Count()&&Rate>0)Text(FString::Printf(TEXT("%.1fs   /   %.1fs"),Cursor/Rate,float(Count())/Rate),989,529,17,Soft);
 }
 if(SwitchForm){
  const auto& D=FluxReels::Desk(F);const int Col=ClipNode%3;
  const bool Spot=FluxReels::Individual(Chosen,D.Id,ClipNode);
  Text(TEXT("Up / Down    Skills"),105,582,17,White);
  Text(TEXT("1-6 Cast    7-11 Repeat"),105,604,14,Soft);
  for(int Row=0;Row<FluxClasses::AllRows;++Row){
   const int X=FluxReels::SlotX(Row),N=3*Row+Col;
   const bool Second=Row>=FluxClasses::Rows,Hover=F.Pointer.Over(X,581,54,43),Here=Spot&&N==ClipNode;
   const int Symbol=int(Second?FluxEncore::Skill(D.Id,Col,Row-FluxClasses::Rows).First.Action:FluxArts::Focus(D.Id,N).Action);
   const auto Ink=Second?Gold:Mint;
   Box(X,581,54,43,Here?Ink:Hover?Line:Slate);
   if(Hover&&!Here)Box(X,621,54,3,Ink);
   if(Symbol>0&&D.Actions.IsValid()){
    HUD.DrawTexture(D.Actions.Get(),L+(X+4)*U,T+588*U,28*U,28*U,(Symbol%6)/6.f,(Symbol/6)/5.f,1/6.f,.2f);
   }
   Text(FString::FromInt(Row+1),X+41,592,16,Here?Slate:Ink,true);
   if(Hover){
    const auto* Label=Second?FluxEncore::Skill(D.Id,Col,Row-FluxClasses::Rows).Name:FluxArts::FocusName(D.Id,N);
    const auto Title=FString::Printf(TEXT("%d   /   %s    -    %s"),Row+1,ANSI_TO_TCHAR(Label),
      Second?TEXT("Second press"):ANSI_TO_TCHAR(FluxArts::BeatText(FluxArts::Focus(D.Id,N).At)));
    const float Wide=FMath::Min(695.f,FluxTextWidth(Title,18)+28);
    const float Left=FMath::Clamp(X+27.f-Wide*.5f,118.f,941.f-Wide);
    Box(Left,515,Wide,39,FLinearColor(.003f,.01f,.025f,.96f));Box(Left,515,3,39,Ink);
    Text(Title,Left+Wide*.5f,523,18,White,true);
   }
  }
  const bool Over=F.Pointer.Over(973,581,204,43);
  Box(973,581,204,43,Over?Line:Slate);
  Text(TEXT("R3 / P   Path action"),1075,591,17,Spot?Mint:Gold,true);
 }else Text(Cue>=0&&Chosen.ToString().StartsWith(TEXT("foe"))?TEXT("The gold mark shows the attack. RB / V pauses there. Step back to learn the warning, then step forward to see the hit."):
  Signature?TEXT("RB / V pauses at the signature highlight. Step with left / right or press X / R to watch from the start."):
  Cue>=0?TEXT("The gold mark shows your extra cast effect. Press RB / V to pause there. Left / right steps through the clip."):
  TEXT("Recorded in Fluxfall. Your build and resources stay unchanged while you watch."),104,591,17,Soft);
 auto Button=[&](float X,float Width,const FString& V,FLinearColor Ink){
  const bool Hover=F.Pointer.Over(X,633,Width,52);
  Box(X,633,Width,52,Hover?Line:Slate);
  Text(V,X+Width*.5f,647,18,Ink,true);
  if(Hover)Box(X,682,Width,3,Ink);
 };
 Button(103,213,Paused?TEXT("A / Space    Play"):TEXT("A / Space    Pause"),Mint);
 Button(326,186,TEXT("X / R    Replay"),White);
 Button(522,256,FluxReels::Still(F)?TEXT("Reduced motion"):Freeze?TEXT("Y / M    Still previews"):TEXT("Y / M    Autoplay on"),Gold);
 Button(788,91,SpeedStep==2?TEXT("< Frame"):TEXT("< Prev"),Soft);Button(885,91,SpeedStep==2?TEXT("Frame >"):TEXT("Next >"),Soft);
 Button(986,191,TEXT("B / Esc    Back"),White);
}
