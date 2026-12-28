#include "StormWard.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxStormWard,"Flux.Expedition.StormWard",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxStormWard::RunTest(const FString&)
{
 using namespace StormWard;
 int Checked=0;
 FGuard Shield;
 for(int W=0;W<=1296;++W){
  for(bool IsSigned:{false,true}){
   Shield.Start(2.f,IsSigned,W);
   const bool Any=IsSigned&&W>=8&&W%4==0;
   if(Shield.Remaining(2)!=(Any?2:0))return false;
   if(Shield.Absorb(2,100,100,8)!=8)return false;
   if(!Any){
    if(Shield.Absorb(2,33,100,222)!=222||Shield.Clear(2,true))return false;
    continue;
   }
   for(int J:{0,1,2,3}){
    Shield.Start(0,true,W);
    if(Shield.Clear(1,(J&1)!=0)!=bool(J&1))return false;
    if(Shield.Clear(4,(J&2)!=0)!=bool(J&2))return false;
    if(Shield.Remaining(5)!=2-(J&1)-((J>>1)&1)||Shield.Remaining(2*Span))return false;
   }
   for(int N:{2,6,9,12}){
    Shield.Start(0,true,W);
    float H=1000.f;
    const float Whole=Shield.Absorb(.2f,H,1000,970.f);
    for(int K=0;K<N;++K)H-=Shield.Absorb(.2f,H,1000,970.f/N);
    if(FMath::Abs(1000-H-Whole)>.004f)return false;
    if(!(H<990&&H>0&&Shield.Pulse(.28f)>0&&Shield.Pulse(.61f)==0))return false;
    ++Checked;
   }
  }
 }
 for(int Rate:{24,30,60,90,120}){
  Shield.Start(1,true,8);
  int Last=2;
  for(int Frame=0;Frame<Rate*16;++Frame){
   const float Now=1.f+float(Frame)/Rate;
   const int Hold=Shield.Remaining(Now);
   if(Hold>Last||Shield.Next(Now)<0||Shield.Next(Now)>Span+.0001f)return false;
   if(Shield.Absorb(Now,500,1000,50)<=0)return false;
   Last=Hold;
  }
  if(Last)return false;
 }
 Shield.Start(0,true,8);
 TestTrue(TEXT("Burst kills remain possible"),Shield.Absorb(0,1000,1000,7000)>1000);
 TestTrue(TEXT("First pennant fades on time"),Shield.Remaining(Span)==1);
 TestTrue(TEXT("A late clean response clears only the remaining guard"),Shield.Clear(Span,true)&&Shield.Cracks==1&&!Shield.Clear(Span,true));
 UE_LOG(LogTemp,Display,TEXT("StormWard PASS splits=%d rates=5 calls=1292"),Checked);
 return true;
}
#endif
