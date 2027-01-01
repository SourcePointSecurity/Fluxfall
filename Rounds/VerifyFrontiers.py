"""Compile and test the arena's real procedural geometry and navigation without starting Unreal.

Run python Rounds/VerifyFrontiers.py 1296 757 current for the campaign survey (also the default).
Append "breakline" to replay Tempest and Breakline campaigns.
Append "relayfall" for 44 plans, "drift" for 40 plans or "highline" for 36 plans.
Append "undertow" for 52 plans , "longreach" for 64 plans or "whitecap" for the 80-plan legacy lineage and "railhead" for the pinned 104-plan deck, "skyvault" for 128 plans, "cistern" for 138 "furnace" for 150, "canopy" to focus on Glasshouse or "zephyr" to focus on terraces or "pinned162" for a 1.2 active sector.
Append "pinned350" for existing Rainfront campaigns or "all" to exercise every selector in one build.
Append "legacy" to replay pre-Breakline selection and compare the pinned hash.
Append "wildcoast" to replay the 24 regional variations with bridge and well checks.
Uses only the Python standard library plus a C++20 compiler. The adapter supplies vector
math and the deterministic RNG. Rendering, physics and UObject calls are out of scope.
"""
import os, re, shutil, subprocess, tempfile, sys, math
from pathlib import Path

root = Path(__file__).resolve().parents[1] / "Source" / "Flux"
stage=Path(__file__).resolve().parent
if (stage.parent.parent/'Generate.py').exists() and stage.parent.name=='Review': stage=stage.parent.parent
if not (root/'RailCards.h').exists(): root=stage/'Review'/'Source'/'Flux'
def mesh(name):
    path=root.parents[1]/'Content'/'Models'/(name+'.tri')
    if not path.exists() and root==stage/'Review'/'Source'/'Flux':
        for folder in ['.','../../Cistern/Mills','../Mills','../../Skyvault/Workshop','../../Railhead/RollingStock','../../Whitecap/Structures','../../Longreach/Structures','../Structures','../../Undertow/Models','../../Relayfall/Transit','../../..']:
            path=stage/folder/'Content'/'Models'/(name+'.tri')
            if path.exists():break
    return path
# Deployment meshes are non-colliding, so test conservative frame and vehicle bounds separately.
for family in ('fair','bath','pear','ink'):
    limits={'base':(350,350,470),'base_lo':(350,350,470),'rotor':(350,350,470),'rotor_lo':(350,350,470),
            'awning':(240,340,180),'console':(55,55,160),'portal':(85,340,410),'facade':(95,320,540)}
    limits.update({'story'+str(k):(85,225,295) for k in range(6)})
    count=0
    for item,lim in limits.items():
        path=mesh('sky_'+family+'_'+item)
        colors=set()
        for line in path.read_text('utf-8-sig').splitlines():
            if not line.strip():continue
            v=list(map(float,line.split()))
            assert len(v)==12 and all(map(math.isfinite,v)),path
            count+=1;colors.add(tuple(v[:3]))
            for i in range(3,12,3):
                x,y,z=v[i:i+3]
                assert abs(x)<=lim[0]+.025 and abs(y)<=lim[1]+.025 and -.025<=z<=lim[2]+.025,(path,x,y,z)
                if item in ('console','base','rotor','base_lo','rotor_lo'):assert math.hypot(x,y)<=lim[0]+.025,path
                if item=='portal':assert not(abs(y)<244.96 and z<314.96),path
        assert 1<=len(colors)<=10,path
        assert all(x[0]!=255 or x in ((255,53,92),(255,240,255)) for x in colors),path
        if item=='console':assert (255,53,92) in colors,path
    print(family,count,'triangles in 14 Skyvault meshes')
for family in ['leaf','oxide','codex','dusk']:
    triangles=0
    specs={'car':(655,210,455),'car_lo':(655,210,491),'rotor':(208,208,180),
           'beacon':(330,330,895),'beacon_lo':(330,330,895),'portal':(72,334,395),'landing':(74,74,182),'facade':(100,300,550)}
    specs.update({'story'+str(k):(87,220,298) for k in range(6)})
    for item,extent in specs.items():
        path=mesh('rail_'+family+'_'+item)
        colors=set()
        for line in path.read_text('utf-8-sig').splitlines():
            if not line.strip():continue
            v=list(map(float,line.split()))
            assert len(v)==12 and all(map(math.isfinite,v)),path
            triangles+=1;colors.add(tuple(v[:3]))
            for p in range(3,12,3):
                x,y,z=v[p:p+3]
                assert abs(x)<=extent[0]+.015 and abs(y)<=extent[1]+.015 and -.015<=z<=extent[2]+.015,(path,x,y,z)
                if item=='portal':assert not(abs(y)<240.99 and z<304.99),path
                if item in ('landing','rotor','beacon','beacon_lo'):assert math.hypot(x,y)<=extent[0]+.015,path
        assert 1<=len(colors)<=10,path
        if item in ('car','car_lo','rotor','landing'):assert (255,53,92) in colors,path
    print('Railhead',family,triangles,'triangles across all 14 meshes')
cpp = (root / "Arena.cpp").read_text(encoding="utf-8-sig")
header = (root / "Arena.h").read_text(encoding="utf-8-sig")

# Preserve literal plan rectangles. A malformed continuation could silently
# remove a neighbouring building even when the remaining roads stay connected.
rows = re.findall(r'"([^"]+)"', cpp[cpp.index("static constexpr const char* Plans"):cpp.index("const int Axis=90")])
names = re.findall(r'TEXT\("([^"]+)"\)', cpp[cpp.index("FString FluxDistrictName"):cpp.index("FString FluxBiomeLabel")])
assert len(rows)==40*9 and len(set(names))==len(names)==192
names += re.findall(r'^\s*\{"([^"]+)",\{', (root/'RainfrontPlans.h').read_text('utf-8-sig'), re.M)
assert len(set(names))==len(names)==350
names += re.findall(r'^\s*\{"([^"]+)",\{', (root/'BreakshorePlans.h').read_text('utf-8-sig'), re.M)
assert len(set(names))==len(names)==450
for i, row in enumerate(rows):
    assert len(row)==9 and row.count("Ww")==row.count("W")==row.count("w")
    if i%9==4: assert row[4:6]=="S>"
    for j, tile in enumerate(row):
        if tile=="z":
            y=i-int(row[j-2:j]=="Nn")
            assert i//9>=32 and j>=2 and y%9<8 and rows[y][j-2:j+1]=="Mmz" and rows[y+1][j-2:j+1]=="Nnz"
        if tile not in "MmNn": continue
        y=i-int(tile in "Nn")
        x=j-int(tile in "mn")
        assert x>=0 and 0<=y%9<8 and rows[y][x:x+2]=="Mm" and rows[y+1][x:x+2]=="Nn"
for index in range(24,40):
    layout="".join(rows[index*9:(index+1)*9])
    assert layout.count("M")>=2 and layout.count("@")==4

# Validate shipped meshes separately from the math adapter.
for model, radius, height in (("dish", 106, 212), ("brazier", 53, 143)):
    data = mesh(model).read_text().splitlines()
    assert 0 < len(data) <= 1200
    low, high = math.inf, -math.inf
    for line in data:
        parts = list(map(float, line.split()))
        assert len(parts) == 12 and all(0 <= c <= 255 for c in parts[:3])
        for j in range(3,12,3):
            x,y,z = parts[j:j+3]
            assert math.hypot(x,y) <= radius and -.1 <= z <= height, (model, x,y,z)
            low, high = min(low,z), max(high,z)
    assert low <= .1 and high > 100
    print(f"{model}: {len(data)} triangles, height {high} cm")



white=(root/'WhitecapYard.inl').read_text('utf-8-sig')
cells=re.findall(r'"([^"]+)"',white[white.index('static constexpr const char* Belts'):white.index('Polar.Id=District')])
assert len(cells)==16*9
boxes={'A':(3,1),'B':(1,3),'G':(4,2),'D':(2,1),'R':(1,2),'I':(1,3),'W':(3,1),'E':(3,1),'Z':(1,3)}
for i in range(16):
    grid=cells[9*i:9*i+9]
    used=set()
    assert grid[4][4:6]=='S>' and grid[5][4]=='I'
    for y,row in enumerate(grid):
        assert len(row)==9
        for x,k in enumerate(row):
            if k not in boxes:continue
            w,h=boxes[k]
            for a in range(w):
                for b in range(h):
                    assert (x+a,y+b) not in used and grid[y+b][x+a]==(k if not a+b else '.')
                    used.add((x+a,y+b))
    s=''.join(grid)
    assert s.count('G')==s.count('I')==s.count('K')==s.count('J')==1 and s.count('L')==8
    assert s.count('C') and s.count('@')==4 and s.count('R')+s.count('D')==3
    assert sum(s.count(k) for k in 'EWZ')==s.count('A')+s.count('B')==1
    assert s.count('.')==sum(s.count(k)*(w*h-1) for k,(w,h) in boxes.items())
for family in ('floe','aurora','rift','kites'):
    stats={}
    for part in ['base','rotor','base_lo','rotor_lo','portal','facade','console','rib',*[f'story{i}' for i in range(4)]]:
        name="white_"+(family+"_" if part!="rib" else "")+part
        rows=[list(map(float,r.split())) for r in mesh(name).read_text().splitlines()]
        colors=set()
        for tri in rows:
            assert len(tri)==12 and all(math.isfinite(k) for k in tri)
            colors.add(tuple(tri[:3]))
            for x,y,z in zip(tri[3::3],tri[4::3],tri[5::3]):
                if part.startswith(('base','rotor','console')):
                    assert math.hypot(x,y)<=(48.1 if part=='console' else 350.1)
                    assert -.1<=z<=(144.1 if part=='console' else 470.1 if part.startswith('base') else 450.1)
                elif part in ('portal','rib'):
                    assert abs(x)<=90.1 and abs(y)<=335.1 and -.1<=z<=410.1
                    assert z>=289.9 or abs(y)>=244.9
                elif part=='facade':
                    assert -.1<=x<=110.1 and abs(y)<=320.1 and -.1<=z<=570.1
                else:
                    assert -.1<=x<=88.1 and abs(y)<=230.1 and -.1<=z<=300.1
        assert rows and len(colors)<=9
        if part=='console':assert (255,184,74) in colors
        stats[part]=(len(rows),len(colors))
    count=[1,1,2,2,4,4,2,4]
    peak=[max(sum((n if k==0 or p not in ('rib','portal','facade') else 1)*stats[p][k] for n,p in zip(count,stats))+stats[f'story{j}'][k] for j in range(4)) for k in range(2)]
    assert peak[0]<48000 and peak[1]<=100
    print('Whitecap',family,'triangle/section cap',peak)

newyard=(root/'LongreachYard.inl').read_text('utf-8-sig')
longrows=re.findall(r'"([^"]+)"',newyard[newyard.index('static constexpr const char* Provinces'):newyard.index('Reach.Id=District')])
assert len(longrows)==108
boxes={'G':(3,2),'V':(2,3),'H':(2,1),'B':(1,2),'R':(1,2),'D':(2,1),'Q':(3,1),'E':(3,1),'W':(3,1),'Z':(1,3)}
for i in range(12):
    rows=longrows[9*i:9*i+9]
    filled=set()
    assert rows[4][4:6]=='S>' and rows[5][4]==rows[6][4]=='a'
    for y,row in enumerate(rows):
        assert len(row)==9
        for x,k in enumerate(row):
            if k not in boxes:continue
            w,h=boxes[k]
            x0,y0=x-2*(k=='W'),y-2*(k=='Z')
            for col in range(x0,x0+w):
                for line in range(y0,y0+h):
                    assert 0<=col<9 and 0<=line<9 and (col,line) not in filled
                    assert rows[line][col]==(k if (col,line)==(x,y) else '.')
                    filled.add((col,line))
    cells=''.join(rows)
    assert cells.count('.')==sum((w*h-1)*cells.count(k) for k,(w,h) in boxes.items())
    assert cells.count('@')==4 and cells.count('J')==1 and sum(cells.count(k) for k in 'EWZ')==1
for family in ['canopy','driver','summit']:
    stats={}
    for part in ['base','base_lo','rotor','rotor_lo','portal','facade','console',*[f'story{i}' for i in range(4)]]:
        rows=mesh('long_'+family+'_'+part).read_text().splitlines()
        values=[list(map(float,r.split())) for r in rows]
        assert values and all(len(a)==12 for a in values)
        palette={tuple(v[:3]) for v in values}
        stats[part]=(len(values),len(palette))
        for tri in values:
            for x,y,z in zip(tri[3::3],tri[4::3],tri[5::3]):
                if part.startswith('base'): assert math.hypot(x,y)<=350.1 and -.1<=z<=470
                if part.startswith('rotor'): assert math.hypot(x,y)<=350.1 and -.1<=z<=450.1
                if part=='portal':assert -.1<=x<=90.1 and abs(y)<=335.1 and -.1<=z<=410.1 and (abs(y)>=244.99 or z>=314.99)
                if part=='facade':assert -.1<=x<=110.1 and abs(y)<=320.1 and -.1<=z<=570.1
                if part.startswith('story'):assert -.1<=x<=88.1 and abs(y)<=230.1 and -.1<=z<=300.1
                if part=='console':assert math.hypot(x,y)<=48.1 and -.1<=z<=144.1
    assert stats['base'][0]+stats['rotor'][0]<=9000 and stats['base_lo'][0]+stats['rotor_lo'][0]<=1500
    maximum=[sum(stats[name][i]*k for name,k in [('base',1),('rotor',1),('base_lo',2),('rotor_lo',2),('portal',4 if not i else 1),('facade',4 if not i else 1),('console',2)])+max(stats['story'+str(j)][i] for j in range(4)) for i in [0,1]]
    print("Longreach",family,"upper mesh bound",maximum)

