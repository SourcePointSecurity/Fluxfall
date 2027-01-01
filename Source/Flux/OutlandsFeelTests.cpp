#if !defined(FLUX_OUTLANDS_FEEL_PROBE)
#include "CoreMinimal.h"
#endif

#if defined(FLUX_OUTLANDS_FEEL_PROBE) || WITH_DEV_AUTOMATION_TESTS
#include "OutlandsFeel.h"
#include "OutlandsRival.h"
#include "FocusRules.h"
#include "CombatGauges.h"
#include <algorithm>

namespace Outland::Response
{
struct FMetrics
{
    int Checks=0,Failures=0;
    double HighestSpeed=0,PeakRangeShift=0,SlowestShoulder=0,FastestShoulder=1;
    double MaxTurnError=0,FullTravel=0,AimedTravel=0;
    void Require(bool OK){++Checks;Failures+=int(!OK);}
    void Test(int Rate)
    {
        const double Dt=1./Rate;
        double Side=1.,Arm=.16,Inverse=1./4200.;
        float Stance=0;
        bool Settled=false;
        for(int Frame=1;Frame<=Rate;++Frame)
        {
            const double Previous=Side,Before=Arm,Last=Inverse;
            Side=Feel::Shoulder(Side,true,Dt);
            Stance=Feel::Duck(Stance,true,Dt);
            Arm=Feel::Reach(Arm,1.,Dt);
            Inverse=Feel::Guide(Inverse,480.,Dt);
            Require(Side>=-1.&&Side<=Previous&&Stance<=1.f&&Stance>=0.f);
            Require(Feel::Shoulder(Previous,true,0.)==Previous);
            Require(std::abs(Side-Previous)<=14.29*Dt);
            Require(std::abs(Side*Side-Previous*Previous)<=14.29*Dt);
            if(Previous<.99999&&Side>-.99999)Require(std::abs(Feel::Shoulder(Side,false,Dt)-Previous)<1.e-6);
            if(Frame==1)Require(1.-Side<.26);
            Require(Arm>=Before&&Arm<=1.&&Inverse>=Last&&Inverse<=1./480.);
            if(!Settled&&Side<=-.9)
            {
                const double Time=Frame*Dt;
                SlowestShoulder=std::max(SlowestShoulder,Time);
                FastestShoulder=std::min(FastestShoulder,Time);
                Require(Time>=.18&&Time<=.24);
                Settled=true;
            }
            auto Yaw=[](double Inv){return std::atan(76.*Inv/(1.+299.*Inv))*57.295779513;};
            const double Step=(Yaw(Inverse)-Yaw(Last))/Dt;
            HighestSpeed=std::max(HighestSpeed,Step);
            PeakRangeShift=std::max(PeakRangeShift,Yaw(Inverse)-Yaw(Last));
            Require(Step>=0.&&Step<120.);
            if(Frame==Rate/2)
            {
                Require(Arm>.996&&Stance>.999f&&Side<-.999);
                Require(Feel::Reach(Arm,0.,Dt)==0.&&Feel::Reach(Arm,.32,Dt)==.32);
            }
        }
        Require(Settled&&Feel::Guide(0.,100.,Dt)==1./480.);
        Require(!Feel::HideRig(false,61.,100.)&&Feel::HideRig(true,61.,100.)&&
            Feel::HideRig(false,28.,95.)&&!Feel::HideRig(true,89.,98.));
        Feel::FRelease Motion;
        Require(!Motion.Leave(.64,0.,Dt,false));
        Require(!Motion.Leave(.11,0.,Dt,false));
        Require(Motion.Leave(.96,0.,Dt,false));
        Motion.Reset();
        int Exit=0;
        for(int I=1;I<=Rate/2;++I)if(Motion.Leave(.58,0.,Dt,false)){Exit=I;break;}
        Require(Exit*Dt>=.07&&Exit*Dt<=.07+Dt+.00001);
        Motion.Observe(true,true);
        for(int I=0;I<Rate;++I)
        {
            Motion.Observe(false,false);
            Require(!Motion.Leave(1.,1.,Dt,false));
        }
        Motion.Observe(false,true);
        Require(!Motion.Fenced&&!Motion.Leave(0.,0.,Dt,false)&&Motion.Leave(.93,0.,Dt,false));

        // Dispatch exactly the stick curves used in the FPS and shoulder
        // paths. Compare integrated degrees, including the first partial frame.
        for(int Profile=-1;Profile<=3;++Profile)
        {
            FluxPad::FConfig C;
            C.V[FluxPad::Mode]=Profile<0?0.f:1.f;
            C.V[FluxPad::Curve]=float(Profile<0?0:Profile);
            for(double Input:{.03,.12,.14,.25,.48,.77,1.})
            {
                const FluxPad::FPair Raw{Input,0.};
                const auto Target=FluxPad::Map(C,true,Raw,FluxPad::ClassicPair(Raw,.13,true));
                FluxPad::FPair Stick{};
                double Distance=0.;
                for(int I=0;I<Rate/2;++I)
                {
                    auto Sample=FocusPad::Turn(Stick,Target,Dt,C.Radial());
                    if(Profile==FluxPad::Quick)Sample={Target,Target};
                    Distance+=Sample.Mean.X*225.*Dt;
                    Stick=Sample.End;
                }
                const double Spring=Profile<0?1./(1./32.-1./60.):44.;
                const double Lag=Profile==FluxPad::Quick?0.:(1.-std::exp(-.5*Spring))/Spring;
                const double Want=Target.X*225.*(.5-Lag);
                MaxTurnError=std::max(MaxTurnError,std::abs(Distance-Want));
                Require(std::abs(Distance-Want)<.00001);
                Require(Input>.13?Distance>0.:Distance==0.);
                const auto Release=FocusPad::Turn(Stick,{},Dt,C.Radial());
                Require(Release.Mean.Radius()==0.&&Release.End.Radius()==0.);
                if(Profile==FluxPad::Balanced&&Input==1.)
                {
                    FullTravel=Distance;
                    AimedTravel=Distance*FluxPad::SightMultiplier(C,1.);
                    Require(FullTravel>107.3&&FullTravel<107.5&&AimedTravel>51.4&&AimedTravel<51.6);
                }
            }
        }
        for(int Site=0;Site<Sites;++Site)
        {
            FRaceClock Cargo;
            Cargo.Start(Risk(Site),Neighbors(Site,All));
            const float Time=Cargo.Remaining;
            Cargo.Block();Cargo.Block();
            Require(Cargo.Interrupt()&&!Cargo.Interrupt());
            for(int I=0;I<Rate*3;++I)Require(!Cargo.Tick(float(Dt)));
            Require(Cargo.Remaining==Time);
            for(int I=0;I<Rate;++I)Cargo.Tick(float(Dt));
            Require(Cargo.Jammed==0.f&&std::abs(Cargo.Remaining-Time+.5f)<.001f);
            Require(Cargo.Tick(Time));
            Cargo.Stop(false);
            Require(!Cargo.Running&&Cargo.Cool==14.f);
        }
    }
};
static FMetrics Measure()
{
    FMetrics Results;
    for(int Rate:{20,24,30,60,90,120,144})Results.Test(Rate);
    for(int From=0;From<Sites;++From)for(int To=0;To<Sites;++To)
    {
        const FTrip Trip=Itinerary(From,To);
        Results.Require(Trip.Legs==Distance(From,To)&&Pop(Trip.Trail)==Trip.Legs+1);
        Results.Require(Has(Trip.Trail,From)&&Has(Trip.Trail,To));
        Results.Require((Trip.Transfer>=0)==(From/Shore!=To/Shore));
        int At=From;
        for(int Step=0;Step<Trip.Legs;++Step)
        {
            const int Way=Toward(At,To);
            Results.Require(Has(Trip.Trail,At)&&(!Ferry(At,Way)||Trip.Transfer==At));
            At=Neighbor(At,Way);
        }
        Results.Require(At==To);
    }
    Results.Require(Itinerary(-1,Home).Trail==0&&Itinerary(Home,Sites).Transfer<0);
    for(int Capacity=1;Capacity<=256;++Capacity)
    {
        for(int Rounds=0;Rounds<=Capacity;++Rounds)
        {
            const auto Clip=CombatGauges::Weapon(Rounds,Capacity,0.f,1.5f);
            using EReserve=CombatGauges::EReserve;
            Results.Require(Clip.State==(Rounds==0?EReserve::Empty:Rounds<=Capacity/5?EReserve::Low:EReserve::Loaded));
            Results.Require(Clip.Notch<=.2f&&Clip.Fill>=0.f&&Clip.Fill<=1.f&&Clip.Tenths==0);
        }
        const auto Reload=CombatGauges::Weapon(0,Capacity,.64f,1.6f);
        Results.Require(Reload.State==CombatGauges::EReserve::Cycling&&Reload.Tenths==7&&
            Reload.Notch==0.f&&std::abs(Reload.Fill-.6f)<.0001f);
    }
    for(bool Reduced:{true,false})for(int Frame=0;Frame<=100;++Frame)
    {
        const auto V=CombatGauges::Vitals(28,100,4,49,30,Frame*.01f,Reduced);
        Results.Require(V.Critical&&V.Health+V.Damage<=.49001f&&V.Barrier+V.Absorbed<=.30001f);
        Results.Require(Frame<85||V.Damage+V.Absorbed==0.f);
        const auto Full=CombatGauges::Vitals(99,100,89,49,30,Frame*.01f,Reduced);
        Results.Require(!Full.Critical&&Full.Damage+Full.Absorbed==0.f);
    }
    return Results;
}
}

