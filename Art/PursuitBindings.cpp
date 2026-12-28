// Portable test double used by PursuitBindings.py. Excluded from UBT.
// Deliberately simple draw counts, fallback asset conditions and material counters.
// Real component registration and rendering are verified by FluxPursuit.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "PursuitMotion.h"
#include "SlipstreamMotion.h"
#include "BattalionMotion.h"
#include <iterator>
#define UE_ARRAY_COUNT(x) std::size(x)
#define CHECK_CASE(x) do{if(!(x)){std::fprintf(stderr,"Pursuit check failed line %d: %s\n",__LINE__,#x);std::exit(2);}}while(false)
#define TEXT(x) x
#define UE_LOG(...)
#define INDEX_NONE -1
#define MoveTemp(x) std::move(x)
using TCHAR=char;
using uint8=uint8_t;
using int32=int32_t;
enum class ESearchCase{CaseSensitive};
struct FString:std::string{
    using std::string::string;
    FString(const std::string& Str):std::string(Str){}
    bool Equals(const char* Str,ESearchCase)const{return *this==Str;}
    const char* operator*()const{return c_str();}
};
static FString operator/(const FString& A,const FString& B){return A+"/"+B;}
namespace FPaths{FString ProjectContentDir(){return "../Content";}}
template<class T>struct TArray:std::vector<T>{
    bool IsEmpty()const{return this->empty();}
    int Num()const{return int(this->size());}
    T* GetData(){return this->data();}
    void Reserve(int N){this->reserve(N);}
    T& AddDefaulted_GetRef(){return this->emplace_back();}
};
namespace FMath{
    bool IsFinite(double X){return std::isfinite(X);}
    template<typename T> T Clamp(T X,T L,T H){return std::clamp(X,L,H);}
    template<typename T> T Square(T X){return X*X;}
    template<typename T> T Max(T A,T B){return std::max(A,B);}
    float Max3(float A,float B,float C){return std::max({A,B,C});}
    float Sin(float X){return std::sin(X);}
    int RoundToInt(float X){return int(std::round(X));}
    int Min(int X,int Y){return std::min(X,Y);}
}
namespace FFileHelper{
    static int Reads=0;
    static const char* Suppress="";
    bool LoadFileToArray(TArray<uint8>& Data,const char* Path){
        ++Reads;
        if(*Suppress&&std::string(Path).find("pursuit_")!=std::string::npos&&std::string(Path).find(Suppress)!=std::string::npos)return false;
        std::ifstream File(Path,std::ios::binary);
        if(!File)return false;
        Data.assign(std::istreambuf_iterator<char>(File),std::istreambuf_iterator<char>());
        return true;
    }
}
struct FColor{
    static const FColor White;
    uint8 R,G,B,A;
    FColor(uint8 r=0,uint8 g=0,uint8 b=0,uint8 a=255):R(r),G(g),B(b),A(a){}
    bool operator==(FColor C)const{return R==C.R&&G==C.G&&B==C.B&&A==C.A;}
    bool operator!=(FColor C)const{return !(*this==C);}
};
const FColor FColor::White(255,255,255);
struct FLinearColor{
    float R,G,B,A;
    FLinearColor(float r=1,float g=1,float b=1,float a=1):R(r),G(g),B(b),A(a){}
    FColor ToFColor(bool)const{return {uint8(R*255),uint8(G*255),uint8(B*255),uint8(A*255)};}
    FLinearColor operator*(float K)const{return {K*R,K*G,K*B};}
    static FLinearColor FromSRGBColor(FColor C){return {C.R/255.f,C.G/255.f,C.B/255.f};}
    static const FLinearColor White;
};
const FLinearColor FLinearColor::White;
struct FVector3f{
    float X=0,Y=0,Z=0;
    float GetAbsMax()const{return std::max({std::abs(X),std::abs(Y),std::abs(Z)});}
    float SizeSquared()const{return X*X+Y*Y+Z*Z;}
    FVector3f operator-(FVector3f P)const{return {X-P.X,Y-P.Y,Z-P.Z};}
    static FVector3f CrossProduct(FVector3f A,FVector3f B){
        return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
    }
};
struct FFace{FColor Swatch;FVector3f P[3];};
const FColor MovingMark(255,53,92),StaticMark(255,240,255);

class AActor;
struct FVector{
    static const FVector ZeroVector;
    FVector(float=0,float=0,float=0){}
};
const FVector FVector::ZeroVector;
struct FRotator{FRotator(float,float,float){}};
struct FTransform{FTransform(FRotator,FVector,FVector){}};

