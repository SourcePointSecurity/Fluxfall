#include "AirworksLayout.h"
#include "ConcourseLayout.h"
#include "AirworksSavedAnchors.inl"
#include <vector>
#include <cassert>
#include <algorithm>
#include <cstdio>
#include <cmath>

#include <cstdlib>
#undef assert
#define assert(ProbeCondition) do {if(!(ProbeCondition)){std::fprintf(stderr,"FAIL %s:%d %s\n",__FILE__,__LINE__,#ProbeCondition);std::exit(3);}}while(false)
using namespace Airworks;
using int32=int;
#define UE_ARRAY_COUNT(a) int(sizeof(a)/sizeof((a)[0]))
struct FStamp {int Module,Face;double X,Y,Z,Width,Height,Depth;bool Inside,Roof;};
struct FRange {const FStamp* Data;int Count;};
#include "GalleriaSites.inl"
struct FThreshold {double NX,NY,Depth,Offset,Radius,HalfWall;bool Return;};
struct FGateRange { int First,Count; };
#include "BreadcrumbSites.inl"
struct Vec {double X,Y,Z;};
struct FRotator
{
 double P,Y,R;
 FRotator(double p=0.,double y=0.,double r=0.):P(p*.017453292519943295),Y(y*.017453292519943295),R(r*.017453292519943295){}
};
enum {Carbon,Steel,Deck,Hull,Enamel,Stripe,Panel,Bark,Leaf,Frond,Beacon,Lamp,Mist,Dust,Inlay,Lumen,Exterior=5,AccentPaint=14,Face=3,Surface=1,Skin=2,Solid=16,Round=32,Detail=64,Distant=128,BlindA=256,BlindB=512,Shuttle=1024};
using Stock=std::vector<FStock>;
static FILE* Stamps=nullptr;
static FILE* Panels=nullptr;
// This fixture contains several hundred literal transforms. Avoid running
// the optimiser over the extracted static tables themselves.
#ifdef _MSC_VER
#pragma optimize("",off)
#endif
Stock WallField(const FZone& Building,int Style)
{
 Stock B;
 int Shell=Building.Shell;
 double H=Building.Height,Ceiling=H;
 const bool Late=Shell>=11,Air=Shell>=13;
 const FHall Hall=Halls[Late?Shell-11:0];
 const bool Rail=H>680,Office=H==527,Clinic=H==436,Main=Late?H>700.:H>860.;
 const int R=Building.Trade;
 const int Design=Style%4,Variant=Style%2;
 const double W=Late?Hall.W:Main?3736.:2720.,D=Late?Hall.D:Main?1730.:753.;
 const double Bay=Air?W*.56:Late?(Main?2160.:1550.):Main?2350.:1540.;
 const double Mouth=246.;
 const auto Shape=[&](Vec P,Vec Q,int T,FRotator A={}){
     const double c=cos(A.Y),s=sin(A.Y),p=cos(A.P),b=sin(A.P),r=cos(A.R),d=sin(A.R);
     const auto Span=[Q](double x,double y,double z){return (std::abs(x*Q.X)+std::abs(y*Q.Y)+std::abs(z*Q.Z))*.5;};
     B.push_back({P.X,P.Y,P.Z,Span(p*c,d*b*c-r*s,-(r*b*c+d*s)),Span(p*s,d*b*s+r*c,c*d-r*b*s),Span(b,-d*p,r*p),
                  (T&Solid)&&!(T&Round)&&A.Y==0&&A.P==0&&A.R==0});
     if(Stamps)std::fprintf(Stamps,"%d,%d,%d,%g,%g,%g,%g,%g,%g,%g,%g,%g\n",Shell,Style,T,P.X,P.Y,P.Z,Q.X,Q.Y,Q.Z,A.P,A.Y,A.R);
 };
 const auto Wall=[&](double x,double y,double w,double h,double lo,double hi,int t){
     Shape({x,y,(lo+hi)*.5},{w,h,hi-lo},t|Solid);
 };
 const auto DisplayKit=[](Vec,double=0.,double=1.){};
 const auto SkyCounter=[&](Vec P,double Width,bool,int){Shape({P.X,P.Y,140},{Width+90,477,280},Steel|Solid);};
 switch(Air?13:Late?11:std::min(Shell,8))
 {
#include "Walls.inl"
 }
 return B;
}
#ifdef _MSC_VER
#pragma optimize("",on)
#endif
bool IsClear(const FSurvey& S,const FZone& Z)
{
 const auto Stamp=[&](int Dir,double x,double y,double z,double w,double h){
    const int dx[]={1,0,-1,0},dy[]={0,1,0,-1};
    FStock box{x+dx[Dir]*8.,y+dy[Dir]*8.,z+h*.5,
               dx[Dir]?9.:w*.5,dy[Dir]?9.:w*.5,h*.5,false};
    return Test(S,box)!=ECheck::Obstacle;
 };
 if(Z.Shell>=11)
 {
    const FHall Hall=Halls[Z.Shell-11];
    if(std::abs(S.Y)-S.HalfWidth()<356.)return false;
    if(S.Exterior&&Hall.D>1250.)
    {
        const double Facade=Z.Shell>=13?Hall.D*.65:1050.;
        if(std::abs(std::abs(S.Y)-Facade)<S.HalfWidth()+325.)return false;
    }
    bool Clear=true;
    if(Z.Shell<=12)
        FluxConcourse::Hall((Z.District-80)%6,Z.Shell==11,[&](const FluxConcourse::FMount& U,bool){
            Clear&=Stamp(U.Face,U.X,U.Y,U.Z,U.W,U.H);
        });
    return Clear;
 }
 // UTextRender surfaces in Building, SideRoom, Hall, Atrium,
 // DriftStation are not boxes. Test conservative line boxes here.
 const double SignY[]={0.,280.,0.,0.,0.},SignZ[]={383.,365.,478.,413.,476.};
 const double HalfLine[]={327.,376.,479.,449.,493.};
 if(S.Exterior&&S.NX&&Z.Shell<=4&&
    std::abs(S.Z-SignZ[Z.Shell])<S.HalfHeight()+55.&&
    std::abs(S.Y-S.NX*SignY[Z.Shell])<S.HalfWidth()+HalfLine[Z.Shell])return false;
 for(int Side:{-1,1})
 {
    const auto& P=Points[Z.Shell];
    const FStock Locker{Side*P.X,Side*P.Y,88.,P.Angle==0.?50.:120.,P.Angle==0.?120.:50.,88.,false};
    if(Test(S,Locker)==ECheck::Obstacle)return false;
 }
 const auto& Set=Ranges[Z.Shell];
 for(int k=0;k<Set.Count;++k)
 {
    const auto& P=Set.Data[k];
    if(!Stamp(P.Face,P.X,P.Y,P.Z+(P.Roof?Z.Height:0),P.Width,P.Height))return false;
    // Under the larger trade desk is a matching air return.
    if(Z.Shell!=0&&P.Module==3&&!Stamp(P.Face,P.X,P.Y,13.,P.Width*.93,82.))return false;
 }
 bool Ok=true;
 FluxConcourse::Inside(Z.Shell,[&](const FluxConcourse::FMount& U){
    Ok&=Stamp(U.Face,U.X,U.Y,U.Z,U.W,U.H);
 });
 if(!Ok)return false;
 const auto& Gate=Bounds[Z.Shell];
 for(int k=0;k<Gate.Count;++k)
 {
    const auto& G=Gates[Gate.First+k];
    if(G.NX*S.NX+G.NY*S.NY==0)continue;
    const double axial=S.X*G.NX+S.Y*G.NY;
    const double along=G.NX?S.Y:S.X;
    if(std::abs(axial-G.Depth)>G.HalfWall+3.)continue;
    if(std::abs(along-G.Offset)<G.Radius+S.HalfWidth()+19.&&S.Z-S.HalfHeight()<350.)return false;
 }
 return true;
}
#include "AirworksKinetics.inl"
#include "AirworksReadback.inl"
int main(int argc,char**)
{
 const bool Strict=argc>1;
 int count=0,bad=0,failed=0;
 int Coverage[10][6]={};
 Stamps=fopen("AirworksStock.csv","w");
 Panels=fopen("AirworksPlacements.csv","w");
 assert(Stamps&&Panels);
 for(int i=0;i<10;++i)
 {
    const int Variants[]={3,1,2,8,4,4,8,12,16,16};
    for(int j=0;j<Variants[i];++j)
    {
       const double Height[]={(j==0?527.:j==1?436.:471.),504.,j?717.:638.,534.+54.*(j%3),j==2?883.:j==1?789.:687.,
          j==1?693.:j==2?546.:602.,(j%2?1036.:768.)+(j/2)*43.,1208.+47.*(j/4)+32.*(j%4),923.+76.*(j/4)+34.*(j%4),698.};
       const int Plans[]={0,0,0,24,36,40,44,52,64,64};
       FZone V{i,1,Plans[i]+j,2,0,Height[i]};
       auto original=WallField(V,j);
       for(int ord=0;ord<2;++ord)
       {
          auto stock=original;
          V.Ordinal=ord;
          for(int pass=0;pass<6;++pass)
          {
              const bool Found=Choose(V,pass,[&](const FSurvey& R){
                if(!Supported(R,stock))return false;
                if(!IsClear(R,V))
                {
                    std::printf("overlap %d/%d pass %d (%g,%g,%g)\n",i,j,pass,R.X,R.Y,R.Z);
                    ++bad;
                    return false;
                }
                ++count;
                assert(R.Depth()*15.51<=15.51&&R.Size>.33&&R.Size<1.8);
                assert(R.Exterior==(pass<4&&pass%2!=0));
                const double HW=R.HalfWidth();
                assert(std::abs(R.BaseX()-R.X)<=HW&&std::abs(R.BaseY()-R.Y)<=HW);
                const FStock B{R.X+R.NX*7.75,R.Y+R.NY*7.75,R.Z,R.NX?7.75:HW,R.NY?7.75:HW,R.HalfHeight(),false};
                assert(Test(R,B)==ECheck::Obstacle);
                stock.push_back(B);
                std::fprintf(Panels,"%d,%d,%d,%d,%d,%g,%g,%g,%d,%d,%g,%g,%d\n",i,j,ord,pass,int(R.Bank),R.BaseX(),R.BaseY(),R.Z,R.NX,R.NY,R.Size,R.Depth(),int(R.Long));
                return true;
              });
              Coverage[i][pass]+=Found;
              if(!Found&&pass<2)++failed;
          }
       }
    }
    std::printf("Shell %2d out of %2d, seated %2d %2d %2d %2d %2d %2d\n",i,Variants[i]*2,Coverage[i][0],Coverage[i][1],Coverage[i][2],Coverage[i][3],Coverage[i][4],Coverage[i][5]);
 }
 int Later=0;
 for(int Shell=11;Shell<=17;++Shell)
 {
    const bool Sky=Shell>=13;
    auto Q=Halls[Shell-11];
    int Accepted=0;
    for(int J=0;J<24;++J)for(int V=0;V<2;++V)
    {
        const int Id=J+(Sky?104:80);
        FRoom R{};
        assert(!Discover(Id,1,1,0,0,0,Q.W,Q.D+1,R));
        assert(!Discover(144,1,1,0,0,0,Q.W,Q.D,R));
        assert(Discover(Id,1,V,0,0,0,V?Q.D:Q.W,V?Q.W:Q.D,R));
        assert(R.Place.Shell==Shell&&R.Sin==V&&R.Cos==1-V);
        auto StockRows=WallField(R.Place,J%6);
        for(int P=0;P<(Big(Shell)?4:2);++P)
        {
            bool Found=Choose(R.Place,P,[&](const FSurvey& S){
                Negative(S);
                if(!IsClear(S,R.Place)){++bad;return false;}
                if(!Supported(S,StockRows))return false;
                StockRows.push_back(Reserved(S));
                return true;
            });
            if(!Found)++failed;else ++Accepted;
        }
    }
    Later+=Accepted;
    std::printf("Hall %2d x 48 ordinary/rotated, seats %d\n",Shell,Accepted);
 }
 fclose(Stamps);fclose(Panels);
 std::printf("Fitted %d, empty primary slots %d, clearance flags %d\n",count+Later,failed,bad);
 if(Strict){assert(!bad&&!failed);assert(count==520&&Later==1056);}
 Stamps=Panels=nullptr;
 ClockTest();BuildingTest();Readback::Check();
}
