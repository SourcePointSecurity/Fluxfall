// Build in the project root with C++20. No game or profile required.
#include "../Source/Flux/PursuitMotion.h"
#include "../Source/Flux/BattalionMotion.h"
#include "../Source/Flux/RivetGuardMotion.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <fstream>
#include <cstring>
#include <vector>
#define CHECK(C) do{if(!(C)){std::fprintf(stderr,"FAIL line %d %s\n",__LINE__,#C);return EXIT_FAILURE;}}while(false)
using namespace SightlineMotion;
using namespace RivetGuardMotion;
namespace {
float Pose(FInput I,FJoint (&J)[12])
{
    if(I.Type==4||I.Type==0)return PursuitMotion::Evaluate(I,0.f,J,nullptr,-1.f);
    if(BattalionMotion::Supports(I.Type))return BattalionMotion::Evaluate(I,0.f,0.f,J);
    return Evaluate(I,J);
}
float Offset(FJoint A,FJoint B)
{
    return std::sqrt((A.X-B.X)*(A.X-B.X)+(A.Y-B.Y)*(A.Y-B.Y)+(A.Z-B.Z)*(A.Z-B.Z));
}
}
int main(int argc,char** argv)
{
    std::ofstream File;
    if(argc==2&&std::strcmp(argv[1],"--poses")==0)
    {
        File.open("Saved/Release13/RivetGuard.csv");CHECK(File.good());
    }
    unsigned Tests=0,Locked=0;
    float Range=0.f;
    for(int T=0;T<=20;++T)
    {
        if(Index(T)<0)continue;
        unsigned Houses[4]={};
        for(unsigned Sector=1;Sector<=1000;++Sector)for(unsigned N=0;N<128;++N)
        {
            FDetail H;
            H.Select(17u*Sector,T,float(N)*.0425f,27+N);
            CHECK(H.House>=0&&H.House<=3);
            const auto ID=H.House;
            ++Houses[int(ID)];
            H.Select(0,T,0,1);
            CHECK(H.House==ID);
            H.Fitted=true;
            H.Travel(.1f,0,false);
            CHECK(H.Rest>.27f);
            H.Travel(.25f,0,true);
            CHECK(H.Rest==0.f);
        }
        for(auto X:Houses)CHECK(X>30200&&X<33800);
        // Closest helmet and its eye vertices from the actual asset.
        constexpr const char* Parts[]={"pursuit_ram","sight_lancer","sight_bulwark","pursuit_razor","batt_sentinel",
            "batt_harvester","batt_mender","batt_bastion","batt_scorpion","batt_sapper","batt_monk"};
        constexpr int Lamps[]={0xff355c,0x31eeff,0xff390d,0xff355c,0xff3c15,0xff35aa,0x46ffe1,0x54cbff,0xff352f,0xff2b18,0x6ad1ff};
        const char* Name=Parts[Index(T)];
        std::vector<FJoint> Lens;
        if(*Name)
        {
            std::ifstream Mesh(std::string("Content/Models/")+Name+"_near_head.tri");
            int R,G,B;
            while(Mesh>>R>>G>>B)
                for(int K=0;K<3;++K)
                {
                    FJoint J;
                    CHECK(Mesh>>J.X>>J.Y>>J.Z);
                    // The frontal lens lies beyond X=12. Side markers and rear antennae are separate.
                    if(((R<<16)|(G<<8)|B)==Lamps[Index(T)]&&J.X>12)
                    {
                        if(std::none_of(Lens.begin(),Lens.end(),[&](const FJoint& A){return Offset(J,A)<.0001f;}))
                            Lens.push_back(J);
                    }
                }
            CHECK(!Lens.empty());
        }
        float Max=0,Excursion=0,Center=0;
        if(File.is_open())for(int V=0;V<4;++V)for(int N=0;N<=48;++N)
        {
            FDetail Skin;
            Skin.House=static_cast<signed char>(V);
            Skin.Offset=static_cast<unsigned char>(V*57+17);
            Skin.Fitted=true;Skin.Travel(1,0,false);
            const float Now=N*.125f;
            FInput Q={T,0,0,0,0,Now,0,0,0,0,0,1};
            FJoint J[12]{};
            Pose(Q,J);
            Skin.Apply(Q,false,J);
            for(int K=0;K<12;++K)
            {
                const auto& P=J[K];
                File<<T<<' '<<V<<' '<<N<<' '<<K<<' '<<P.X<<' '<<P.Y<<' '<<P.Z
                    <<' '<<P.Pitch<<' '<<P.Yaw<<' '<<P.Roll<<' '<<P.Stretch<<'\n';
            }
        }
        for(int Skin=0;Skin<4;++Skin)for(int Frame=0;Frame<270;++Frame)for(int Aim:{-13,0,13})
        for(int D=0;D<9;++D)
        {
            FDetail H;
            H.House=static_cast<signed char>(Skin);
            H.Offset=static_cast<unsigned char>(Skin*57+17);
            H.Fitted=true;H.Travel(1.f,0,false);
            const float Time=Frame/30.f;
            FInput I={T,0,Time*6.7f,float(D%3)/2.f,float(D/3)-1.f,Time,0,0,0,0,float(Aim),D%2?1.f:-1.f};
            FJoint J[12]{},Base[12]{};
            Pose(I,J);
            std::memcpy(Base,J,sizeof(J));
            H.Apply(I,false,J);
            for(int K:{0,1,4,6,7,8,9})CHECK(std::memcmp(Base+K,J+K,sizeof(FJoint))==0);
            for(int K:{0,1})CHECK(Offset(At(J[2+K],0,0,-29),J[10+K])<.0001f);
            for(const auto V:Lens)
            {
                auto P=At(J[5],V.X,V.Y,V.Z);
                // The extreme tips of the wide visor are scrolled around the
                // frontal panel. Every frontal aim ray must still intersect.
                CHECK(std::hypot(P.Y,P.Z-79)<28.f);
                Max=std::max(Max,Offset(P,{0,0,79}));
            }
            Center=std::max(Center,Offset(At(J[5],18,0,12),{0,0,79}));
            CHECK(Center<28.f);
            Excursion=std::max(Excursion,std::abs(J[5].Yaw-Base[5].Yaw));
            CHECK(std::isfinite(Excursion+Max));
            ++Tests;
            for(int M=0;M<9;++M)
            {
                std::memcpy(J,Base,sizeof(J));
                auto F=H;
                auto A=I;
                if(M==0)A.Wind=.2f;
                if(M==1)A.Strike=.2f;
                if(M==2)A.Flash=.1f;
                if(M==3)A.Stun=.5f;
                if(M==4)A.Tier=1;
                if(M==5)A.Tier=2;
                if(M==6)F.Still=true;
                if(M==7)F.Fitted=false;
                F.Apply(A,M==8,J);
                CHECK(std::memcmp(J,Base,sizeof(J))==0);
                ++Locked;
            }
        }
        std::printf("T %d: max lens %.2f, center %.2f, eye travel %.2f\n",T,Max,Center,Excursion);
        CHECK(Excursion>3.9f);
        if(T==0||T==4)CHECK(Max<28.f);
        Range=std::max(Range,Max);
    }
    std::printf("PASS %u motion samples %u interruptions, maximum lens %.2f\n",Tests,Locked,Range);
}

