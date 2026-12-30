#include "ThunderRun.h"
#include "DistrictProbe.h"
#include "Field.h"
#include "FurnacebackVisual.h"
#include "RayvoltVisual.h"
#include "PursuitLoot.h"
#include "ThunderSite.h"
#include "AudioFX.h"
#include "Campaign.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

namespace FluxContact
{
bool Path(AField*,FVector,FVector);
bool GroundPath(AField*,FVector,FVector);
}

namespace Thunder
{
const TCHAR* Name(int K){return K==Furnaceback?TEXT("FURNACEBACK"):TEXT("RAYVOLT");}
const TCHAR* Prompt(const FHostile& B)
{
    const auto& S=B.Pursuit;
    if(S.Relay>0)
    {
        if(S.Quick)return TEXT("CHAIN   /   DOUBLE EYE DAMAGE");
        if(S.Grounded)return TEXT("GROUNDED   /   +35%   /   SINGLE CAST");
        if(CanEarth(S))return S.Broken>0&&S.Relay>=EyeTime-ComboTime?
            TEXT("SHOOT EYE NOW   /   DOUBLE DAMAGE"):TEXT("SHOOT EYE   /   CANCEL DUAL CAST");
        return S.Kind==Furnaceback?TEXT("RAYVOLT NEXT   /   AIM FOR EYE"):
                                   TEXT("FURNACEBACK NEXT   /   AIM FOR EYE");
    }
    if(S.Fused&&S.Charging)
    {
        if(S.Mapped&&!S.InDanger)return TEXT("DUAL CAST   /   SAFE   /   HOLD HERE");
        return S.Kind==Furnaceback?TEXT("DUAL   /   CLEAR RING OR HIT VENT"):
                                   TEXT("DUAL   /   STRAFE OUT OR HIT COIL");
    }
    if(S.Arrival>0.f)return S.Kind==Furnaceback?TEXT("SHOOT THE LIT VENT TO INTERRUPT"):TEXT("SHOOT THE LIT COIL TO INTERRUPT");
    if(S.Broken>0.f)return TEXT("STAGGERED   /   AIM FOR THE EYE   +35%");
    if(S.Charging)
    {
        if(S.Kind==Furnaceback)
            return S.InDanger?TEXT("FIRE RING   /   LEAVE BAND OR HIT VENT"):
                S.Mapped?TEXT("CAULDRON   /   SAFE   /   STAY OR HIT VENT"):TEXT("CAULDRON   /   HOLD CENTER OR HIT VENT");
        return S.Mapped&&!S.InDanger?TEXT("CROSSWIRE   /   HOLD GAP OR HIT COIL"):
            TEXT("MOVE DIAGONALLY OR HIT THE COIL");
    }
    if(S.Rush>0.f)return TEXT("GET CLEAR OF THE LANE");
    if(S.Convergence&&!S.Tell)
    {
        if(S.Fused)return TEXT("DUAL CAST NEXT   /   WATCH THE FLOOR");
        if(S.Grounded)return TEXT("GROUNDED   /   SINGLE CAST NEXT");
    }
    if(!S.Tell)return S.Kind==Furnaceback?TEXT("NEXT CHARGE   /   WATCH THE VENTS"):TEXT("NEXT CHARGE   /   WATCH THE COILS");
    if(S.Kind==Furnaceback)
        return S.Pattern==1?TEXT("HOOFPRINT   /   HIT VENT OR LEAVE RINGS"):
            S.Pattern==2?TEXT("KILN   /   HIT VENT OR MOVE SIDEWAYS"):TEXT("STAMPEDE   /   HIT VENT OR SIDESTEP");
    return S.Pattern==1?TEXT("FORK   /   HIT COIL OR STRAFE"):
        S.Pattern==2?TEXT("DIVE   /   HIT COIL OR SIDESTEP"):TEXT("STORM   /   HIT COIL OR LEAVE RINGS");
}
bool Eligible(const AField& F)
{
    if(!F.P||!F.Ready||F.Practice||F.Proof.Active||F.HasBoss||F.Story||F.Vigil.Active||
       F.Dungeon.Active()||F.Aviary.Active()||F.Summit.Active()||F.Lantern.Active()||
       F.Estuary.Active()||F.Opera.Active()||F.Redoubt.Active()||F.Passage.Active()||
       F.P->Wave<2||!F.BossPending)return false;
    switch(F.P->JourneyId)
    {
    case 0:return true;
    case 1:return F.Trek.Mode(F)&&!F.Trek.Pending&&F.Trek.Room==F.P->Wave&&Driftbound::Signed(*F.P);
    case 2:return F.Swarm.Active(F)&&F.Swarm.District==F.P->Wave&&F.Swarm.Clock.Surge==1&&!F.Swarm.Clock.Rest;
    default:return false;
    }
}
Wildhunt::FBodySample Sample(const FHostile& B,int Slot)
{
    FVector At{};float Size=0;
    if((B.Pursuit.Kind==Furnaceback?FurnacebackVisual::Body(B,Slot,At,Size):RayvoltVisual::Body(B,Slot,At,Size))&&
        Size>0&&!At.ContainsNaN())return {At,Size,Slot==0||(B.Pursuit.Tell>0&&Slot==B.Pursuit.Side)};
    return {B.At(121),58.f,false};
}
FVector Aim(const FHostile& B)
{
    return Sample(B,B.Pursuit.Tell>0?B.Pursuit.Side:0).Center;
}
void Pose(AField& F,FHostile& B,float Dt,float Speed)
{
    if(B.Pursuit.Kind==Furnaceback)FurnacebackVisual::Pose(F,B,Dt,Speed);
    else RayvoltVisual::Pose(F,B,Dt,Speed);
}
void Release(FHostile& B)
{
    if(B.Pursuit.Convergence)
    {
        FurnacebackVisual::Release(B);
        RayvoltVisual::Release(B);
    }
    else if(B.Pursuit.Kind==Furnaceback)FurnacebackVisual::Release(B);
    else if(B.Pursuit.Kind==Rayvolt)RayvoltVisual::Release(B);
}

namespace Detail
{
FVector Up(double Z){return FVector(0,0,Z);}
void Speak(AField& F,int Id,FVector At,float Volume=.52f){FluxWorldSound(F.GetWorld(),Id,At,Volume,6200.f);}
FVector Tip(const FHostile& B,int Side)
{
    return B.Pursuit.Kind==Furnaceback?FurnacebackVisual::Tip(B,Side):RayvoltVisual::Tip(B,Side);
}
bool Open(AField& F,FVector A,FVector B,int K)
{
    if(!FSite::Road(F.Nav,A,B,K))return false;
    const double R=Radius(K),H=K==Furnaceback?285.:336.;
    const FVector Raise=Up(H*.5+9.);
    const auto Solid=FCollisionShape::MakeBox(FVector(R,R,H*.5));
    FCollisionQueryParams Q(SCENE_QUERY_STAT(ThunderClear),false,&F);
    return A.Equals(B,.01)?!F.GetWorld()->OverlapBlockingTestByChannel(A+Raise,FQuat::Identity,ECC_Visibility,Solid,Q):
        !F.GetWorld()->SweepTestByChannel(A+Raise,B+Raise,FQuat::Identity,ECC_Visibility,Solid,Q);
}
bool Pad(AField& F,int K,FVector P,const FHostile* Self)
{
    const auto Origin=F.GetActorLocation();
    const double D=FVector::DistSquared2D(Origin,P);
    if(D<1250.*1250.||D>3380.*3380.||FMath::Abs(Origin.Z-P.Z)>684.)return false;
    if(!FSite::Room(F.Nav,P,K))return false;
    for(const auto& B:F.Bots)
        if(&B!=Self&&FVector::DistSquared2D(P,B.Pos)<425.*425.)return false;
    return FluxContact::Path(&F,Origin+Up(51.),P+Up(151.))&&Open(F,P,P,K);
}
bool Find(AField& F,FRun& R,const FHostile* Self)
{
    const FVector From=F.Nav.OnFloor(F.GetActorLocation());
    const double Heading=F.GetControlRotation().Yaw;
    const int Round=R.Attempts++;
    for(int I=0;I<14;++I)
    {
        const FVector P=F.Nav.OnFloor(FSite::Try(From,Heading,Round,I));
        if(Pad(F,R.Convergence?Rayvolt:R.Kind,P,Self)){R.Beacon=P;return true;}
    }
    return false;
}
void Glyph(AField& F,FVector P,int K,float T)
{
    const int Paint=K==Furnaceback?2:0;
    for(int I=0;I<4;++I)
    {
        const auto Axis=FRotator(0,45.+90.*I,0).Vector();
        const auto Edge=P+Axis*(184.+(1.-T)*38.)+Up(10.);
        F.TraceLight(Edge,Edge+Up(56.+T*153.),Paint,5.f,.15f);
        F.TraceLight(Edge,Edge-Axis*65.,Paint,5.f,.15f);
    }
}
bool Deploy(AField& F,FRun& R)
{
#if defined(UE_BUILD_SHIPPING) && !UE_BUILD_SHIPPING
    DistrictProbe::FScope TraceHunt(DistrictProbe::Hunt,R.Kind);
#endif
    FHostile B{};
    B.Pursuit.Kind=R.Kind;B.Type=R.Kind==Furnaceback?13:14;
    B.Pos=B.Prev=R.Beacon;B.Scale=1.f;
    B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
    B.Pursuit.Arrival=1;
    B.Pursuit.Stormfront=R.Stormfront;
    const float Reinforcement=R.Stormfront?StormScale(R.Wave):1.f;
    B.HP=B.Max=Life(R.Kind,R.Wave)*Reinforcement*(F.ChallengeTier>0?Tempest::Rules(F.ChallengeTier).MobHP:1.f);
    B.Actor=F.GetWorld()->SpawnActor<AActor>();
    if(!IsValid(B.Actor))return false;
    auto* Root=NewObject<USceneComponent>(B.Actor);
    Root->SetCanEverAffectNavigation(false);
    B.Actor->SetRootComponent(Root);Root->RegisterComponent();
    B.Actor->SetActorEnableCollision(false);
    B.Actor->SetActorLocationAndRotation(B.Pos,FRotator(0,B.Turn,0));
    if(!(R.Kind==Furnaceback?FurnacebackVisual::Bind(F,B):RayvoltVisual::Bind(F,B)))
    {
        Release(B);B.Actor->Destroy();return false;
    }
    if(R.Convergence)
    {
        R.Convergence=PrepareTwin(F,B,R);
        if(R.Convergence)
        {
            B.Pursuit.Convergence=true;
            B.HP=B.Max=B.Max*RelayLife;
        }
    }
    Pose(F,B,0,0);
    Speak(F,R.Kind==Furnaceback?824:834,B.At(153),.66f);
    F.Bots.Add(MoveTemp(B));
    return true;
}
}

// Called before the normal or Swarm scheduler. Only a live duel or a
// bounded safe-arrival search can borrow the arrival slot. Never decrement
// Left, consume the map RNG or release a pending Swarm portal early.
bool FRun::Stop(AField& F,float Dt)
{
    if(State==3||!F.P)return false;
    if(Active())
    {
        const int I=F.Bots.IndexOfByPredicate([](const FHostile& B){return B.Pursuit.Kind!=0;});
        if(I<0){Front={};State=3;return false;}
        if(Withdraw||SightLost>12.f||!Eligible(F))
        {
            Retire(F,I);return false;
        }
        return true;
    }
    if(!Eligible(F)||Dt<=0||F.Dead||F.Clear||F.HP<=0)return false;
    // A convoy fight already occupies the main warning lane. Leave the
    // pursuit ticket untouched and keep ordinary arrivals flowing. We get
    // another chance before the scheduler advances the surge on a clear.
    if(F.Opening.Giants.Kind!=ConvoyGiants::EKind::None&&!F.Opening.Giants.Down)return false;
    const auto& P=*F.P;
    const int Base=((P.Wave-1)/8)*8;
    const int First=P.JourneyId==1?4:FluxRun::NextBoss(F.Seed,Base+1)-Base;
    const int K=Scheduled(uint32(P.CampaignSeed),P.Wave,First);
    if(!K)return false;
    const bool Horde=P.JourneyId==2;
    const int Total=Horde?Endless::Quota(P.Wave,1):FOpeningRanks::Regulars(P.Wave);
    const int Issued=Horde?F.Swarm.Clock.Issued:Total-F.Left;
    if(Issued<Window(P.Wave,Total)||F.Swarm.Pending||F.Left<=0)return false;
    if(State==4)
    {
        // A low bridge or closed interior can hide every valid site.
        // Keep ordinary waves moving and try once more after a real exit.
        if(FVector::DistSquared(F.GetActorLocation(),PreviousPlayer)<520.*520.)return false;
        State=0;Attempts=12;Track=9.f;
    }
    if(F.Skiff.IsRunning()||F.Rescue.Run.Escort()||F.Foundry.Heat.Work())
    {
        State=0;Clock=0;return false;
    }
    const bool Crowd=F.Bots.Num()>ActiveLimit(P.Wave)||F.Bots.ContainsByPredicate([](const FHostile& B){
        return B.Caravan.Kind||B.Patrol.Kind||B.Boss();
    });
    if(Crowd)
    {
        Track+=Dt;
        return Track<9.f;
    }
    Kind=K;Wave=P.Wave;
    Stormfront=StormTicket(uint32(P.CampaignSeed),Wave,First,P.JourneyId);
    // Reserve the wider envelope for the whole fight. If no such site
    // opens, spend the remaining retries on the original single ticket.
    Original=Kind;
    if(State==0)Convergence=Attempts<6&&Converges(uint32(P.CampaignSeed),Wave,First,P.JourneyId);
    Pulse=Fall(Pulse,Dt);
    if(State==0)
    {
        Retry=Fall(Retry,Dt);
        if(Retry>0)return true;
        if(Attempts==12&&Track<9.f){
            State=4;PreviousPlayer=F.GetActorLocation();return false;
        }
        if(Attempts>=24){State=3;return false;}
        if(!Detail::Find(F,*this,nullptr)){Retry=.125f;return true;}
        State=1;Clock=Alert;Pulse=0;
        if(!Announced){FluxSoundAtGain(F.GetWorld(),Convergence?880:Stormfront?879:844,.46f);Announced=true;}
    }
    Clock=Fall(Clock,Dt);
    if(Pulse<=0)
    {
        Pulse=.105f;
        Detail::Glyph(F,Beacon,K,1.f-Clock/Alert);
    }
    if(Clock>0)return true;
    if(!Detail::Pad(F,Convergence?Rayvolt:K,Beacon,nullptr)){State=0;return true;}
    State=Detail::Deploy(F,*this)?2:3;
    Track=0;Attempts=0;Pulse=0;
    return Active();
}

void FRun::Retire(AField& F,int Index)
{
    auto& B=F.Bots[Index];
    if(Front.Mask){Extinguish(B);Front={};}
    Release(B);
    Standby={};
    if(Convergence)Kind=Original;
    if(IsValid(B.Actor))B.Actor->Destroy();
    F.Bots.RemoveAtSwap(Index);
    F.Spawn=FMath::Max(F.Spawn,1.15f);
    State=3;
}
void FRun::Down(AField& F,int Index)
{
    auto& B=F.Bots[Index];
    if(!Active()||B.Pursuit.Kind!=Kind||B.HP>0)return;
    const FVector At=B.At(128);
    const int Count=B.Pursuit.Breaks;
    const bool Earned=!Withdraw&&F.HP>0&&!F.Dead&&!F.Clear&&Eligible(F)&&F.P->Wave==Wave;
    Detail::Speak(F,Convergence?885:Kind==Furnaceback?833:843,At,.64f);
    if(F.OutputCab.Applied.Flash>25)
    {
        F.Burst(At,F.Tune[6]>.5f?18:5,Kind==Rayvolt);
        if(Kind==Furnaceback)F.Pyro.Fire(F,B.Pos,119.f);
        else F.Pyro.Arc(F,At+Detail::Up(95),B.Pos,1.3f,true);
    }
    Retire(F,Index);
    if(Earned)
    {
        FinalBreaks=Count;
        Victory=true;
        if(F.P->PursuitWave<Wave&&!F.P->ReadOnly())
        {
            PursuitLoot::Claim(F,Kind,Count,At);
            if(F.P->PursuitWave==Wave)FluxSoundAtGain(F.GetWorld(),847,.4f);
        }
    }
}
namespace Detail
{
static void Pass(FHostile& B)
{
    auto& S=B.Pursuit;
    if(!S.Convergence)return;
    S.Quick=S.Grounded=S.Fused=false;
    S.Relay=Handoff;
}
}
bool FRun::Cut(AField& F,FHostile& B,int Slot)
{
    if(!Active()||B.Pursuit.Kind!=Kind||B.HP<=0||F.Dead||F.HP<=0)return false;
    auto& S=B.Pursuit;
    // ShotCredit supplies the physical socket of a direct critical shot.
    // Wing shots, status effects, splash damage and pet fire cannot bank it.
    if(Slot==0&&Convergence&&CanEarth(S))
    {
        S.Quick=S.Broken>0&&S.Relay>=EyeTime-ComboTime;
        S.Grounded=true;++Grounds;
        Cycle.Recovering=FMath::Max(Cycle.Recovering,S.Relay);
        S.Broken=Cycle.Recovering/Recover;
        S.Hit=1;
        B.Exposure=Cycle.Recovering;
        Detail::Speak(F,882,Sample(B,0).Center,.57f);
        return true;
    }
    if(!Cycle.Cut(S,Slot))return false;
    Detail::Pass(B);
    if(Front.Mask){Extinguish(B);Front={};}
    B.Wind=0;B.Exposure=Recover;B.Strike=0;
    auto At=Sample(B,Slot).Center;
    Detail::Speak(F,Kind==Furnaceback?831:841,At,.65f);
    if(F.OutputCab.Applied.Flash>25)
    {
        if(Kind==Furnaceback)F.Pyro.Fire(F,At,43,FVector::UpVector,false);
        else F.Pyro.Arc(F,At,Sample(B,0).Center,.6f);
    }
    return true;
}

namespace Detail
{
bool SiteAt(AField& F,FVector Where,FVector& At)
{
    At=F.Nav.OnFloor(Where);
    if(!F.Nav.Walkable(At)||FMath::Abs(At.Z-Where.Z)>48.)return false;
    // Decline a warning on unsupported terrain or over a hole. Zone
    // projects down from this floor only, including on layered maps.
    FHitResult Floor;
    return F.GetWorld()->LineTraceSingleByChannel(Floor,At+Up(42),At-Up(32),ECC_Visibility,
        FCollisionQueryParams(NAME_None,false,&F))&&!Floor.bStartPenetrating&&
        FMath::Abs(Floor.ImpactPoint.Z-At.Z)<20.;
}
// Reject gaps, sharp height changes and inaccessible tiers. A slope may
// legitimately rise by more than a metre from one end to the other.
bool Support(AField& F,const FFront& Lock,FVector Point,FVector& Floor)
{
    Floor=F.Nav.OnFloor(Point);
    const double Rise=FMath::Abs(Floor.Z-Lock.Origin.Z);
    if(Rise>10.+.52*FVector::Dist2D(Point,Lock.Origin))return false;
    return SiteAt(F,Floor,Floor);
}
bool Screen(AField& F,const FHostile& B,FVector AimAt)
{
    const FVector From=B.At(147),Port=Tip(B,0);
    return FluxContact::Path(&F,From,Port)&&FluxContact::Path(&F,Port,AimAt)&&
           FluxContact::Path(&F,From,AimAt);
}
// Give the existing projectiles right of way. Also repeat this test at
// contact because another shooter may have released after the lock.
bool CrossingFire(const AField& F,FVector At)
{
    return F.Bolts.ContainsByPredicate([&](const auto& Round)
    {
        if(Round.Life<=0.f)return false;
        const FVector End=Round.Pos+Round.Velocity*FMath::Min(.42f,Round.Life);
        return FMath::PointDistToSegmentSquared(At,Round.Pos,End)<108.*108.;
    });
}
bool Latch(AField& F,FHostile& B,FFront& Map)
{
    const int K=B.Pursuit.Kind;
    Map={};
    Map.Axis=(B.Lock-B.Pos).GetSafeNormal2D();
    if(Map.Axis.IsNearlyZero()||!SiteAt(F,B.Lock,Map.Origin)||
        !Screen(F,B,Map.Origin+Up(90.)))return false;
    Map.Fused=B.Pursuit.Fused;
    for(bool Extra:{false,true})
    {
      if(Extra&&!Map.Fused)break;
      for(int I=0;I<Map.Cells(K,Extra);++I)
      {
        const auto Q=Map.Shape(K,I,Extra);
        FVector Mean=FVector::ZeroVector;
        bool OK=true;
        for(auto Corner:Q.P)
        {
            FVector Point;
            if(!Support(F,Map,Map.Local(Corner),Point)){OK=false;break;}
            Mean+=Point*.25;
        }
        if(!OK)continue;
        FVector Mid;
        if(!Support(F,Map,Mean,Mid)||!FluxContact::Path(&F,Map.Origin+Up(72),Mid+Up(72)))continue;
        (Extra?Map.Echo:Map.Mask)|=1<<I;
      }
    }
    if(Map.Fused&&!Map.Echo)
    {
        // A missing secondary surface gives the player a reprieve. Keep
        // the recessed primary border exactly where it passed validation.
        B.Pursuit.Fused=false;
    }
    if(!Map.Mask||(K==Rayvolt&&!(Map.Mask&1)))return false;
    return Project(F,B,Map);
}
void BurstFront(AField& F,FHostile& B,FRun& R)
{
    const bool Forge=R.Kind==Furnaceback;
    const auto& Map=R.Front;
    ++R.Bursts;
    const FVector Here=F.GetActorLocation();
    FVector At;
    // One release for all panes. Check actual visibility again so a blind,
    // moved target, deck change or simultaneous danger can invalidate it.
    if(Map.Inside(R.Kind,Here)>=0&&Support(F,Map,Here,At)&&
       FMath::Abs(Here.Z-At.Z-92.)<108.&&Screen(F,B,Here)&&
       FluxContact::Path(&F,Map.Origin+Up(72),Here)&&
       F.Zones.IsEmpty()&&!F.Squad.Orb.Active()&&F.SinceHit>.42f&&!CrossingFire(F,Here))
    {
        F.TakeHit(StormPower(R.Wave,F.P->MaxHP()),false,{ImpactCue::EKind::Blast,Map.Origin-Here});
    }
    if(F.OutputCab.Applied.Flash<=25)return;
    const int Limit=F.Tune[6]>.5f?3:1;
    int Count=0;
    for(int I=0;I<Panes(R.Kind)&&Count<Limit;++I)
    {
        const int Cell=Forge?(I*5)%12:I;
        if(!(Map.Mask&(1<<Cell)))continue;
        const auto FaceAt=Map.Shape(R.Kind,Cell,false);
        FVector Point;
        if(!Support(F,Map,(Map.Local(FaceAt.P[0])+Map.Local(FaceAt.P[2]))*.5,Point))continue;
        if(!Screen(F,B,Point+Up(64)))continue;
        if(Forge)F.Pyro.Fire(F,Point,58,FVector::UpVector,false);
        else F.Pyro.Arc(F,Point+Up(85),Point+Up(6),.65f);
        ++Count;
    }
    // One answering spark only, on a visible and verified secondary pane.
    for(int I=0;Map.Echo&&I<Map.Cells(R.Kind,true);++I)
    {
        if(!(Map.Echo&(1<<I)))continue;
        const auto Q=Map.Shape(R.Kind,I,true);
        FVector Point;
        if(!Support(F,Map,(Map.Local(Q.P[0])+Map.Local(Q.P[2]))*.5,Point)||
           !Screen(F,B,Point+Up(64)))continue;
        if(!Forge)F.Pyro.Fire(F,Point,48,FVector::UpVector,false);
        else F.Pyro.Arc(F,Point+Up(85),Point+Up(6),.65f);
        break;
    }
}
bool Rings(AField& F,FHostile& B)
{
    const auto& S=B.Pursuit;
    const bool Forge=S.Kind==Furnaceback;
    const bool Stomp=S.Pattern==1;
    const int Count=F.P->Wave<=4?2:S.Enraged?4:3;
    const auto Ahead=(B.Lock-B.Pos).GetSafeNormal2D();
    const FVector Across(-Ahead.Y,Ahead.X,0.);
    const int Sign=S.Side==1?1:-1;
    const auto Origin=B.At(144);
    int Out=0;
    for(int I=0;I<Count;++I)
    {
        const auto Axis=Stomp?-Ahead:Forge?Ahead:Across*Sign;
        const int Step=Stomp?I:I==2?-1:I==3?2:I;
        FVector At;
        if(!SiteAt(F,B.Lock+Axis*(Step*(Stomp?350.:430.)),At)||
           !FluxContact::Path(&F,Origin,At+Up(46.)))continue;
        if(Stomp&&!FluxContact::GroundPath(&F,B.Pos,At))continue;
        const auto Port=Tip(B,Stomp?1+I%2:0);
        if(!FluxContact::Path(&F,Origin,Port)||!FluxContact::Path(&F,Port,At+Up(62.)))continue;
        const float Fuse=(Stomp?.79f:.94f)+.16f*I;
        F.Zone(At+Up(30),Stomp?211.f:179.f,Power(F.P->Wave,F.P->MaxHP(),Stomp?15.f:13.f),Fuse);
        auto& Z=F.Zones.Last();
        Z.Element=Forge?Sunforge::EMark::Fire:Sunforge::EMark::Storm;
        Z.Thunder=true;
        ++Out;
        if(!I&&F.OutputCab.Applied.Flash>25)
        {
            if(Forge)F.Pyro.Fire(F,Port,61.f,FVector::UpVector,false);
            else F.Pyro.Arc(F,Port,Port+Up(96),.84f,true);
        }
    }
    return Out>0;
}
bool Fork(AField& F,FHostile& B)
{
    int Count=0;
    const int Pairs=B.Enraged&&F.P->Wave>=6?2:1;
    const auto Axis=(B.Lock-B.Pos).GetSafeNormal2D();
    const FVector Across(-Axis.Y,Axis.X,0);
    for(int I=-Pairs;I<=Pairs;++I)
    {
        const auto Origin=B.At(154),Port=Tip(B,I==0?0:I<0?1:2);
        const auto Point=B.Lock+Up(93)+Across*(I*219.);
        if(!FluxContact::Path(&F,Origin,Port)||!FluxContact::Path(&F,Port,Point)||
           (Port-Point).SizeSquared()<265.*265.)continue;
        F.Bolt(Port,Point,FanSpeed,Power(F.P->Wave,F.P->MaxHP(),11.f));
        F.Bolts.Last().Thunder=true;
        if(!I&&F.OutputCab.Applied.Flash>25)F.Pyro.Arc(F,Port,Port+(Point-Port).GetSafeNormal()*155.,.45f);
        ++Count;
    }
    return Count>0;
}

bool Lane(AField& F,FHostile& B,FRun& R)
{
    R.Start=B.Pos;
    if(FVector::DistSquared2D(B.Pos,B.Lock)<640.*640.)return false;
    auto Delta=B.Lock-B.Pos;Delta.Z=0;
    const auto Ahead=Delta.GetSafeNormal();
    const double Length=FMath::Min(Delta.Size()+410.,R.Kind==Furnaceback?1680.:1900.);
    if(Length<Delta.Size()-60.)return false;
    for(int I=0;I<=4;++I)
    {
        if(Length-I*110.<Delta.Size()-55.)break;
        R.End=F.Nav.OnFloor(B.Pos+Ahead*(Length-I*110.));
        if(Open(F,R.Start,R.End,R.Kind))return true;
    }
    return false;
}
void Mark(AField& F,FRun& R,FHostile& B)
{
    if(R.Pulse>0)return;
    R.Pulse=.12f;
    const int Paint=R.Kind==Furnaceback?2:0;
    const auto Source=Sample(B,B.Pursuit.Side).Center;
    const auto Axis=(B.Lock-B.Pos).GetSafeNormal2D();
    const FVector Across(-Axis.Y,Axis.X,0);
    if(Rush(R.Kind,B.Pursuit.Pattern))
    {
        for(double Side:{-1.,1.})
        {
            const auto Offset=Across*(Side*118.)+Up(12);
            F.TraceLight(R.Start+Offset,R.End+Offset,Paint,6,.15f);
            for(double J:{.35,.70})
            {
                const auto Spot=R.Start+(R.End-R.Start)*J+Offset;
                F.TraceLight(Spot,Spot-Axis*105.-Across*Side*46.,Paint,5,.15f);
            }
        }
    }
    if(!FluxContact::Path(&F,F.GetActorLocation(),Source))return;
    for(double Sign:{-1.,1.})
    {
        const auto V=Across*Sign;
        const auto A=Source+V*52.;
        F.TraceLight(A,A-V*18.+Up(17),1,4,.15f);
        F.TraceLight(A,A-V*18.-Up(17),1,4,.15f);
    }
}
}

void FRun::Tick(AField& F,FHostile& B,float Dt)
{
    using namespace Detail;
    if(!Active()||Withdraw||Dt<=0||B.HP<=0||F.HP<=0)return;
    auto& S=B.Pursuit;
    bool Forge=Kind==Furnaceback;
    Cycle.Advance(S,Dt);
    B.Flash=Fall(B.Flash,Dt);
    B.Stun=Fall(B.Stun,Dt);
    B.Disrupt=Fall(B.Disrupt,Dt);
    B.Strike=Cycle.Swing;
    B.Exposure=Cycle.Recovering;
    Pulse=Fall(Pulse,Dt);
    Retry=Fall(Retry,Dt);
    Focus=Fall(Focus,Dt);
    Track=Fall(Track,Dt);
    const FVector Here=F.GetActorLocation(),Floor=F.Nav.OnFloor(Here),Old=B.Pos;
    const double D=FVector::Dist2D(B.Pos,Here);
    const auto Forward=(Here-B.Pos).GetSafeNormal2D();
    const FVector Right(-Forward.Y,Forward.X,0);
    const bool Sees=D<3420.&&FluxContact::Path(&F,B.At(147),Here);
    const bool LaneActive=Cycle.Crossing>0;
    if((S.Broken<=0||S.Relay>0)&&!LaneActive&&!Cycle.Locked&&!S.Strike)
        B.Turn=FMath::FixedTurn(B.Turn,float(Forward.Rotation().Yaw),180.f*Dt);

    if(!S.Enraged&&B.HP<=B.Max*.5f)
    {
        B.Enraged=S.Enraged=true;
        if(!S.Broken&&!S.Tell&&!LaneActive)Speak(F,845,B.At(146),.45f);
    }

    if(S.Relay>0)
    {
        const bool First=S.Relay>EyeTime;
        S.Relay=Fall(S.Relay,Dt);
        if(First&&S.Relay<=EyeTime)
        {
            // Keep the outgoing release pose, then target the incoming eye.
            // The recoil/exposure clock is shared across the two rigs.
            S.Side=S.Pattern=0;
            if(ChangeForm(F,B,*this))
            {
                ++Changes;
                Speak(F,881,B.At(156),.45f);
            }
            else
            {
                // The transfer hook restores a complete single-form rig.
                // If that too vanished, do not simulate a ghost attacker.
                S.Fused=S.Grounded=S.Convergence=Convergence=false;
                Grounds=Changes=0;
                S.Relay=0;
                Cycle.Cancel(S,.72f);
                if(Withdraw)return;
            }
            Forge=Kind==Furnaceback;
        }
        if(S.Relay<=0&&Convergence)
        {
            // No attack may survive a transfer or share its simulation step.
            Cycle.Cancel(S,.34f);
            Cycle.Recovering=S.Broken=B.Exposure=0;
            S.Quick=false;
            S.Fused=!S.Grounded;
            if(S.Fused)Speak(F,883,B.At(144),.49f);
        }
    }
    else if(LaneActive)
    {
        const double T=Cycle.Move(S,Dt);
        const auto To=F.Nav.OnFloor(Start+(End-Start)*T);
        if(Open(F,B.Pos,To,Kind))
        {
            B.Pos=To;
            const auto Delta=Here-PreviousPlayer;
            // A moving capsule can traverse both rails between two samples.
            // Sweep in relative space, ignoring teleports and authored warps.
            const auto Prior=Delta.Size2D()<190.?Old+Delta:Old;
            if(!Cycle.Hit&&FMath::Abs(Here.Z-Old.Z-91.)<89.&&
               FMath::PointDistToSegmentSquared(Here,FVector(Prior.X,Prior.Y,Here.Z),FVector(To.X,To.Y,Here.Z))<118.*118.&&
               FluxContact::Path(&F,B.At(88),Here))
            {
                Cycle.Hit=true;
                F.TakeHit(Power(Wave,F.P->MaxHP(),Forge?17.f:14.f),false,{ImpactCue::EKind::Charge,Start-End});
            }
            if(Pulse<=0)
            {
                Pulse=.105f;
                if(F.OutputCab.Applied.Flash>25)
                {
                    if(Forge)F.Pyro.Fire(F,Old,40);
                    else F.Pyro.Arc(F,Old+Up(84),To+Up(28),.6f);
                }
            }
        }
        else Cycle.Crossing=0;
        if(!Cycle.Crossing)
        {
            S.Rush=0;
            Speak(F,Forge?830:840,B.At(83),.4f);
        }
    }
    else if(Cycle.Winding>0)
    {
        const bool Finished=Cycle.TickTell(S,Dt,B.WindMax);
        B.Wind=Cycle.Winding;
        if(!Cycle.Locked&&(!Sees||B.Disrupt>0))
        {
            B.Wind=0;Cycle.Cancel(S,.75f);
        }
        else
        {
            if(!Cycle.Locked)
            {
                B.Lock=Floor;
                if(S.Tell>=(S.Charging?StormLatch:.52f))
                {
                    Cycle.Locked=1;
                    if(S.Charging)
                    {
                        if(!Latch(F,B,Front))
                        {
                            // On an unsupported lip, lose this attack. Never
                            // deal invisible damage or fire a substitute shot.
                            Front={};
                            B.Wind=0;
                            Cycle.Cancel(S,.72f);
                        }
                        else
                        {
                            S.Mapped=true;
                            Speak(F,878,Front.Origin,.40f);
                        }
                    }
                }
            }
            if(S.Mapped)
                S.InDanger=Sees&&Front.Inside(Kind,Here)>=0&&FMath::Abs(Here.Z-Floor.Z-92.)<108.&&
                    FMath::Abs(Floor.Z-Front.Origin.Z)<=10.+.52*FVector::Dist2D(Here,Front.Origin);
            if(S.Tell)Mark(F,*this,B);
            if(Finished&&S.Mapped)
            {
                BurstFront(F,B,*this);
                Extinguish(B);Front={};
                Speak(F,S.Fused?884:Forge?875:877,B.At(146),.48f);
                Cycle.Release(S,Wave);
                Pass(B);
                B.Strike=Cycle.Swing;++BeatCount;Pulse=0;
            }
            else if(Finished&&S.Tell)
            {
                bool Shot=false;
                if(Rush(Kind,S.Pattern))Shot=Open(F,B.Pos,End,Kind);
                else Shot=!Forge&&S.Pattern==1?Fork(F,B):Rings(F,B);
                if(Shot)
                {
                    const int Sound=Forge?(S.Pattern==1?826:S.Pattern==2?828:826):
                        (S.Pattern==1?836:S.Pattern==2?838:836);
                    Speak(F,Sound,B.At(149),.48f);
                    Cycle.Release(S,Wave);
                    B.Strike=Cycle.Swing;++BeatCount;Pulse=0;
                }
                else Cycle.Cancel(S,.72f);
            }
        }
    }
    else if(Cycle.Age>=Grace&&!S.Broken&&!S.Strike&&!B.Stun)
    {
        // Idle drift and local nav are conservative. A monster this broad
        // cannot squeeze through a narrow exit simply because a pawn can.
        if(!Sees||D>1550.||D<580.||Kind==Rayvolt)
        {
            const auto Course=!Sees?F.Nav.Direction(B.Pos):D>1550.?Forward:D<580.?-Forward:Right*(Cycle.Index&1?1.:-1.);
            const double Speed=Sees&&D>=580.&&D<=1550.?90.:194.;
            if(Track<=0&&!Course.IsNearlyZero())
            {
                auto Next=F.Nav.OnFloor(B.Pos+Course*Speed*Dt);
                if(Open(F,B.Pos,Next,Convergence?Rayvolt:Kind))B.Pos=Next;
                else Track=.17f;
            }
        }
        const bool Clear=Sees&&D<3380.&&F.SinceHit>.37f&&F.Bind<=0&&B.Disrupt<=0&&
            !F.Squad.Orb.Active()&&!F.Bots.ContainsByPredicate([](const FHostile& Other){return !Other.Boss()&&Other.Wind>0&&Wildhunt::New(Other.Type);})&&F.Zones.IsEmpty();
        const bool SpecialNow=Convergence||Due(Stormfront,Cycle.Index);
        // Pause the opening while a nearby projectile approaches.
        const bool Screened=SpecialNow&&Cycle.Available()&&CrossingFire(F,Here);
        if(Clear&&!Screened&&Cycle.Available()&&FMath::Abs(FMath::FindDeltaAngleDegrees(B.Turn,float(Forward.Rotation().Yaw)))<20.f)
        {
            int P=SpecialNow?(Forge?2:3):Choose(Kind,Cycle.Index,S.Enraged);
            B.Lock=Floor;
            if(Rush(Kind,P)&&!Lane(F,B,*this))P=Forge?2:3;
            if(Forge&&P==1&&(D>1480.||!FluxContact::GroundPath(&F,B.Pos,Floor)))P=2;
            Cycle.Start(S,P,Wave);
            S.Charging=SpecialNow;
            if(Convergence)S.Side=1+(((Changes/2)+Kind)&1);
            if(SpecialNow)Cycle.Winding=S.Fused?2.62f:StormTime(Kind);
            B.Wind=B.WindMax=Cycle.Winding;
            if(Rush(Kind,P))Cycle.Locked=1;
            Pulse=0;
            if(SpecialNow)Speak(F,Forge?874:876,B.At(138),.49f);
            else Speak(F,Forge?(P==1?825:P==2?827:829):(P==1?835:P==2?837:839),B.At(138));
            if(Cycle.Index==1)FluxSoundAtGain(F.GetWorld(),846,.34f);
        }
    }

    // A real blind approach can rejoin with a full visible warning.
    // Do not repeatedly jump an opponent that is hiding behind cover.
    // If every approach stays blocked, retire without granting loot.
    SightLost=Sees?0.f:SightLost+Dt;
    if(Sees||S.Tell||LaneActive||S.Broken||S.Relay>0)Announce=0;
    else if(SightLost>4.f&&Retry<=0&&Resets<3)
    {
        if(!Announce)
        {
            if(Find(F,*this,&B)){Announce=Alert;Pulse=0;}
            else Retry=.32f;
        }
        else
        {
            Announce=Fall(Announce,Dt);
            if(Pulse<=0){Glyph(F,Beacon,Kind,1.f-Announce/Alert);Pulse=.105f;}
            if(!Announce&&Pad(F,Convergence?Rayvolt:Kind,Beacon,&B))
            {
                B.Pos=Beacon;
                B.Turn=float((Here-B.Pos).Rotation().Yaw);
                Cycle.Cancel(S,Grace+.58f);
                Cycle.Age=0;S.Arrival=1;
                SightLost=0;
                ++Resets;
            }
        }
    }
    if(!Forge)B.Lift=float(19.+11.*FMath::Sin(Cycle.Age*2.8f))*(1-S.Broken)*(1-S.Rush);
    PreviousPlayer=Here;
    B.Prev=Old;
    const double Distance=FVector::Dist2D(Old,B.Pos);
    Pose(F,B,Dt,Distance>350.?0.f:float(Distance/Dt));
    if(Convergence)Iris(F,B,*this);
}
}
