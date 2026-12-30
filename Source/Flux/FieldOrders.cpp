#include "FieldOrders.h"
#include "Field.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Tactics.h"

namespace FluxContact
{
    bool Path(AField* Field,FVector From,FVector To);
    bool GroundPath(AField* Field,FVector From,FVector To);
    bool ClearStep(const FFluxNav& Nav,FVector From,FVector Delta);
}

namespace OrderLogic
{
    static bool Active(const AField& F)
    {
        return F.Ready&&!F.Dead&&!F.Clear&&F.HP>0&&!F.Menu&&F.Wait<=0&&!F.Practice&&!F.Proof.Active;
    }
    static FHostile* Find(AField& F,const FFieldOrders::FMember& Member)
    {
        AActor* Actor=Member.Actor.Get();
        if(!Actor)return nullptr;
        return F.Bots.FindByPredicate([Actor](const FHostile& B){return B.Actor==Actor&&B.HP>0;});
    }
    static FVector Origin(const FHostile& B){return B.At(B.Type>=15?114.f:128.f);}
    static bool Sees(AField& F,const FHostile& B)
    {
        const FVector Muzzle=Origin(B);
        return FluxContact::Path(&F,Muzzle,F.GetActorLocation())&&
            FluxContact::Path(&F,Muzzle,F.Eye->GetComponentLocation());
    }
    static FieldOrders::FPressure Evaluate(AField& F)
    {
        FieldOrders::FPressure P;
        P.Health=F.HP/FMath::Max(1.f,F.P->MaxHP());
        P.SinceHit=F.SinceHit;
        P.Threat=F.Squad.Orb.Active()||F.Squad.Panel.Active()||F.Zones.Num()>=2;
        P.Trapped=F.Bind>0;
        P.Boss=F.HasBoss;
        for(const auto& B:F.Bots){
            if(B.Boss())P.Boss=true;
            if(B.Stun>0||B.HP<=0)continue;
            if(B.Dash>0||B.Wind>0){
                ++P.Busy;
                if(Wildhunt::New(B.Type)||B.Dash>0)P.Threat=true;
            }
            if(FVector::DistSquared2D(B.Pos,F.GetActorLocation())<340.*340.)++P.Nearby;
        }
        return P;
    }
    static bool CanReach(const AField& F,FVector Start,FVector End)
    {
        if(!F.Nav.Walkable(End))return false;
        const int32 N=FMath::Max(1,FMath::CeilToInt(FVector::Dist2D(Start,End)/24.));
        FVector Prev=Start;
        for(int32 I=1;I<=N;++I){
            const FVector Next=F.Nav.OnFloor(Start+(End-Start)*(double(I)/N));
            if(!Highline::LegalRise(Prev,Next)||!F.Nav.Walkable(Next))return false;
            Prev=Next;
        }
        return true;
    }
}

void FFieldOrders::Reset(AField& F)
{
    *this=FFieldOrders{};
    Enabled=FieldOrders::Allowed(F.P->Wave,FParse::Param(FCommandLine::Get(),TEXT("SoloOrders")),
        F.Test||F.Automation,F.TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxLongreach")),
        F.Practice||F.Proof.Active,F.HasBoss);
    if(Enabled)State.Reset(unsigned(F.P->CampaignSeed),F.P->Wave);
}

int32 FFieldOrders::Slot(const FHostile& B)const
{
    if(!State.Assigned()||!B.Actor)return INDEX_NONE;
    for(int32 I=0;I<State.Count;++I)if(Team[I].Actor.Get()==B.Actor)return I;
    return INDEX_NONE;
}

