// Portable replay. Compile the identical presentation headers used by Unreal.
#include "AuroraMotion.h"
#include "Gunplay.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
using namespace AuroraMotion;

static void CheckLink(const FLink& L)
{
    for(float a:{L.Pivot.X,L.Pivot.Y,L.Pivot.Z,L.Shift.X,L.Shift.Y,L.Shift.Z})
        assert(std::isfinite(a)&&std::abs(a)<100);
    for(float a:{L.Pitch,L.Yaw,L.Roll})assert(std::isfinite(a)&&std::abs(a)<500);
}
static void Stress()
{
    int Count=0;
    for(int m=47;m<=52;++m)
    for(float hz:{17.f,24.f,30.f,60.f,89.f,120.f,240.f})
    for(float cadence:{.024f,.052f,.09f,.12f,.32f,.5f,.77f,1.9f})
    {
        FDrive D;
        float Next=0;
        for(int q=0;q<1800;++q)
        {
            const bool Fired=Next<=0;
            if(Fired){Next+=cadence;D.Fire(m,cadence,.05f*(q%21),q%4==2);}
            Next-=1/hz;
            const float A=.5f+.7f*std::sin(float(q)*.023f);
            D.Advance(1/hz,A,1-A,A);
            assert(D.Travel>=.045f&&D.Travel<=Caps[m-47]&&D.Age>=0&&D.Age<=1);
            assert(D.Temp>=0&&D.Temp<=1&&D.Draw>=0&&D.Draw<=1&&D.Bloom>=0&&D.Bloom<=1);
            const bool Full=(q&1)!=0,Loaded=(q&2)!=0;
            const auto R=D.Solve(m,Full,Loaded);
            assert(R.Kick>=0&&R.Kick<=1&&R.Return>=0&&R.Return<=1);
            assert(R.Stroke<=0&&R.Stroke>=-Slides[m-47]);
            if(Fired)assert(R.Kick>=.28f&&R.Stroke<-.1f);
            if(m==Tapper)assert(R.Cradle==R.Motion[0].Shift.X&&R.Cradle>=-6.4f);
            else assert(!R.Cradle);
            if(m==Fanlight||m==Longspur)assert(R.Present[2]==Full);
            if(m==Cicada)assert(R.Present[0]==Loaded);
            for(const auto& L:R.Motion)CheckLink(L);
            CheckLink(Trigger(A));++Count;
        }
    }
    std::fprintf(stderr,"%d drive samples across 7 frame rates, 8 cadence limits and 6 models\n",Count);
}
static void Print(const FLink& L)
{
    for(float x:{L.Pivot.X,L.Pivot.Y,L.Pivot.Z,L.Shift.X,L.Shift.Y,L.Shift.Z,L.Pitch,L.Yaw,L.Roll})
        std::printf(" %.8g",x);
}
static void Study(int m)
{
    // Six seconds at 30 Hz. Hip and aimed bursts followed by a full loading cycle.
    constexpr float Cadence[]={.68f,.44f,.08f,.72f,.096f,.119f};
    FDrive D;
    for(int f=1;f<=180;++f)
    {
        const float A=Ease(32,49,float(f))*(1-Ease(81,89,float(f)));
        const float Charge=Clamp((A-.28f)*1.4f);
        const float T=Clamp((f-99.f)/70.f);
        const float Vapor=Ease(4,27,float(f))*(1-Ease(72,114,float(f)));
        const float Signature=Ease(14,38,float(f))*(1-Ease(75,112,float(f)));
        bool Fire=f==12||f==65;
        if(m==Stoker||m==Cicada)Fire=(f>=12&&f<=27&&(f-12)%3==0)||(f>=65&&f<=80&&(f-65)%3==0);
        if(m==Tine&& (f==16||f==69))Fire=true;
        if(Fire)D.Fire(m,Cadence[m-47],1.f,f==65);
        D.Advance(1.f/30.f,Charge,Vapor,Signature);
        const bool Full=T<=0||T>=.76f,Feed=T<=.05f||T>=.70f;
        const auto R=D.Solve(m,Full,Feed,T);
        const float Turn=m==Stoker?D.Coil/90.f:D.Index-1+Ease(.04f,.84f,D.Age/D.Travel);
        const double Drop=Gunplay::Ramp(.16,.4,T)*(1-Gunplay::Ramp(.46,.7,T));
        const auto Mag=Gunplay::Feed(m,Drop,T<.43f);
        assert(Gunplay::Detachable(m)==(m!=Cicada));
        std::printf("%d %d",m,f);
        for(float x:{A,T,R.Kick,R.Return,R.Stroke,R.Cradle,D.Draw,D.Temp,D.Bloom,Turn})
            std::printf(" %.9g",x);
        for(double x:{Mag.SocketX,Mag.SocketZ,Mag.X,Mag.Y,Mag.Z,Mag.Pitch,Mag.Yaw,Mag.Roll})
            std::printf(" %.12g",x);
        for(int j=0;j<5;++j)
        {
            std::printf(" %d",int(R.Present[j]));
            Print(j==3?Trigger(T>0?0:R.Kick):R.Motion[j]);
        }
        const auto P=Paths[m-47];
        std::printf(" %.6g %.6g %.6g %.6g\n",P.Roll,P.Pitch,-P.Yaw,P.Lift);
    }
}
int main()
{
    Stress();
    for(int m=47;m<=52;++m)Study(m);
}
