#include "AcousticBank.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAcousticTest,"Flux.Highwater.SoundBank",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxAcousticTest::RunTest(const FString&)
{
 using namespace FluxAcoustic;
 FSequence Mix;
 for(int Id:Library){
  int Prev=-1;
  TSet<int> Seen;
  for(int I=0;I<64;++I){
   const int Take=Mix.Choose(Id,float(I));
   if(Take==Prev||Take<0||Take>=Total)return TestTrue(TEXT("No repeated takes"),false);
   Seen.Add(Take);Prev=Take;
  }
  if(Seen.Num()!=3||!Seen.Contains(Id))return TestTrue(TEXT("Complete three-take voice"),false);
 }
 Mix.Reset();
 TestTrue(TEXT("Filter hit piles independently from shots"),Mix.Choose(7,0)==7&&Mix.Choose(7,.01f)==-1&&Mix.Choose(0,.01f)==0&&Mix.Choose(7,.05f)>=0);
 for(int Id=PathMove;Id<=UiBack;++Id){
  if(!TestEqual(TEXT("Each path action and UI command has its own cue"),Mix.Choose(Id,1.f),Id))return false;
 }
 TestTrue(TEXT("D-pad repeats and blocked repeat attempts have independent gates"),
  Mix.Choose(PathMove,1.018f)<0&&Mix.Choose(PathMove,1.06f)==PathMove&&
  Mix.Choose(PathBlocked,1.08f)<0&&Mix.Choose(PathBlocked,1.18f)==PathBlocked&&
  Mix.Choose(UiBack,1.09f)==UiBack);
 for(int Id=928;Id<Total;++Id){
  TArray<uint8> PCM;
  const FString Path=FPaths::ProjectContentDir()/TEXT("Audio")/FString::Printf(TEXT("%d.pcm"),Id);
  // The four ambient fronts have long natural tails. Verify their exact
  // stereo-free 48 kHz sample counts against Rounds/BreakshoreSounds.py.
  constexpr int WeatherBytes[]={178560,147840,203520,379200};
  const int Front=Id-WeatherFirst;
  if(!FFileHelper::LoadFileToArray(PCM,*Path)||PCM.Num()<8000||PCM.Num()%2||
   (Front>=0&&Front<4?PCM.Num()!=WeatherBytes[Front]:PCM.Num()>192000))return TestTrue(*Path,false);
 }
 for(const int Hz:{30,60,120}){
  FStride Steps;
  int Taps=0;
  for(int I=0;I<Hz*10;++I)Taps+=int(Steps.Advance(1.f/Hz,660,true,false,false));
  if(!TestEqual(TEXT("Distance-driven stride"),Taps,36))return false;
  for(int I=0;I<Hz*10;++I)if(Steps.Advance(1.f/Hz,800,false,true,false))return false;
 }
 return true;
}
#endif
