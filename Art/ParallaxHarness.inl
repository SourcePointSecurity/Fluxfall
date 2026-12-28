#include "SkylineCourse.h"
#include <cstdint>
#include <iostream>
#include <vector>
#include <array>
#include <string>
#include <fstream>
#include <iterator>
#include <cstdlib>
#include <algorithm>
#include <cmath>

using uint8=std::uint8_t;
using int32=std::int32_t;
using TCHAR=char;
#define TEXT(A) A
#define UE_LOG(...) (void)0
#define UE_ARRAY_COUNT(A) std::size(A)
#define MoveTemp(A) std::move(A)
#define SKY(X) do{if(!(X)){std::cerr<<"FAIL line "<<__LINE__<<" "<<#X<<"\n";std::exit(1);}}while(false)
constexpr int INDEX_NONE=-1;
enum class ESearchCase{CaseSensitive};
enum class EComponentMobility{Movable};
struct FMath{static int Min(int A,int B){return (std::min)(A,B);}};
template<class T> struct TWeakObjectPtr
{
    T* P=nullptr;
    void operator=(T* V){P=V;}
    T* Get()const{return P;}
    void Reset(){P=nullptr;}
};
struct FString
{
    std::string Data;
    FString(const char* P):Data(P){}
    FString(std::string V):Data(std::move(V)){}
    bool Equals(const char* V,ESearchCase)const{return Data==V;}
    FString operator+(const char* V)const{return Data+V;}
    FString operator/(const FString& R)const{return Data+"/"+R.Data;}
    const char* operator*()const{return Data.c_str();}
};
struct FName{explicit FName(const char*){}};
template<class T>struct TArray:std::vector<T>
{
    bool IsEmpty()const{return this->empty();}
    int32 Num()const{return int32(this->size());}
    const T* GetData()const{return this->data();}
    T& AddDefaulted_GetRef(){this->emplace_back();return this->back();}
    void Add(T V){this->push_back(V);}
    void Reserve(int32 N){this->reserve(N);}
};
struct FColor
{
    uint8 R,G,B,A;
    FColor()=default;
    FColor(uint8 R0,uint8 G0,uint8 B0,uint8 A0=255):R(R0),G(G0),B(B0),A(A0){}
    bool operator!=(const FColor& V)const{return R!=V.R||G!=V.G||B!=V.B||A!=V.A;}
};
struct FVector3f
{
    float X,Y,Z;
    FVector3f operator-(FVector3f B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    float SizeSquared()const{return X*X+Y*Y+Z*Z;}
    static FVector3f CrossProduct(FVector3f A,FVector3f B){return {A.Y*B.Z-B.Y*A.Z,A.Z*B.X-B.Z*A.X,A.X*B.Y-B.X*A.Y};}
};
struct FVector
{
    double X=0,Y=0,Z=0;
    FVector()=default;
    FVector(double X0,double Y0,double Z0):X(X0),Y(Y0),Z(Z0){}
    explicit FVector(double D):FVector(D,D,D){}
};
struct FRotator{double P,Y,R;FRotator(double A,double B,double C):P(A),Y(B),R(C){}};
struct FLinearColor{float R,G,B;};
static std::string Flag;
struct FCommandLine{static int Get(){return 0;}};
struct FParse{static bool Param(int,const char* S){return Flag==S;}};
static bool Lost=false,Partial=false;
struct FPaths
{
    static FString ProjectContentDir(){return "../Content";}
    static bool FileExists(const FString& V){return !Lost&&std::ifstream(V.Data).good();}
};
struct FFileHelper
{
    static bool LoadFileToArray(TArray<uint8>& Out,const char* Path)
    {
        std::ifstream Input(Path,std::ios::binary);
        if(!Input)return false;
        Out.assign(std::istreambuf_iterator<char>(Input),std::istreambuf_iterator<char>());
        if(Partial&&std::string(Path).find("cradle")!=std::string::npos)Out.back()='?';
        return true;
    }
};
// MANIFEST
struct AField{float Tune[8]{};};
struct APlayerController{AField F;AField* GetPawn()const{return const_cast<AField*>(&F);}};
struct UWorld{APlayerController PC;APlayerController* GetFirstPlayerController(){return &PC;}};
class AActor{public:UWorld World;AActor* GetRootComponent(){return this;}};
template<class T> T* Cast(T* P){return P;}
bool IsValid(AActor* P){return P!=nullptr;}
struct FIndex{int Size=0;int Num()const{return Size;}};
struct FData{bool bEnableCollision=false;FIndex ProcIndexBuffer;};
static int Alive=0,Count=0,Reject=-1,Loads=0,Writes=0;
class UProceduralMeshComponent
{
public:
    UWorld* World=nullptr;
    int Num=0,Id=0;
    TArray<FName> ComponentTags;
    FData Data;
    bool Registered=false;
    FVector Location;
    double Scale=0;
    void DestroyComponent(){--Alive;Registered=false;}
    void RegisterComponent(){Registered=Id!=Reject;}
    bool IsRegistered()const{return Registered;}
    void SetupAttachment(AActor* A){World=&A->World;}
    UWorld* GetWorld(){return World;}
    void SetMobility(EComponentMobility){}
    void SetReceivesDecals(bool V){SKY(!V);}
    void SetVisibleInRayTracing(bool V){SKY(!V);}
    void SetAffectDistanceFieldLighting(bool V){SKY(!V);}
    int GetNumSections()const{return Num;}
    const FData* GetProcMeshSection(int)const{return &Data;}
    bool GetMaterial(int)const{return true;}
    void SetRelativeScale3D(FVector V){Scale=V.Z;SKY(Scale==10.);}
    void SetRelativeLocationAndRotation(FVector P,FRotator R)
    {
        ++Writes;Location=P;
        SKY(std::isfinite(R.P+R.R+R.Y)&&std::hypot(P.X,P.Y)>15200&&P.Z>2250);
    }
};
static UProceduralMeshComponent Pool[64];
template<class T>T* NewObject(AActor*){SKY(Count<64);++Alive;Pool[Count].Id=Count;return &Pool[Count++];}
namespace RailArt
{
// RAIL READ
void Load(UProceduralMeshComponent* C,const FString& Name,FLinearColor Light,float Cull,bool Moving)
{
    ++Loads;
    SKY(Moving==false&&Cull==0.f&&Light.R>0&&SkylineFleet::Match(Name));
    TArray<FFace> Faces;
    if(!Read(Name,Faces))return;
    C->Num=1;
    C->Data.ProcIndexBuffer.Size=3*Faces.Num();
}
}
// ADAPTER
int main(int argc,char** argv)
{
    if(argc>1)Flag=argv[1];
    using namespace SkylineStage;
    SKY(!SkylineFleet::Match("tithe_pearl")&&!SkylineFleet::Match("skyline_pearl")&&!SkylineFleet::Match("skyline_../tithe"));
    AActor A;
    auto& Motion=A.World.PC.F.Tune[6];
    FDisplay Test;
    Test.Install(nullptr,0,0,0,true);
    Test.Install(&A,-1,0,0,true);Test.Install(&A,4,0,0,true);
    SKY(!Test.Present()&&!Alive);
    if(!Flag.empty())
    {
        Test.Install(&A,0,0,0,true);SKY(!Test.Present()&&!Alive&&!Loads);
        std::cout<<"PASS "<<Flag<<" static fallback\n";
        return 0;
    }
    Lost=true;Test.Install(&A,0,0,0,true);SKY(!Test.Present()&&!Alive&&!Loads);
    Lost=false;Partial=true;
    Test.Install(&A,0,0,0,true);SKY(!Test.Present()&&!Alive&&Loads==4);
    Partial=false;Reject=Count+3;
    Test.Install(&A,0,0,0,true);SKY(!Test.Present()&&!Alive);
    Reject=-1;
    for(int C=0;C<4;++C)
    {
        FDisplay Sky;
        Sky.Install(&A,C,16,0,true);
        SKY(Sky.Present()&&Alive==5);
        const int Old=Loads;
        Sky.Install(&A,C,16,0,true);
        SKY(Loads==Old&&Alive==5);
        const int N=Writes;
        for(int J=0;J<=600;++J)Sky.Advance(J/30.);
        SKY(Writes==N&&Sky.Clock==0.);
        Motion=1;
        for(int J=600;J<=1200;++J)Sky.Advance(J/30.);
        SKY(Writes==N+3000&&Loads==Old&&std::abs(Sky.Clock-20.)<1.e-8);
        Motion=0;Sky.Advance(59.);
        SKY(Writes==N+3000);
        Motion=1;Sky.Advance(59.1);
        SKY(std::abs(Sky.Clock-20.1)<1.e-8&&Writes==N+3005);
        for(auto& Ref:Sky.Pieces)Ref.Get()->DestroyComponent();
        SKY(Alive==0);
        Motion=0;
    }
    std::cout<<"PASS 20 native reads, 12,020 transform updates only. Rollback and motion stop/resume passed.\n";
}
