// Concatenated after the portable arena and FFluxNav bodies by VerifyIndigo.py.
// Distances in cm. All solids used for the room checks are orthogonal boxes.
#include <cstdio>
#include <vector>
namespace Galleria{void StationThresholds(void*,const FVector&,double,bool){}}

namespace Indigo
{
using namespace FluxArena;
int Failures=0,Checks=0;
void Check(bool ok,const char* message)
{
    ++Checks;
    if(!ok){++Failures;std::printf("  FAIL: %s\n",message);}
}

// Independent of the nav occupancy mask. A rectangular swept envelope
// containing a standing capsule is conservative at exterior corners.
struct Room
{
    struct Box {FVector P,H;};
    std::vector<Box> Boxes;
    explicit Room(FYard& yard)
    {
        for(const auto& [style,items]:yard.Batches)if(style&Solid)
            for(const auto& t:items)
                Boxes.push_back({t.GetLocation(),t.GetRotation().RotateVector(t.GetScale3D()*50.).GetAbs()});
    }
    bool Open(FVector a,FVector b,FVector extent={})const
    {
        const auto d=b-a;
        for(const auto& box:Boxes)
        {
            const auto v=box.P-a,r=box.H+extent;
            double lo=0.,hi=1.;
            auto axis=[&](double origin,double step,double size){
                if(std::abs(step)<1.e-8)return std::abs(origin)<=size;
                auto x=(origin-size)/step,y=(origin+size)/step;
                if(x>y)std::swap(x,y);
                lo=std::max(lo,x);hi=std::min(hi,y);
                return lo<=hi;
            };
            if(axis(v.Z,d.Z,r.Z)&&axis(v.X,d.X,r.X)&&axis(v.Y,d.Y,r.Y))return false;
        }
        return true;
    }
    bool Walk(FVector a,FVector b,double radius=34.)const
    {
        a.Z=b.Z=90.;
        return Open(a,b,{radius,radius,88});
    }
};

template<class Nav> int Project(const Nav& nav,FVector p)
{
    // Permit the old code to compile so it can demonstrate the regression.
    if constexpr(requires { nav.ProjectTarget(p); })return nav.ProjectTarget(p);
    else return nav.Nearest(nav.Node(p));
}

void Test(FYard& yard,FFluxNav& nav,int rotation)
{
    const Room room(yard);
    const FVector origin(0,-2000,0);
    auto site=[&](double x,double y,double z=0.){
        return origin+FRotator(0,rotation,0).RotateVector({x,y+2000,z});
    };
    const auto here=site(693.99,-1350.03,199.82);
    const auto enemy=site(921.17,-1328.22);
    const auto bay=site(128,-1408),exit=site(128,-1024);
    std::printf("Indigo room yaw delta=%d, pawn %.2f %.2f %.2f\n",rotation,here.X,here.Y,here.Z);
    Check(!nav.Walkable(here)&&nav.OnFloor(here).Z==0.,"unwalkable steering cell on ground floor");
    Check(room.Walk(here,here),"grounded capsule fits");
    Check(room.Open(site(693.99,-1350.03,90),here,{34,34,88}),"vertical clearance to logged Z");
    Check(!room.Walk(here,site(694.25,-1350.03))&&!room.Walk(here,site(693.99,-1349.75)),
          "east and north wall contacts");
    Check(!room.Walk(here,site(540,-1550)),"bench bounds the rear of the pocket");
    Check(room.Walk(here,bay)&&room.Walk(bay,exit),"west along bench then out center doorway");
    Check(nav.Walkable(bay)&&nav.Walkable(exit),"west escape connects to steering grid");
    for(double h:{90.,199.82})
        Check(!room.Open(site(693.99,-1350.03,h+70),site(921.17,-1328.22,150)),
              "nearest enemy hidden behind shop wall");

    // Diagnose the old Traverse steering without requiring AI steering
    // from an invalid start. This is separate from a bot seeking the pawn.
    nav.Update(enemy);
    const auto self=nav.Direction(here);
    std::printf("  blocked self steer %.4f %.4f (diagnostic only)\n",self.X,self.Y);
    const auto valid=site(0,-2048);
    Check(nav.Walkable(valid)&&Project(nav,valid)==nav.Node(valid),"unobstructed direct target");
    const auto outside=site(822.02,-1350.03);
    int out=Project(nav,outside);
    Check(out>=0&&room.Walk(outside,nav.Site(out)),"near-wall target remains outside");
    nav.Update(outside);
    Check(nav.CachedStart==out,"outer side of wall uses exterior goal");
    for(double z:{199.82,90.})
    {
        FVector player=here;player.Z=z;
        const int projected=Project(nav,player);
        nav.Update(player);
        Check(projected>=0&&nav.CachedStart==projected,"Update uses valid projected node");
        if(projected<0||projected>=nav.Next.Num())continue;
        const auto goal=nav.Site(projected);
        std::printf("  target z=%.2f node=%d goal %.0f %.0f visible=%d\n",
                    z,projected,goal.X,goal.Y,int(room.Walk(player,goal)));
        Check(nav.Walkable(goal)&&nav.Next[projected]==projected,"walkable root node");
        Check(room.Walk(player,goal)&&projected!=out,"goal reaches the player on the inside");
        Check(FVector::Dist2D(player,goal)<760.,"nearby interior cell");
        Check(nav.Connected(enemy)&&nav.Connected(exit),"flood reaches enemy and central exit");
        int i=nav.Node(enemy),count=0;
        bool clear=true;
        while(i>=0&&i<nav.Next.Num()&&i!=projected&&count++<112)
        {
            const int next=nav.Next[i];
            if(next<0||next>=nav.Next.Num()||!room.Walk(nav.Site(i),nav.Site(next)))
            {clear=false;break;}
            i=next;
        }
        Check(clear&&i==projected&&count>1,"physical flood route around wall");
        FVector p=enemy;
        int n=0;
        while(n<300&&!room.Walk(player,p))
        {
            const FVector next=p+nav.Direction(p)*12.;
            if(!room.Walk(p,next))break;
            p=next;++n;
        }
        Check(n>0&&n<300&&room.Walk(player,p),"steering reaches visible interior without cutting wall");
        std::printf("  flood hops=%d, 12cm steering steps=%d, reached %.1f %.1f\n",count,n,p.X,p.Y);
    }
}
}

