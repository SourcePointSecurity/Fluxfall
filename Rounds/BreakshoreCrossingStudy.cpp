// Rounds/BreakshoreCrossing.py prepends the native geometry adapter.
#include "HighcourtRules.h"
#include "BreakshoreCrossing.h"
#include "BreakshorePostRules.h"
#include "BreadcrumbPath.h"
#include "BreakshorePostPath.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace Crossing
{
namespace H=Highcourt;
constexpr int Deck=Breakshore::Count;
struct FCounts
{
    int Districts=0,Sites=0,Chases=0,Stalls=0,Feet=0,Routes=0,Leave=0,Jog=0,Sprint=0,NoGap=0;
    int Courses[4]{},Tight=0,Raised=0,DirectFail=0,Turns=0;
    int Posts=0,Miss=0,Pins=0,Indirect=0,BadRoutes=0,Over=0,Late=0;
    double Farthest=0.;
    double Minimum=90.,MaxRadius=0.;
};
struct FOutlet {double X,Y,Radius;};
struct FPost {FVector Floor{};FVector Stand()const{return Floor-Floor.GetSafeNormal2D()*BreakshorePosts::StandOff;}};
bool StationSearch(FFluxNav& Nav,FVector Origin,const std::vector<FVector>& Reserved,FRandomStream& Deck,
                   const BreakshorePosts::FOrder& Order,FPost* Site)
{
    using namespace BreakshorePosts;
    // SEARCH STATIONS
    return true;
}
struct FScene
{
    int Seed,Wave,District;
    FFluxNav& Nav;
    FCounts& Count;

    void Posts(FluxArena::FYard& Yard)
    {
        const auto Survey=Yard.SurveyStops();
        Yard.BreakshoreRelays(Survey);
        std::vector<FVector> Reserved;
        for(const auto& P:Yard.Sites)Reserved.push_back(P);
        for(const auto& P:Survey)Reserved.push_back(P);
        for(int J=0;J<24;++J)Reserved.push_back(FluxSpawn(nullptr,J));
        if(Yard.Weatherworks.Ready())for(const auto& P:Yard.Weatherworks.Lake)Reserved.push_back(P);
        if(Yard.Belfries.Active())for(const auto& P:Yard.Belfries.Bells)Reserved.push_back(P);
        if(Yard.Junction.Active())for(const auto& P:Yard.Junction.Pads)Reserved.push_back(P);
        if(Yard.Isles.Active())for(const auto& P:Yard.Isles.Wells)Reserved.push_back(P);
        for(int J=0;J<Yard.Crosswinds.Num;++J)Reserved.push_back(Yard.Crosswinds.Pad[J]);
        for(int Mode:{0,1,2}){
            const auto Origin=Mode==2?FluxSpawn(nullptr,(Wave+Seed)%24):FVector{};
            Nav.Update(Origin);
            BreakshorePosts::FOrder Order;
            Order.Deal(unsigned(Seed),Wave,Mode,Mode==2?Wave%6+1:0);
            FPost Site[2];
            bool OK=false;
            for(int J=0;!OK&&J<5;++J){
                FRandomStream Stream(int32(BreakshorePosts::Mix(Order.Key+unsigned(J))));
                OK=StationSearch(Nav,Origin,Reserved,Stream,Order,Site);
            }
            if(!OK){
                if(++Count.Miss<=10)std::printf("No station pair seed=%d wave=%d mode=%d district=%d\n",Seed,Wave,Mode,District);
                continue;
            }
            ++Count.Posts;
            for(int At:{0,1,2,3}){
                const bool Link=At>=2;
                const auto From=Link?Site[1-At%2].Stand():Origin;
                const auto To=Site[At%2].Stand();
                Nav.Update(From);
                FBreadcrumbPath Trail;
                if(!Trail.Build(Nav,From,To,false)){++Count.BadRoutes;continue;}
                ++Count.Pins;
                assert(Trail.Legs.Num()>=2&&Trail.Legs.Num()<=48&&Trail.Length+1.>=FVector::Dist2D(From,To));
                for(int I=1;I<Trail.Legs.Num();++I)assert(FBreadcrumbPath::Straight(Nav,Trail.Legs[I-1],Trail.Legs[I]));
                if(Trail.Legs.Num()>2)++Count.Indirect;
                if(Link){
                    Count.Farthest=std::max(Count.Farthest,Trail.Length);
                    if(Trail.Length>BreakshorePosts::LinkBudget&&++Count.Over<10)
                        std::printf("Long transfer seed=%d wave=%d mode=%d district=%d length=%.2f\n",Seed,Wave,Mode,District,Trail.Length);
                    if(Trail.Length>660.*(BreakshorePosts::LinkTime-BreakshorePosts::FinishTime-.4))++Count.Late;
                }
            }
        }
    }

    bool Walk(FVector From,FVector To)const
    {
        if(!Nav.Walkable(To)||!Nav.Connected(To))return false;
        if(Nav.Height.Num()&&!Nav.Line(From,To))return false;
        const auto Delta=To-From;
        const int N=int(Delta.Size2D()/24.)+1;
        auto Old=From;
        for(int I=1;I<=N;++I){
            const auto Here=Nav.OnFloor(From+Delta*(double(I)/N));
            if(!Nav.Walkable(Here)||!Highline::LegalRise(Old,Here))return false;
            Old=Here;
        }
        return true;
    }
    std::vector<FOutlet> Corners(FVector Aim,FVector Forward,FVector Across)const
    {
        // Actual flood links include corner guards and both sides of a
        // ramp seam. Walk each route back to the player's current cell and
        // charge its full length, including the offset to that cell center.
        std::vector<FOutlet> Bent;
        const int Root=Nav.Node(Aim);
        const auto Start=Nav.Site(Root);
        const auto Base=(Start-Aim).Size();
        const auto Length=[](const FOutlet& A,const FOutlet& B){return A.Radius<B.Radius;};
        for(int K=1;K<Nav.Queue.Num();++K){
            const int Index=Nav.Queue[K];
            const auto End=Nav.Site(Index);
            const auto D=End-Aim;
            if(D.Size2D()>2200.||D.Size2D()<140.||!Nav.Walkable(End))continue;
            double Cost=Base;
            int At=Index;
            for(int Step=0;At!=Root&&Step<36&&Cost<2200.;++Step){
                const int Parent=Nav.Next[At];
                if(Parent<0||Parent==At)break;
                const auto Old=Nav.Site(At),Next=Nav.Site(Parent);
                if(!Nav.Walkable(Next)||!Highline::LegalRise(Next,Old))break;
                Cost+=(Old-Next).Size();
                At=Parent;
            }
            if(At==Root&&Cost<2200.)Bent.push_back({D.X*Forward.X+D.Y*Forward.Y,D.X*Across.X+D.Y*Across.Y,Cost});
        }
        std::sort(Bent.begin(),Bent.end(),Length);
        return Bent;
    }
    bool FindPocket(bool Upper,FVector& Point)const
    {
        // Search real connected cell centers. Prefer a constrained exit
        // near a doorway, parapet or corner, without inventing obstacles.
        const int End=Nav.Queue.Num();
        const double Tau=6.283185307179586;
        int Best=17;
        for(int K=(Seed+Wave)%47;K<End;K+=std::max(1,End/253)){
            auto P=Nav.Site(Nav.Queue[K]);
            if((P.Z>=384.)!=Upper||!Nav.Walkable(P)||P.Size2D()>9120.)continue;
            int Free=0;
            for(int J=0;J<16;++J){
                const auto Step=FVector(std::cos(J*Tau/16.),std::sin(J*Tau/16.),0.)*645.;
                if(Walk(P,Nav.OnFloor(P+Step)))++Free;
                if(Free>=Best)break;
            }
            if(Free&&Free<Best){Point=P;Best=Free;}
            if(Best==1)break;
        }
        return Best<=16;
    }
    void Pursue(FVector Goal,int Slot)
    {
        // Independent starts, a fixed goal, actual layered nav steering.
        // Integrate at the tick rate with a bounded move per substep.
        auto Bot=FluxSpawn(nullptr,(Wave*7+Slot*11)%24);
        const int Hz[4]={24,30,60,144};
        const int Rate=Hz[(Wave+Slot)%4];
        const double Stride=345./Rate;
        int Frames=0;
        for(;Frames<Rate*100&&(Bot-Goal).Size()>95.;++Frames){
            const auto Next=Nav.OnFloor(Bot+Nav.Direction(Bot)*Stride);
            if(!Highline::LegalRise(Bot,Next)||!Nav.Walkable(Next)||(Next-Bot).Size()<.001)break;
            Bot=Next;
        }
        ++Count.Chases;
        if((Bot-Goal).Size()>95.){
            if(++Count.Stalls<10)std::printf("stall seed=%d wave=%d plan=%d hz=%d slot=%d gap=%.2f from=%.1f,%.1f,%.1f goal=%.1f,%.1f,%.1f\n",
                Seed,Wave,District,Rate,Slot,(Bot-Goal).Size(),Bot.X,Bot.Y,Bot.Z,Goal.X,Goal.Y,Goal.Z);
        }
    }
    void Assess(FVector Aim,int Site)
    {
        Aim=Nav.OnFloor(Aim);
        Nav.Update(Aim);
        assert(Nav.Connected(Aim));
        ++Count.Sites;
        Pursue(Aim,Site);
        // Prefer an angle where an opponent can physically approach.
        // Keep the test actor and the opposing boss on connected surfaces.
        constexpr double Tau=6.283185307179586;
        FVector Forward;
        bool Found=false;
        for(int Gap:{1440,1070,740,532}){
            for(int K=0;K<32&&!Found;++K){
                const double Angle=((K+Wave*7+Seed+Site*13)%32)*(Tau/32.);
                Forward=FVector(std::cos(Angle),std::sin(Angle),0.);
                Found=Walk(Aim,Nav.OnFloor(Aim-Forward*Gap));
            }
            if(Found)break;
        }
        if(!Found){
            std::printf("no approach seed=%d wave=%d plan=%d site=%d\n",Seed,Wave,District,Site);
            return;
        }
        ++Count.Feet;
        const FVector Across(-Forward.Y,Forward.X,0.);
        std::vector<FOutlet> Open;
        for(double Radius:{272.,365.,465.,560.,664.,793.,921.,1100.,1350.}){
            for(int K=0;K<32;++K){
                const double X=Radius*std::cos(K*Tau/32.),Y=Radius*std::sin(K*Tau/32.);
                const auto End=Nav.OnFloor(Aim+Forward*X+Across*Y);
                if(Walk(Aim,End))Open.push_back({X,Y,Radius});
            }
        }
        std::vector<FOutlet> Bent;
        bool Searched=false;
        // Test each signature at all three phases in the settled part
        // of the motion. No dodge, shield or counter discounts the hazard.
        for(int Id=0;Id<H::Count;++Id)for(int Phase=0;Phase<3;++Phase){
            const int Cast=(Site+District+Seed+Phase)%6,Turn=Cast+1;
            const auto Style=H::Cards[Id].Song[H::Index(Id,Phase,Cast)];
            const auto Stamp=H::Draw(Style,Phase,(Id+Turn)%2?-1:1);
            const auto Final=H::Sweep(Id,Phase,Turn,1.).Move(Stamp);
            assert(Final.In(0.,0.));
            ++Count.Routes;
            const double Span=H::Tell(Id,Phase)-.27;
            const auto Gap=[&](const std::vector<FOutlet>& Options){
                for(const auto& End:Options){
                    if(End.Radius>1060.*Span)break;
                    if(Final.In(End.X,End.Y)||Final.In(End.X-38,End.Y)||Final.In(End.X+38,End.Y)||
                       Final.In(End.X,End.Y-38)||Final.In(End.X,End.Y+38))continue;
                    return End.Radius;
                }
                return 0.;
            };
            double Distance=Gap(Open);
            if(Distance==0.||Distance>660.*Span){
                if(!Distance)++Count.DirectFail;
                if(!Searched){Bent=Corners(Aim,Forward,Across);Searched=true;}
                const double Route=Gap(Bent);
                if(Route>0.&&(Distance==0.||Route<Distance)){Distance=Route;++Count.Turns;}
            }
            if(Distance>0.){
                ++Count.Leave;
                Count.MaxRadius=std::max(Count.MaxRadius,Distance);
                Count.Minimum=std::min(Count.Minimum,Span-Distance/1060.);
                if(Distance<=660.*Span)++Count.Jog;else ++Count.Sprint;
            }else if(++Count.NoGap<=12)std::printf("no gap seed=%d wave=%d plan=%d site=%d id=%d phase=%d aim=%.1f,%.1f,%.1f open=%zu bends=%zu\n",
                    Seed,Wave,District,Site,Id,Phase,Aim.X,Aim.Y,Aim.Z,Open.size(),Bent.size());
        }
    }
};
void FindSelectors()
{
    namespace B=BreakshoreCrossing;
    static_assert(B::Duels==6);
    int Next=H::PriorCount;
    for(const auto& Test:B::Pairs){
        assert(Test.Rival==Next++);
        assert(CrossingDeck::NextBoss(Test.Seed,B::Wave)==B::Wave);
        const int Host=CrossingDeck::Encounter(Test.Seed,B::Wave);
        assert(Host==Test.Host&&H::Identity(Host,Test.Seed,B::Wave)==Test.Rival);
        const int District=Breakshore::Card(unsigned(Test.Seed)+7919u*B::Wave,B::Wave);
        assert(District==Test.Plan&&Breakshore::Coast(District)==Test.Coast);
    }
    // Reproducible natural campaign pairings for the in-engine trials.
    // Record a reserve in case a future model changes a sight line.
    FILE* List=std::fopen("CrossingSelectors.csv","wb");
    assert(List);
    std::fprintf(List,"rival,seed,wave,plan,host,coast\n");
    int Counts[6][17]{};
    for(int Seed=1;Seed<=150000;++Seed)for(int Wave:{3,4,5,8,11,12,13,16}){
        if(CrossingDeck::NextBoss(Seed,Wave)!=Wave)continue;
        const int Host=CrossingDeck::Encounter(Seed,Wave);
        const int Id=H::Identity(Host,Seed,Wave),Form=Id-H::PriorCount;
        if(Form<0||Form>=6||Counts[Form][Wave]>=10)continue;
        const int District=Breakshore::Card(unsigned(Seed)+7919u*unsigned(Wave),Wave);
        const int Coast=Breakshore::Coast(District);
        if(Form<3?District>=350:Coast!=Form-2)continue;
        std::fprintf(List,"%d,%d,%d,%d,%d,%d\n",Id,Seed,Wave,District,Host,Coast);
        ++Counts[Form][Wave];
    }
    for(const auto& ByWave:Counts){
        int Total=0;
        for(int N:ByWave)Total+=N;
        assert(Total>=10);
    }
    assert(std::fclose(List)==0);
}
void Timing()
{
    int Calls=0,Pairs=0;
    double Lowest=99.,Longest=0.,Drift=0.;
    for(int Id=0;Id<H::Count;++Id)for(int Pass=0;Pass<3;++Pass)
    for(int Hz:{12,24,30,45,60,90,120,144,240})for(bool Hit:{true,false}){
        H::FClock Clock;
        Clock.Start(Id);
        int Prev=-1,Release=0,Seen=0;
        const float Dt=1.f/Hz;
        for(int K=0;K<Hz*90&&Release<7;++K){
            const auto Event=Clock.Advance(Dt,Pass,true,false,Hit,false,false,0.);
            if(Event==H::ESignal::Prime){
                ++Calls;++Seen;
                if(Prev>=0){
                    ++Pairs;
                    const double Gap=double(K-Prev)/Hz;
                    const double Expect=H::Tell(Id,Pass)+H::Delay(Id,Pass)+(Hit?.56:.86);
                    assert(Gap>=Expect-.001&&Gap<=Expect+3./Hz+.001);
                    Lowest=std::min(Gap,Lowest);Longest=std::max(Gap,Longest);
                    Drift=std::max(Drift,std::abs(Gap-Expect));
                }
                Prev=K;
            }
            if(Event==H::ESignal::Collapse||Event==H::ESignal::Evade){
                assert((Event==H::ESignal::Collapse)==Hit&&Seen==Release+1);
                ++Release;
            }
        }
        assert(Release==7&&Seen==7&&Clock.Turns==7);
    }
    std::printf("Crossing tempo calls=%d pairs=%d fastest=%.4f longest=%.4f maxFrameDrift=%.4f\n",Calls,Pairs,Lowest,Longest,Drift);
}
}

