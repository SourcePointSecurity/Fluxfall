#include "SkystepCorridors.h"
#include "Skystep.h"
#include "RelayTransit.h"
#include "Field.h"
#include "Crossrail.h"
#include "Longreach.h"
#include "Railhead.h"
#include "Skyvault.h"
#include "Undertow.h"
#include "Whitecap.h"
#include "Wildcoast.h"
#include "Breakshore.h"

namespace Skystep
{
namespace LaneCheck
{
// Quantize both ends through the live ground grid. Two footprints with even
// one common cell cannot coexist. This mirrors Nav.MarkCover without giving
// every climb the worst-case grid-rounding margin on all four sides.
struct FCells
{
    FVector Low,High;
    void Set(const FFluxNav& Nav,FVector Center,FVector Half)
    {
        Center.Z=Half.Z=0.;
        Low=Nav.Site(Nav.Node(Center-Half));
        High=Nav.Site(Nav.Node(Center+Half));
    }
    bool Meets(const FCells& Other)const
    {
        return High.X>=Other.Low.X&&Low.X<=Other.High.X&&
               High.Y>=Other.Low.Y&&Low.Y<=Other.High.Y;
    }
};

// With rendering disabled, the region may have its ford data but no
// instantiated stripes. Use the same four crossings as FChannel::Begin.
static bool Crossings(const Wildcoast::FStage& Coast,CoastRun::FSelection& Out)
{
    Out=Coast.Crossings.Course.Route;
    if(Out.Built==CoastRun::Routes)return true;
    const auto& Fords=Coast.SitesPlan.Fords;
    if(Fords.Num()<CoastRun::Routes||Fords.Num()>81)return false;
    CoastRun::FSite Pool[81]{};
    for(int I=0;I<Fords.Num();++I)
    {
        const auto& Ford=Fords[I];
        Pool[I]={Ford.At.X,Ford.At.Y,Ford.Facing==90.};
    }
    return Out.Choose(Pool,Fords.Num());
}
}

bool KeepsLanes(AField& F,const FFlight& R)
{
    UWorld* World=F.GetWorld();
    if(!World||R.Steps<2||R.Steps>MaxPads)return false;
    const auto& Nav=F.Nav;
    LaneCheck::FCells Feet[MaxPads+1];
    // Keep launchers and sliding surfaces away from the player's takeoff.
    Feet[0].Set(Nav,R.Launch(),FVector(54.));
    const auto Across=FVector(R.Direction.Y,R.Direction.X,0.).GetAbs();
    const auto Half=R.Direction.GetAbs()*(Run*.5)+Across*HalfWidth+FVector(54.);
    for(int I=0;I<R.Steps;++I)Feet[I+1].Set(Nav,R.At(I),Half);

    // Authored lanes are quarter turns. Bound the complete swept ribbon,
    // including the space between samples, on both mirrored plans.
    auto Free=[&](FVector A,FVector B,double Width)
    {
        const auto Delta=B-A;
        const auto Axis=Delta.GetSafeNormal2D();
        const auto Edge=FVector(Axis.Y,Axis.X,0.).GetAbs()*Width;
        LaneCheck::FCells Band;
        // A quarter turn can put a rim infinitesimally across a cell
        // boundary. Include both sides of a tie, even on a mirrored lane.
        Band.Set(Nav,(A+B)*.5,Delta.GetAbs()*.5+Edge+FVector(.01));
        for(int I=0;I<=R.Steps;++I)if(Feet[I].Meets(Band))return false;
        return true;
    };

#if !UE_BUILD_SHIPPING
    // A built route is being inspected after all flights have marked cover.
    // Check real grid occupancy independently of the footprint calculation.
    const bool InspectGrid=R.Owner.IsValid();
    auto Walkable=[&](FVector At)
    {
        if(Nav.Walkable(At))return true;
        UE_LOG(LogTemp,Error,TEXT("Skystep traversal blocked seed=%d at=%s"),F.LayoutSeed,*At.ToString());
        return false;
    };
    auto Probe=[&](const auto& Lane,double Start,double End,double Spacing,double Width)
    {
        for(double X=Start;X<=End;X+=Spacing)
            for(double Y:{-Width,0.,Width})if(!Walkable(Lane.At(X,Y)))return false;
        return true;
    };
#endif

    // The stops and their shelter rings do not have physical floor blockers.
    // Reserve both approaches in the same grid as the jump pads. A generic
    // connectivity test alone would allow a detour around a blocked platform.
    if(FluxTraffic(World))for(int Stop=0;Stop<2;++Stop){
        const FVector Center=RelayTransit::FLine::Station(Stop);
        constexpr double Margin=RelayTransit::Radius+65.;
        const FVector Along(976.,0.,0.),AcrossStop(0.,936.,0.);
        if(!Free(Center-Along,Center+Along,Margin)||!Free(Center-AcrossStop,Center+AcrossStop,Margin))
            return false;
    }

    if(const auto* Shore=Breakshore::Find(World)){
        const int Water=Breakshore::Coast(Shore->Sites.District);
        for(const auto& Lane:Shore->Sites.Channels){
            // The authored banks undulate by at most 102 cm. Include the
            // outside bend as well as the center of the fast current.
            const double Width=Breakshore::Bank(Water,Breakshore::Reach,0)+102.;
            if(!Free(Lane.At(-Breakshore::Reach,0.),Lane.At(Breakshore::Reach,0.),Width))return false;
#if !UE_BUILD_SHIPPING
            if(InspectGrid&&!Probe(Lane,-940.,940.,40.,188.))return false;
#endif
        }
    }
    // Slipstream commits these sites before climbs are planned. Protect
    // each run-up, both steering extremes and the post-release braking room.
    const auto& Layout=F.Slip.Layout;
    if(Layout.Count<0||Layout.Count>Slipstream::MaxRings)return false;
    auto Point=[](Slipstream::V P){return FVector(P.X,P.Y,P.Z);};
    for(int I=0;I<Layout.Count;++I)
    {
        const auto& Site=Layout.Points[I];
        Slipstream::FArc Arc;
        if(!Arc.Make(Site.RunUp,Site.Ring))return false;
        const auto Exit=Point(Arc.At(1.)+Arc.Along*112.);
        if(!Free(Point(Site.RunUp),Exit,230.))return false;
#if !UE_BUILD_SHIPPING
        if(InspectGrid)
        {
            if(!Walkable(Exit)||!Walkable(Point(Arc.At(.93))))return false;
            for(int K=0;K<=2*Slipstream::Segments;++K)
                if(!Walkable(Point(Arc.At(double(K)/(2*Slipstream::Segments)))))return false;
        }
#endif
    }
    if(const auto* Wind=FluxWind(World))
        for(const auto& Lane:Wind->Plan.Lanes)
        {
            if(!Free(Lane.At(-Longreach::Width,0.),Lane.At(4100.,0.),245.))return false;
#if !UE_BUILD_SHIPPING
            if(InspectGrid&&!Probe(Lane,-196.,4100.,20.,245.))return false;
#endif
        }
    if(const auto* Ice=FluxWinter(World))
    {
        for(const auto& Lane:Ice->Gear.Plan.Lanes)
        {
            if(!Free(Lane.At(0.,0.),Lane.At(Whitecap::Length,0.),Whitecap::Half))return false;
#if !UE_BUILD_SHIPPING
            if(InspectGrid&&!Probe(Lane,0.,Whitecap::Length,21.,247.))return false;
#endif
        }
        for(const auto& Plug:Ice->Gear.Plan.Consoles)
        {
            const auto Safe=Plug.At+FRotator(0.,Plug.Yaw,0.).Vector()*201.;
            if(!Free(Plug.At,Safe,54.))return false;
#if !UE_BUILD_SHIPPING
            if(InspectGrid&&!Walkable(Safe))return false;
#endif
        }
    }
    if(const auto* Tide=FluxTides(World))
        for(const auto& Lane:Tide->Plan.Runs)
        {
            const bool Hall=Lane.Half>=1200.;
            const double Span=Hall?FMath::Max(2925.,Lane.Half):Lane.Half;
            if(!Free(Lane.At(-Span,0.),Lane.At(Span,0.),Undertow::Spread))return false;
            if(Hall)for(double X:{-1700.,1700.})
                if(!Free(Lane.At(X,-1910.),Lane.At(X,1910.),95.))return false;
#if !UE_BUILD_SHIPPING
            if(InspectGrid&&!Probe(Lane,-Lane.Half,Lane.Half,22.,Undertow::Spread))return false;
#endif
        }
    if(const auto* Rail=FluxRailhead(World))
    {
        const auto& Track=Rail->Plan.Track;
        if(!Free(Track.At(-2560.,0.),Track.At(2560.,0.),450.))return false;
#if !UE_BUILD_SHIPPING
        if(InspectGrid)
            for(double X=-2560.;X<=2560.;X+=20.)
                for(double Y=-450.;Y<=450.;Y+=50.)if(!Walkable(Track.At(X,Y)))return false;
#endif
    }
    if(const auto* Sky=FluxSkyvault(World))
    {
        const auto& Plan=Sky->Plan;
        const double Span=Plan.Reach+Skyvault::Trigger;
        if(!Free(Plan.Axis.At(-Span,0.),Plan.Axis.At(Span,0.),Skyvault::Trigger))return false;
#if !UE_BUILD_SHIPPING
        if(InspectGrid)for(int I=0;I<4;++I)if(!Walkable(Plan.Pad(I)))return false;
#endif
    }
    if(const auto* Exchange=Crossrail::Find(World);Exchange&&Exchange->Sites.Active())
    {
        // Keep both choices, their merge, and the dogleg to the hall open.
        if(!Free(FVector(Crossrail::West,0.,0.),FVector(Crossrail::East,0.,0.),Crossrail::Side)||
           !Free(FVector(Crossrail::East,0.,0.),FVector(5000.,0.,0.),222.))return false;
#if !UE_BUILD_SHIPPING
        if(InspectGrid)
        {
            if(!Walkable(FVector(5000.,0.,0.)))return false;
            for(const auto& Pad:Exchange->Sites.Pads)
            {
                if(!Walkable(Pad))return false;
                for(int I=0;I<32;++I)
                    if(!Walkable(Pad+FRotator(0.,I*11.25,0.).Vector()*Crossrail::Radius))return false;
            }
        }
#endif
    }
    if(const auto* Coast=Wildcoast::Find(World))
    {
        CoastRun::FSelection Selected;
        if(!LaneCheck::Crossings(*Coast,Selected))return false;
        for(const auto& Site:Selected.Sites)
        {
            auto At=[&](double X,double Y){return FVector(Site.WorldX(X,Y),Site.WorldY(X,Y),0.);};
            if(!Free(At(-680.,0.),At(680.,0.),CoastRun::HalfWidth))return false;
#if !UE_BUILD_SHIPPING
            if(InspectGrid)for(int X=-680;X<=680;X+=68)
                for(int Y:{-296,0,296})if(!Walkable(At(X,Y)))return false;
#endif
        }
    }
    return true;
}
}
