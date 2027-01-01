#include "Highcourt.h"
#include "Field.h"
#include "Campaign.h"
#include "AudioFX.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ProceduralMeshComponent.h"
#include "SummitCombat.h"
#include "HighcourtArt.h"

namespace Highcourt
{
int Select(const AField& F)
{
    return SelectFor(F,F.BossType);
}
int SelectFor(const AField& F,int Host)
{
    if(F.Practice){
        if(!F.P||!F.Story||F.Story==F.P||!F.HasBoss||F.Proof.Active||
            F.P->Wave!=F.Vault.TrialWave||Host!=F.Vault.TrialType)return -1;
        return Ticket(Host,F.Vault.TrialFace);
    }
    if(!F.P||F.Proof.Active||F.P->Wave<1||
       F.Dungeon.Active()||F.Lantern.Active()||F.Estuary.Active()||F.Opera.Active()||
       F.Passage.Active()||F.Redoubt.Active()||F.IsleRun.Active()||F.Vigil.Active||
       F.Aviary.Active()||F.Trek.Crown.Active())return -1;
    // A ticket records the selected threat at sign-up. A pre-update summit
    // ticket has no such stamp and keeps its exact duel on a resume.
    if(F.Summit.Active()){
        const auto& Ticket=F.Summit.Order;
        const int I=SignedSummit(Ticket.Zone,Ticket.Threat,F.P->HighcourtTicket);
        return Valid(I)&&Host==Cards[I].Host?I:-1;
    }
    if(F.P->RainfrontWave!=F.P->Wave)return -1;
    return F.P->BreakshoreWave==F.P->Wave?Identity(Host,F.Seed,F.P->Wave):
        PriorIdentity(Host,F.Seed,F.P->Wave);
}
FString Title(int Id)
{
    return Valid(Id)?FString(ANSI_TO_TCHAR(Cards[Id].Name)):FString{};
}
FString Name(const AField& F)
{
    int Id=Select(F);
    return Valid(Id)?Title(Id).ToUpper():FString(FluxRun::Name(F.BossType));
}
FString Name(const FHostile& B)
{
    return B.Diadem?Title(B.Diadem->Run.Id).ToUpper():FString(FluxRun::Name(B.Type));
}
const TCHAR* Call(EStrike Strike)
{
    static constexpr const TCHAR* Names[]={
        TEXT("Spearhead"),TEXT("Pitchfork"),TEXT("Eye wall"),TEXT("Crossfire"),
        TEXT("Windmill"),TEXT("Twin rails"),TEXT("Breakwater"),TEXT("Shears"),
        TEXT("Cyclone"),TEXT("Harrow"),TEXT("Quincunx"),TEXT("Mortar rain"),TEXT("Sunburst"),
        TEXT("Broadside"),TEXT("Iris jaws"),TEXT("Clock hand"),TEXT("Undertow"),TEXT("Lantern"),TEXT("Spiral")
    };
    static_assert(UE_ARRAY_COUNT(Names)==StrikeCount);
    return int(Strike)<StrikeCount?Names[int(Strike)]:TEXT("");
}
FString Counter(int Id)
{
    if(!Valid(Id))return {};
    switch(Cards[Id].Answer){
        case EBreak::Pierce:return TEXT("Land a critical hit");
        case EBreak::Move:return TEXT("Move 4.6 m from the mark");
        case EBreak::Veil:return TEXT("Dodge late or take cover");
        case EBreak::Flank:return TEXT("Strafe 3.5 m sideways");
        case EBreak::Rush:return TEXT("Move 3.2 m toward the boss");
        case EBreak::Cadence:return TEXT("Hit in both halves");
        case EBreak::Retreat:return TEXT("Back away 3.9 m");
        case EBreak::Settle:return TEXT("Hold outside for 0.3 s");
        case EBreak::Return:return TEXT("Move 2.8 m out and return");
        default:return TEXT("Keep hitting the boss");
    }
}
bool Exclusive(const FHostile& B)
{
    return B.Diadem&&(B.Diadem->Run.Live()||B.Diadem->Run.Open());
}
FString Instruction(const FHostile& B)
{
    if(!B.Diadem)return {};
    const auto& S=B.Diadem->Run;
    if(S.Open())
        return FString::Printf(TEXT("COUNTER   /   +25%% DAMAGE    %.1f s"),S.Left);
    const FString Response=Counter(S.Id);
    if(!S.Live())return Response;
    const TCHAR* Step=TEXT("");
    if(Cards[S.Id].Answer==EBreak::Cadence)
        Step=S.Fraction()>.5f?(S.FirstBeat?TEXT("  WAIT"):TEXT("  FIRST")):
            (S.FirstBeat?TEXT("  NOW"):TEXT("  EVADE"));
    else if(Cards[S.Id].Answer==EBreak::Return&&S.FirstBeat)Step=TEXT("  RETURN");
    else if(Cards[S.Id].Answer==EBreak::Settle&&S.Held>0)Step=TEXT("  HOLD");
    return FString::Printf(TEXT("%s    /    %s%s    %.1f s"),Call(S.Call),*Response,Step,S.Left);
}
// Use the same locked origin and attack axes as the counter test. Camera
// turns, shoulder changes and boss movement must not move the goalposts.
FString LiveReply(const FClock& S,double Radial,double Along,double Across,bool Inside,float DashCD,float Evade)
{
    if(!Valid(S.Id)||!S.Live())return {};
    if(S.Primed)return TEXT("COUNTER READY");
    const auto Tenths=[](double Value){
        return .1*FMath::CeilToInt(FMath::Max(0.,Value)*10.-.000001);
    };
    const auto Move=[&](const TCHAR* Name,double Cm){
        return Cm<=0?FString(TEXT("HOLD POSITION")):
            FString::Printf(TEXT("%s  %.1f m"),Name,Tenths(Cm*.01));
    };
    switch(Cards[S.Id].Answer){
        case EBreak::Grit:{
            const int32 Progress=FMath::Clamp(FMath::FloorToInt(100.f*S.Absorbed/Cost(S.Id,S.Pass)),0,99);
            return FString::Printf(TEXT("KEEP FIRING  %d%%"),Progress);
        }
        case EBreak::Pierce:return TEXT("LAND A CRITICAL HIT");
        case EBreak::Move:return Move(TEXT("MOVE OUT"),Reply::Away-Radial);
        case EBreak::Veil:{
            const float Start=FMath::Max(0.f,S.Left-Reply::Late);
            if(Evade>Start)return TEXT("DODGE ACTIVE");
            if(DashCD>=S.Left)return TEXT("FIND COVER");
            if(DashCD>0.f)return TEXT("DASH CHARGING / COVER");
            if(S.Left<Reply::Late)return TEXT("DODGE NOW  B / CTRL");
            return TEXT("WAIT FOR B / CTRL");
        }
        case EBreak::Flank:return Move(TEXT("STRAFE"),Reply::Side-FMath::Abs(Across));
        case EBreak::Rush:return Move(TEXT("CLOSE IN"),Reply::Forward+Along);
        case EBreak::Retreat:return Move(TEXT("BACK AWAY"),Reply::Back-Along);
        case EBreak::Cadence:
            if(S.Fraction()>.5f)return S.FirstBeat?TEXT("WAIT FOR HALF"):TEXT("HIT ONCE NOW");
            return S.FirstBeat?TEXT("HIT AGAIN NOW"):TEXT("DODGE OR TAKE COVER");
        case EBreak::Settle:
            if(Inside)return TEXT("LEAVE THE MARK");
            if(Radial<Reply::Beyond)return Move(TEXT("MOVE OUT"),Reply::Beyond-Radial);
            return FString::Printf(TEXT("STAND STILL  %.1f s"),Tenths(Reply::Hold-S.Held));
        case EBreak::Return:
            return S.FirstBeat?Move(TEXT("RETURN"),Radial-Reply::Home):Move(TEXT("MOVE OUT"),Reply::Turn-Radial);
    }
    return {};
}
FString Coach(const FHostile& B,const AField& F)
{
    if(!B.Diadem||!B.Diadem->Run.Live())return Instruction(B);
    const auto& H=*B.Diadem;
    const auto& S=H.Run;
    const FVector Here=F.GetActorLocation();
    const auto Delta=Here-H.Aim;
    const auto Line=LiveReply(S,Delta.Size2D(),Delta|H.Forward,Delta|H.Side,
        Valid(S.Id)&&Cards[S.Id].Answer==EBreak::Settle&&H.Inside(Here),F.DashCD,F.Evade);
    return FString::Printf(TEXT("%s  /  %s    %.1f s"),Call(S.Call),*Line,S.Left);
}
float Meter(const FHostile& B)
{
    if(!B.Diadem)return 0;
    const auto& S=B.Diadem->Run;
    return S.Live()?1.f-S.Fraction():S.Open()?S.Fraction():0.f;
}
bool FFight::Inside(FVector Here)const
{
    const FVector D=Plane.InverseTransformPosition(Here);
    return D.Z>=-19.&&D.Z<167.&&Mark.In(D.X,D.Y);
}
void FFight::Frame()
{
    const auto Motion=Sweep(Run.Id,Run.Pass,Run.Turns,1.-Run.Fraction());
    Plane=FTransform(FRotator(0,Forward.Rotation().Yaw+Motion.Yaw,0),Aim,FVector(Motion.Scale,Motion.Scale,1.));
    if(auto* Mesh=Paint.Get()){
        FTransform Stamp=Plane;
        Stamp.AddToTranslation(FVector(0,0,11.));
        Mesh->SetWorldTransform(Stamp);
    }
}
static void SoundAt(AField& F,const FHostile& B,int Event)
{
    FluxWorldSound(F.GetWorld(),Sound(B.Diadem->Run.Id,Event),B.At(108),Event==0?.73f:.61f,6410.f);
}
bool Bind(AField& F,FHostile& B,int Id)
{
    if(!Valid(Id)||!B.Principal()||!IsValid(B.Actor)||B.HP<=0||B.Island||B.Moon.Active||
        B.Diadem||B.Type!=Cards[Id].Host||Peak(Id)!=B.CrownFight.IsValid())return false;
    B.Diadem=MakeShared<FFight>();
    auto& H=*B.Diadem;
    H.Run.Start(Id);
    H.Forward=FVector::ForwardVector;
    H.Rig=HighcourtArt::Fit(F,B,Id);
    H.Parts=H.Rig?H.Rig->Parts:0;
    // No additional health sponge. Defeat the new mechanic to earn an opening.
    F.Flare(B.At(130),Tone(Id),178,.42f,0,1.53f);
    return true;
}
void Deploy(AField& F,FHostile& B)
{
    if(!B.Principal()||F.BossType!=B.Type)return;
    const int Id=Select(F);
    if(Valid(Id)&&!F.Bots.ContainsByPredicate([](const FHostile& Unit){return Unit.Diadem&&Unit.HP>0;}))
        Bind(F,B,Id);
}
void Strike(FHostile& B,float Lost,bool Crit)
{
    if(B.Diadem&&B.HP>0&&Lost>0)B.Diadem->Run.Wound(Lost,B.Max,Crit);
}
static bool Clear(AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static bool Ready(AField& F,const FHostile& B)
{
    if(B.Stun>0||B.Wind>0||B.Dash>0||B.Strike>.12f||B.Exposure>0||F.Calling.Hidden())return false;
    if(B.Mael&&(B.Surge.Open>0||B.Surge.Travel>0))return false;
    if(B.Beacon&&B.Beacon->Burn>0)return false;
    if(B.Type==DriftOrrery::Type&&F.Meridian.Sweeping(B))return false;
    if(B.CrownFight&&B.CrownFight->Beat.Play!=SummitDuel::EPlay::Roam)return false;
    return true;
}
static void Punish(AField& F,FHostile& B)
{
    auto& H=*B.Diadem;
    const auto& S=H.Run;
    const auto& Card=Cards[S.Id];
    // All damage passes through the existing mitigation, brace and invulnerability
    // path. Elemental riders are withheld on evasion, a guard or a blocked hit.
    float Previous=F.HP+F.Shield;
    const float Power=Wound(S.Id,S.Pass);
    F.TakeHit(Power,true,{ImpactCue::EKind::Pattern,B.Pos-F.GetActorLocation()});
    if(!(F.HP+F.Shield<Previous)||F.HP<=0||F.Dead)return;
    ++H.Impacts;
    const auto Here=F.GetActorLocation();
    F.Flare(Here-FVector(0,0,75),Tone(S.Id),154,.32f,1,1.62f,true);
    switch(Card.Kind){
        case EKind::Cinder:
            if(F.Heal>0)F.Heal+=.81f;
            break;
        case EKind::Arc:
            F.Magic.Mana=FMath::Max(0.f,F.Magic.Mana-7.f);
            break;
        case EKind::Brine:
            if(F.GetCharacterMovement()->IsMovingOnGround())
                F.LaunchCharacter(H.Forward*346.+FVector(0,0,119.),false,false);
            break;
        case EKind::Sun:
            if(F.HeroCD>0)F.HeroCD+=1.f;
            break;
        case EKind::Void:
            for(float& C:F.Magic.Cooldown)if(C>0.f)C+=.56f;
            break;
        case EKind::Rime:
            if(F.DashCD>0)F.DashCD+=.73f;
            break;
    }
}
static void Counterplay(AField& F,FHostile& B)
{
    const auto& S=B.Diadem->Run;
    if(B.Diadem->Opened<1||B.Diadem->Opened>3)return;
    const float Cap=F.P->MaxHP();
    switch(Cards[S.Id].Kind){
        case EKind::Cinder:F.Heal=FMath::Max(0.f,F.Heal-1.45f);break;
        case EKind::Arc:F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+12.f);break;
        case EKind::Brine:F.Shield=FMath::Max(F.Shield,Cap*.085f);break;
        case EKind::Sun:F.HeroCD=FMath::Max(0.f,F.HeroCD-1.5f);break;
        case EKind::Void:
            for(float& C:F.Magic.Cooldown)if(C>0)C=FMath::Max(0.f,C-.94f);
            break;
        case EKind::Rime:F.DashCD=0;break;
    }
}
void Advance(AField& F,FHostile& B,float Dt)
{
    if(!B.Diadem||!F.P||!(Dt>0.f)||F.Dead||F.Clear||F.Menu||F.HP<=0||
        F.Wait>0||!F.Ready||!IsValid(B.Actor)||B.HP<=0)return;
    auto& H=*B.Diadem;
    auto& S=H.Run;
    const auto Here=F.GetActorLocation();
    const auto From=B.At(B.CrownFight?174:115);
    const bool Raised=S.Live();
    const bool Cover=Raised&&(F.Calling.Hidden()||!Clear(F,H.Origin,Here));
    const bool Block=B.Stun>0||B.Dash>0||(B.CrownFight&&B.CrownFight->Beat.Play!=SummitDuel::EPlay::Roam)||
        (Raised&&(!H.Paint.IsValid()||!H.Paint->IsVisible()||!H.Ink.IsValid()||!H.Bed.IsValid()));
    const bool CanStart=!Raised&&S.Left<=Dt&&Ready(F,B)&&FVector::DistSquared2D(From,Here)<FMath::Square(2810.)&&
        Clear(F,From,Here);
    H.Engaged+=FMath::Min(.25f,Dt);
    // Use the last frame actually displayed. The settled frame is held for
    // much longer than a maximum simulation step before impact.
    const bool Landed=Raised&&H.Inside(Here);
    const auto Offset=Here-H.Aim;
    const auto* Feet=F.GetCharacterMovement();
    const double Speed=Feet&&Feet->IsMovingOnGround()?F.GetVelocity().Size2D():10000.;
    const auto Event=S.Advance(FMath::Min(.25f,Dt),Phase(B.HP,B.Max),CanStart,Block,
        Landed,Cover,F.Evade>0,Offset.SizeSquared2D(),Offset|H.Forward,Offset|H.Side,Speed);
    if(Raised&&S.Live()&&Rival(S.Id))H.Frame();
    if(Event==ESignal::Prime){
        H.Origin=From;
        H.Aim=F.Nav.OnFloor(Here);
        if(const auto* Motor=F.GetCharacterMovement();Motor&&Motor->IsMovingOnGround()&&Motor->CurrentFloor.bBlockingHit)
            H.Aim.Z=Motor->CurrentFloor.HitResult.ImpactPoint.Z;
        H.Forward=(Here-From).GetSafeNormal2D();
        if(H.Forward.IsNearlyZero())H.Forward=FVector::ForwardVector;
        H.Side=FVector(-H.Forward.Y,H.Forward.X,0);
        H.Mark=Draw(S.Call,S.Pass,(S.Id+S.Turns)%2?-1:1);
        H.Trail=H.Flash=0;
        DrawStamp(F,B);
        // Failure to render a readable warning must never produce a hidden hit.
        if(!H.Paint.IsValid()||!H.Bed.IsValid()||!H.Ink.IsValid()){
            S.Set(EStep::Recover,2.f);
            return;
        }
        F.TraceLight(From,H.Aim+FVector(0,0,19),0,4.2f,.192f);
        F.Flare(From,Tone(S.Id),144,.39f,0,1.5f);
        SoundAt(F,B,0);
    }
    if(Event==ESignal::Break||Event==ESignal::Deflect){
        Release(F,B,true);
        if(Event==ESignal::Break){
            ++H.Opened;
            Counterplay(F,B);
        }
        SoundAt(F,B,2);
    }
    if(Event==ESignal::Collapse||Event==ESignal::Evade){
        H.Obstructed+=int(Cover);H.Missed+=int(!Landed);
        Release(F,B,false);
        SoundAt(F,B,1);
        if(Event==ESignal::Collapse)Punish(F,B);
    }
    if(Exclusive(B)){
        B.Attack=FMath::Max(B.Attack,Dt+.31f);
        B.Readiness=0;
        if(B.CrownFight&&B.CrownFight->Beat.Play==SummitDuel::EPlay::Roam)
            B.CrownFight->Beat.Left=FMath::Max(B.CrownFight->Beat.Left,.35f+Dt);
    }
    Pulse(F,B,Dt);
}
void Pose(AField& F,FHostile& B)
{
    if(!B.Diadem||!B.Diadem->Rig)return;
    const auto& H=*B.Diadem;
    HighcourtArt::Pose(F,B,*H.Rig,H.Run.Live()?1.f-H.Run.Fraction():0.f,H.Run.Open()?H.Run.Fraction():0.f,H.Flash,Phase(B.HP,B.Max));
}
int Medals(const UFluxSave& Save)
{
    return FPlatformMath::CountBits64(uint64(Save.HighcourtStars)&((uint64(1)<<Count)-1));
}
int Collect(UFluxSave& Save,int Id,bool Medal)
{
    if(!Valid(Id))return 0;
    const int64 Bit=int64(1)<<Id;
    const bool New=(Save.HighcourtLedger&Bit)==0;
    const bool Star=Medal&&(Save.HighcourtStars&Bit)==0;
    if(!New&&!Star)return 0;
    Save.HighcourtLedger|=Bit;
    if(Star)Save.HighcourtStars|=Bit;
    const int Worth=(New?Allowance(Id):0)+(Star?Trophy(Id,true)-Allowance(Id):0);
    Save.GrantAlloy(Worth);
    return Worth;
}
void Death(AField& F,FHostile& B)
{
    if(!B.Diadem)return;
    auto& H=*B.Diadem;
    if(H.Paint.IsValid()){H.Paint->DestroyComponent();H.Paint.Reset();}
    SoundAt(F,B,3);
    F.Flare(B.At(136),Tone(H.Run.Id),278,.72f,0,1.83f);
    if(F.Summit.Active()&&Select(F)==H.Run.Id){
        F.Summit.HighcourtDefeat=H.Run.Id;
        F.Summit.HighcourtSkill=H.Run.Medal();
    }
}
void Award(AField& F,const FHostile& B,bool First)
{
    if(!B.Diadem||!First||F.Summit.Active()||F.Practice||F.Proof.Active||!F.P||F.HP<=0||
        F.Dead||F.P->Bench.Loan||F.P->ReadOnly())return;
    const auto& S=B.Diadem->Run;
    const int Amount=Collect(*F.P,S.Id,S.Medal());
    if(Amount>0){
        F.BossReport=FString::Printf(TEXT("%s    /    %s    +%d ALLOY"),*Name(B),
            S.Medal()?TEXT("COUNTER MEDAL"):TEXT("FIRST CLEAR"),Amount);
        F.BossReportTime=4.f;
    }
}
}
