/* Native checks for placement recipes, without game state or actor construction.
   Run via python -B Rounds/OutlandsYardCheck.py from a source workspace. */
#include "../Source/Flux/OutlandsWaves.h"
#include "../Source/Flux/OutlandsYard.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>

namespace
{
using namespace Outland::Yard;
unsigned long long Checks=0;
void Need(bool Good,int Line)
{
    ++Checks;
    if(!Good){std::fprintf(stderr,"OutlandsYard FAIL line %d check %llu\n",Line,Checks);std::exit(3);}
}
#define REQUIRE(Expr) Need((Expr),__LINE__)

constexpr FBounds Rail{1800.,3210.,57.,209.,52.,57.,0};
constexpr FBounds Can{1830.,3400.,126.,228.,102.5,126.,0};
constexpr FBounds Facade{5210.,-7400.,252.,30.,481.,252.,1};
void Seating()
{
    REQUIRE(Socket(Rail)==ESeat::Empty);
    REQUIRE(Socket(Can)==ESeat::Freight);
    REQUIRE(Socket(Facade)==ESeat::Frieze);
    REQUIRE(Socket({0.,0.,180.,126.,126.,180.,0})==ESeat::Empty);
    REQUIRE(Socket({0.,0.,57.,209.,52.,57.,1})==ESeat::Empty);
    REQUIRE(Socket({0.,0.,481.,30.,481.,252.,1})==ESeat::Empty);
    REQUIRE(Socket({0.,0.,252.,30.,481.,252.,2})==ESeat::Empty);
    REQUIRE(Socket({0.,0.,252.,30.,481.,252.,3})==ESeat::Empty);
    REQUIRE(Socket({0.,0.,252.,30.,135.,252.,1})==ESeat::Empty);
    REQUIRE(Socket({0.,0.,267.,24.,738.5,267.,1})==ESeat::Empty); // tall inset panes
    REQUIRE(Socket({0.,0.,301.,341.5,25.,301.,1})==ESeat::Empty); // relay strip
    REQUIRE(Socket({0.,0.,336.,739.,36.,336.,1})==ESeat::Empty); // fountain
    REQUIRE(Socket({0.,0.,384.,765.,30.,384.,1})==ESeat::Empty); // painted columns
    REQUIRE(Socket({0.,0.,319.,258.5,24.,319.,1})==ESeat::Frieze);
    REQUIRE(Socket({0.,0.,126.,228.,102.5,126.,1})==ESeat::Empty);
    REQUIRE(Socket({0.,0.,126.,228.,102.5,86.,0})==ESeat::Empty);
    const auto P=Select(100,0,0,1,12,33);
    REQUIRE(!Footprint(Mount(P,Rail,1,0)));
    auto Stow=Mount(P,Can,7,1);
    REQUIRE(Footprint(Stow)&&Stow.Z==254.5);
    REQUIRE(std::abs(Stow.U())==1&&Stow.V()==0);
    auto Wall=Mount(P,Facade,9,0);
    REQUIRE(Footprint(Wall)&&Wall.Z>=219.&&Wall.Z<=238.);
    REQUIRE(Wall.U()==0&&std::abs(Wall.V())==1);
    REQUIRE(!AwayFromLane(Wall,Wall.X,Wall.Y,Wall.X,Wall.Y));
    REQUIRE(!AwayFromLane(Wall,Wall.X-1010,Wall.Y,Wall.X+1010,Wall.Y));
    REQUIRE(!AwayFromLane(Wall,Wall.X-330,Wall.Y,Wall.X-1180,Wall.Y));
    REQUIRE(AwayFromLane(Wall,Wall.X-1011,Wall.Y-511,Wall.X+1010,Wall.Y-511));
    REQUIRE(AwayFromLane(Wall,Wall.X+512,Wall.Y,Wall.X+1180,Wall.Y));
    REQUIRE(Intrudes(Wall,{Wall.XAt(34.,89.),Wall.YAt(34.,89.),63.,75.,74.,63.,0}));
    REQUIRE(Intrudes(Wall,{Wall.XAt(14.,187.),Wall.YAt(14.,187.),0.,964.,964.,0.,2}));
    REQUIRE(!Intrudes(Wall,{Wall.XAt(34.,-190.),Wall.YAt(34.,-190.),63.,75.,74.,63.,0}));
    REQUIRE(!Intrudes(Wall,{Wall.X,Wall.Y,0.,580.,731.,0.,3}));
    FAllocation Stock;
    REQUIRE(!Stock.Accept({}));
    REQUIRE(Stock.Accept(Stow)&&!Stock.Accept(Stow));
    REQUIRE(Stock.Accept(Wall)&&!Stock.Accept(Wall));
    Wall.X=-Wall.X;
    REQUIRE(!Stock.Accept(Wall)); // same source
    Wall.Source++;
    REQUIRE(Stock.Accept(Wall));
    Wall.Source++;Wall.Y+=1250.;
    REQUIRE(!Stock.Accept(Wall)); // too close
    Wall.X=0.;Wall.Y=0.;
    REQUIRE(!Stock.Accept(Wall)); // opening
    for(int I=0;I<MaxOffsets;++I)Stock.Accept(Edge(P,I));
    REQUIRE(Stock.Edges==EdgeLimit);
    REQUIRE(Stock.Total==Stock.Edges+Stock.Friezes+Stock.Containers);
}
void Recipes()
{
    int Calls=0;
    std::set<uint32_t> Distinct;
    std::set<int> Colours,Columns,Rows;
    int East=0,West=0;
    constexpr uint32_t Seeds[]={1u,757u,901u,75001u,4294967295u};
    constexpr int Cycles[]={0,1,2,3,4,5,6,7,8,9,81,404,9998,9999};
    for(uint32_t Campaign:Seeds)for(int Slot=0;Slot<10;++Slot)
    for(int Reach=0;Reach<2;++Reach)for(int Cycle:Cycles)
    {
        const int Index=Outland::Reaches::Rotate(Cycle,Reach);
        Outland::FShoreMap World(Campaign,Index);
        for(int Site=0;Site<50;++Site)
        {
            const int Chart=World.Draw(Outland::Reaches::Tile(Site,Reach),Index);
            const auto Layout=Outland::Layout(Campaign,Chart);
            const FPlan A=Select(Campaign,Slot,Cycle,Reach,Site,Layout);
            const FPlan B=Select(Campaign,Slot,Cycle,Reach,Site,Layout);
            ++Calls;
            Distinct.insert(A.Seed);
            Colours.insert(A.Shade);Rows.insert(A.Row);Columns.insert(A.Berth);
            East+=A.Sign>0;West+=A.Sign<0;
            REQUIRE(A.Seed==B.Seed&&A.QuayX==B.QuayX&&A.QuayY==B.QuayY);
            REQUIRE(A.Seed!=Select(Campaign^151u,Slot,Cycle,Reach,Site,Layout).Seed);
            REQUIRE(A.Seed!=Select(Campaign,(Slot+1)%10,Cycle,Reach,Site,Layout).Seed);
            REQUIRE(A.Seed!=Select(Campaign,Slot,(Cycle+1)%10000,Reach,Site,Layout).Seed);
            REQUIRE(A.Seed!=Select(Campaign,Slot,Cycle,1-Reach,Site,Layout).Seed);
            REQUIRE(A.Seed!=Select(Campaign,Slot,Cycle,Reach,(Site+1)%50,Layout).Seed);
            REQUIRE(A.Seed!=Select(Campaign,Slot,Cycle,Reach,Site,Layout^1u).Seed);
            REQUIRE(A.Berth+5*A.Row==Site&&A.Shade>=0&&A.Shade<5);
            // Entire footprint outside the cable line x=10710 and the
            // reserved north landmark strip ending at |y|=6440.
            REQUIRE(A.QuayX-680>10710&&std::abs(A.QuayY)-960>6440);
            REQUIRE(A.QuayX+680<12500&&std::abs(A.QuayY)+960<9110);
            const auto Left=Mount(A,Facade,8,0),Right=Mount(A,Facade,8,1);
            REQUIRE(std::abs(Left.X-Facade.X)==Facade.W);
            REQUIRE(std::abs(Right.X-Facade.X)==Facade.W);
            REQUIRE(Left.V()==-Right.V()&&Left.Key!=Right.Key);
            REQUIRE(std::abs(Left.Y-Facade.Y)+116.<Facade.D);
            REQUIRE(std::abs(Right.Y-Facade.Y)+116.<Facade.D);
            const auto Return=Mount(A,{3456.,0.,319.,258.5,24.,319.,1},33,0);
            REQUIRE(std::abs(Return.X-3456.)+116.<258.5-87.);
            FAllocation Allocation;
            for(int I=0;I<MaxOffsets;++I)
            {
                auto Point=Edge(A,I);
                REQUIRE(Footprint(Point));
                REQUIRE(std::abs(Point.Out(0.,0.))>=10287.);
                REQUIRE(Point.Out(0.,0.)+46.<10410.);
                REQUIRE(std::abs(Point.Along(0.,0.))>=3540.);
                REQUIRE(std::abs(Point.Along(0.,0.))<=8970.);
                REQUIRE(Point.Out(0.,0.)>Point.WalkOut());
                REQUIRE(Point.Key==Edge(B,I).Key);
                if(I==0)
                {
                    REQUIRE(Allocation.Accept(Point));
                    REQUIRE(!Allocation.Accept(Point));
                }
                else Allocation.Accept(Point);
            }
            REQUIRE(Allocation.Edges==EdgeLimit&&Allocation.Total==EdgeLimit);
        }
    }
    REQUIRE(Colours.size()==5&&Columns.size()==5&&Rows.size()==10);
    REQUIRE(East>Calls*.45&&West>Calls*.45&&East+West==Calls);
    REQUIRE(int(Distinct.size())>Calls-16);
    std::printf("OutlandsYard PASS %llu checks, %d chart recipes, %zu distinct stream seeds, "
                "%d east / %d west quays, both reaches and all ten slots.\n",
                Checks,Calls,Distinct.size(),East,West);
}
}
int main(){Seating();Recipes();}
