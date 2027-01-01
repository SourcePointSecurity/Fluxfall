#include "LifelineConvoy.h"
#include "LifelinePrivate.h"
#include "Field.h"
#include "FarSound.h"
#include "AudioFX.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"

namespace LifelineOps
{
void FTender::Plan(AField& F,FRun& R,const TArray<FVector>& Places)
{
#if !UE_BUILD_SHIPPING
    // Comparison only for private deterministic replays.
    if(F.Test&&F.TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("ClassicLifelineRoute")))return;
#endif
    Leg.Count=RescueRoute::Stops(R.Wave);
    R.Route.Time+=RescueRoute::Budget(Leg.Count);R.Manifest.Time=R.Route.Time;
    const auto Final=R.Route.Jobs[1]==EJob::Courier?R.Site[Link]:R.Site[1];
    FRandomStream Draw(int32(R.Route.Seed^0xd717a5bu));
    TArray<FVector,TInlineAllocator<18>> Reserved;
    for(int32 I=0;I<Stations;++I)Reserved.Add(R.Site[I]);
    for(int32 K=0;K<Leg.Count;++K)
    {
        for(int32 Choice=0;Choice<2;++Choice)
        {
            const double Desired=RescueRoute::Distance(R.Wave,K,Choice!=0);
            double Best=-1.e30;
            auto& Selected=Camps[K][Choice];
            // The first two alternates are always connected, even in a
            // sparse legacy layout that lacks room for the desired span.
            Selected=R.Site[Choice?0:Pad];
            for(const FVector& At:Places)
            {
                double Apart=1.e10;
                for(const auto& Old:Reserved)Apart=FMath::Min(Apart,FVector::DistSquared2D(Old,At));
                Apart=FMath::Sqrt(Apart);
                const double Distance=K?FMath::Min(FVector::Dist2D(At,Camps[K-1][0]),
                    FVector::Dist2D(At,Camps[K-1][1])):FVector::Dist2D(At,Final);
                const double FromDock=FVector::Dist2D(At,R.Site[Pad]);
                const double Split=Choice?FVector::Dist2D(At,Camps[K][0]):4500.;
                if(Split<925.)continue;
                const double Grade=-FMath::Abs(Distance-Desired)-FMath::Max(0.,1130.-Apart)*7.-
                    FMath::Max(0.,3180.-Split)*1.28-FMath::Max(0.,(K+1==Leg.Count?5500.:1470.)-FromDock)*1.34+
                    Draw.FRandRange(-450.f,450.f);
                if(Grade>Best){Best=Grade;Selected=At;}
            }
            Reserved.Add(Selected);
        }
    }
}
void FTender::Begin(AField& F,FRun& R)
{
    if(!Leg.Count||Leg.Started)return;
    Leg.Started=true;
    Feet=F.Nav.OnFloor(Floor(F));
    const auto Behind=F.Nav.OnFloor(Feet-FRotator(0,F.GetControlRotation().Yaw,0).Vector()*211.);
    if(F.Nav.Connected(Behind)&&FBreadcrumbPath::Straight(F.Nav,Feet,Behind))Feet=Behind;
    Reference=Feet;Yaw=float((Goal()-Feet).Rotation().Yaw);
    Skiff.Build(F,Feet,RescueRoute::Tender,EJob::Courier);
    Stop[0].Build(F,Spot(0),0,EJob::Beacon);
    Stop[1].Build(F,Spot(1),RescueRoute::Depot,EJob::Courier);
    Position();
    R.NextPair=2.f;
    R.Say(TEXT("Direct is safer    /    Depot adds guards"),4.f);
}
void FTender::Position()
{
    for(int I=0;I<2;++I)
    {
        if(Stop[I].Actor.IsValid()&&Leg.Moving())Stop[I].Actor->SetActorLocation(Spot(I));
        Stop[I].Pose(0,false,false,false,0);
    }
}
void FTender::Release()
{
    Skiff.Reset();Stop[0].Reset();Stop[1].Reset();
}
void FTender::Order(AField& F,FRun& R)
{
    if(!Leg.Change())return;
    R.Optional=false;Work=0;
    R.Say(Leg.Supply?TEXT("Depot    /    Extra cargo and supplies"):TEXT("Direct    /    Rescue the crew"));
    F.Guideway.Tick(F,0,true);
    FluxSoundAtGain(F.GetWorld(),FarSound::TrackPrism,.49f);
}

