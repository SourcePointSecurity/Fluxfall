// Rounds/BreakshoreBanks.py inserts the actual procedural builder, impulse,
// wind update and bank selection condition. Only engine services are stubbed.
#define UE_BUILD_SHIPPING 1
#include "BreakshorePlans.h"
#include "BreakshoreBankRules.h"
#include "OutlandsCoast.h"
#include "LifelineDeck.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace
{
constexpr double UE_DOUBLE_PI=3.14159265358979323846;
using int32=int;
using uint8=unsigned char;
struct FVector
{
    double X,Y,Z;
    constexpr FVector(double x=0.,double y=0.,double z=0.):X(x),Y(y),Z(z){}
    constexpr FVector operator+(FVector V)const{return {X+V.X,Y+V.Y,Z+V.Z};}
    constexpr FVector operator-(FVector V)const{return {X-V.X,Y-V.Y,Z-V.Z};}
    constexpr FVector operator*(double A)const{return {X*A,Y*A,Z*A};}
    constexpr double SizeSquared2D()const{return X*X+Y*Y;}
    constexpr double SizeSquared()const{return SizeSquared2D()+Z*Z;}
    double Size2D()const{return std::sqrt(SizeSquared2D());}
    bool IsNearlyZero()const{return SizeSquared()<1.e-8;}
    FVector GetSafeNormal()const{return IsNearlyZero()?FVector():*this*(1./std::sqrt(SizeSquared()));}
    FVector GetSafeNormal2D()const{return FVector(X,Y,0).GetSafeNormal();}
    static double DistSquared2D(FVector A,FVector B){return (A-B).SizeSquared2D();}
    static const FVector UpVector,ZeroVector;
};
const FVector FVector::UpVector{0,0,1},FVector::ZeroVector{};
struct FVector2D
{
    double X,Y;
    FVector2D(double x,double y):X(x),Y(y){}
};
struct FColor {uint8 R,G,B,A;};
struct FLinearColor
{
    FColor Color;
    static FLinearColor FromSRGBColor(FColor Value){return {Value};}
    FColor ToFColor(bool)const{return Color;}
};
struct FMath
{
    static double Cos(double T){return std::cos(T);}
    static double Sin(double T){return std::sin(T);}
    static double Sqrt(double V){return std::sqrt(V);}
    static double Abs(double V){return std::abs(V);}
    static FVector Lerp(FVector A,FVector B,double T){return A+(B-A)*T;}
};
template<typename T>struct TArray:std::vector<T>
{
    int Num()const{return int(this->size());}
    int Add(T V){this->push_back(V);return Num()-1;}
    template<typename...A>void Emplace(A... Input){this->emplace_back(Input...);}
    void Reserve(int Space){this->reserve(Space);}
    void Append(std::initializer_list<T> Values){this->insert(this->end(),Values.begin(),Values.end());}
};
struct UProceduralMeshComponent
{
    int Uploads=0;
    bool IsRegistered()const{return true;}
    void UpdateMeshSection(int,const TArray<FVector>&,int,int,int,int){++Uploads;}
};
template<typename T>struct TWeakObjectPtr
{
    T* Ptr=nullptr;
    T* Get(){return Ptr;}
};
}
// FLORA SOURCE