void FFieldOrders::Scout(AField& F)
{
    using namespace FieldOrders;
    const int32 N=FMath::Min(F.Bots.Num(),Limit);
    if(N<2||(!F.Left&&F.BossPending&&N<=3))return;
    const FVector Player=F.GetActorLocation(),Facing=F.GetControlRotation().Vector().GetSafeNormal2D();
    FCandidate Pool[Limit];
    for(int32 I=0;I<N;++I){
        const auto& B=F.Bots[I];
        auto& C=Pool[I];
        C.Type=B.Type;
        if(!IsValid(B.Actor)||B.HP<=0||B.Max<=0||B.Boss()||B.Flying()||B.Maneuver.Custom()||B.Patrol.Kind||(B.Giant||B.Shell||B.Caravan.Kind||B.Court.Kind)||B.Cloaked||
            B.Guard>0||B.Disrupt>0||B.Stun>0||B.Wind>0||B.Dash>0||B.Strike>.1f||B.EvadeTime>0)continue;
        C.Idle=true;C.Hull=B.HP/B.Max;
        C.Distance=float(FVector::Dist2D(B.Pos,Player));
        C.Forward=float((B.Pos-Player).GetSafeNormal2D()|Facing);
        if(C.Suitable())C.Seen=OrderLogic::Sees(F,B);
    }
    const auto Separation=[&F](int32 A,int32 B){
        return float(FVector::Dist2D(F.Bots[A].Pos,F.Bots[B].Pos));
    };
    // A trooper in cover must at least see the caller. Adjacent sealed
    // rooms are not a squad just because their centres are close on a map.
    auto Line=Draft(Pool,N,State.Key(),State.Wave,Separation);
    for(int32 Pass=0;Pass<2&&Line.Count>0;++Pass){
        bool Replan=false;
        for(int32 I=1;I<Line.Count;++I){
            const int32 Id=Line.Id[I];
            if(Pool[Id].Seen||FluxContact::Path(&F,OrderLogic::Origin(F.Bots[Line.Id[0]]),
                                                OrderLogic::Origin(F.Bots[Id])))continue;
            Pool[Id].Idle=false;Replan=true;
        }
        if(!Replan)break;
        if(Pass==1)return;
        Line=Draft(Pool,N,State.Key(),State.Wave,Separation);
    }
    if(!State.Begin(Line))return;
    const auto& Leader=F.Bots[Line.Id[0]];
    OfficerAt=Leader.Pos;LastKnown=Player;
    Forward=(OfficerAt-Player).GetSafeNormal2D();
    Right=FVector::CrossProduct(FVector::UpVector,Forward);
    // Prefer the open side already occupied by the wing. Do not send two
    // soldiers through one another just to match a random left/right pick.
    const double Lateral=(F.Bots[Line.Id[1]].Pos-OfficerAt)|Right;
    if(FMath::Abs(Lateral)>240)State.Right=Lateral>0?1:-1;
    for(int32 I=0;I<Line.Count;++I){
        Team[I]=FMember{};
        Team[I].Actor=F.Bots[Line.Id[I]].Actor;
        Team[I].Probe=.08f*I;
    }
    // Separate the call from the next reinforcement. Do not create, delete,
    // replace or pre-roll any member of the normal spawn queue.
    if(F.Left>0)F.Spawn=FMath::Max(0.f,F.Spawn)+Pause(State.Play);
    ++Calls;Award=0;
    FluxWorldSound(F.GetWorld(),130,Leader.At(144),.60f,6700.f);
}

void FFieldOrders::Plan(AField& F,FHostile& B,int32 I,float Dt)
{
    using namespace FieldOrders;
    auto& M=Team[I];
    const ETask Task=State.Task(I,B.Type);
    if(Task!=M.Task){M.Planned=false;M.Probe=.07f*I;M.Task=Task;}
    if(Task==ETask::Hold||B.Wind>0||B.Dash>0||B.Stun>0){M.Blocked=0;return;}
    M.Probe-=Dt;
    if(M.Probe>0)return;
    M.Probe=.44f+.055f*I;
    const int32 Lane=Side(State.Right,I);
    const FPost Spec=Post(Task,Lane,float(FVector::Dist2D(OfficerAt,LastKnown)));
    const FVector Goal=Task==ETask::Scatter?B.Pos+(B.Pos-LastKnown).GetSafeNormal2D()*390.+Right*Spec.Right:
        LastKnown+Forward*Spec.Forward+Right*Spec.Right;
    const FVector Delta=(Goal-B.Pos).GetClampedToMaxSize2D(430.);
    FVector Heading=Delta.GetSafeNormal2D();
    if(Heading.IsNearlyZero())Heading=Forward;
    const FVector Across=FVector::CrossProduct(FVector::UpVector,Heading);
    // Sample a fan over the regular grid, including short doorway steps.
    // Only score a firing position after checking real geometry at that
    // position. It is a route preference, never permission to fire.
    double Best=-1.e20;
    M.Planned=M.Shaded=false;
    for(int32 K=0;K<6;++K){
        constexpr double Lateral[]={0,146,-146,235,-235,0};
        constexpr double Scale[]={1,.68,.68,.31,.31,.25};
        const FVector Candidate=F.Nav.OnFloor(B.Pos+Heading*(Delta.Size2D()*Scale[K])+Across*Lateral[K]);
        if(!OrderLogic::CanReach(F,B.Pos,Candidate))continue;
        if(!FluxContact::Path(&F,B.Pos+FVector(0,0,82),Candidate+FVector(0,0,82)))continue;
        const FVector From=Candidate+(OrderLogic::Origin(B)-B.Pos);
        const bool Hidden=!FluxContact::Path(&F,From,LastKnown);
        const double Value=-FVector::Dist2D(Goal,Candidate)+(Hidden==Spec.Shade?335.:0.);
        if(Value<=Best)continue;
        M.Goal=Candidate;Best=Value;M.Planned=true;M.Shaded=Hidden;
        if(K==0&&Hidden==Spec.Shade)break;
    }
    if(M.Planned&&M.Shaded&&Spec.Shade)++Concealed;
}

