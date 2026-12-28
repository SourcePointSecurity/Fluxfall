// Compile with CustodianProbe.cmd. No engine state or controller required.
#include "CustodianDuel.h"
#include <algorithm>
#include <cstdlib>
#include <cstdio>
using namespace Custodian;
#define CHECK(Cond) do { if(!(Cond)){std::fprintf(stderr,"failed line %d %s\n",__LINE__,#Cond);std::exit(1);} }while(false)
static int Attempts=0,Intervals=0;
static bool Reached(const FClock& S,float R,float Rate,float Delay,float JumpBias,int Hand)
{
    // Only ordinary 345 cm/s aimed movement or a single standing jump.
    // Wait for a human reaction after the actual lock, accelerate to the cap,
    // and stop once safe. Sample both endpoints in each 20–144 Hz interval.
    const auto Pat=Pattern(S,R);
    const float LockAt=Warning(S)*(1.f-Lock);
    const float Step=1.f/Rate;
    const int Z=S.Zone;
    const float End=CastTime(S);
    const bool Jump=(Z==0&&S.Move!=4)||(Z==2&&Return(S));
    const float At=JumpBias+(Z==0?-.08f:Tail(S)-.32f);
    const auto Height=[&](float T){
        if(!Jump||T<At)return 0.f;
        const float A=T-At;
        return std::max(0.f,480*A-490*A*A);
    };
    const auto Place=[&](float T)->V{
        const float A=std::max(0.f,T+LockAt-Delay);
        const float X=A<.19f?345.f/.38f*A*A:345.f*(A-.095f);
        if(Z==0)return {0,Jump?0.f:Hand*std::min(X,563.f)};
        if(Z==1)return {-std::min(X,445.f),0};
        return {0,std::min(X,276.f)*Hand};
    };
    for(float T=0;T<=End;T+=Step){
        const float H=std::min(Height(T),Height(T+Step));
        if(Pat.Contact(Place(T),H,T,T+Step)||Pat.Contact(Place(T+Step),H,T,T+Step))return false;
        ++Intervals;
    }
    return true;
}
static void Escape()
{
    for(int Z=0;Z<3;++Z)for(int L:{0,2})for(int Stage=0;Stage<3;++Stage)for(int M=1;M<=4;++M)
    for(int Turn:{0,1})for(int Cut:{0,1,2}){
        if(M<3&&Cut)continue;
        FClock S;S.Start(Z,L);S.Move=M;S.Stage=Stage;S.Turn=Turn;S.Broken=Cut;S.Set(EPlay::Cast,CastTime(S));
        for(int Hand:{1,-1})for(float R:{0.f,440.f,980.f,1620.f,4400.f,6850.f})
        for(float Rate:{20.f,30.f,60.f,144.f})for(float Delay:{.18f,.28f,.36f})for(float Jump:{-.065f,0.f,.065f}){
            if(!Reached(S,R,Rate,Delay,Jump,Hand)){
                std::fprintf(stderr,"unsafe z%d h%d s%d m%d t%d c%d hand%d r%.1f rate%.1f d%.2f j%.2f\n",
                      Z,L,Stage,M,Turn,Cut,Hand,R,Rate,Delay,Jump);std::exit(2);
            }
            ++Attempts;
        }
    }
}
static void Angular()
{
    // Test the closed form rotating-box solver against a second, slow sampler.
    int Tests=0,Hits=0;unsigned Seed=22961;
    auto Fraction=[&](){Seed=Seed*1664525U+1013904223U;return float(Seed>>8U)/16777216.f;};
    for(int N=0;N<50000;++N){
        FClock S;S.Start(1,2);S.Move=1+N%4;S.Turn=N/4%2;S.Set(EPlay::Cast,CastTime(S));
        const auto T=Pattern(S,0);
        const auto& Path=T.Lines[(N/8)%T.Num];
        const float U=Fraction(),Step=.05f*Fraction(),A=Path.Start+U*Path.Time;
        const V V0=Axis(360.f*Fraction())*(Fraction()*965.f);
        const bool Closed=Path.Contains(V0+Path.A,0,A,A+Step);
        bool Slow=false,Bounds=false;
        for(int P=0;P<=96;++P){
            const auto D=Path.Along(Path.Local(A+P*Step/96.f));
            const float X=V0.Dot(D),Y=std::abs(V0.Dot(D.Left()));
            Slow|=X>=157&&X<=899&&Y<=Path.Width;
            Bounds|=X>=155&&X<=901&&Y<=Path.Width+2;
        }
        CHECK(!Slow||Closed);CHECK(!Closed||Bounds);
        ++Tests;if(Closed)++Hits;
    }
    std::printf("Independent angular sweep: %d samples, %d swept hits\n",Tests,Hits);
}
int main()
{
    Escape();Angular();
    std::printf("%d scripted escapes verified over %d contact intervals\n",Attempts,Intervals);
}
