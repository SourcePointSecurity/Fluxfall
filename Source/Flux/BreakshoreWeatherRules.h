#pragma once
#include <cmath>
#include <cstdint>

// All atmospheric sampling is a function of elapsed simulation time. No
// render-frame counters, audio readiness or combat random streams are inputs.
namespace BreakshoreSky
{
enum EFront : int { Sunshower=0,Cinders=1,PolarNight=2,Storm=3 };
constexpr double Unit(double V){return V<0.?0.:V>1.?1.:V;}
constexpr double Ease(double V){return Unit(V)*Unit(V)*(3.-2.*Unit(V));}
constexpr uint32_t Mix(uint32_t N){
    N^=N>>16;N*=0x7feb352du;N^=N>>15;N*=0x846ca68bu;
    return N^(N>>16);
}
struct FReading
{
    int Cycle=0;
    float Cover=0,Wind=1,Mist=1,Lux=1,Glow=0,Arc=0,Travel=0,Thunder=-1;
};
struct FForecast
{
    int Kind=0;
    uint32_t Key=0;
    double Interval=0.,Offset=0.,Weight=0.;
    void Set(uint32_t Seed,int District,int Zone,int Mood,int Coast){
        Kind=Coast==2?Storm:Zone<0||Zone>3?Sunshower:Zone;
        Key=Mix(Seed^uint32_t(District)*0x868a8107u^0xd93561fbu);
        Interval=23.+double(Key%100u)*.11+(Kind==PolarNight?4.:0.);
        Offset=double((Key>>8)%37u)*.1;
        Weight=(Mood==2?1.:Mood==1?.77:.63)*(Coast==1?.81:1.);
    }
    FReading Sample(double Time,double Lamp)const{
        FReading R;
        if(!(Time>=0.&&Time<1.e8&&Interval>0.&&Lamp>=0.))return R;
        const double Now=Time+Offset;
        R.Cycle=int(Now/Interval);
        const double Local=Now-Interval*R.Cycle;
        const double U=Local/Interval;
        const unsigned Shape=Mix(Key+uint32_t(R.Cycle)*0xf89178bdu);
        const double Center=.412+.0017*((Shape>>3)%97u);
        // A cool, moving cloud bank builds before the far-sky event and
        // lingers past its echo. Near-camera air stays comparatively clear.
        const double Cloud=Weight*Ease((U-.043)/.326)*Ease((.981-U)/.338);
        const double T=Local-Center*Interval;
        const double Length=Kind==Storm?1.64:Kind==Cinders?3.16:Kind==PolarNight?5.6:3.56;
        const double P=Unit(T/Length);
        const double Light=Ease(P/(Kind==Storm?.19:.33))*Ease((1.-P)/.68);
        const double Air=Kind==Storm?.148:Kind==PolarNight?.062:.098;
        R.Travel=float(P);
        R.Arc=float(Light*Unit(Lamp));
        R.Cover=float(Cloud);
        R.Wind=float(1.+Cloud*(.31+.065*std::sin(2.*T)));
        R.Mist=float(1.+Cloud*(Kind==Storm?.31:Kind==PolarNight?.26:.16));
        R.Glow=float(Light*Weight*Unit(Lamp));
        R.Lux=float(1.-Cloud*Air+R.Glow*(Kind==Storm?.167:.079));
        // Follow the flash after a perceptible, deterministic acoustic delay.
        R.Thunder=float(T-(Kind==Storm?1.06:.38)-.11*double((Shape>>14)%7u));
        return R;
    }
};
}
