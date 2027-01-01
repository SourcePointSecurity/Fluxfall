#include "FairwindRules.h"
#include "BreakshoreRules.h"
#include <cassert>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <tuple>
namespace
{
using namespace Fairwind;
void Position(FPosition V){
    assert(V.Model>=0&&V.Model<End&&V.Size>0.70&&V.Size<2.5);
    assert(std::isfinite(V.X+V.Y+V.Z+V.Pitch+V.Yaw+V.Roll));
    assert(std::hypot(V.X,V.Y)>21200.&&std::hypot(V.X,V.Y)<67000.);
    assert(std::abs(V.Roll)<=20.3&&std::abs(V.Pitch)<=4.);
}
void Travel(FPosition A,FPosition B,double Step,double Peak){
    double X=(B.X-A.X)/Step,Y=(B.Y-A.Y)/Step,Z=(B.Z-A.Z)/Step;
    const double Speed=std::sqrt(X*X+Y*Y+Z*Z);
    assert(Speed<=Peak&&Speed>34.);
    double Dot=X*std::cos(A.Yaw*Rad)+Y*std::sin(A.Yaw*Rad);
    assert(Dot/std::hypot(X,Y)>.99971);
    const double Turn=std::remainder(B.Yaw-A.Yaw,360.)/Step;
    assert(std::abs(Turn)<12.);
}
}
int main()
{
    using namespace Fairwind;
    static_assert(Finish(Karst,0x153448,5804.)==0&&Finish(Tug,0x153448,1.)==32);
    static_assert(Finish(Cutter,0xFCEDCB,850.)==64&&Finish(Zeppelin,0xECA843,40.)==96);
    static_assert(Finish(Caldera,0xFFBA59,1212.)==128&&Finish(Citadel,0x7DEBEF,256.)==160);
    for(int Mode=0;Mode<6;++Mode){
        for(double Quantisation:{-.48,.0,.48}){
            const double Sample=std::clamp((32.*Mode+Quantisation)/255.,0.,1.);
            assert(std::round(Sample*7.96875)==Mode);
        }
    }
    int Seaside=0,Visits=0,Bodies=0,Peak=0;
    std::set<int> Studied;
    std::set<std::tuple<int,int,int>> Skyline;
    for(int D=0;D<Breakshore::Count;++D){
        int Sea=Breakshore::Coast(D);
        if(Sea)++Seaside;
        for(int Sparse:{0,1}){
            const FPlan P{D,Sea,D%3,bool(Sparse)};
            int Total=0;
            if(Sea&&!Sparse){
                auto First=Reef(P,0);auto Boat=Sailing(P,0,0.,1.);
                Skyline.emplace(First.Model,int(First.X),int(Boat.Y));
            }
            for(int I=0;I<P.RockCount();++I){
                const FPosition R=Reef(P,I);Position(R);
                Studied.insert(R.Model);Total+=Faces[R.Model];
                for(int J=0;J<I;++J){
                    const auto Other=Reef(P,J);
                    assert(std::hypot(R.X-Other.X,R.Y-Other.Y)>13000.);
                }
            }
            for(int I=0;I<P.Sails();++I)Total+=Faces[Sailing(P,I,0.,1.).Model];
            for(int I=0;I<P.Wings();++I)Total+=Faces[FromAbove(P,I,0.,1.).Model];
            if(!Sea)assert(Total<1300);
            assert(Total<=(Sparse?11200:31600));
            Peak=std::max(Peak,Total);
            if(!Total)continue;
            ++Visits;
            for(int K=0;K<1008;++K){
                const double T=K*.281865;
                const double Dt=1./(K%3==1?30:K%3==2?60:144);
                const double Wind=K%4==0?.24:K%4==1?.69:K%4==2?1.06:1.32;
                for(int I=0;I<P.Sails();++I){
                    const auto V=Sailing(P,I,T,Wind);Position(V);
                    Travel(V,Sailing(P,I,T+Dt,Wind),Dt,425.);
                    assert(std::abs(V.Z+60)<36.);
                    for(int J=0;J<P.RockCount();++J){
                        const auto Shore=Reef(P,J);
                        assert(std::hypot(Shore.X-V.X,Shore.Y-V.Y)>11000.);
                    }
                    // Keep well clear of the three original nearby mooring piers.
                    const double A=I*Pi*.5;
                    const double X=V.X*std::cos(A)+V.Y*std::sin(A);
                    const double Y=-V.X*std::sin(A)+V.Y*std::cos(A);
                    for(int J=0;J<3;++J){
                        const double R=12745.+J*5727.+297.*((J+I+Breakshore::Region(D))%4);
                        const double Y0=(J==0?6811.:J==1?-9612.:13272.)+I*557.;
                        assert(std::hypot(R-X,Y-Y0)>4580.);
                    }
                    Studied.insert(V.Model);++Bodies;
                }
                for(int I=0;I<P.Wings();++I){
                    auto V=FromAbove(P,I,T,Wind);Position(V);
                    assert(V.Z>6000.&&V.Z<10120.);
                    Travel(V,FromAbove(P,I,T+Dt,Wind),Dt,635.);
                    Studied.insert(V.Model);++Bodies;
                }
            }
        }
    }
    assert(Seaside==30&&Visits==480&&Studied.size()==11&&Skyline.size()==30);
    std::printf("Fairwind PASS districts=450 maritime=%d models=%zu silhouettes=%zu faceBudget=%d positions=%d\n",Seaside,Studied.size(),Skyline.size(),Peak,Bodies);
}
