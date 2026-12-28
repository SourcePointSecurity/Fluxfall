// Portable test double used by WitnessBindings.py. Excluded from UBT.
// Deliberately simple draw counts, fallback asset conditions and material counters.
// Real component registration and rendering are verified by FluxWitness.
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
#include "WitnessOptic.h"
#include "AetherKinetics.h"
#include <iterator>
#define UE_ARRAY_COUNT(x) std::size(x)
#define CHECK_CASE(x) do{if(!(x)){std::fprintf(stderr,"Witness check failed line %d: %s\n",__LINE__,#x);std::exit(2);}}while(false)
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
    float Sin(float X){return std::sin(X);}
    int RoundToInt(float X){return int(std::round(X));}
    int Min(int X,int Y){return std::min(X,Y);}
}
namespace FFileHelper{
    static int Reads=0;
    static const char* Suppress="";
    bool LoadFileToArray(TArray<uint8>& Data,const char* Path){
        ++Reads;
        if(*Suppress&&std::string(Path).find("witness_")!=std::string::npos&&std::string(Path).find(Suppress)!=std::string::npos)return false;
        std::ifstream File(Path,std::ios::binary);
        if(!File){
            for(const auto& Dir:{"../../../Vanguard/Armory/Content/Models/","../../../Aether/Guard/Content/Models/"}){
                const std::string P=Path;
                File=std::ifstream(Dir+P.substr(P.rfind('/')+1),std::ios::binary);
                if(File)break;
            }
        }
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
};
const FVector FVector::ZeroVector;
namespace FMath{
    FLinearColor Lerp(FLinearColor A,FLinearColor B,float T){
        return {A.R+(B.R-A.R)*T,A.G+(B.G-A.G)*T,A.B+(B.B-A.B)*T};
    }
}
template<class T>bool IsValid(T* P){return P!=nullptr;}
template<class T>struct TWeakObjectPtr{
    T* P=nullptr;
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
class UMaterialInterface{};
template<class T>T* LoadObject(void*,const char*,void*,int){static T Mat;return &Mat;}
class UMaterialInstanceDynamic:public UMaterialInterface{
public:
    FLinearColor Color;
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
    void SetProcMeshSection(int K,const FProcMeshSection& Data){
        CHECK_CASE(K==Count&&Count<5&&!Data.bEnableCollision&&!Data.ProcIndexBuffer.IsEmpty());
        Tris[Count++]=Data.ProcIndexBuffer.Num();
    }
    int GetNumSections()const{return Count;}
    void SetMaterial(int Id,UMaterialInterface* M){CHECK_CASE(M&&Id<Count);}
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
// RIG
class AField{};
struct FHostile{
    struct {int Kind=1,Rank=0;} Patrol;
    struct FShared{
        std::shared_ptr<VanguardVisual::FRig> P;
        void operator=(std::shared_ptr<VanguardVisual::FRig> R){P=R;}
        bool IsValid()const{return bool(P);}
    } PatrolRig;
    AActor* Actor=nullptr;
    UProceduralMeshComponent* Limb[4]{};
    UProceduralMeshComponent* Core=nullptr;
};
// BINDINGS
int main(int argc,char** argv){
    namespace G=VanguardVisual;
    AField Field;
    int Missing=0;
    if(argc>1)FFileHelper::Suppress=argv[1];
    ClassicTest=argc>1&&std::string(argv[1])=="classic";
    int Frames=0;
    for(int I=0;I<7;++I){
        FHostile B{};
        AActor Actor;
        B.Actor=&Actor;
        B.Patrol.Rank=std::max(0,I-3);
        B.Patrol.Kind=I<4?I+1:AetherGuard::HostGuild(B.Patrol.Rank);
        CHECK_CASE(G::Bind(Field,B));
        CHECK_CASE(!G::Bind(Field,B));
        auto& R=*B.PatrolRig.P;
        if(!R.Witness)++Missing;
        CHECK_CASE(R.Part[3]==B.Core&&R.Sections[0]==25&&R.Sections[1]==(R.Rank?20:16));
        const int Calls=FFileHelper::Reads;
        for(int J=0;J<480;++J){
            int Tier=J%3==2?1:0;
            G::Retier(R,Tier);
            int cost=0,draw=0;
            for(const auto& M:Actor.Nodes){
                if(M->Destroyed){CHECK_CASE(!M->Registered);continue;}
                CHECK_CASE(M->Registered);
                if(!M->Visible)continue;
                for(int K=0;K<M->Count;++K)if(M->Show[K]){++draw;cost+=M->Tris[K];}
            }
            CHECK_CASE(draw==R.Sections[Tier]+(R.Witness&&!Tier?2:0));
            CHECK_CASE(cost<=(R.Rank?(Tier?2400:19000):(Tier?1600:12000)));
            CHECK_CASE((R.Leaf[0]!=nullptr)==R.Witness);
            if(R.Witness)for(auto* M:R.Leaf)CHECK_CASE(M->Parent==R.Part[3]&&M->Visible==!Tier);
            VanguardKinetics::FFrame Pose;
            VanguardKinetics::FInput Input;
            Pose.Open=(J%13)/12.f;
            Input.Broken=J%37==0?.3f:0.f;
            Input.Telling=J%3!=0;
            Input.Hurt=J%7?.01f:.12f;
            Input.Age=J*.52f;
            G::Signal(R,Pose,Input,J%2?100:0);
            CHECK_CASE(FFileHelper::Reads==Calls);
            ++Frames;
        }
    }
    CHECK_CASE(Missing==(argc>1?7:0));
    std::printf("PASS %s fallback %d/7, reads %d, tier changes & colors %d\n",
                argc>1?argv[1]:"new",Missing,FFileHelper::Reads,Frames);
}
