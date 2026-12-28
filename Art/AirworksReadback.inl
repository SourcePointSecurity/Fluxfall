// The shipping scanner & the same .tri bytes. Only the scalar aliases
// below replace engine types. No renderer or physics library is linked.
#include <fstream>
#include <string>
#include <cwchar>
namespace Readback
{
using TCHAR=wchar_t;
using uint8=unsigned char;
constexpr int MaxBytes=8*1024*1024;
struct FCString{static double Atod(const TCHAR* S){return std::wcstod(S,nullptr);}};
struct FMath{static bool IsFinite(double V){return std::isfinite(V);}};
struct FColor {uint8 R,G,B; bool operator==(const FColor& V)const=default;};
struct FVector
{
    double X,Y,Z;
    FVector(double x=0.,double y=0.,double z=0.):X(x),Y(y),Z(z){}
    bool operator==(const FVector& Q)const=default;
    FVector operator-(const FVector& O)const{return {X-O.X,Y-O.Y,Z-O.Z};}
    FVector operator^(const FVector& O)const{return {Y*O.Z-Z*O.Y,Z*O.X-X*O.Z,X*O.Y-Y*O.X};}
    double SizeSquared()const{return X*X+Y*Y+Z*Z;}
    FVector Norm()const{const double D=std::sqrt(SizeSquared());return {X/D,Y/D,Z/D};}
    bool Equal(const FVector& Q)const{return std::abs(X-Q.X)<=1.e-8&&std::abs(Y-Q.Y)<=1.e-8&&std::abs(Z-Q.Z)<=1.e-8;}
};
#include "AirworksParser.inl"
struct FStats
{
    int T=0,V=0,Glow=0;
    size_t Bytes=0;
};
static FStats Parse(std::wstring Source,int Part)
{
    FStats Stats;
    FVector LastA,LastB,LastN;
    FColor LastC{};
    const bool Complete=ForEachFace(Source.data(),int(Source.size()),[&](FColor C,const FVector* Triangle){
        const auto A=Triangle[0],B=Triangle[1],D=Triangle[2];
        auto Normal=(D-A)^(B-A);
        assert(Normal.SizeSquared()>1.e-6);
        Normal=Normal.Norm();
        const bool Reuse=Stats.T>0&&A==LastA&&D==LastB&&Normal.Equal(LastN)&&C==LastC;
        Stats.V+=Reuse?1:3;
        ++Stats.T;
        Stats.Glow+=int(C.R==255);
        if(!Reuse){LastA=A;LastC=C;LastN=Normal;}
        LastB=B;
        for(const auto& P:{A,B,D})
        {
            if(Part==1)assert(P.X>=-1.71&&P.X<=3.21&&P.Y*P.Y+P.Z*P.Z<=57.01*57.01);
            else assert(P.X>=0.&&P.X<=15.51&&std::abs(P.Z)<=85.&&P.Y>=(Part==0?-151.:146.)&&P.Y<=(Part==0?155.:416.));
        }
        return true;
    });
    assert(Complete);
    Stats.Bytes=Source.size();
    return Stats;
}
static void Check()
{
    const char* Families[]={"smelter","dynamo","brine"};
    const char* Kits[]={"","_rotor","_trunk"};
    int Rows=0,Vertices=0;
    size_t Bytes=0;
    for(int I=0;I<3;++I)
    {
        int Total=0,V=0;
        for(int J=0;J<3;++J)
        {
            std::string Path=std::string("../Content/Models/airworks_")+Families[I]+Kits[J]+".tri";
            std::ifstream File(Path,std::ios::binary);
            assert(File);
            std::string Data((std::istreambuf_iterator<char>(File)),std::istreambuf_iterator<char>());
            assert(!Data.empty()&&Data.size()<=512*1024);
            std::wstring Source(Data.begin(),Data.end());
            auto Info=Parse(Source,J);
            assert(Info.T>0&&(J==1||Info.Glow>0));
            Total+=Info.T;V+=Info.V;
            Bytes+=Info.Bytes;
            if(J>0)assert(Total==Faces(EBank(I),J==2));
            // Count and asset bounds reject a missing row or truncated tail.
            assert(Parse(Source.substr(0,Source.size()-48),J).T<Info.T);
            assert(Parse(Source+Source.substr(0,Source.find('\n')+1),J).T>Info.T);
        }
        Rows+=Total;Vertices+=V;
        std::printf("Native %s %d tris %d emitted vertices (unit scale)\n",Families[I],Total,V);
    }
    std::printf("PASS all nine files, %zu bytes, cache %d faces, %d vertices, truncated + excess rejected\n",Bytes,Rows,Vertices);
}
}
