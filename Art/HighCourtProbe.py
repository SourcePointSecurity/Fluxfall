"""Test the exact Regalia parser, active tokenizer and triangle stamping with small CPU stubs."""
from pathlib import Path
import subprocess,tempfile,shutil,os
art=Path(__file__).resolve().parent
root=art.parent
src=root/'Source/Flux'
token=src/'FluxShapeData.h'
legacy=root/'Content/Models'
if not token.exists() and root.name=='Regalia' and root.parent.name=='Launch':
    token=root.parents[1]/'Studio/Runtime/Source/Flux/FluxShapeData.h'
    legacy=root.parents[2]/'Content/Models'
assert token.exists() and (legacy/'pharaoh_leg.tri').exists()
old=token.read_text(encoding='utf8')
code=(src/'Regalia.cpp').read_text()
def cut(s,a,b):return s[s.index(a):s.index(b,s.index(a))]
shim=r"""
#include "RegaliaRig.h"
#include <array>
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
using uint32=uint32_t;using uint8=uint8_t;using int32=int32_t;using TCHAR=wchar_t;constexpr int INDEX_NONE=-1;
using std::abs;
struct FColor{uint8 R,G,B,A=255;bool operator==(const FColor&)const=default;
static FColor FromSRGBColor(FColor c){return c;}FColor ToFColor(bool)const{return *this;}};
using FLinearColor=FColor;
struct FMath{static bool IsFinite(double x){return std::isfinite(x);}static double Abs(double x){return std::abs(x);}};
struct FCString{static double Atod(const TCHAR* t){return std::wcstod(t,nullptr);}};
struct FVector3f;
struct FVector{
 double X,Y,Z;
 static FVector ForwardVector,UpVector;
 FVector()=default;
 FVector(double a,double b,double c):X(a),Y(b),Z(c){}
 explicit FVector(const FVector3f& p);
 bool operator==(const FVector& b)const=default;
 FVector operator-(const FVector& b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
 FVector operator+(const FVector& b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
 FVector operator*(double s)const{return {X*s,Y*s,Z*s};}
 FVector operator^(const FVector& b)const{return {Y*b.Z-Z*b.Y,Z*b.X-X*b.Z,X*b.Y-Y*b.X};}
 static FVector CrossProduct(FVector a,FVector b){return a^b;}
 static double DotProduct(FVector a,FVector b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
 double SizeSquared()const{return X*X+Y*Y+Z*Z;}
 bool Equals(const FVector& b,double d)const{return (*this-b).SizeSquared()<=d*d;}
 FVector GetSafeNormal()const{assert(SizeSquared()>1.e-9);return *this*(1./std::sqrt(SizeSquared()));}
};
struct FVector3f{
    float X,Y,Z;
    FVector3f()=default;
    explicit FVector3f(const FVector& p):X(float(p.X)),Y(float(p.Y)),Z(float(p.Z)){}
    FVector3f operator-(const FVector3f& b)const{return FVector3f(FVector(*this)-FVector(b));}
};
FVector::FVector(const FVector3f& p):X(p.X),Y(p.Y),Z(p.Z){}
FVector FVector::ForwardVector={1,0,0};FVector FVector::UpVector={0,0,1};
template<class T>struct TArray:std::vector<T>{
  int Num()const{return int(this->size());}
  int AddDefaulted(){int i=Num();this->emplace_back();return i;}
  T& AddDefaulted_GetRef(){return this->emplace_back();}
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
shim+=cut(old,'inline bool Number','inline bool Read(')
shim+='\n}\nusing namespace Regalia;\n'+cut(code,'struct FStamp','    bool Read(')+'};\n'
shim+=cut(code,'struct FCoating','static void Paint(')
shim+='\n#define LEGACY_DIR "'+Path(os.path.relpath(legacy,root)).as_posix()+'/"\n'
with tempfile.TemporaryDirectory(prefix='.court-',dir=art)as scratch:
    path=Path(scratch)
    env=os.environ.copy()
    env.update(TMP=scratch,TEMP=scratch,TMPDIR=scratch)
    (path/'HighCourtGenerated.inl').write_bytes(shim.encode())
    shutil.copyfile(art/'HighCourtProbe.cpp',path/'HighCourtProbe.cpp')
    shutil.copyfile(src/'RegaliaRig.h',path/'RegaliaRig.h')
    shutil.copyfile(src/'RegaliaCounts.inl',path/'RegaliaCounts.inl')
    if os.name=='nt':
        script='@echo off\n'
        if not shutil.which('cl'):
            folder=Path(os.environ.get('ProgramFiles(x86)',r'C:\Program Files (x86)'))/'Microsoft Visual Studio'
            find=folder/'Installer/vswhere.exe'
            target=folder/'2022/BuildTools'
            if find.is_file():
                text=subprocess.check_output([str(find),'-latest','-products','*','-requires','Microsoft.VisualStudio.Component.VC.Tools.x86.x64','-property','installationPath','-utf8'],env=env).decode('utf8').strip()
                if text:target=Path(text)
            dev=target/'VC/Auxiliary/Build/vcvars64.bat'
            if not dev.is_file():raise SystemExit('Run under the x64 Native Tools environment with Visual C++ 2022 or later.')
            script+='call "'+str(dev)+'" >nul || exit /b 1\n'
        script+='cl /nologo /std:c++20 /utf-8 /W4 /WX /O2 /fp:precise /EHsc HighCourtProbe.cpp\n'
        (path/'probe.cmd').write_bytes(script.encode())
        command=['cmd.exe','/d','/c','probe.cmd']
        exe=path/'HighCourtProbe.exe'
    else:
        exe=path/'HighCourtProbe'
        command=[env.get('CXX','c++'),'-std=c++20','-O2','-Wall','HighCourtProbe.cpp','-o',str(exe)]
    subprocess.run(command,cwd=path,env=env,check=True)
    subprocess.run([str(exe)],cwd=root,env=env,check=True)

