// Included after the campaign layout's collision and navigation program,
// the board rules, the production cover markers and the sweep primitives.
using namespace FluxArena;
constexpr int NAME_None=0,ECC_Visibility=0;
constexpr double MAX_dbl=DBL_MAX;
#define UE_LOG(...) ((void)0)
#define MoveTemp(a) std::move(a)
struct FCollisionQueryParams{FCollisionQueryParams(int,bool,const void*){}};
struct FHostile{FVector Pos;};
struct FMarker{FVector Pos;};
struct FProfile{int OutlandsSalvage=0;};
struct FFreight{TArray<FVector> Street;int Exit=-1;float Total=0;};
struct FState
{
    int Site=0,Reach=0;
    FMarker Marker[Beacons];
    FFreight Freight;
    FFluxNav* Guide=nullptr;
    bool Paid(int)const{return false;}
};
struct FScene
{
    Obstructions Obstacles;
    TArray<FFluxMapRect> Map;
    bool LineTraceTestByChannel(FVector A,FVector B,int,const FCollisionQueryParams&)const
    {return !Obstacles.Empty(A,B,.001);}
};
const auto& FluxMap(const FScene* S){return S->Map;}
struct AField
{
    int LayoutSeed=0;
    FFluxNav Nav;
    FScene Scene;
    FVector Feet;
    FProfile Profile,*P=&Profile;
    TArray<FHostile> Bots;
    FVector GetActorLocation()const{return Feet+FVector(0,0,92);}
    FScene* GetWorld(){return &Scene;}
    const FScene* GetWorld()const{return &Scene;}
    AField* GetCapsuleComponent(){return this;}
    double GetScaledCapsuleHalfHeight()const{return 92.;}
};
FVector Heading(double Yaw)
{
    double R=Yaw*3.14159265358979323846/180.;
    return {std::cos(R),std::sin(R),0};
}
FFace CheckFaceAt(AField& F,FVector D,FVector Offset)
{
    const auto Feet=F.Feet+Offset;
    const auto P=Feet+FVector(0,0,73.);
    const auto Side=FVector::CrossProduct(FVector::UpVector,D);
    double Best=132.;
    FFace Hit;
    for(const auto& Shape:F.Scene.Obstacles.Shapes)
    {
        const auto Gap=Shape.Pos-P;
        const auto Flat=D.GetAbs();
        if(std::abs(Gap.Z)>Shape.Half.Z)continue;
        const double Distance=(Gap|D)-(Flat|Shape.Half);
        if(Distance<0.||Distance>Best||std::abs(Gap|Side)+19.>(Side.GetAbs()|Shape.Half))continue;
        Best=Distance;
        Hit={P+D*Distance,-D,Shape.Pos.Z+Shape.Half.Z-Feet.Z};
    }
    return Hit;
}
namespace Harbor
{
// LOCATE
}
TArray<FVector> Place(AField& F,FState& S)
{
// PLACEMENT
    return Used;
}
// PRESSURE

namespace Yard
{
// GATHER
bool Approach(AField& F,const FState& S,const FPlan& Plan,FVector& Focus,FVector& Feet)
{
    static constexpr double Heights[]={/* EXPORTED PEAKS */};
    static_assert(sizeof Heights/sizeof *Heights==Sites);
    const double Peak=Heights[S.Site];
// APPROACH
}
}

