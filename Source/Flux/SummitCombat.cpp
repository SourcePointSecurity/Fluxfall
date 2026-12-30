#include "SummitCombat.h"
#include "TidePhrases.h"
#include "CustodianDuel.h"
#include "OpalScore.h"
#include "Field.h"
#include "Keeper.h"
#include "KeeperClock.h"
#include "SummitPlan.h"
#include "Summit.h"
#include "AudioFX.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"

namespace SummitCombat
{
namespace Detail
{
using EPlay=SummitDuel::EPlay;
static const FVector Up(0,0,1);
static int Sound(const FHostile& B,int Index){return 430+(B.Type-SummitDuel::First)*6+Index;}
static void Echo(AField& F,const FHostile& B,int Index,float Gain)
{
    if(B.CrownFight&&B.CrownFight->Passage)
    {
        const int Cue=Index==5?7:Index==4?5:6;
        FluxWorldSound(F.GetWorld(),Custodian::Sound(B.CrownFight->Beat.Zone,Cue),B.At(206),Gain,7550.f);
        return;
    }
    if(B.CrownFight&&B.CrownFight->Cantor)
    {
        FluxWorldSound(F.GetWorld(),Index==5?626:Index==4?623:Index==0?625:616,B.At(212),Gain,7550.f);
        return;
    }
    if(B.CrownFight&&B.CrownFight->Estuary)
    {
        FluxWorldSound(F.GetWorld(),590+(B.Type-SummitDuel::First)*6+Index,B.At(167),Gain,6400.f);
        return;
    }
    // The pearl has no additional death voice. Its normal impact sound remains.
    if(Index==5&&B.Type==33)return;
    FluxWorldSound(F.GetWorld(),Sound(B,Index),B.At(142),Gain,7550.f);
}
static void PassageBegin(AField& F,FHostile& B);
static FLinearColor Hue(int Kind)
{
    return Kind==33?FLinearColor(.27f,2.7f,2.4f):Kind==34?
        FLinearColor(3.4f,.63f,.08f):FLinearColor(1.8f,.47f,3.2f);
}
static FVector Dir(const FHostile& B){return FRotator(0,B.Turn,0).Vector();}
static bool Clear(AField& F,const FVector& A,const FVector& Z)
{
    FCollisionQueryParams Q(NAME_None,false,&F);
    return !F.GetWorld()->LineTraceTestByChannel(A,Z,ECC_Visibility,Q);
}
static void Mirror(FHostile& B)
{
    const auto& S=B.CrownFight->Beat;
    B.CrownPhase=S.Stage;
    B.CrownOpen=S.Open();B.CrownTimer=S.Left;
    B.CrownLit=S.Lit();B.CrownBroken=S.Broken;B.CrownTell=S.Tell();
    B.CrownTellTime=B.CrownLit?S.U():0;
    B.WindMax=B.CrownLit?S.Length:1.f;
    B.Wind=B.CrownLit?S.Left:0;
    B.Exposure=B.CrownOpen;
    B.Attack=S.Left;
}
static void Shards(AField& F,const FHostile& B,FVector Point,int Count,float Phase)
{
    const FVector Start=B.At(144);
    FRandomStream Random(7831+17*B.Type+int(31*Phase));
    for(int I=0;I<Count;++I)
    {
        const FVector Axis=FRotator(Random.FRandRange(2.f,77.f),360.*I/Count+Phase*21.,0.).Vector();
        const FVector P=Point+Axis*19.;
        if(!Clear(F,Start,P))continue;
        F.Particle(P,Axis*Random.FRandRange(170.f,660.f),FVector(Random.FRandRange(8.f,31.f),4.,3.),
            Random.FRandRange(.13f,.48f),B.Type!=34);
    }
    F.Flare(Point,Hue(B.Type),108,.2f,1,2.f);
}
static void Reveal(AField& F,FHostile& B)
{
    const FVector P=SummitVisual::Target(B,0);
    F.Flare(P,FLinearColor(2.88f,2.48f,1.54f),141,.37f,2,1.89f);
    F.LineOps.Feedback(F,.22f,.09f);
}
static FVector Foot(AField& F)
{
    return F.GetActorLocation()-Up*F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
}
static void Mark(AField& F,FHostile& B)
{
    auto& A=*B.CrownFight;
    const FVector Actor=F.GetActorLocation();
    A.Center=B.Pos;
    A.Direction=(Actor-A.Center).GetSafeNormal2D();
    if(A.Direction.IsNearlyZero())A.Direction=Dir(B);
    A.Aim=Actor+(F.GetVelocity()*.13).GetClampedToMaxSize(117.);
    if(!Clear(F,B.At(178),A.Aim))A.Aim=Actor;
    A.Foot=F.Nav.OnFloor(Actor);
    A.Foot.Z=FMath::Clamp(A.Foot.Z,B.Pos.Z-30.,B.Pos.Z+390.);
    B.Lock=A.Aim;
}
static void Shift(AField& F,FHostile& B)
{
    auto& A=*B.CrownFight;
    A.From=B.Pos;A.Dest=A.From;
    if(!A.Arena)return;
    const int N=A.Beat.Zone;
    const int First=A.Beat.Stage;
    for(int K=0;K<3;++K)
    {
        const FVector T=SummitPlan::Veil(N,(First+K)%3);
        if(FVector::Dist2D(B.Pos,T)<340.||FVector::Dist2D(T,F.GetActorLocation())<610.)continue;
        const FVector P=FMath::ClosestPointOnSegment(F.GetActorLocation(),B.Pos,T);
        if(FVector::Dist2D(P,F.GetActorLocation())<410.)continue;
        A.Dest=T;break;
    }
}
static bool StepSafe(AField& F,FHostile& B,FVector Spot)
{
    const auto& A=*B.CrownFight;
    if(A.Arena&&FVector::DistSquared2D(Spot,SummitPlan::Center(A.Beat.Zone))>2100.*2100.)return false;
    if(!F.Nav.Walkable(Spot))return false;
    const FVector Correct=F.Nav.OnFloor(Spot);
    if(FMath::Abs(Correct.Z-B.Pos.Z)>28.)return false;
    const FVector Here=F.GetActorLocation();
    if(FVector::DistSquared2D(Correct,Here)<380.*380.&&
        FVector::DistSquared2D(Correct,Here)<FVector::DistSquared2D(B.Pos,Here))return false;
    B.Pos=Correct;
    return true;
}
static void Move(AField& F,FHostile& B,float Dt)
{
    auto& A=*B.CrownFight;
    const auto& S=A.Beat;
    const FVector Here=F.GetActorLocation();
    const FVector D=(Here-B.Pos).GetSafeNormal2D(),R=Up^D;
    const float Dist=float(FVector::Dist2D(B.Pos,Here));
    if(S.Play==EPlay::Shift)
    {
        const auto T=FMath::Lerp(A.From,A.Dest,double(SummitDuel::Ease(S.U())));
        // A player who steps into the transfer path can block it, never
        // cause a jump across the floor once the obstruction has passed.
        StepSafe(F,B,B.Pos+(T-B.Pos).GetClampedToMaxSize(Dt*3900.));
    }
    if(S.Play==EPlay::Roam&&B.Stun<=0)
    {
        const float Ideal=S.Zone==0?1750.f:S.Zone==1?1420.f:2280.f;
        const double Forward=FMath::Clamp(double(Dist-Ideal)/780.,-1.,1.);
        const double Lateral=(B.Lane<0?-1.:1.)*(S.Zone==1?.34:.80);
        const double Pace=SummitDuel::Press(S.Zone)*Dt*(1.+S.Stage*.14);
        const FVector To=(D*Forward+R*Lateral).GetSafeNormal2D()*Pace;
        if(!StepSafe(F,B,B.Pos+To))
        {
            const FVector Home=A.Arena?SummitPlan::Center(S.Zone):A.From;
            const FVector V=(Home-B.Pos).GetSafeNormal2D();
            StepSafe(F,B,B.Pos+(V-R*Lateral*.48).GetSafeNormal2D()*Pace);
        }
    }
    if(S.Play==EPlay::Tell&&S.U()<.41f&&S.Move!=4)Mark(F,B);
    const bool Locked=S.Play==EPlay::Tell||S.Play==EPlay::Cast;
    const FVector Toward=Locked?A.Direction:(Here-B.Pos).GetSafeNormal2D();
    if(!Toward.IsNearlyZero())
        B.Turn=FMath::FixedTurn(B.Turn,float(Toward.Rotation().Yaw),Dt*(S.Zone==1?121.f:159.f));
}
}

// The socket selected from the actual rig drives both aim assistance and hit tests.
Wildhunt::FBodySample Sample(const FHostile& B,int32 Slot)
{
    using namespace Detail;
    const int Zone=B.Type-SummitDuel::First;
    if(Slot>=0&&Slot<=2)
    {
        const bool Exposed=Slot?((Slot&B.CrownLit)!=0):B.CrownOpen>0;
        return {SummitVisual::Target(B,Slot),SummitDuel::Radius(Zone,Slot)*B.Scale,Exposed};
    }
    FVector P=B.At(150);float R=66*B.Scale;
    if(Slot>=3)SummitVisual::Body(B,Slot-3,P,R);
    return {P,R,false};
}
FVector Aim(const FHostile& B)
{
    if(B.CrownLit)return SummitVisual::Target(B,B.CrownLit&1?1:2);
    return SummitVisual::Target(B,0);
}
void Start(AField& F,FHostile& B)
{
    using namespace Detail;
    B.CrownFight=MakeShared<FState>();
    if(B.Type==BellKeeper::Type&&B.Boss()&&F.Lantern.Active()){BellKeeper::Start(F,B);return;}
    auto& A=*B.CrownFight;
    const int Zone=B.Type-SummitDuel::First;
    if(F.Passage.Active()&&F.Passage.Destination()==Zone){PassageBegin(F,B);return;}
    if(B.Type==35&&F.Opera.Active())
    {
        A.Cantor=A.Regalia=true;
        B.Scale=1.f;B.Lift=B.Stride=0;
        B.Prev=A.From=A.Dest=B.Pos;
        B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
        const bool Hard=F.Opera.Hard();
        B.Max*=Hard?1.82f:1.40f;B.HP=B.Max;
        A.Beat.Start(Zone,Hard?2:0);
        Mark(F,B);Mirror(B);
        if(!SummitVisual::Bind(F,B))
        {
            A.Regalia=false;
            UE_LOG(LogTemp,Warning,TEXT("Missing Opaline parts, reverting to Summit shell"));
            SummitVisual::Bind(F,B);
        }
        FluxWorldSound(F.GetWorld(),616,B.At(210),.74f,7550.f);
        return;
    }
    if(F.Estuary.Active())
    {
        A.Estuary=A.Grown=true;
        B.Scale=1.f;B.Lift=B.Stride=0;
        B.Prev=A.From=A.Dest=B.Pos;
        B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
        const bool Boost=F.Estuary.Hard();
        if(Boost){B.Max*=1.25f;B.HP=B.Max;}
        A.Beat.Start(Zone,Boost?2:0);
        Mark(F,B);Mirror(B);
        if(!SummitVisual::Bind(F,B))
        {
            A.Grown=false;
            UE_LOG(LogTemp,Warning,TEXT("Missing Estuary parts for %d, reverting to Summit shell"),B.Type);
            SummitVisual::Bind(F,B);
        }
        Echo(F,B,0,.68f);
        return;
    }
    const bool Loan=F.Practice&&!F.Proof.Active&&F.Story&&F.Story!=F.P&&F.Vault.TrialType==B.Type&&F.Vault.TrialWave==F.P->Wave;
    const int Threat=Loan?FMath::Clamp(F.Vault.TrialFace,0,2):
        F.Dungeon.Final()?AuroraRoute::Grade(Zone,F.Dungeon.Visit.Risk!=0):FSummit::Zone(F)>=0?FSummit::Threat(F):(F.P->Wave>=112?2:F.P->Wave>=56?1:0);
    A.Beat.Start(Zone,Threat);
    const int Venue=SummitPlan::Venue(F.GetWorld());
    A.Arena=(SummitPlan::Valid(Venue)&&Venue%3==Zone)||(F.Dungeon.Final()&&F.Dungeon.Visit.Zone==Zone);
    if(A.Arena)B.Pos=SummitPlan::Veil(Zone,0);
    B.Prev=B.Pos;B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
    B.Lift=0;B.Lane=Zone==1?1:-1;
    A.From=A.Dest=B.Pos;
    Mark(F,B);Mirror(B);
    if(!SummitVisual::Bind(F,B))UE_LOG(LogTemp,Error,TEXT("Missing Summit rig %d"),B.Type);
    SummitVisual::Pose(F,B,0.f,0.f);
    Echo(F,B,0,.68f);
}
float Limit(const FHostile& B,float Amount)
{
    if(B.CrownFight&&B.CrownFight->Keeper)return BellKeeper::Limit(B.CrownFight->Beat,B.CrownFight->Verses,B.HP,B.Max,Amount);
    return SummitDuel::Damage(B.HP,B.Max,Amount*(B.CrownOpen>0?1.46f:1.f));
}
bool Cut(AField& F,FHostile& B,int32 Slot)
{
    if(B.CrownFight&&B.CrownFight->Keeper)return BellKeeper::BreakBell(F,B,Slot);
    using namespace Detail;
    if(!B.CrownFight||!B.CrownFight->Beat.Cut(Slot))return false;
    const FVector Socket=SummitVisual::Target(B,Slot);
    Mirror(B);
    Echo(F,B,4,.79f);Shards(F,B,Socket,18,B.Phase);
    if(B.CrownOpen>0)
    {
        Reveal(F,B);
        if(B.CrownFight->Cantor)FluxWorldSound(F.GetWorld(),624,B.At(220),.55f,7550.f);
    }
    return true;
}
void Change(AField& F,FHostile& B)
{
    if(B.CrownFight&&B.CrownFight->Keeper){BellKeeper::Change(F,B);return;}
    if(!B.CrownFight||!B.CrownFight->Beat.Change(B.HP,B.Max))return;
    auto& A=*B.CrownFight;
    A.Pulse=0;B.Lane=-B.Lane;
    B.Stun=B.Strike=0;
    Detail::Shift(F,B);
    Detail::Mirror(B);
    Detail::Echo(F,B,0,.61f);
    Detail::Shards(F,B,SummitVisual::Target(B,0),24,B.Phase);
    F.Flare(A.Dest+FVector(0,0,10),Detail::Hue(B.Type),315,A.Beat.Left,2,1.24f,true);
}
void Death(AField& F,FHostile& B)
{
    if(B.CrownFight&&B.CrownFight->Keeper){BellKeeper::Death(F,B);return;}
    if(!B.CrownFight)return;
    Detail::Echo(F,B,5,.80f);
    for(int Slot=0;Slot<=2;++Slot)Detail::Shards(F,B,SummitVisual::Target(B,Slot),18,Slot*2.f);
    F.Flare(B.At(134),Detail::Hue(B.Type),291,.51f,1,1.82f);
}

namespace Detail
{
static void Launch(AField& F,FHostile& B)
{
    const auto& A=*B.CrownFight;
    const auto& S=A.Beat;
    const bool Twin=S.Move==3;
    const float Speed=(S.Zone==0?1470.f:S.Zone==1?1290.f:1730.f)*(1.f+.08f*S.Stage+.055f*S.Level);
    const float Strength=(S.Zone==0?11.f:S.Zone==1?16.f:12.f)*SummitDuel::ThreatScale(S.Level);
    const FVector Side=Up^A.Direction;
    for(int I=1;I<=2;++I)
    {
        if(!(I&S.Live()))continue;
        const FVector Origin=SummitVisual::Muzzle(B,I);
        if(!Clear(F,B.At(145),Origin))continue;
        const int Count=S.Zone==0?3:S.Zone==2&&S.Stage>=1?2:1;
        for(int J=0;J<Count;++J)
        {
            const double Gap=S.Zone==0?double(J-1)*165.:double(J)*223.*(I==1?1.:-1.);
            const FVector Target=A.Aim+Side*Gap;
            if(FVector::DistSquared(Origin,Target)<1.||F.Bolts.Num()>=54)continue;
            F.Bolt(Origin,Target,Speed,Strength*(Twin?.82f:1.f));
            F.Bolts.Last().BossStrike=true;
        }
        F.Flare(Origin,Hue(B.Type),115,.17f,1,1.6f);
        for(int J=0;J<4;++J)
        {
            const FVector D=(A.Direction*1.2+Side*(J-1.5)*.31+Up*.12).GetSafeNormal();
            F.Particle(Origin,D*(180.+43.*J),FVector(26,3,3),.21f,B.Type!=34);
        }
    }
}
static void Harm(AField& F,FHostile& B,float Power,const FVector& Source,bool Touch)
{
    if(!Touch||F.HP<=0||F.Dead||F.Clear||F.Evade>0)return;
    auto& A=*B.CrownFight;
    if(A.Hit)return;
    const FVector Target=F.GetActorLocation();
    // The origin and the actual attack point must both be able to reach
    // the player. A wall that the player reaches during the windup counts.
    if(!Clear(F,B.At(182),Target)||!Clear(F,Source,Target))return;
    const float Since=F.SinceHit;
    F.TakeHit(Power*SummitDuel::ThreatScale(A.Beat.Level),true,{ImpactCue::EKind::Pattern,Source-F.GetActorLocation()});
    if(Since>=.26f&&F.SinceHit<=0.f)
    {
        ++A.Contacts;A.Hit=true;
        F.Flare(Target+A.Direction*77.,Hue(B.Type),72,.14f,1,1.36f);
    }
}
#include "CustodianCombat.inl"
#include "OpalCombat.inl"
#include "TideCombat.inl"
static void Major(AField& F,FHostile& B,float Before,float After)
{
    auto& A=*B.CrownFight;
    const auto& S=A.Beat;
    const FVector Feet=Foot(F);
    const FVector R=Up^A.Direction;
    const FVector Base=S.Zone==1?A.Foot:A.Center;
    const FVector V=Feet-Base;
    const float X=float(V|A.Direction),Y=float(V|R),H=float(V.Z);
    if(S.Zone==0)
    {
        const bool Hit=SummitDuel::Salt(X,Y,H,Before,After,S.Broken,S.Turn);
        const FVector Source=A.Center+Up*36;
        Harm(F,B,25,Source,Hit);
        if(S.U()>=A.SignalAt)
        {
            A.SignalAt=S.U()+.054f;
            const float Gate=SummitDuel::Gate(S.Broken,S.Turn);
            const float Gap=SummitDuel::Gap(S.Broken);
            for(int I:{-1,1})
            {
                const FVector D=A.Direction.RotateAngleAxis(Gate+Gap*I,Up);
                const FVector Point=Source+D*SummitDuel::Ring(After);
                if(Clear(F,Source,Point))F.Flare(Point,Hue(B.Type),80,.18f,1,1.61f);
            }
        }
    }
    else if(S.Zone==1)
    {
        const float Time=After*S.Length;
        for(int I=0;I<3;++I)
        {
            if((A.Pulse&(1<<I))||Time<SummitDuel::SlamAge(I))continue;
            A.Pulse|=1<<I;
            if(!(S.Live()&SummitDuel::Hammer(I)))continue;
            const FVector Center=A.Foot+A.Direction*SummitDuel::SlamX(I)+Up*6;
            const FVector P=Center+Up*34.;
            if(!Clear(F,B.At(196),P))continue;
            F.Flare(Center,Hue(B.Type),SummitDuel::SlamRadius(I)*.8f,.31f,2,1.29f,true);
            F.Flare(P,Hue(B.Type),205,.25f,1,1.4f);
            for(int J=0;J<12;++J)
            {
                const FVector Axis=FRotator(24.+(J%4)*12.,30.*J+I*28.,0.).Vector();
                F.Particle(P,Axis*(465.+(J%3)*112.),FVector(33,6,4),.28f+.07f*(J%3),false);
            }
            F.TraceLight(SummitVisual::Muzzle(B,(I==2||S.Live()==2)?2:1),P,3,5,.16f);
            Echo(F,B,3,I==1?.76f:.47f);
            B.Strike=.42f;
            Harm(F,B,27,P,SummitDuel::HammerHit(X,Y,H,I,S.Live()));
        }
    }
    else
    {
        for(int Side=1;Side<=2;++Side)if(S.Live()&Side)
        {
            const FVector Source=A.Center+Up*106.;
            Harm(F,B,23,Source,SummitDuel::Shuttle(X,Y,H,Before,After,Side,S.Live()));
            if(S.U()>=A.SignalAt)
            {
                const FVector D=A.Direction.RotateAngleAxis(SummitDuel::Weave(After,Side),Up);
                const FVector P=Source+D*(368.+565.*(S.Turn%3));
                if(Clear(F,Source,P))F.Particle(P,R*(Side==1?-230.:230.)+Up*95.,FVector(38,4,3),.31f,true);
            }
        }
        if(S.U()>=A.SignalAt)A.SignalAt=S.U()+.047f;
    }
}
// Keep the strike frame fixed after the telegraph. Only a switch of phase
// or a direct cut of both live crests can erase a committed attack.
static void Update(AField& F,FHostile& B,float Time)
{
    auto& A=*B.CrownFight;
    auto& S=A.Beat;
    if(A.Passage){PassageStep(F,B,Time);return;}
    if(A.Cantor){ChoirStep(F,B,Time);return;}
    if(A.Estuary){TideStep(F,B,Time);return;}
    const FVector Begin=B.Pos;
    B.Flash=FMath::Max(0.f,B.Flash-Time);
    B.Strike=FMath::Max(0.f,B.Strike-Time);
    B.Stun=FMath::Max(0.f,B.Stun-Time);
    const bool Free=B.Stun<=0&&Clear(F,B.At(175),F.GetActorLocation());
    const bool Old=S.Danger();
    const float Before=Old?S.U():0;
    // Finish the tail of a sweep even if the last tick crosses a boundary.
    if(Old&&Time>=S.Left)Major(F,B,Before,1.f);
    const int Event=S.Step(Time,Free);
    if(Event==SummitDuel::Raise)
    {
        A.Pulse=0;A.Hit=false;A.SignalAt=0;
        Mark(F,B);
        B.Lane=-B.Lane;
        Echo(F,B,1,S.Move==4?.84f:.58f);
        ++A.Signals;
    }
    if(Event==SummitDuel::Release)B.Strike=.42f;
    Move(F,B,Time);
    Mirror(B);
    SummitVisual::Pose(F,B,Time,float(FVector::Dist2D(Begin,B.Pos)/Time));
    if(Event==SummitDuel::Release)
    {
        if(S.Move<4){Launch(F,B);Echo(F,B,2,.66f);}
        else
        {
            if(S.Zone!=1)Echo(F,B,3,.82f);
            F.Flare(B.At(165),Hue(B.Type),202,.38f,1,1.68f);
        }
    }
    if(S.Danger())Major(F,B,Before,S.U());
    if(Event==SummitDuel::Reveal)Reveal(F,B);
}
}

void Advance(AField& F,FHostile& B,float Dt)
{
    if(B.CrownFight&&B.CrownFight->Keeper){BellKeeper::StepFight(F,B,Dt);return;}
    if(!B.CrownFight||B.HP<=0||F.HP<=0||F.Dead||F.Clear||!(Dt>0.f))return;
    Change(F,B);
    float Remaining=FMath::Min(Dt,.25f);
    while(Remaining>0.00001f&&F.HP>0)
    {
        const float Part=FMath::Min(Remaining,SummitDuel::MaxStep);
        Detail::Update(F,B,Part);
        Remaining-=Part;
    }
}
}
