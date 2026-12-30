// Check the game landing solver against the staged held weapons.
#include "../Source/Flux/PursuitMotion.h"
#include "../Source/Flux/RivetArmature.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <limits>
#include <fstream>
#include <string>
#include <vector>
using namespace SightlineMotion;
using namespace RivetArms;
namespace {
struct FPart
{
    std::vector<FJoint> V;
    explicit FPart(const std::string& Key)
    {
        std::ifstream Stream("Content/Models/rivearm_"+Key+".tri");
        int R,G,B;
        while(Stream>>R>>G>>B)
            for(int K=0;K<3;++K)
            {
                FJoint P;
                if(!(Stream>>P.X>>P.Y>>P.Z))std::abort();
                V.push_back(P);
            }
        if(V.size()<24)std::abort();
        std::sort(V.begin(),V.end(),[](const FJoint& X,const FJoint& Y)
        {
            return X.Z!=Y.Z?X.Z<Y.Z:X.X!=Y.X?X.X<Y.X:X.Y<Y.Y;
        });
        V.erase(std::unique(V.begin(),V.end(),[](const FJoint& X,const FJoint& Y)
        {
            return X.Z==Y.Z&&X.X==Y.X&&X.Y==Y.Y;
        }),V.end());
    }
    float Minimum(const FJoint& P)const
    {
        const float S=std::sin(P.Pitch*ToRadians),C=std::cos(P.Pitch*ToRadians);
        const float Y=-C*std::sin(P.Roll*ToRadians),Z=C*std::cos(P.Roll*ToRadians)*P.Stretch;
        float Floor=1.e6f;
        for(const auto& A:V)Floor=std::min(Floor,A.X*S+A.Y*Y+A.Z*Z);
        return Floor+P.Z+85;
    }
};
void Solve(FInput I,FJoint (&J)[12])
{
    if(I.Type==4||I.Type==0)PursuitMotion::Evaluate(I,0.f,J,nullptr,-1.f);
    else if(BattalionMotion::Supports(I.Type))BattalionMotion::Evaluate(I,0.f,0.f,J);
    else Evaluate(I,J);
}
}
int main()
{
    const char* Role[]={"vanguard","lancer","bulwark","reaper","sentinel","harvester","mender","bastion","scorpion","sapper","monk"};
    const char* StockIndex[]={"heavy","standard","slim"};
    unsigned Cases=0;
    float Low=100;
    for(int T=0;T<20;++T)
    {
        const int Index=RivetGuardMotion::Index(T);
        if(Index<0)continue;
        const auto Name=Role[Index];
        const FPart Sleeve(StockIndex[Stock(T)]);
        std::printf("T %2d ",T);
        for(int Tier=0;Tier<3;++Tier)
        {
            const FPart Tool(std::string(Name)+(Tier==0?"":Tier==1?"_mid":"_far"));
            float Live=100,Resting=100,Flight=100;
            int FMin=0,PoseId=0;
            for(int Compact:{0,1})for(int Side:{-1,1})for(int Key=0;Key<115;++Key)
            {
                const float Wind=Key>=40&&Key<80?(Key-40)/40.f:0;
                const float Strike=Key>=80?(.34f-(Key-80)*.01f):0;
                const FInput I={T,Tier,Key*.317f,float(Key%3)*.5f,-.52f,Key*.17f,Wind,Strike,
                    0.f,0.f,float(Key%27)-13,float(Side)};
                ImpactMotion::FStart F;
                F.Held=true;F.Compact=Compact!=0;F.Side=float(Side);
                F.Pursuit=T==0||T==4;F.Razor=T==4;F.Tier=Tier;F.Type=F.Razor?0:T;
                Solve(I,F.J);
                FMount M;
                M.Armed=true;M.Aim={460,-72,0};M.Since=Strike>0?.34f-Strike:.34f;
                M.Pose(I,{},false,F.J);
                for(int Frame=0;Frame<=40;++Frame)
                {
                    FJoint J[12]{};
                    const float Age=Frame*ImpactMotion::Duration(F.Type)/40;
                    ImpactMotion::Pose(F,Age,J);
                    const auto Holder=Tier?J[3]:Rest(M.Palm,J[11],Frame/40.f);
                    float Gap=Tool.Minimum(Holder);
                    if(!Tier)
                    {
                        Gap=std::min(Gap,Sleeve.Minimum(J[11]));
                        if(Pair(T))Gap=std::min(Gap,Sleeve.Minimum(J[10]));
                    }
                    if(!Frame)Live=std::min(Live,Gap);
                    if(Frame==40)Resting=std::min(Resting,Gap);
                    if(Gap<Flight){Flight=Gap;FMin=Frame;PoseId=Key;}
                    Low=std::min(Low,Gap);
                    ++Cases;
                }
            }
            std::printf("  q%d live%5.1f total%6.1f end%5.1f key%3d age%2d",Tier,Live,Flight,Resting,PoseId,FMin);
        }
        std::puts("");
    }
    std::printf("Cases %u bottom %.3f\n",Cases,Low);
    return Low<-.05f?1:0;
}