namespace FMath{
    FLinearColor Lerp(FLinearColor A,FLinearColor B,float T){
        return {A.R+(B.R-A.R)*T,A.G+(B.G-A.G)*T,A.B+(B.B-A.B)*T};
    }
}
template<class T>bool IsValid(T* P){return P!=nullptr;}
template<class T>struct TWeakObjectPtr{
    T* P=nullptr;
    void Reset(){P=nullptr;}
    void operator=(T* Ptr){P=Ptr;}
    T* Get()const{return P;}
    bool IsValid()const{return P!=nullptr;}
    T* operator->()const{return P;}
};
template<class T>auto MakeShared(){return std::make_shared<T>();}
static bool ClassicTest=false;
namespace FCommandLine{const TCHAR* Get(){return "";}}
namespace FParse{bool Param(const char*,const char*){return ClassicTest;}}
constexpr int LOAD_NoWarn=0;
class UMaterialInterface{public:virtual ~UMaterialInterface()=default;};
static bool Missing=false;
template<class T>T* LoadObject(void*,const char*,void*,int){static T Mat;return Missing?nullptr:&Mat;}
class UMaterialInstanceDynamic:public UMaterialInterface{
public:
    FLinearColor Color;
    FLinearColor K2_GetVectorParameterValue(const char*){return Color;}
    static UMaterialInstanceDynamic* Create(UMaterialInterface*,AActor*);
    void SetVectorParameterValue(const TCHAR* Name,FLinearColor C){
        CHECK_CASE(std::string(Name)=="Color"&&C.A==1&&std::isfinite(C.R+C.G+C.B));
        Color=C;
    }
};
struct FVertex{double UV0=0;};
struct FProcMeshSection{
    TArray<FVertex> ProcVertexBuffer;
    TArray<int> ProcIndexBuffer;
    bool bEnableCollision=true;
};
#include <cstring>
namespace RailArt::Detail{
    using ::FFace;using ::MovingMark;using ::StaticMark;
    struct FBatch{
        FProcMeshSection Data;
        void Add(const FFace&,FColor){
            Data.ProcIndexBuffer.push_back(1);
            Data.ProcVertexBuffer.emplace_back();
        }
    };
    // READER
}
enum class ECollisionEnabled{NoCollision};
class UProceduralMeshComponent{
public:
    UProceduralMeshComponent* Parent=nullptr;
    bool Visible=true,Registered=false,Destroyed=false;
    std::array<bool,5> Show{true,true,true,true,true};
    int Count=0;
    int Tris[5]{};
    UMaterialInterface* Slots[5]{};
    FProcMeshSection Sections[5];
    void SetRelativeTransform(FTransform){}
    void ClearAllMeshSections(){Count=0;}
    void EmptyOverrideMaterials(){for(auto& M:Slots)M=nullptr;}
    UMaterialInterface* GetMaterial(int K){return Slots[K];}
    FProcMeshSection* GetProcMeshSection(int K){return &Sections[K];}
    void SetProcMeshSection(int K,const FProcMeshSection& Data){
        CHECK_CASE(K==Count&&Count<5&&!Data.bEnableCollision&&!Data.ProcIndexBuffer.IsEmpty());
        Sections[K]=Data;Tris[Count++]=Data.ProcIndexBuffer.Num();
    }
    int GetNumSections()const{return Count;}
    void SetMaterial(int Id,UMaterialInterface* M){CHECK_CASE(M&&Id<Count);Slots[Id]=M;}
    void SetMeshSectionVisible(int Id,bool S){CHECK_CASE(Id<Count);Show[Id]=S;}
    void SetVisibility(bool V){Visible=V;}
    void SetCollisionEnabled(ECollisionEnabled){}
    void SetCanEverAffectNavigation(bool V){CHECK_CASE(!V);}
    void SetGenerateOverlapEvents(bool V){CHECK_CASE(!V);}
    void SetReceivesDecals(bool V){CHECK_CASE(!V);}
    void SetCastShadow(bool){}
    void RegisterComponent(){CHECK_CASE(!Registered&&!Destroyed&&Parent&&Parent->Registered);Registered=true;}
    void DestroyComponent(){CHECK_CASE(!Destroyed);Destroyed=true;Registered=false;}
    void SetupAttachment(UProceduralMeshComponent* P){CHECK_CASE(P&&!Registered);Parent=P;}
};
class AActor{
public:
    UProceduralMeshComponent Root;
    AActor(){Root.Registered=true;}
    std::vector<std::unique_ptr<UProceduralMeshComponent>> Nodes;
    std::vector<std::unique_ptr<UMaterialInstanceDynamic>> Materials;
    UProceduralMeshComponent* GetRootComponent(){return &Root;}
};
UMaterialInstanceDynamic* UMaterialInstanceDynamic::Create(UMaterialInterface*,AActor* A){
    return A->Materials.emplace_back(std::make_unique<UMaterialInstanceDynamic>()).get();
}
template<class T>T* NewObject(AActor* A){
    return A->Nodes.emplace_back(std::make_unique<T>()).get();
}
template<class T> T* Cast(UMaterialInterface* M){return dynamic_cast<T*>(M);}
namespace FMemory{void Memcpy(void* D,const void* S,std::size_t N){std::memcpy(D,S,N);}}
#include "SightlineVisual.h"
struct FHostile
{
    AActor* Actor=nullptr;
    int Type=0,Pattern=0;
    float Wind=0,WindMax=.5f,Strike=0,Dash=0,Guard=0,Stun=0,Flash=0,Stride=0,Strafe=0,Phase=0;
    SightlineVisual::FRig Sight;
    UProceduralMeshComponent* Core=nullptr;
    UProceduralMeshComponent* Limb[4]{};
};
static int Fallback=0;
static void FluxLoadMesh(UProceduralMeshComponent*,const FString&){++Fallback;}
static FString Name(int,int,int){return "";}
bool StudioMotion::Legacy(){return false;}
// INCLUDES
int main(int argc,char** argv)
{
    const std::string Mode=argc>1?argv[1]:"";
    ClassicTest=Mode=="classic";
    Missing=Mode=="missing";
    if(!ClassicTest&&!Missing&&argc>1)FFileHelper::Suppress=argv[1];
    int Demand=0;
    for(int iter=0;iter<5;++iter)
    {
        for(int Type:{0,4})
        {
            AActor Actor;
            FHostile B;
            B.Actor=&Actor;
            B.Type=Type;
            auto* const Root=&Actor.Root;
            UProceduralMeshComponent* Foot=nullptr;
            for(int Tier:{0,1,2,1,0})
            {
                B.Wind=.19f;
                SightlineVisual::Assembly::Populate(B,Tier);
                auto& R=B.Sight;
                const bool Want=!(ClassicTest||Missing||(!Mode.empty()&&Mode.find(Tier==0?"near":Tier==1?"mid":"far")!=std::string::npos));
                CHECK_CASE(R.Pursuit==Want&&R.Tier==Tier);
                if(!Foot)Foot=B.Limb[0];
                CHECK_CASE(Foot==R.Part[0]&&B.Limb[0]==Foot);
                if(!Want){CHECK_CASE(!R.Signal.IsValid());continue;}
                CHECK_CASE(R.Signal.IsValid()&&R.LightCode>29);
                int Lights=0,Faces=0,Sections=0;
                for(int i=0;i<12;++i)
                {
                    auto* Mesh=R.Part[i];
                    if(i>=SightlineVisual::Count(Tier)){CHECK_CASE(!Mesh);continue;}
                    CHECK_CASE(Mesh&&Mesh->Registered&&Mesh->Parent==Root&&!Mesh->Destroyed);
                    for(int j=0;j<Mesh->Count;++j)
                    {
                        ++Sections;
                        CHECK_CASE(Mesh->Slots[j]);
                        Faces+=Mesh->Tris[j];
                        Lights+=Mesh->Slots[j]==R.Signal.Get();
                    }
                }
                CHECK_CASE(Lights==3&&Sections==(Tier==0?15:8));
                CHECK_CASE(Faces>800&&Faces<=(Tier==0?13500:Tier==1?1950:1200));
                const auto Count=Actor.Materials.size();
                B.Wind=0;B.Pattern++;
                for(int j=0;j<=100;++j)
                {
                    B.Strike=std::max(0.f,.34f-.004f*j);
                    SightlineVisual::Assembly::Apply(B,j*.004f,-8);
                    CHECK_CASE(Count==Actor.Materials.size());
                }
            }
        }
        if(iter==0)Demand=FFileHelper::Reads;
        CHECK_CASE(Demand==FFileHelper::Reads);
    }
    if(Mode.empty())CHECK_CASE(!Fallback&&Demand==26);
    else CHECK_CASE(Fallback>0);
    std::printf("PASS %s actual parser/populate/apply, %d part reads, %d fallback calls\n",Mode.c_str(),Demand,Fallback);
}
