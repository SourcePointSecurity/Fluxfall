#include "Outlands.h"
#include "OutlandsPrivate.h"
#include "Field.h"
#include "BreadcrumbPath.h"

namespace Outland
{
FVector ChartPosition(const AField& F,const FState& S,int32 Pin)
{
    // The courier's next pad is the destination. Its moving hull appears
    // independently on the map so the player can return to it as needed.
    if(S.Kind==EJob::Courier&&Pin>=0&&Pin<3)return S.Marker[Pin].Pos;
    return Destination(F,S,Pin);
}

static void ReadStreets(const AField& F,FSurvey& Route,int32 Pin,FVector Target,double Tolerance)
{
    const auto& Nav=F.Nav;
    const auto Start=Nav.OnFloor(F.GetActorLocation());
    const auto End=Nav.OnFloor(Target);
    if(Route.Ready()&&Route.Pin==Pin&&Route.Start.Equals(Start,Tolerance)&&Route.End.Equals(End,Tolerance))return;
    Route.Pin=Pin;
    Route.Start=Start;Route.End=End;
    Route.Steps.Reset();Route.Metres=0;
    // Read the player-centred flow, never the reverse guidance flood.
    // During a district preview neither field may change as focus moves.
    auto Project=[&](const FVector& At,FVector& Point)
    {
        if(Nav.Connected(At)){Point=At;return true;}
        const int32 Index=Nav.ProjectTarget(At);
        if(Index<0)return false;
        Point=Nav.Site(Index);
        return FVector::DistSquared(Point,At)<128.*128.&&Nav.Connected(Point);
    };
    FVector A,B;
    if(!Project(Start,A)||!Project(End,B))return;
    FBreadcrumbPath Path;
    if(!Path.Build(Nav,A,B,false)||Path.Legs.Num()<2)return;
    double Length=FVector::Dist(Start,A)+FVector::Dist(End,B);
    for(int32 K=1;K<Path.Legs.Num();++K)
    {
        const FVector& P=Path.Legs[K-1];
        const FVector& Q=Path.Legs[K];
        if(!FBreadcrumbPath::Straight(Nav,P,Q))return;
        Length+=FVector::Dist(P,Q);
    }
    Route.Metres=float(Length*.01);
    Route.Steps=MoveTemp(Path.Legs);
}

void Survey(const AField& F,FState& S)
{
    const int32 Pin=FMath::Clamp(S.MapPin,0,Beacons-1);
    ReadStreets(F,S.Preview,Pin,ChartPosition(F,S,Pin),5.);
}

// Chart previews are deliberately separate. Moving a map cursor while
// paused must never change the active route, pathfinding or HUD target.
void TrackStreet(const AField& F,FState& S,float Dt)
{
    if(F.Menu||F.Chart||!F.Ready||F.Dead||F.Clear||F.Wait>0.f||Dt<=0.f)return;
    if(S.Current<0||S.Current>=Beacons)
    {
        S.Street.Steps.Reset();
        S.Street.Pin=INDEX_NONE;
        S.StreetAge=0.f;
        return;
    }
    const FVector Here=F.GetActorLocation(),End=Destination(F,S,S.Current);
    S.StreetAge-=Dt;
    if(S.Street.Pin==S.Current&&S.StreetAge>0.f&&FVector::DistSquared2D(S.Street.Start,Here)<280.*280.&&
        FVector::DistSquared2D(S.Street.End,End)<280.*280.)return;
    S.StreetAge=.20f;
    ReadStreets(F,S.Street,S.Current,End,64.);
}
}
