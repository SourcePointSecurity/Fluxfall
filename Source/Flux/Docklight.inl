// Inside Outland. Each job has the same contact foot. Charging the
// lantern turns the crown by half a revolution and lifts it 14 cm.
namespace Harbor
{
static void FitLantern(AActor& A,FMarker& M,int32 Index,bool Done)
{
    M.Drum=Mesh(A,TEXT("docklight_drum"));
    M.Dial=Mesh(A,TEXT("docklight_cage"),FVector(0,0,138));
    M.Crown=Mesh(A,TEXT("docklight_vane"),FVector(0,0,Done?195.:181.),1.,Index*40.);
    M.Crown->SetCastShadow(false);
    M.Dial->SetCastShadow(false);
    auto* L=NewObject<UPointLightComponent>(&A);
    L->SetupAttachment(A.GetRootComponent());
    L->SetRelativeLocation(FVector(24,0,117));
    L->SetMobility(EComponentMobility::Movable);
    L->SetCastShadows(false);
    L->SetVolumetricScatteringIntensity(.085f);
    L->SetAttenuationRadius(292.f);
    L->SetLightColor(Done?FLinearColor(.2f,1.f,.83f):FLinearColor(1.f,.52f,.15f));
    L->SetIntensity(0.f);
    L->RegisterComponent();
    M.LocalLight=L;
    M.Lit=Done;
}
}

void DriveLights(AField& F,FState& S)
{
    const bool Quiet=F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25;
    const auto At=F.GetActorLocation();
    for(int32 I=0;I<Beacons;++I)
    {
        auto& M=S.Marker[I];
        auto* Star=M.Finial.Get();
        if(!Star)continue;
        const bool Still=Quiet||FVector::DistSquared2D(M.Pos,At)>4800.*4800.;
        const FRotator Spin(0,(Still?0.:F.Age*46.)+I*53.,0);
        if(I>=3||!M.Crown.IsValid())
        {
            Star->SetRelativeRotation(Spin);
            continue;
        }
        const bool Done=S.Paid(F.P->OutlandsTaken)||(S.Task&Bit(I))!=0;
        const double D=FVector::Dist2D(M.Pos,At);
        const bool Detail=D<4800.;
        const double Fill=S.Point==I&&!S.ClaimAt(I)?S.Hold/Channel(S.Kind):0.;
        const auto Pose=Docklight::Pose(F.Age,Fill,Done,Quiet||!Detail,I);
        if(Detail||M.Lit!=Done||M.Detail)
        {
            Star->SetRelativeLocationAndRotation(FVector(0,0,Pose.Lift+39.),Spin);
            M.Crown->SetRelativeLocationAndRotation(FVector(0,0,Pose.Lift),FRotator(0,Pose.Turn,0));
            if(auto* Dial=M.Dial.Get())Dial->SetRelativeRotation(FRotator(0,0,Pose.Rock));
        }
        if(auto* Light=M.LocalLight.Get())
        {
            if(M.Lit!=Done)Light->SetLightColor(Done?FLinearColor(.2f,1.f,.83f):FLinearColor(1.f,.52f,.15f));
            const float Value=F.OutputCab.Applied.Compact?0.f:float(Docklight::Energy(D,Pose.Intensity,F.OutputCab.Applied.Flash));
            if(FMath::Abs(Value-M.Watts)>1.f||(Value==0.f&&M.Watts>0.f))
            {
                M.Watts=Value;
                Light->SetIntensity(Value);
            }
        }
        M.Lit=Done;
        M.Detail=Detail;
    }
}

void ScreenLights(const AField& F,FState& S,const FMinimalViewInfo& View)
{
    if(!S.Active)return;
    const auto At=F.GetActorLocation();
    for(int I=0;I<3;++I)
    {
        auto& M=S.Marker[I];
        if(!M.Drum.IsValid())continue;
        // Measure both ends and the entire spring arm, not just the lens.
        // Raised walkways and bridges passing overhead must not hide it.
        const FVector Foot=M.Pos+FVector(0,0,16);
        const FVector Top=M.Pos+FVector(0,0,257);
        FVector LensOnBoom,Closest;
        const auto Body=At+FVector(0,0,38);
        FMath::SegmentDistToSegmentSafe(View.Location,Body,Foot,Top,LensOnBoom,Closest);
        const bool Hidden=Docklight::Screened(FMath::PointDistToSegmentSquared(View.Location,Foot,Top),
            FMath::PointDistToSegmentSquared(At,Foot,Top),FVector::DistSquared(LensOnBoom,Closest),M.CutAway);
        if(Hidden==M.CutAway)continue;
        M.CutAway=Hidden;
        M.Drum->SetHiddenInGame(Hidden);
        if(auto* Dial=M.Dial.Get())Dial->SetHiddenInGame(Hidden);
        if(auto* Crown=M.Crown.Get())Crown->SetHiddenInGame(Hidden);
        if(auto* Star=M.Finial.Get())Star->SetHiddenInGame(Hidden);
        if(auto* Halo=M.Halo.Get())Halo->SetHiddenInGame(Hidden);
    }
}
