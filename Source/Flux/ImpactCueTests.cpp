#include "ImpactCue.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxImpactBearingTest,"Flux.Highwater.IncomingFire",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxImpactBearingTest::RunTest(const FString&)
{
    using namespace ImpactCue;
    FReport Hit;
    const FAttack Bolt{EKind::Bolt,FVector(0,23,11)};
    Hit.Record(Bolt,false,40,31,0,false);
    TestTrue(TEXT("Impact stores travel without following the attacker"),Hit.Toward.Equals(FVector::RightVector)&&
        Hit.Lost==9&&Hit.Blocked==0&&!Hit.ShieldOnly&&!Hit.Lethal);
    TestTrue(TEXT("Brief lifetime and no future event"),Hit.Visible(0)&&Hit.Visible(.839f)&&!Hit.Visible(.84f)&&!Hit.Visible(-.01f));
    TestTrue(TEXT("Bearing follows player yaw"),Hit.Bearing(0).Equals({1,0},.001)&&Hit.Bearing(90).Equals({0,-1},.001)&&
        Hit.Bearing(-90).Equals({0,1},.001)&&Hit.Bearing(540).Equals({-1,0},.001));
    Hit.Record({EKind::Blast,FVector(0,0,20)},true,40,19,10,false);
    TestTrue(TEXT("Directly overhead has no invented bearing"),!Hit.Visible(0)&&Hit.Blocked==10&&Hit.Lost==21&&Hit.Boss);
    Hit.Record(Bolt,false,40,40,12,false);
    TestTrue(TEXT("Shield-only impact"),Hit.ShieldOnly&&Hit.Visible(0)&&Hit.Blocked==12&&Hit.Lost==0);
    Hit.Record(Bolt,false,32,32,0,false);
    TestTrue(TEXT("No stale direction on zero damage"),!Hit.Visible(0)&&Hit.Kind==EKind::Other&&!Hit.ShieldOnly);
    Hit.Record(Bolt,true,9,-700,2,false);
    TestTrue(TEXT("Death hides arc and reports actual loss"),!Hit.Visible(0)&&Hit.Lethal&&Hit.Lost==9&&Hit.Blocked==2);
    Hit.Record(Bolt,true,91,4,2,true);
    TestTrue(TEXT("Last Stand cue is independent of defeat"),Hit.Visible(0)&&!Hit.Lethal&&Hit.Protected);
    for(int I=0;I<=int(EKind::Fall);++I)
    {
        Hit.Kind=EKind(I);
        TestTrue(TEXT("Every event has a short caption"),FCString::Strlen(Hit.Cause())>1&&FCString::Strlen(Hit.Advice())<52);
    }
    // Test geometry, opacity, player rotation and exact stroke count, including
    // the dark outline. The reticle and rear alert need their own clear lanes.
    int Cases=0;
    for(int Yaw=0;Yaw<360;++Yaw)
    for(int Flags=0;Flags<8;++Flags)
    for(float Time:{0.f,.42f,.70f,.839f})
    {
        const bool Shield=!!(Flags&1),Boss=!!(Flags&2),Quiet=!!(Flags&4);
        Hit.Record(Bolt,Boss,90,Shield?90:52,Shield?36:0,false);
        const auto View=FRotator(0,Yaw,0);
        const FVector2D Expected(Bolt.Toward|View.RotateVector(FVector::RightVector),-(Bolt.Toward|View.Vector()));
        int Count=0;
        bool Valid=Expected.GetSafeNormal().Equals(Hit.Bearing(Yaw),.0001);
        Draw(Hit,Time,Yaw,Quiet,[&](FVector2D A,FVector2D B,FLinearColor Tint,float Width)
        {
            ++Count;
            Valid&=Tint.A>0&&Tint.A<=1&&Width>=1&&Width<=8&&FVector2D::Distance(A,B)>.1;
            for(const auto& V:{A,B})
                Valid&=!V.ContainsNaN()&&V.Size()-Width*.5>49&&V.Size()+Width*.5<70&&(V|Hit.Bearing(Yaw))>50.;
        });
        const int ExpectedCount=Boss?24:20;
        if(!Valid||Count!=ExpectedCount)
        {
            AddError(FString::Printf(TEXT("Arc geometry yaw=%d flags=%d time=%.3f lines=%d"),Yaw,Flags,Time,Count));
            return false;
        }
        ++Cases;
    }
    return TestEqual(TEXT("Two HUD sizes, shield and boss states across every heading"),Cases,11520);
}
#endif