#if defined(FLUX_OUTLANDS_FEEL_PROBE)
#include <cstdio>
int main()
{
    const auto R=Outland::Response::Measure();
    std::printf("Outlands response %s    checks=%d failed=%d   20/24/30/60/90/120/144 Hz\n"
                "Shoulder 95 percent %.3f..%.3fs   peak focus step %.2f deg (%.1f deg/s)\n"
                "Default radial half-second yaw %.2f hip / %.2f ADS   worst integral error %.8f deg\n",
        R.Failures?"FAIL":"PASS",R.Checks,R.Failures,R.FastestShoulder,R.SlowestShoulder,R.PeakRangeShift,
        R.HighestSpeed,R.FullTravel,R.AimedTravel,R.MaxTurnError);
    return R.Failures?1:0;
}
#else
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxOutlandsComfort,"Flux.Outlands.ControllerResponse",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxOutlandsComfort::RunTest(const FString&)
{
    const auto R=Outland::Response::Measure();
    AddInfo(FString::Printf(TEXT("%d samples, 95%% shoulder %.3f..%.3f s, largest convergence step %.2f degrees, turn error %.8f"),
        R.Checks,R.FastestShoulder,R.SlowestShoulder,R.PeakRangeShift,R.MaxTurnError));
    TestEqual(TEXT("Camera motion, stick integral, disconnect fence and cover counters"),R.Failures,0);
    return !HasAnyErrors();
}
#endif
#endif