relay=(root/'RelayYard.inl').read_text('utf-8-sig')
line_rows=re.findall(r'"([^"]+)"', relay[relay.index('static constexpr const char* Lots'):relay.index('Service.Id=District')])
assert len(line_rows)==36
for l in range(4):
    district=line_rows[l*9:(l+1)*9]
    assert district[4][2:7]=='N-S>P' and ''.join(district).count('@')==4
    for row in district:
        assert len(row)==9 and row.count('Hh')==row.count('H')==row.count('h')
        assert row.count('Dd')==row.count('D')==row.count('d')
for model,xmax,ymax,zmax in [('relay_engine',725,205,425),('relay_wagon',450,196,380),('relay_stop',90,65,285)]:
    data=mesh(model).read_text().splitlines()
    assert 0<len(data)<10000
    colors=set()
    for line in data:
        vals=list(map(float,line.split()))
        assert len(vals)==12
        colors.add(tuple(vals[:3]))
        for x,y,z in zip(*[iter(vals[3:])]*3):
            assert abs(x)<=xmax+.1 and abs(y)<=ymax+.1 and -.1<=z<=zmax+.1,(model,x,y,z)
    assert 3<=len(colors)<=12
    print(model,len(colors),'finishes,',len(data),'triangles')


# Every continued lot must belong to exactly one building. An accidental
# period loses a route, a missing one creates a wall inside the hall.
site=(root/'UndertowYard.inl').read_text('utf-8-sig')
plan_rows=re.findall(r'"([^"]+)"',site[site.index('static constexpr const char* Docks'):site.index('Basin.Id=District')])
assert len(plan_rows)==72
for j in range(8):
    rows=plan_rows[j*9:j*9+9]
    assert all(len(row)==9 for row in rows)
    assert rows[4][4:6]=='S>'
    assert set(''.join(rows))<=set('ABQR.HD@TUGILVXY-vCS>')
    occupied=set()
    for y,row in enumerate(rows):
        for x,c in enumerate(row):
            if c not in 'ABQRHD':continue
            width,height=(3,2) if c in 'AB' else (2,3) if c in 'QR' else (2,1)
            for u in range(width):
                for v in range(height):
                    if not u and not v:continue
                    t=(x+u,y+v)
                    assert t not in occupied and rows[y+v][x+u]=='.',(j,t)
                    occupied.add(t)
    assert len(occupied)==''.join(rows).count('.')
    assert sum(''.join(rows).count(c) for c in 'AQ')==sum(''.join(rows).count(c) for c in 'BR')==1
    points=[(x,y) for y,row in enumerate(rows) for x,c in enumerate(row) if c=='@']
    assert len(points)==4 and len({(x>4,y>4) for x,y in points})==4

meshstats={}
def inspect(name):
    if name in meshstats:return meshstats[name]
    rows=mesh('undertow_'+name).read_text().splitlines()
    assert 0<len(rows)<10000
    colors=set()
    for row in rows:
        t=list(map(float,row.split()))
        assert len(t)==12 and all(map(math.isfinite,t))
        colors.add(tuple(t[:3]))
        points=list(zip(*[iter(t[3:])]*3))
        if name.endswith('_portal'):
            # Clip each triangle against the door's underside before testing
            # lateral clearance. The portal's chamfers cross the AABB corner.
            samples=[y for x,y,z in points if z<284.99]
            for (_,y,z),(_,v,w) in zip(points,points[1:]+points[:1]):
                if (z<284.99)!=(w<284.99):samples.append(y+(v-y)*(284.99-z)/(w-z))
            assert not samples or min(samples)>=234.99 or max(samples)<=-234.99,(name,points,samples)
        for x,y,z in points:
            r=math.hypot(x,y)
            if 'rotor' in name:assert r<=300.01 and 4.01<=z<=270.01
            if 'base' in name:assert r<=300.01 and -.01<=z<=384.01 and (z>84 or r<=226.01)
            if 'portal' in name:assert -.01<=x<=80.01 and abs(y)<=310.01 and -.01<=z<=340.01
            if 'story' in name:assert -.01<=x<=95.01 and abs(y)<=308.01 and -.01<=z<=365.01
            if name=='vent':assert r<=42.01 and -.01<=z<=126.01
    assert 2<=len(colors)<=8 and ((255,184,74) if name=='vent' else (255,250,255)) in colors
    meshstats[name]=(len(rows),len(colors))
    return meshstats[name]
