#include "AtlasSlope.h"
#include <cstdio>
#include <cmath>
#include <fstream>
#include <string>

namespace RidgeProbe
{
using namespace AtlasSlope;
static bool Field(V P,double Origin,bool Mountain,int Climate)
{
    const auto A=Map(P,Origin,Mountain,Climate,-.73);
    const auto B=Map(P,Azimuth(P),Mountain,Climate,.93);
    const double Du=A.U-B.U;
    const double Dv=A.Across-B.Across;
    auto Wrap=[](double D){return std::abs(D-std::round(D))<1.e-8;};
    return Wrap(Du)&&Wrap(Dv)&&Wrap(2.*Du+.67*Dv)&&Wrap(1.79*Dv-Du)&&
           A.Strength>=.15&&A.Strength<=1.&&std::abs(A.Recess+.73)<1.e-8&&
           A.Style==(Mountain?(std::hypot(P.X,P.Y)<207.?0:1):Climate==2?2:3+Climate);
}
int Check()
{
    // Sample both layers around the complete circle and the angular join,
    // at the full horizontal and vertical bounds of the terrain generator.
    int Rings=0,Terraces=0;
    for(int J=0;J<156*8;++J)
    {
        const double A=(J-1.)*(2.*AtlasMotion::Pi/(156.*8));
        const double Anchor=Azimuth({std::cos(A),std::sin(A),0.});
        for(double R:{161.4,188.2,221.4,259.1})for(int K=0;K<6;++K)for(int D:{-1,1})
        {
            const double W=A+D*.064;
            V P{R*std::cos(W),R*std::sin(W),-5.+25.*K};
            if(!Field(P,Anchor,true,2))return __LINE__;
            const auto F=Map(P,Anchor,true,2,0.);
            if((P.X/R>.969&&F.Strength>.22)||(P.X/R<.72&&F.Strength<.99))return __LINE__;
            ++Rings;
        }
    }
    const char* Keys[]={"halcyon","bellows","cirrus","garland"};
    const int Expected[]={3552,3840,2616,3120};
    for(int C=0;C<4;++C)
    {
        std::ifstream In(std::string("../../../../Content/Models/night_")+Keys[C]+"_range.tri");
        if(!In)return __LINE__;
        int A=0,B=0,D=0,N=0;
        while(In>>A>>B>>D)
        {
            V P[3]{};
            for(auto& Q:P){In>>Q.X>>Q.Y>>Q.Z;Q=Q*.01;}
            if(!In)return __LINE__;
            for(auto& Q:P)if(std::hypot(Q.X,Q.Y)<150.||!Field(Q,Azimuth(P[0]),false,C))return __LINE__;
            ++N;
        }
        if(N!=Expected[C])return __LINE__;
        Terraces+=N;
    }
    for(int K=-1;K<=1;++K)
    {
        const double S=double(K);
        FExposure F;
        F.See({0.,0.,1.},{1.,0.,S},{0.,1.,S});
        F.See({0.,0.,1.},{-1.,0.,S},{0.,-1.,S});
        if(std::abs(F.Recess()-S)>.00001)return __LINE__;
    }
    std::printf("PASS Atlas ridge: %d terrain projections and %d archived terrace faces, both texture seams and lee terms\n",
           Rings,Terraces);
    return 0;
}
}
int main()
{
    int R=RidgeProbe::Check();
    if(R)std::printf("Atlas ridge failed line %d\n",R);
    return R?1:0;
}
