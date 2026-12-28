#pragma once
#include <algorithm>
#include <cmath>

// Fixed numbers of pods and charges regardless of elite stats, frame rate or party size.
// These portable rules are shared with the independent control and intercept replay.
namespace GlassGarden
{
    constexpr int MaxPods=5;
    constexpr float Trigger=.30f;
    constexpr float Cool=.21f;
    constexpr float Arm=.20f;
    constexpr float Exhale=.23f;
    constexpr float EchoDelay=.42f;
    constexpr int FocusThorn=6, FocusLens=7;

    constexpr float Clip(float V,float Hi){return V<0?0:V>Hi?Hi:V;}
    constexpr float Spread(int N,int Index){return (Index-.5f*(N-1))*240.f;}
    // A forward hedge aims its midpoint down the lane. At maximum range
    // bring the line back just enough to keep the last pod on the ground.
    // Short-reach foci compress spacing, preserving the near clearance.
    constexpr double Margin=165.;
    constexpr double LineStep(int Count,double Reach,bool Close)
    {
        const double Want=Close?.68:1.;
        const double Room=Reach-Margin;
        if(Count<2)return Want;
        if(Room<=0)return 0.;
        return std::min(Want,Room/(240.*(Count-1)));
    }
    constexpr double Furrow(int Count,int Index,double Reach,double Want,bool Close)
    {
        const double Pitch=LineStep(Count,Reach,Close);
        const double Half=(Count-1)*120.*Pitch;
        const double Middle=std::max(Margin+Half,std::min(Reach-Half,Want));
        return Middle+Spread(Count,Index)*Pitch;
    }
    constexpr float Bite(float Radius){return Clip(Radius*.66f,244.f);}
    constexpr float Canopy(bool Ward){return Ward?154.f:112.f;}
    constexpr float DamageScale(float Charged){return .29f+.71f*Clip(Charged,1.f);}
    constexpr float Bloom(float Radius){return 220.f+4.f*Radius;}
    constexpr float Opening(int Index,int Count){const int D=Index*2-Count+1;return Arm+.026f*(D<0?-D:D);}

    // Earliest point on a finite, already wall-clipped segment. An exact tie
    // stays with an earlier obstruction or the shot's expiry, even at 20Hz.
    inline double Cross(double Axial,double DistSq,double Len,double Radius,bool BlockAtEnd)
    {
        if(!(Len>0.)||!(Radius>0.)||!(DistSq>=0.)||!std::isfinite(Axial))return -1.;
        const double D=Radius*Radius-DistSq;
        if(D<0.)return -1.;
        const double Offset=std::sqrt(D);
        if(Axial+Offset<0.)return -1.;
        const double First=Axial>Offset?Axial-Offset:0.;
        if(First>Len||(BlockAtEnd&&First+.005>=Len))return -1.;
        return First;
    }

    struct FFlash
    {
        float Strength=0;
        bool Armed=false;
    };
    struct FShutter
    {
        float Duration=0,Charge=0,Rest=0;
        int Shots=0;
        bool Held=false,Steady=false;
        void Begin(int Count,float Seconds)
        {
            *this=FShutter{};
            Shots=Count>4?4:Count>0?Count:0;
            Duration=Clip(Seconds,10.f);
        }
        void Interrupt()
        {
            Held=Steady=false;
            Charge=0;
        }
        bool Alive()const{return Duration>0&&Shots>0;}
        FFlash Step(float Dt,float Full,bool Auto,bool Down,bool InputValid)
        {
            FFlash Out;
            if(!Alive()||!(Dt>0)||!std::isfinite(Dt)||!(Full>0))return Out;
            // Spend only time left on the clock. A paused frame never advances a spell.
            float Part=Dt<Duration?Dt:Duration;
            Duration=Duration>Dt?Duration-Dt:0.f;
            if(Rest>0)
            {
                const float Wait=Part<Rest?Part:Rest;
                Rest-=Wait;
                Part-=Wait;
            }
            if(!InputValid){Interrupt();return Out;}
            float Extra=0;
            if(Down&&Part>0)
            {
                const float Was=Charge;
                if(Auto&&Part>(1.f-Was)*Full)Extra=Part-(1.f-Was)*Full;
                Charge=Clip(Charge+Part/Full,1.f);
                Held=true;
                Out.Armed=Was<Trigger&&Charge>=Trigger;
                Steady=Charge>=Trigger;
            }
            const bool Fire=Held&&((Auto&&Down&&Charge>=1.f)||(!Auto&&!Down&&Steady&&Duration>0));
            if(Fire)
            {
                Out.Strength=DamageScale(Charge);
                --Shots;
                // Apply any overshoot to the cooldown on an automatic shot.
                Rest=Clip(Cool-Extra,Cool);
            }
            if(!Down||Fire||Duration<=0){Interrupt();}
            return Out;
        }
    };
}