for j in range(8):
    family=('abyss','salt','bloom','caldera')[j//2]
    kit=[(inspect(family+'_'+part),1) for part in ['base','rotor','base_lo','rotor_lo']]
    kit.extend([(inspect(family+'_portal'),2),(inspect('vent'),6),(inspect('story'+str(44+j)),2)])
    triangles=sum(t*copies for (t,s),copies in kit)
    sections=sum(s for (t,s),copies in kit)
    assert 14000<=triangles<=40000 and sections<=60,(j,triangles,sections)
print(len(meshstats),'Undertow meshes passed structural checks')

drift=(root/'DriftYard.inl').read_text('utf-8-sig')
drift=drift[drift.index('    void DriftSquare'):drift.rindex('if(!Owner)return;')]+ '}\n'
drift='    std::vector<std::pair<FVector,FVector>> PadChecks;\n'+drift[:drift.index('        FDriftPlate P;')]+"""        const FVector N=Facing.RotateVector(FVector(1.,0.,0.));
        PadChecks.emplace_back(C+N*X,N);
    }
"""+drift[drift.index('    void DriftBeam'):]
drift=re.sub(r'.*(?:DriftSign\(|const TCHAR\* Names\[\]).*\n','',drift)
cpp=cpp.replace('#include "LongreachYard.inl"',(root/'LongreachYard.inl').read_text('utf-8-sig'))
cpp=cpp.replace('#include "UndertowYard.inl"',(root/'UndertowYard.inl').read_text('utf-8-sig'))
cpp=cpp.replace('#include "DriftYard.inl"',drift).replace('#include "RelayYard.inl"',relay)
cpp=cpp.replace('if(Owner)','if (Owner)')
routes=(root/'RelayTransit.h').read_text('utf-8')
routes=routes[routes.index('namespace RelayTransit'):routes.index('struct FStop')]+ '}\n'
routes=routes[:routes.index('    FTransform Car')]+routes[routes.index('    // Elapsed seconds'):]

def part(start, end):
    i = cpp.index(start)
    return cpp[i:cpp.index(end, i)]


def remove_owner(code):
    while m := re.search(r"if \(Owner\)\s*\{", code):
        i, level = m.end(), 1
        while level:
            level += (code[i] == "{") - (code[i] == "}")
            i += 1
        code = code[:m.start()] + code[i:]
    return re.sub(r"if \(Owner\) Accent\(.*?;", "", code)


adapter = r"""
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>
#include <map>
#include <set>
#include <string>
#include <chrono>
#include <cstdlib>
using int32=int;
using uint8=uint8_t;
using uint32=uint32_t;
using AActor=void;
using UWorld=void;
using FSceneMotion=void;
constexpr int INDEX_NONE=-1,MAX_int32=INT32_MAX;
struct FMath{
 static double Sin(double x){return std::sin(x);}
 static double Cos(double x){return std::cos(x);}
 static int Clamp(int a,int x,int y){return std::clamp(a,x,y);}
 static int RoundToInt(double x){return int(floor(x+.5));}
 static double Abs(double x){return std::abs(x);}
 static double Max(double x,double y){return std::max(x,y);}
 static int Min(int x,int y){return std::min(x,y);}
 static int Square(int x){return x*x;}
 static double Sqrt(double x){return std::sqrt(x);}
 static double Fmod(double a,double b){return std::fmod(a,b);}
 static double Min(double a,double b){return std::min(a,b);}
 static double Atan2(double y,double x){return std::atan2(y,x);}
 static double RadiansToDegrees(double radians){return radians*180./std::acos(-1.);}
};
struct FRandomStream{
 uint32 seed;
 FRandomStream(int s):seed(s){}
 float FRand(){seed=seed*196314165u+907633515u;return (seed>>9)/8388608.f;}
 int RandRange(int l,int h){return l+int(FRand()*(h-l+1));}
 float FRandRange(float a,float b){return a+FRand()*(b-a);}
};
struct FVector{
 double X,Y,Z;
 FVector(double k=0):X(k),Y(k),Z(k){}
 FVector(double x,double y,double z):X(x),Y(y),Z(z){}
 static const FVector ZeroVector;
 FVector operator+(FVector p)const{return {X+p.X,Y+p.Y,Z+p.Z};}
 FVector operator-(FVector p)const{return {X-p.X,Y-p.Y,Z-p.Z};}
 FVector operator*(double k)const{return {X*k,Y*k,Z*k};}
 FVector operator/(double k)const{return *this*(1/k);}
 void operator+=(FVector p){*this=*this+p;}
 FVector GetAbs()const{return {fabs(X),fabs(Y),fabs(Z)};}
 double GetMax()const{return std::max({X,Y,Z});}
 static double DistSquared2D(FVector a,FVector b){auto d=a-b;return d.X*d.X+d.Y*d.Y;}
 FVector GetSafeNormal2D()const{double n=sqrt(X*X+Y*Y);return n>1e-8?FVector(X/n,Y/n,0):FVector();}
};
const FVector FVector::ZeroVector{};
struct FRotator{
 double Yaw;
 FRotator(double p=0,double y=0,double r=0):Yaw(y){}
 FRotator Quaternion()const{return *this;}
 FRotator operator*(FRotator p)const{return {0,Yaw+p.Yaw,0};}
 FVector RotateVector(FVector p)const{
  switch((int(round(Yaw/90))%4+4)%4){
   case 1:return {-p.Y,p.X,p.Z};
   case 2:return {-p.X,-p.Y,p.Z};
   case 3:return {p.Y,-p.X,p.Z};
  }
  return p;
 }
 static const FRotator Identity,ZeroRotator;
};
const FRotator FRotator::Identity{},FRotator::ZeroRotator{};
using FQuat=FRotator;
struct FTransform{
 FQuat Rotation;
 FVector P,Scale;
 FTransform(FQuat r,FVector p,FVector s):Rotation(r),P(p),Scale(s){}
 FVector GetLocation()const{return P;}
 FVector GetScale3D()const{return Scale;}
 FQuat GetRotation()const{return Rotation;}
};
template<typename T>struct TArray:std::vector<T>{
 int Num()const{return int(this->size());}
 void Add(T value){this->push_back(value);}
 void Init(T value,int n){this->assign(n,value);}
 void Reset(){this->clear();}
 template<typename...A>void Emplace(A... args){this->emplace_back(args...);}
};
template<typename T,typename S>struct TMap:std::map<T,S>{
 S& FindOrAdd(T k){return (*this)[k];}
};
"""
cpp=cpp.replace('#include "HighlineYard.inl"',(root/"HighlineYard.inl").read_text(encoding="utf-8-sig"))
adapter += (root/"Highline.h").read_text(encoding="utf-8-sig").replace('#pragma once','').replace('#include "CoreMinimal.h"','')
# Rendering-only adapters. The native survey always passes a null Owner.
cpp='\n'.join(row for row in cpp.split('\n') if "Kerbworks::FBook Kerbs" not in row and "Kerbs.Add(" not in row and "Kerbs.Build(" not in row and "Galleria::StationThresholds(" not in row)
cpp=cpp.replace('HorizonKit::Build(Owner,Climate,District)','false')
cpp=cpp.replace('#include "FurnaceYard.inl"',(root/'FurnaceYard.inl').read_text('utf-8-sig'))
causeway=(root/'CausewayYard.inl').read_text('utf-8-sig')
causeway=causeway[causeway.index('    void CausewayTower('):].replace('if(Owner)Accent(', 'if (Owner) Accent(')
cpp=cpp.replace('#include "CausewayYard.inl"',causeway)
rain=(root/'RainfrontYard.inl').read_text('utf-8-sig')
cpp=cpp.replace('#include "RainfrontYard.inl"',rain[rain.index('    void RainPlinth('):])
shore=(root/'BreakshoreYard.inl').read_text('utf-8-sig')
cpp=cpp.replace('#include "BreakshoreYard.inl"',shore[:shore.index('    void BreakshorePalette(')]+shore[shore.index('    void BreakshoreMast('):])
crossrail=(root/'CrossrailYard.inl').read_text('utf-8-sig')
crossrail=crossrail[crossrail.index('    void CrossrailTower('):].replace('if(Owner)Accent(', 'if (Owner) Accent(')
cpp=cpp.replace('#include "CrossrailYard.inl"',crossrail)
cpp=cpp.replace('#include "WildcoastYard.inl"',(root/'WildcoastYard.inl').read_text('utf-8-sig'))
cpp=cpp.replace('#include "ZephyrYard.inl"',(root/'ZephyrYard.inl').read_text('utf-8-sig'))
cpp=cpp.replace('#include "CisternYard.inl"' ,(root/'CisternYard.inl').read_text('utf-8-sig'))
cpp=cpp.replace('Accent({S*880.,0,370},Sun?FLinearColor(.52f,.85f,1.f):FLinearColor(1.f,.61f,.20f));','(void)S;')
cpp=cpp.replace('#include "SkyYard.inl"',(root/"SkyYard.inl").read_text('utf-8-sig'))
cpp=cpp.replace('#include "RailYard.inl"',(root/"RailYard.inl").read_text('utf-8-sig'))
cpp=cpp.replace('#include "WhitecapYard.inl"',(root/"WhitecapYard.inl").read_text("utf-8-sig"))
# Cover the new site allocations and district material choice using their real definitions.
adapter+=(root/'Galleria.h').read_text('utf-8-sig').replace('#pragma once','').replace('#include "CoreMinimal.h"','')
trade=(root/'Galleria.cpp').read_text('utf-8-sig')
adapter+='\nnamespace Galleria {\n'+trade[trade.index('EKit Region('):trade.index('namespace Detail')]+'\n}\n'
adapter+=(root/"WhitecapRules.h").read_text("utf-8-sig").replace("#pragma once","")
api = header[header.index("constexpr float FluxWorldHalf"):header.index("const TArray<FFluxMapRect>&")]
api += header[header.index("namespace Skystep { struct FTrail; }"):].replace("private:", "public:")
world = part("namespace FluxArena", "// Weak references")
# The GPU mirror uses transient Unreal textures and half floats. The shared
# index, cell coverage and gameplay shelter predicates stay in the survey.
if "struct FShelterData" in world:
    first=world.index("    struct FShelterData")
    endmask=world.index("    bool Sheltered(", first)
    assert "UTexture2D* MaterialMask()" in world[first:endmask]
    world=world[:first]+world[endmask:]
world += part("struct FShard", "struct FMotion")
world += part("constexpr int32 HighDeck=", "    template<class T>")
world += part("    void Frame", "    void Finish")
world += part("    void Floor()", "    void Cover(int")
world += remove_owner(part("    void Cover(int", "    void Accent"))
world += part("    double WallHeight", "    void Gate")
world += part("    void Convoy()", "    void Weather()") + "}; }\n"
world += part("FVector FluxSpawn(", "FString FluxBiomeName")
world += part("int32 FFluxNav::Cell", "void FFluxNav::Init")
world += part("void FFluxNav::MarkCover", "#if WITH_DEV_AUTOMATION_TESTS")

campaign = (root / "Campaign.h").read_text(encoding="utf-8-sig")
world += campaign[campaign.index("inline int32 Biome"):campaign.index("inline int32 LegacyEncounter")]

main = r"""
int main(int argc,char**argv){
 using namespace FluxArena;
 if(int e=Railhead::Validate()){std::cerr<<"signal "<<e<<std::endl;return 50+e;}
 std::cout<<"Railhead validated 20-240 Hz controller / switch / escape / attenuation"<<std::endl;
 // Distribution and order, including the compacted 192-card schedule.
 if(argc>3&&(std::string(argv[3])=="current"||std::string(argv[3])=="skyvault")){
   int hist[192]{},boss[192]{},maxDry=0,maxReturn=0;
   constexpr int trials=256,horizon=1536;
   for(int s=0;s<trials;s++){
    uint32 seed=s==0?757u:uint32(s)*2654435761u;
    int last[192]{},old=0,gap=0,prior=-1;
    for(int wave=1;wave<=horizon;wave++){
     uint32 key=seed+uint32(wave)*7919u;
     const int id=DistrictOf(int(key),false,false,false,false,false,false,false,wave);
     if(id<0||id>=192||id==prior)return 41;
     if(last[id]>0&&(last[id]-1)/192==(wave-1)/192)return 42;
     if(DistrictOf(int(key),false,false,false,false,false,false,false,-wave)!=Whitecap::Card(key,wave))return 43;
     if(DistrictOf(int(key),false,false,false,false,false,false,false,wave,true)!=Railhead::Card(key,wave))return 47;
     if(DistrictOf(int(key),false,false,false,false,false,false,false,wave,false,true)!=Skyvault::Card(key,wave))return 48;
     if(DistrictOf(int(key),false,false,false,false,false,false,false,wave,false,false,true)!=Waterway::Card(key,wave))return 49;
     if(DistrictOf(int(key),false,false,false,false,false,false,false,wave,false,false,false,true)!=Glasshouse::Card(key,wave))return 54;
     if(DistrictOf(int(key),false,false,false,false,false,false,false,wave,false,false,false,false,true)!=Zephyr::Card(key,wave))return 62;
     if(id<Causeway::First){
      ++old;
      if(id!=Zephyr::Card(seed+7919u*uint32(old),old))return 44;
      maxDry=std::max(maxDry,++gap);
     }else{if(prior>=Causeway::First&&(prior>=Crossrail::First)==(id>=Crossrail::First))return 45;gap=0;}
     if(last[id]>0)maxReturn=std::max(maxReturn,wave-last[id]);
     hist[id]++;if(wave%4==0)boss[id]++;
     prior=id;last[id]=wave;
    }
   }
   for(int i=0;i<192;i++)if(!boss[i]||hist[i]!=trials*horizon/192)return 46;
   std::cout<<"campaigns: "<<trials*horizon<<" draws, no repeated districts in 192, exact Zephyr ordering, "
     <<hist[0]<<" of each, warden draws "<<*std::min_element(boss,boss+192)<<".."<<*std::max_element(boss,boss+192)
     <<", max causeway dry "<<maxDry<<" longest return "<<maxReturn<<std::endl;
 }
 int seeds=argc>1?atoi(argv[1]):128, routes=0, rooms=0,halls=0, largest=0, scene=0;
 uint64_t variants=0, memory=1469598103934665603ull;
 int states=0,banks=0,covered=0,sites=0,atria=0;
 int surveys=0, visits[FluxDistrictCount]={};
 int base=argc>2?atoi(argv[2]):0;
 bool undertow=argc>3&&std::string(argv[3])=="undertow";
 bool prior80=argc>3&&std::string(argv[3])=="whitecap";
 bool prior104=argc>3&&std::string(argv[3])=="railhead";
 bool prior128=argc>3&&std::string(argv[3])=="skyvault";
 bool prior138=argc>3&&std::string(argv[3])=="cistern";
 int windJumps=0;
 bool onlyCoast=argc>3&&std::string(argv[3])=="wildcoast";
 bool atlasCoast=argc>3&&std::string(argv[3])=="wildatlas";
 bool onlyAir=argc>3&&std::string(argv[3])=="zephyr";
 bool pinned350=argc>3&&(std::string(argv[3])=="pinned350"||std::string(argv[3])=="rainfront"||std::string(argv[3])=="rainatlas");
 bool rainAtlas=argc>3&&std::string(argv[3])=="rainatlas";
 bool current=atlasCoast||argc<=3||std::string(argv[3])=="current"||std::string(argv[3])=="breakshore";
 if(current){
  constexpr int campaigns=256,laps=4;
  for(int trial=0;trial<campaigns;++trial){
   const uint32 seed=trial?uint32(trial)*2654435761u:757u;
   int old=0;
   for(int lap=0;lap<laps;++lap){
    bool seen[Breakshore::Count]{};
    int mask=0,fresh=0;
    for(int at=0;at<Breakshore::Count;++at){
     const int wave=lap*Breakshore::Count+at+1;
     const auto key=seed+uint32(wave)*7919u;
     const int plan=DistrictOf(int(key),false,false,false,false,false,false,false,wave,false,false,false,false,false,true,true);
     if(plan<0||plan>=Breakshore::Count||seen[plan])return 65;
     seen[plan]=true;
     if(DistrictOf(int(key),false,false,false,false,false,false,false,wave,false,false,false,false,false,true,false)!=Rainfront::Card(key,wave))return 66;
     if(Breakshore::Present(plan)){
      if(wave<=3)return 67;
      mask|=1<<Breakshore::Region(plan);
      if(++fresh%10==0){if(mask!=1023)return 68;mask=0;}
     }else{
      ++old;
      if(plan!=Rainfront::Card(seed+uint32(old)*7919u,old))return 69;
     }
    }
    if(fresh!=Breakshore::Extra||old!=(lap+1)*Rainfront::Count)return 70;
   }
  }
  std::cout<<"Breakshore campaign draws "<<campaigns*laps*Breakshore::Count
           <<", preserved Rainfront order, sector 7 plan "<<Breakshore::Card(757u+7u*7919u,7)
           <<", patrol "<<Vanguard::Appointment(757,7,false,false,false,false,false,true,true)<<std::endl;
 }
 bool prior162=onlyAir||(argc>3&&std::string(argv[3])=="pinned162");
 bool focus=onlyAir||(argc>3&&std::string(argv[3])=="canopy");
 bool prior150=(focus&&!onlyAir)||(argc>3&&std::string(argv[3])=="furnace");
 bool longreach=argc>3&&std::string(argv[3])=="longreach";
 int scanned=0,flights=0;
 for(int I=0;I<17000;++I){
  double t=I/60.,a=Undertow::GateLift(t,false),b=Undertow::GateLift(t,true);
  if(std::abs(a+b-199.)>.00001||a<0.||b<0.||a>199.||b>199.)return 11;
  if(Undertow::Phase(t)==Undertow::EPhase::Live&&a<198.99)return 12;
  if(std::abs(a-Undertow::GateLift(t+Undertow::Period,false))>.01)return 13;
 }
 bool pinned=argc>3&&std::string(argv[3])=="breakline";
 bool legacy=argc>3&&std::string(argv[3])=="legacy";
 bool highline=argc>3&&std::string(argv[3])=="highline";
 bool relayfall=argc>3&&std::string(argv[3])=="relayfall";
 bool drift=argc>3&&std::string(argv[3])=="drift";
 int peakBatches=0,wallTests=0;
 std::set<std::string> masks;
 auto start=std::chrono::steady_clock::now();
 for(int frame=0;frame<=600;frame++){
  double a=BlindLift(frame/60.,false),b=BlindLift(frame/60.,true);
  if(a<0||b<0||fabs(a+b-199.)>.0001)return 5;
 }
 for(int rate:{24,60,120,240}){
  FShard p; p.P={0,0,181};p.V={150,0,-71}; p.Life=.62;
  bool bounced=false;
  for(int i=0;i<rate;i++){
   p.Integrate(1./rate);
   if(p.P.Z<2.)return 2;
   if(p.V.Z>0)bounced=true;
   if(i==rate/4-1 && fabs(p.P.Z-(181.-71.*.25-490.*.25*.25))>.0001)return 3;
  }
  if(!bounced || p.Life>0 || p.V.X>=150.)return 4;
 }
 for(int s=1;s<=seeds;s++){
  FYard yard(nullptr,int(uint32(base)+7919u*s),base?Biome(base,s):s,legacy,pinned,highline,drift,relayfall,undertow,longreach,prior80?-s:s,prior104,prior128,prior138,prior150,prior162,current||pinned350,current);
  if(focus&&yard.District<(onlyAir?Zephyr::First:Glasshouse::First))continue;
  scanned++;
  if(onlyCoast||((atlasCoast||rainAtlas)&&Wildcoast::Valid(Wildcoast::Plan(yard.District)))){
   yard.Isles.Id=Wildcoast::Plan(yard.District);
   if(!yard.Isles.Active())continue;
   const int sky[]={Foundry,Orbital,Ward,Foundry,Orbital,Ward};
   yard.Climate=sky[yard.Isles.Kind()];
  }
  yard.Layout();yard.Perimeter();
  if(yard.SkyPlan.Present())for(int side=0;side<4;side++)yard.SkyStreets(side);
  if(yard.RailPlan.Present())for(int side=0;side<4;side++)yard.RailSidings(side);
  FFluxNav nav;
  nav.Spans=yard.Spans;
  nav.Blocked.Init(0,nav.W*nav.W);
  int n=0;
  for(auto& [style,batch]:yard.Batches){
   n+=batch.Num();
   if((style&Solid)&&!(style&HighDeck))for(auto& t:batch)nav.MarkCover(t);
  }
  for(auto i:nav.Blocked)memory=(memory^i)*1099511628211ull;
  for(auto& r:yard.Rects)
   for(double k:{r.Center.X,r.Center.Y,r.Center.Z,r.Half.X,r.Half.Y,r.Half.Z,double(r.Kind)})
    memory=(memory^uint64_t(int64_t(round(k*10.))))*1099511628211ull;
  largest=std::max(largest,n);
  peakBatches=std::max(peakBatches,int(yard.Batches.size()));
  masks.emplace((const char*)nav.Blocked.data(),nav.Blocked.size());
  if(yard.District<64)variants|=1ull<<yard.District;
  visits[yard.District]++;
  scene|=1<<yard.Climate;
  states|=1<<(yard.Climate*3+yard.Mood);
  auto check=[&](bool ok,const char*msg,FVector p={}){
   if(!ok){std::cerr<<"seed "<<s<<", plan "<<yard.District<<": "<<msg<<" near "<<p.X<<","<<p.Y<<","<<p.Z<<" \n";exit(1);}
  };
  FYard skyline(nullptr,s,s);
  skyline.Convoy();skyline.Highline();
  int flight=0,lanterns=0;
  check(skyline.Rects.Num()==0,"skyline changed minimap");
  for(const auto& [style,list]:skyline.Batches){
   check(!(style&Solid),"skyline blocks motion");
   for(auto& item:list){
    const auto p=item.P;
    if(style&ConvoyPass){
     check(p.Z-item.Scale.Z*50.-76.>2500.,"flight clearance",p);flight++;
    }else{
     check(p.GetAbs().GetMax()>10400,"power line inside route",p);
     if((style&15)==Lamp)lanterns++;
    }
   }
  }
  check(flight==87 && lanterns==48,"missing flight or lanterns");
  if(!yard.PadChecks.empty()){
   check(yard.PadChecks.size()==5,"screen station count");
   for(auto [p,n]:yard.PadChecks){
    FVector side(-n.Y,n.X,0.);
    check(nav.Walkable(p)&&!nav.Walkable(p+n*342.),"screen and pad collision",p);
    for(double hand:{-1.,1.}){
     FVector start=p+side*(416.*hand);
     for(int k=0;k<=18;++k){
      FVector probe=start+n*(k*30.);
      check(nav.Walkable(probe),"screen flank blocked",probe);
     }
    }
   }
  }
  if(yard.Reach.Present()){
   auto& p=yard.Reach;
   check(yard.Spans.Num()==3&&p.Doors.Num()==4&&p.Consoles.Num()==2&&p.Lanes.Num()==2&&p.Near.Num()==1&&p.Far.Num()==1&&p.Story.Num()==1&&p.Facades.Num()==4,"Longreach kit allocations");
   for(auto& run:p.Lanes){
     check(p.Pad(run.Start+FVector(0,0,96))>=0,"launch position");
     for(double x=-196.;x<4120.;x+=15.5)
       for(int j=-5;j<=5;++j){
         auto a=run.At(x,48.*j);
         check(nav.Walkable(a)&&nav.OnFloor(a).Z<1.,"wind corridor obstructed",a);
       }
   }
   // Clamp entrances to the production wall dimensions. Query only
   // authored solids near the courtyard with local cardinal transforms.
   for(auto& rect:yard.Rects)if(rect.Kind==2&&rect.Half.X>1700&&rect.Half.Y>1700){
     const auto port=p.Doors[0];
     const auto angle=(port.At-rect.Center).Rotation().Yaw-180.;
     const auto inv=FRotator(0,-angle,0);
     const auto rot=FRotator(0,angle,0);
     struct Slab{FVector point,extent;};
     std::vector<Slab> walls;
     for(auto& [style,set]:yard.Batches)if((style&Solid)&&!(style&Round))for(auto& t:set){
        const auto here=inv.RotateVector(t.P-rect.Center);
        if(std::abs(here.X)>2810||std::abs(here.Y)>1810)continue;
        const auto h=inv.RotateVector(t.Rotation.RotateVector(t.Scale*50.)).GetAbs();
        walls.push_back({here,h});
     }
     auto solid=[&](double x,double y,double z){
         ++wallTests;
         for(const auto& b:walls){
             const auto d=(FVector(x,y,z)-b.point).GetAbs();
             if(d.X<b.extent.X+.001&&d.Y<b.extent.Y+.001&&d.Z<b.extent.Z+.001)return true;
         }
         return false;
     };
     const double H=1208.+p.Family()*47.+(p.Id%4)*32.;
     for(double sign:{1.,-1.}){
        for(double y=-1750;y<=1750;y+=5)for(double z:{4.,160.,310.,319.,701.,H-1.,H+2.})
            check(solid(sign*2732,y,z)==(std::abs(y)>=245||z>=315),"end vestibule gap or intrusion");
        for(double x=-2750;x<=2750;x+=5)for(double z:{4.,88.,97.,161.,310.,319.,701.,716.,H-1.,H+2.}){
            const double a=std::abs(x);
            const bool door=std::abs(a-1700.)<245&&z<315.;
            const bool view=sign>0&&a<800.&&z>93.&&z<712.;
            check(solid(x,sign*1720,z)==(!door&&!view),"skylight, doorway or corner mismatch");
        }
     }
     for(double x=-2685.;x<2685.;x+=28.)for(double y=-1675.;y<1675.;y+=31.)check(solid(x,y,H+6.),"roof hole");
   }
   // Pilot and seat-height envelope. The largest opening ring needs
   // clearance above and below, as well as the full walking footprint.
   Slipstream::FSite reserved[2]{};
   for(int index=0;index<2;++index){
      const auto& run=p.Lanes[index];
      const auto ring=run.At(Longreach::Hook,0,Slipstream::Height);
      const auto approach=run.At(Longreach::Hook-1420.,0,176.);
      reserved[index]={{ring.X,ring.Y,ring.Z},{approach.X,approach.Y,approach.Z}};
      for(const auto& [style,batch]:yard.Batches)if(style&Solid)for(auto& t:batch){
         const auto center=run.Local(t.P);
         const auto half=FRotator(0,-run.Yaw,0).RotateVector(t.Rotation.RotateVector(t.Scale*50.)).GetAbs();
         const bool crossing=std::abs(center.Y)<245.+half.Y+53.&&center.X+half.X>=-251.&&center.X-half.X<=4100.;
         check(!crossing||center.Z-half.Z>591.||center.Z+half.Z<1.,"capsule or landing envelope obstructed",t.P);
         if(std::abs(center.X-Longreach::Hook)<half.X+106.&&std::abs(center.Y)<half.Y+106.)
            check(center.Z-half.Z>840.||center.Z+half.Z<1.,"ring obscured",t.P);
      }
   }
   Slipstream::FLayout layout;
   layout.Build(uint32(base)+7919u*s,[&](auto ring,const auto& path){
       for(double rail:{-230.,0.,230.})for(int q=0;q<=28;++q){
          auto step=path.At(double(q)/28.,rail);
          FVector a(step.X,step.Y,0);
          if(!nav.Walkable(a)||nav.OnFloor(a).Z>1.||yard.Roofs.Sheltered(a))return false;
       }
       return true;
   },reserved,2);
   check(layout.Count==5&&layout.Points[0].RunUp.Flat()<1.,"starter and five rings");
   for(int k=0;k<2;++k)
      check((layout.Points[k+1].Ring-reserved[k].Ring).Flat()<1.,"lane ring missing");
  }
  check(yard.Sites.Num()==5,"missing objective sites");
  double last=0;
  std::set<int> flanks;
  for(FVector p:yard.Sites){
   double distance=FVector::DistSquared2D(p,{});
   check(distance>=last&&p.Z==0,"objective ordering",p);
   check(!Highline::Reserved(yard.Spans,p,280.),"objective slopes",p);
   if(!last)check(distance<2500.*2500.,"distant first objective",p);
   else flanks.insert((p.X>0?1:0)+(p.Y>0?2:0));
   last=distance;
   for(double x:{-99.,0.,99.})for(double y:{-99.,0.,99.})
    check(nav.Walkable(p+FVector(x,y,0)),"objective clearance",p);
   sites++;
  }
  check(flanks.size()==4,"objective flank coverage");
  nav.Update({});
  for(auto p:yard.Sites){
   if(yard.District>=FluxLegacyDistrictCount){
    for(int j=0;j<4;j++){
     for(double step=0;step<480;step+=28){
      auto side=p+FRotator(0,j*90.,0).RotateVector({step,0,0});
      check(nav.Walkable(side),"closed beacon flank",side);
     }
    }
   }
   for(int step=0;step<2900&&p.X*p.X+p.Y*p.Y>95.*95.;step++){
    p=nav.OnFloor(p+nav.Direction(p)*16.);
    check(nav.Walkable(p),"blocked survey return",p);
   }
   check(p.X*p.X+p.Y*p.Y<=95.*95.,"stalled survey return",p);
   surveys++;
  }
  if(yard.Basin.Present()){
   auto& p=yard.Basin;check(p.Doors.Num()==2&&p.Runs.Num()==3,"mechanism inventory");
   if(longreach||undertow)check(DistrictOf(base+7919*s,false,false,false,false,true)<24,"overwrote prior district");
   check(Undertow::Phase(0.)==Undertow::EPhase::Charging&&Undertow::Phase(2.)==Undertow::EPhase::Live&&Undertow::Phase(6.)==Undertow::EPhase::Wait&&Undertow::Phase(9.5)==Undertow::EPhase::Charging,"pressure clock");
   for(const auto& run:p.Runs){
    FVector hit;
    check(run.CanRide(run.At(0,0,96),run.Axis)&&!run.CanRide(run.Center,run.Axis*(-1.))&&!run.CanRide(run.At(0,0,200),run.Axis),"ride gating");
    for(double x=-run.Half+1.;x<run.Half;x+=23.){
     for(double y:{-156.,0.,156.})check(nav.Walkable(run.At(x,y)),"current obstructed",run.At(x,y));
     check(p.Intercept(run.At(x,-360.,80),run.At(x,360.,80),hit)&&std::abs(run.Local(hit).Y+156.)<.001,"swept bolt");
     check(!p.Intercept(run.At(x,360.,255.),run.At(x,-360.,255.),hit),"overhead bolt");
    }
   }
  }

  if(yard.Basin.Present()){
   auto& p=yard.Basin;
   FYard ground(nullptr,s,s);
   ground.Frame({},0.);ground.Floor();
   bool slab=false;
   for(auto& [style,batch]:ground.Batches)if(style&Solid)for(auto& t:batch){
    const auto v=t.GetLocation(),h=t.GetScale3D()*50.;
    if(std::abs(v.Z+h.Z)<.01&&h.X-std::abs(v.X)>FluxWorldHalf&&h.Y-std::abs(v.Y)>FluxWorldHalf)slab=true;
   }
   check(slab,"floor gap");
   int moving=0;
   for(auto& [style,group]:yard.Batches)if((style&(BlindA|BlindB))&&(style&15)==Steel){
    check(!(style&Solid),"shutter blocks pawn");
    for(auto& t:group){
     const auto hi=t.GetScale3D().Z*50.;
     check(t.P.Z-hi<110.&&t.P.Z+hi>274.&&t.P.Z-hi+199.>274.,"shutter leak");
     moving++;
    }
   }
   check(moving==4,"shutter count");
   check(p.Doors.Num()==2&&p.Runs.Num()==3,"mechanism inventory");
   for(auto& run:p.Runs)if(run.Half>1200.){
    bool primary=run.Local(p.Stand).GetAbs().GetMax()<1290.;
    const double height=(primary?1036.:768.)+43*p.Theme();
    struct Piece{FVector c,b;};
    std::vector<Piece> boxes;
    for(auto& [style,batch]:yard.Batches)if((style&Solid)&&!(style&Round))for(auto& t:batch){
     const auto c=run.Local(t.GetLocation());
     if(std::abs(c.X)>2810.||std::abs(c.Y)>1830.)continue;
     const auto h=t.GetRotation().RotateVector(t.GetScale3D()*50.).GetAbs();
     boxes.push_back({c,run.Local(h+run.Center).GetAbs()});
    }
    auto blocked=[&](double x,double y,double z){
     for(auto& b:boxes){
      const auto d=(b.c-FVector(x,y,z)).GetAbs();
      if(d.X<=b.b.X+.001&&d.Y<=b.b.Y+.001&&d.Z<=b.b.Z+.001)return true;
     }
     return false;
    };
    // Probe solid cross-sections through the walls, including all seams,
    // aperture limits, corners, window sills, headers and roof overlap.
    for(int sgn:{-1,1}){
     for(int y=-1780;y<=1780;y+=5)for(double z:{3.,162.,301.,334.,540.,height-1.,height+3.}){
      const bool required=std::abs(y)>=250||z>=331.;
      check(blocked(sgn*2750.,y,z)==required,"end gate seam/obstruction",run.At(sgn*2750.,y,z));wallTests++;
     }
     for(int x=-2780;x<=2780;x+=5)for(double z:{3.,109.,112.,162.,273.,275.,314.,318.,540.,height-1.,height+3.}){
      const bool cut=(std::abs(x)<400&&z>110.&&z<274.)||(std::abs(std::abs(x)-1700)<250&&z<316.);
      check(blocked(x,sgn*1750.,z)!=cut,"side seam/obstruction",run.At(x,sgn*1750.,z));wallTests++;
     }
     for(int k:{-1,1}){
      check(blocked(2330.*sgn,primary?990.*k:796.*k,60.),"workbench missing");
      check(blocked(2600.*sgn,1550.*k,height+24.),"roof seam");
     }
    }
   }
  }
  auto detours=yard.SurveyStops();
  check(detours.Num()==3,"missing survey stop");
  if(current){
   yard.BreakshoreRelays(detours);
   const auto& shore=yard.Crosswinds;
   check(shore.District==yard.District&&shore.Num==Breakshore::Pads,"relay count");
   if(Breakshore::Present(yard.District))check(yard.Spans.Num()==3,"Breakshore high streets");
   if(const int water=Breakshore::Coast(yard.District)){
     check(shore.Channels.Num()>=5,"tidal route count");
     int spine=0;
     for(const auto& lane:shore.Channels){
       if(lane.Origin.X>0&&std::abs(lane.Origin.Y)<1.&&lane.Forward.X>.99)++spine;
       for(double x=-940.;x<970.;x+=74.)for(double y:{-188.,0.,188.}){
         const auto at=lane.At(x,y);
         check(nav.Walkable(at)&&nav.OnFloor(at).Z<1.,"tidal footing",at);
       }
     }
     check(spine==4,"clear inlet at spawn");
     for(double x=0;x<=10200;x+=50.)for(double y:{-135.,0.,135.})
       check(nav.Walkable({x,y,0.}),"shore path",{x,y,0.});
     check(Breakshore::ShoreCard(water,Breakshore::Course(yard.District))==yard.District,"shore index");
   }else check(shore.Channels.Num()==0,"inland tide leak");
   for(int i=0;i<shore.Num;++i){
     auto hub=shore.Pad[i];
     check(shore.At(hub)==i&&!Highline::Reserved(yard.Spans,hub,Breakshore::Radius),"relay center",hub);
     for(int j=0;j<32;++j)for(double r:{0.,145.,289.}){
       auto edge=hub+FRotator(0,11.25*j,0).Vector()*r;
       check(nav.Walkable(edge)&&nav.OnFloor(edge).Z<1.&&shore.At(edge)==i,"relay rim",edge);
     }
     auto walk=hub;
     for(int k=0;k<2600&&walk.Size2D()>95.;k++)walk=nav.OnFloor(walk+nav.Direction(walk)*16.);
     check(walk.Size2D()<=95.,"relay return path",hub);
   }
  }
  for(auto p:detours){
    check(nav.Walkable(p)&&nav.OnFloor(p).Z<1.&&p.Size2D()>900.,"survey stop clearance",p);
    auto walk=p;
    for(int k=0;k<2600&&walk.Size2D()>95.;k++)walk=nav.OnFloor(walk+nav.Direction(walk)*16.);
    check(walk.Size2D()<=95.,"survey route",p);
    for(auto q:detours)if((q-p).Size2D()>.1)check((q-p).Size2D()>380.,"survey spacing",p);
    for(auto q:yard.Sites)check((q-p).Size2D()>380.,"survey overlap",p);
    for(double x:{-114.,0.,114.})for(double y:{-114.,0.,114.})check(nav.Walkable(p+FVector(x,y,0)),"survey footprint",p);
  }
  if(yard.RailPlan.Present()){
   auto& line=yard.RailPlan;
   for(double q=0;q<1.0001;q+=.005){
    auto a=line.Track.Start*q;
    check(nav.Walkable(a)&&nav.OnFloor(a).Z<1,"blocked spawn-to-switch leg",a);
    for(int i=0;i<2;++i){
      auto b=line.Track.Start*(1.-q)+line.Pad(i)*q;
      check(nav.Walkable(b)&&nav.OnFloor(b).Z<1,"blocked switch elbow",b);
    }
   }
   check(line.Doors.Num()==4&&line.Halls.Num()==2&&line.Markers.Num()==2&&line.Stations.Num()==2&&line.Facades.Num()==4&&line.Story.Num()==1&&yard.Spans.Num()==4,"rail kit allocation");
   for(int k=0;k<2;k++){
    for(int r=0;r<=198;r+=22)for(int j=0;j<20;j++){
      auto pad=line.Pad(k)+FRotator(0,j*18,0).Vector()*r;
      check(nav.Walkable(pad),"blocked capture footprint",pad);}
    check(!nav.Walkable(line.Stations[k].At),"unsealed capstan");
   }
   for(int x=-2560;x<=2560;x+=20)for(int y=-460;y<=460;y+=20){
    auto pt=line.Track.At(x,y);
    check(nav.Walkable(pt)&&nav.OnFloor(pt).Z<1&&!yard.Roofs.Sheltered(pt),"sweep interference",pt);
   }
   for(auto& [style,set]:yard.Batches)for(auto& t:set){
    auto p=line.Track.Local(t.P),r=FRotator(0,-line.Track.Yaw,0).RotateVector(t.Rotation.RotateVector(t.Scale*50.)).GetAbs();
    if(std::abs(p.X)<14990.+r.X&&std::abs(p.Y)<211.+r.Y&&p.Z+r.Z>1310.01&&p.Z-r.Z<1800.01)
      check(false,"overhead transit collision",t.P);
   }
   for(auto hall:line.Halls){
    FRotator inv(0,-hall.Yaw,0),rot(0,hall.Yaw,0);
    bool main=false;
    for(auto& rect:yard.Rects)if(rect.Kind==2&&(rect.Center-hall.At).Size2D()<1.)main=rect.Half.GetMax()>3000.;
    double w=main?3710.:2690.,d=main?1720.:719.,bay=main?2160.:1550.;
    struct Slab{FVector point,extent;};std::vector<Slab> walls;
    for(auto& [style,set]:yard.Batches)if((style&Solid)&&!(style&Round))for(auto& t:set){
     auto here=inv.RotateVector(t.P-hall.At);
     if(std::abs(here.X)>w+90.||std::abs(here.Y)>d+90.)continue;
     walls.push_back({here,inv.RotateVector(t.Rotation.RotateVector(t.Scale*50.)).GetAbs()});
    }
    auto solid=[&](double x,double y,double z){
     ++wallTests;
     for(auto& box:walls){
      auto v=(box.point-FVector(x,y,z)).GetAbs();
      if(v.X<=box.extent.X+.02&&v.Y<=box.extent.Y+.02&&v.Z<=box.extent.Z+.02)return true;
     }
     return false;
    };

    for(int s:{-1,1}){
     for(double y=-d-54.;y<d+54.;y+=8.75)for(double z:{12.,113.,162.,282.,314.,315.5,517.})
      check(solid(s*(w+33.),y,z)!=(std::abs(y)<241.&&z<315.),"rail end seam",hall.At);
     for(double x=-w+.39;x<w;x+=8.)for(double z:{8.,111.,114.,299.,314.5,355.,574.}){
      auto ax=std::abs(x);int face=x>0?1:-1;
      bool cut=std::abs(ax-bay)<241.&&z<315.;
      bool glazing=(line.Id%6+s+face+6)%3!=0&&(main||face>0);
      if(ax>625.&&ax<bay-241.&&glazing&&std::abs(ax-(625.+bay-241.)*.5)>32.&&z>112.&&z<314.)cut=true;
      check(cut!=solid(x,s*(d+33.),z),"rail side seam/window",hall.At);
     }
     for(double y=0.;y<=d+135.;y+=18.)for(double t:{-99.,0.,99.})for(double x:{-bay,bay}){
      auto at=hall.At+rot.RotateVector({x+t,s*y,0.});check(nav.Walkable(at),"rail side access",at);
     }
    }
    for(double x=-w-128.;x<w+128.;x+=18.)for(double y:{-99.,0.,99.}){
      auto at=hall.At+rot.RotateVector({x,y,0.});check(nav.Walkable(at),"rail through passage",at);
    }
   }
  }
  if(yard.Polar.Id>=0){
   auto& p=yard.Polar;
   for(auto& rect:yard.Rects)if(rect.Kind==2&&rect.Half.GetMax()>2600){
    const bool main=rect.Half.GetMax()>3600.;
    const auto angle=main?(p.Doors[0].At-rect.Center).Rotation().Yaw-180.:(rect.Half.X>2600?0.:90.);
    FRotator inv(0,-angle,0),rot(0,angle,0);
    double w=main?3736.:2720.,d=main?1730.:753.,bay=main?2350.:1540.;
    struct Slab{FVector point,extent;};std::vector<Slab> walls;
    for(auto& [style,set]:yard.Batches)if((style&Solid)&&!(style&Round))for(auto& t:set){
     auto here=inv.RotateVector(t.P-rect.Center);
     if(std::abs(here.X)>w+90.||std::abs(here.Y)>d+90.)continue;
     walls.push_back({here,inv.RotateVector(t.Rotation.RotateVector(t.Scale*50.)).GetAbs()});
    }
    auto solid=[&](double x,double y,double z){
     ++wallTests;
     for(auto& box:walls){
      auto v=(box.point-FVector(x,y,z)).GetAbs();
      if(v.X<=box.extent.X+.02&&v.Y<=box.extent.Y+.02&&v.Z<=box.extent.Z+.02)return true;
     }
     return false;
    };
    for(int s:{-1,1}){
     for(double y=-d-50;y<d+56;y+=9.)for(double z:{12.,113.,162.,282.,314.,315.5,517.}){
       bool cut=std::abs(y)<245.&&z<315.;
       check(cut!=solid(s*(w+33.),y,z),"end shell or aperture",rect.Center);
     }
     for(double x=-w;x<=w;x+=8.)for(double z:{8.,116.,356.,574.}){
       bool cut=(std::abs(std::abs(x)-bay)<245.||((s==1||!main)&&std::abs(x)<245.))&&z<315.;
       check(cut!=solid(x,s*(d+33.),z),"side shell or aperture",rect.Center);
     }
     for(double y=0.;y<=d+135.;y+=19.){
       for(double t:{-91.,0.,91.})for(double x:{-bay,bay}){
          auto at=rect.Center+rot.RotateVector({x+t,s*y,0.});check(nav.Walkable(at),"side flank closed",at);
       }
     }
    }
    for(double x=-w-128.;x<w+128.;x+=18.)for(double y:{-99.,0.,99.}){
      auto at=rect.Center+rot.RotateVector({x,y,0.});
      check(nav.Walkable(at),"cold gallery aisle",at);
    }
   }

   check(yard.Spans.Num()==3&&p.Doors.Num()==4&&p.Consoles.Num()==2&&p.Lanes.Num()==2&&p.Near.Num()==1&&p.Far.Num()==1&&p.Story.Num()==1&&p.Facades.Num()==4&&yard.Ribs.Num()==4,"Whitecap kit allocations");
   for(auto lane:p.Lanes)for(double x=0.;x<=Whitecap::Length;x+=19.)for(double y:{-275.,-143.,0.,143.,275.}){
      const auto at=lane.At(x,y);
      check(nav.Walkable(at)&&nav.OnFloor(at).Z<1.&&!yard.Roofs.Sheltered(at),"ice lane sealed",at);
   }
   for(auto door:p.Doors){
     FRotator r(0,door.Yaw,0);
     for(double x=-216.;x<=152.;x+=23.)for(double y:{-133.,0.,133.})
       check(nav.Walkable(door.At+r.RotateVector({x,y,0})),"door aperture blocked",door.At);
   }
   for(auto q:p.Consoles){
     auto near=q.At+FRotator(0,q.Yaw,0).RotateVector({230,0,0});
     check(!nav.Walkable(q.At)&&nav.Walkable(near)&&yard.Roofs.Sheltered(near),"indoor console clearance",near);
   }
  }
  if(yard.SkyPlan.Present()){
    const auto& plan=yard.SkyPlan;
    check(plan.Id==yard.District-104&&plan.Halls.Num()==3&&plan.Story.Num()==2&&plan.Consoles.Num()==4&&
        plan.Doors.Num()==6&&plan.Facades.Num()==4&&plan.Towers.Num()==1,"sky assemblies");
    // Work in the actual launcher's local frame. Include the worst
    // accepted initial offset, full analog trim and both gravity modes.
    struct SkySolid{FVector center,half;};
    std::vector<SkySolid> obstacles;
    const FRotator Inv(0,-plan.Axis.Yaw,0);
    for(auto& [style,set]:yard.Batches)if((style&Solid)&&!(style&HighDeck))for(auto& t:set){
       auto p=plan.Axis.Local(t.P),e=Inv.RotateVector(t.Rotation.RotateVector(t.Scale*50.)).GetAbs();
       if(std::abs(p.Y)-e.Y>309.||std::abs(p.X)-e.X>plan.Reach+390.)continue;
       obstacles.push_back({p,e});
    }
    if(plan.Id==4){
       for(int k=0;k<=135;++k){
          const auto q=plan.Axis.Start*(k/135.);
          check(nav.Walkable(q)&&nav.OnFloor(q).Z<1.,"controller approach",q);
       }
    }
    for(int src=0;src<4;++src){
       const auto start=plan.Axis.Local(plan.Pad(src)),end=plan.Axis.Local(plan.Pad(plan.Goal(src)));
       for(double g:{588.,980.})for(bool fast:{false,true})for(int rate:{20,24,30,60,90,144,240})
       for(int j=-1;j<12;++j)for(int trim:{-1,0,1}){
          auto p=start;
          if(j>=0)p=p+FRotator(0,j*30.,0).Vector()*173.;
          p.Z+=2.5;
          Skyvault::FLift lift;
          lift.Launch(src,plan.Goal(src),fast,g,end.Z-p.Z);
          double dt=1./rate,t=0,up=lift.Initial,left=lift.Span;
          for(;;){
            auto delta=end-p;
            auto v=FVector(lift.Guide(delta.X,left)+lift.Steering(trim*.707,left),lift.Guide(delta.Y,left)+lift.Steering(trim*.707,left),up-.5*g*dt);
            t+=dt;up-=g*dt;p=p+v*dt;
            for(auto& box:obstacles){
               auto gap=(p-box.center).GetAbs();
               if(gap.X<box.half.X+51.&&gap.Y<box.half.Y+51.)
                 check(p.Z>box.center.Z+box.half.Z+1.||p.Z+198.<box.center.Z-box.half.Z,"capsule interference",p);
            }
            if(p.Z<=end.Z+2.5&&up<0)break;
            left=lift.Remaining(up,end.Z-p.Z);
            check(std::abs(t+left-lift.Span)<.29,"flight cancellation",p);
          }
          check((p-end).Size2D()<128.,"landing precision",p);
          ++flights;
       }
    }
    int index=0;
    for(auto& hall:plan.Halls){
      const auto local=FRotator(0,-hall.Yaw,0);
      const double w=(hall.At-plan.Doors[index*2].At).Size2D()-61.;
      double d=0.; for(auto& r:yard.Rects)if(r.Kind==2&&(r.Center-hall.At).Size2D()<1.)d=std::min(r.Half.X,r.Half.Y);
      const bool main=d>810.;
      const double bay=w*.56;
      ++index;
      std::vector<SkySolid> shell;
      for(auto& [style,set]:yard.Batches)if((style&Solid)&&!(style&Round))for(auto& t:set){
         const auto p=local.RotateVector(t.P-hall.At);
         if(std::abs(p.X)>w+87.||std::abs(p.Y)>d+87.)continue;
         shell.push_back({p,local.RotateVector(t.Rotation.RotateVector(t.Scale*50.)).GetAbs()});
      }
      auto solid=[&](double x,double y,double z){
        ++wallTests;
        for(auto& box:shell){
          const auto gap=(box.center-FVector(x,y,z)).GetAbs();
          if(gap.X<=box.half.X+.001&&gap.Y<=box.half.Y+.001&&gap.Z<=box.half.Z+.001)return true;
        }
        return false;
      };
      for(int side:{-1,1}){
        for(double y=-d-53.8;y<d+54.;y+=7.95)for(double z:{11.,102.,162.,305.,317.,319.,517.})
          check(solid(side*(w+29.),y,z)!=(std::abs(y)<246.&&z<318.),"sky end seam",hall.At);
        for(double x=-w+.173;x<w;x+=8.1)for(double z:{7.,102.,106.,219.,301.,304.,317.,320.,583.}){
           const double a=std::abs(x);
           bool open=std::abs(a-bay)<246.&&z<318.;
           if(main&&(plan.Id%6+(x>0?1:-1)+side+7)%3!=0&&a>518.&&a<bay-246.&&std::abs(a-(bay-246.+518.)*.5)>26.&&z>103.&&z<302.)open=true;
           check(solid(x,side*(d+30.),z)!=open,"sky side or window seam",hall.At);
        }
        for(double y=-d-166.;y<d+166.;y+=36.)for(double x:{-111.,0.,111.}){
            auto p=hall.At+FRotator(0,hall.Yaw,0).RotateVector({side*bay+x,y,0});
            check(nav.Walkable(p),"sky transverse passage",p);
        }
      }
    }
    for(int k=0;k<4;k++){
      FVector p=plan.Pad(k);
      check(nav.Walkable(p)&&std::abs(nav.OnFloor(p).Z-p.Z)<1&& !yard.Roofs.Sheltered(p),"lift height or roof",p);
      for(double x:{-153.,0.,153.})for(double y:{-153.,0.,153.}){
        auto q=p+FVector(x,y,0);
        check(nav.Walkable(q)&&std::abs(nav.OnFloor(q).Z-p.Z)<1,"pad clearance",q);
      }
    }
    for(auto door:plan.Doors)for(double y:{-115.,0.,115.})for(double x=-237;x<=181;x+=17){
      auto q=door.At+FRotator(0,door.Yaw,0).RotateVector({x,y,0});
      check(nav.Walkable(q),"sky portals",q);
    }
    for(const auto& hall:plan.Halls){
      double a=FVector::DistSquared2D(hall.At,plan.Doors[0].At);
      for(auto d:plan.Doors)if(FVector::DistSquared2D(d.At,hall.At)<a)a=FVector::DistSquared2D(d.At,hall.At);
      for(double v=-sqrt(a);v<=sqrt(a);v+=32.)for(double side:{-97.,0.,97.}){
       auto p=hall.At+FRotator(0,hall.Yaw,0).RotateVector({v,side,0});
       check(nav.Walkable(p),"sky clear nave",p);
      }
    }
  }
  int grand=0;
  std::vector<FVector> cells,large;
  for(auto& r:yard.Rects)if(r.Kind==2){
   check(nav.Walkable(r.Center),"room entrance",r.Center);
   check(yard.Roofs.Sheltered(r.Center),"unprotected room",r.Center);
   check(!yard.Roofs.Sheltered(r.Center+FVector(0,0,yard.Polar.Id>=0?1620:yard.Reach.Present()?1610:yard.Basin.Present()?1400:1070)),"upper air blocked",r.Center);
   check(yard.Roofs.Sheltered(r.Center+FVector(r.Half.X*.85,r.Half.Y*.8,100)),"corner exposed",r.Center);
   check(yard.Roofs.Sheltered(r.Center-FVector(r.Half.X*.85,r.Half.Y*.8,-100)),"opposite corner exposed",r.Center);
   cells.push_back(r.Center);rooms++;
   if(r.Half.X>1700&&r.Half.Y>1700){
    grand++;atria++;
    if(yard.Polar.Id>=0||yard.RailPlan.Present()||yard.SkyPlan.Present()||yard.Cistern.Present()){large.push_back(r.Center);halls++;continue;}
    if(yard.Basin.Present()||yard.Reach.Present()){
     const FRotator frame(0,r.Half.X>2000.?0.:90.,0);
     for(double inset:{-95.,0.,95.})for(double sign:{-1.,1.}){
      for(double i=0;i<=2930;i+=23)
       check(nav.Walkable(r.Center+frame.RotateVector({sign*i,inset,0})),"hall through door",r.Center);
      for(double side:{-1.,1.})for(double i=0;i<=1910;i+=23)
       check(nav.Walkable(r.Center+frame.RotateVector({sign*1700.+inset,side*i,0})),"hall side exit",r.Center+frame.RotateVector({sign*1700.+inset,side*i,0}));
     }
     large.push_back(r.Center);halls++;continue;
    }
    // One straight spine and four flanking doors. Two possible quarter-turn orientations.
    int open=0;
    for(int yaw:{0,90}){
     bool clear=true;
     for(int side:{-1,1}){
      FRotator t(0,yaw,0);
      for(double i=0;i<=1890;i+=42)
       clear &= nav.Walkable(r.Center+t.RotateVector({side*i,0,0}));
      for(int k:{-1,1})for(double i=1560;i<=1860;i+=30)
       clear &= nav.Walkable(r.Center+t.RotateVector({k*888.,side*i,0}));
     }
     open+=clear;
    }
    check(open>=1,"atrium entrances",r.Center);
   }
   if(r.Half.GetMax()>1500){large.push_back(r.Center);halls++;}
  }
  if(yard.Basin.Present())check(grand==2,"district missing grand halls");
  if(yard.District>=FluxBreaklineDistrictCount)check(yard.Spans.Num()>=2,"missing high ground");
  else if(yard.District>=FluxLegacyDistrictCount)check(grand>=2,"missing new landmarks");
  auto choices=cells;
  std::vector<FVector> placed;
  FRandomStream rng((base+7919*s)^0x1e94d);
  std::set<int> quadrants;
  while(!choices.empty() && placed.size()<8){
   int best=0;double score=-1e15;
   for(int i=0;i<int(choices.size());i++){
    double a=placed.empty()?-sqrt(FVector::DistSquared2D(choices[i],{})):1e12;
    for(auto& q:placed)a=std::min(a,sqrt(FVector::DistSquared2D(q,choices[i])));
    a+=rng.FRandRange(0,115);
    if(a>score){best=i;score=a;}
   }
   const auto pos=choices[best];
   placed.push_back(pos);quadrants.insert((pos.X>=0?1:0)+(pos.Y>=0?2:0));
   choices[best]=choices.back();choices.pop_back();
  }
  check(placed.size()>=4 && quadrants.size()>=3,"cache spread");
  if(yard.Junction.Active()){
   const auto& rail=yard.Junction;
   check(yard.District==Crossrail::First+rail.Id&&Crossrail::ValidPlan(rail.Id),"rail selector");
   check(placed.size()==8,"missing indoor rail cache");
   for(const auto& node:rail.Pads){
    check(nav.Walkable(node),"blocked pad center",node);
    for(int j=0;j<32;++j){
     const auto rim=node+FRotator(0,j*11.25,0).Vector()*Crossrail::Radius;
     check(nav.Walkable(rim),"blocked pad edge",rim);
    }
   }
   // The first offset hard-cover wall intentionally breaks sniper sight at 43m.
   for(int x=2500;x<=5000;x+=10){
    double y=std::clamp(double(640-std::abs(x-4320)),0.,223.);
    check(nav.Walkable(FVector(x,y,0)),"foyer through offset screen",FVector(x,y,0));
   }
  }
  if(yard.Belfries.Active()){
   const auto& bells=yard.Belfries;
   check(yard.District==Causeway::First+bells.Id&&Causeway::ValidPlan(bells.Id),"bell selector");
   check(placed.size()==8,"missing indoor cache");
   for(const auto& node:bells.Bells){
    check(nav.Walkable(node),"blocked bell center",node);
    for(int j=0;j<32;++j){
     const auto rim=node+FRotator(0,j*11.25,0).Vector()*Causeway::Radius;
     check(nav.Walkable(rim),"blocked bell edge",rim);
    }
   }
  }
  int stairs=0;
  for(auto& r:yard.Rects)if(r.Kind==0 && r.Half.Z==13)stairs++;
  check(stairs>=4,"climbable cover missing");
  banks+=stairs/4;
  check(!yard.Roofs.Sheltered(FVector()),"covered starting point");
  for(const auto& [style,list]:yard.Batches){
   if(style&(BlindA|BlindB))check(!(style&Solid),"moving pawn blocker");
   if(style&Detail)check(!(style&Solid),"cosmetic collision");
   if(style&LocalFx)check(!(style&Solid),"motion blocks path");
   if(style&(RotorBlade|Pennant))check(list.Num()%3==0,"incomplete articulated group");
   for(const auto& item:list){
    auto dim=item.GetScale3D();
    check(dim.X>0&&dim.Y>0&&dim.Z>0,"invalid mesh dimensions");
   }
  }
  for(auto& tile:yard.Roofs.Tiles)if(tile.Center.Z>0)covered++;
  check(!large.empty()&&cells.size()>=8,"room count");
  for(int x=0;x<=2500;x+=25)for(int y:{-200,0,200})check(nav.Walkable({double(x),double(y),0}),"initial lane");
  std::vector<FVector> goals{FVector(),cells[s%cells.size()],large[s%large.size()],yard.Sites[s%5]};
  if(yard.Isles.Active()){
   auto& stage=yard.Isles;
   check(Wildcoast::ValidPlan(stage.Id)&&stage.Built==3,"coast manifest");
   check(stage.Peaks.Num()>=2&&stage.Stands.Num()>=4&&yard.Spans.Num()>=2,"coast silhouettes");
   for(auto well:stage.Wells){
    check(!Highline::Reserved(yard.Spans,well,360.),"well on ramp",well);
    for(int j=0;j<32;j++)for(int r=0;r<390;r+=49){
     auto rim=well+FRotator(0,j*11.25,0).Vector()*r;
     check(nav.Walkable(rim),"well clearance",rim);
    }
    goals.push_back(well);
   }
  }
  if(Rainfront::Present(yard.District)){
   const auto& chart=yard.Weatherworks;
   check(chart.Id==yard.District-Rainfront::First&&chart.Ready()&&yard.Spans.Num()==2,"rainfront fixtures");
   for(int j=0;j<Rainfront::Pools;++j){
    goals.push_back(chart.Lake[j]);
    for(int i=0;i<32;++i)for(double dist:{0.,190.,340.,511.}){
     auto pt=chart.Lake[j]+FRotator(0,i*11.25,0).Vector()*dist;
     check(nav.Walkable(pt)&&chart.At(pt)==j,"channel approach",pt);
    }
   }
  }else if(yard.Junction.Active()){
   goals.push_back({5000,0,0});
   for(const auto& item:yard.Junction.Pads)goals.push_back(item);
  }
  if(yard.Cistern.Present()){
    for(auto p:yard.Cistern.Sites)goals.push_back(p);
    for(auto& r:yard.Cistern.Ramps)goals.push_back(r.High);
  }else for(const auto& ridge:yard.Spans)goals.push_back(ridge.At(0,0,Highline::Rise));
  if(yard.Cistern.Present()){
   auto& pond=yard.Cistern;
   check(pond.Pads.Num()>=8&&pond.Ramps.Num()>=2&&pond.Sites.Num()==3,"invalid chamber");
   // Match the 3 parallel capsule sweeps in the offscreen trial, at a
   // conservative 48 cm body clearance. All non-ramp solids use axial yaw.
   auto pass=[&](FVector A,FVector B){
     for(auto& [style,set]:yard.Batches)if((style&Solid)&&!(style&HighDeck))for(auto& t:set){
      auto p=t.GetLocation(),h=t.GetRotation().RotateVector(t.GetScale3D()*50.).GetAbs();
      if(p.Z+h.Z<1.||p.Z-h.Z>(pond.Aerie()?1120.:760.)||fabs(p.X-A.X)>2800.+h.X||fabs(p.Y-A.Y)>2800.+h.Y)continue;
      for(int i=0;i<=72;++i){
       auto f=A+(B-A)*(i/72.);
       bool blocked=p.Z+h.Z>f.Z+7.&&p.Z-h.Z<f.Z+202.&&fabs(f.X-p.X)<48.+h.X&&fabs(f.Y-p.Y)<48.+h.Y;
       check(!blocked,"body in passage",f);
      }
     }
   };
   if(pond.Aerie()){
    auto& aero=pond.Air;
    const auto D=(aero.Land-aero.Launch).GetSafeNormal2D();
    const FVector L(-D.Y,D.X,0);
    check(aero.Id==yard.District-Zephyr::First&&aero.Hero.Z==0,"invalid terrace");
    check(fabs((aero.Land-aero.Launch).Size()-976.)<.01&&aero.Launch.Z==512.&&aero.Land.Z==512.,"jet lip",aero.Launch);
    for(auto p:{aero.Launch,aero.Land})check(nav.Walkable(p)&&pond.Deck(p),"jump pad off deck",p);
    check(!nav.Line(aero.Launch,aero.Land),"air walk",aero.Launch);
    nav.Update(aero.Land);
    FBreadcrumbPath route;
    check(route.Build(nav,aero.Land,aero.Launch,false)&&route.Length>3900.,"no walkaround",aero.Launch);
    for(int i=1;i<route.Legs.Num();++i)check(nav.Line(route.Legs[i-1],route.Legs[i]),"false step",route.Legs[i]);
    for(int i=0;i<3;i++){
     auto p=aero.Seal[i]-FVector(0,0,166);
     check(nav.Walkable(p)&&pond.Deck(p)&&fabs(p.Z-512.)<.01,"seal off deck",p);
     pass(p,p+FVector(0,0,121));
    }
    for(auto side:{-182.,0.,182.}){
     const auto a=aero.Launch+L*side;
     // Capsule envelope, with air above the takeoff and landing slot.
     pass(a-D*630.,a+D*155.);
     for(int k=0;k<=6;k++)pass(a+D*45.+FVector(0,0,k*38),a+D*1370.+FVector(0,0,k*38));
     for(int hz:{20,24,30,60,120,144,240})for(int spec:{-1,0,1,2})for(double speed:{960.,1060.}){
      const double dt=1./hz;
      double z=0,v=480,x=0,u=speed;
      Windstep::FInAir input;
      input.Update(spec,dt,true,false,true,true,true,false);
      const int when=int(ceil(hz*(spec==1?.68:.39)));
      for(int i=1;i<3*hz;++i){
       v-=980*dt;z+=v*dt+490*dt*dt;x+=u*dt;
       if(z<=0.)break;
       const auto press=input.Update(spec,dt,false,true,i==when,i<2||i==when,true,false);
       if(press==Windstep::EEdge::Push){
        const auto impulse=Windstep::Plan(spec,u,0,v,1.,0.,z,980.,264.);
        check(impulse.Ok,"windstep blocked",a);
        u=impulse.X;v=impulse.Z;
       }
      }
      check(x>805.&&pond.Deck(a+D*x)&&nav.Walkable(a+D*x)&&(spec<0||input.Used),"unreachable touchdown",a+D*x);
      ++windJumps;
     }
    }
   }

   for(auto& gate:pond.Doors){
    auto f=gate.GetRotation().RotateVector({1,0,0});
    pass(gate.GetLocation()-f*233.,gate.GetLocation()+f*205.);
   }
   for(auto& ramp:pond.Ramps){
    auto f=(ramp.High-ramp.Low).GetSafeNormal2D();
    for(double y:{-248.,0.,248.}){
     auto d=FVector(-f.Y*y,f.X*y,0);
     pass(ramp.Low+d-f*125.,ramp.Low+d);
     pass(ramp.Low+d,ramp.High+d);
     pass(ramp.High+d,ramp.High+d+f*167.);
    }
   }
   for(auto p:pond.Sites){
    for(auto d:yard.SurveyStops())check((p-d).Size2D()>500.,"survey interference",p);
    for(auto d:yard.Sites)check((p-d).Size2D()>500.,"mission interference",p);
   }
   for(auto p:pond.Sites)for(int k=0;k<24;k++){
    auto q=p+FRotator(0,k*15.,0).Vector()*165.;
    check(nav.Walkable(q)&&fabs(q.Z-pond.Floor(q))<.1,"control clearance",q);
   }
   for(auto& r:pond.Ramps){
    auto a=r.Low,b=r.High,u=(b-a).GetSafeNormal2D();
    check(nav.Line(a,b)&&nav.Line(b,a),"blocked ramp",a);
    check(Highline::GroundPath(yard.Spans,a,b,[](FVector,FVector){return true;}),"ramp continuity",a);
    for(int i=0;i<=128;++i){
     auto q=a+(b-a)*(i/128.);
     check(fabs(nav.OnFloor(q).Z-q.Z)<.01&&fabs(pond.Floor(q)-q.Z)<.01,"deck seam",q);
     for(double side:{-265.,265.})check(nav.Walkable(q+FVector(-u.Y*side,u.X*side,0)),"ramp shoulder",q);
    }
   }
   for(auto p:pond.Pads){
    auto top=p.Center,base=top-FVector(0,0,512);
    check(nav.Walkable(top)&&nav.Walkable(base)&&!nav.Line(base,top)&&nav.Node(base)!=nav.Node(top),"stack alias",base);
    check(!Highline::GroundPath(yard.Spans,base,top,[](FVector,FVector){return true;}),"melee through floor",base);
   }
   const auto lower=pond.Sites[1]-FVector(0,0,pond.Aerie()?512:0),upper=lower+FVector(0,0,512);
   for(auto dest:{lower,upper}){
    nav.Update(dest);
    auto from=dest.Z>0?lower:upper;
    FBreadcrumbPath path;
    check(path.Build(nav,dest,from,false)&&path.Length>4096.,"unintended vertical shortcut",from);
    for(int i=1;i<path.Legs.Num();++i)
     check(nav.Line(path.Legs[i-1],path.Legs[i]),"breadcrumb through void",path.Legs[i]);
    for(double step:{6.,16.,27.,43.}){
     auto p=from;
     int ramps=0;
     for(int i=0;i<9000&&(p-dest).Size()>64.;++i){
      auto q=nav.OnFloor(p+nav.Direction(p)*step);
      check(nav.Line(p,q)&&nav.Walkable(q)&&Highline::LegalRise(p,q),"failed pursuit",p);
      ramps+=q.Z>=128&&q.Z<=384;
      p=q;
     }
     check(ramps>0&&(p-dest).Size()<=64.,"pursuit stalled",p);
    }
   }
  }
  for(auto goal:goals){
   nav.Update(goal);
   int open=std::count(nav.Blocked.begin(),nav.Blocked.end(),0);
   if(nav.Queue.Num()!=open)for(int i=0;i<nav.Blocked.Num();i++)
    if(!nav.Blocked[i]&&nav.Next[i]<0)check(false,"unreachable cell",nav.Site(i));
   for(int i=0;i<24;i++){
    auto p=FluxSpawn(nullptr,i);
    check(fabs(p.X)<=Entry+1&&fabs(p.Y)<=Entry+1,"map overflow");
    check(nav.Walkable(p),"spawn",p);
    for(int step=0;step<3000&&((goal-p).Size()*(goal-p).Size())>95*95;step++){
     auto next=nav.OnFloor(p+nav.Direction(p)*16.);
     check(Highline::LegalRise(p,next),"cliff shortcut",p);
     p=next;
     check(nav.Walkable(p),"blocked steer",p);
    }
    if((goal-p).Size()>95.)std::cerr<<" goal "<<goal.X<<","<<goal.Y<<","<<goal.Z<<" i "<<i<<" node "<<nav.Node(p)<<"\n";check((goal-p).Size()<=95,"stalled",p);routes++;
   }
  }
  nav.Update({FluxWorldHalf-35.,0,0});
  FVector p(Entry,0,0);
  for(int j=0;j<90;j++){p+=nav.Direction(p)*16;check(nav.Walkable(p),"outer wall",p);}
  check(p.X>=FluxWorldHalf-178,"wall approach",p);
 }
 std::cout<<masks.size()<<" unique grids / "<<rooms<<" interiors / "<<halls<<" halls / "
  <<routes<<" routes / "<<banks<<" traversal banks / "<<covered<<" sheltered lots / peak "<<largest<<" lot instances / "<<peakBatches<<" lot batches / "
  <<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<" seconds\n";
 std::cout<<flights<<" guided vaults / "<<wallTests<<" sealed-wall and aperture samples / "<<sites<<" objective sites / "<<surveys<<" returns / "<<atria<<" atria / digest "<<memory<<std::endl;
 for(int id=24;id<FluxDistrictCount;id++)std::cout<<id<<'='<<visits[id]<<' ';
 std::cout<<std::endl;
 if(relayfall&&base==757&&seeds==480&&memory!=227989073218371764ull)return 14;
 if(!legacy&&!pinned&&!highline&&!drift&&!relayfall&&!undertow&&!longreach&&!prior80&&!focus&&prior104&&base==757&&seeds==832&&memory!=11917809738436750487ull)return 20;
 if(!legacy&&!pinned&&!highline&&!drift&&!relayfall&&!undertow&&!longreach&&!prior80&&!prior104&&prior128&&!focus&&base==757&&seeds==1024&&memory!=16432025120365938176ull)return 21;
 if(!legacy&&!pinned&&!highline&&!drift&&!relayfall&&!undertow&&!longreach&&!prior80&&!prior104&&!prior128&&prior138&&!focus&&base==757&&seeds==1104&&memory!=14407666832183498731ull)return 22;
 if(prior80&&base==757&&seeds==640&&memory!=8163915949400554676ull)return 19;
 if(longreach&&base==757&&seeds==480&&memory!=837826575679252903ull)return 16;
 if(undertow&&base==757&&seeds==480&&memory!=15540375361305005840ull)return 15;
 if(drift&&base==757&&seeds==480&&memory!=2748138450399577413ull)return 10;
 if(highline&&base==757&&seeds==480&&memory!=4742298033525450502ull)return 9;
 if(pinned&&base==757&&seeds==480&&memory!=11339683345958775037ull)return 8;
 if(legacy&&base==757&&seeds==480&&memory!=10684224511283198599ull)return 7;
 if(!legacy&&!pinned&&!highline&&!drift&&!relayfall&&!undertow&&!longreach&&!prior80&&!prior104&&!prior128&&prior150&&!focus&&base==757&&seeds==1200&&memory!=8005262356937905239ull)return 23;
 if(base==757&&seeds==1296&&argc>3&&std::string(argv[3])=="pinned162"&&(memory!=4784911339618386184ull||windJumps!=16128))return 61;
 if(base==757&&seeds==1296&&argc>3&&std::string(argv[3])=="pinned192"&&(memory!=5194257372932388773ull||windJumps!=13608))return 62;
 if(base==757&&seeds==1296&&pinned350&&(memory!=(rainAtlas?5959545801505107247ull:1684248500203289427ull)||windJumps!=7392))return 64;
 if(base==757&&seeds==1296&&current&&(memory!=(atlasCoast?14829134301623183000ull:4472818946742330102ull)||windJumps!=5880))return 71;
 if(current)std::cout<<"Breakshore relays "<<seeds*Breakshore::Pads<<" checked"<<std::endl;
 if(windJumps)std::cout<<"wind jumps including ordinary controller sprints: "<<windJumps<<std::endl;
 if(onlyCoast){int total=0;for(int i=0;i<24;i++){if(!visits[i])return 63;total+=visits[i];}return int(masks.size())!=total;}
 if(focus){for(int i=onlyAir?150:138;i<(onlyAir?162:150);++i)if(!visits[i])return 17;return int(masks.size())!=scanned;}
 int span=legacy?24:pinned?32:highline?36:drift?40:relayfall?44:undertow?52:longreach?64:prior80?80:prior104?104:prior128?128:prior138?138:prior150?150:prior162?162:current?Breakshore::Count:pinned350?Rainfront::Count:192;
 if(span>=80)for(int i=64;i<span;++i)if(!visits[i])return 18;
 const auto expected=span>=64?~0ull:(1ull<<span)-1ull;
 return int(masks.size())!=seeds||variants!=expected||scene!=15||states!=4095;
}
"""

adapter=adapter.replace('struct FVector{','struct FRotator;\nstruct FVector{').replace(' double X,Y,Z;', '''
 FRotator Rotation()const;
 double Size()const{return std::sqrt(X*X+Y*Y+Z*Z);}
 FVector GetSafeNormal()const{return Size()>0?(*this)/Size():FVector();}
 static double Dist2D(FVector a,FVector b){return std::sqrt(DistSquared2D(a,b));}
 double Size2D()const{return std::sqrt(X*X+Y*Y);}
 double X,Y,Z;''').replace(' double Yaw;', ''' double Yaw;
 FVector Vector()const{return {std::cos(Yaw*.01745329),std::sin(Yaw*.01745329),0};}''').replace('FTransform(FQuat r,FVector p,FVector s)','FTransform(FQuat r,FVector p,FVector s=FVector{1})')
adapter=adapter.replace('struct FMath{','''constexpr double UE_DOUBLE_PI=3.14159265358979323846;
namespace FluxLight{constexpr int Trim=1;inline int Mask(){return 0;}}
struct FMath{
 static double FloorToDouble(double d){return std::floor(d);}
 static double Square(double d){return d*d;}''')
adapter+= '\nFRotator FVector::Rotation()const{return {0,std::atan2(Y,X)*180./UE_DOUBLE_PI,0};}\n'+routes
adapter+=(root/'SlipstreamPath.h').read_text('utf-8-sig').replace('#pragma once','')
adapter+=(root/'LongreachRules.h').read_text('utf-8-sig').replace('#pragma once','').replace('#include "CoreMinimal.h"','')
for fname in ['RailCards.h','SkyCards.h','CisternCards.h','FurnaceCards.h','ZephyrCards.h','CausewayRules.h','RainfrontRules.h','RainfrontPlans.h','RainfrontSite.h','CausewayPlots.h','CrossrailRules.h','CrossrailPlots.h','WildcoastRules.h','WildcoastPaths.h','WildcoastPlan.h','WindstepRules.h','ZephyrPlan.h','CisternPlan.h','SkyPlan.h','SkyLift.h','RailPlan.h','RailRun.h','SightlineRules.h','RailChecks.h']:
    adapter+=re.sub(r'(?m)^#(?:pragma|include).*$', '', (root/fname).read_text('utf-8-sig').replace('TWeakObjectPtr<AActor> SoundAnchor;', '').replace('class UWorld;', '').replace('class AActor;', ''))
for fname in ['BreakshoreRules.h','BreakshorePlans.h','VanguardRules.h']:
    adapter+=re.sub(r'(?m)^#(?:pragma|include).*$', '', (root/fname).read_text('utf-8-sig'))
shore_lib=(root/'Breakshore.h').read_text('utf-8-sig')
adapter+=shore_lib[shore_lib.index('namespace Breakshore'):shore_lib.index('struct FStage')]+'}\n'
causeway_lib=(root/'Causeway.h').read_text('utf-8-sig')
adapter+=causeway_lib[causeway_lib.index('namespace Causeway'):causeway_lib.index('// Owned by one district')]+'}\n'
crossrail_lib=(root/'Crossrail.h').read_text('utf-8-sig')
adapter+=crossrail_lib[crossrail_lib.index('namespace Crossrail'):crossrail_lib.index('// Arena-owned effects')]+'}\n'
adapter+=(root/'UndertowRules.h').read_text('utf-8-sig').replace('#pragma once','').replace('#include "CoreMinimal.h"','')
adapter+=(root/'TempestRoutes.h').read_text('utf-8').replace('#pragma once','').replace('#include "CoreMinimal.h"','')
main=main.replace('if(yard.District>=FluxBreaklineDistrictCount)check','if(yard.District>=FluxBreaklineDistrictCount&&yard.District<FluxHighlineDistrictCount)check')
main=main.replace('else if(yard.District>=FluxLegacyDistrictCount)check(grand','else if(yard.District>=FluxLegacyDistrictCount&&yard.District<FluxBreaklineDistrictCount)check(grand')
main=main.replace('check(grand>=2,"missing new landmarks");','check(grand>=2,"missing new landmarks");')
main=main.replace('if(yard.District>=FluxLegacyDistrictCount){','if(yard.District>=FluxLegacyDistrictCount&&yard.District<FluxHighlineDistrictCount){')
main=main.replace('check(stairs>=4,','if(yard.District<36||yard.District>=40)check(stairs>=4,')
main=main.replace('  int n=0;', '''  if(Breakshore::Present(yard.District)||yard.Weatherworks.Ready()||yard.Belfries.Active()||yard.Service.Present()||yard.Basin.Present()||yard.Reach.Present()||yard.Polar.Id>=0||yard.RailPlan.Present()||yard.SkyPlan.Present()||yard.Cistern.Present()){
      if(yard.Service.Present())yard.Guideway();
      for(int start=0;start<5;start++){
       auto fork=TempestRoutes::Pick(yard.Sites,base+7919*s,start);
       if(!fork.Valid()||fork.Alternate<0||fork.Seconds<20.||fork.Seconds>105.){std::cerr<<"fork "<<s<<" "<<start<<"\\n";return 7;}
      }
  }
  int n=0;''')
main=main.replace('  check(flanks.size()==4,"objective flank coverage");','''  check(flanks.size()==4,"objective flank coverage");
  if(yard.Service.Present()){
   for(int i:{0,1}) for(int k=0;k<32;k++)for(int radius=0;radius<=390;radius+=65){
    auto at=RelayTransit::FLine::Station(i)+FRotator(0,k*11.25,0).Vector()*radius;
    check(nav.Walkable(at),"station inaccessible",at);
   }
   for(const auto& r:yard.Rects)if(r.Kind==2&&r.Half.X>1700){
    for(int x=-1890;x<=1890;x+=25)check(nav.Walkable(r.Center+FVector(x,0,0)),"warehouse through passage",r.Center);
    for(int y=-890;y<=890;y+=25)check(nav.Walkable(r.Center+FVector(0,y,0)),"warehouse cross passage",r.Center);
   }
   check(yard.District!=42||yard.Spans.Num()==4,"raised pier count");
   int prior=DistrictOf(base+7919*s,false,false,false,true);
   if(longreach||undertow||relayfall)check(prior<24,"changed prior expansion maps");
  }''')

# State machine smoke test. Preserve the shipped Advance/Move/Block/Stop
# implementations. Stub the engine, including render registration and audio.
adapter=adapter.replace(" static double DistSquared2D(FVector"," static double DistSquared(FVector a,FVector b){return (a-b).Size()*(a-b).Size();}\n static double DistSquared2D(FVector")
adapter+=r"""
struct UProceduralMeshComponent{
 bool Visible=false;double Yaw=0.;
 void SetVisibility(bool b){Visible=b;}
 void SetRelativeRotation(FRotator V){Yaw=V.Yaw;}
};
struct UMaterialInstanceDynamic{};
struct UInstancedStaticMeshComponent{};
template<typename T>struct TWeakObjectPtr{
 T* value=nullptr;
 TWeakObjectPtr(T* ptr=nullptr):value(ptr){}
 T* Get()const{return value;}
 T* operator->()const{return value;}
 bool IsValid()const{return value!=nullptr;}
 bool operator==(const TWeakObjectPtr& rhs)const{return value==rhs.value;}
};
template<typename T>struct TSet:TArray<T>{
 bool Contains(const T& x)const{return std::find(this->begin(),this->end(),x)!=this->end();}
};
struct FFluxRoomLoop{struct Blank{void Reset(){}} Voice;void Feed(){}};
struct UCharacterMovementComponent{
 bool Ground=true;
 float MaxWalkSpeed=660.f;
 bool IsMovingOnGround(){return Ground;}
};
namespace Wildhunt{constexpr int Sentry=29;}
bool IsValid(AActor* p){return p!=nullptr;}
struct FLinearColor{float R,G,B; FLinearColor(float r,float g,float b):R(r),G(g),B(b){}};
struct Hostile{
 AActor* Actor=nullptr;
 FVector Pos;float HP=100.f,Lift=0,Stun=0,Attack=0,Dash=1,Wind=1;int Type=0;
 bool Boss()const{return Type==5;}
 bool Flying()const{return Type==8;}
 FVector At(int z)const{return Pos+FVector(0,0,z);}
};
struct AField{
 std::vector<Hostile> Bots;
 FVector At;
 UCharacterMovementComponent Movement;
 FVector GetActorLocation(){return At;}
 UWorld* GetWorld(){return nullptr;}
 UCharacterMovementComponent* GetCharacterMovement(){return &Movement;}
 struct Controls{int Taps=0;void Feedback(AField&,float,float,bool){Taps++;}} LineOps;
 void Flare(FVector,FLinearColor,int,float,int){}
};
int cues[4]={};
void FluxWorldSound(UWorld*,int id,FVector,float,float){if(id<80||id>83)exit(32);cues[id-80]++;}
"""
machine=(root/'Undertow.h').read_text('utf-8-sig')
actions=(root/'Undertow.cpp').read_text('utf-8-sig')
adapter+=machine[machine.index('namespace Undertow'):machine.index('Undertow::FMachine* FluxTides')]
adapter+='\nnamespace Undertow{void FMachine::Animate(){}\n'+actions[actions.index('void FMachine::Advance'):]
adapter+=r"""
bool testTides(){
 using namespace Undertow;
 int count=0;
 for(int hz:{20,30,60,90,120,144})for(int id=0;id<8;id++)for(int yaw:{0,90,180,270}){
  std::fill(cues,cues+4,0);
  FMachine m;
  AField f;
  UProceduralMeshComponent props[4];
  for(int i=0;i<2;i++){
   m.Core[i]=&props[i];m.Rotor[i]=&props[2+i];
   props[i].Visible=props[2+i].Visible=!i;
  }
  m.Plan.Id=id;
  auto d=FRotator(0,yaw,0).Vector();
  m.Plan.Runs.Add({FVector(8000,-7000,0),d,2380.});
  const auto& run=m.Plan.Runs[0];
  f.At=run.At(0,0,98);
  auto target=f.At;
  f.Bots.resize(7);
  for(auto& bot:f.Bots){bot.Actor=&bot;bot.Pos=run.Center;}
  f.Bots[1].Type=5;f.Bots[2].Type=8;f.Bots[3].Type=Wildhunt::Sentry;
  f.Bots[4].Pos=run.At(0,174);f.Bots[5].Lift=100;f.Bots[6].HP=0;
  for(int tick=0;tick<18*hz;tick++){
   m.Advance(nullptr,1.f/hz);
   bool live=m.State==EPhase::Live;
   count++;
   f.Movement.MaxWalkSpeed=1060;
   f.Movement.Ground=true;
   f.At=target;
   m.Move(f,true,d);
   FVector hit;
   if(!m.Far||props[0].Visible||!props[3].Visible||std::abs(m.Angle-props[3].Yaw)>.001)return false;
   if(m.Riding!=live||std::abs(f.Movement.MaxWalkSpeed-(live?1060.*Boost:1060.))>.01)return false;
   if(m.Block(run.At(0,900,109),run.At(0,-900,109),hit)!=live)return false;
   if(live&&std::abs(run.Local(hit).Y-Spread)>.001)return false;
   if(m.Block(run.At(0,900,289),run.At(0,-900,289),hit))return false;
   if(live){
    if(f.Bots[0].Wind!=0||f.Bots[0].Dash!=0||f.Bots[0].Attack<1.f||f.Bots[0].Stun<.8f)return false;
    f.Movement.MaxWalkSpeed=1060;
    m.Move(f,true,d*(-1));if(m.Riding)return false;
    m.Move(f,false,d);if(m.Riding)return false;
    f.Movement.Ground=false;m.Move(f,true,d);if(m.Riding)return false;
    f.Movement.Ground=true;
    f.At=run.At(0,-175,98);m.Move(f,true,d);
    if(m.Riding||f.Movement.MaxWalkSpeed!=1060)return false;
   }
  }
  if(m.Catches!=2||m.Stuns!=2||f.LineOps.Taps!=2)return false;
  for(int c:cues)if(c!=2)return false;
  for(int i=1;i<7;i++)if(f.Bots[i].Stun!=0)return false;
  f.At={};m.Move(f,true,d);
  if(m.Far||props[1].Visible||!props[2].Visible)return false;
  m.Stop();if(!m.Struck.empty()||m.Riding)return false;
 }
 std::cout<<count<<" current updates, 20 to 144 Hz, dual cycle OK\n";return true;
}
"""
main=main.replace(' using namespace FluxArena;', ' using namespace FluxArena;\n if(!testTides())return 31;')

def survey_scratch():
    # Other probes reuse the adapter above without running this survey.
    project = root.parents[1].resolve()
    scratch = project / "Saved" / "Verification"
    if not scratch.resolve().is_relative_to(project):
        raise ValueError("Survey scratch must stay in the project")
    scratch.mkdir(parents=True, exist_ok=True)
    return scratch

with tempfile.TemporaryDirectory(dir=survey_scratch(),prefix="flux-geometry-") as directory:
    target = Path(directory)
    (target / "check.cpp").write_text(adapter + api + world + "\nnamespace Galleria{ void StationThresholds(void*,const FVector&,double,bool){} }\n" + (root/"BreadcrumbPath.h").read_text(encoding="utf-8-sig").replace("#pragma once","") + main, encoding="utf-8")
    if os.name == "nt":
        env = dict(os.environ)
        if not shutil.which("cl"):
            setup = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat"
            lines = subprocess.check_output(f'call "{setup}" >nul && set', shell=True, text=True, errors="replace")
            env.update((k.upper(),v) for k,v in (line.split("=",1) for line in lines.splitlines() if "=" in line and not line.startswith("=")))
        env.update(TEMP=str(target),TMP=str(target))
        compiler = shutil.which("cl", path=env.get("Path", env.get("PATH")))
        subprocess.run([compiler, "/nologo", "/std:c++20", "/O2", "/EHsc", "check.cpp"], cwd=target, env=env, check=True)
        program = target / "check.exe"
    else:
        subprocess.run(["c++", "-O2", "-std=c++20", "check.cpp", "-o", "check"], cwd=target, check=True)
        program = target / "check"
    if (stage/"Generate.py").exists():shutil.copy2(program,stage/"Survey.exe")
    if sys.argv[3:]==["all"]:
        for variant in ["current","pinned350","pinned192","pinned162","furnace","cistern","skyvault","railhead","whitecap","longreach","undertow","relayfall","drift","highline","breakline","legacy"]:
            print("Surveying",variant,flush=True)
            amount=(1296 if variant in ("pinned162","pinned192","pinned350") else 1200 if variant=="furnace" else 1104 if variant=="cistern" else 1024 if variant=="skyvault" else 832 if variant=="railhead" else 640 if variant=="whitecap" else 480) if variant!="current" and sys.argv[1:3]==["1296","757"] else int(sys.argv[1])
            subprocess.run([str(program), str(amount),sys.argv[2],variant], check=True, cwd=target)
    else:
        # The original 128-wave default cannot cover the 450-layout deck.
        args=sys.argv[1:] or ['1296','757','current']
        subprocess.run([str(program), *args], check=True, cwd=target)
