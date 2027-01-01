// Portable test for the real packed clips and the exact deck movement sampler.
// Optional --poses writes local XYZ and quaternion in XYZW order for Blender.
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include "Deckhands.h"

namespace Motion
{
using TCHAR=char;
using int32=std::int32_t;
#define TEXT(Value) Value
struct FJointKey{std::int16_t X,Y,Z,QX,QY,QZ,QW;};
struct FClip{const FJointKey* Data;int Frames;float Duration;};
#include "AfterimageMotion.inl"
#include "SolsticeMotion.inl"
#include "FurnaceMotion.inl"
#include "FireflyMotion.inl"
#include "SunprintMotion.inl"
#include "DeckhandsTrim.inl"
#undef TEXT
constexpr const FClip* Track[]={Clips[0],Clips[1],SolClips[0],SolClips[1],FoundryClips[0],
    FoundryClips[1],FoxbellClips[0],FoxbellClips[1],SunprintClips[0],SunprintClips[1]};
constexpr const TCHAR* const* Bind[]={Mesh0,Mesh1,SolMesh0,SolMesh1,FoundryMesh0,FoundryMesh1,
    FoxbellMesh0,FoxbellMesh1,SunprintMesh0,SunprintMesh1};
static_assert(std::size(Trim)==Deckhands::Count&&std::size(Stands)==Deckhands::Count&&
    std::size(Track)==Deckhands::Count&&std::size(Parents)==Deckhands::Joints);
}
namespace
{
using Deckhands::Q;
using Deckhands::V;
using Deckhands::FFrame;
using Deckhands::Stage;
using Deckhands::ReadPose;
using Deckhands::Joints;
using Deckhands::Magnitude;
constexpr double Precision=1.e-6;
int Samples=0,Exact=0,Active=0,Planted=0,Views=0;

double Dot(Q A,Q B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z+A.W*B.W;}
V Relative(const FFrame& Frame,int Part)
{
    return Frame.Rotation(0).Inv().Transform(Frame.Point(Part)-Frame.Point(0));
}
void Check(bool Good,int I,double T,const char* What,double Value=0.)
{
    if(Good)return;
    std::cerr<<"Deckhands failure pilot="<<I+12<<" t="<<T<<" "<<What<<" value="<<Value<<'\n';
    std::exit(1);
}
std::vector<V> Load(const char* Name)
{
    std::ifstream F("Content/Models/"+std::string(Name)+".tri");
    std::vector<V> Vertices;
    int R,G,B;
    while(F>>R>>G>>B)
    {
        assert(R>=0&&G>=0&&B>=0&&R<256&&G<256&&B<256);
        for(int K=0;K<3;++K)
        {
            V P;
            F>>P.X>>P.Y>>P.Z;
            assert(F&&std::isfinite(Magnitude(P)));
            Vertices.push_back(P);
        }
    }
    assert(F.eof()&&!Vertices.empty()&&Vertices.size()%3==0);
    return Vertices;
}
using Meshes=std::array<std::vector<V>,Joints+1>;
Meshes Visual(int I)
{
    Meshes Geometry;
    for(int J=0;J<=Joints;++J)
    {
        auto& Part=Geometry[J];
        const char* Name=J==Joints?Motion::Stands[I]:J>=12?Motion::Trim[I][J-12]:Motion::Bind[I][J];
        Part=Load(Name);
        std::sort(Part.begin(),Part.end(),[](V A,V B){
            return A.X!=B.X?A.X<B.X:A.Y!=B.Y?A.Y<B.Y:A.Z<B.Z;
        });
        Part.erase(std::unique(Part.begin(),Part.end(),[](V A,V B){
            return A.X==B.X&&A.Y==B.Y&&A.Z==B.Z;
        }),Part.end());
    }
    return Geometry;
}
void Inspect(int I,double Time,const Deckhands::FPreview& StagePose,const Meshes& Art,bool Zoom)
{
    using OperatorKinetics::Rad;
    const double Push=std::max(0.,1.-4.5*Time);
    const double Settle=Push*Push;
    std::vector<V> World;
    World.reserve(10000);
    for(int J=0;J<=Joints;++J)
    {
        if(Zoom&&J!=1)continue;
        const V Pos=J==Joints?V{0,0,StagePose.Floor+49.}:StagePose.Rig.Point(J);
        const Q Rot=J==Joints?Q{}:StagePose.Rig.Rotation(J);
        for(auto P:Art[J])World.push_back(Rot.Transform(P)+Pos);
    }
    for(int Step=-12;Step<15;++Step)
    {
        const double Yaw=Step<12?Step*15.:Step==12?-19.:Step==13?-13.:-7.;
        const auto Fit=Deckhands::Frame(I+12,Yaw,Settle,Zoom?1.:0.,StagePose.Act);
        for(const double Ratio:{1.,1.34375,2.})
        {
            // In the 1280 x 720 design coordinates, these correspond to a
            // standard window, a 3440 x 1440 monitor and a double-wide view.
            const double Focal=Ratio*640./std::tan(28.*Rad);
            const double Turn=std::atan2(-Fit.Across,-Focal)+(Yaw+9.*Settle)*Rad;
            const double S=std::sin(Turn)*Fit.Size,C=std::cos(Turn)*Fit.Size;
            for(const auto& P:World)
            {
                const double Z=1.+(C*P.X-S*P.Y)/Focal;
                const double X=Fit.Across+S*P.X+C*P.Y,Y=Fit.Lift+Fit.Size*P.Z;
                // Keep the film, gesture arrows, tile grid and detail panel
                // clear. At full zoom the head is the inspection target.
                if(Z<=0.||X<140.*Z||X>547.*Z||Y>263.*Z||Y< -168.*Z)
                {
                    std::cerr<<"heading="<<Yaw<<" x="<<640.+X/Z<<" y="<<360.-Y/Z
                             <<" ratio="<<Ratio<<" zoom="<<Zoom<<'\n';
                    Check(false,I,Time,"turntable framing");
                }
            }
            ++Views;
        }
    }
}
using Pad=std::array<V,3>;
bool OnDeck(const std::vector<Pad>& Top,V Foot)
{
    // Test the actual top faces. The badge recess and the skater's wide
    // outriggers would be invisible to a simple bounding box check.
    auto Area=[](V A,V B){return A.X*B.Y-A.Y*B.X;};
    for(const auto& P:Top)
    {
        const V A=P[1]-P[0],B=P[2]-P[0],Point=Foot-P[0];
        const double Den=Area(A,B);
        if(std::abs(Den)<1.e-8)continue;
        const double X=Area(Point,B)/Den,Y=Area(A,Point)/Den;
        if(X>=-Precision&&Y>=-Precision&&X+Y<=1.+Precision)return true;
    }
    return false;
}
void Export(std::ofstream& Out,int I,int Frame,const FFrame& Pose)
{
    Out<<I+12<<' '<<Frame;
    for(const auto& Joint:Pose.Local)
    {
        const auto P=Joint.At;
        const auto R=Joint.Rot;
        Out<<' '<<P.X<<' '<<P.Y<<' '<<P.Z<<' '<<R.X<<' '<<R.Y<<' '<<R.Z<<' '<<R.W;
    }
    Out<<'\n';
}
void Test(int I,std::ofstream& Output)
{
    using namespace Motion;
    const int Hero=I+12;
    const auto* C=Track[I];
    Check(Deckhands::Accept(Hero),I,0.,"roster");
    Check(std::string(Bind[I][0]).starts_with("deck_"),I,0.,"body");
    for(int J=0;J<Joints;++J)Check(Parents[J]<J&&*Bind[I][J],I,0.,"joint tree");
    const auto& Left=Load(Trim[I][2]);
    const auto& Right=Load(Trim[I][5]);
    const auto& Dais=Load(Stands[I]);
    const auto Geometry=Visual(I);
    double Surface=-1000.;
    for(auto P:Dais)Surface=std::max(P.Z,Surface);
    Check(std::abs(Surface+49.)<.0001,I,0.,"stage top",Surface);
    std::vector<Pad> Top;
    for(std::size_t J=0;J<Dais.size();J+=3)
        if(Dais[J].Z==Surface&&Dais[J+1].Z==Surface&&Dais[J+2].Z==Surface)
            Top.push_back(Pad{Dais[J],Dais[J+1],Dais[J+2]});
    Check(!Top.empty(),I,0.,"solid landing");
    const auto Home=Stage(Hero,0.,0.,0.,C,Parents);
    double Reach=0.,Stride=0.,Step=0.,Spin=0.,Nearest=1000.,Born=1000.,Air=0.,StaticRise=0.;
    for(int Mode=0;Mode<8;++Mode)
    {
        const double Zoom=Mode>=6?.72:Mode%3*.19;
        const double Began=Mode%2?.23:Mode%4==0?0.:11.94;
        FFrame Last;
        for(int K=0;K<=13*120;++K)
        {
            const double T=K/120.;
            const auto R=Stage(Hero,T+Began,T,Zoom,C,Parents);
            const auto& Rig=R.Rig;
            ++Samples;
            Check(R.Act>=0.&&R.Act<=1.&&R.Floor==-138.,I,T,"motion bounds");
            if(Zoom>=.72)Check(R.Act==0.&&!R.Motion,I,T,"zoom enters motion");
            const auto Idle=ReadPose(C[0],T+Began,Parents);
            for(int J=0;J<Joints;++J)
            {
                const auto P=Rig.Point(J);
                const auto Rot=Rig.Rotation(J);
                Check(Rig.Local[J].Parent==Parents[J],I,T,"socket",J);
                Check(std::isfinite(Magnitude(P))&&Magnitude(P)<400.&&std::abs(Dot(Rot,Rot)-1.)<Precision,I,T,"transform",J);
                if(R.Act==0.&&J!=0)
                {
                    Check(Magnitude(Idle.Local[J].At-Rig.Local[J].At)<Precision&&
                        std::abs(Dot(Idle.Local[J].Rot,Rig.Local[J].Rot)-1.)<Precision,I,T,"idle drift",J);
                }
                if(K!=0)
                {
                    const double Distance=Magnitude(P-Last.Point(J));
                    const double Angle=std::acos(std::min(1.,std::abs(Dot(Rot,Last.Rotation(J)))))*2.;
                    Step=std::max(Step,Distance);
                    Spin=std::max(Spin,Angle);
                    Check(Distance<20.&&Angle<.62,I,T,"discontinuous pose",J);
                }
            }
            for(int Joint:{12,15})
            {
                Check(std::abs(Magnitude(Rig.Point(Joint+1)-Rig.Point(Joint))-39.)<Precision,I,T,"thigh length");
                Check(std::abs(Magnitude(Rig.Point(Joint+2)-Rig.Point(Joint+1))-35.)<Precision,I,T,"shin length");
            }
            const double Clearance=Magnitude(Rig.Point(10)-Rig.Point(4,{0.,0.,-9.6}));
            Nearest=std::min(Clearance,Nearest);
            Check(Clearance>10.&&Clearance<110.,I,T,"instrument palm clearance",Clearance);
            const double Floor=Deckhands::SoleZ(Rig,Hero)-R.Floor;
            Born=std::min(Born,Floor);
            if(R.Motion!=1)StaticRise=std::max(StaticRise,std::abs(Floor));
            Air=std::max(Air,Floor);
            Check(Floor>=-Precision&&Floor<12.,I,T,"ground",Floor);
            if(R.Act>.99)
            {
                ++Active;
                if(R.Motion==2)for(int J:{4,7})Reach=std::max(Reach,Magnitude(Relative(Rig,J)-Relative(Home.Rig,J)));
                if(R.Motion==1)for(int J:{14,17})Stride=std::max(Stride,Magnitude(Relative(Rig,J)-Relative(Home.Rig,J)));
            }
            if(Mode==0&&K%5==0)
            {
                Inspect(I,T,R,Geometry,false);
                for(int Side:{0,1})
                {
                    const int J=Side==0?14:17;
                    const auto& Boot=Side==0?Left:Right;
                    double D=1000.;
                    const auto Foot=Rig.Point(J);
                    const auto Rot=Rig.Rotation(J);
                    bool Resting=false;
                    for(auto P:Boot)
                    {
                        const auto World=Foot+Rot.Transform(P);
                        D=std::min(D,World.Z);
                        if(!Resting&&World.Z<=R.Floor+.08)Resting=OnDeck(Top,World);
                    }
                    const double Expected=Deckhands::SupportZ(Rig,Hero,Side);
                    Check(std::abs(D-Expected)<Precision,I,T,"visible boot support",D-Expected);
                    if(D<=R.Floor+.08)
                    {
                        Check(Resting,I,T,"planted outside footbed",Side);
                        ++Planted;
                    }
                    ++Exact;
                }
                if(Output.is_open())Export(Output,I,K/5+1,Rig);
            }
            if(Mode==6&&K%5==0)Inspect(I,T,R,Geometry,true);
            Last=Rig;
        }
    }
    Check(Reach>8.&&Stride>20.&&StaticRise<Precision,I,0.,"live action",Stride);
    const auto Invalid=Stage(Hero,std::numeric_limits<double>::infinity(),1.,0.,C,Parents);
    Check(Invalid.Act==0.&&Invalid.Rig.Local[17].Parent==-1,I,0.,"finite clock");
    std::cout<<"Deckhands pilot="<<Hero<<" reach="<<Reach<<" stride="<<Stride<<" palm="<<Nearest
             <<" ground="<<Born<<" air="<<Air<<" per120Hz="<<Step<<" radians="<<Spin<<'\n';
}
}
int main(int argc,char** argv)
{
    std::ofstream File;
    if(argc==3&&std::string(argv[1])=="--poses")
    {
        File.open(argv[2]);
        if(!File)return 2;
        File<<std::setprecision(12);
    }
    else if(argc!=1)return 2;
    assert(!Deckhands::Accept(11)&&!Deckhands::Accept(22));
    std::cout<<std::fixed<<std::setprecision(3);
    for(int I=0;I<Deckhands::Count;++I)Test(I,File);
    if(File.is_open())
    {
        File.flush();
        if(!File)return 3;
    }
    std::cout<<"Deckhands PASS pilots=10 clips=30 joints=18 poses="<<Samples<<" fullyActive="<<Active
             <<" measuredSoles="<<Exact<<" landed="<<Planted<<" views="<<Views<<" zoom=1 invalid=1\n";
}