// DEPTH
struct FStats
{
    FStreetPlan Depth;
    int Maps=0,Limited=0,Previews=0,Bends=0,Crossings=0,Guarded=0,Exits=0;
    int Landings=0,Offers=0,Hands=0;
    int SightProbes=0,Options=0,Visible=0,Approaches=0,NoApproach=0;
    int Branches=0,Findings=0,Turns=0,Eligible=0;
    double Shortest=1.e9,Longest=0;
    std::set<int> Distinct;
    int Reach=0,Friezes=0,Containers=0,Mats=0,Outdoor=0,Views=0,Sea=0;
};
// Collision alone cannot reveal decorative cladding that would cut through a
// tool rack. Check the relief above every base plate against the actual arena
// shape batches, including non-solid trim. Leave the bedding strip embedded.
void VerifyRelief(const FYard& Geometry,const Yard::FSpot& P)
{
    const bool Wall=P.Seat==Yard::ESeat::Frieze,Rim=P.Seat==Yard::ESeat::Rim;
    const double U=Wall?118.:Rim?90.:153.,D=Wall?12.:Rim?31.:41.,H=Wall?59.:Rim?16.:22.;
    const double Z=P.Z+(Wall?0.:Rim?19.:27.);
    for(const auto& [Style,Batch]:Geometry.Batches)
    for(const auto& T:Batch)
    {
        const auto E=T.GetRotation().RotateVector(T.GetScale3D()*50.).GetAbs();
        const double W=P.U()?E.X:E.Y,Depth=P.U()?E.Y:E.X;
        if(std::abs(P.Along(T.P.X,T.P.Y))>=U+W||
           std::abs(P.Out(T.P.X,T.P.Y)-(Wall?23.:0.))>=D+Depth||
           std::abs(T.P.Z-Z)>=H+E.Z)continue;
        std::cerr<<"Decoration contact district "<<Geometry.District<<" style "<<Style
                 <<" seat "<<int(P.Seat)<<" at "<<P.X<<","<<P.Y<<","<<P.Z<<std::endl;
        std::exit(6);
    }
}
void Inspect(const FYard& Geometry,FStats& Stats,AField& F,FState& S,const TArray<FVector>& Used,unsigned Seed,int Region)
{
    const auto Plan=Yard::Select(Seed,0,Region,S.Reach,S.Site,uint32(F.LayoutSeed));
    const bool Waterway=Reaches::Coast(S.Site,Region,S.Reach)!=0;
    const auto Deck=Yard::Gather(Plan,F,Used,!Waterway);
    const auto Repeat=Yard::Gather(Plan,F,Used,!Waterway);
    assert(Deck.Total==Repeat.Total&&Deck.Total<=Yard::MaxLoose);
    assert(Deck.Total==Deck.Friezes+Deck.Containers+Deck.Edges);
    assert(!Waterway||!Deck.Edges);
    Stats.Friezes+=Deck.Friezes;
    Stats.Containers+=Deck.Containers;
    Stats.Mats+=Deck.Edges;
    Stats.Outdoor+=Deck.Total>0;
    Stats.Sea+=Waterway;
    for(int I=0;I<Deck.Total;++I)
    {
        const auto& P=Deck.Spots[I];
        const auto& Copy=Repeat.Spots[I];
        assert(P.Key==Copy.Key&&P.X==Copy.X&&P.Y==Copy.Y&&P.Z==Copy.Z);
        assert(Yard::Fits(P,F,Used,F.Scene.Map));
        VerifyRelief(Geometry,P);
        if(P.Seat==Yard::ESeat::Freight)assert(P.Z==254.5);
        if(P.Seat==Yard::ESeat::Rim)assert(std::max(std::abs(P.X),std::abs(P.Y))>10280.);
        for(int J=0;J<I;++J)
            assert(Yard::ClearOf(P,Deck.Spots[J].X,Deck.Spots[J].Y,1390.));
        for(const auto& M:Used)assert(Yard::ClearOf(P,M.X,M.Y,960.));
    }
    if(S.Reach)
    {
        FVector Focus,Feet;
        FBreadcrumbPath Walk;
        if(!Yard::Approach(F,S,Plan,Focus,Feet)||!F.Nav.Connected(Feet)||
           !Walk.Build(F.Nav,{},Feet,false)||Walk.Legs.Num()<2)
        {
            std::cerr<<"Cinder Sound landmark approach failed region "<<Region<<" site "<<S.Site
                     <<" map "<<F.LayoutSeed<<" from "<<Feet.X<<","<<Feet.Y<<std::endl;
            std::exit(5);
        }
        assert(Focus.X>FluxWorldHalf&&std::abs(Focus.Y)>6600.&&Focus.Z>1000.);
        for(int J=1;J<Walk.Legs.Num();++J)
            assert(FBreadcrumbPath::Straight(F.Nav,Walk.Legs[J-1],Walk.Legs[J]));
        ++Stats.Views;
    }
}
void Survey(FStats& Stats,unsigned Seed,int Region,int Site,bool Opening)
{
    AField F;
    FState S;S.Site=Site;S.Reach=Stats.Reach;
    const int Row=Reaches::Rotate(Region,S.Reach);
    const int Draw=FShoreMap(Seed,Row).Draw(Reaches::Tile(Site,S.Reach),Row);
    F.LayoutSeed=int(Layout(Seed,Draw));
    const int Theme=(Site%Width+Site/Width*3+Region+S.Reach*2)%4;
    FYard Yard(nullptr,F.LayoutSeed,Theme,false,false,false,false,false,false,false,Draw,
               false,false,false,false,false,true,true);
    Yard.Isles.Id=Wildcoast::Plan(Yard.District);
    if(Yard.Isles.Active())
    {
        static constexpr int Weather[]={Foundry,Orbital,Ward,Foundry,Orbital,Ward};
        Yard.Climate=Weather[Yard.Isles.Kind()];
    }
    assert(Breakshore::Coast(Yard.District)==Reaches::Coast(Site,Region,S.Reach));
    Yard.Layout();Yard.Perimeter();
    if(Yard.SkyPlan.Present())for(int Side=0;Side<4;Side++)Yard.SkyStreets(Side);
    if(Yard.RailPlan.Present())for(int Side=0;Side<4;Side++)Yard.RailSidings(Side);
    if(Yard.Service.Present())Yard.Guideway();
    F.Scene.Map=Yard.Rects;
    F.Nav.Spans=Yard.Spans;
    F.Nav.Blocked.Init(0,F.Nav.W*F.Nav.W);
    for(const auto& [Style,Batch]:Yard.Batches)if((Style&Solid)&&!(Style&HighDeck))
        for(const auto& T:Batch)
        {
            F.Nav.MarkCover(T);
            const auto E=T.GetRotation().RotateVector(T.GetScale3D()*50.).GetAbs();
            if(T.P.Z+E.Z>1)F.Scene.Obstacles.Add({T.P,E});
        }
    F.Nav.Update({});
    const auto Used=Place(F,S);
    assert(F.Nav.Connected({}));
    if(Opening)
    {
        ++Stats.Landings;
        // Repeat the Xbox fixture's approach from the initial pad.
        const FVector South(-3030.,600.,0.);
        const auto Test=FiringLane(F,South,nullptr);
        if(Test.Found()&&FiringLane(F,South,&Test.Threat).Found())++Stats.Hands;
        // The actual first order can point to any side of the landing.
        F.Feet=S.Marker[0].Pos;
        const auto Target=S.Marker[1].Pos;
        const auto Lesson=FiringLane(F,Target,nullptr);
        if(Lesson.Found())
        {
            ++Stats.Offers;
            const auto Counter=FiringLane(F,Target,&Lesson.Threat);
            assert(Counter.Found()&&F.Nav.Connected(Counter.Seat));
            assert(FBreadcrumbPath::Straight(F.Nav,F.Feet,Counter.Approach));
            assert(FBreadcrumbPath::Straight(F.Nav,Counter.Approach,Counter.Seat));
        }
        if(Seed>=75000u&&Seed<75060u)
        {
            // Test both departures while the next lamp is still live.
            // Use the standing-stance adapter here and live bolts in the game.
            bool Choice=false;
            for(int L=0;L<2;++L)
            {
                const auto Start=S.Marker[L].Pos;
                const auto Goal=S.Marker[L+1].Pos;
                F.Nav.Update(Start);
                FBreadcrumbPath Way;
                assert(Way.Build(F.Nav,Start,Goal,false)&&Way.Legs.Num()>=2);
                const auto Direction=(Way.Legs[1]-Start).GetSafeNormal2D();
                for(double Delay:{0.,.25,.50,.90})
                {
                    ++Stats.Branches;
                    F.Feet=F.Nav.OnFloor(Start+Direction*(Delay*610.));
                    if(!F.Nav.Connected(F.Feet))continue;
                    const auto Offer=FiringLane(F,Goal,nullptr);
                    if(!Offer.Found())continue;
                    const double Span=FVector::Dist2D(F.Feet,Offer.Approach)+FVector::Dist2D(Offer.Approach,Offer.Seat);
                    assert(Span<=3510.&&F.Nav.Connected(Offer.Approach)&&F.Nav.Connected(Offer.Seat));
                    assert(CheckFaceAt(F,Offer.Facing,Offer.Seat-F.Feet).Low());
                    assert(FBreadcrumbPath::Straight(F.Nav,F.Feet,Offer.Approach));
                    assert(FBreadcrumbPath::Straight(F.Nav,Offer.Approach,Offer.Seat));
                    assert(FVector::Dist2D(Offer.Threat,F.Feet)>=2220.);
                    ++Stats.Findings;
                    if(FVector::Dist2D(Offer.Approach,Offer.Seat)>5.)++Stats.Turns;
                    if(Delay==.25)Choice=true;
                }
            }
            if(Choice)++Stats.Eligible;
            F.Nav.Update({});
            // Probe a walking and sprinting departure from lamp one. These
            // are possible sightlines, not a count of actual button presses.
            const FVector Lamp=S.Marker[0].Pos;
            FBreadcrumbPath Walk;
            assert(Walk.Build(F.Nav,Lamp,Target,false)&&Walk.Legs.Num()>=2);
            const auto Step=(Walk.Legs[1]-Lamp).GetSafeNormal2D();
            int Clear=0;
            for(double Metres:{0.,2.2,3.6,5.,6.8,9.})
            {
                ++Stats.SightProbes;
                F.Feet=F.Nav.OnFloor(Lamp+Step*Metres*100.);
                if(!F.Nav.Connected(F.Feet))continue;
                const auto Lane=FiringLane(F,Target,nullptr);
                if(!Lane.Found())continue;
                ++Stats.Options;
                if(!F.Scene.Obstacles.Empty(F.Feet+FVector(0,0,163),Lane.Threat+FVector(0,0,119),.001))continue;
                if(FVector::Dist2D(Lane.Threat,F.Feet)>6800.)continue;
                const auto Return=FiringLane(F,Target,&Lane.Threat);
                assert(Return.Found()&&F.Nav.Connected(Return.Seat));
                assert(FBreadcrumbPath::Straight(F.Nav,F.Feet,Return.Approach));
                assert(FBreadcrumbPath::Straight(F.Nav,Return.Approach,Return.Seat));
                ++Stats.Visible;
                ++Clear;
            }
            if(Clear)++Stats.Approaches;
            else ++Stats.NoApproach;
        }
        return;
    }
    ++Stats.Maps;
    Stats.Distinct.insert(Yard.District);
    Inspect(Yard,Stats,F,S,Used,Seed,Region);
    for(int I=0;I<Beacons;++I)
    {
        if(I>=Gate&&!Valid(Neighbor(Site,I-Gate)))continue;
        if(I>=Gate)++Stats.Crossings;
        auto P=S.Marker[I].Pos;
        if(!F.Nav.Connected(P))
        {
            std::cerr<<"Unreachable marker "<<I<<" site "<<Site<<" district "<<Yard.District<<std::endl;
            std::exit(3);
        }
        FBreadcrumbPath Path;
        if(!Path.Build(F.Nav,{},P,false)||Path.Legs.Num()<2)
        {
            ++Stats.Limited;
            continue;
        }
        ++Stats.Previews;
        if(Path.Legs.Num()>2)++Stats.Bends;
        for(int L=1;L<Path.Legs.Num();++L)
            assert(FBreadcrumbPath::Straight(F.Nav,Path.Legs[L-1],Path.Legs[L]));
    }
    Stats.Depth.Read(F,S,Region);
    if(Risk(Site)<2)return;
    ++Stats.Guarded;
    FFluxNav Spare=F.Nav;
    S.Guide=&Spare;
    PlanFreight(F,S);
    const auto& Street=S.Freight.Street;
    if(Street.Num()<2)return;
    ++Stats.Exits;
    assert(S.Freight.Total>=32&&S.Freight.Total<=64);
    assert(FVector::Dist(Street[0],S.Marker[Cache].Pos)<1.);
    assert(FVector::Dist(Street.back(),S.Marker[Gate+S.Freight.Exit].Pos)<1.);
    assert(Valid(Neighbor(Site,S.Freight.Exit)));
    double Length=0;
    for(int I=1;I<Street.Num();++I)
    {
        assert(FBreadcrumbPath::Straight(F.Nav,Street[I-1],Street[I]));
        Length+=FVector::Dist(Street[I-1],Street[I]);
    }
    Stats.Shortest=std::min(Stats.Shortest,Length);
    Stats.Longest=std::max(Stats.Longest,Length);
}
}
void ReachSurvey(Outland::FStats& S)
{
    using namespace Outland;
    for(int R=0;R<Zones;++R)for(int Site=0;Site<Sites;++Site)Survey(S,757u,R,Site,false);
    std::cout<<"Outlands "<<S.Maps<<" plots, "<<S.Distinct.size()<<" layouts, "<<S.Crossings<<" gates, "
        <<S.Previews<<" routes, "<<S.Bends<<" bent, "<<S.Limited<<" bearing fallback, "
        <<S.Exits<<"/"<<S.Guarded<<" chases, "<<S.Shortest*.01<<" to "<<S.Longest*.01<<" metres"<<std::endl;
    assert(S.Distinct.size()==450&&S.Maps==450&&S.Previews+S.Limited==S.Maps*Gate+S.Crossings);
    assert(S.Limited==0&&S.Exits==S.Guarded);
    assert(S.Sea==30&&S.Outdoor==S.Maps&&S.Friezes>0&&S.Containers>0&&S.Mats>0);
    assert(!S.Reach||S.Views==S.Maps);
    std::cout<<"Yard "<<S.Friezes<<" wall fittings, "<<S.Containers<<" cargo roofs, "<<S.Mats<<" perimeter mats, "
        <<S.Outdoor<<" maps with loose equipment, "<<S.Sea<<" coast, "<<S.Views<<" Cinder Sound views"<<std::endl;
    S.Depth.Network();
    S.Depth.LinesAudit();
}
int main()
{
    using namespace Outland;
    FStats S;
    for(int I=0;I<60;++I)Survey(S,75000u+I,0,Home,true);
    Survey(S,757u,0,Home,true);
    std::cout<<"Cover fixtures "<<S.Hands<<"/"<<S.Landings<<", optional first-lamp detours "<<S.Offers<<std::endl;
    std::cout<<"Possible firing lanes across 60 starts: "<<S.SightProbes<<" positions, "<<S.Options
        <<" detours, "<<S.Visible<<" visible, "<<S.Approaches<<" openings with options, "
        <<S.NoApproach<<" with no visible approach"<<std::endl;
    std::cout<<"Lamp departures: "<<S.Findings<<"/"<<S.Branches<<" offers, "<<S.Turns
        <<" bends, "<<S.Eligible<<"/60 starts with a public rail at 250 ms\n";
    assert(S.Branches==480&&S.Findings>220&&S.Turns>0&&S.Eligible>=40&&S.Eligible<60);
    assert(S.SightProbes==360&&S.Approaches+S.NoApproach==60&&S.Approaches>0&&S.NoApproach>0);
    assert(S.Hands==S.Landings&&S.Offers>0);
    std::cout<<"Lantern Coast"<<std::endl;
    ReachSurvey(S);
    FStats Cinder;
    Cinder.Reach=1;
    std::cout<<"Cinder Sound"<<std::endl;
    ReachSurvey(Cinder);
    std::cout<<"Outlands survey PASS 2 reaches, 100 districts, 900 atlas draws"<<std::endl;
    return 0;
}
