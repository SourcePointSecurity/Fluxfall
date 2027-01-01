// No engine, filesystem dependencies or gameplay input. Check both the native
// rig solver and its exact quantized geometry before exporting Blender keys.
#include "BreakshoreCrestRules.h"
#include "SlipstreamMotion.h"
#include "PursuitMotion.h"
#include "ImpactMotion.h"
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <fstream>

bool StudioMotion::Legacy(){return false;}
namespace
{
using namespace BreakshoreCrest;
using SightlineMotion::At;
struct FPoint {short X,Y,Z;};
struct FFace {unsigned short A,B,C;unsigned char Dye;};
struct FKit {const FPoint* Corners;const FFace* Faces;int Size;unsigned Tints[7];};
#define UE_ARRAY_COUNT(Array) int(sizeof(Array)/sizeof((Array)[0]))
#include "BreakshoreCrestData.inl"
#undef UE_ARRAY_COUNT
static_assert(sizeof(Kits)/sizeof(*Kits)==Kinds);
using SightlineMotion::Clamp;
static int Keys=0,Poses=0,Checks=0;
float MinEye=1.e6f,MaxEye=0,MinFloor=1.e6f;
struct FBounds
{
    float Lens=1.e6f,Bed=1.e6f,Width=0,Rise=0;
    int Points=0;
    void Read(const FKit& Kit,const FJoint& Head,const FJoint& Unit,int K,bool Down)
    {
        for(int I=0;I<Kit.Size;++I){
            const auto& P=Kit.Faces[I];
            if(P.Dye==6)continue;
            for(unsigned Key:{P.A,P.B,P.C}){
                const auto& V=Kit.Corners[Key];
                const auto H=At(Unit,V.X*.01f,(K?V.Y:-V.Y)*.01f,V.Z*.01f);
                const auto T=At(Head,H.X,H.Y,H.Z*Head.Stretch);
                if(Down){
                    Bed=std::min(Bed,T.Z+85);
                }else{
                    const float D=std::hypot(T.Y,T.Z-79);
                    if(T.X>10)Lens=std::min(Lens,D);
                    Width=std::max(Width,std::abs(H.Y));Rise=std::max(Rise,H.Z);
                }
                ++Points;
            }
        }
    }
};
FInput Sample(int Type,float Time,float Tilt,float Hand)
{
    FInput I{};
    I.Type=Type;I.Clock=Time;
    I.Phase=2.8f*Time;I.Aim=Tilt;I.Alternation=Hand;
    const float Start=Type==0?.68f:.5f;
    I.Stride=Clamp((Start-Time)*2,0,.62f);I.Strafe=Hand*I.Stride;
    I.Wind=Time<1?Clamp((Time-Start)/(1-Start),0,1):0;
    I.Strike=Time<1?0:Clamp(1.34f-Time,0,.34f);
    I.Stun=Time>1.52f?Clamp(1.91f-Time,0,.29f):0;
    I.Flash=Time>1.52f?Clamp(1.65f-Time,0,.13f):0;
    return I;
}
void Describe(const FInput& I,FJoint (&J)[12])
{
    if(I.Type==0)PursuitMotion::Evaluate(I,0,J,nullptr,-1);
    else if(I.Type<3)SightlineMotion::Evaluate(I,J);
    else SlipstreamMotion::Evaluate(I,0,J);
}
void Write(std::ofstream& Out,int Id,int Frame,int Slot,const FJoint& J)
{
    Out<<Id<<','<<Frame<<','<<Slot<<','<<J.X<<','<<J.Y<<','<<J.Z<<','<<J.Pitch<<','<<J.Yaw<<','<<J.Roll<<','<<J.Stretch<<'\n';
    ++Keys;
}
}
int main(int Argc,char** Argv)
{
    if(Argc!=2)return 2;
    std::ofstream Out(Argv[1],std::ios::trunc);
    if(!Out)return 3;
    Out.precision(9);
    for(int Key=0;Key<Kinds;++Key){
        const int Type=Roles[Key];
        FBounds Probe;
        for(int Frame=0;Frame<=120;++Frame){
            const auto I=Sample(Type,float(Frame)/60,0,1);
            FJoint J[12]{};Describe(I,J);
            for(int N=0;N<12;++N)Write(Out,Key,Frame,N,J[N]);
            for(int Side=0;Side<2;++Side)Write(Out,Key,Frame,12+Side,Pose(I,0,false,Side));
        }
        for(int Rate:{12,24,30,60,120,144,240})for(float Tilt:{-13.f,0.f,13.f})for(bool Still:{false,true}){
            for(int Frame=0;Frame<=Rate*2;++Frame){
                const float T=float(Frame)/Rate;
                const FInput I=Sample(Type,T,Tilt,Frame%2?1.f:-1.f);
                ImpactMotion::FStart A;
                A.Type=Type;A.Pursuit=Type==0;A.Side=I.Alternation;
                Describe(I,A.J);
                const auto Eye=At(A.J[5],18,0,13);
                const float Gap=std::hypot(Eye.X,Eye.Y,Eye.Z-79);
                if(!std::isfinite(Gap)||Gap>=28)return 4;
                MaxEye=std::max(MaxEye,Gap);++Poses;
                for(int Side=0;Side<2;++Side){
                    const auto S=Pose(I,0,Still,Side);
                    if(!std::isfinite(S.Pitch)||std::abs(S.Y)<15||S.Z<2||S.Z>26)return 5;
                    if(Rate==60)Probe.Read(Kits[Key],A.J[5],S,Side,false);
                    if(Type<3&&Rate==60&&Frame%15==0)for(bool Hard:{true,false}){
                        A.Hard=Hard;A.Calm=Still;
                        FJoint Fall[12];
                        for(int Step=0;Step<=12;++Step){
                            ImpactMotion::Pose(A,ImpactMotion::Duration(Type)*float(Step)/12,Fall);
                            Probe.Read(Kits[Key],Fall[5],S,Side,true);
                        }
                    }
                }
            }
        }
        MinEye=std::min(MinEye,Probe.Lens);MinFloor=std::min(MinFloor,Probe.Bed);
        std::printf("type %2d   reach %5.1f  rise %5.1f  sight gap %5.1f  floor %5.1f   %d vertices\n",
            Type,Probe.Width,Probe.Rise,Probe.Lens,Type<3?Probe.Bed:0.,Probe.Points);
        Checks+=Probe.Points;
    }
    Out.close();
    if(!Out||Keys!=Kinds*121*14||MinEye<4||MinFloor<-.3f)return 6;
    std::printf("CrestStudy PASS roles=%d 12-240Hz nativePoses=%d vertices=%d keys=%d lensMax=%.2f/28 groundClearance=%.2f\n",
        Kinds,Poses,Checks,Keys,MaxEye,MinFloor);
}
