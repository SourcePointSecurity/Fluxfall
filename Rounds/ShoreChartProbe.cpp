// Offline atlas export. Uses the same portable headers as the field and save adapter.
// The standalone compiler runs in a temporary folder. No game process or profile.
#include "OutlandsAtlas.h"
#include "OutlandsLines.h"
#include "OutlandsCoast.h"
#include "OutlandsWaves.h"
#include "OutlandsRival.h"
#include "HighcourtRules.h"
#include "WaymarkRules.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <initializer_list>
#include <string>

namespace
{
using namespace Outland;
void Require(bool Good,int At)
{
    if(Good)return;
    std::fprintf(stderr,"ShoreChart probe failed near source line %d\n",At);
    std::exit(2);
}
#define VERIFY(Condition) Require((Condition),__LINE__)

int Points(float Amount){return int(std::lround(1000.*Amount));}

void Ports()
{
    static_assert(Sites==50&&Width==5&&Shore==25&&Home==12&&Zones==9);
    std::printf("board %d %d %d %d %d %d\n",Width,Shore,Sites,Home,Zones,LastCycle+1);
    for(int Id=0;Id<Sites;++Id)
    {
        std::printf("port %d %d %d %d %d",Id,Risk(Id),int(Has(Corners,Id)),Lines::Route(Id),Lines::Stage(Id));
        for(int Way=0;Way<4;++Way)std::printf(" %d",Neighbor(Id,Way));
        std::printf(" ");
        for(int R=0;R<Zones;++R)std::printf("%d",Water(Id,R));
        std::printf("\n");
        for(int R=0;R<=LastCycle;++R)VERIFY(Water(Id,R)==Water(Id,R%Zones));
        for(int To=0;To<Sites;++To)
        {
            const auto Trip=Itinerary(Id,To);
            VERIFY(Pop(Trip.Trail)==Trip.Legs+1&&Trip.Legs==Distance(Id,To));
            VERIFY(CanJump(Id,To,0)==(Id!=To&&To==Home));
            VERIFY(CanJump(Id,To,Bit(To))==(Id!=To));
            int At=Id,Transfer=-1;
            int64_t Visited=Bit(Id);
            std::string Path;
            for(int N=0;N<Trip.Legs;++N)
            {
                const int Way=Toward(At,To),Next=Neighbor(At,Way);
                VERIFY(Valid(Next)&&!Has(Visited,Next)&&Neighbor(Next,Opposite(Way))==At);
                VERIFY(Distance(Next,To)+1==Distance(At,To));
                const bool Boat=Ferry(At,Way);
                VERIFY(Boat==(At/Shore!=Next/Shore));
                if(Boat){VERIFY(Transfer<0);Transfer=At;}
                Path+=char('0'+Way+(Boat?4:0));
                Visited|=Bit(Next);
                At=Next;
            }
            VERIFY(At==To&&Visited==Trip.Trail&&Transfer==Trip.Transfer);
            std::printf("route %d %d %d %s\n",Id,To,Transfer,Path.empty()?"-":Path.c_str());
        }
    }
    for(int Secured=0;Secured<=4;++Secured)
        for(int Watchers=0;Watchers<=Secured;++Watchers)
            std::printf("guard %d %d %d\n",Secured,Watchers,Points(GuardShare(Secured,Watchers)));
    VERIFY(Intercept(0,Bit(0),0,false)&&!Intercept(Home,All,0,true)&&!Intercept(1,All,Bit(1),false));
}

void Orders()
{
    static_assert(int(EJob::Count)==8);
    // K and K+32 have identical order assignments. This is the smallest complete
    // catalogue a player can disambiguate from names on the region map.
    for(int Reach=0;Reach<Reaches::Count;++Reach)for(int K=0;K<32;++K)
    {
        // The Cinder draw changes the local seed before assigning jobs.
        // Invert that transform to enumerate all 32 local patterns in order.
        const uint32_t Input=Reaches::LocalSeed(uint32_t(K),Reach);
        VERIFY(Reaches::LocalSeed(Input,Reach)==uint32_t(K));
        std::printf("%s ",Reach?"cinderOrders":"orders");
        for(int Id=0;Id<Sites;++Id)
        {
            const auto Work=Reaches::Order(Input,Id,0,Reach);
            if(!Reach)VERIFY(Work==Job(uint32_t(K),Id,0));
            std::printf("%d",int(Work));
        }
        std::printf("\n");
        for(int J=0;J<K;++J)
        {
            const auto Other=Reaches::LocalSeed(uint32_t(J),Reach);
            VERIFY(Reaches::Order(Input,0,0,Reach)!=Reaches::Order(Other,0,0,Reach)||
                   Reaches::Order(Input,1,0,Reach)!=Reaches::Order(Other,1,0,Reach));
        }
    }
    for(int I=0;I<int(EJob::Count);++I)
        std::printf("order %d %d %d\n",I,int(Sequence(EJob(I))),int(std::lround(Channel(EJob(I))*100.f)));
    for(int Reach=0;Reach<Reaches::Count;++Reach)
    for(uint32_t Seed:{0u,1u,31u,32u,64u,757u,65520u,65521u,65522u,75037u,9999999u,0x7fffffffu})
        for(int Cycle=0;Cycle<=LastCycle;Cycle+=37)
            for(int Id=0;Id<Sites;++Id)
            {
                const uint32_t K=((Reaches::LocalSeed(Seed,Reach)%65521u)+uint32_t(Region(Cycle))*3571u)%32u;
                VERIFY(Reaches::Order(Reaches::LocalSeed(K,Reach),Id,0,Reach)==Reaches::Order(Seed,Id,Cycle,Reach));
            }
}

void Defenses()
{
    static_assert(Reaches::Count==2&&Reaches::Districts==100);
    static_assert(Highcourt::Variants==4);
    // The family comes from this region and district. A field seed and
    // campaign progression determine the specific face on the day.
    for(int H=0;H<15;++H)
    {
        const int Host=Highcourt::Original[H];
        std::printf("family %d",Host);
        for(int Face=1;Face<Highcourt::Variants;++Face)
        {
            const int Index=Highcourt::Ticket(Host,Face);
            VERIFY(Highcourt::Valid(Index)&&Highcourt::Cards[Index].Host==Host);
            std::printf(" %d",Index);
        }
        std::printf("\n");
    }
    std::printf("recovery %d\n",Points(Assault::Breather));
    for(int Reach=0;Reach<Reaches::Count;++Reach)
    {
        // Both atlases share the same 5 x 10 neighbor graph. Each atlas has
        // its own coast permutation, roster, job rotation and wave sizes.
        int64_t Seen=0;
        for(int Id=0;Id<Sites;++Id)
        {
            const int Tile=Reaches::Tile(Id,Reach);
            VERIFY(Valid(Tile)&&!Has(Seen,Tile));
            Seen|=Bit(Tile);
            if(Reach)
            {
                std::printf("cinderPort %d ",Id);
                for(int R=0;R<Zones;++R)std::printf("%d",Reaches::Coast(Id,R,Reach));
                std::printf("\n");
            }
            std::printf("wardens %d %d",Reach,Id);
            for(int Cycle=0;Cycle<15;++Cycle)
                std::printf(" %d",Reaches::Warden(Id,Cycle,Reach));
            std::printf("\n");
            for(int Cycle=0;Cycle<=LastCycle;++Cycle)
            {
                VERIFY(Reaches::Warden(Id,Cycle,Reach)==Reaches::Warden(Id,Cycle%15,Reach));
                const int Row=Reaches::Rotate(Cycle,Reach);
                VERIFY(Reaches::Coast(Id,Cycle,Reach)==Water(Tile,Region(Row)%Zones));
                VERIFY(Row>=0&&Row<=LastCycle);
                VERIFY(Reaches::Coast(Id,Cycle,Reach)==Reaches::Coast(Id,Cycle%Zones,Reach));
            }
            for(const bool Final:{false,true})
            {
                if(Final&&Id!=Home)continue;
                for(const int Cycle:{0,1})
                {
                    const int N=Assault::Waves(Id,Cycle,Reach,Final);
                    const int Lead=Points(Assault::Lead(Id,Reach,Final));
                    VERIFY(N>=2&&N<=5&&Lead>0);
                    std::printf("defense %d %d %d %d %d",Reach,Id,Cycle,int(Final),Lead);
                    for(int W=1;W<=N;++W)
                    {
                        const int Force=Assault::Strength(Id,Cycle,Reach,Final,W);
                        VERIFY(Force>=1&&Force<=Assault::Ranks);
                        std::printf(" %d",Force);
                    }
                    std::printf("\n");
                    if(!Cycle)continue;
                    for(int R=2;R<=LastCycle;++R)
                    {
                        VERIFY(Assault::Waves(Id,R,Reach,Final)==N);
                        for(int W=1;W<=N;++W)
                            VERIFY(Assault::Strength(Id,R,Reach,Final,W)==Assault::Strength(Id,Cycle,Reach,Final,W));
                    }
                }
            }
        }
        VERIFY(Seen==All);
    }
    for(int Tier=1;Tier<=Dockcraft::Levels;++Tier)
    {
        const int XP=Dockcraft::Threshold(Tier);
        VERIFY(Dockcraft::Rank(XP)==Tier&&(!XP||Dockcraft::Rank(XP-1)==Tier-1));
        std::printf("craft %d %d",Tier,XP);
        for(int Branch=0;Branch<Dockcraft::Branches;++Branch)
            std::printf(" %d",Points(Dockcraft::Cooldown(Branch,Tier)));
        std::printf("\n");
    }
}

void Freight()
{
    static_assert(Lines::Stops==5&&Lines::Count==10&&Lines::Geometry());
    for(int Step=0;Step<Lines::Stops;++Step)
        std::printf("reward %d %d %d\n",Step,Lines::XP(Step),Lines::Alloy(Step));
    for(int Id=0;Id<Lines::Count;++Id)
    {
        const int Root=Lines::Site(Id,0);
        std::printf("line %d",Id);
        for(int Step=0;Step<Lines::Stops;++Step)std::printf(" %d",Lines::Site(Id,Step));
        std::printf(" %d\n",Points(Lines::Shield(Root,Lines::Prefix(Id,Lines::Stops))));
        for(int Count=0;Count<=Lines::Stops;++Count)
        {
            const int64_t Stamps=Lines::Prefix(Id,Count);
            const int From=Lines::Resume(Id,Stamps,Bit(Root));
            VERIFY(Lines::Resume(Id,Stamps,0)<0&&Lines::Normalize(Stamps,0)==0);
            VERIFY(Lines::Normalize(Stamps,Bit(Root))==Stamps);
            VERIFY(Lines::Recorded(Id,Stamps)==Count);
            if(Count<Lines::Stops)
            {
                VERIFY(Lines::CanCollect(From,Stamps,Bit(Root)));
                if(Count)
                {
                    const int To=Lines::Site(Id,Count);
                    VERIFY(Lines::CanArrive(From,To,Toward(To,From),Stamps,Bit(Root)));
                }
            }
            else VERIFY(From<0&&Lines::Delivered(Id,Stamps));
            std::printf("resume %d %d %d\n",Id,Count,From);
        }
    }
}

void Waymarks()
{
    using namespace FluxWaymark;
    FCharge Intro;
    VERIFY(Intro.Gain(4,5,false)&&Intro.Full(5)&&Intro.Spend(5)&&!Intro.Spend(5));
    int Last=-1;
    for(int Level=1;Level<=1200;++Level)
    {
        const int R=Rank(Level);
        if(Last==R)continue;
        Last=R;
        std::printf("rank %d %d %d %d",R,Level,Target(Level),Next(Level));
        for(int Spec=0;Spec<3;++Spec)for(const bool Heal:{true,false})
        {
            const auto Gift=Bonus(Level,Spec,Heal);
            std::printf(" %d %d %d %d %d",Gift.ShieldPercent,Gift.Mana,Gift.AmmoPercent,
                int(std::lround(Gift.Recovery*100.f)),int(Gift.Dash));
        }
        std::printf("\n");
        if(!R)continue;
        for(int P=0;P<=Target(Level);++P)for(const bool Boss:{false,true})
        {
            FCharge Meter;
            Meter.Progress=P;
            Meter.Gain(Level,Level,Boss);
            const int Sum=P+(Boss?6:1);
            VERIFY(Meter.Progress==(Sum>Target(Level)?Target(Level):Sum));
            VERIFY(Meter.Spend(Level)==(Sum>=Target(Level)));
        }
    }
    VERIFY(Last==49&&Rank(100000000)==Last);
}
}

int main()
{
    Ports();
    Orders();
    Defenses();
    Freight();
    Waymarks();
    return 0;
}
