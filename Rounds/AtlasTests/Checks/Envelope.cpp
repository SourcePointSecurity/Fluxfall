#include "AtlasMotion.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>

namespace
{
using namespace AtlasMotion;
using Cloud=std::vector<V>;
constexpr double Limit=1.e8;
constexpr int Span=960;
double Roof[Span][Span];
int Axis(double T){return int(std::floor(T))+Span/2;}
double Range(V A){return std::sqrt(A.X*A.X+A.Y*A.Y);}
void Require(bool Ok){if(!Ok){std::fputs("Invalid hull archive\n",stderr);std::exit(1);}}
Cloud Read(std::ifstream& File,int N=1)
{
    int Size=0;
    File.read(reinterpret_cast<char*>(&Size),sizeof(int));
    Require(File&&Size>0&&Size<250000);
    Cloud Points(size_t(Size*N));
    File.read(reinterpret_cast<char*>(Points.data()),std::streamsize(Points.size()*sizeof(V)));
    Require(bool(File));
    return Points;
}
double Process(const Cloud& P)
{
    double R=0.;
    for(int I=0;I<Span;++I)for(int J=0;J<Span;++J)Roof[I][J]=-1.e4;
    for(size_t I=0;I<P.size();I+=3)
    {
        const V A=P[I],B=P[I+1],C=P[I+2];
        R=std::max({R,Range(A),Range(B),Range(C)});
        const int L=Axis(std::min({A.X,B.X,C.X}))-1;
        const int H=Axis(std::max({A.X,B.X,C.X}))+1;
        const int S=Axis(std::min({A.Y,B.Y,C.Y}))-1;
        const int N=Axis(std::max({A.Y,B.Y,C.Y}))+1;
        Require(L>=0&&S>=0&&H<Span&&N<Span);
        const double Z=std::max({A.Z,B.Z,C.Z});
        for(int X=L;X<=H;++X)for(int Y=S;Y<=N;++Y)Roof[X][Y]=std::max(Roof[X][Y],Z);
    }
    return R;
}
struct Basis
{
    V P,X,Y,Z;
    Basis(const FFrame& F,int Slot)
    {
        P=F.At(Slot);
        X=F.At(Slot,{1,0,0})-P;
        Y=F.At(Slot,{0,1,0})-P;
        Z=F.At(Slot,{0,0,1})-P;
    }
    V operator()(V Q)const{return P+X*Q.X+Y*Q.Y+Z*Q.Z;}
};
}
int main()
{
    std::ifstream Source("Hulls.bin",std::ios::binary);
    static_assert(sizeof(V)==3*sizeof(double));
    double Gap=Limit;
    V Near{};
    for(int C=1;C<=3;++C)
    {
        const auto Terrain=Read(Source,3);
        const double Wall=Process(Terrain);
        Cloud Hull[MaxParts+1],Ship[3];
        int N=Pieces(C);
        for(int I=0;I<=N;++I)Hull[I]=Read(Source);
        if(C==3)
        {
            for(auto& S:Ship)S=Read(Source);
        }
        long long Checks=0;
        double R=Limit,Clear=Limit,Side=Limit,Far=0.,Low=Limit,High=-Limit;
        double Parallax=Limit;
        const int KMax=C==3?432:1;
        for(int D=0;D<(C==3?52:10);++D)for(int M=0;M<(C==3?1:3);++M)
        {
            for(int K=0;K<=KMax;++K)
            {
                auto F=Pose(C,D,M,true,K*.25);
                const V Az=F.Base.P*(1./Range(F.Base.P));
                double A=Limit,B=-Limit;
                for(int I=0;I<=N;++I)
                {
                    const Basis Map(F,I==N?0:I);
                    for(const V P:Hull[I])
                    {
                        V Q=Map(P);
                        const double Depth=Az.X*Q.X+Az.Y*Q.Y;
                        R=std::min(R,Depth);
                        Clear=std::min(Clear,std::abs(Q.Y)-105.);
                        Side=std::min(Side,std::atan2(std::abs(Q.Y)-1.4,Q.X+1.4)/Rad);
                        Far=std::max(Far,Q.X*Q.X+Q.Y*Q.Y+Q.Z*Q.Z);
                        if(I<N)
                        {
                            Low=std::min(Low,Q.Z);
                            High=std::max(High,Q.Z);
                            A=std::min(A,Depth);B=std::max(B,Depth);
                        }
                        ++Checks;
                    }
                }
                Parallax=std::min(Parallax,2.*(std::atan2(10.,A)-std::atan2(10.,B))/Rad);
            }
        }
        if(C==3)
        {
            // Full course of the four azimuths on both sides. Rotation and
            // vertical bounds include the closest approach to a high terrace.
            for(int D=0;D<4;++D)for(int M=0;M<2;++M)for(int K=0;K<=432;++K)
            {
                auto F=Pose(C,D,M,true,K*.25);
                for(int I=0;I<N;++I)
                {
                    const Basis Map(F,I);
                    for(V P:Ship[I])
                    {
                        const V Q=Map(P);
                        const int X=Axis(Q.X),Y=Axis(Q.Y);
                        if(X<0||X>=Span||Y<0||Y>=Span)continue;
                        const double Delta=Q.Z-Roof[X][Y];
                        if(Delta<Gap){Gap=Delta;Near=Q;}
                        ++Checks;
                    }
                }
            }
        }
        std::printf("Zone %d samples %lld radial plane >=%.2f m, clear lateral %.2f m, bearing >=%.2f deg, sky <=%.2f m, Z %.2f..%.2f m, terraces reach %.2f m, 20m depth parallax %.3f deg\n",
                    C,Checks,R,Clear,Side,std::sqrt(Far),Low,High,Wall,Parallax);
        if(R<169.||Clear<51.||Side<47.||std::sqrt(Far)>1150.||(C!=3&&R<Wall+3.))return 2;
    }
    std::printf("Rainwright against expanded Nightglass terraces: %.2f m minimum above rooftop at %.2f %.2f %.2f\n",Gap,Near.X,Near.Y,Near.Z);
    if(Gap<4.)return 3;
    std::puts("PASS skyline placement and sweep");
}
