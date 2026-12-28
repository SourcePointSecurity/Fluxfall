#pragma once
// Deliberately separate probe decisions from gameplay. This header is also
// compiled by the stand-alone replay against the real turn filter and deck.
#include "RedoubtWave.h"
#include "FocusRules.h"
namespace LastStand
{
inline double Clamp(double V,double Min,double Max){return V<Min?Min:V>Max?Max:V;}
inline int Item(int Core,const int* Rank,int Wave,int Length)
{
    if(Core<=68||((Wave%6==0||Wave==Length)&&Core<=85))return 3;
    if(!Rank[0])return 0;
    if(!Rank[1])return 1;
    if(!Rank[2])return 2;
    if(Core<=81)return 3;
    if(Rank[0]<3)return 0;
    if(Rank[1]<3)return 1;
    if(Rank[2]<3)return 2;
    return Core<100?3:-1;
}
inline double Weight(int Role,double Distance,double Center,double Dot,double Active,
    double Remaining,bool Decoy,bool Same,bool Wind)
{
    // Distances approximate time-to-threat. Keep one target across small
    // changes of bearing rather than flipping between two nearby raiders.
    double Score=Distance*.00051+.68*(1.-Dot)-(Same?.83:0.);
    if(Role==RedoubtWave::Commander)Score-=Wind?.98:.35;
    if(Role==RedoubtWave::Carrier)Score-=.84;
    if(Distance<550.)Score-=1.65;
    if(Active>0&&!Decoy)Score-=4.8+Clamp(2.-Remaining,0.,2.);
    if(Role!=RedoubtWave::Pressure&&Role!=RedoubtWave::Commander&&Center<1520.)Score-=1.7;
    return Score;
}
inline double Engine(double Value,double Dead)
{
    const double V=Clamp((std::abs(Value)-Dead)/(1.-Dead),0.,1.);
    return Value>=0.?V:-V;
}
inline double Shape(double V,double Zone)
{
    const double W=Engine(V,Zone);return W*(.52+.48*std::abs(W));
}
inline double TargetLead(double Degrees,double Dt)
{
    return Clamp(Degrees*.05/Dt,-6.,6.);
}
struct FServo
{
    double Dead=.25,Last=0.;
    void Observe(double Raw)
    {
        // Infer only the engine's axis threshold. The normal in-game curve,
        // smooth turn, recoil and assist all remain active.
        if(std::abs(Last)>.39&&std::abs(Last)<.95&&Raw*Last>.001&&std::abs(Raw)<.98){
            const double Estimate=(std::abs(Last)-std::abs(Raw))/(1.-std::abs(Raw));
            if(Estimate>=-.01&&Estimate<=.39)Dead=.6*Dead+.4*Clamp(Estimate,0.,.39);
        }
    }
    double Input(double Delta,double Pending,double Prev,double Velocity,double Dt,double Zone)
    {
        Observe(Pending);
        // InputKey analog events are consumed at the next input update.
        const auto Lead=FocusPad::Turn({Prev,0.},{Shape(Pending,Zone),0.},Dt,false);
        const double Left=Delta-Lead.Mean.X*Velocity*Dt;
        if(std::abs(Left)<.045)return Last=0.;
        const double Goal=Clamp(std::abs(Left)/(Velocity*(.055+.34*Dt)),0.,1.);
        const double Bend=(std::sqrt(.52*.52+1.92*Goal)-.52)/.96;
        const double Value=Dead+(1.-Dead)*(Zone+(1.-Zone)*Bend);
        return Last=Left>0.?Value:-Value;
    }
};
}
