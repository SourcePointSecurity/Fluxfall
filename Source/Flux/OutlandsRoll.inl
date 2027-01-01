// Included in namespace Outland, alongside the usual vault and cover probes.
namespace RollPath
{
struct FSeat
{
    FVector Feet,Normal;
    double Cost;
};

// Do the search only on the dash edge. The map supplies candidate faces;
// the same physics probes as an ordinary attach make the final decision.
static bool Find(AField& F,const FFace& From,const FVector& Dir,FCoverRoll& Transfer)
{
    auto* World=F.GetWorld();
    const auto* Capsule=F.GetCapsuleComponent();
    const double Radius=Capsule->GetScaledCapsuleRadius(),Half=Capsule->GetScaledCapsuleHalfHeight();
    const FVector Up=FVector::UpVector;
    const FVector Start=F.GetActorLocation(),Feet=Start-Up*Half;
    const FVector Look=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
    const FCollisionQueryParams Probe(NAME_None,false,&F);
    const auto Body=FCollisionShape::MakeCapsule(float(Radius),float(Half-1.));
    auto ClearLane=[&](const FVector& A,const FVector& B)
    {
        return !World->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,Body,Probe);
    };
    auto FloorAt=[&](FVector Point,FVector& Ground)
    {
        FHitResult Floor;
        if(!World->LineTraceSingleByChannel(Floor,Point+Up*53.,Point-Up*55.,ECC_Pawn,Probe)||
           Floor.bStartPenetrating||Floor.ImpactNormal.Z<.83)return false;
        Ground=Floor.ImpactPoint;
        return FMath::Abs(Ground.Z-Feet.Z)<=43.&&FMath::Abs(F.Nav.OnFloor(Ground).Z-Ground.Z)<32.;
    };
    TArray<FSeat,TInlineAllocator<32>> Choices;
    auto Offer=[&](FVector Point,const FVector& Normal)
    {
        // Keep a deliberate backward dodge. Landing with our back to this
        // face would immediately trigger the normal turn-away release.
        if((Look|Normal)>.67||(Dir|Normal)>.56)return;
        Point.Z=Feet.Z;
        const FVector Goal=Point+Normal*(Radius+10.);
        const FVector Delta=Goal-Feet;
        const double Reach=Delta.Size2D();
        if(Reach<FCoverRoll::MinReach||Reach>FCoverRoll::MaxReach)return;
        const double Along=(Delta|Dir)/Reach;
        if(Along<.845)return;
        for(const auto& Seat:Choices)
            if(FVector::DistSquared2D(Seat.Feet,Goal)<19.*19.&&(Seat.Normal|Normal)>.97)return;
        const double Score=Reach+(1.-Along)*1700.+(1.-(From.Normal|Normal))*46.;
        Choices.Add(FSeat{Goal,Normal,Score});
    };
    const FVector Forward=FVector::ForwardVector,Right=FVector::RightVector;
    for(const auto& Rail:FluxMap(World))
    {
        if(Rail.Kind>1||Rail.Center.Z+Rail.Half.Z<Feet.Z+70.||Rail.Center.Z-Rail.Half.Z>Feet.Z+74.||
           FMath::Abs(Rail.Center.X-Feet.X)>Rail.Half.X+805.||FMath::Abs(Rail.Center.Y-Feet.Y)>Rail.Half.Y+805.)continue;
        for(const FVector& Axis:{Forward,Right})
        {
            const auto N=((Feet-Rail.Center)|Axis)>0.?Axis:-Axis;
            const FVector Side=FVector::CrossProduct(Up,N);
            const double Edge=FMath::Abs(Rail.Half|Side)-44.;
            if(Edge<0.)continue;
            const FVector Face=Rail.Center+N*FMath::Abs(Rail.Half|N);
            const double Distance=FMath::Clamp((Face-Feet)|Dir,FCoverRoll::MinReach,FCoverRoll::MaxReach);
            const double Aim=FMath::Clamp((Feet+Dir*Distance-Face)|Side,-Edge,Edge);
            Offer(Face+Side*Aim,N);
        }
    }
    // A freestanding rail may have no atlas footprint. Scan the gap beside
    // the current wall as well as faces that intersect the requested heading.
    auto Cast=[&](FVector A,FVector B)
    {
        FHitResult Hit;
        if(!World->LineTraceSingleByChannel(Hit,A,B,ECC_Pawn,Probe)||Hit.bStartPenetrating||
           FMath::Abs(Hit.ImpactNormal.Z)>.17)return;
        Offer(Hit.ImpactPoint,Hit.ImpactNormal.GetSafeNormal2D());
    };
    const FVector Belt=Feet+Up*73.;
    for(double Angle:{0.,-9.,9.,-19.,19.,-29.,29.})
        Cast(Belt,Belt+Dir.RotateAngleAxis(Angle,Up)*(FCoverRoll::MaxReach+Radius+16.));
    for(double Step=216.;Step<=FCoverRoll::MaxReach;Step+=54.)
    {
        const auto P=Belt+Dir*Step;
        Cast(P+From.Normal*82.,P-From.Normal*196.);
    }
    Choices.StableSort([](const FSeat& A,const FSeat& B){return A.Cost<B.Cost;});
    for(const auto& Seat:Choices)
    {
        FVector Ground;
        if(!FloorAt(Seat.Feet,Ground))continue;
        const FVector End=Ground+Up*(Half+2.);
        const FVector Toward=-Seat.Normal;
        const FFace Wall=CheckFaceAt(F,Toward,Ground-Feet);
        if(!Wall.Good()||(Wall.Normal|Seat.Normal)<.97||
           FMath::Abs(((End-Wall.Point)|Wall.Normal)-Radius-10.)>5.)continue;
        // The navigation grid reserves 54 cm around walls. Check the next
        // cell on this side when the 34 cm capsule is closer to the wall.
        if(!F.Nav.Connected(Ground)&&(!F.Nav.Connected(Ground+Seat.Normal*64.)||
           !ClearLane(End,End+Seat.Normal*64.)))continue;
        const double Length=FVector::Dist2D(Start,End);
        const int32 Steps=FMath::Clamp(int32(FMath::CeilToInt(Length/37.)),2,FCoverRoll::Capacity-1);
        if((From.Normal|Seat.Normal)>.965&&FMath::Abs((Wall.Point-From.Point)|Seat.Normal)<42.)
        {
            // A long uninterrupted panel or its narrow construction seam
            // is still the same wall. Preserve the ordinary evade here.
            int32 Open=0;
            for(int32 I=1;I<Steps&&Open<2;++I)
            {
                const FVector P=FMath::Lerp(From.Point,Wall.Point,double(I)/Steps);
                Open=World->LineTraceTestByChannel(P+Seat.Normal*18.,P-Seat.Normal*18.,ECC_Pawn,Probe)?0:Open+1;
            }
            if(Open<2)continue;
        }
        const FVector Side=FVector::CrossProduct(Up,(End-Start).GetSafeNormal2D());
        const FVector Bow=(From.Normal+Seat.Normal)*15.;
        Transfer.Path[0]=Start;
        bool Safe=true;
        for(int32 I=1;I<=Steps;++I)
        {
            const double T=double(I)/Steps;
            const FVector P=FMath::Lerp(Feet,Ground,T)+Bow*(4.*T*(1.-T));
            FVector Mid,Left,RightFoot;
            if(!FloorAt(P,Mid)||!FloorAt(P-Side*(Radius*.54),Left)||!FloorAt(P+Side*(Radius*.54),RightFoot)||
               FMath::Abs(Left.Z-RightFoot.Z)>21.){Safe=false;break;}
            const auto& Previous=Transfer.Path[I-1];
            const FVector Center=Mid+Up*(Half+2.);
            if(FMath::Abs(Center.Z-Previous.Z)>16.||!ClearLane(Previous,Center)){Safe=false;break;}
            Transfer.Path[I]=Center;
        }
        if(!Safe)continue;
        Transfer.Steps=Steps;
        Transfer.EntryYaw=Look.Rotation().Yaw;
        Transfer.RunYaw=(End-Start).Rotation().Yaw;
        Transfer.Facing=Toward;
        Transfer.Age=Transfer.Settle=0.f;
        Transfer.Duration=float(.47+.00031*Length);
        return true;
    }
    return false;
}