int main()
{
    using namespace FluxArena;
    constexpr bool legacy=false,pinned=false,highline=false,drift=false,relayfall=false,undertow=false,
        longreach=false,prior80=false,prior104=false,prior128=false,prior138=false,prior150=false,
        focus=false,onlyAir=false;
    constexpr int base=758;
    int scanned=0;
    for(int s:{114})
    {
        /*Frontiers*/
        std::printf("W%d campaign=%d layout=%d district=%d Skyvault=%d\n",s,base,base+7919*s,yard.District,yard.SkyPlan.Id);
        Indigo::Check(yard.District==123&&yard.SkyPlan.Id==19,"Indigo Meridian reproduced");
        Indigo::Test(yard,nav,0);
        // Exercise the opposed corner and both quarter-turn orientations
        // with the actual authored shell, keeping all grid offsets intact.
        for(int rotation:{180,90,270})
        {
            yard.Batches.clear();
            yard.SideRoom({0,-2000,0},180.+rotation,31);
            FFluxNav mirror;
            mirror.Blocked.Init(0,mirror.W*mirror.W);
            for(const auto& [style,group]:yard.Batches)if((style&Solid)&&!(style&HighDeck))
                for(const auto& t:group)mirror.MarkCover(t);
            Indigo::Test(yard,mirror,rotation);
        }
    }
    Indigo::Check(scanned==1,"one exact live district");
    std::printf("Indigo %s checks=%d failures=%d\n",Indigo::Failures?"FAIL":"PASS",Indigo::Checks,Indigo::Failures);
    return Indigo::Failures?1:0;
}
