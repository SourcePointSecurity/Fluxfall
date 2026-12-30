#include "LensStroke.h"
#include "LensAssembly.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

namespace FluxGlass
{
static bool Magnification()
{
    using namespace FluxOptics;
    for(int Rate:{20,24,30,60,90,120,144,240})
    for(int Scope=Factory;Scope<=Sniper;++Scope)
    for(int Group=0;Group<3;++Group)
    for(double ZoomDegrees:{17.,22.,26.,34.,43.,48.,52.})
    {
        FPower Ring;
        for(int Pass=0;Pass<3;++Pass)
        {
            for(int I=0;I<=Rate;++I)
            {
                Ring.Step(1./Rate,true,true,I==0&&Pass!=0,false,false);
                const double A=Pass?1.:double(I)/Rate;
                const auto V=Zoom(Scope,Group,ZoomDegrees,A,Ring);
                const double Ratio=Apparent(V.Angle);
                if(!std::isfinite(Ratio)||Ratio<.99999||Ratio>8.00001||V.Angle<15.||
                   std::abs(Ratio*V.Gain-Apparent(94.-A*ZoomDegrees))>.00001)return false;
                if(I==Rate)
                {
                    const double Expected=Scope?(Pass==1?Objective(Scope).High:Objective(Scope).Low):
                        Power(94.-ZoomDegrees)*(Pass==1?Booster(Group):1.);
                    if(std::abs(Ratio-Expected)>.00001)return false;
                }
            }
        }
    }
    return true;
}
static bool Patterns()
{
    if(Safe(-1)||Safe(9)||Safe(99)||!Design(-1,19,-7).Default)return false;
    int N=0;
    for(int S=0;S<9;++S)for(int R=0;R<9;++R)for(int T=0;T<9;++T)
    {
        const auto Style=Design(S,R,T);
        if(Style.Profile!=S||Style.Pattern!=(R?R:S)||Style.Ink!=(T?T:Objective(S).Ink))return false;
        if(Style.Default!=(!S&&!R&&!T))return false;
        ++N;
        for(double U:{.5,.75,1.,1.5,2.5,3.})
        for(double Aperture:{3.,7.,12.,23.,40.,175.})
        {
            const double Max=U*Aperture;
            bool Legal=true;
            int Lines=0;
            const int Shape=Style.Pattern?Style.Pattern:Scout;
            Stroke(Shape,Max,U,724.*U*Objective(S).High,1.,
                [&](double X,double Y,double A,double B,double Width)
                {
                    if(!std::isfinite(X+Y+A+B)||X*X+Y*Y>Max*Max+.0001||
                        A*A+B*B>Max*Max+.0001||Width<=0.||Width>3.)Legal=false;
                    ++Lines;
                });
            if(!Legal||(Lines==0)!=(Shape==Pinpoint)||Lines>54)return false;
        }
    }
    return N==729;
}
static bool PanelClearance()
{
    for(double PixelUnit:{.5,.75,1.,1.25,1.5,2.,3.})
    for(double Half:{640.,720.,840.})
    for(double Width:{128.,137.,147.,180.,196.})
    {
        FCallout Previous{};
        for(int R=0;R<600;++R)
        {
            const auto P=Readout(Half*PixelUnit,R*PixelUnit,PixelUnit,Width*PixelUnit);
            if(P.X<Previous.X||P.Y<Previous.Y||P.X<(116.-.01)*PixelUnit||
               P.X>(Half-Width-23.99)*PixelUnit||P.Y<105.99*PixelUnit||P.Y>138.01*PixelUnit||
               (R>116&&P.X<FluxOptics::Limit(R,0.,226.)*PixelUnit))return false;
            Previous=P;
        }
    }
    int Sliders=0,Wheels=0;
    for(const auto& Part:Assemblies){
        if(!WellFormed(Part))return false;
        if(Part.Travel<0.)++Wheels;else ++Sliders;
    }
    return Sliders==3&&Wheels==5;
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxLensMatrix,"Flux.Journey.Glass",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxLensMatrix::RunTest(const FString&)
{
    TestTrue(TEXT("Matched turning through all 8 selectable powers and receiver optics"),FluxGlass::Magnification());
    TestTrue(TEXT("729 independent combinations and bounded strokes"),FluxGlass::Patterns());
    TestTrue(TEXT("Power indicators and range labels clear the reticle and screen edge"),FluxGlass::PanelClearance());
    return true;
}
#endif
