"""Run mesh and timing math in an ordinary C++20 process, independent of Unreal."""
from pathlib import Path
import re,os,shutil,subprocess,tempfile,sys
base=Path(__file__).resolve().parent
src=base.parent/'Source/Flux'
if not (src/'FluxRibbons.cpp').is_file():src=base/'Source/Flux'
def read(n):return (src/n).read_text(encoding='utf-8-sig')
code=r"""
#include <algorithm>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <cassert>
#include <string>
#include <cstdint>
using int32=int;
enum class EAllowShrinking{No};
constexpr double UE_DOUBLE_PI=3.141592653589793,UE_DOUBLE_TWO_PI=UE_DOUBLE_PI*2.;
constexpr int INDEX_NONE=-1;
#define TEXT(x) x
template<class T>struct TWeakObjectPtr{ T* Get()const{return nullptr;} };
class UProceduralMeshComponent{public:void SetVisibility(bool){} void ClearAllMeshSections(){} };
struct FLinearColor{float R,G,B;};
template<class T>struct TArray:std::vector<T>
{
 int Num()const{return int(this->size());}
 bool IsEmpty()const{return this->empty();}
 void Add(T t){this->push_back(t);}
 void Append(std::initializer_list<T> list){this->insert(this->end(),list.begin(),list.end());}
 void Reset(){this->clear();}
 template<class P>void RemoveAll(P p){std::erase_if(*this,p);}
 template<class P>int IndexOfByPredicate(P p)const{int i=0;for(const auto& v:*this){if(p(v))return i;++i;}return -1;}
 template<class P>bool ContainsByPredicate(P p)const{return IndexOfByPredicate(p)!=-1;}
 template<class P>T* FindByPredicate(P p){for(auto& v:*this)if(p(v))return &v;return nullptr;}
 void RemoveAt(int i,int n,EAllowShrinking){this->erase(this->begin()+i,this->begin()+i+n);}
};
struct FVector
{
 double X,Y,Z;
 static const FVector UpVector,ZeroVector,RightVector,ForwardVector;
 FVector(double x,double y,double z):X(x),Y(y),Z(z){}
 explicit FVector(double s=0):X(s),Y(s),Z(s){}
 FVector operator+(FVector v)const{return {X+v.X,Y+v.Y,Z+v.Z};}
 FVector operator-(FVector v)const{return {X-v.X,Y-v.Y,Z-v.Z};}
 FVector operator*(double s)const{return {X*s,Y*s,Z*s};}
 friend FVector operator*(double s,FVector v){return v*s;}
 FVector& operator/=(double s){return *this=(*this)*(1./s);}
 FVector& operator+=(FVector d){return *this=(*this)+d;}
 FVector& operator-=(FVector d){return *this=(*this)-d;}
 double operator|(FVector v)const{return X*v.X+Y*v.Y+Z*v.Z;}
 FVector operator^(FVector v)const{return {Y*v.Z-Z*v.Y,Z*v.X-X*v.Z,X*v.Y-Y*v.X};}
 double SizeSquared()const{return (*this)|(*this);}
 double Size()const{return sqrt(SizeSquared());}
 bool ContainsNaN()const{return !std::isfinite(SizeSquared());}
 static double DistSquared(FVector a,FVector b){return (a-b).SizeSquared();}
 FVector GetSafeNormal(double t=1e-8,FVector f=ZeroVector)const{return SizeSquared()>t?(*this)*(1./Size()):f;}
};
const FVector FVector::UpVector{0,0,1},FVector::ForwardVector{1,0,0},FVector::RightVector{0,1,0},FVector::ZeroVector{};
struct FMath{
 static double Sin(double a){return sin(a);} static double Cos(double a){return cos(a);}
 static double Sqrt(double a){return sqrt(a);} static double Abs(double a){return fabs(a);}
 static bool IsFinite(double a){return std::isfinite(a);}
 template<class T>static T Min(T a,T b){return std::min(a,b);}
 template<class T>static T Max(T a,T b){return std::max(a,b);}
 template<class T>static T Clamp(T a,T b,T c){return std::clamp(a,b,c);}
 static FVector ClosestPointOnSegment(FVector p,FVector a,FVector b){
    auto n=b-a;return a+n*Clamp(((p-a)|n)/n.SizeSquared(),0.,1.);}
};
using FString=std::string;
void TestTrue(std::string label,bool ok){std::cout<<(ok?"PASS ":"FAIL ")<<label<<std::endl;if(!ok)std::exit(1);}
void TestEqual(std::string label,int a,int b){std::cout<<a<<" vs "<<b<<" "; TestTrue(label,a==b);}
"""
def cpp(v):return re.sub(r'^#.*$', '',v,flags=re.M)
code+=cpp(read('FluxRibbons.h'))
code+=cpp(read('FluxRibbons.cpp').split('void FFluxRibbons::Frame')[0])
l=read('MoonEvents.cpp')
code+=cpp(l.split('void Moonwell::FX')[0])
def tests(l,name,decl):
    p=l.split('bool '+name+'::RunTest(')[1].split('#endif')[0]
    return 'bool '+decl+"()"+p[p.index('{'):]+'\n'
code+=tests(l,'FMoonwellRibbonTest','companions')
additional=''
if (src/'PatrolFX.cpp').is_file():
    r=read('PatrolFX.cpp')
    code+=cpp(r.split('void PatrolFX::Cue')[0])
    code+=tests(r,'FPatrolInkTest','patrol')
    additional='if(!patrol())return 2;'
if (src/'HelmLight.cpp').is_file():
    r=read('HelmLight.cpp')
    code+=cpp(r.split('void HelioLight::Cue')[0])
    code+=tests(r,'FSolarLightsTest','solstice')
    additional+='if(!solstice())return 3;'
if (src/'CrownLight.cpp').is_file():
    r=read('CrownLight.cpp')
    code+=cpp(r.split('void CrownLight::Cue')[0])
    code+=tests(r,'FCrownGlowTest','crown')
    additional+='if(!crown())return 4;'
code+='int main(){if(!companions())return 1;'+additional+'return 0;}'
with tempfile.TemporaryDirectory(prefix='flux-pen-') as folder:
    target=Path(folder)
    (target/'test.cpp').write_text(code,encoding='utf-8')
    if os.name=='nt':
        env=dict(os.environ)
        if not shutil.which('cl'):
            setup=Path(os.environ["ProgramFiles(x86)"])/"Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat"
            out=subprocess.check_output(f'"{setup}" >NUL && set',shell=True,text=True)
            env.update(dict(l.split('=',1) for l in out.splitlines() if '=' in l and not l.startswith('=')))
        cl=shutil.which('cl',path=env.get('Path',env.get('PATH')))
        env.update(TEMP=folder,TMP=folder)
        subprocess.run([cl,"/nologo","/std:c++20","/O2","/W4","/WX","/EHsc","test.cpp"],cwd=target,env=env,check=True)
        binary=target/'test.exe'
    else:
        subprocess.run(['c++','-O2','-std=c++20','test.cpp','-o','test'],cwd=target,check=True)
        binary=target/'test'
    subprocess.run([str(binary)],cwd=target,check=True)

