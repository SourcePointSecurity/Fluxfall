// Inspect the same articulated geometry the hangar displays. Compare positions in
// chest space so rotating or lifting the whole figure cannot pass this study.
#include "OperatorKinetics.h"
#include <cstdio>
#include <cassert>
#include <algorithm>
#include <array>

using namespace OperatorKinetics;
static double Length(V X){return std::hypot(X.X,X.Y,X.Z);}
static V Mount(const FFrame& F,int Joint,V Tip={})
{
    return F.Rotation(0).Inv().Transform(F.Point(Joint,Tip)-F.Point(0));
}
static double Distance(const FFrame& A,const FFrame& B,int Joint)
{
    double Value=0.;
    for(auto Offset : {V{},V{0,0,-9},V{8,0,0}})
        Value=std::max(Value,Length(Mount(A,Joint,Offset)-Mount(B,Joint,Offset)));
    return Value;
}
int main()
{
    double MinGesture=1000,MinStride=1000,Peak=0;
    int Clips=0,Poses=0;
    for(int I=0;I<60;++I)
    {
        if(!Accept(I))continue;
        ++Clips;
        double Minimum=10000;
        for(int Hz : {24,30,45,60,90,120,144,165,240})
        for(int Stage=0;Stage<6;++Stage)
        {
            double Cast=0,Run=0;
            const double Offset=I*9.24+Stage*2.72;
            const auto AtRest=Preview(I,Offset+.72,.58,0.).Rig;
            const double Opening=(I?.16:0.)+Stage/(3.*Hz);
            auto Last=Preview(I,Offset,0.,0.).Rig;
            for(int N=1;N<=10*Hz;++N)
            {
                const double T=double(N)/Hz;
                auto V=Preview(I,Offset+T,T-Opening,0.);
                const auto& Rig=V.Rig;
                assert(std::isfinite(V.Floor)&&V.Act>=0.&&V.Act<=1.);
                for(int Joint=0;Joint<Joints;++Joint)
                {
                    auto Q=Rig.Rotation(Joint);
                    assert(std::abs(Q.X*Q.X+Q.Y*Q.Y+Q.Z*Q.Z+Q.W*Q.W-1.)<1e-8);
                    assert(Length(Rig.Point(Joint))<300.);
                    if(Joint==0||Joint==10)continue;
                    const double Delta=Length(Rig.Point(Joint)-Last.Point(Joint))*Hz;
                    assert(std::isfinite(Delta));
                    Peak=std::max(Peak,Delta);
                }
                Last=Rig;
                if(V.Act>.98&&V.Motion==2)
                {
                    for(int J : {4,7})Cast=std::max(Cast,Distance(AtRest,Rig,J));
                }
                if(V.Act>.98&&V.Motion==1)
                    for(int J : {14,17})Run=std::max(Run,Distance(AtRest,Rig,J));
                if(Stage==0&&Hz==30&&N==112)
                    Minimum=Length(Mount(AtRest,4)-Mount(Rig,4));
                ++Poses;
            }
            assert(Cast>8&&Run>20);
            MinGesture=std::min(MinGesture,Cast);MinStride=std::min(MinStride,Run);
            for(double Z : {.72,.76,1.})for(double T : {3.75,5.,8.7,10.5})
            {
                const auto X=Preview(I,Offset+T,T,Z);
                assert(X.Motion==0&&X.Act==0.);
            }
        }
        if(I<12)std::printf("pilot=%d left wrist at frozen sample %.3f\n",I,Minimum);
    }
    assert(Clips==50);
    std::printf("Keel gesture PASS figures=%d poses=%d shortest cast=%.3f cm stride=%.3f cm max speed=%.2f cm/s\n",Clips,Poses,MinGesture,MinStride,Peak);
}
