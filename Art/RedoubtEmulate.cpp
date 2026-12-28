// Portable test double used by RedoubtNative.py. Excluded from UBT.
// Deliberately simple immediate transforms, parent visibility and material counters.
// Real component registration and rendering are verified by FluxRedoubtArt.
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
#include "RedoubtMotion.h"
#define CHECK_CASE(x) do{if(!(x)){std::fprintf(stderr,"Redoubt check failed line %d: %s\n",__LINE__,#x);std::exit(2);}}while(false)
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
    int Min(int X,int Y){return std::min(X,Y);}
}
namespace FFileHelper{
    static int Reads=0;
    static int FailRead=0;
    bool LoadFileToArray(TArray<uint8>& Data,const char* Path){
        ++Reads;
        if(FailRead==Reads)return false;
        std::ifstream File(Path,std::ios::binary);
        if(!File)return false;
        Data.assign(std::istreambuf_iterator<char>(File),std::istreambuf_iterator<char>());
        return true;
    }
}
struct FColor{
    uint8 R,G,B,A;
    FColor(uint8 r=0,uint8 g=0,uint8 b=0,uint8 a=255):R(r),G(g),B(b),A(a){}
    bool operator==(FColor C)const{return R==C.R&&G==C.G&&B==C.B&&A==C.A;}
    bool operator!=(FColor C)const{return !(*this==C);}
};
struct FLinearColor{
    float R=1,G=1,B=1;
    FLinearColor operator*(float K)const{return {K*R,K*G,K*B};}
    static FLinearColor FromSRGBColor(FColor C){return {C.R/255.f,C.G/255.f,C.B/255.f};}
    static const FLinearColor White;
};
const FLinearColor FLinearColor::White;
struct FVector3f{
    float X=0,Y=0,Z=0;
    float SizeSquared()const{return X*X+Y*Y+Z*Z;}
    FVector3f operator-(FVector3f P)const{return {X-P.X,Y-P.Y,Z-P.Z};}
    static FVector3f CrossProduct(FVector3f A,FVector3f B){
        return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
    }
};
struct FFace{FColor Swatch;FVector3f P[3];};
const FColor MovingMark(255,53,92),StaticMark(255,240,255);
struct FVector{
    double X,Y,Z;
    FVector(double x=0,double y=0,double z=0):X(x),Y(y),Z(z){}
    FVector operator+(FVector P)const{return {X+P.X,Y+P.Y,Z+P.Z};}
    FVector operator*(double T)const{return {X*T,Y*T,Z*T};}
    bool ContainsNaN()const{return !std::isfinite(X+Y+Z);}
    bool Equals(FVector P,double E=.01)const{return std::abs(X-P.X)<E&&std::abs(Y-P.Y)<E&&std::abs(Z-P.Z)<E;}
    static const FVector ZeroVector;
};
const FVector FVector::ZeroVector;
struct FRotator{
    double Pitch,Yaw,Roll;
    FRotator(double p=0,double y=0,double r=0):Pitch(p),Yaw(y),Roll(r){}
    FVector Rotate(FVector V)const{
        const double D=3.141592653589793/180;
        const double p=Pitch*D,y=Yaw*D,r=Roll*D;
        const double u=V.Y*cos(r)+V.Z*sin(r),v=V.Z*cos(r)-V.Y*sin(r);
        const double x=V.X*cos(p)-v*sin(p);
        return {x*cos(y)-u*sin(y),x*sin(y)+u*cos(y),V.X*sin(p)+v*cos(p)};
    }
    FVector Vector()const{return Rotate({1,0,0});}
    FRotator Quaternion()const{return *this;}
    bool Equals(FRotator Q,double E)const{return Vector().Equals(Q.Vector(),E);}
};
template<class T> struct TWeakObjectPtr{
    T* P=nullptr;
    void Reset(){P=nullptr;}
    void operator=(T* V){P=V;}
    T* Get() const{return P;}
    bool IsValid() const{return P!=nullptr;}
    T* operator->()const{return P;}
};
template<class T>bool IsValid(T* P){return P!=nullptr;}
enum class ECollisionEnabled {NoCollision,Blocking};
enum class ESpawnActorCollisionHandlingMethod {AlwaysSpawn};
const int RF_Transient=1;
struct FActorSpawnParameters{
    int ObjectFlags=0;
    ESpawnActorCollisionHandlingMethod SpawnCollisionHandlingOverride{};
};
static int Paints=0;
class UMaterialInstanceDynamic{
public:
    void SetVectorParameterValue(const char* Param,FLinearColor C){
        CHECK_CASE(std::string(Param)=="Color"&&std::isfinite(C.R+C.G+C.B));
        ++Paints;
    }
};
struct FSection{
    bool bEnableCollision=false,bSectionVisible=true;
    TArray<int> ProcIndexBuffer;
};
class UProceduralMeshComponent{
public:
    UMaterialInstanceDynamic Cue;
    FSection Sections[2];
    int N=0;
    FVector Location;
    FRotator Rotation;
    UProceduralMeshComponent* Parent=nullptr;
    bool Visible=true,Registered=false,Overlap=true,Nav=true;
    ECollisionEnabled Collision=ECollisionEnabled::Blocking;
    void SetWorldLocationAndRotation(FVector P,FRotator R){Location=P;Rotation=R;}
    void SetRelativeLocationAndRotation(FVector P,FRotator R){Location=P;Rotation=R;}
    UProceduralMeshComponent* GetAttachParent(){return Parent;}
    void SetupAttachment(UProceduralMeshComponent* M){CHECK_CASE(M);Parent=M;}
    FVector TransformPosition(FVector P) const{
        P=Location+Rotation.Rotate(P);
        return Parent?Parent->TransformPosition(P):P;
    }
    bool ContainsNaN()const{return GetComponentLocation().ContainsNaN();}
    FVector GetComponentLocation()const{return TransformPosition({});}
    FVector GetRelativeLocation()const{return Location;}
    FRotator GetRelativeRotation()const{return Rotation;}
    const auto& GetComponentTransform()const{return *this;}
    void SetCollisionEnabled(ECollisionEnabled E){Collision=E;}
    ECollisionEnabled GetCollisionEnabled() const{return Collision;}
    void SetCanEverAffectNavigation(bool B){Nav=B;}
    void SetGenerateOverlapEvents(bool B){Overlap=B;}
    bool GetGenerateOverlapEvents()const{return Overlap;}
    void SetVisibility(bool B){Visible=B;}
    bool IsVisible()const{return Visible;}
    bool IsRegistered()const{return Registered;}
    void RegisterComponent(){
        CHECK_CASE(!Registered&&(!Parent||Parent->Registered)&&!Nav&&!Overlap&&N);
        Registered=true;
    }
    void SetCastShadow(bool){}
    int GetNumSections()const{return N;}
    FSection* GetProcMeshSection(int I){return I<N?Sections+I:nullptr;}
    bool GetMaterial(int I)const{return I<N;}
};
class AActor{
public:
    bool Killed=false;
    UProceduralMeshComponent* Root=nullptr;
    std::vector<std::unique_ptr<UProceduralMeshComponent>> Items;
    void SetRootComponent(UProceduralMeshComponent* P){Root=P;}
    void SetActorEnableCollision(bool Active){CHECK_CASE(!Active);}
    bool IsActorBeingDestroyed()const{return Killed;}
    void Destroy(){CHECK_CASE(!Killed);Killed=true;}
};
template<class T>T* NewObject(AActor* A){
    CHECK_CASE(!A->Killed);
    return A->Items.emplace_back(std::make_unique<T>()).get();
}
struct UWorld{
    std::vector<std::unique_ptr<AActor>> Actors;
    template<class T>T* SpawnActor(FActorSpawnParameters P){
        CHECK_CASE(P.ObjectFlags==RF_Transient);
        return Actors.emplace_back(std::make_unique<T>()).get();
    }
};
class AField{
public:
    UWorld Map;
    UWorld* GetWorld(){return &Map;}
};
// GENERATED:ASSETS
namespace RailArt{
    UMaterialInstanceDynamic* Load(UProceduralMeshComponent* M,const FString& Name,FLinearColor,float Cull,bool Moving){
        CHECK_CASE(Cull==0&&Moving&&RedoubtArt::Supported(Name));
        TArray<FFace> Faces;
        if(!Read(Name,Faces))return nullptr;
        M->N=1;
        for(const auto& F:Faces){
            const int I=(F.Swatch==MovingMark)?1:0;
            M->N=std::max(M->N,I+1);
            M->Sections[I].ProcIndexBuffer.push_back(3);
        }
        return M->N==1?nullptr:&M->Cue;
    }
}
// GENERATED:ADAPTER
int main(){
    using namespace RedoubtRig;
    AField Field;
    FMachine M;
    FRotator Aim(-30,230,0);
    const FVector Loc(2500,-1300,35);
    CHECK_CASE(!M.Bind(Field,EUnit(6),Loc,0)&&!M.Alive());
    CHECK_CASE(!M.Bind(Field,EUnit(2),Loc,NAN)&&!M.Alive());
    for(int K=0;K<6;++K){
        const int N=RedoubtMotion::Count(K);
        for(int J=1;J<=N;++J){
            FFileHelper::FailRead=FFileHelper::Reads+J;
            CHECK_CASE(!M.Bind(Field,EUnit(K),Loc,96));
            CHECK_CASE(!M.Alive()&&M.Muzzle().Equals({}));
            CHECK_CASE(Field.Map.Actors.back()->Killed);
        }
        CHECK_CASE(M.Bind(Field,EUnit(K),Loc,96));
        const int Bound=FFileHelper::Reads;
        auto* A=Field.Map.Actors.back().get();
        CHECK_CASE(A->Root->GetComponentLocation().Equals(Loc));
        for(int J=0;J<24000;++J){
            const int G=(J/60)%4;
            const float T=J/60.f,Fire=float(J%19)/18,HP=float(J%300)/299;
            Aim.Pitch=J%115-42;Aim.Yaw=J*11%720-360;
            M.Update(T,G,Aim,Fire,HP,1);
            const auto Before=M.Muzzle();const int Count=Paints;
            M.Update(T,G,Aim,Fire,HP,1);
            CHECK_CASE(M.Alive()&&Paints==Count&&M.Muzzle().Equals(Before));
            CHECK_CASE(FFileHelper::Reads==Bound);
            for(int L=0;L<N;++L){
                auto* Part=A->Items[L].get();
                CHECK_CASE(Part->IsVisible()==(RedoubtMotion::Grade(K,L)<=G));
                CHECK_CASE(!Part->ContainsNaN());
            }
            if(K==RedoubtMotion::Cannon&&G)
                CHECK_CASE(Before.Equals(Loc+FVector(0,0,136.6)+Aim.Vector()*(68-8*RedoubtMotion::Ease(HP>0?Fire:0))));
            if(K==RedoubtMotion::Coil&&G)CHECK_CASE(Before.Equals(Loc+FVector(0,0,106)));
            if(RedoubtMotion::Defense(K)&&!G)CHECK_CASE(Before.Equals(Loc));
        }
    }
    M.Clear();M.Clear();
    CHECK_CASE(!M.Alive()&&Paints>0);
#if !UE_BUILD_SHIPPING
    WatchShowcase::FState S;
    for(const auto& V:WatchShowcase::Views){
        const float Home=V.Unit==RedoubtMotion::Cannon?184.f:V.Yaw;
        if(V.Unit!=S.Kind){
            CHECK_CASE(S.Machine.Bind(Field,EUnit(V.Unit),Loc,Home));
            S.Kind=V.Unit;S.Root=S.Machine.Part(0);
        }
        S.Machine.Update(V.Time,V.Rank,FRotator(V.Pitch,V.Yaw,0),V.Fire,V.Health,V.Power);
        CHECK_CASE(WatchShowcase::Verify(S,V,Loc,Home));
    }
    S.Machine.Clear();
    CHECK_CASE(S.Checks==16);
#endif
    for(const auto& Actor:Field.Map.Actors)CHECK_CASE(Actor->Killed);
    CHECK_CASE(!RedoubtArt::Supported("watchrig_pad_LO"));
    std::printf("PASS shipping=%d | bindings=%zu | failed loads=48 | mask writes=%d | double poses=144000\n",
        UE_BUILD_SHIPPING,Field.Map.Actors.size(),Paints);
}
