#include "RangeSign.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRangeSemaphoreChecks,"Flux.Rehearsal.Semaphore",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FRangeSemaphoreChecks::RunTest(const FString&)
{
 TSet<FString> Loaded;
 for(int K=0;K<Rehearsal::Studies;++K){
  for(int J=0;J<BrassSign::Pieces;++J){
   const FString Name(BrassSign::File(K,J));
   if(Loaded.Contains(Name))continue;
   Loaded.Add(Name);
   const auto Path=FPaths::ProjectContentDir()/TEXT("Models")/(Name+TEXT(".tri"));
   const int64 Bytes=IFileManager::Get().FileSize(*Path);
   TestTrue(Name,Bytes>0&&Bytes<1048576);
  }
  for(int Beat=0;Beat<Rehearsal::Beats;++Beat){
   Rehearsal::FTrack R;
   R.Study=K;
   const double Time=Beat*Rehearsal::Period;
   const int First=R.Next(Beat);
   for(int J=0;J<300;++J){
    auto View=BrassSign::Show(R,true,Time+J/60.,0);
    if(View.Target!=First||View.Mint||!View.Piece[0].Show||!View.Piece[1].Show)
      return TestTrue(TEXT("Active target lost"),false);
    float Total=0;
    for(int N=2;N<BrassSign::Pieces;++N)Total+=View.Piece[N].Length;
    if(FMath::Abs(Total-(6.f-J*.02f))>.001f)return TestTrue(TEXT("Scale timing"),false);
   }
   TestTrue(TEXT("Hidden at deadline"),BrassSign::Show(R,true,Time+Rehearsal::Cutoff,0).Target<0);
   R.Touch(First,Time+1,true,false,true,false,false);
   if(K==1)TestTrue(TEXT("Move between plates"),BrassSign::Show(R,true,Time+1,0).Target==Rehearsal::Echoes[Beat]);
   if(K>0)R.Touch(R.Next(Beat),Time+2,K==1,K==2,false,false,false);
   const auto Release=BrassSign::Show(R,true,Time+2,.61f);
   TestTrue(TEXT("Mint snap"),Release.Target==R.Next(Beat)&&Release.Mint);
   TestTrue(TEXT("Disappears after success"),BrassSign::Show(R,true,Time+3,0).Target<0);
   TestTrue(TEXT("No cue on desk"),BrassSign::Show(R,false,Time+2,.61f).Target<0);
  }
 }
 TestTrue(TEXT("All unique components"),Loaded.Num()==7);
 return !HasAnyErrors();
}
#endif
