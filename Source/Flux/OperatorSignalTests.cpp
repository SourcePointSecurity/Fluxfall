#include "OperatorSignals.h"
#include "OperatorWakeRules.h"
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Hero.h"
#include "OperatorShapes.h"
#include "OperatorFollow.h"
#include "PathTree.h"
#include "WardrobeRules.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSignalCrew,"Flux.Operators48.SignalCrew",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxSignalCrew::RunTest(const FString&)
{
    namespace R=OperatorRules;
    namespace D=SignalCrew;
    constexpr int32 Legacy=48;
    static_assert(Crew::Aris==Legacy&&Crew::Yara==59&&R::Last==Crew::Yara);
    int32 Errors=0;
    TSet<int32> Effects;
    for(int32 H=Legacy;H<=R::Last;++H)
    {
        for(int32 Phase=0;Phase<3;++Phase)Effects.Add(R::Sound(H,Phase));
        for(int32 Rank=0;Rank<=2;++Rank)for(int32 Mode=0;Mode<3;++Mode)
        {
            Crew::FCast K;
            K.Hero=H;K.Mode=Mode;
            for(int32& V:K.Ranks)V=Rank;
            R::Tune(K);
            Errors+=int32(K.Shots<2||K.Shots>R::MaxPulses||K.Capacity>R::MaxCatches||
                K.Targets<1||K.Targets>R::MaxTargets||K.Range<=0||K.Duration<=0||
                K.Radius<=0||R::Damage(K,20)<=0||R::BossCeiling(K,1000)*K.Shots>38.01f);
            Errors+=int32(R::Due(K,0.f)>0||R::Due(K,K.Duration+10.f)!=K.Shots);
            for(int32 Beat=0;Beat<K.Shots;++Beat)
            {
                const float Time=R::At(H).Charge+K.Interval*Beat;
                Errors+=int32(R::Due(K,Time-.002f)!=Beat||R::Due(K,Time+.001f)!=Beat+1);
                Errors+=int32(OperatorShapes::LastBonus(K,Beat,true,true)<=0);
            }
        }
    }
    TestEqual(TEXT("Three independent machine sounds per pilot"),Effects.Num(),36);
    TestEqual(TEXT("Bounded targets, boss damage, cue windows and simulation catch-up"),Errors,0);
    for(int32 I=1;I<=256;++I)
    {
        const double T=I/256.,Before=(I-1)/256.;
        Errors+=int32(D::Spiral(T)>D::Spiral(Before)||D::Cage(T)>D::Cage(Before)||
            D::FanWidth(T)<D::FanWidth(Before)||D::Drum(T)<D::Drum(Before)||
            D::Convoy(T)+1.e-12<D::Convoy(Before)||D::Convoy(T)>1.000001||
            FMath::Abs(D::BellLeg(T)-D::BellLeg(1.-T))>.00001||
            FMath::Abs(D::BellSide(T)+D::BellSide(1.-T))>.00001);
    }
    TestEqual(TEXT("Monotonic movement and counterweight return"),Errors,0);
    int32 Obstructions=0;
    for(int32 A=-900;A<=2900;A+=29)for(int32 B=-700;B<=3100;B+=37)
    {
        const auto Standard=D::Stroke(A,B,4.5,true);
        const auto Quiet=D::Stroke(A,B,4.5,false);
        const bool Forward=A>142||B>142||(A==142&&B==142);
        Obstructions+=int32(Standard.Visible()!=Forward||Standard.Visible()!=Quiet.Visible());
        if(!Standard.Visible())continue;
        const double Near=FMath::Min(A+(B-A)*Standard.First,A+(B-A)*Standard.Last);
        Obstructions+=int32(Near<141.9999||Quiet.Thickness>Standard.Thickness||
            Standard.Thickness>.010001*Near||Quiet.Thickness>.005201*Near||
            Standard.First<0.||Standard.Last>1.);
    }
    TestEqual(TEXT("Additive trails stay beyond the near field in both directions and low flash"),Obstructions,0);
    int32 Occluded=0;
    for(int32 X=-24;X<=24;++X)
        for(int32 Y=-24;Y<=24;++Y)
        {
            const double A=X*.011,B=Y*.011;
            const auto Gap=D::Wake::Sight(A,.017,B,-.009);
            for(int32 K=0;K<=60;++K)
            {
                const double U=K/60.;
                const double World=D::Wake::Along(U,180.,2100.);
                const double Projected=World*2100./((1.-World)*180.+World*2100.);
                Occluded+=int32(FMath::Abs(Projected-U)>.00001);
                if(Gap.Split()&&U>=Gap.Left&&U<=Gap.Right)continue;
                const double Gap2=FMath::Square(FMath::Lerp(A,B,U))+FMath::Square(.017-.026*U);
                Occluded+=int32(Gap2+1.e-10<D::Wake::Radius*D::Wake::Radius);
            }
        }
    TestEqual(TEXT("Perspective-correct strokes leave a clear sight aperture at every depth"),Occluded,0);
    TestTrue(TEXT("Retained gesture releases smoothly at the last pulse"),
        D::Wake::DisplayPose(.4f,1.f)==.4f&&D::Wake::DisplayPose(0.f,.1f)==.1f&&
        D::Wake::DisplayPose(0.f,0.f)==0.f);
    return true;
}
#endif
