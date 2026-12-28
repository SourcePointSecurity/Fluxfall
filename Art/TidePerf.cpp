// Approximate CPU cost of the portable pose/line generation functions only.
// This does not time UE component updates, traces, shaders or GPU submission.
#include "TideMotion.h"
#include "TideDrawing.h"
#include <chrono>
#include <algorithm>
#include <cstdio>
#include <cassert>
#include <initializer_list>
using namespace TideGarden;
static int Rays=0;
static int Nearest(int Zone,const FPose& O,V Origin,V Ray)
{
    int Result=-1;
    float Nearest=12000.f;
    const V Dir=Ray*(1.f/SummitAct::Length(Ray));
    for(int J=0;J<3+O.Bodies;++J)
    {
        const V Center=J<3?O.Target[J]:O.Body[J-3].P;
        const float R=J<3?SummitDuel::Radius(Zone,J):O.Body[J-3].R;
        const V Delta=Center-Origin;
        const float X=Delta.X*Dir.X+Delta.Y*Dir.Y+Delta.Z*Dir.Z;
        if(X>0&&X<Nearest&&SummitAct::Length(Delta-Dir*X)<R){Nearest=X;Result=J;}
    }
    return Result;
}
static void Prove(int Zone)
{
    FPose O;
    FState I;I.Kind=Zone+33;
    for(int Phase=0;Phase<3;++Phase)for(int Event=0;Event<=5;++Event)
    for(int Tick=0;Tick<61;++Tick)
    {
        I.Phase=Phase;I.Tell=Event;I.Age+=.025f;
        I.Lit=SummitDuel::Mask(Event);I.Open=Event==5?1.f:0;
        I.Charge=float(Tick)/60;
        I.Aim=14*std::sin(I.Age);I.Flash=Tick%18<4?.13f:0;
        Animate(I,O,.025f);
        assert(3+O.Bodies==SummitDuel::Samples(Zone));
        for(float RangeCm:{435.f,850.f,1700.f,3400.f,6499.f})
        for(int Az:{-27,-15,0,15,27})for(int Level:{115,166})
        {
            const V Origin={RangeCm*std::cos(Az*Deg),RangeCm*std::sin(Az*Deg),float(Level)};
            for(int K=0;K<3;++K)
            {
                if(K?(I.Lit&K)==0:I.Open<=0)continue;
                for(int Offset:{-12,0,12})
                {
                    const V Ray=O.Target[K]+V{0,float(Offset),float(-Offset*.5f)}-Origin;
                    assert(Nearest(Zone,O,Origin,Ray)==K);
                    ++Rays;
                }
            }
        }
    }
}
static volatile double Result=0;
static double Profile(int Zone,int Mode)
{
    FPose O;
    FState I;I.Kind=Zone+33;I.Lit=3;I.Tell=4;
    FClock S;S.Start(Zone,2);S.Move=4;S.Turn=4;S.Set(EPlay::Tell,ChargeTime(S));
    double Sum=0;
    constexpr int Total=30000;
    const auto Start=std::chrono::steady_clock::now();
    for(int K=0;K<Total;++K)
    {
        I.Age=K/60.f;I.Charge=(K%120)/120.f;
        if(Mode==0)SummitAct::Solve(I,O,1.f/60);
        else if(Mode==1)Animate(I,O,1.f/60);
        else
        {
            S.Left=S.Length*(1-I.Charge);
            Draw(S,1473,0,{100,-168,191},{100,168,191},
                [&](V P,V Q,int Color,float Width){Sum+=P.X+P.Z+Q.Y+Q.Z+Color+Width;});
            continue;
        }
        const int N=Mode?Count(I.Kind):SummitAct::Parts(I.Kind);
        for(int J=0;J<N;++J)
        {
            const auto& P=O.J[J];
            Sum+=P.P.X+P.P.Y+P.P.Z+P.Pitch+P.Yaw+P.Roll+P.X+P.Y+P.Z;
            if(SummitAct::Channel(J)>=0)Sum+=SummitAct::Signal(I,O,J).Level;
        }
    }
    Result=Sum;
    return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-Start).count()/Total;
}
int main()
{
    for(int I=0;I<3;++I)
    {
        Prove(I);
        std::printf("zone %d, median us for Summit pose, Garden pose, Garden lines",I);
        for(int M=0;M<=2;++M)
        {
            double A[5];
            for(auto& X:A)X=Profile(I,M);
            std::sort(A,A+5);
            std::printf(" %.3f",A[2]);
        }
        std::puts("");
    }
    std::printf("Verified %d active socket rays\n",Rays);
}
