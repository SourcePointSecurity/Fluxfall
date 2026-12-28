#pragma once
#include "AirworksLayout.h"

namespace Airworks
{
struct FView
{
    double X,Y,Z,DX,DY,DZ;
};
struct FDrive
{
    double Angle=0.,Wait=0.;
    bool Working=false,Nearby=false;
};
struct FLightSlot
{
    int Live=-1,Next=-1;
    double Target=0.,Level=0.;
};
struct FGovernor
{
    FDrive Fans[Limit];
    FLightSlot Lamps[LampCount];
    double Survey=0.;
    static double Starting(const FSurvey& S,int Index)
    {
        return std::fmod(11.*Index+43.+int(S.Bank)*57.,360.);
    }
    void Start(const FSchedule& Rows)
    {
        for(int I=0;I<Rows.Count;++I)Fans[I]={Starting(Rows.Slots[I],I),0.,false,false};
        for(auto& L:Lamps)L=FLightSlot{};
        Survey=0.;
    }
    // Retain an active choice at nearly equal ranges. Competing fixtures
    // never share a light. In particular, do not snap it to a new surface
    // while it has nonzero output.
    void Rank(const FSchedule& Rows,const FView& Eye)
    {
        int Pick[FullRate]{},Count=0;
        double Score[FullRate]{},Distance[Limit]{};
        for(int I=0;I<Rows.Count;++I)
        {
            const FSurvey& S=Rows.Slots[I];
            const bool Prev=Fans[I].Working;
            Fans[I].Working=false;
            const double X=S.HubX()-Eye.X,Y=S.HubY()-Eye.Y,Z=S.Z-Eye.Z;
            const double Depth=-X*S.NX-Y*S.NY;
            if(Depth<.5)continue;
            const double D=X*X+Y*Y+Z*Z;
            const double Max=Range(S.Size)+S.HalfWidth();
            if(D>Max*Max)continue;
            const double LimitView=Eye.DX*X+Eye.DY*Y+Eye.DZ*Z+S.HalfWidth();
            if(LimitView<0.)continue;
            Distance[I]=std::sqrt(D);
            const bool Lit=Lamps[0].Live==I||Lamps[1].Live==I;
            const double Priority=D*(Lit?.76:Prev?.88:1.);
            int J=Count;
            while(J>0&&Score[J-1]>Priority)
            {
                if(J<FullRate){Pick[J]=Pick[J-1];Score[J]=Score[J-1];}
                --J;
            }
            if(J<FullRate)
            {
                Pick[J]=I;Score[J]=Priority;
                if(Count<FullRate)++Count;
            }
        }
        for(auto& L:Lamps){L.Next=-1;L.Target=0.;}
        int LightTotal=0;
        for(int J=0;J<Count;++J)
        {
            const int I=Pick[J];
            Fans[I].Working=true;
            Fans[I].Nearby=Distance[I]<1820.;
            if(Distance[I]<1540.&&LightTotal<LampCount)Pick[LightTotal++]=I;
        }
        for(int Pass=0;Pass<2;++Pass)
        {
            for(int J=0;J<LightTotal;++J)
            {
                const int I=Pick[J];
                if(I<0)continue;
                for(auto& L:Lamps)
                {
                    if(L.Next>=0||(Pass==0&&L.Live!=I))continue;
                    L.Next=I;
                    L.Target=Distance[I]<1040.?1.:(1540.-Distance[I])*.002;
                    Pick[J]=-1;
                    break;
                }
            }
        }
    }
    template<class Rotor,class Light>
    void Advance(const FSchedule& Rows,const FView& Eye,double Delta,bool Spin,double Bright,Rotor&& Rotate,Light&& Illuminate)
    {
        if(!(Delta>0.)||!Rows.Count)return;
        const double Dt=Delta>.08?.08:Delta;
        Survey-=Dt;
        if(Survey<=0.){Survey=.112;Rank(Rows,Eye);}
        if(Spin)for(int I=0;I<Rows.Count;++I)
        {
            FDrive& D=Fans[I];
            if(!D.Working)continue;
            constexpr double Rate[]={49.,-35.,24.};
            D.Angle+=Rate[int(Rows.Slots[I].Bank)]*Dt;
            if(D.Angle<0.)D.Angle+=360.;
            if(D.Angle>=360.)D.Angle-=360.;
            D.Wait+=Dt;
            if(D.Nearby||D.Wait>=.0499)
            {
                Rotate(I,D.Angle);
                D.Wait=0.;
            }
        }
        for(int K=0;K<LampCount;++K)
        {
            FLightSlot& L=Lamps[K];
            if(L.Level==0.)L.Live=L.Next;
            if(L.Live<0)continue;
            const double Target=L.Next==L.Live?L.Target*Bright:0.;
            const double Gap=Target-L.Level;
            const double Step=Dt*3.25;
            if(Gap==0.)continue;
            L.Level=std::abs(Gap)<=Step?Target:L.Level+(Gap>0.?Step:-Step);
            Illuminate(K,L.Live,L.Level);
        }
    }
};
}
