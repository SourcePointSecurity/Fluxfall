// The launch rails and both types of transport are reserved all the way
// through their swept bounds. No change to collision, nav or generator RNG.
namespace FluxArena
{
static void BreezeSills(FYard& Yard,const FluxAir::FCanopy& Sky,FluxDriftAir::FChoice& Found)
{
    // The gameplay rain mask deliberately ignores thin trim. For mechanical
    // clearance rasterize those aerials, decorative pipes and struts into a
    // local temporary mask too. Never feed these stamps back to weather.
    FluxAir::FCanopy Trim;
    Trim.Clear();
    for(const auto& Pair:Yard.Batches)
    {
        if(Pair.Key&(LocalFx|Moving|ConvoyPass))continue;
        for(const auto& T:Pair.Value)
        {
            const auto At=T.GetLocation();
            const auto H=T.GetScale3D().GetAbs()*50.;
            if(At.Z+H.X+H.Y+H.Z<470.||At.Z-H.X-H.Y-H.Z>1870.)continue;
            const auto Q=T.GetRotation();
            const auto Half=Q.GetAxisX().GetAbs()*H.X+Q.GetAxisY().GetAbs()*H.Y+Q.GetAxisZ().GetAbs()*H.Z;
            if(At.Z+Half.Z>470.&&At.Z-Half.Z<1870.)Trim.Stamp(At,Half,false);
        }
    }
    auto Occupied=[&](FVector P)
    {
        if(Trim.Ceiling(P,181.)>P.Z+117.)return true;
        if(Yard.RailPlan.Present()&&FMath::Abs(Yard.RailPlan.Track.Local(P).Y)<1060.)return true;
        if(Yard.SkyPlan.Present()&&FMath::Abs(Yard.SkyPlan.Axis.Local(P).Y)<845.)return true;
        for(const auto& Lane:Yard.Reach.Lanes)
        {
            const auto Q=Lane.Local(P);
            if(Q.X>-450.&&Q.X<4000.&&FMath::Abs(Q.Y)<825.)return true;
        }
        if(Yard.Service.Present())
            for(int K=0;K<96;++K)
                if(FVector::DistSquared2D(P,Yard.Service.Point(K*(Yard.Service.Length()/96.)))<1490.*1490.)return true;
        return false;
    };
    for(const auto& Pair:Yard.Batches)
    {
        if(!(Pair.Key&Solid)||Pair.Key&(HighDeck|Round|TicketProxy|Moving|LocalFx|ConvoyPass))continue;
        for(const auto& Item:Pair.Value)
        {
            const auto Raw=Item.GetScale3D().GetAbs()*50.;
            if(Raw.X<207.||Raw.Y<207.)continue;
            const auto Q=Item.GetRotation();
            const auto X=Q.GetAxisX().GetAbs();
            if(Q.GetAxisZ().Z<.999999||FMath::Max(X.X,X.Y)<.999999)continue;
            Found.Inspect(Sky,Item.GetLocation(),Q.RotateVector(Raw).GetAbs(),Occupied);
        }
    }
}
}
