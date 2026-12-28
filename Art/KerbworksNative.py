"""Single-process desktop proof, against an extracted copy of the game face reader
and material/assembly loops. Uses value-compatible stand-ins for vectors and arrays.
No Unreal process. Run from the staged project or merged source with Python 3.10+.
"""
from pathlib import Path
import os, subprocess, tempfile, sys
base=Path(__file__).resolve().parent.parent
src=base/'Source/Flux'
old=src/'FluxShapeData.h'
if not old.is_file():old=base/'Base/Source/Flux/FluxShapeData.h'
data=old.read_text('utf-8')
code=(src/'Kerbworks.cpp').read_text('utf-8')
def cut(text,a,b):return text[text.index(a):text.index(b,text.index(a))]
shim=r"""
#include "KerbworksLayout.h"
#include <vector>
#include <string>
#include <cassert>
#include <fstream>
#include <cstdint>
#include <cwchar>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <array>
using uint8=uint8_t;using int32=int32_t;using TCHAR=wchar_t;
constexpr int INDEX_NONE=-1;
struct FColor{uint8 R,G,B,A=255;bool operator==(const FColor&)const=default;};
struct FLinearColor{
    float r,g,b;
    FLinearColor operator*(float k)const{return {k*r,k*g,k*b};}
    FLinearColor operator+(FLinearColor c)const{return {r+c.r,g+c.g,b+c.b};}
    static FLinearColor FromSRGBColor(FColor c){
        auto cv=[](uint8 v){float n=float(v)/255.f;return n<=.04045f?n/12.92f:std::pow((n+.055f)/1.055f,2.4f);};
        return {cv(c.R),cv(c.G),cv(c.B)};
    }
    FColor ToFColor(bool)const{
        auto cv=[](float v){return uint8(std::clamp(v,0.f,1.f)*255.999f);};return {cv(r),cv(g),cv(b)};
    }
};
struct FMath{static bool IsFinite(double x){return std::isfinite(x);}static double Abs(double x){return std::abs(x);}};
struct FCString{static double Atod(const TCHAR* t){return std::wcstod(t,nullptr);}};
template<class T> struct Vec{
    T X=0,Y=0,Z=0;
    Vec()=default;Vec(T x,T y,T z):X(x),Y(y),Z(z){}
    template<class W>explicit Vec(Vec<W> v):X(T(v.X)),Y(T(v.Y)),Z(T(v.Z)){}
    static Vec ForwardVector,UpVector;
    bool operator==(const Vec& b)const=default;
    Vec operator-(const Vec& b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
    Vec operator+(const Vec& b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
    Vec operator*(T s)const{return {X*s,Y*s,Z*s};}
    Vec operator^(const Vec& b)const{return {Y*b.Z-Z*b.Y,Z*b.X-X*b.Z,X*b.Y-Y*b.X};}
    static Vec CrossProduct(Vec a,Vec b){return a^b;}
    static T DotProduct(Vec a,Vec b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
    T SizeSquared()const{return X*X+Y*Y+Z*Z;}
    bool Equals(const Vec& b,T d)const{return (*this-b).SizeSquared()<=d*d;}
    Vec GetSafeNormal()const{assert(SizeSquared()>1.e-9);return *this*T(1./std::sqrt(SizeSquared()));}
};
template<class T>Vec<T> Vec<T>::ForwardVector={1,0,0};
template<class T>Vec<T> Vec<T>::UpVector={0,0,1};
using FVector=Vec<double>;using FVector3f=Vec<float>;
template<class T>struct TArray:std::vector<T>{
    int Num()const{return int(this->size());}
    int AddDefaulted(){int i=Num();this->emplace_back();return i;}
    void Add(T v){this->push_back(v);}
    void Reserve(int n){this->reserve(n);}
    void Empty(){this->clear();}
};
struct FProcMeshTangent{FVector TangentX;bool Flip;};
struct FVertex{FVector Position,Normal;FColor Color;FProcMeshTangent Tangent;struct{double X,Y;} UV0;};
struct FProcMeshSection{
    TArray<FVertex> ProcVertexBuffer;TArray<int> ProcIndexBuffer;
    struct FBounds{void operator+=(FVector){}}SectionLocalBox;
};
struct Text:std::wstring{Text& GetCharArray(){return *this;}wchar_t* GetData(){return data();}int Len(){return int(size());}};
namespace FluxShapeData {
constexpr int MaxBytes=8388608;
"""
shim+=cut(data,'inline bool Number','inline bool Read(')
shim+='\n}\nusing namespace Kerbworks;\n'+cut(code,'struct FFace','    bool Load(')
shim+='    bool Load(int Part,Text Data){Faces.clear();const int Required=Limits[Part].Faces;\n'
shim+=cut(code,'        Faces.Reserve','\n}\n\nvoid FBook::Add(')
source=base/'Art/KerbworksNative.cpp'
with tempfile.TemporaryDirectory(dir=base)as name:
    work=Path(name)
    (work/'KerbProbe.inl').write_bytes(shim.encode('utf-8'))
    if os.name=='nt':
        vs=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
        assert vs.is_file()or os.environ.get('VCToolsInstallDir'),'run from VS x64 tools prompt'
        with (work/'compile.cmd').open('w')as f:
            f.write('@echo off\n')
            if not os.environ.get('VCToolsInstallDir'):f.write(f'call "{vs}" >nul || exit /b 1\n')
            f.write(f'cl /nologo /std:c++20 /utf-8 /W4 /WX /O2 /fp:precise /EHsc /I. /I"{src}" "{source}" /Fe:Check.exe\n')
        exe=work/'Check.exe'
        subprocess.run(['cmd','/d','/c','compile.cmd'],cwd=work,env={**os.environ,'TMP':str(work),'TEMP':str(work)},check=True)
    else:
        exe=work/'Check'
        subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror','-O2','-I.',f'-I{src}',str(source),'-o',str(exe)],cwd=work,check=True)
    subprocess.run([str(exe)],cwd=base,check=True)
