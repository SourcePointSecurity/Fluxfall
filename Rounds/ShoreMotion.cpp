#include "ShoreKinematics.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <fstream>
#include <algorithm>

struct FPerformance
{
    int Id=0;
    double Time=0,Air=0,Move=0,Stride=0,Pivot=0,FootZ[6]{},Settle=0,Joy=0,Call=0;
    double Yaw=0,Pitch=0,Wind=0,Strike=0,Flash=1,ArtLoad=0,ArtPulse=0,LinkLeft=0;
    bool Reduced=false;
};
static FPerformance Act(int Id,double T,bool Quiet)
{
    using namespace ShoreRig;
    FPerformance P;
    P.Id=Id;P.Reduced=Quiet;P.Time=T;
    auto Bell=[&](double At,double R){
        return Bound(1.-std::abs(T-At)/R,0.,1.);
    };
    P.Move=Bound((T-2.)*1.7,0.,1.)*Bound((5.2-T)*1.7,0.,1.);
    P.Pivot=Bell(5.,.9)*(Id%2==0?-1:1);P.Stride=std::fmod(T*2.4,1.);
    for(int J=0;J<6;J++)P.FootZ[J]=P.Move*2.15*std::sin(T*3.22+J);
    P.Air=Bell(4.,.4);P.Yaw=std::sin(T*Turn/5.)*31.;
    P.Pitch=std::sin(T*Turn/2.5)*12.;P.Settle=Bell(1.,.7);
    P.Joy=Bell(9.5,.5);P.Call=Bell(1.96,.29);
    P.Wind=Bell(5.8,.4);P.Strike=Bell(6.22,.34);
    P.ArtLoad=Bell(7.8,.72);P.ArtPulse=Bell(8.49,.58);P.LinkLeft=Bell(7.,.6);
    return P;
}
int main(int argc,char** argv)
{
    using namespace ShoreRig;
    std::ofstream output;
    if(argc>1){output.open(argv[1],std::ios::binary);assert(output.is_open());}
    int checks=0,motors=0,ground=0;
    for(int i=FirstID;i<=LastID;++i)
    {
        const auto& R=Shape(i);motors+=R.Num;
        assert(Known(i)&&R.Num>10&&R.Num<=MaxParts);
        for(int j=0;j<R.Num;++j)assert(R.Bone[j].Parent<j&&std::strlen(R.Bone[j].Key)<=44);
        for(int hz:{12,30,60,90,120,165,240})for(int q:{0,1})
        {
            for(int frame=0;frame<hz*10;++frame)
            {
                const FPerformance p=Act(i,double(frame)/hz,q!=0);
                const auto b=Solve(p);
                for(int n=0;n<R.Num;++n)
                {
                    const auto& j=b.J[n];
                    for(double v:{j.At.X,j.At.Y,j.At.Z,j.Pitch,j.Yaw,j.Roll,j.Size.X,j.Size.Y,j.Size.Z})
                    {
                        assert(std::isfinite(v)&&std::abs(v)<181.);
                        ++checks;
                        if(hz==30&&!q&&output.is_open()){
                            const float scalar=static_cast<float>(v);
                            output.write(reinterpret_cast<const char*>(&scalar),sizeof(scalar));
                        }
                    }
                    assert(j.Size.X>0&&j.Size.Y>0&&j.Size.Z>0);
                    if(R.Bone[n].Kind==EPart::Arm)
                    {
                        const auto& shin=b.J[n+1];
                        const auto& toe=b.J[n+2];
                        assert((j.Place({10,0,0})-shin.At).Size()<1.e-5);
                        assert((shin.Place({10,0,0})-toe.At-V{0,0,1.23}).Size()<1.e-5);
                        assert(toe.At.Z>0&&toe.At.Z<18.);
                        ++ground;
                    }
                }
            }
        }
    }
    if(output.is_open()){output.flush();assert(output.good());}
    assert(motors==244&&ground>190000);
    std::printf("ShoreMotion PASS 10 species %d motors %d transforms checked, %d complete foot chains, 12-240 Hz, two motion modes\n",motors,checks,ground);
}
