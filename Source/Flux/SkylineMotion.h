#pragma once
#include <cmath>

// The clock, placement and emitter response also drive the Blender master.
// This file intentionally has no dependency on the renderer or the encounter.
namespace MoonsailSky
{
    enum EPart { West, East, WestHand, EastHand, Citadel, Moon, Charts, Spindrift, Prominence, Count };

    struct FSite
    {
        float X,Y,Z,Yaw,Pitch,Roll;
    };
    constexpr FSite Place(EPart Part)
    {
        switch(Part)
        {
        case West:case WestHand:return {14500,-9020,5550,-31.9f,0,0};
        case East:case EastHand:return {14500, 9020,5550, 31.9f,0,0};
        case Moon:return {21900,-1250,13480,-3.27f,31.26f,0};
        default:return {0,0,0,0,0,0};
        }
    }

    struct FOptions
    {
        bool Quiet=false,ClearSky=false,Motion=true;
        int Weather=2,Flash=100;
        float Aim=0;
    };
    constexpr float Unit(float V){return V>0?(V>1?1:V):0;}
    constexpr float Ease(float X){const float A=Unit(X);return A*A*(3.f-2.f*A);}
    constexpr float Blend(float A,float B,float X){return A+(B-A)*X;}
    constexpr bool Wants(EPart Part,const FOptions& O)
    {
        if(Part==West||Part==East)return true;
        if(Part==Moon)return !O.ClearSky;
        if(O.Quiet)return false;
        if(Part==Charts||Part==Prominence)return !O.ClearSky&&O.Weather>=1&&O.Weather<3;
        if(Part==Spindrift)return !O.ClearSky&&O.Weather==2;
        return Part==WestHand||Part==EastHand||Part==Citadel;
    }
    constexpr int Audio(int Stage){return Stage==-1?792:Stage>=1&&Stage<=3?792+Stage:0;}
    constexpr float Duration(int Stage){return Stage==3?1.8f:Stage==2?1.1f:Stage==1?.95f:1.65f;}

    struct FClock
    {
        int Stage=-2;
        float Age=0,Span=1,From=0,To=0,Level=0,ArcAge=2.f;
        float Drive=0,Shift=0,Drift=0,Warmth=0,Orbit=0,ChartAngle=0,DustAngle=0;

        int Advance(float Dt,int Phase,float Strength,const FOptions& O)
        {
            if(!std::isfinite(Dt)||Dt<0||Phase< -1||Phase>3)return 0;
            int Cue=0;
            if(Phase>Stage)
            {
                // Opening play continues the reveal if the entrance was shortened.
                if(!(Phase==0&&Stage==-1))
                {
                    Age=0;From=Level;Span=Duration(Phase);
                    To=Phase==3?0.f:Phase>0?1.f+float(Phase):1.f;
                    Cue=Audio(Phase);
                    // A quick double break recolors the first arc. Never
                    // restart it mid-transition or pulse again on death.
                    if((Phase==1||Phase==2)&&ArcAge>=1.6f)ArcAge=0.f;
                }
                Stage=Phase;
            }
            Age=Age+Dt<Span?Age+Dt:Span;
            ArcAge=ArcAge+Dt<2.f?ArcAge+Dt:2.f;
            Level=Blend(From,To,Ease(Age/Span));
            if(Dt==0)return Cue;
            const float DtVisual=Dt>.125f?.125f:Dt;
            const float Gain=O.Quiet?0.f:1.f-.87f*Unit(O.Aim);
            const float Charge=Stage>=0&&Stage<3?Unit(Strength)*Gain:0;
            Drive=Blend(Drive,Charge,Unit(DtVisual*(Charge>Drive?7.f:4.f)));
            // A live motion change holds the mechanism at its last pose. Switching
            // back on closes the gap gradually even if a phase passed in between.
            if(O.Motion&&!O.Quiet)
            {
                const float Offset=Level-Shift;
                const float Limit=DtVisual*2.4f;
                Shift+=Offset>Limit?Limit:Offset< -Limit?-Limit:Offset;
                const float Step=DtVisual*Unit(Level)*Gain*(.72f+.16f*Level);
                Drift=std::fmod(Drift+Step,360.f);
                ChartAngle=std::fmod(ChartAngle+.18f*Step,360.f);
                DustAngle=std::fmod(DustAngle+.92f*Step,360.f);
                Orbit=std::fmod(Orbit+DtVisual*Unit(Level)*Gain*(.71f+.22f*Level),6.28318531f);
                Warmth=Drive;
            }
            return Cue;
        }
        float Arrival()const{return Unit(Level);}
        float Middle()const{return Unit(Level-1.f);}
        float Last()const{return Unit(Level-2.f);}
        float Filter(const FOptions& O)const{return O.Quiet?0.f:Unit(float(O.Flash)*.01f);}
        float SkyMix(const FOptions& O)const
        {
            return O.ClearSky?0.f:Arrival()*(O.Quiet?.30f:.63f+.23f*Filter(O));
        }
        float Power(EPart Part,const FOptions& O)const
        {
            const float A=Arrival(),B=Middle(),C=Last(),V=Filter(O);
            switch(Part)
            {
            case West:case East:return .27f+A*(.10f+V*(.29f+.12f*B+.10f*C));
            case WestHand:case EastHand:return .40f+A*(.18f+V*(.39f+.15f*B+.17f*C+.34f*Drive));
            case Moon:return .37f+A*(.12f+V*(.23f+.11f*B+.12f*C));
            case Citadel:return .19f+A*(.09f+.12f*V);
            case Charts:return .12f+A*(.10f+V*(.31f+.23f*B+.07f*C));
            case Spindrift:return O.Motion?.09f+A*V*(.18f+.12f*B+.29f*C+.10f*Drive):0.f;
            case Prominence:
                if(!O.Motion||!Wants(Part,O))return 0;
                return V*V*(1.f-.94f*Unit(O.Aim))*A*Ease(ArcAge/.51f)*Ease((1.56f-ArcAge)/.94f);
            default:return 0.f;
            }
        }
        FSite Pose(EPart Part)const
        {
            auto P=Place(Part);
            const float A=Unit(Shift),B=Unit(Shift-1.f),C=Unit(Shift-2.f);
            const float Travel=19.f*A+36.f*B+43.f*C;
            switch(Part)
            {
            case WestHand:case EastHand:
                P.Roll=(Part==WestHand?1.f:-1.f)*(-23.f+Travel+Drift+3.25f*Warmth);
                break;
            case Moon:
                P.Roll=-18.f+.32f*Travel+1.3f*Warmth;
                P.Z+=770.f*(1.f-A)-260.f*B-330.f*C;
                break;
            case Charts:
                P.Yaw=ChartAngle+.033f*Travel;
                break;
            case Spindrift:
                P.Yaw=-DustAngle-.092f*Travel;
                P.Z=265.f*std::sin(Orbit)+480.f*A+370.f*B+310.f*C;
                break;
            default:break;
            }
            return P;
        }
    };
}
