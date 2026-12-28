#include "AtlasRelief.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>

namespace Probe
{
using AtlasMotion::V;
using namespace AtlasRelief;
struct FStream
{
    double Seed=0.;
    int Across=0,Rows=0;
};
static int Checks()
{
    FHeadwaters Heads{};
    FStream Streams[3]{};
    std::ifstream In("Headwaters.txt");
    auto Read=[&](){V A;In>>A.X>>A.Y>>A.Z;return A;};
    for(int I=0;I<3;++I)
    {
        auto& Flow=Streams[I];
        In>>Flow.Seed>>Flow.Across>>Flow.Rows;
        const V A=Read(),B=Read(),C=Read();
        if(!In||Flow.Across<3||Flow.Rows!=19||Dot(B,B)<1.)return __LINE__;
        Heads.Banks[I].Seat(A,B,C);
    }
    int Alpha=0;
    for(int I=0;I<3;++I)
    {
        const auto& S=Streams[I];
        const auto& B=Heads.Banks[I];
        for(int J=0;J<=S.Across;++J)
        {
            const double U=double(J)/S.Across,X=2.*U-1.;
            const V P=B.Mid+B.Half*X+B.Bow*(1.-X*X);
            for(int M=-1;M<=1;++M)
            {
                const V Q=P+V{.1,.17,.34}*double(M);
                const auto Wet=Project(1,0,true,Q,{0.,0.,1.},Heads);
                const auto Dry=Project(1,0,false,Q,{0.,0.,-1.},Heads);
                if(Wet.Lip<.99||Wet.Lip!=Dry.Lip||Wet.Fill!=1.||Dry.Fill!=0.||
                   Wet.U!=Dry.U||Wet.VCoord!=Dry.VCoord)return __LINE__;
            }
            int Prev=-1;
            for(int K=0;K<S.Rows;++K)
            {
                const int A=Deposit(U,double(K)/(S.Rows-1),S.Seed);
                if((K==0&&A)||(K>=3&&A<207)||A<Prev||A>221)return __LINE__;
                Prev=A;++Alpha;
            }
        }
    }
    if(Alpha!=323)return __LINE__;
    int Points=0,Parts=0,Hot=0,Cold=0,Lights=0;
    int Types[3]={};
    std::string Asset;
    int Zone=0,Part=0,Faces=0;
    while(In>>Zone>>Part>>Asset>>Faces)
    {
        std::ifstream Sheet("../Runtime/Content/Models/"+Asset+".tri");
        if(!Sheet||Zone<1||Zone>3||Part>=AtlasMotion::Pieces(Zone))return __LINE__;
        for(int N=0;N<Faces;++N)
        {
            V Q[3]{};
            int R=0,G=0,B=0;
            Sheet>>R>>G>>B;
            for(V& V0:Q){Sheet>>V0.X>>V0.Y>>V0.Z;V0=V0*.25;}
            if(!Sheet)return __LINE__;
            const V U=Q[2]-Q[0],W=Q[1]-Q[0];
            V Axis{U.Y*W.Z-U.Z*W.Y,U.Z*W.X-U.X*W.Z,U.X*W.Y-U.Y*W.X};
            const double Size=std::sqrt(Dot(Axis,Axis));
            if(Size<1.e-8)return __LINE__;
            Axis=Axis*(1./Size);
            const bool Pulse=R==255&&G==53&&B==92;
            if(Pulse&&Zone!=1){++Lights;continue;}
            for(V P:Q)
            {
                ++Points;
                const auto Layer=Project(Zone,Part,Pulse,P,Axis,Heads);
                const int Kind=Zone==1?0:Zone==2&&Part==0?1:2;
                ++Types[Kind];
                if(!std::isfinite(Layer.Fill+Layer.Lip+Layer.Pitch+Layer.U+Layer.VCoord)||
                   Layer.Kind!=Kind||std::abs(Layer.Pitch)>1.00001||std::abs(Layer.U)>340.||
                   std::abs(Layer.VCoord)>340.||Layer.Fill<0.||Layer.Fill>1.||Layer.Lip<0.||Layer.Lip>1.)
                    return __LINE__;
                if(Zone==1&&Layer.Lip>.95){if(Pulse)++Hot;else ++Cold;}
            }
        }
        ++Parts;
    }
    if(Parts!=9||Hot==0||Cold==0||Lights==0||Points<79000||
       !Types[0]||!Types[1]||!Types[2])return __LINE__;
    std::printf("PASS Atlas finish: %d solid corners / basalt %d ice %d panels %d, %d preserved signal faces, %d channel corners and %d lip samples\n",
           Points,Types[0],Types[1],Types[2],Lights,Alpha,Hot+Cold);
    return 0;
}
}
int main()
{
    const int Line=Probe::Checks();
    if(Line)std::printf("Atlas finish failed line %d\n",Line);
    return Line?1:0;
}
