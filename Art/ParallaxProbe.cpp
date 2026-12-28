// C++17, no engine. Real Skyline and Nightglass matrices.
#include "SkylineCourse.h"
#include <array>
#if __has_include("ZephyrCards.h")
#include "ZephyrCards.h"
#elif __has_include("FurnaceCards.h")
#include "FurnaceCards.h"
#endif
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>

namespace
{
using namespace SkylineCourse;
void Check(bool Okay,int Line)
{
    if(!Okay){std::fprintf(stderr,"FAIL line %d\n",Line);std::exit(1);}
}
#define SKY(x) Check((x),__LINE__)
double Len(FPoint V){return std::sqrt(V.X*V.X+V.Y*V.Y+V.Z*V.Z);}
FPoint Delta(FPoint A,FPoint B){return {A.X-B.X,A.Y-B.Y,A.Z-B.Z};}
double Radius(FPoint A){return std::hypot(A.X,A.Y);}
double Dot(FPoint A,FPoint B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
void Dump(int C,int D,int M,double T)
{
    const auto F=Pose(C,D,M,true,T);
    std::printf("%d %d %d %.6lf",C,D,M,T);
    for(const FPose& Part:F.Joint)
        std::printf(" %.6lf %.6lf %.6lf %.6lf %.6lf %.6lf",Part.P.X/Scale,Part.P.Y/Scale,Part.P.Z/Scale,Part.Yaw,Part.Roll,Part.Pitch);
    std::printf("\n");
}
}
int main()
{
    using namespace SkylineCourse;
    int Frames=0;
#if __has_include("ZephyrCards.h")
    SKY(Zephyr::Card(8676u,1)==16);
    std::fprintf(stderr,"Fresh Zephyr 757 wave 1 plan %d\n",Zephyr::Card(8676u,1));
#endif
    #if __has_include("FurnaceCards.h")
    std::fprintf(stderr,"Fresh 757 wave 1 plan %d\n",Glasshouse::Card(8676u,1));
    #endif
    double Peak=0.,Min=1e9;
    for(int C=0;C<4;++C)
    {
        for(int D=0;D<162;++D)
        for(int M=0;M<3;++M)
        {
            for(int L=0;L<7;++L)Dump(C,D,M,18.5*L);
            for(bool Sky:{false,true})for(int K=0;K<60;++K)
            {
                const double T=(K==59?28800.:K*4.73);
                const auto F=Pose(C,D,M,Sky,T);
                const auto G=Pose(C,D,M,Sky,T+1./30.);
                const auto B=Route(C,D,M,Sky,T,false);
                const auto Prev=NightglassMotion::Pose(C,D,M,Sky,T);
                const auto New=Route(C,D,M,Sky,T,true);
                for(int I=0;I<NightglassMotion::Count;++I)
                {
                    const auto& A=B.Part[I];const auto& H=Prev.Part[I];const auto& J=New.Part[I];
                    SKY(A.X==H.X&&A.Y==H.Y&&A.Z==H.Z&&A.Yaw==H.Yaw&&A.Roll==H.Roll);
                    SKY(H.Z+((C==2&&I==NightglassMotion::Packet)?2900.:0.)==J.Z&&std::abs(std::hypot(H.X,H.Y)-std::hypot(J.X,J.Y))<1e-6);
                    if(I!=NightglassMotion::Terraces)SKY(std::abs(J.Yaw-H.Yaw)==110.||std::abs(std::abs(J.Yaw-H.Yaw)-110.)<1e-7);
                    else SKY(A.X==J.X&&A.Y==J.Y&&A.Yaw==J.Yaw);
                }
                for(int I=0;I<Count;++I)
                {
                    const auto& P=F.Joint[I];const auto& Q=G.Joint[I];
                    Min=std::min(Min,Radius(P.P));
                    const FPoint U=Delta(P.At({1,0,0}),P.P);
                    const FPoint V=Delta(P.At({0,1,0}),P.P);
                    const FPoint W=Delta(P.At({0,0,1}),P.P);
                    SKY(std::abs(Dot(U,V))+std::abs(Dot(V,W))+std::abs(Dot(W,U))<1e-6);
                    SKY(std::abs(Len(U)-Scale)+std::abs(Len(V)-Scale)+std::abs(Len(W)-Scale)<1e-6);
                    SKY(P.P.Z>3100.&&P.P.Z<8900.&&Radius(P.P)>15200.);
                    const double Move=Len(Delta(P.At({0,95,0}),Q.At({0,95,0})));
                    Peak=std::max(Peak,Move);
                    SKY(Move<21.);
                }
                ++Frames;
            }
        }
        for(int K=0;K<=480;++K)Dump(C,0,0,K/12.);
        for(int K=81;K<=220;++K)Dump(C,0,0,K*.5);
    }
    std::fprintf(stderr,"PASS %d native frames. Closest pivot %.2fcm, max step %.3fcm.\n",Frames,Min,Peak);
}
