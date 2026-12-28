#include "HelmLight.h"
#include "FluxRibbons.h"
#include "Field.h"
#include "Camera/CameraComponent.h"

namespace HelioLight::Solar
{
static double Life(int32 Event)
{
    switch(Event)
    {
        case 351:return .21;
        case 352:return .35;
        case 353:return .28;
        case 354:return .41;
        case 359:return .37;
        case 361:return .52;
        default:return 0.;
    }
}
static void Write(FFluxPen& Pen,const FFluxPulse& Pulse,double T)
{
    const int32 E=Pulse.Event;
    const double Q=1.-T,Open=1.-Q*Q,W=Pulse.Width;
    const FVector A=Pulse.A,B=Pulse.B,Up=FVector::UpVector;
    const FVector D=(B-A).GetSafeNormal(1.e-8,FVector::ForwardVector);
    const FVector R=(Up^D).GetSafeNormal(1.e-8,FVector::RightVector),U=D^R;
    const double Span=(B-A).Size();
    if(E==351||E==352)
    {
        // Two doors of the sun close over the contact, with six deflected sparks.
        const bool Perfect=E==352;
        const FVector Axis=(Pen.Eye-A).GetSafeNormal(1.e-8,D);
        const FVector Side=(Up^Axis).GetSafeNormal(1.e-8,R),Top=Axis^Side;
        const FVector Pivot=A+(B-A)*(.48*Open);
        const double Radius=6.+Open*(Perfect?32.:17.);
        for(int J=0;J<2;++J)
        {
            const double Angle=UE_DOUBLE_PI*J+.46*Open;
            Pen.Arc(0,Pivot,Side*Radius,Top*Radius,Angle,2.38,10,.87*Q);
            if(Perfect)Pen.Arc(1,Pivot,Side*Radius*.72,Top*Radius*.72,-Angle,2.27,9,.67*Q);
            for(int I=0;I<3;++I)
            {
                const double K=Angle+I*.99+.19;
                const FVector V=Side*FMath::Sin(K)+Top*FMath::Cos(K);
                const FVector P=Pivot+V*(Radius+2.+8.*T*(I+1));
                Pen.Line(Perfect&&I==1?1:0,P,P+V*(3.+17.*Q*W),1.2*Q,.09);
            }
        }
        return;
    }
    if(E==353||E==354)
    {
        // A fast diagonal crescent with a slowly shrinking after-edge.
        // Never place the spine beyond the actual strike plane.
        const double Reach=FMath::Min(Span,1360.),Distance=Reach*(.16+.84*Open);
        const double Spread=FMath::Min(Reach*.54,125.+W*37.)*(.31+.69*Open);
        const FVector Tilt=R*.9165+U*.40;
        const FVector Gap=U*.9165-R*.40;
        const double Bow=FMath::Min(106.,Distance*.34);
        for(int L=0;L<(E==354?3:2);++L)
        {
            const int32 H=L==0?0:L==1?2:1;
            auto Spot=[&](double V)
            {
                const double Wave=L==2?.09*FMath::Cos(V*9.+T*5.):0.;
                return A+D*(Distance-Bow*(V*V+.22*L))+Tilt*(Spread*V)+Gap*(Spread*(L*.066+Wave));
            };
            for(int J=0;J<26;++J)
            {
                const double V=J/13.-1.;
                const double Thickness=(L==0?2.6:1.52)*W*Q*(1.08-.81*V*V);
                if(L==2&&J%5==2)continue;
                Pen.Line(H,Spot(V),Spot(V+1./13.),Thickness,.94);
                if(!L&&J%3==2)
                {
                    auto P=Spot(V);
                    Pen.Line(0,P,P-D*Bow*.82*Q+Gap*(8.*Q),1.58*Q,.1);
                }
            }
        }
        return;
    }
    if(E==359)
    {
        // Travel between the two anchors and roll out to both lane edges.
        for(int J=0;J<2;++J)
        {
            const double Sign=J?-1.:1.;
            auto Edge=[&](double H)
            {
                const double Z=5.6*FMath::Sin(H*11.-T*11.)*(1.-H*H);
                return A+(B-A)*(.5+.5*H)+R*(Sign*Open*W*190.)+Up*(-99.+Z);
            };
            for(int K=0;K<18;++K)
                Pen.Line(4,Edge(K/9.-1.),Edge((K+1)/9.-1.),2.45*Q,1.);
            Pen.Line(1,Edge(-1.),Edge(-1.)+Up*(84.*Q),2.*Q,.11);
            Pen.Line(1,Edge(1.),Edge(1.)+Up*(84.*Q),2.*Q,.11);
        }
        for(int J=0;J<16;++J)
        {
            const double A0=J/16.,A1=(J+1)/16.;
            auto Mid=[&](double V)
            {
                return A+(B-A)*V+Up*(23.*Q*FMath::Sin(19.*V-T*10.)-18.*T);
            };
            Pen.Line(J%2?1:4,Mid(A0),Mid(A1),1.61*Q);
        }
        return;
    }
    // The gate crossing draws two rising, broken helixes below the sightline.
    for(int J=0;J<4;++J)
    {
        const double Phase=UE_DOUBLE_PI*.5*J;
        auto Spot=[&](double V)
        {
            return A+Up*(-81.+T*120.+V*31.)+FFluxPen::Radial(Phase+T*2.68+V*1.18)*(54.+V*12.+T*45.);
        };
        for(int I=0;I<10;++I)Pen.Line(J%2?1:4,Spot(I*.1),Spot(I*.1+.1),Q*(.4+I*.17));
        const auto Tip=Spot(1.);
        Pen.Line(4,Tip,Tip+Up*Q*29.,Q*1.85,.06);
    }
}
}
void HelioLight::Cue(AField& F,int32 Event,FVector A,FVector B,float Scale)
{
    if(A.ContainsNaN()||B.ContainsNaN()||!FMath::IsFinite(Scale)||Solar::Life(Event)<=0.)return;
    const double W=FMath::Clamp(double(Scale),.18,2.6);
    F.Ribbons.Queue(Solar::Write,Event,0,A,B,Solar::Life(Event),0.,0,W);
    if(Event==359&&FVector::DistSquared((A+B)*.5,F.Eye->GetComponentLocation())>165.*165.)
        F.Flare((A+B)*.5,FLinearColor(.09f,1.63f,1.17f),190.f,.19f,1,1.13f);
    if(Event==354&&FVector::DistSquared(B,A)>185.*185.)
        F.Flare(B,FLinearColor(2.f,1.1f,.06f),231.f,.19f,1,1.29f);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSolarLightsTest,"Flux.Solstice.Effects",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FSolarLightsTest::RunTest(const FString&)
{
    FFluxPen Pen;
    bool Valid=true;
    int32 Drawn=0,Total=0;
    for(int32 E:{351,352,353,354,359,361})for(int32 J=0;J<9;++J)
    for(int32 Step=0;Step<75;++Step)
    {
        const FVector A(37.,51.,101.),B=A+FVector(J<3?0.:J*146.,J<3?0.:38.*J,J<2?0.:137.);
        Pen.Reset(J==1?A:A-FVector(259.,0.,0.));
        const double T=Step/75.;
        const FFluxPulse P{HelioLight::Solar::Write,A,B,0.,HelioLight::Solar::Life(E),0.,E,0,0,.34+.28*J};
        P.Shape(Pen,P,T);
        ++Total;
        if(Pen.Count)++Drawn;
        Valid&=Pen.Count<95&&P.Duration>0.;
        for(const auto& Set:Pen.Ink)
        {
            for(const auto& V:Set.V)Valid&=!V.ContainsNaN()&&(V-Pen.Eye).Size()>30.&&(A-V).Size()<1700.;
            for(int32 Index:Set.I)Valid&=Index>=0&&Index<Set.V.Num();
        }
    }
    TestEqual(TEXT("Incidence, close and vertical samples"),Total,4050);
    TestTrue(TEXT("Armor, gate and slash remain bounded"),Drawn>3100&&Valid);
    return true;
}
#endif

