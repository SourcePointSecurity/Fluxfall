#include "SailMotion.h"
#include "AttireRules.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <vector>
#include <cstdio>
#include <limits>

namespace
{
void RequireSame(const Mainsail::FShape& A,const Mainsail::FShape& B)
{
    assert(A.Drag==B.Drag&&A.Side==B.Side&&A.Rise==B.Rise&&A.Twist==B.Twist);
    assert(A.X==B.X&&A.Y==B.Y&&A.Wave==B.Wave&&A.Curl==B.Curl);
}
struct Point {double X,Y,Z;};
double CheckGarment(int Index,unsigned& Vertices,unsigned& Pins)
{
    namespace fs=std::filesystem;
    const int Id=FluxAttire::Item(FluxAttire::Cloak,Index);
    char Name[64]{};
    std::snprintf(Name,sizeof(Name),"suit_gear_%03d.tri",Id);
    auto File=fs::path(__FILE__).parent_path().parent_path()/"Content"/"Models"/Name;
    std::ifstream In(File);
    assert(In);
    int R,G,B;
    std::vector<Point> Shape;
    double Length=0.;
    while(In>>R>>G>>B)for(int J=0;J<3;++J){
        Point P{};
        In>>P.X>>P.Y>>P.Z;
        assert(In);
        Length=std::max(Length,-P.Z);
        Shape.push_back(P);
    }
    assert(In.eof()&&Shape.size()>8000&&Length>=61.&&Length<=124.);
    using namespace Mainsail;
    FMotion Wind;
    for(int J=0;J<80;++J)Wind.Step(1./30.,J*7.,650.,401.,452.,.89,1.42,1.,true);
    for(const auto& P:Shape){
        const auto T=Weight(P.Z,Length);
        auto Move=Sample(Wind.Now,P.Y/37.,T);
        assert(T>=0.&&T<=1.);
        if(P.Z>=-12.){assert(!Move.X&&!Move.Y&&!Move.Z);++Pins;}
        for(double H:{66.,80.,104.,127.,134.,146.}){
            assert(H+P.Z*Fit(H,Length)+Move.Z>=5.999);
        }
        ++Vertices;
    }
    return Length;
}
}
int main(){
    using namespace Mainsail;
    unsigned Count=0,Vertices=0,Pins=0,Frames=0;
    double High=0.;
    for(int I=0;I<20;++I)CheckGarment(I,Vertices,Pins);
    for(int Hz:{12,15,20,24,30,45,60,75,90,120,144,165,240}){
        FMotion Test;
        double Dt=1./Hz;
        for(int J=0;J<48*Hz;++J){
            const double T=J*Dt;
            double Yaw=std::remainder(T*360.*std::sin(T*.81),360.);
            const bool Cold=J%233==0;
            const auto Previous=Test.Now;
            const bool Start=!Test.Awake;
            Test.Step(Dt,Yaw,799.*std::sin(T*7.),1191.*std::cos(T*3.4),640.*std::sin(T*.77),
                      Unit(T*.57-1.),1.3+1.1*std::sin(T*3.2),J%19<6, !Cold);
            const auto& Q=Test.Now;
            if(Cold){RequireSame(Q,FShape{});RequireSame(Test.Before,FShape{});}
            else RequireSame(Test.Before,Start?Q:Previous);
            for(int X=-4;X<=4;++X)for(int Y=0;Y<=20;++Y){
                auto P=Sample(Q,X/4.,Y/20.);
                if(!Y)assert(!P.X&&!P.Y&&!P.Z);
                const double Radius=std::sqrt(P.X*P.X+P.Y*P.Y+P.Z*P.Z);
                if(Radius>High)High=Radius;
                assert(P.X*Q.X+P.Y*Q.Y<1.e-8&&Radius<48.&&P.Z>=0.&&P.Z<=22.);
                ++Count;
            }
            ++Frames;
        }
        Test.Step(0.,13.,0.,0.,0.,0.,1.,0.,true);
        RequireSame(Test.Now,Test.Before);
        Test.Step(Dt,0.,std::numeric_limits<double>::quiet_NaN(),0.,0.,0.,1.,0.,true);
        assert(!Test.Awake);
        RequireSame(Test.Now,FShape{});
        Test.Step(Dt,179.,0.,0.,0.,0.,1.,0.,true);
        Test.Step(Dt,-179.,0.,0.,0.,0.,1.,0.,true);
        assert(Test.Now.Twist>0.);
        Test.Sleep();
        assert(!Test.Awake);
    }
    assert(Pins>8000&&High>=24.);
    std::printf("Mainsail PASS cloaks=20 vertices=%u pinned=%u frames=%u samples=%u max=%.2f rates=13\n",
        Vertices,Pins,Frames,Count,High);
}