int main(int argc,char** argv)
{
    using namespace FluxArena;
    const bool stress=argc==2&&std::string(argv[1])=="--station-stress";
    std::vector<int> campaigns{757,1729,9115};
    if(stress){
        campaigns.clear();
        // First cover the three remote-surge regressions before the rest
        // of the 15 complete permutations.
        for(int I:{13,14,17,7,8,9,10,11,12,15,16,18,19,20,21})campaigns.push_back(18864313*I);
    }
    Crossing::FindSelectors();
    if(!stress)Crossing::Timing();
    constexpr bool current=true,prior80=false,prior104=false,prior128=false,prior138=false,prior150=false;
    constexpr bool prior162=false,pinned350=false,legacy=false,pinned=false,highline=false,drift=false;
    constexpr bool relayfall=false,undertow=false,longreach=false,focus=false,onlyAir=false;
    constexpr bool atlasCoast=false,rainAtlas=false,onlyCoast=false;
    Crossing::FCounts stats;
    int scanned=0;
    for(int base:campaigns){
        int visits[Crossing::Deck]{};
        for(int s=1;s<=Crossing::Deck;++s){
            // ASSEMBLE MAP
            ++visits[yard.District];
            ++stats.Districts;
            ++stats.Courses[Breakshore::Coast(yard.District)];
            Crossing::FScene scene{base,s,yard.District,nav,stats};
            if(stress){scene.Posts(yard);continue;}
            scene.Assess(FVector(0.,0.,0.),0);
            scene.Assess(yard.Sites[(s+base)%5],1);
            FVector Pocket;
            if(scene.FindPocket(false,Pocket)){++stats.Tight;scene.Assess(Pocket,2);}
            if(nav.Height.Num()&&scene.FindPocket(true,Pocket)){++stats.Raised;scene.Assess(Pocket,3);}
            scene.Posts(yard);
        }
        for(int n:visits)assert(n==1);
        if(stress)std::printf("Stations seed=%d complete total=%d pins=%d over=%d\n",base,stats.Posts,stats.Pins,stats.Over);
        else std::printf("Crossing seed=%d complete plans=%d routes=%d stalls=%d\n",base,Crossing::Deck,stats.Routes,stats.Stalls);
        std::fflush(stdout);
    }
    if(!stress)std::printf("Crossing maps=%d coasts=%d/%d/%d starts=%d lines=%d chases=%d stalls=%d openings=%d jog=%d sprint=%d unresolved=%d worstTravel=%.0f sprintMargin=%.3f\n",
        stats.Districts,stats.Courses[1],stats.Courses[2],stats.Courses[3],stats.Sites,stats.Feet,stats.Chases,stats.Stalls,
        stats.Routes,stats.Jog,stats.Sprint,stats.NoGap,stats.MaxRadius,stats.Minimum);
    if(!stress)std::printf("Crossing tight=%d elevated=%d straightMiss=%d turns=%d\n",stats.Tight,stats.Raised,stats.DirectFail,stats.Turns);
    std::printf("Station pairs=%d absent=%d pins=%d indirect=%d failed=%d farthest=%.2f long=%d late=%d\n",
        stats.Posts,stats.Miss,stats.Pins,stats.Indirect,stats.BadRoutes,stats.Farthest,stats.Over,stats.Late);
    std::fflush(stdout);
    if(stats.BadRoutes||stats.Pins!=4*stats.Posts||stats.Miss||stats.Posts!=stats.Districts*3||
        stats.Late||stats.Over||!stats.Indirect)return 1;
    if(stress){assert(stats.Districts==15*Crossing::Deck);std::puts("Station stress PASS");return 0;}
    if(stats.Stalls||stats.NoGap||stats.Feet!=stats.Sites||stats.Leave!=stats.Routes)return 1;
    assert(stats.Districts==3*Crossing::Deck&&stats.Tight==stats.Districts&&stats.Raised>=100);
    for(int c:{1,2,3})assert(stats.Courses[c]==30);
    assert(stats.Jog+stats.Sprint==stats.Routes&&stats.Chases==stats.Sites);
    // The flood route may also shorten an already valid straight sprint.
    assert(stats.Routes==stats.Sites*Highcourt::Count*3&&stats.Turns>=stats.DirectFail);
    std::puts("Crossing study PASS");
}
