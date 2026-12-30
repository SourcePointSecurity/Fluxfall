#include "DemoReel.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Engine/GameViewportClient.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Serialization/MemoryWriter.h"

namespace FluxFilm
{
 struct FStrip {
  FName Key;
  int Planned=0,Rate=0,W=0,H=0,Cue=-1;
  FDelegateHandle Delegate;
  bool Done=false,Failed=false;
  TArray<int32> Lengths;
  TArray<uint8> Body;
  void Frame(int32 X,int32 Y,const TArray<FColor>& Pixels){
   if(Failed||Done||Pixels.Num()!=X*Y)return;
   if(Lengths.IsEmpty()){W=X;H=Y;}
   if(X!=W||Y!=H||X>1280||Y>720||X<256||Y<144||X*9!=Y*16){
    Failed=true;UE_LOG(LogTemp,Error,TEXT("Footage FAIL frame bounds %d by %d"),X,Y);return;
   }
   TArray64<uint8> Data;
   const FImageView View(Pixels.GetData(),X,Y);
   if(!FImageUtils::CompressImage(Data,TEXT("jpg"),View,84)||Data.Num()>524288||Data.Num()<128){
    Failed=true;UE_LOG(LogTemp,Error,TEXT("Footage FAIL frame codec"));return;
   }
   Body.Append(Data.GetData(),int32(Data.Num()));Lengths.Add(int32(Data.Num()));
   if(Lengths.Num()<Planned)return;
   TArray<uint8> Stream;
   FMemoryWriter Out(Stream);
   uint32 Tag=Cue<0?FReel::Tag:FReel::Marked;
   Out<<Tag<<W<<H<<Rate<<Lengths;
   Out.Serialize(Body.GetData(),Body.Num());
   if(Cue>=0)Out<<Cue;
   Out.Close();
   const FString Path=FPaths::ProjectSavedDir()/TEXT("Reels")/(Key.ToString()+TEXT(".ffr"));
   Done=FFileHelper::SaveArrayToFile(Stream,*Path);
   Failed=!Done;
   UE_LOG(LogTemp,Display,TEXT("Footage %s key=%s frames=%d width=%d bytes=%d"),Done?TEXT("PASS"):TEXT("FAIL"),*Key.ToString(),Lengths.Num(),W,Stream.Num());
   Body.Reset();Lengths.Reset();
  }
 };
 static FStrip Roll;
}
bool FReel::Filming(){
 static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("FluxFootage"))&&
   FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
 return Enabled;
}
void FReel::Capture(AField& F,FName Key,float Time,int Frames,int FPS,bool Mark){
 if(!Filming()||!F.Test||!F.TrialMode||F.Automation||Time<0||Frames<2||Frames>Limit||FPS<6||FPS>30)return;
 auto& R=FluxFilm::Roll;
 if(R.Failed){F.TrialFail=true;return;}
 if(!R.Delegate.IsValid())R.Delegate=UGameViewportClient::OnScreenshotCaptured().AddRaw(&R,&FluxFilm::FStrip::Frame);
 if(R.Key!=Key){
  if(!R.Key.IsNone()&&!R.Done){
   UE_LOG(LogTemp,Error,TEXT("Footage FAIL missed frames key=%s total=%d"),*R.Key.ToString(),R.Lengths.Num());
   F.TrialFail=true;R.Failed=true;return;
  }
  R.Key=Key;R.Planned=Frames;R.Rate=FPS;R.Done=false;R.Cue=-1;
 }
 // Record the next sampled frame at the first live effect. The marker stays
 // attached to the take, including cuts around long windups.
 if(!R.Done&&Mark&&R.Cue<0)R.Cue=R.Lengths.Num();
 if(!R.Done&&Time*FPS>=R.Lengths.Num()&&!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(false);
}
#endif