static void Tick(AField& F,FState& S,float Dt)
{
    auto& T=S.Roll;
    auto* Movement=F.GetCharacterMovement();
    Movement->StopMovementImmediately();
    F.ConsumeMovementInputVector();
    auto Abort=[&]()
    {
        ReleaseCover(F,S);
        S.Free=.14f;
        FluxSoundAtGain(F.GetWorld(),FarSound::Collision,.29f);
    };
    if(F.Slip.IsTethered()||F.Slip.Riding()||F.Blades.Active())return Abort();
    T.Age=FMath::Min(T.Duration,T.Age+FMath::Clamp(Dt,0.f,.06f));
    const FVector Next=T.At(T.Fraction());
    // Repeat the real capsule sweep during travel. Never force an endpoint
    // after a gate, prop or other blocker closes the lane.
    FHitResult Hit;
    F.SetActorLocation(Next,true,&Hit);
    if(Hit.bBlockingHit||FVector::DistSquared(F.GetActorLocation(),Next)>4.)return Abort();
    if(T.Age<T.Duration)return;
    const auto Face=CheckFace(F,T.Facing);
    FHitResult Floor;
    const FVector Feet=Next-FVector::UpVector*F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if(!Face.Good()||(Face.Normal|T.Facing)>-.97||
       !F.GetWorld()->LineTraceSingleByChannel(Floor,Feet+FVector(0,0,9.),Feet-FVector(0,0,9.),
           ECC_Pawn,FCollisionQueryParams(NAME_None,false,&F))||Floor.ImpactNormal.Z<.83)return Abort();
    T.Age=-1.f;
    T.Settle=.22f;
    Movement->SetMovementMode(MOVE_Walking);
    S.Candidate=S.Wall=Face;
    S.InCover=true;
    S.Release.Reset();
    S.Recheck=S.Seam=S.Free=S.BlockedVault=0.f;
    FluxSoundAtGain(F.GetWorld(),FarSound::AttachCover,.41f);
}
}
