#include "CrownLight.h"
#include "FluxRibbons.h"
#include "Field.h"
#include "Camera/CameraComponent.h"

namespace CrownLight::Surge
{
static double Life(int32 E)
{
    switch(E)
    {
        case 365:case 368:return .19;
        case 367:return .61;
        case 372:case 374:return .129;
        case 375:return .46;
        default:return 0.;
    }
}
static void Write(FFluxPen& Pen,const FFluxPulse& P,double T)
{
    const FVector A=P.A,B=P.B,Up=FVector::UpVector;
    const double R=P.Width,Q=1.-T;
    const FVector Ahead=(B-A).GetSafeNormal(1.e-8,FVector::ForwardVector);
    const FVector Side=(Ahead^Up).GetSafeNormal(1.e-8,FVector::RightVector);
    if(P.Event==365||P.Event==368)
    {
        // The curved foam reaches the clipped left and right edges of the
        // moving wave. Let droplets separate under gravity as the crest passes.
        const bool Back=P.Event==368;
        const int32 Hue=Back?4:1;
        const double S=Back?-1.:1.;
        const double Shift=S*R*14.;
        auto Point=[&](double U)
        {
            const double Roll=FMath::Cos(Shift+U*12.1)*.5+.5;
            const double Peel=Q*(1.-U)*U*4.;
            return A+(B-A)*U+Side*(S*Peel*29.)+Up*(Q*(11.+22.*Roll+21.*Peel)-19.*T);
        };
        for(int J=0;J<19;++J)
        {
            const double U=J/19.;
            const FVector Start=Point(U);
            Pen.Line(Hue,Start,Point((J+1)/19.),Q*(1.21+J%4*.68));
            if(J%2!=0)
            {
                const double N=FMath::Sin(Shift+J*17.);
                const FVector Arc=Start+Up*(6.+T*(94.+N*24.)-74.*T*T)+Side*(S*29.*T);
                Pen.Line(J%4==1?4:1,Arc,Arc+Up*(Q*(9.-N*6.))+Side*(S*9.*Q),1.79*Q,.05);
            }
        }
        return;
    }
    if(P.Event==367)
    {
        // Six twisting filaments separate and fall from the spire. A ring
        // spreads at ankle height, leaving the center open for the target.
        for(int J=0;J<6;++J)
        {
            const double Angle=(J+T*.81)*UE_DOUBLE_PI/3.;
            auto Stream=[&](double U)
            {
                const double Phase=FMath::Clamp(T*1.37-U*.24,0.,1.);
                const FVector Out=FFluxPen::Radial(Angle+Phase*.87);
                return A+(B-A)*(Phase*(1.-Phase)*3.86)+Out*(5.+Phase*R*(.45+.069*J));
            };
            for(int K=0;K<7;++K)Pen.Line(J%2?1:4,Stream(K/7.),Stream((K+1)/7.),Q*(3.9-K*.39),.74);
            const FVector Out=FFluxPen::Radial(Angle)*R*(1.-Q*Q);
            Pen.Arc(1,A+Up*(5.+Q*9.),Out,Up^Out,0.,.81,7,2.8*Q);
        }
        return;
    }
    if(P.Event==375)
    {
        // The moon passes once around the player, then fractures into
        // three chrome-blue crescents. Never paint across the reticle.
        for(int J=0;J<3;++J)
        {
            const double Angle=J*(2.*UE_DOUBLE_PI/3.)+T*4.94;
            const auto Axis=FFluxPen::Radial(Angle),Other=Up^Axis;
            const double Radius=FMath::Min(340.,R)*(.35+.65*(1.-Q*Q));
            const FVector Pivot=A+(B-A)*(.53+.28*T);
            auto Tip=[&](double U)
            {
                return Pivot+(Axis*FMath::Cos(U)+Other*FMath::Sin(U))*(Radius*(.93+.13*U))+Up*(U*23.);
            };
            for(int K=0;K<18;++K)
            {
                const double U=K/15.;
                Pen.Line(J==0?1:3,Tip(U),Tip(U+1./15.),(.3+2.68*U)*Q);
            }
            Pen.Line(1,Tip(1.2),Tip(1.2)-Axis*47.*Q+Up*16.,3.7*Q,.1);
        }
        return;
    }
    // A short stroke per blade flight sample. Bounded even on a full orbit.
    if((A-B).SizeSquared()<.25)return;
    const bool Back=P.Event==374;
    const auto Drift=(Side*.67+Up*(Back?-.66:.66))*(T*19.);
    Pen.Line(Back?1:3,A+Drift,B+Drift*.73,2.5*Q*R,.26);
    Pen.Line(Back?3:1,A-Drift*.64,B-Drift*.48,1.72*Q*R,.14);
}
}
void CrownLight::Cue(AField& F,int32 Event,FVector A,FVector B,float Scale)
{
    if(!FMath::IsFinite(Scale)||A.ContainsNaN()||B.ContainsNaN()||Surge::Life(Event)<=0.)return;
    const double Width=FMath::Clamp(double(Scale),0.,850.);
    // A stride can contribute dozens of trail samples. Reserve six slots
    // for the bigger splashes, threats, companions and parries.
    if((Event==372||Event==374)&&F.Ribbons.Pulses.Num()>=FFluxRibbons::MaxPulses-6)return;
    F.Ribbons.Queue(Surge::Write,Event,0,A,B,Surge::Life(Event),0.,0,Width);
    if(Event==367&&FVector::DistSquared(B,F.Eye->GetComponentLocation())>165.*165.)
        F.Flare((A+B)*.5,FLinearColor(.045f,1.37f,1.96f),219.f,.28f,1,1.42f);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCrownGlowTest,"Flux.Crown.Effects",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FCrownGlowTest::RunTest(const FString&)
{
    FFluxPen Pen;
    bool Valid=true;
    int32 Visible=0,Total=0;
    for(int E:{365,367,368,372,374,375})for(int K=0;K<11;++K)
    for(int Step=0;Step<84;++Step)
    {
        const FVector A(57.,23.,32.);
        const FVector B=A+(E==367||E==375?FVector(0.,0.,K<1?0.:217.):FVector(43.*K,K==1?0.:-44.,.3*K));
        const double W=E==367||E==375?102.+64.*K:E==372||E==374?.71+.029*K:.1*K;
        const FFluxPulse P{CrownLight::Surge::Write,A,B,0.,CrownLight::Surge::Life(E),0.,E,0,0,W};
        Pen.Reset(K==1?A:A-FVector(95.,79.,180.));
        P.Shape(Pen,P,Step/84.);
        ++Total;
        if(Pen.Count>0)++Visible;
        Valid&=P.Duration>0.&&Pen.Count<=84;
        for(const auto& Set:Pen.Ink)
        {
            for(const auto& V:Set.V)Valid&=!V.ContainsNaN()&&(V-Pen.Eye).Size()>30.&&(V-A).Size()<900.;
            for(int32 Index:Set.I)Valid&=Index>=0&&Index<Set.V.Num();
        }
    }
    TestEqual(TEXT("Wave, spire, trail and orbit samples"),Total,5544);
    TestTrue(TEXT("Bounded geometry away from the eye"),Valid&&Visible>4960);
    return true;
}
#endif