static FVector RecoverySite(AField& F,FVector At)
{
    const auto Forward=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
    for(double Yaw:{147.,-147.,180.,96.,-96.})
    {
        const auto Site=F.Nav.OnFloor(At+FRotator(0,Yaw,0).RotateVector(Forward)*247.);
        if(F.Nav.Connected(Site)&&FBreadcrumbPath::Straight(F.Nav,Site,At))return Site;
    }
    return F.Nav.OnFloor(At);
}
// A tender already inside the ring can yield its parking spot. Prefer
// the open flank and leave the forward lane to the breacher. Pick once
// per manoeuvre, so a look around cannot drag the hull behind the camera.
static bool ChooseBerth(AField& F,const FRun& R,FVector Here,FVector& Slot)
{
    const auto& Boat=R.Tender;
    const auto Center=R.Site[Pad];
    const auto Away=Boat.Feet-Here;
    const auto Front=R.Extracting?R.Approach:FRotator(0,F.GetControlRotation().Yaw,0).Vector();
    for(int Turn:{-75,75,-98,98,-52,52,-130,130,-27,27,180,0})
    {
        const auto Candidate=F.Nav.OnFloor(Center+FRotator(0,Turn,0).RotateVector(Front)*282.);
        const auto Travel=Candidate-Boat.Feet;
        if(FVector::DistSquared2D(Candidate,Here)<221.*221.||
            (Away.SizeSquared2D()>60.*60.&&Away.X*Travel.X+Away.Y*Travel.Y<0.)||
            !F.Nav.Connected(Candidate))continue;
        bool Occupied=false;
        for(const auto& Ally:R.Team)
            if((Ally.Up()||Ally.Down())&&FVector::DistSquared2D(Ally.Feet,Candidate)<177.*177.)
                {Occupied=true;break;}
        if(Occupied)continue;
        for(const auto& B:F.Bots)
        {
            if(B.HP<=0||B.Cloaked||FMath::Abs(Candidate.Z-B.Pos.Z)>165.)continue;
            const double Extra=B.Stun>0?178.:346.;
            if(FVector::DistSquared2D(B.Pos,Candidate)<Extra*Extra){Occupied=true;break;}
        }
        if(Occupied||!FBreadcrumbPath::Straight(F.Nav,Boat.Feet,Candidate)||
            !Close(F,Candidate,Center,Board))continue;
        Slot=Candidate;
        return true;
    }
    return false;
}
static void YieldDeck(AField& F,FRun& R,FVector Here,float Dt)
{
    auto& Boat=R.Tender;
    const auto From=Boat.Feet;
    const auto Delta=Boat.Berth-From;
    const double Distance=Delta.Size2D();
    if(Distance<1.){Boat.Sliding=false;return;}
    const auto Step=Delta.GetSafeNormal2D()*RescueRoute::BerthStep(Distance,Dt);
    const auto To=F.Nav.OnFloor(From+Step);
    // A step that loses access to the lift, or would cut through someone
    // approaching, is a failed berth. It can never trigger a rescue winch.
    if(FVector::DistSquared2D(To,Here)<FVector::DistSquared2D(From,Here)||
       !FBreadcrumbPath::Straight(F.Nav,From,To)||!Close(F,To,R.Site[Pad],Board))
    {
        Boat.Sliding=false;Boat.BerthDelay=.4f;
        return;
    }
    Boat.Feet=Boat.Reference=To;
    Boat.Speed=float(Step.Size2D())/Dt;
    Boat.Yaw=float(FMath::FixedTurn(double(Boat.Yaw),Delta.Rotation().Yaw,Dt*182.));
    if(Distance<=Step.Size2D()+.1)Boat.Sliding=false;
}
// This only changes the representation. A blocked tender remains a
// target at its actual location, even under a player or a folded camera.
static bool DeckObscures(AField& F,const FTender& Boat,FVector Here)
{
    const auto Hub=Boat.Feet+FVector(0,0,62);
    const auto Heading=FRotator(0,Boat.Yaw,0);
    const auto Gap=Heading.UnrotateVector(Here-Hub);
    if(RescueRoute::Covers(Gap.X,Gap.Y,Gap.Z,Boat.LowProfile,false))return true;
    if(Gap.SizeSquared2D()>635.*635.)return false;
    if(const auto* PC=Cast<APlayerController>(F.GetController()))
    {
        FVector Camera;FRotator Look;
        PC->GetPlayerViewPoint(Camera,Look);
        const auto End=Here+FVector(0,0,121);
        const auto ClosePoint=FMath::ClosestPointOnSegment(Hub,Camera,End);
        const auto Local=Heading.UnrotateVector(ClosePoint-Hub);
        if(RescueRoute::Covers(Local.X,Local.Y,Local.Z,Boat.LowProfile,true))return true;
    }
    return false;
}
void FTender::Trail(AField& F,FRun& R,float Dt)
{
    const bool Dock=R.Manifest.Stage==EStage::Lift;
    const bool Ready=Dock||Leg.Moving();
    const auto Here=Floor(F);
    const auto Camp=Dock?R.Site[Pad]:Goal();
    const bool Loading=Leg.Moving()&&Leg.Chosen;
    const double Gap=FVector::Dist2D(Here,Feet);
    Returning=Ready&&!Loading&&RescueRoute::Return(Returning,Gap);
    Check-=Dt;
    if(Check<=0)
    {
        const auto Previous=Blocker;
        Check=.15f;Blocker.Reset();
        if(Ready&&!Loading)
        {
            double Closest=332.*332.;
            for(const auto& B:F.Bots)
            {
                const double D=FVector::DistSquared2D(B.Pos,Feet);
                if(B.HP<=0||B.Cloaked||B.Stun>0||D>=Closest||FMath::Abs(B.Pos.Z-Feet.Z)>165.)continue;
                if(!Clear(F,Feet+FVector(0,0,89),Wildhunt::Aim(B)))continue;
                Closest=D;Blocker=B.Actor;
            }
        }
        if(Previous!=Blocker&&Blocker.IsValid())R.Team[1].Think=0;
    }
    Paused=Ready&&!Loading&&Find(F,Blocker)>=0;
    const bool Finish=Dock&&Close(F,Here,Camp,Board);
    const bool Parked=Dock&&Close(F,Feet,Camp,Board);
    // Close the last metres at the lift. A player circling inside the
    // landing area cannot inadvertently drag a parked tender out again.
    const FVector Destination=Finish?Camp:Here;
    const bool Advancing=Ready&&!Loading&&!Parked&&!Paused&&
        (!Close(F,Feet,Destination,Finish?125.:246.));
    Speed=0;
    if(Advancing)
    {
        const auto D=Destination-Feet;
        const auto Way=FBreadcrumbPath::Straight(F.Nav,Feet,Destination)?D.GetSafeNormal2D():F.Nav.Direction(Feet);
        const auto Pace=RescueRoute::Travel(R.Wave,!Returning);
        const auto Before=Feet;
        for(int Y:{0,29,-29,65,-65})
        {
            const FVector Step=FRotator(0,Y,0).RotateVector(Way)*FMath::Min(double(Pace*Dt),D.Size2D());
            const FVector NextFeet=F.Nav.OnFloor(Feet+Step);
            if(!FBreadcrumbPath::Straight(F.Nav,Feet,NextFeet))continue;
            Feet=NextFeet;break;
        }
        Speed=float(FVector::Dist2D(Before,Feet))/Dt;
        Travelled+=Speed*Dt;
        if(Speed>10.f)Yaw=float(FMath::FixedTurn(double(Yaw),(Feet-Before).Rotation().Yaw,Dt*182.));
        if(FVector::DistSquared2D(Feet,Reference)>102.*102.){Reference=Feet;Slow=0;}
        else Slow+=Dt;
        // Never skip an attack, a loading stop or a job. Only an actual
        // failed walk can call the recovery winch at the operator's feet.
        if(Slow>2.75f)
        {
            F.Flare(Feet+FVector(0,0,62),FLinearColor(.19f,1.72f,2.3f),151,.32f,1,1.1f);
            Feet=Reference=RecoverySite(F,Here);Slow=0;++Recoveries;
            R.Say(TEXT("Winch clear    /    Tender reconnected"));
            F.Flare(Feet+FVector(0,0,62),FLinearColor(.19f,1.72f,2.3f),151,.32f,1,1.1f);
        }
    }
    else{Reference=Feet;Slow=0;}
    Arrived=Dock&&Close(F,Feet,Camp,Board);
    BerthDelay=FMath::Max(0.f,BerthDelay-Dt);
    if(Dt>0.f&&RescueRoute::Slide(Parked&&Arrived,Finish,Paused||Returning,Sliding,Gap))
    {
        if(!Sliding&&BerthDelay<=0)
        {
            Sliding=ChooseBerth(F,R,Here,Berth);
            BerthDelay=.4f;
        }
        if(Sliding)YieldDeck(F,R,Here,Dt);
    }
    else Sliding=false;
    LowProfile=DeckObscures(F,*this,Here);
    Skiff.Tow(F.Age,Feet,Yaw,Speed,Paused||Returning,LowProfile);
    for(int I=0;I<2;++I)Stop[I].Pose(F.Age,Leg.Moving()&&I==int(Leg.Supply),true,false,0);
    Beam-=Dt;
    if(Ready&&Beam<=0)
    {
        Beam=.115f;
        const auto A=Feet+FVector(0,0,68),B=Here+FVector(0,0,39);
        if(Gap>180.&&Gap<2550.&&Clear(F,A,B))
            F.TraceLight(A,B,Paused||Returning?0:1,Paused||Returning?2.f:1.f,.135f);
    }
}

