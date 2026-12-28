#include <cassert>
#include <cstdio>
#include <fstream>
#include <vector>
#include <map>
#include <deque>
#include <string>
#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <cstdint>
#include <cstring>
// Narrow, test-only facsimile for exercising actual RailArt.cpp in a plain C++ compiler.
// No Unreal headers, UObjects, rendering, filesystem writes or gameplay dependencies.
#define TEXT(t) t
#define check assert
#define UE_LOG(...) (void)0
#define MoveTemp std::move
using uint8=unsigned char;using int32=int32_t;using TCHAR=char;
inline bool IsInGameThread(){return true;}
enum class ESearchCase {CaseSensitive};
enum class ECollisionEnabled {NoCollision};
struct FString:std::string {
    using std::string::string;
    FString(const std::string& v):std::string(v){}
    bool StartsWith(const FString& v,ESearchCase)const{return rfind(v,0)==0;}
    bool EndsWith(const FString& v)const{return size()>=v.size() && compare(size()-v.size(),v.size(),v)==0;}
    bool Equals(const FString& v,ESearchCase)const{return *this==v;}
    const char* operator*()const{return c_str();}
    FString Mid(size_t n)const{return substr(n);}
    size_t Len()const{return size();}
    FString operator/(const FString& v)const{return *this+"/"+v;}
};
namespace FCString {inline size_t Strlen(const char* v){return std::strlen(v);}}
template<int N> struct TInlineAllocator{};
template<class T,class A=void>struct TArray:std::vector<T>{
   using std::vector<T>::vector;
   int32 Num()const{return int32(this->size());}
   bool IsEmpty()const{return this->empty();}
   T* GetData(){return this->data();}
   void Reserve(int32 n){this->reserve(n);}
   int32 AddDefaulted(){this->emplace_back();return Num()-1;}
   T& AddDefaulted_GetRef(){return this->emplace_back();}
   void Add(T v){this->push_back(v);}
   template<class P>T* FindByPredicate(P p){for(auto& i:*this)if(p(i))return &i;return nullptr;}
};
template<class K,class V> struct TMap:std::map<K,V> {
    V* Find(const K& k){auto i=this->find(k);return i==this->end()?nullptr:&i->second;}
    V& Add(const K& k){return (*this)[k];}
    V& Add(const K& k,V&& v){return (*this)[k]=std::move(v);}
};
namespace FPaths{ inline FString ProjectContentDir(){return "../Content";}}
namespace FFileHelper{
 inline std::string Inject;
 inline bool LoadFileToArray(TArray<uint8>& v,const char* p){
   if(!Inject.empty()){v.assign(Inject.begin(),Inject.end());return true;}
   std::ifstream f(p,std::ios::binary);if(!f)return false;
   v.assign(std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>());return true;
 }
}
namespace FMath{
 template<class T> T Min(T a,T b){return std::min(a,b);}
 template<class T> T Max(T a,T b){return std::max(a,b);}
 template<class T> T Max3(T a,T b,T c){return Max(Max(a,b),c);}
 template<class T> T Clamp(T a,T b,T c){return std::clamp(a,b,c);}
 inline double Sin(double v){return sin(v);}
 inline double Cos(double v){return cos(v);}
 inline double Abs(double v){return fabs(v);}
 inline bool IsFinite(double v){return std::isfinite(v);}
 inline int32 RoundToInt(double v){return int32(round(v));}
}
template<class T> struct Vec {
 T X{},Y{},Z{};
 static const Vec ForwardVector,UpVector;
 Vec()=default;
 Vec(T x,T y,T z):X(x),Y(y),Z(z){}
 template<class U> explicit Vec(const Vec<U>& v):X(T(v.X)),Y(T(v.Y)),Z(T(v.Z)){}
 bool operator==(Vec v)const{return X==v.X&&Y==v.Y&&Z==v.Z;}
 Vec operator-(Vec v)const{return {X-v.X,Y-v.Y,Z-v.Z};}
 static Vec CrossProduct(Vec a,Vec b){return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};}
 static T DotProduct(Vec a,Vec b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
 T SizeSquared()const{return DotProduct(*this,*this);}
 Vec GetSafeNormal()const{double d=std::sqrt(SizeSquared());return d>1.e-4?Vec(T(X/d),T(Y/d),T(Z/d)):Vec();}
 bool Equals(Vec v,double eps)const{return (*this-v).GetAbsMax()<=eps;}
 T GetMin()const{return std::min({X,Y,Z});}
 T GetMax()const{return std::max({X,Y,Z});}
 T GetAbsMax()const{return std::max({std::abs(X),std::abs(Y),std::abs(Z)});}
};
template<class T> const Vec<T> Vec<T>::ForwardVector(1,0,0);
template<class T> const Vec<T> Vec<T>::UpVector(0,0,1);
using FVector=Vec<double>;using FVector3f=Vec<float>;
struct FVector2D {double X,Y; FVector2D(double x=0,double y=0):X(x),Y(y){}};
struct FTransform {
 FVector Scale{1,1,1},At{};double Rot{};
 bool ContainsNaN()const{return !std::isfinite(Rot+At.X+At.Y+At.Z+Scale.X+Scale.Y+Scale.Z);}
 FVector GetScale3D()const{return Scale;}
 FVector GetTranslation()const{return At;}
 FTransform GetRotation()const{return *this;}
 bool IsNormalized()const{return std::isfinite(Rot);}
 FVector TransformPosition(FVector v)const{
   double x=v.X*Scale.X,y=v.Y*Scale.Y,c=cos(Rot),s=sin(Rot);
   return {At.X+c*x-s*y,At.Y+s*x+c*y,At.Z+v.Z*Scale.Z};
 }
};
struct FColor{
 uint8 R,G,B,A;
 static const FColor Black;
 FColor(uint8 r=0,uint8 g=0,uint8 b=0,uint8 a=255):R(r),G(g),B(b),A(a){}
 bool operator==(FColor c)const{return R==c.R&&G==c.G&&B==c.B&&A==c.A;}
 bool operator!=(FColor c)const{return !(*this==c);}
};
const FColor FColor::Black{};
struct FLinearColor{
 float R=1,G=1,B=1,A=1;
 static FLinearColor FromSRGBColor(FColor c){
    auto L=[](float v){v/=255.f;return v<.04045f?v/12.92f:std::pow((v+.055f)/1.055f,2.4f);};
    return {L(c.R),L(c.G),L(c.B),1};
 }
 FColor ToFColor(bool)const{
   auto b=[](float v){return uint8(std::round(255*std::clamp(v,0.f,1.f)));};
   return {b(R),b(G),b(B),b(A)};
 }
 FLinearColor operator/(float v)const{return {R/v,G/v,B/v,A/v};}
};
struct FProcMeshTangent{FVector U;FProcMeshTangent(FVector u={},bool=false):U(u){}};
struct Vertex{FVector Position,Normal;FVector2D UV0;FProcMeshTangent Tangent;FColor Color;};
struct Box{void operator+=(FVector){}};
struct FProcMeshSection{TArray<Vertex> ProcVertexBuffer;TArray<int> ProcIndexBuffer;Box SectionLocalBox;bool bEnableCollision=true;};
struct UMaterialInterface{int code=0;};
static int blocked=0;
static bool basic=false;
static constexpr int LOAD_NoWarn=0;
namespace FParse{inline bool Param(const char*,const char*){return basic;}}
namespace FCommandLine{inline const char* Get(){return "";}}
template<class T>T* LoadObject(void*,const FString& n,void* =nullptr,int=0){
 static T Materials[9];
 int k=n.find("M_Cistern")!=n.npos?1:n.find("Galleria")!=n.npos?2:n.find("Signal")!=n.npos?4:8;
 Materials[k].code=k;return (blocked&k)?nullptr:Materials+k;
}
struct UMaterialInstanceDynamic:UMaterialInterface{
 static UMaterialInstanceDynamic* Create(UMaterialInterface* src,void*){
   static std::deque<UMaterialInstanceDynamic> items;
   if(!src||blocked&16)return nullptr;
   auto& m=items.emplace_back();m.code=src->code;return &m;
 }
 void SetVectorParameterValue(const char*,FLinearColor){}
};
struct UProceduralMeshComponent{
 TArray<FProcMeshSection> Data;TArray<int> Mats;
 bool shadow=false;float fade=0;
 void SetCollisionEnabled(ECollisionEnabled){}
 void SetCanEverAffectNavigation(bool v){assert(!v);}
 void SetGenerateOverlapEvents(bool v){assert(!v);}
 void SetCastShadow(bool b){shadow=b;}
 void SetCullDistance(float v){fade=v;}
 void ClearAllMeshSections(){Data.clear();}
 void EmptyOverrideMaterials(){Mats.clear();}
 void SetProcMeshSection(int i,const FProcMeshSection& S){assert(Data.Num()==i&&!S.bEnableCollision);Data.Add(S);}
 void SetMaterial(int i,UMaterialInterface* M){assert(Mats.Num()==i&&M);Mats.Add(M->code);}
};
bool IsValid(void* p){return p!=nullptr;}
#include "MillsRuntime.inc"
static int64_t vertices=0,faces=0,scenes=0;
void Test(UProceduralMeshComponent& m,int count){
 assert(!m.Data.empty()&&m.Data.Num()<=10&&m.Data.Num()==m.Mats.Num()&&m.fade==6000);
 int n=0;
 for(const auto& group:m.Data){
   const auto& vs=group.ProcVertexBuffer;
   const auto& ids=group.ProcIndexBuffer;
   assert(ids.Num()%3==0);
   for(int i=0;i<ids.Num();i+=3){
       const auto &A=vs.at(ids[i]),&B=vs.at(ids[i+1]),&C=vs.at(ids[i+2]);
       auto N=FVector::CrossProduct(C.Position-A.Position,B.Position-A.Position).GetSafeNormal();
       assert(A.Normal.Equals(N,2e-6)&&B.Normal.Equals(N,2e-6)&&C.Normal.Equals(N,2e-6));
       ++n;
   }
   for(auto& V:vs){
       auto N=V.Normal,U=V.Tangent.U,B=FVector::CrossProduct(N,U);
       assert(fabs(N.SizeSquared()-1)<1e-6&&fabs(U.SizeSquared()-1)<1e-6&&fabs(B.SizeSquared()-1)<1e-6);
       assert(fabs(FVector::DotProduct(V.Position,U)-V.UV0.X*150)<1e-6);
       assert(fabs(FVector::DotProduct(V.Position,B)-V.UV0.Y*150)<1e-6);
       assert(V.Color.A==0||V.Color.A==232);
       ++vertices;
   }
 }
 assert(n==count);faces+=n;++scenes;
}
int main(int argc,char**){
 using namespace RailArt;
 using namespace Detail;
 basic=argc>1;
 const FLinearColor Light{.45f,1.6f,.76f,1.f};
 UProceduralMeshComponent Mesh;
 for(const char* key:{"reservoir","clock"}){
   for(const char* part:{"base","rotor","base_lo","rotor_lo","console","valve","rail","rib","endpost","facade","portal","story0","story1","story2","story3","story4"}){
     const FString name=FString("cis_")+key+"_"+part;
     TArray<FFace> raw;
     assert(Read(name,raw));
     bool console=name.EndsWith("_console");
     assert(Mills::Supported(name,false));
     for(int mask:{0,1,3,7}){
        blocked=mask;
        auto* cue=Load(&Mesh,name,Light,6000,false);
        assert(console==(cue!=nullptr));
        Test(Mesh,raw.Num());
        if(mask<3&&!basic){
            assert(Mesh.Mats.Num()==(console?2:1));
            assert(Mesh.Mats[0]==(mask==0?1:2));
        } else assert(Mesh.Mats.Num()>1);
        if(cue)assert(cue->code==(mask==7?8:4));
     }
     auto original=Mesh.Mats;blocked=15;
     assert(!Load(&Mesh,name,Light,400,false)&&original==Mesh.Mats&&Mesh.fade==6000);
     blocked=0;
     TArray<FTransform> ts;
     for(int j=0;j<20;++j){
        FTransform t;t.Rot=j*1.163;t.At={j*561.,j*-345.,j*12.};
        t.Scale={1.+.02*j,.73+.01*j,.92};ts.Add(t);
     }
     bool batchable=name.EndsWith("_rail")||name.EndsWith("_endpost")||name.EndsWith("_rib");
     assert(Batch(&Mesh,name,Light,6000,ts)==batchable);
     if(!batchable)continue;
     Test(Mesh,raw.Num()*ts.Num());
     if(!basic)assert(Mesh.Mats.Num()==1);
     assert(Mesh.Data[0].ProcVertexBuffer[0].Position.Equals(ts[0].TransformPosition(FVector(raw[0].P[0])),.001));
     ts[0].Scale.Z=-1;
     assert(!Batch(&Mesh,name,Light,300,ts));
     ts[0].Scale.Z=1;ts[0].At.Y=std::numeric_limits<double>::quiet_NaN();
     assert(!Batch(&Mesh,name,Light,300,ts));
     ts[0].At.Y=1000001;
     assert(!Batch(&Mesh,name,Light,300,ts));
     ts.clear();assert(!Batch(&Mesh,name,Light,300,ts));
     ts.resize(129);assert(!Batch(&Mesh,name,Light,300,ts));
     assert(Mesh.fade==6000);
   }
 }
 for(auto n:{"cis_clock_story5","cis_Reservoir_rail","cis_../","cis_clock_../rail","cis_reservoir_rib.tri","cis_clock_base_lo2"}){
   assert(!Mills::Supported(n,false)&&!Load(&Mesh,n,Light,1,true));
 }
 for(auto b:{" ","255 0 0 0 1 2 3 4 5 6 7 8","40 40 40 0 0 0 0 1 0 0 0 0","-2 0 0 0 0 0 1 0 0 0 1 0","70 70 70 0 0 0 1.0001 0 0 0 1 0","8 8 8 0 0 0 0 0 0 0 0 1025"}){
    FFileHelper::Inject=b;TArray<FFace> empty;assert(!Read("invalid",empty)&&empty.IsEmpty());
 }
 blocked=16;
 assert(!Load(&Mesh,"cis_clock_console",Light,350,true)&&Mesh.fade==6000);
 std::printf("PASS actual runtime Cistern %s, %lld submissions, %lld faces, %lld vertex UV/tangent tests, invalid paths/bytes/transforms and fallback\n",
     basic?"BasicRailArt":"standard",static_cast<long long>(scenes),static_cast<long long>(faces),static_cast<long long>(vertices));
}
