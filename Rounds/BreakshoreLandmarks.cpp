// Read the same local authored triangles and run the same builder that ships.
// All generated witnesses stay in Saved/Release14/Landmarks.
#include "BreakshoreLandmarkArt.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <set>
#include <string>
#include <tuple>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#endif

namespace Study
{
namespace B=BreakshoreLandmarks;
using B::FPoint;
using B::FFace;
static unsigned long long Checks=0;
static int District=-1;
static std::vector<FFace> Shapes[B::Sources];
static void Check(bool OK,const char* What)
{
    ++Checks;
    if(!OK){
        std::fprintf(stderr,"Landmarks FAIL %s district=%d check=%llu\n",What,District,Checks);
        std::exit(1);
    }
}
static void Read(const std::string& Root,int Key)
{
    const auto& Item=B::Library[Key];
    auto& Faces=Shapes[Key];
    std::ifstream File(Root+"/"+Item.Key+".tri");
    Check(bool(File),Item.Key);
    Faces.reserve(Item.Faces);
    B::FBoxFit Box;
    int R,G,H;
    while(File>>R>>G>>H){
        Check(R>=0&&R<256&&G>=0&&G<256&&H>=0&&H<256,"authored sRGB");
        FFace Face{};
        Face.Pigment={std::uint8_t(R),std::uint8_t(G),std::uint8_t(H),0};
        for(auto* P:{&Face.A,&Face.B,&Face.C}){
            Check(bool(File>>P->X>>P->Y>>P->Z),Item.Key);
            Box.Include(*P);
        }
        Faces.push_back(Face);
    }
    Check(Box.Usable()&&File.eof()&&int(Faces.size())==Item.Faces,Item.Key);
    for(auto& Face:Faces){
        Face.A=Box.Fit(Face.A);Face.B=Box.Fit(Face.B);Face.C=Box.Fit(Face.C);
    }
}

// An orthographic inspection of every family and each sign from the play
// side. Flat face lighting and a depth buffer make reversals visible without UE.
struct FSheet
{
    static constexpr int W=1600,H=1120;
    std::vector<unsigned> Pixels;
    std::vector<double> Z;
    FSheet():Pixels(W*H,0xffc0ccdd),Z(W*H,1.e6)
    {
        for(int I=0;I<W*H;++I)if((I%400)<3||(I/W<960?I/W%320<3:I/W<963))Pixels[I]=0xff0b1834;
    }
    void Draw(int Family,int Group,const B::FPlan& Plan,const FFace& Face)
    {
        const int Column=Group?Group-1:Family%4;
        const double L=Column*400.+200.,Floor=Group?1290.:320.*(Family/4+1)-13.;
        const double Scale=Group?.30:.106;
        const auto Project=[&](FPoint P){
            if(Group)P=P.Turn(1-Group);
            else{P=P-FPoint{B::NorthX,Plan.Offset,0.};P={.966*P.X-.259*P.Y,.259*P.X+.966*P.Y,P.Z};}
            return FPoint{L+P.Y*Scale,Floor-P.Z*Scale,P.X};
        };
        auto A=Project(Face.A),B1=Project(Face.B),C=Project(Face.C);
        const auto U=B1-A,V=C-A;
        const double Area=U.X*V.Y-U.Y*V.X;
        if(Area>=-1.e-9)return;
        const auto Normal=(Face.C-Face.A).Cross(Face.B-Face.A).Unit().Turn(Group?1-Group:0);
        const double Light=.70+.37*Normal.Dot(FPoint{-.72,-.23,.61})+Face.Pigment.Glow*.005;
        const auto Tone=[&](int Value){return unsigned(std::clamp(int(std::round(Value*Light)),0,255));};
        const auto RGB=0xff000000u|(Tone(Face.Pigment.R)<<16)|(Tone(Face.Pigment.G)<<8)|Tone(Face.Pigment.B);
        const int X0=std::max(0,int(std::min({A.X,B1.X,C.X}))),X1=std::min(W-1,int(std::max({A.X,B1.X,C.X})));
        const int Y0=std::max(0,int(std::min({A.Y,B1.Y,C.Y}))),Y1=std::min(H-1,int(std::max({A.Y,B1.Y,C.Y})));
        for(int Y=Y0;Y<=Y1;++Y)for(int X=X0;X<=X1;++X){
            const double DX=X+.5-A.X,DY=Y+.5-A.Y;
            const double S=(DX*V.Y-DY*V.X)/Area,T=(U.X*DY-U.Y*DX)/Area;
            if(S<0.||T<0.||S+T>1.)continue;
            const int Index=Y*W+X;
            const double Depth=A.Z+S*U.Z+T*V.Z;
            if(Depth<Z[Index]){Z[Index]=Depth;Pixels[Index]=RGB;}
        }
    }
    void Save(bool Sparse)
    {
        for(int J=0;J<16;++J){
            const int Left=(J%4)*400,Top=(J/4)*320;
            int Visible=0;
            for(int X=Left;X<Left+400;++X)for(int Y=Top;Y<std::min(H,Top+320);++Y)Visible+=Z[Y*W+X]<1.e5;
            Check(Visible>9000,"solid front silhouette");
        }
#ifdef _WIN32
        Gdiplus::GdiplusStartupInput Options;
        ULONG_PTR Session=0;
        Check(Gdiplus::GdiplusStartup(&Session,&Options,nullptr)==Gdiplus::Ok,"open review sheet");
        {
            Gdiplus::Bitmap Page(W,H,W*4,PixelFormat32bppARGB,reinterpret_cast<BYTE*>(Pixels.data()));
            const CLSID PngCodec={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
            Check(Page.Save(Sparse?L"Sparse.png":L"Full.png",&PngCodec,nullptr)==Gdiplus::Ok,"write inspection sheet");
        }
        Gdiplus::GdiplusShutdown(Session);
#else
        (void)Sparse;
#endif
    }
};
struct FProbe
{
    B::FPlan Plan;
    FSheet* Sheet=nullptr;
    int Total=0,Models=0,Walls[5]{};
    unsigned Used=0;
    B::FBoxFit Bounding;
    template<class TUse> bool Original(int Key,TUse Use)
    {
        Check(Key>=0&&Key<B::Sources,"source index");
        ++Models;Used|=1u<<Key;
        for(const auto& F:Shapes[Key])Use(F);
        return true;
    }
    void Face(int Part,const FFace& F)
    {
        Check(Part>=0&&Part<=4,"main or direction group");
        Check(B::Within(Part,F.A)&&B::Within(Part,F.B)&&B::Within(Part,F.C),"envelope");
        const auto N=(F.C-F.A).Cross(F.B-F.A);
        Check(N.Dot(N)>1.e-14&&std::isfinite(N.Dot(N)),"finite positive triangle area");
        ++Walls[Part];++Total;
        if(!Part)for(const auto P:{F.A,F.B,F.C})Bounding.Include(P);
        if(Sheet&&(!Part||!Plan.Kind))Sheet->Draw(Plan.Kind,Part,Plan,F);
    }
};
static void Study(const std::string& Root)
{
    for(int I=0;I<B::Sources;++I)Read(Root,I);
    for(int D=-1;D<=450;++D)for(int Weather=-1;Weather<=4;++Weather)for(int Coast=0;Coast<4;++Coast)
        for(bool Classic:{false,true}){
            const bool Want=D>=0&&D<350&&Weather>=0&&Weather<=2&&!Coast&&!Classic;
            Check(Want==B::Enabled(D,Coast,Weather,Classic),"scope and opt out");
        }
    std::ofstream Report("Landmarks.csv");
    Report<<"district,climate,sparse,family,site_y,half_width,cornice,ribs,models,tower,plates,total,height\n";
    unsigned Library=0;
    int Peaks[2]{},Counts=0;
    for(int Tier=0;Tier<2;++Tier){
        FSheet Overview;
        unsigned Captured=0;
        for(int Zone=0;Zone<4;++Zone){
            std::set<std::tuple<double,double,double,int>> Unique;
            for(District=0;District<B::Coverage;++District){
                const auto Job=B::Design(District,Zone,Tier!=0);
                const auto Other=B::Design(District,(Zone+1)%4,!Tier);
                Check(Job.District==District&&Job.Kind>=0&&Job.Kind<B::Families&&Job.Paint>=0&&Job.Paint<8,"plan");
                Check(Job.Kind==Other.Kind&&Job.Offset==Other.Offset&&Job.Half==Other.Half&&Job.Ribs==Other.Ribs&&
                    Job.Rise==Other.Rise,"repeatable by climate and detail");
                Check(Unique.emplace(Job.Offset,Job.Half,Job.Rise,Job.Ribs).second,"individual architecture");
                FProbe Probe{};Probe.Plan=Job;
                if(!(Captured&(1u<<Job.Kind))){Probe.Sheet=&Overview;Captured|=1u<<Job.Kind;}
                B::TWorkshop<FProbe> Work(Probe,Job);
                Check(Work.Build(),"landmark build");
                Check(Probe.Total>600&&Probe.Total<=Job.Budget(),"triangle budget");
                Check(Probe.Used&(1u<<B::Primary(Job.Kind)),"authored local feature");
                for(int J=1;J<=4;++J)Check(Probe.Walls[J]>=54&&Probe.Walls[J]<160,"crown detail");
                Check(Probe.Bounding.Low.Z==0.&&Probe.Bounding.High.Z>=1800.,"rests on ground and clears skyline");
                Library|=Probe.Used;
                Peaks[Tier]=std::max(Peaks[Tier],Probe.Total);++Counts;
                Report<<District<<','<<Zone<<','<<Tier<<','<<Job.Kind<<','<<Job.Offset<<','<<Job.Half<<','<<Job.Rise
                    <<','<<Job.Ribs<<','<<Probe.Models<<','<<Probe.Walls[0]<<','<<(Probe.Total-Probe.Walls[0])<<','
                    <<Probe.Total<<','<<Probe.Bounding.High.Z<<'\n';
            }
        }
        Check(Captured==4095u,"every silhouette");Overview.Save(Tier!=0);
    }
    Check(Library==((1u<<B::Sources)-1u)&&Counts==2800&&Report.good(),"all source objects used");
    std::printf("Landmarks PASS districts=%d climates=4 tiers=2 builds=%d silhouettes=12 sources=%d sections=2 full=%d sparse=%d checks=%llu\n",
        B::Coverage,Counts,B::Sources,Peaks[0],Peaks[1],Checks);
}
}
int main(int argc,char** argv)
{
    if(argc!=2)return 2;
    Study::Study(argv[1]);
    return 0;
}
