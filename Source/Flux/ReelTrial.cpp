#include "Field.h"
#include "SignatureMoments.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Texture2D.h"
#include "UnrealClient.h"

// Use an empty slot. Selection and focus are fixtures, but opening the player,
// finding the effect, comparing paths and returning are normal input events.
void FluxPreviewLibrary(AField& F,APlayerController& PC)
{
 namespace C=FluxClasses;
 struct FPass {
  int Entry=0,Phase=0,Tries=0,Points=0,Seek=0,Views=0,Chords=0,Keys=0,Clicks=0;
  bool Done=false;
  TArray<uint8> Original;
  TSet<FName> Visited;
  FKey Button;
 };
 static FPass R;
 if(R.Done)return;
 auto& D=F.Classes;auto& Film=F.Reel;
 constexpr int First=1+C::Cols*3,PerClass=First+C::AllNodes;
 const int Id=R.Entry/PerClass,Part=R.Entry%PerClass;
 const int K=Part-First;
 const bool Root=Part>=1&&Part<=3,Form=Part>=4&&Part<First;
 const int Col=Root?Part-1:Form?(Part-4)/2:K<0?0:K%3;
 const int Mode=Form?1+(Part-4)%2:0;
 const int Node=Form?Col:K<0?0:K;
 auto Save=[&](){TArray<uint8> Bytes;UGameplayStatics::SaveGameToMemory(F.P,Bytes);return Bytes;};
 auto End=[&](bool OK,const TCHAR* Why){
  R.Done=true;F.TrialFail|=!OK;
  if(!OK)UE_LOG(LogTemp,Error,TEXT("PreviewLibrary FAIL %s item=%d id=%d n=%d phase=%d wait=%d wanted=%s playing=%s frame=%d cue=%d active=%d paused=%d freeze=%d"),
    Why,R.Entry,Id,Part,R.Phase,R.Tries,*Film.Chosen.ToString(),*Film.Playing.ToString(),Film.Frame,Film.Cue,Film.Active,Film.Paused,Film.Freeze);
  UE_LOG(LogTemp,Display,TEXT("PreviewLibrary complete %s clips=%d markers=%d chords=%d keys=%d clicks=%d checks=%d views=%d"),
    OK?TEXT("PASS"):TEXT("FAIL"),R.Visited.Num(),R.Seek,R.Chords,R.Keys,R.Clicks,R.Points,R.Views);
  FPlatformMisc::RequestExit(false);
 };
 auto Good=[&](bool Value,const TCHAR* Why){++R.Points;if(!Value)End(false,Why);return Value;};
 auto Key=[&](FKey Button,bool Down){
  PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Button,
     Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto View=[&](FName Name){
  if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
      (FString(TEXT("Action_"))+Name.ToString()+TEXT(".png")),false,false);++R.Views;
 };
 if(!Good(F.TrialMode&&F.Test&&!F.Automation&&F.P&&!F.P->SaveRevision()&&!F.SaveFail&&!F.TrialFail&&!F.Ready&&
  D.Active&&F.Menu&&!F.Dead&&!F.Clear&&F.Clock<(20.f+C::Count*PerClass*.68f)&&FApp::CanEverRender()&&
  FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")),TEXT("isolated browser")))return;
 if(R.Phase==0){
  if(!Good(!Film.Active&&!D.WatchHeld&&!D.Dirty()&&D.Prompt==FClassDesk::EPrompt::None,TEXT("returned to unchanged desk")))return;
  if(R.Entry==0)R.Original=Save();
  if(!Part&&!Good(R.Original.Num()>100&&Save()==R.Original,TEXT("unchanged save")))return;
  if(Id==C::Count){
   if(!Good(R.Visited.Num()==C::Count*PerClass&&R.Seek==C::Count*PerClass&&
    R.Chords==C::Count&&R.Clicks==C::Count&&R.Keys==C::Count,TEXT("full coverage")))return;
   End(true,TEXT("all"));return;
  }
  D.Select(F,Id);D.Editing=Part>0;D.Index=Node;D.FormPick=Form?Mode:-1;
  if(Root){
   if(Col==0){
    ++R.Clicks;F.Pointer.Synthetic=F.Pointer.Inject=true;F.Pointer.Px=96;F.Pointer.Py=122;
   }else if(Col==1){
    ++R.Chords;Key(EKeys::Gamepad_FaceButton_Top,true);R.Button=EKeys::Gamepad_FaceButton_Left;Key(R.Button,true);
   }else{
    ++R.Keys;R.Button=EKeys::Six;Key(R.Button,true);
   }
  }else{
   R.Button=R.Entry%2?EKeys::Gamepad_LeftThumbstick:EKeys::J;
   Key(R.Button,true);
  }
  R.Phase=1;R.Tries=0;return;
 }
 if(R.Phase==4){
  Key(EKeys::Gamepad_FaceButton_Right,false);
  R.Phase=6;return;
 }
 if(R.Phase==6){
  if(Film.Active&&++R.Tries<23)return;
  if(!Good(!Film.Active&&!D.WatchHeld&&!D.Dirty()&&D.Index==Node&&D.FormPick==(Form?Mode:-1)&&D.Id==Id,TEXT("same selection after preview")))return;
  ++R.Entry;R.Phase=0;
  if(R.Entry%PerClass==0)UE_LOG(LogTemp,Display,TEXT("PreviewLibrary class %d verified (%d total)"),Id,R.Entry);
  return;
 }
 const auto Need=!Part?FReel::Signature(Id):Root?FReel::Path(Id,Col):Form?FReel::Form(Id,Col,Mode):
    K<C::Nodes?FReel::Skill(Id,K):FReel::Echo(Id,Col,K/3-C::Rows);
 if(R.Phase==1){
  if(!Root||Col!=0)Key(R.Button,false);
  if(Root&&Col==1)Key(EKeys::Gamepad_FaceButton_Top,false);
  // Injected keys take effect on the next player-input update. Wait
  // until the desk has handled that update and drawn a frame.
  R.Phase=2;return;
 }
 if(R.Phase==3){
  Key(EKeys::V,false);R.Phase=5;return;
 }
 if(R.Phase==2&&!Film.Active&&++R.Tries<10)return;
 if(!Good(Film.Active&&Film.Playing==Need&&Film.Chosen==Need&&Film.Surface.IsValid()&&
     Film.Count()>=16&&Film.Rate>=6&&Film.Frame>=0&&!D.Dirty()&&D.Index==Node&&D.Id==Id&&
     !Film.Heading.IsEmpty()&&!Film.Hint.IsEmpty()&&++R.Tries<23,TEXT("selected recording and metadata")))return;
 if(R.Phase==2){
  if(Film.Frame==0)return;
  const int Expected=Form?C::Root(Col,Mode):Root?Col:Part?Node:INDEX_NONE;
  if(!Good(Film.ClipNode==Expected&&Film.HintLines.Num()>=1&&Film.HintLines.Num()<=16,TEXT("selected action and readable help")))return;
  if(!Good(!Film.Paused&&!R.Visited.Contains(Need),TEXT("unique moving clip")))return;
  R.Visited.Add(Need);
  if(!Good(Film.Cue>=0&&Film.Cue<Film.Count(),TEXT("action timestamp")))return;
  if(!Part&&!Good(Film.Cue+1==FluxSignatures::Highlights[Id].Frame&&Film.Rate==18&&Film.Count()==84,
      TEXT("reviewed signature timestamp")))return;
  Key(EKeys::V,true);R.Phase=3;return;
 }else if(R.Phase==5){
  if(!Film.Paused&&R.Tries<15)return;
  if(!Good(Film.Paused&&Film.Frame==FMath::Min(Film.Count()-1,Film.Cue+1),TEXT("exact effect")))return;
  ++R.Seek;
 }
 if(Id==C::Paladin&&(Root||!Part||K==0||K==C::Nodes||Part==4))View(Need);
 Key(EKeys::Gamepad_FaceButton_Right,true);R.Phase=4;
}
#endif
