// Portable C++20 check and exact Blender key sampler.
#include "HighcourtArt.inl"
#include "MaelKinetics.h"
#include "SummitAct.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace HighcourtArt::Motion;
static int Boss=-1;
static void Check(bool Condition,int Line)
{
    if(!Condition){
        std::fprintf(stderr,"Highcourt art failure, boss %d, invariant at line %d\n",Boss,Line);
        std::exit(1);
    }
}
#define HC_CHECK(condition) Check(bool(condition),__LINE__)

static double Rise(double T,double Start,double Peak,double End)
{
    if(T<Start||T>End)return 0.;
    return T<Peak?Ease((T-Start)/(Peak-Start)):Ease((End-T)/(End-Peak));
}
static double Delta(const FKey& A,const FKey& B)
{
    auto Angle=[](double V){return std::abs(std::remainder(V,360.));};
    return std::max({Angle(A.Pitch-B.Pitch),Angle(A.Yaw-B.Yaw),Angle(A.Roll-B.Roll),
        std::abs(A.X-B.X),std::abs(A.Y-B.Y),std::abs(A.Z-B.Z)});
}
// A shared 30 Hz study clip drives the five portable host solvers.
// Keep these records separate from the 743 attachment tracks so the
// artist can inspect either body or armor animation in isolation.
static int EmitHosts()
{
    MaelKinetics::FPose Arms[2];
    SummitAct::FPose Kings[3];
    float Input[5]={},Cover[4]={},Goal[4]={};
    constexpr double Dt=1./30;
    int Rows=0;
    for(int N=0;N<=150;++N){
        const double T=N*Dt;
        const double Tell=Rise(T,.35,1.35,1.57)+Rise(T,2.55,3.15,3.39);
        const double Open=Rise(T,1.66,2.06,2.51)+Rise(T,3.63,4.1,4.91);
        const double Hit=Rise(T,1.42,1.56,1.88)+Rise(T,3.2,3.31,3.57);
        const double Hot=Rise(T,2.37,3.13,3.98);
        const int Phase=T<1.9?0:T<3.4?1:2;
        Follow(Input,Cover,Goal,Tell,Hit,Open,Hot,Phase,Dt,N==0);
        std::printf("0 %d -1 %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %d %.8g %.8g\n",N,
            Input[0],Input[1],Input[2],Input[3],Input[4],Tell,Hit,Open,Hot,Phase,T,Dt);
        ++Rows;
        for(int K=0;K<2;++K){
            auto& Out=Arms[K];
            MaelKinetics::FState I;
            I.Kraken=K==0;
            I.Rage=Phase!=0;
            I.Time=float(T);
            I.Step=I.Time*5.4f;
            I.Walk=.22f+.38f*std::cos(I.Time*4.f)*std::cos(I.Time*4.f);
            I.Aim=-7.f+3.f*std::sin(I.Time*3.68f);
            const int Want=I.Kraken?3:7;
            I.Cast=(I.Kraken?1:4)+(Phase>0?1:0);
            I.Want=Want;
            I.Lit=(Tell>.001||Hit>.01)?Want:0;
            I.Broken=Open>.16?Want:0;
            I.Charge=float(Tell);I.Raise=float(Hit);I.Open=float(Open);
            MaelKinetics::Solve(I,Out,float(Dt));
            const int Count=I.Kraken?40:34;
            for(int J=0;J<Count;++J){
                const auto& A=Out.J[J];
                HC_CHECK(A.Sx>0&&A.Sy>0);
                const int C=I.Kraken?(J==21?0:J==27?1:J==1?2:J==2?3:-1):
                    (J==12?0:J==18?1:J==24?2:J==1?3:-1);
                using V=MaelKinetics::V3;
                V Glow{};
                if(C>=0){
                    const bool Eye=C==(I.Kraken?2:1);
                    const bool Off=(I.Broken&(1<<C))!=0;
                    const bool Lit=(I.Lit&(1<<C))!=0;
                    Glow=Eye&&Open>.01?V{.64f,1.f,.99f}*5.8f:
                        C==3&&I.Rage?V{1.f,.075f,.021f}*3.4f:
                        Off?V{.057f,.057f,.069f}:
                        I.Raise>.12f&&(I.Want&(1<<C))?V{1.f,.075f,.021f}*4.f:
                        Lit&&C<3?V{1.f,.64f,.082f}*(3.2f+4*Out.Active[C]):
                        (I.Kraken?V{.08f,.78f,1.f}:V{.05f,1.f,.55f})*1.48f;
                }
                std::printf("%d %d %d %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g\n",
                    I.Kraken?11:21,N,J,A.P.X,A.P.Y,A.P.Z,A.Pitch,A.Yaw,A.Roll,A.Sx,A.Sy,A.Sy,Glow.X,Glow.Y,Glow.Z);
                ++Rows;
            }
        }
        for(int K=0;K<3;++K){
            auto& Out=Kings[K];
            SummitAct::FState I;
            I.Kind=33+K;I.Age=float(T);I.Phase=Phase;
            I.Step=I.Age*5.4f;I.Stride=.52f+.3f*std::sin(I.Age*2.1f);
            I.Aim=-3.f+4.f*std::sin(I.Age*1.77f);
            I.Charge=float(Tell);I.Open=Open>.035?float(Open):0.f;
            I.Strike=float(Hit*.42);
            I.Tell=I.Open>0?5:(Tell>.001||I.Strike>.01f)?(Phase?4:3):0;
            I.Lit=I.Tell==3||I.Tell==4?3:0;
            I.Broken=I.Open>0?3:0;
            SummitAct::Solve(I,Out,float(Dt));
            for(int J=0;J<SummitAct::Parts(I.Kind);++J){
                const auto& A=Out.J[J];
                HC_CHECK(A.X>0&&A.Y>0&&A.Z>0);
                const auto Glow=SummitAct::Channel(J)>=0?SummitAct::Signal(I,Out,J).Color:SummitAct::V{};
                std::printf("%d %d %d %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g\n",
                    I.Kind,N,J,A.P.X,A.P.Y,A.P.Z,A.Pitch,A.Yaw,A.Roll,A.X,A.Y,A.Z,Glow.X,Glow.Y,Glow.Z);
                ++Rows;
            }
        }
    }
    HC_CHECK(Rows==(1+40+34+27+25+29)*151);
    return 0;
}
int main(int argc,char** argv)
{
    if(argc==2&&std::strcmp(argv[1],"--ensemble")==0)return EmitHosts();
    const bool Write=argc==2&&std::strcmp(argv[1],"--keys")==0;
    int Actors=0,Frames=0,Joints=0,Moving=0,Guarded=0,Triangles=0;
    double LargestStep=0;
    constexpr int Families[]={5,6,11,12,13,14,21,22,23,24,25,26,30,31,32,33,34,35};
    HC_CHECK(!Valid(-1)&&!Valid(36));
    std::array<int,6> Motif{};
    for(Boss=0;Boss<Cast;++Boss){
        const FCard& C=Cards[Boss];
        HC_CHECK(Valid(Boss)&&C.Count>=8&&C.Count<=MaxLinks);
        HC_CHECK(C.Chassis==Families[Boss<30?Boss%15:15+Boss%3]);
        HC_CHECK(C.Element>=0&&C.Element<6);
        ++Motif[C.Element];
        for(int A=0;A<14;++A)
            for(int B=0;B<A;++B)HC_CHECK(C.Ink[A]!=C.Ink[B]);
        int Faces=0,Sections=0,Flags=0;
        for(int J=0;J<C.Count;++J){
            const FLink& L=C.Link[J];
            HC_CHECK(L.Parent>=-1&&L.Parent<J&&L.Socket>=0&&L.Socket<55);
            HC_CHECK(L.Parent<0||L.Socket==C.Link[L.Parent].Socket);
            HC_CHECK(L.Delay>=0.&&L.Delay<1.&&L.Rate>0.);
            HC_CHECK(L.Sections>0&&L.Sections<=3&&L.Count>=12&&L.Count<19500);
            Faces+=L.Count;
            Sections+=L.Sections;
            Flags|=L.Mask;
            if(L.Mask){
                const float Off[4]={},On[4]={1,1,1,1},Input[5]={};
                const auto Rest=Sample(L,0,0,Input,Off);
                const auto Clear=Sample(L,0,0,Input,On);
                HC_CHECK(Delta(Rest,Clear)>1.);
                ++Guarded;
            }
        }
        HC_CHECK(Faces==C.Triangles&&Sections==C.Sections&&Faces>8000);
        HC_CHECK((Flags&7)==7);
        for(int Sector=0;Sector<4;++Sector){
            const auto Box=Clearance(C,Sector);
            HC_CHECK(Box.Half.X>0&&Box.Half.Y>0&&Box.Half.Z>0);
            HC_CHECK(Sector!=0||Box.Center.Y<0.);
            HC_CHECK(Sector!=1||Box.Center.Y>0.);
            HC_CHECK(Sector!=2||Box.Center.Z>0.);
            HC_CHECK(Sector!=3||Box.Center.X<0.);
        }
        Triangles+=Faces;
        ++Actors;
        bool Live[MaxLinks]={};
        for(int Fps:{30,60,120,144}){
            if(Write&&Fps!=30)continue;
            for(int Test=0;Test<(Write?1:5);++Test){
                float Input[5]={},Cover[4]={},Goal[4]={};
                FKey Last[MaxLinks]{};
                double Rotor=0.;
                const double Dt=1./Fps;
                for(int N=0;N<=Fps*5;++N){
                    ++Frames;
                    const double T=N*Dt;
                    const double Tell=Rise(T,.35,1.35,1.57)+Rise(T,2.55,3.15,3.39);
                    const double Open=Rise(T,1.66,2.06,2.51)+Rise(T,3.63,4.1,4.91);
                    const double Hit=Rise(T,1.42,1.56,1.88)+Rise(T,3.2,3.31,3.57);
                    const double Hot=Rise(T,2.37,3.13,3.98);
                    for(int S=0;S<4;++S)
                        Goal[S]=Test&&(Test-1==S||T>2.5)&&T>.42&&T<=3.7?1.f:0.f;
                    Follow(Input,Cover,Goal,Tell,Hit,Open,Hot,T<1.9?0:T<3.4?1:2,Dt,N==0);
                    if(N)Rotor+=Dt*Rate(Input);
                    for(float V:Input)HC_CHECK(V>=0.f&&V<=1.f);
                    for(float V:Cover)HC_CHECK(V>=0.f&&V<=1.f);
                    if(Test&&T>3.3&&T<3.6)for(float V:Cover)HC_CHECK(V>.99f);
                    if(T>4.97)for(float V:Cover)HC_CHECK(V<.01f);
                    for(int J=0;J<C.Count;++J){
                        ++Joints;
                        auto Pose=Sample(C.Link[J],T,Rotor,Input,Cover);
                        HC_CHECK(std::isfinite(Pose.Pitch+Pose.Yaw+Pose.Roll+Pose.X+Pose.Y+Pose.Z));
                        HC_CHECK(std::abs(Pose.X)<900&&std::abs(Pose.Y)<900&&std::abs(Pose.Z)<900);
                        if(N){
                            double Change=Delta(Pose,Last[J]);
                            HC_CHECK(Change<73.);
                            LargestStep=std::max(Change,LargestStep);
                            if(Change>.0001)Live[J]=true;
                        }
                        Last[J]=Pose;
                        if(Write)std::printf("%d %d %d %.7g %.7g %.7g %.7g %.7g %.7g\n",Boss,N,J,
                            Pose.Pitch,Pose.Yaw,Pose.Roll,Pose.X,Pose.Y,Pose.Z);
                    }
                }
            }
        }
        int Count=0;
        for(int I=0;I<C.Count;++I)if(Live[I])++Count;
        HC_CHECK(Count>=5);
        Moving+=Count;
    }
    for(int Count:Motif)HC_CHECK(Count>=5);
    std::fprintf(stderr,"Highcourt art PASS rigs=%d triangles=%d poses=%d samples=%d driven=%d folding=%d largestStep=%.3f\n",
        Actors,Triangles,Frames,Joints,Moving,Guarded,LargestStep);
}
