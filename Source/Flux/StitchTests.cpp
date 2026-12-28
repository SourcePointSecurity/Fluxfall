#include "ShotCredit.h"
#include "Crossstitch.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxStitchChecks,"Flux.Prism.Crossstitch",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxStitchChecks::RunTest(const FString&)
{
 using namespace Crossstitch;
 auto* P=NewObject<UFluxSave>();
 if(!TestTrue(TEXT("Unmodified disposable starter"),P&&P->Rolls.IsValidIndex(0)))return false;
 for(int Marks:{0,9,10,29,30,69,70,5000}){
  P->Rolls[0].PrecisionXP=Marks;
  TestEqual(TEXT("Unlocks follow existing precision"),Tier(P->PrecisionRank(0)),Marks>=70?2:Marks>=10?1:0);
 }
 FClock T;
 TestTrue(TEXT("Not unlocked"),T.Strike(0,false,true)==EReply::Ignore);
 TestTrue(TEXT("First mark"),T.Strike(1,false,false)==EReply::Prime);
 T.Step(2);T.Step(-3);
 TestTrue(TEXT("Same target refreshes"),T.Primed==5&&T.Strike(1,true,true)==EReply::Refresh&&T.Primed==Span);
 TestTrue(TEXT("Cover reanchors"),T.Strike(1,false,false)==EReply::Refresh);
 T.Step(Span);
 TestTrue(TEXT("Mark expires"),T.Strike(1,false,true)==EReply::Prime);
 TestTrue(TEXT("Novice can slow only"),T.Strike(1,false,true)==EReply::Form&&!T.Guard&&!T.Cut());
 for(int I=0;I<Limit;++I)TestEqual(TEXT("Limited to one slot per crossing"),T.TouchSlot(),I);
 TestTrue(TEXT("Exhausted slow"),T.TouchSlot()<0);
 T.Step(Live);
 TestTrue(TEXT("Cannot bypass recovery on another gun"),T.Strike(10,false,true)==EReply::Ignore);
 T.Step(Recovery-Live);
 T.Strike(3,false,true);T.Strike(3,false,true);
 TestTrue(TEXT("Only one cut"),T.Cut()&&!T.Cut());
 T.Trim();
 TestTrue(TEXT("Blocked field keeps its lock"),T.Lock==Recovery&&!T.Field);
 TestTrue(TEXT("Target policy"),Allowed(false,0,false)&&!Allowed(true,0,false)&&!Allowed(false,1,false)&&!Allowed(false,0,true));
 FVector A(0,0,90),B(500,0,90),Contact,Nearest;
 TestTrue(TEXT("Band"),Fits(A,B)&&!Fits(A,FVector(0,199,90))&&!Fits(A,FVector(0,1301,90))&&!Fits(A,FVector(0,250,256)));
 TestTrue(TEXT("Crossing is not the endpoint"),!Touch(A,B,A,Nearest)&&Touch(A,B,FVector(300,0,90),Nearest));
 TestTrue(TEXT("Bolt swept in 3D"),Intersects(A,B,FVector(250,110,90),FVector(250,-110,90),Contact,Nearest)&&
  !Intersects(A,B,FVector(250,110,150),FVector(250,-110,150),Contact,Nearest));
 FFluxShotCredit Before,After;
 FFluxVectorFire::FRound Round;
 Before.StitchUsed=true;Round.Used=Before;
 static_cast<FFluxShotMarks&>(After)=Round.Used;
 TestTrue(TEXT("Puncture cannot link itself"),After.StitchUsed);
 return true;
}
#endif