bool FFieldOrders::Route(AField& F,const FHostile& B,FVector& Direction,float& Speed)const
{
    using namespace FieldOrders;
    const int32 I=Slot(B);
    if(I<0||B.EvadeTime>0||B.Disrupt>0)return false;
    const auto& M=Team[I];
    if(State.Phase==EPhase::Recover&&M.Blocked>=.80f)return false;
    if(M.Task==ETask::Hold){Direction=FVector::ZeroVector;Speed=0;return true;}
    if(!M.Planned){
        // A side route can disappear behind moving scenery. Use the ordinary
        // flow field for this beat, with the same step checks as a formation.
        Direction=M.Task==ETask::Scatter?FVector::ZeroVector:F.Nav.Direction(B.Pos);
        Speed=Direction.IsNearlyZero()?0.f:.76f;
        return true;
    }
    const FVector Delta=M.Goal-B.Pos;
    if(Delta.Size2D()<45){
        // A failed micro-route must not become a permanent "hold".
        if(M.Task==ETask::Push){
            Direction=F.Nav.Direction(B.Pos);
            Speed=.85f;return true;
        }
        if(!M.Shaded&&M.Task==ETask::Peek)return false;
        Direction=FVector::ZeroVector;Speed=0;return true;
    }
    Direction=Delta.GetSafeNormal2D();
    Speed=Post(M.Task,Side(State.Right,I),0).Speed;
    return true;
}

bool FFieldOrders::Safe(AField& F,const FHostile& B,FVector Step,float Dt)
{
    const FVector To=F.Nav.OnFloor(B.Pos+Step);
    const bool Open=!Step.IsNearlyZero()&&Highline::LegalRise(B.Pos,To)&&FluxContact::GroundPath(&F,B.Pos,To);
    if(State.Live()){
        const int32 I=Slot(B);
        if(I>=0){
            auto& M=Team[I];
            M.Blocked=Open?0.f:M.Blocked+Dt;
            if(!Open&&M.Blocked>.18f)M.Planned=false;
        }
    }
    return Open;
}

void FFieldOrders::Resolve(AField& F)
{
    using namespace FieldOrders;
    const bool Reward=FieldOrders::Breaks(State.Result);
    for(int32 I=0;I<State.Count;++I){
        auto* B=OrderLogic::Find(F,Team[I]);
        if(!B)continue;
        Team[I].Planned=false;
        if(State.Result!=EResult::Done){
            if(B->OrderWind){B->Wind=0;B->OrderWind=false;}
            // The retreat suspends an assigned dash. Do not mark enemies
            // stunned, which would hand out unrelated hunt or gear procs.
            B->Dash=0;
        }
        B->Readiness=0;
        B->Attack=FMath::Max(B->Attack,(Recovery+.28f+.37f*I)*(B->Variant==2?1.42f:1.f));
    }
    if(!Reward)return;
    ++Breaks;
    Award=Bonus(F.Magic.Mana,F.Magic.MaxMana);
    F.Magic.Mana+=Award;
    if(F.Left>0)F.Spawn=FMath::Max(0.f,F.Spawn)+.85f;
    F.Burst(OfficerAt+FVector(0,0,122),8,true);
    FluxWorldSound(F.GetWorld(),132,F.GetActorLocation(),.46f,3800.f);
}

