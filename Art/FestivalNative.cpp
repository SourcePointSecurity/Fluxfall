// Host worker for the actual draw routine. Strip Unreal includes in FestivalNative.py.
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <limits>
#include <string>
using int32=int32_t;
using FString=std::string;
struct FVector2D
{
    double X,Y;
    FVector2D(double Ax=0,double Ay=0):X(Ax),Y(Ay){}
    FVector2D operator+(FVector2D B)const{return {X+B.X,Y+B.Y};}
    FVector2D operator-(FVector2D B)const{return {X-B.X,Y-B.Y};}
};
struct FLinearColor
{
    float R,G,B,A;
    FLinearColor(float X,float Y,float Z,float W):R(X),G(Y),B(Z),A(W){}
};
struct FMath
{
    template<class T> static T Clamp(T X,T Lo,T Hi){return std::clamp(X,Lo,Hi);}
    template<class T> static bool IsFinite(T X){return std::isfinite(X);}
};
struct UTexture2D
{
    int32 Size=1024;
    int32 GetSizeX()const{return Size;}
    int32 GetSizeY()const{return Size;}
};
enum EBlendMode{BLEND_Translucent};
static UTexture2D Fixture;
static int Fault=0,FileChecks=0,Loads=0;
static constexpr const char* Asset="Content/Portraits/Festival.png";
#define TEXT(A) A
template<class T> struct TStrongObjectPtr
{
    T* Ref=nullptr;
    T* Get()const{return Ref;}
    void Reset(T* P){Ref=P;}
};
static FString operator/(const FString& A,const char* B){return A+"/"+B;}
namespace FPaths
{
    static FString ProjectContentDir(){return "Content";}
    static bool FileExists(const FString& P){++FileChecks;assert(P==Asset);return Fault!=1;}
}
namespace FImageUtils
{
    static UTexture2D* ImportFileAsTexture2D(const FString& P){++Loads;assert(P==Asset);return Fault==2?nullptr:&Fixture;}
}
struct UCanvas
{
    int Count=0;
    double Half=0;
    int StampMask=0;
    bool Export=false;
    void K2_DrawTexture(UTexture2D* Image,FVector2D P,FVector2D Size,FVector2D U,FVector2D Span,FLinearColor C,EBlendMode Mode)
    {
        assert(Image==&Fixture&&Mode==BLEND_Translucent);
        assert(Size.X>0&&Size.Y>0&&U.X>=0&&U.Y>=0&&U.X+Span.X<=1&&U.Y+Span.Y<=1);
        assert(C.A>0&&C.A<=1&&C.R>=1&&C.R<=1.21f&&C.R==C.B&&C.R==C.G);
        assert(P.X>=-Half-.0001&&P.Y>=-Half-.0001&&P.X+Size.X<=Half+.0001&&P.Y+Size.Y<=Half*1.01+.0001);
        if(U.Y==621/1024.)StampMask|=U.X==792/1024.?1:2;
        ++Count;
        if(Export)std::printf("%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f\n",
            P.X+Half,P.Y+Half,Size.X,Size.Y,1024*U.X,1024*U.Y,1024*Span.X,1024*Span.Y,C.R,C.A);
    }
};
// ADAPTER
int main(int argc,char** argv)
{
    using FestivalMedal::Draw;
    if(argc>1)Fault=std::atoi(argv[1]);
    if(Fault==3)Fixture.Size=2048;
    UCanvas C;
    const float NaN=std::numeric_limits<float>::quiet_NaN();
    assert(!Draw(nullptr,{},2,0,0,0,false));
    assert(!Draw(&C,{},NaN,0,0,0,false));
    assert(!Draw(&C,{NaN,0},90,0,0,0,false));
    assert(!Draw(&C,{},-1,0,0,0,false));
    assert(!Draw(&C,{},22,-1,0,0,false));
    assert(!Draw(&C,{},22,7,0,0,false));
    assert(FileChecks==0&&Loads==0);
    if(Fault)
    {
        for(int k=0;k<100;++k)assert(!Draw(&C,{},120,1,2,.7f,false));
        assert(FileChecks==1&&Loads==(Fault==1?0:1)&&C.Count==0);
        std::printf("PASS failure branch %d, no repeated reads\n",Fault);return 0;
    }
    int tests=0,peak=0;
    for(float D:{29.f,50.f,54.f,63.99f,64.f,65.f,82.f,90.f,110.5f,128.f,129.f,210.f,320.f,530.f})
    for(int A=0;A<7;++A)
    for(int S=-1;S<=3;++S)
    for(int J=-2;J<=180;++J)
    for(bool Reduced:{true,false})
    {
        C.Count=C.StampMask=0;
        const float T=J==-2?NaN:J/120.f;
        C.Half=D*.5;
        assert(Draw(&C,{},D,A,S,T,Reduced));
        peak=std::max(peak,C.Count);
        assert(C.Count>=1&&C.Count<=7);
        const bool Anim=std::isfinite(T)&&T>=0.f&&T<1.18f&&!Reduced&&S>0&&D>64.f;
        if((!Anim&&D<=128.f)||S<1)assert(C.Count==1);
        else assert(C.StampMask==(S==1?1:3));
        ++tests;
    }
    assert(Loads==1&&FileChecks==1);
    std::printf("PASS %d draws, peak %d tiles, imports %d, file probes %d\n",tests,peak,Loads,FileChecks);
    C.Export=true;
    for(float D:{50.f,54.f,82.f,90.f,128.f,192.f})
    for(int A=0;A<7;++A)
    for(int S=0;S<3;++S)
    for(float T:{-.2f,0.f,.22f,.34f,.47f,.57f,.69f,.8f,.98f,1.17f,1.18f})
    {
        C.Half=D*.5;
        std::printf("@%d,%d,%d,%.2f\n",int(D),A,S,T);
        Draw(&C,{},D,A,S,T,false);
    }
}
