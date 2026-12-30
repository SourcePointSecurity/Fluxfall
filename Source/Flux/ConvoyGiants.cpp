#include "ConvoyGiants.h"
#include "GlassMarshal.h"
#include "WakeEngines.h"
#include "Field.h"
#include "AudioFX.h"
#include "Components/AudioComponent.h"
#include "StormWarden.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace FluxContact { bool GroundPath(AField*,FVector,FVector); }

namespace ConvoyGiants
{
namespace Tactics
{
int Cue(const FDrive& D){return LastWatch(D.Kind)?WakeEngines::Note(D.Kind==EKind::Chainwright):D.Kind==EKind::Marshal?1216:D.Kind==EKind::Ferry?1200:1205;}
bool Clear(AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
bool Route(const AField& F)
{
    if(!F.P||!FBossPact::Eligible(F)||F.P->ReadOnly()||F.P->Bench.Loan||
       !F.Opening.Siege.Enabled||F.P->Wave>=MAX_int32)return false;
    if(F.P->JourneyId==1)
        return !F.HasBoss&&F.Trek.Room==F.P->Wave&&!F.Trek.Pending&&Driftbound::Signed(*F.P)&&
               F.P->TrekPaid<Driftbound::Hall(F.P->Wave);
    if(F.P->JourneyId==2)
        return FSwarmRun::Active(F)&&F.Swarm.District==F.P->Wave&&F.P->SwarmPaidWave<F.P->Wave;
    return false;
}
bool Ready(AField& F,const FHostile& B,int Override)
{
    const auto& Siege=F.Opening.Siege;
    if(Override>=0||!B.Pack.Natural||B.Variant||!Stock(B.Type)||B.Patrol.Kind||B.Caravan.Kind||
       B.Court.Kind||B.Chorus||B.Shell||B.Pursuit.Kind||B.Captain>=0||B.VaultGuard>=0||
       !B.Actor||!F.Ready||F.Dead||F.Clear||F.HP<=0||!F.BossPending||!Siege.Enabled||
       F.Opening.Giants.Kind!=EKind::None||!F.P||
       (Appointment(F.P->JourneyId,F.P->Wave)<0&&!Survey(F.P->JourneyId,F.P->Wave)&&
        WakeEngines::SlotNo(F.P->JourneyId,F.P->Wave)<0)||
       F.Pursuers.Active()||F.Pursuers.Warning()||!Route(F)||!F.Nav.Walkable(B.Pos))return false;
    const bool WatchDue=WakeEngines::SlotNo(F.P->JourneyId,F.P->Wave)>=0;
    if(F.P->JourneyId==2){
        if(!F.Swarm.Issuing||F.Swarm.Chief||F.Swarm.Clock.Finale)return false;
        const int Front=FluxSiege::Front(F.Swarm.District);
        return WatchDue?WakeEngines::Seat(2,F.Swarm.Clock.Surge,F.Swarm.Clock.Issued,Front):
                        Slot(2,F.Swarm.Clock.Surge,F.Swarm.Clock.Issued,Front);
    }
    if(WatchDue)return !F.Swarm.Issuing&&WakeEngines::Seat(1,Siege.Round,Siege.Count-F.Left,Siege.Count);
    return !F.Swarm.Issuing&&(Survey(F.P->JourneyId,F.P->Wave)?
        GlassMarshal::Seat(Siege.Round,Siege.Count-F.Left,Siege.Count):
        Slot(1,Siege.Round,Siege.Count-F.Left,Siege.Count));
}
void Plan(AField& F,FHostile& B)
{
    auto& R=*B.Giant;
    ResetPlates(R);
    auto& D=R.Drive;
    const FVector Floor=F.Nav.OnFloor(F.GetActorLocation());
    B.Lock=Floor+FVector(0,0,96);
    R.Frame=(Floor-B.Pos).GetSafeNormal2D();
    if(R.Frame.IsNearlyZero())R.Frame=FRotator(0,B.Turn,0).Vector();
    const auto Side=FVector::CrossProduct(FVector::UpVector,R.Frame);
    // Plan from the player's actual deck, never a downward sky projection.
    // Unsafe marks are omitted. They cannot tunnel into an adjacent room.
    for(int I=0;I<Count(D.WindPhase);++I){
        auto& L=R.Lanes[I];
        L.Mark=Mark(D.Kind,D.WindPhase,D.Hands,I);
        const FVector Test=Floor+R.Frame*L.Mark.Along+Side*L.Mark.Across;
        L.Floor=F.Nav.OnFloor(Test);
        if((I&&(!F.Nav.Walkable(L.Floor)||!FluxContact::GroundPath(&F,Floor,L.Floor)))||
           FMath::Abs(L.Floor.Z-Floor.Z)>56.||
           !Clear(F,B.Lock,L.Floor+FVector(0,0,72)))continue;
        L.Present=true;
    }
    Reveal(F,B);
}
void Flash(AField& F,const FHostile& B)
{
    if(F.OutputCab.Applied.Flash<=25)return;
    const auto& R=*B.Giant;
    const bool Boat=R.Drive.Kind==EKind::Ferry;
    const FVector Body=Sample(B,3).Center;
    for(const auto& L:R.Lanes){
        if(!L.Present)continue;
        const auto At=L.Floor+FVector(0,0,27);
        const auto Delta=At-Body;
        if(L.Mark.Safe||!Clear(F,Body,At))continue;
        F.TraceLight(Body,Body+Delta*(R.Preview==1?.32:.57),Boat?0:1,1.55f,.125f);
    }
}
bool Deploy(AField& F,FHostile& B,bool Cut)
{
    auto& R=*B.Giant;
    const auto& D=R.Drive;
    const bool Boat=D.Kind==EKind::Ferry;
    if(Cut&&!Boat)return false;
    const auto Heart=Sample(B,3).Center;
    if(!Clear(F,B.At(108),Heart)||!Clear(F,Heart,B.Lock))return false;
    bool Released=false;
    for(int I=0;I<Count(D.WindPhase);++I){
        const auto& L=R.Lanes[I];
        if(!L.Present||L.Mark.Safe||(Cut&&I!=0))continue;
        const auto At=L.Floor+FVector(0,0,35);
        if(!Clear(F,B.Lock,At)||!Clear(F,Heart,At))continue;
        const float Power=Cut?10.f:(Boat?18.f:16.f)+2.f*D.WindPhase;
        F.Zone(At,L.Mark.Radius*(Cut?.75f:1.f),Power,L.Mark.Delay+(Cut?.28f:0.f));
        auto& Zone=F.Zones.Last();
        Zone.Element=Boat?Sunforge::EMark::Fire:Sunforge::EMark::Storm;
        if(F.OutputCab.Applied.Flash>25){
            if(Boat)F.Pyro.Fire(F,At,43.f,FVector::UpVector,false);
            else F.Pyro.Arc(F,Heart,At,.62f,true);
        }
        ++R.Zones;Released=true;
    }
    return Released;
}
void Stop(AField& F,FHostile& B,bool Broken)
{
    auto& R=*B.Giant;auto& D=R.Drive;
    D.Live=false;
    StormWarden::Silence(B);
    if(Broken){
        Tactics::Deploy(F,B,true);
        B.Stun=FMath::Max(B.Stun,.59f);
        B.Attack=FMath::Max(D.Exposed+.41f,2.36f);
        const auto Point=Sample(B,3).Center;
        F.Flare(Point,FLinearColor(.16f,2.5f,1.1f),89,.30f,1);
        F.Burst(Point,10,true);
        FluxWorldSound(F.GetWorld(),Cue(D)+2,Point,.68f,3400);
    }else B.Attack=FMath::Max(.91f,B.Attack);
    B.Wind=B.Readiness=0;B.Door.Aiming=false;
    ResetPlates(R);
}
}
bool Recruit(AField& F,FHostile& B,int Override,float Original)
{
    if(!(Original>0)||!Tactics::Ready(F,B,Override))return false;
    const auto& P=*F.P;
    const auto Late=Watch(uint32(P.CampaignSeed),P.JourneyId,P.Wave);
    const auto Kind=LastWatch(Late)?Late:Survey(P.JourneyId,P.Wave)?EKind::Marshal:Pick(uint32(P.CampaignSeed),P.JourneyId,P.Wave);
    if(Kind==EKind::None||!Assemble(B,Kind))return false;
    auto& V=F.Opening.Giants;
    V.Kind=Kind;V.Sector=P.Wave;V.Mode=P.JourneyId;
    if(Kind==EKind::Marshal||LastWatch(Kind)){V.Lane=P.TrekLane;V.SignedGun=P.TrekGun;}
    const float Output=P.DPSFor(P.Equipped);
    B.HP=B.Max=Hull(Kind,B.Max/Original,Output,P.JourneyId==2);
    // Keep the horde and contract slot ordinary. Main bosses still own
    // boss marks, the Warden payout, the Swarm finale and all escorts.
    B.Pack.Natural=false;B.Scale=1;B.Type=1;
    B.Lift=B.Stun=B.Wind=B.Strike=0;
    B.Attack=FMath::Max(B.Attack,1.34f);
    auto& D=B.Giant->Drive;
    D.Hands=(uint32(F.LayoutSeed)&1u)?1:-1;
    Pose(F,B,0.f,0.f);
    FluxWorldSound(F.GetWorld(),Tactics::Cue(D),Sample(B,3).Center,.65f,4800);
    return true;
}
void Begin(AField& F,FHostile& B)
{
    auto& R=*B.Giant;auto& D=R.Drive;
    D.Start();R.Preview=0;R.Glow=-1;
    if(R.Davit){WakeEngines::Begin(F,B);return;}
    if(D.Kind==EKind::Marshal){GlassMarshal::Begin(F,B);return;}
    Tactics::Plan(F,B);
    B.WindMax=B.Wind=FMath::Max(B.WindMax,Tell(D.Kind,D.WindPhase));
    const auto Point=Sample(B,3).Center;
    B.WarningVoice=FluxWorldSound(F.GetWorld(),Tactics::Cue(D)+1,Point,.69f,3480);
    F.Flare(Point,FLinearColor(2.3f,1.1f,.12f),55,.24f,0);
}
void Update(AField& F,FHostile& B,float Dt)
{
    auto& R=*B.Giant;auto& D=R.Drive;
    const int Before=D.Phase;
    D.Advance(Dt,B.HP/FMath::Max(B.Max,1.f));
    if(D.Phase>Before){
        const auto Point=Sample(B,3).Center;
        if(F.OutputCab.Applied.Flash>25)F.Burst(Point,10,D.Kind==EKind::Ray);
        F.Flare(Point,FLinearColor(2.8f,1.34f,.14f),68,.29f,2);
    }
    B.Stun=FMath::Min(B.Stun,.71f);
    if(R.Davit){WakeEngines::Advance(F,B,Dt);return;}
    if(!D.Live)return;
    if(B.Wind<=0||B.Stun>0||B.Disrupt>0){
        // A hard stun is useful even if no valid damage arrived on the
        // active aperture. Only genuine attack breaks earn stage credits.
        Tactics::Stop(F,B,false);return;
    }
    if(D.Kind==EKind::Marshal){GlassMarshal::Advance(F,B);return;}
    if(R.Preview<2&&B.Wind<=(R.Preview==0?.95f:.43f)){
        ++R.Preview;Tactics::Flash(F,B);
    }
}
void Launch(AField& F,FHostile& B)
{
    auto& R=*B.Giant;auto& D=R.Drive;
    if(R.Davit){WakeEngines::Release(F,B);return;}
    if(D.Kind==EKind::Marshal){GlassMarshal::Release(F,B);return;}
    if(!D.End())return;
    const bool Released=Tactics::Deploy(F,B,false);
    ResetPlates(R);
    if(Released){
        B.Strike=.54f;++B.Pattern;
        FluxWorldSound(F.GetWorld(),Tactics::Cue(D)+3,Sample(B,3).Center,.61f,3520);
    }else StormWarden::Silence(B);
    B.Wind=B.Readiness=0;B.Lane=-B.Lane;
    B.Attack=Released?Rest(D.Kind,D.WindPhase):1.26f;
}
float Hit(AField& F,FHostile& B,float Amount,bool Crit)
{
    auto& D=B.Giant->Drive;
    if(!(Amount>0)||!FMath::IsFinite(Amount)||B.Max<=0)return Amount;
    const bool Primed=B.Marked>0||B.Burn>0||B.ArcUntil>F.Age||B.ChilledUntil>F.Age||
        (F.Pets.MarkTime>0&&F.Pets.Marked.Get()==B.Actor);
    if(B.Giant->Davit)return WakeEngines::Contact(F,B,Amount,Crit,Primed);
    if(D.Kind==EKind::Marshal)return GlassMarshal::Hit(F,B,Amount,Crit,Primed);
    if(D.Exposed>0)return Amount*Bonus;
    if(B.HP>Amount&&D.Contact(Amount/B.Max,Crit,Primed))Tactics::Stop(F,B,true);
    return Amount;
}
void Down(AField& F,FHostile& B)
{
    auto& R=*B.Giant;const auto& D=R.Drive;
    auto& V=F.Opening.Giants;
    if(V.Sector==F.P->Wave&&V.Mode==F.P->JourneyId&&V.Kind==D.Kind){
        V.Down=true;V.Mask=D.Mask;
    }
    StormWarden::Silence(B);ResetPlates(R);
    const auto Point=Sample(B,3).Center;
    FluxWorldSound(F.GetWorld(),Tactics::Cue(D)+(D.Kind==EKind::Marshal?6:4),Point,.73f,4420);
    F.Flare(Point,FLinearColor(.16f,2.3f,.9f),137,.31f,2);
    for(auto& Light:R.Lamp)if(Light.IsValid())Light->SetVectorParameterValue(TEXT("Color"),FLinearColor(.038f,.01f,.03f));
}

void Payout(AField& F)
{
    auto& V=F.Opening.Giants;
    if(!V.Down||V.Settled||!F.P)return;
    auto& P=*F.P;
    const bool Clear=F.Ready&&F.Clear&&!F.Dead&&F.HP>0&&!F.BossPending&&F.Left==0&&F.Bots.IsEmpty();
    const bool Marshal=V.Kind==EKind::Marshal;
    const bool Confirm=Marshal||(LastWatch(V.Kind)&&V.Mode==1);
    const bool Signed=!Confirm||(P.TrekLane==V.Lane&&P.TrekGun==V.SignedGun&&
                     F.Opening.Siege.Round==F.Opening.Siege.Total);
    if(LastWatch(V.Kind)&&Watch(uint32(P.CampaignSeed),V.Mode,V.Sector)!=V.Kind)return;
    const bool CanPay=Signed&&!F.Automation&&!F.Test&&!F.TrialMode&&!F.Showcase&&!GIsAutomationTesting&&
                      Tactics::Route(F)&&(V.Mode!=2||F.Swarm.Clock.Finale);
    const auto Result=Settle(P,V,Clear,CanPay);
    if(Result.PetLevel){
        F.Pets.LastLevel=Result.PetLevel;F.Pets.Toast=3.6f;F.Pets.Joy=.78f;
    }
    if(Result.BladePoint){
        F.Blades.ActionTime=3.f;FluxSoundAtGain(F.GetWorld(),1126,.47f);
    }
}
FString Prompt(const FHostile& B)
{
    const auto& R=*B.Giant;const auto& D=R.Drive;
    if(R.Davit)return WakeEngines::Prompt(B);
    if(D.Kind==EKind::Marshal)return GlassMarshal::Prompt(B);
    if(D.Exposed>0)return D.Kind==EKind::Ferry?TEXT("SWEEP CUT  /  +28%"):TEXT("GROUNDED  /  +28%");
    if(D.Live)return D.Kind==EKind::Ferry?TEXT("HIT VENT  /  STEP BACK"):TEXT("HIT RELAY  /  SIDESTEP");
    const int MarksHeld=Stars(D.Mask);
    return MarksHeld>=2?TEXT("BONUS ON CLEAR"):FString::Printf(TEXT("BREAK STAGES   %d/2"),MarksHeld);
}
FString Receipt(const FVisit& V)
{
    if(!V.Settled||!(V.Metal||V.XP||V.OtherXP))return {};
    if(LastWatch(V.Kind))return WakeEngines::Receipt(V);
    const auto* Text=V.Improved()?TEXT("  + BONUS"):TEXT("");
    if(V.Kind==EKind::Marshal){
        if(V.Lane==Driftbound::Collection)
            return FString::Printf(TEXT("MARSHAL%s   /   +%d springs   +%d total spell XP"),Text,V.Metal,V.XP+V.OtherXP);
        return FString::Printf(TEXT("MARSHAL%s   /   +%d Alloy   +%d signed gun XP"),Text,V.Metal,V.XP);
    }
    if(V.Kind==EKind::Ferry)
        return FString::Printf(TEXT("COAL FERRY%s   /   +%d springs   +%d weapon XP"),Text,V.Metal,V.XP);
    return FString::Printf(TEXT("STORM RAY%s   /   +%d Alloy   +%d total spell XP"),Text,V.Metal,V.XP+V.OtherXP);
}
}