void FFieldOrders::Down(AField& F,const FHostile& B)
{
    if(!State.Live()||!OrderLogic::Active(F)||Slot(B)!=0)return;
    OfficerAt=B.Pos;
    if(State.Finish(FieldOrders::EResult::Leader)==FieldOrders::EEvent::Finish)Resolve(F);
}

void FFieldOrders::Tick(AField& F,float Dt)
{
    using namespace FieldOrders;
    if(!Enabled||!OrderLogic::Active(F)||Dt<=0)return;
    if(State.Phase==EPhase::Rest&&State.Round>=Maximum(State.Wave))return;
    if(State.Phase==EPhase::Rest&&State.Probe>Dt){State.Probe-=Dt;return;}
    const auto Danger=OrderLogic::Evaluate(F);
    HoldFire=Danger.Threat||Danger.Busy>2;
    int32 Alive=0;
    bool Lead=false,Shock=false,Visible=false,Stuck=false;
    if(State.Live()){
        for(int32 I=0;I<State.Count;++I){
            const auto* B=OrderLogic::Find(F,Team[I]);
            if(!B)continue;
            ++Alive;
            Stuck|=Team[I].Blocked>=.80f;
            if(!I){
                OfficerAt=B->Pos;Lead=true;Shock=B->Stun>0||B->Disrupt>0;
                Visible=FVector::DistSquared2D(OfficerAt,F.GetActorLocation())<2900.*2900.&&OrderLogic::Sees(F,*B);
                if(Visible)LastKnown=F.GetActorLocation();
            }
        }
    }
    // A dynamic barrier can close the only exit from a room. Abandon that
    // assignment rather than steering into the barrier or teleporting a member.
    const auto Signal=Stuck&&Lead&&!Shock&&Alive>=2?State.Finish(EResult::Withdraw):
        State.Step(Dt,Danger,Alive,Lead,Shock,Visible);
    if(Signal==EEvent::Scout)Scout(F);
    if(Signal==EEvent::Finish)Resolve(F);
    if(Signal==EEvent::Contact){
        for(int32 I=1;I<State.Count;++I){
            if(const auto* Wing=OrderLogic::Find(F,Team[I])){
                FluxWorldSound(F.GetWorld(),131,Wing->At(28),.52f,6200.f);
                break;
            }
        }
    }
    if(!State.Assigned())return;
    if(Danger.Boss){State.Phase=EPhase::Rest;State.Round=Maximum(State.Wave);return;}
    for(int32 I=0;I<State.Count;++I)
        if(auto* B=OrderLogic::Find(F,Team[I]))Plan(F,*B,I,Dt);
}

bool FFieldOrders::TryTell(AField& F,FHostile& B)
{
    B.OrderWind=false;
    const int32 I=Slot(B);
    if(I<0)return true;
    if(HoldFire||B.Disrupt>0||!State.CanTell(I)||!OrderLogic::Sees(F,B))return false;
    B.OrderWind=State.Reserve(I);
    if(B.OrderWind)++Starts;
    return B.OrderWind;
}

bool FFieldOrders::Release(AField& F,FHostile& B)
{
    if(!B.OrderWind)return true;
    B.OrderWind=false;
    const FVector Target=F.GetActorLocation();
    const auto& Profile=FluxTactics::Profiles[B.Type];
    const bool InRange=FVector::DistSquared2D(B.Pos,Target)<=FMath::Square(Profile.Reach);
    if(InRange&&B.Disrupt<=0&&B.Stun<=0&&OrderLogic::Sees(F,B)&&
       FluxContact::Path(&F,OrderLogic::Origin(B),B.Lock)&&
       (!FieldOrders::Front(B.Type)||FluxContact::GroundPath(&F,B.Pos,Target)))return true;
    B.Attack=FMath::Max(.7f,B.Attack);B.Readiness=0;++Denied;
    return false;
}
