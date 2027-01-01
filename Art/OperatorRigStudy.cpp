#include "OperatorKinetics.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>

using namespace OperatorKinetics;
static double Norm(V P){return std::sqrt(P.X*P.X+P.Y*P.Y+P.Z*P.Z);}
int main(int argc,const char* const* argv)
{
    // Blender importers for Operators48 keep their established range.
    const bool Keel=argc==2&&(!std::strcmp(argv[1],"--keel-poses")||!std::strcmp(argv[1],"--keels"));
    const bool Original=argc==2&&(!std::strcmp(argv[1],"--display")||!std::strcmp(argv[1],"--pose"));
    const int From=Keel?0:First;
    const int Until=Keel?11:Original?47:Last;
    if(argc==2&&std::strcmp(argv[1],"--display")==0)
    {
        for(int H=From;H<=Until;++H)for(int I=0;I<130;++I)
        {
            const double T=I*.1;
            const auto A=Preview(H,T+H*13.8,T,0.);
            for(int J=0;J<=Joints;++J)
            {
                const auto P=J<Joints?A.Rig.Point(J):V{0.,0.,A.Floor+49.};
                const auto B=J<Joints?A.Rig.Rotation(J):Q{};
                std::printf("%d %d %d %d %.6f %.7f %.7f %.7f %.8f %.8f %.8f %.8f\n",
                    H,I,J,A.Motion,A.Act,P.X,P.Y,P.Z,B.X,B.Y,B.Z,B.W);
            }
        }
        return 0;
    }
    const bool Save=argc==2&&(!std::strcmp(argv[1],"--pose")||!std::strcmp(argv[1],"--keel-poses"));
    constexpr int Frames[]={80,24,40};
    int Poses=0,Plants=0,Checks=0;
    assert(!Accept(-1)&&!Accept(21)&&Accept(48)&&Accept(59)&&!Accept(60)&&Accept(0)&&Accept(11)&&!Accept(12));
    assert(Sample(22,2,std::numeric_limits<double>::infinity()).Local[5].Parent==-1);
    for(int H=From;H<=Until;++H)for(int M=0;M<3;++M)
    {
        const int N=Save?Frames[M]:300;
        const int Offset=M==0?0:M==1?Frames[0]:Frames[0]+Frames[1];
        const double Period=Duration(H,M);
        FFrame Prev=Sample(H,M,-Period/N);
        double Nod=0,Span=0;
        for(int I=0;I<N;++I)
        {
            ++Poses;
            const FFrame Pose=Sample(H,M,Period*I/N);
            const FFrame Loop=Sample(H,M,Period*(I+N)/N);
            for(int J=0;J<Joints;++J)
            {
                ++Checks;
                const auto& [Parent,P,A]=Pose.Local[J];
                assert((Parent>=0||J==0)&&Parent<J);
                assert(std::abs(A.X*A.X+A.Y*A.Y+A.Z*A.Z+A.W*A.W-1.)<1e-9);
                assert(Norm(Pose.Point(J))<295.);
                assert(Norm(Pose.Point(J,{2,1,6})-Loop.Point(J,{2,1,6}))<1e-6);
                const V Point=Pose.Point(J,{0,0,5});
                const double Step=Norm(Point-Prev.Point(J,{0,0,5}));
                if(!Save)assert(Step<9.5);
                if(J==1)Nod+=Step;
                if(J==10)Span+=Step;
                if(Save)std::printf("%d %d %d %d %.7f %.7f %.7f %.8f %.8f %.8f %.8f\n",
                    H,I+Offset,J,Parent,P.X,P.Y,P.Z,A.X,A.Y,A.Z,A.W);
            }
            if(M!=0)
            {
                const double SoleL=Pose.Point(14).Z-10.5,SoleR=Pose.Point(17).Z-10.5;
                assert(SoleL>=-1.e-5&&SoleR>=-1.e-5);
                if(M==1)
                {
                    assert(std::abs(SoleL)<1.e-5||std::abs(SoleR)<1.e-5);
                    ++Plants;
                }
            }
            Prev=Pose;
        }
        assert(Nod>.5&&Span>10.);
    }
    int Displays=0;
    if(!Save)for(int H=From;H<=Until;++H)
    {
        const double Start=H*13.8;
        auto Prior=Preview(H,Start,0,0);
        int Seen=0;
        for(int I=1;I<=13*144;++I)
        {
            const double T=I/144.;
            const auto Current=Preview(H,Start+T,T,0);
            const auto Zoomed=Preview(H,Start+T,T,.8);
            assert(Zoomed.Act==0&&Current.Act>=0&&Current.Act<=1);
            assert(std::abs(Current.Floor+138.)<1.);
            Seen|=1<<Current.Motion;
            for(int J=0;J<Joints;++J)
            {
                const auto Q=Current.Rig.Rotation(J);
                assert(std::abs(Q.X*Q.X+Q.Y*Q.Y+Q.Z*Q.Z+Q.W*Q.W-1.)<1.e-7);
                const V A=Current.Rig.Point(J,{0,0,4});
                const V B=Prior.Rig.Point(J,{0,0,4});
                assert(Norm(A-B)<10.);
            }
            Prior=Current;++Displays;
        }
        assert(Seen==7);
    }
    if(!Save)std::printf("OperatorRigStudy PASS heroes=%d moves=3 poses=%d links=%d planted=%d previews=%d\n",Until-From+1,Poses,Checks,Plants,Displays);
}