void FTender::Advance(AField& F,FRun& R,float Dt)
{
    if(!Leg.Started)return;
    Trail(F,R,Dt);
    if(!Leg.Moving())return;
    const auto Here=Floor(F),Site=Goal();
    const bool OnFoot=Close(F,Here,Site,Reach),Near=Close(F,Feet,Site,960.);
    const auto Job=Kind(R.Route.Seed);
    if(!Leg.Chosen)
    {
        if(!OnFoot||!Near||Paused||R.InDetour()||!Leg.Commit())return;
        if(Leg.Supply)R.Manifest.Time+=RescueRoute::ExtraTime;
        const int32 Guards=1+int(Leg.Supply)+int(R.Wave>=5)+int(Road::Final(R.Wave));
        for(int32 I=0;I<Guards;++I)
        {
            const int32 Before=F.Bots.Num();
            // A single visible guard controls the release latch. Reinforcing
            // it with stock troops cannot consume the officer's actor handle.
            R.Arrival(F,I==0?(R.Wave<3?16:Road::Lead(R.Wave,Leg.Done%4)):I==1?2:I==2?7:1);
            if(F.Bots.Num()<=Before)continue;
            auto& B=F.Bots.Last();
            if(I==0)
            {
                Patrol=B.Actor;B.Marked=35.f;B.HP=B.Max=B.Max*(Leg.Supply?3.65f:2.65f);
            }
            for(int Attempt=0;Attempt<14;++Attempt)
            {
                const double YawAt=F.GetControlRotation().Yaw+I*114.+(Attempt%2?1.:-1.)*29.*(Attempt/2);
                const auto At=F.Nav.OnFloor(Site+FRotator(0,YawAt,0).Vector()*R.Random.FRandRange(1230.f,2180.f));
                if(!F.Nav.Connected(At)||FVector::DistSquared2D(At,Here)<1050.*1050.||
                   FMath::Abs(At.Z-Site.Z)>145.||!Clear(F,At+FVector(0,0,96),Site+FVector(0,0,98)))continue;
                B.Pos=B.Prev=At;B.Actor->SetActorLocation(B.At(85));
                B.Attack=FMath::Max(B.Attack,1.08f);break;
            }
            F.Flare(B.At(70),FLinearColor(2.1f,.63f,.17f),120,.45f,1,1.14f);
        }
        R.Team[2].Think=0;
        R.Say(Leg.Supply?TEXT("Depot locked    /    +23 s    /    Ambush"):TEXT("Crew located    /    Break the escort"),2.7f);
        R.NextPair=2.95f;
        FluxSoundAtGain(F.GetWorld(),FarSound::FirstJob,.52f);
    }
    const bool Enemy=Find(F,Patrol)>=0;
    bool Deliver=OnFoot;
    if(Job==RescueRoute::EWork::Relay)
    {
        if(OnFoot&&!Leg.Embarked)
        {
            int Nearby=0;
            for(const auto& A:R.Team)if(A.Up()&&Close(F,A.Feet,Site,Reach+150.))++Nearby;
            Work=FMath::Min(1.f,Work+Dt*(1.f+Nearby*Road::BeaconBoost(R.Wave))/8.5f);
            if(Work>=1.f)Leg.Embarked=true;
        }
    }
    else if(Job==RescueRoute::EWork::Winch)
    {
        if(OnFoot&&!Leg.Embarked&&Work==0.f)
        {
            Work=.5f;
            R.Say(TEXT("Medic aboard    /    Return to tender"),2.7f);
        }
        Deliver=Close(F,Here,Feet,228.);
        if(Work>=.5f&&Deliver)Leg.Embarked=true;
    }
    else if(!Enemy)Leg.Embarked=true;
    const bool Supply=Leg.Supply;
    if(!Leg.Complete(Deliver,Near,Enemy))return;
    Patrol.Reset();Work=0;R.Manifest.Power();
    if(Supply)
    {
        ++R.Manifest.Load;R.Manifest.Power();F.FillMag();
        for(int32 I=0;I<Wing;++I)
        {
            auto& A=R.Team[I];
            if(!A.Up())continue;
            A.HP=FMath::Min(A.Max,A.HP+.35f*A.Max);A.Ammo=Magazine(I);A.Reload=0;
        }
        F.HP=FMath::Min(F.P->MaxHP(),F.HP+.28f*F.P->MaxHP());
    }
    if(Leg.Delivered())R.Say(TEXT("Crew safe aboard    /    Warden inbound"),3.1f);
    else R.Say(Supply?TEXT("Crew aboard    /    +1 cargo and resupply"):TEXT("Crew aboard    /    +1 radio charge"),3.1f);
    F.Burst(Feet+FVector(0,0,81),20,true);
    FluxSoundAtGain(F.GetWorld(),FarSound::AllyBack,.66f);
    Position();F.Guideway.Tick(F,0,true);
}