namespace ShoreStudy
{
using namespace Breakshore;
using namespace Breakshore::Banks;
int Checks=0,District=-1;
void Check(bool OK,const char* Label,int Line)
{
    ++Checks;
    if(OK)return;
    std::fprintf(stderr,"Banks study FAIL district=%d line=%d %s\n",District,Line,Label);
    std::exit(1);
}
#define REQUIRE(TEST) Check(bool(TEST),#TEST,__LINE__)
struct FSummary
{
    int Maps=0,Channels=0,Roots=0,Vertices=0,Faces=0,Peak=0,PeakFaces=0,Cycles=0;
    double Height=0.,Dry=999.,Radius=0.,Rise=1.e9,Footprint=0.,Flutter=1.e9,Nod=1.e9;
    double BaseSum=0.,OriginalSum=0.;
};
double TwiceArea(FVector A,FVector B,FVector C)
{
    const auto U=B-A,V=C-A;
    const FVector N(U.Y*V.Z-U.Z*V.Y,U.Z*V.X-U.X*V.Z,U.X*V.Y-U.Y*V.X);
    return std::sqrt(N.SizeSquared());
}

// Sample both sides of the offshore deck in local coordinates. Each new
// cylinder must touch an earlier cylinder or bridge the top of a slat.
void Moorings()
{
    constexpr int Hull=1,Panel=2,Enamel=3,Stripe=4,Steel=5,Round=32;
    struct FPart {FVector P,Size;int Style;};
    for(int S:{-1,1}){
        std::vector<FPart> Deck;
        int Rings=0;
        auto Shape=[&](FVector P,FVector Size,int Style){
            if(Style&Round){
                REQUIRE(P.X==0.&&P.Y*S==853.&&Size.X==Size.Y&&Size.X>0.&&Size.Z>0.);
                const double Bottom=P.Z-Size.Z*.5;
                bool Seated=false;
                for(const auto& Under:Deck){
                    const double End=Under.P.Z+Under.Size.Z*.5;
                    const double GapX=std::max(0.,std::abs(P.X-Under.P.X)-Under.Size.X*.5);
                    const double GapY=std::max(0.,std::abs(P.Y-Under.P.Y)-Under.Size.Y*.5);
                    const bool Across=GapX*GapX+GapY*GapY<Size.X*Size.X*.25;
                    if(End>=Bottom&&End<P.Z+Size.Z*.5&&Across)Seated=true;
                }
                REQUIRE(Seated);
                if(!Rings)REQUIRE((Style&~Round)==Stripe&&Bottom<=0.&&Bottom>=-1.);
                ++Rings;
            }
            Deck.push_back({P,Size,Style});
        };
        /* OFFSHORE DRUMS */
        REQUIRE(Rings==5&&Deck.size()==21);
    }
}

void Plot(FSummary& All,int Water,int Seat,int Sign,int K,bool Sparse)
{
    FGarden G;
    UProceduralMeshComponent Mesh;
    G.Mesh.Ptr=&Mesh;G.Water=Water;G.Count=1;
    const auto Root=Place(District,Seat,Sign,K,Sparse);
    const auto Repeat=Place(District,Seat,Sign,K,Sparse);
    REQUIRE(Root.X==Repeat.X&&Root.Y==Repeat.Y&&Root.Seed==Repeat.Seed);
    const FVector Position(Root.X,Root.Y,Root.Ground);
    Flora::FBuilder Builder(G.Rest,G.Weight,Water,1);
    Builder.Row(Position,Root.Seed);
    G.Live=G.Rest;
    auto& V=G.Live;
    REQUIRE(V.Num()==VerticesPerPatch&&G.Weight.Num()==V.Num()&&
        Builder.Normals.Num()==V.Num()&&Builder.Ink.Num()==V.Num()&&Builder.UV.Num()==V.Num());
    REQUIRE(Builder.Tri.Num()==(Water==Offshore?118:122)*3);
    // The root crown occupies only a small lobed patch under the stems.
    // Measure its horizontal outline independently of the lighting pass.
    double BaseArea=0.,OriginalArea=0.;
    // The first version spaced six points by 60 degrees with a 0.76
    // compression along Y. Compare areas at identical seeds and densities.
    auto Original=[&](int J){return 23.+(Root.Seed+J*7)%9;};
    for(int J=0;J<6;++J){
        const auto A=V[1+J]-Position,B=V[1+(J+1)%6]-Position;
        const double SignedArea=.5*(A.X*B.Y-A.Y*B.X);
        REQUIRE(SignedArea>.001);
        REQUIRE(J%2?A.Size2D()<6.6:A.Size2D()>8.9&&A.Size2D()<17.1);
        BaseArea+=SignedArea;
        OriginalArea+=.5*.76*std::sin(UE_DOUBLE_PI/3.)*Original(J)*Original((J+1)%6);
    }
    REQUIRE(BaseArea<260.&&BaseArea<OriginalArea*.14);
    All.BaseSum+=BaseArea;All.OriginalSum+=OriginalArea;
    All.Footprint=std::max(All.Footprint,BaseArea);
    for(int I=0;I<V.Num();++I){
        const auto P=V[I];
        const double Flex=G.Weight[I];
        REQUIRE(Flex>=0.&&Flex<=1.&&Builder.Ink[I].A==5);
        REQUIRE(std::abs(Builder.Normals[I].SizeSquared()-1.)<1.e-6);
        // Test all wind directions and any simultaneous impact with a
        // conservative radial bound. |dBank/dX| <= .204+.2881+.5285.
        const double Radius=(P-Position).Size2D()+Flex*19.02;
        const double Gap=Sign*Root.Y-Bank(Water,Root.X,Seat)-Radius*std::sqrt(1.+1.021*1.021);
        REQUIRE(Radius<=MaxRadius&&Gap>=20.&&std::abs(Root.X)+Radius<Reach&&std::abs(Root.Y)+Radius<Reach);
        REQUIRE(P.Z<=MaxHeight&&P.Z-Root.Ground>=Flex*Flex*19.02*19.02*.016-1.e-6);
        All.Height=std::max(All.Height,P.Z);
        All.Radius=std::max(All.Radius,Radius);
        All.Dry=std::min(All.Dry,Gap);
    }
    for(int I=0;I<Builder.Tri.Num();I+=6){
        for(int J=0;J<3;++J){
            const int Vertex=Builder.Tri[I+J];
            REQUIRE(Vertex==Builder.Tri[I+5-J]&&Vertex>=0&&Vertex<V.Num());
        }
        REQUIRE(TwiceArea(V[Builder.Tri[I]],V[Builder.Tri[I+1]],V[Builder.Tri[I+2]])>.0001);
    }
    ++All.Roots;All.Vertices+=V.Num();All.Faces+=Builder.Tri.Num()/3;
    Flora::FPatch Row;
    Row.Root=G.Focus=Position;Row.WindAxis=FVector(.69,.48*Sign).GetSafeNormal2D();Row.Seed=Root.Seed;
    G.HasView=true;
    G.Rows.Add(Row);
    Wind(&G,0.);
    REQUIRE(Mesh.Uploads==1);
    auto Gust=[&](int Stop){
        const auto D=V[Stop-1]-G.Rest[Stop-1];
        return G.Weight[Stop-1]>0.?D*(1./G.Weight[Stop-1]):D;
    };
    for(int Arm=0;Arm<FanSize;++Arm){
        const auto U=Gust(LeafStart(Arm+1));
        const auto W=Gust(LeafStart((Arm+1)%FanSize+1));
        const double Offset=(U-W).Size2D();
        REQUIRE(Offset>1.17&&Offset<1.22&&U.Size2D()<=4.02);
        All.Flutter=std::min(All.Flutter,Offset);
    }
    const double Sway=(Gust(HeadStart(1))-Gust(HeadStart(2))).Size2D();
    if(Water==Offshore){
        REQUIRE(Sway==0.);
    }else{
        REQUIRE(Sway>1.93&&Sway<1.98);
        All.Nod=std::min(All.Nod,Sway);
    }
    const auto Pass=G.Focus+FVector(0.,11.,0.);
    G.Push(0,1,Pass-FVector(52.,0.,0.),Pass+FVector(5.,0.,0.),1480.,false,.09);
    G.Push(0,1,Position,Position,0.,true,.11);
    REQUIRE(G.Rows[0].Last==.09);
    Wind(&G,.211);
    REQUIRE(G.Rows[0].Strength>9.&&Mesh.Uploads==2);
    for(int J=0;J<2;++J){
        const int Slot=HeadStart(J);
        if(Water==Offshore){
            for(int I=Slot;I<HeadStart(J+1);++I)REQUIRE((V[I]-G.Rest[I]).IsNearlyZero());
        }else{
            const auto A=V[Slot+7]-V[Slot+5],B=G.Rest[Slot+7]-G.Rest[Slot+5];
            REQUIRE((A-B).IsNearlyZero()&&V[Slot+4].Z<V[Slot+5].Z&&V[Slot+5].Z<V[Slot+9].Z);
        }
    }
    for(int I=0;I<Builder.Tri.Num();I+=6)
        REQUIRE(TwiceArea(V[Builder.Tri[I]],V[Builder.Tri[I+1]],V[Builder.Tri[I+2]])>.0001);
    All.Rise=std::min(All.Rise,G.Rows[0].Strength);
    for(int J=0;J<V.Num();++J){
        const auto P=V[J];
        REQUIRE(P.Z>=Root.Ground-.001&&P.Z<=MaxHeight&&std::abs(P.X)<Reach&&std::abs(P.Y)<Reach);
        REQUIRE(Sign*P.Y>=Bank(Water,P.X,Seat)+20.);
        REQUIRE(G.Weight[J]||(P-G.Rest[J]).IsNearlyZero());
    }
    Wind(&G,1.);
    REQUIRE(G.Rows[0].Strength==0.);
    const FVector Wet(Root.X,Sign*(Bank(Water,Root.X,Seat)-10.),0.);
    G.Push(0,1,Wet,Wet,0.,true,1.);
    Wind(&G,1.119);
    REQUIRE(G.Rows[0].Strength>3.);
    G.Quiet=true;
    Wind(&G,1.22);
    Wind(&G,1.38);
    REQUIRE(Mesh.Uploads==5);
    for(int I=0;I<V.Num();++I)REQUIRE((V[I]-G.Rest[I]).IsNearlyZero());
    G.Quiet=false;
    G.Focus=Position+FVector(4100.,-115.);
    Wind(&G,1.48);
    REQUIRE(Mesh.Uploads==5);
    G.Focus=Position;
    for(int Hz:{12,15,20,24,30,45,60,72,90,120,144,240}){
        const int Before=Mesh.Uploads;
        const double T=2.+Hz*4.;
        G.Push(0,1,Wet,Wet,0.,true,T);
        double Peak=0.;
        for(int I=0;I<=Hz;++I){
            Wind(&G,T+double(I)/Hz);
            Peak=std::max(Peak,G.Rows[0].Strength);
        }
        REQUIRE(Peak>3.&&G.Rows[0].Strength==0.);
        REQUIRE(Mesh.Uploads-Before>=8&&Mesh.Uploads-Before<=16);
        ++All.Cycles;
    }
}

void Decks()
{
    // Campaign, Expedition and Swarm begin with the same physical deck.
    // The two longer routes each order coastal visits independently.
    int Draws=0,Coasts=0;
    for(unsigned Seed:{757u,1729u,9115u,36211u})for(int Loop=0;Loop<2;++Loop){
        int Seen[3][Count]{};
        for(int I=1;I<=Count;++I){
            const int Wave=Count*Loop+I;
            const int ID=Card(Seed+7919u*unsigned(Wave),Wave);
            REQUIRE(ID>=0&&ID<Count&&++Seen[0][ID]==1);
            ++Draws;
        }
        const int Base=Outland::Zones*Loop;
        const Outland::FShoreMap Map(Seed,Base);
        for(int R=Base;R<Base+Outland::Zones;++R)for(int Slot=0;Slot<Outland::Sites;++Slot){
            const int Wave=Map.Draw(Slot,R);
            const int ID=Card(Seed+7919u*unsigned(Wave),Wave);
            REQUIRE(ID>=0&&ID<Count&&++Seen[1][ID]==1);
            REQUIRE(Coast(ID)==Outland::Water(Slot,R));
            ++Draws;
        }
        namespace Route=LifelineOps::Road;
        for(int I=1;I<=Route::Stages;++I){
            const int Wave=Route::Stages*Loop+I;
            const auto Deal=Route::Draw(Seed,Wave);
            const int ID=Card(Deal.Layout,Deal.Selector);
            REQUIRE(ID==Deal.Area&&ID>=0&&ID<Count&&++Seen[2][ID]==1);
            REQUIRE(Coast(ID)==Route::Coast(ID)&&(Coast(ID)>0)==Route::Seaward(Wave));
            ++Draws;
        }
        for(int I=0;I<Count;++I)if(Coast(I)){
            for(int K=0;K<3;++K){REQUIRE(Seen[K][I]==1);++Coasts;}
        }
    }
    REQUIRE(Coasts==720&&Draws==8160);
    std::printf("Banks ordering policies=3 rotations=8 draws=%d coastal=%d\n",Draws,Coasts);
}
void Run(bool Sparse)
{
    FSummary All;
    int Channels[4]{};
    for(District=First;District<Count;++District){
        const int Water=Coast(District);
        if(!Water){REQUIRE(Density(Water,Sparse)==0);continue;}
        const auto& Plan=Atlas[District-First];
        const int N=Density(Water,Sparse);
        int Seat=0;
        const int Before=All.Faces;
        for(int Row=0;Row<9;++Row)for(int Col=0;Col<9;++Col){
            const char C=Plan.Lots[Row][Col];
            const int Lot=Row*9+Col;
            if(C!='>'&&C!='R'&&C!='-'&&C!='|')continue;
            if(!(/* BANK TEST */))continue;
            for(int Sign:{-1,1})for(int K=0;K<N;++K)Plot(All,Water,Seat,Sign,K,Sparse);
            ++Seat;
        }
        REQUIRE(Seat>0&&Seat*2*N*VerticesPerPatch<=MaxVertices);
        All.Peak=std::max(All.Peak,Seat*2*N*VerticesPerPatch);
        All.PeakFaces=std::max(All.PeakFaces,All.Faces-Before);
        Channels[Water]+=Seat;
        All.Channels+=Seat;
        ++All.Maps;
    }
    REQUIRE(All.Maps==30&&All.Channels==662&&Channels[1]==142&&Channels[2]==328&&Channels[3]==192);
    REQUIRE(All.Cycles==All.Roots*12);
    std::printf("Banks rootlets<=%.2fcm^2 normalised adjacent drift>=%.4fcm seed heads>=%.4fcm\n",
        All.Footprint,All.Flutter,All.Nod);
    std::printf("Banks base mean %.2fcm^2, prior %.2fcm^2, area reduced %.2f%%\n",
        All.BaseSum/All.Roots,All.OriginalSum/All.Roots,100.*(1.-All.BaseSum/All.OriginalSum));
    std::printf("Banks density=%s maps=%d channels=%d roots=%d vertices=%d triangles=%d peak=%d peakFaces=%d gap>=%.3fcm radius<=%.3fcm height=%.3fcm stride>=%.3fcm rates=%d\n",
        Sparse?"sparse":"full",All.Maps,All.Channels,All.Roots,All.Vertices,All.Faces,All.Peak,All.PeakFaces,
        All.Dry,All.Radius,All.Height,All.Rise,All.Cycles);
}
}
int main()
{
    ShoreStudy::Moorings();
    ShoreStudy::Decks();
    ShoreStudy::Run(false);
    ShoreStudy::Run(true);
    std::printf("Breakshore banks PASS checks=%d\n",ShoreStudy::Checks);
}