FVector FTender::Target(const AField& F,const FRun& R)const
{
    if(Paused)
    {
        const int32 Pick=Find(F,Blocker);
        if(Pick>=0)return F.Bots[Pick].Pos;
    }
    if(Returning)return Feet;
    if(!Leg.Moving())return R.Site[Pad];
    if(Leg.Chosen)
    {
        const int32 Pick=Find(F,Patrol);
        if(Pick>=0)return F.Bots[Pick].Pos;
        if(Kind(R.Route.Seed)==RescueRoute::EWork::Winch&&Work>0)return Feet;
    }
    return Goal();
}
FString FTender::Task(const FRun& R)const
{
    if(Paused)return TEXT("Clear the tender");
    if(Returning)return TEXT("Regroup at tender");
    if(!Leg.Moving())return TEXT("Guide tender to lift");
    if(Leg.Chosen)
    {
        if(Patrol.IsValid())return TEXT("Defeat marked guard");
        switch(Kind(R.Route.Seed))
        {
        case RescueRoute::EWork::Relay:return TEXT("Power rescue relay");
        case RescueRoute::EWork::Winch:return TEXT("Deliver the medic");
        default:return TEXT("Collect the crew");
        }
    }
    return FString::Printf(TEXT("Stop %d/%d    %s"),Leg.Done+1,Leg.Count,
        Leg.Supply?TEXT("Lead to depot"):TEXT("Lead to crew"));
}
FString FTender::Hint(const FRun& R)const
{
    if(Paused)return TEXT("Defeat the attacker blocking the skiff");
    if(Returning)return TEXT("Follow the tether back to your skiff");
    if(!Leg.Moving())return TEXT("Lead the skiff into the green ring");
    if(Leg.Chosen)
    {
        if(Patrol.IsValid())return TEXT("Mark the guard to focus fire");
        if(Kind(R.Route.Seed)==RescueRoute::EWork::Relay)return TEXT("Hold the ring with your squad");
        if(Kind(R.Route.Seed)==RescueRoute::EWork::Winch)return TEXT("Take the medic to your skiff");
        return TEXT("Return to the rescue ring");
    }
    return Leg.Supply?TEXT("Ambush    /    +1 freight and resupply"):TEXT("Depot +1    D-pad Right, X    /    M, C");
}
}
