#include "BreakshoreCrossing.h"
#if !UE_BUILD_SHIPPING
#include "BlastCue.h"
#include "Breakshore.h"
#include "BreakshoreCounter.h"
#include "Field.h"
#include "BreadcrumbPath.h"
#include "FrameSamples.h"
#include "Highcourt.h"
#include "Tactics.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "ProceduralMeshComponent.h"

namespace FluxContact { bool Path(AField* F,FVector From,FVector To); }

// Six fresh campaign saves in memory. After Sector() the pilot can only
// turn the camera and issue controller events. In particular the signatures
// and reinforcements run on the very same clocks as the rest of the field.
namespace BreakshoreCrossing
{
namespace H=Highcourt;

struct FPad
{
    FVector Travel=FVector::ZeroVector;
    bool Shoot=false,Sight=false,Jump=false,Roll=false,Mend=false,Reload=false;
    void Send(APlayerController& PC,float Dt)const
    {
        const auto Device=FInputDeviceId::CreateFromInternalId(0);
        auto Key=[&](FKey K,bool Down){
            if(PC.IsInputKeyDown(K)!=Down)
                PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        };
        auto Axis=[&](FKey K,float Amount){
            PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,Amount,Dt,1,FPlatformTime::Cycles64()));
        };
        Axis(EKeys::Gamepad_LeftX,float(Travel.Y));Axis(EKeys::Gamepad_LeftY,float(Travel.X));
        Axis(EKeys::Gamepad_RightX,0.f);Axis(EKeys::Gamepad_RightY,0.f);
        Axis(EKeys::Gamepad_RightTriggerAxis,Shoot?1.f:0.f);
        Axis(EKeys::Gamepad_LeftTriggerAxis,Sight?1.f:0.f);
        Key(EKeys::Gamepad_LeftShoulder,Mend);
        Key(EKeys::Gamepad_FaceButton_Right,Roll);
        Key(EKeys::Gamepad_FaceButton_Left,Reload);
        Key(EKeys::Gamepad_FaceButton_Bottom,Jump);
    }
};

struct FTempo
{
    // Measure onset to onset as well as the quiet interval after release.
    // Prime can be delayed by cover or another windup. It cannot be early.
    int Calls=0,Resolved=0,PairsSeen=0,Counters=0,Slips=0,Hits=0;
    int Standard=0,StandardPairs=0;
    float LastPrime=-1,LastResolve=-1,LastWind=-1,LastRelease=-1,NextEligible=0;
    float Shortest=999,Longest=0,OrdinaryMin=999,OrdinaryMax=0;
    bool Telling=false,Winding=false;

    const TCHAR* Observe(const FHostile& B,float At)
    {
        const auto& Duel=*B.Diadem;
        const auto& C=Duel.Run;
        if(C.Live()&&(!Duel.Paint.IsValid()||!Duel.Paint->IsVisible()||!Duel.Bed.IsValid()||!Duel.Ink.IsValid()))
            return TEXT("missing live signature");
        if(C.Turns!=Calls){
            if(Telling||C.Turns!=Calls+1||!C.Live())return TEXT("unseen signature");
            const float Gap=Calls?At-LastPrime:0;
            const float Quiet=Calls?At-LastResolve:0;
            if(Calls){
                if(At+.005f<NextEligible||Gap<=Quiet||Quiet<=0)return TEXT("early signature");
                ++PairsSeen;
                Shortest=FMath::Min(Shortest,Gap);Longest=FMath::Max(Longest,Gap);
            }
            LastPrime=At;++Calls;
            UE_LOG(LogTemp,Display,TEXT("Crossing cast id=%d n=%d phase=%d kind=%d age=%.4f gap=%.4f quiet=%.4f late=%.4f tell=%.4f hp=%.1f"),
                C.Id,Calls,C.Pass,int(C.Call),At,Gap,Quiet,Calls>1?At-NextEligible:0.f,C.Length,B.HP);
        }
        if(Telling&&!C.Live()){
            // A deflection has no earned counter, evasion or damage. Do not
            // count such an interruption as a completed attack.
            const int Complete=C.Counters+C.Strokes;
            if(Complete<Resolved||Complete>Resolved+1||C.Hurts+C.Slips!=C.Strokes)
                return TEXT("signature result count");
            const float Span=At-LastPrime;
            if(Span<=0||Span>H::Tell(C.Id,C.Pass)+.055f)return TEXT("signature duration");
            Resolved=Complete;
            LastResolve=At;NextEligible=At+C.Length+H::Delay(C.Id,C.Pass);
            Counters=C.Counters;Slips=C.Slips;Hits=C.Hurts;
            UE_LOG(LogTemp,Display,TEXT("Crossing release id=%d n=%d age=%.4f span=%.4f ready=%.4f results=%d counters=%d evaded=%d hits=%d"),
                C.Id,Calls,At,Span,NextEligible,Resolved,Counters,Slips,Hits);
        }
        Telling=C.Live();
        if(B.Wind>0&&!Winding){
            const float Gap=Standard?At-LastWind:0;
            const float Quiet=Standard?At-LastRelease:0;
            if(Standard){
                if(Quiet<=0||Gap<=Quiet)return TEXT("overlapping ordinary attacks");
                ++StandardPairs;
                OrdinaryMin=FMath::Min(OrdinaryMin,Gap);OrdinaryMax=FMath::Max(OrdinaryMax,Gap);
            }
            LastWind=At;++Standard;
            UE_LOG(LogTemp,Display,TEXT("Crossing wind id=%d n=%d age=%.4f gap=%.4f quiet=%.4f tell=%.4f"),
                C.Id,Standard,At,Gap,Quiet,B.WindMax);
        }
        if(Winding&&B.Wind<=0){
            LastRelease=At;
            UE_LOG(LogTemp,Display,TEXT("Crossing endwind id=%d n=%d age=%.4f span=%.4f"),C.Id,Standard,At,At-LastWind);
        }
        Winding=B.Wind>0;
        return nullptr;
    }
};

struct FVisit
{
    FFluxNav Course;
    FFluxFrameSamples Samples;
    FTempo Tempo;
    TWeakObjectPtr<AActor> Target;
    TWeakObjectPtr<UFluxSave> Profile;
    FVector LastFeet=FVector::ZeroVector,LastGoal=FVector::ZeroVector;
    FVector Answer=FVector::ZeroVector;
    double Walked=0,SteeringMs=0,MaxSteeringMs=0;
    double ReadMs=0,MaxReadMs=0;
    float Acquired=0,NextTurn=0,NextAction=0,Blocked=0,FreeUntil=0,LastJump=-2;
    float LogAt=0,LastContact=0,BossDown=-1,BossUp=-1,LowHP=0,LastHP=0;
    int Rounds=0,Reloads=0,Evades=0,Heals=0,Rolls=0,LastAmmo=0;
    int Steps=0,Most=0,Bolts=0,Warnings=0,Sees=0,Bars=0,Response=0,Audits=0;
    bool Loading=false,Defending=false,Healing=false,OldDash=false;
    bool HasProfile=false,WasBoss=false;
};

struct FRun
{
    TWeakObjectPtr<AField> Owner;
    FVisit Visit;
    int Case=0,Checks=0,Clears=0,Rewards=0,Coasts=0,Repeats=0,DuelsWon=0;
    int Rounds=0,Reloads=0,Rolls=0,Counters=0,StandardPairs=0,Rejected=0;
    bool Single=false,Siege=false,Ended=false;
};

static const FHostile* Principal(const AField& F)
{
    return F.Bots.FindByPredicate([](const FHostile& B){return B.Principal()&&B.HP>0;});
}

struct FTarget
{
    const FHostile* Unit=nullptr;
    const FHostile* Nearest=nullptr;
    FVector Aim=FVector::ZeroVector;
    double Score=1.e10,Range=1.e10,Close=1.e10;
    bool BossVisible=false;
};

static FTarget Choose(AField& F,const FHostile* Boss,const FVector& Feet,const FVector& Eye,bool Finish,bool Rhythm)
{
    FTarget Found;
    for(const auto& B:F.Bots){
        if(B.HP<=0||!IsValid(B.Actor)||B.Cloaked)continue;
        const double Gap=FVector::Dist2D(Feet,B.Pos);
        if(Gap<Found.Close){Found.Nearest=&B;Found.Close=Gap;}
        const bool Chief=Boss==&B;
        const double Priority=Chief?(Rhythm?.04:Finish?.37:5.):
            (Gap<730.?.18:B.Wind>0?.47:1.);
        const double Grade=Priority*Gap;
        if((!Chief&&Grade>=Found.Score)||Gap>7200.)continue;
        for(int Slot:{3,2,1}){
            const FVector Point=Slot==3&&B.Boss()?Wildhunt::Aim(B):Wildhunt::Sample(B,Slot).Center;
            if(!FluxContact::Path(&F,Eye,Point))continue;
            if(Chief)Found.BossVisible=true;
            if(Grade<Found.Score){
                Found.Unit=&B;Found.Aim=Point;Found.Score=Grade;Found.Range=Gap;
            }
            break;
        }
    }
    return Found;
}

// Chase on a private flow field. The enemy field stays aimed at the player.
static FVector Approach(AField& F,FVisit& V,FVector Feet,FVector Goal)
{
    Goal=F.Nav.OnFloor(Goal);
    const FVector Direct=(Goal-Feet).GetSafeNormal2D();
    if(FBreadcrumbPath::Straight(F.Nav,Feet,Goal))return Direct;
    if(F.Age>=V.NextTurn||FVector::DistSquared(V.LastGoal,Goal)>320.*320.){
        V.NextTurn=F.Age+.29f;V.LastGoal=Goal;V.Course.Update(Goal);
    }
    const FVector Travel=V.Course.Direction(Feet);
    return Travel.IsNearlyZero()?Direct:Travel;
}

static FVector Orbit(AField& F,const FHostile& B,FVector Feet)
{
    const double Range=FVector::Dist2D(Feet,B.Pos);
    const auto In=(B.Pos-Feet).GetSafeNormal2D();
    const auto Side=FVector(-In.Y,In.X,0)*(int(F.Age/1.63f)%2?-1.:1.);
    const double Step=Range<870.?-.76:Range>1610.?.65:0.;
    const auto Move=In*Step+Side*.83;
    if(F.Nav.Walkable(Feet+Move*200.))return Move;
    if(F.Nav.Walkable(Feet+(In*Step-Side)*200.))return In*Step-Side*.83;
    return In*(Step<0?-.79:.79);
}

static FVector Destination(const AField& F,const H::FFight& Duel)
{
    const auto& C=Duel.Run;
    const int School=H::School(C.Id);
    if(School==2)return Duel.Aim;
    if(School==4){
        // The Lantern changes size while travelling. Stop beyond the swept
        // edge, with room for the capsule to coast to a halt.
        const auto Final=H::Sweep(C.Id,C.Pass,C.Turns,1.).Move(Duel.Mark);
        for(int D:{320,404,488,576,668})for(int N=0;N<24;++N){
            const double A=N*2.399963229728653+.47;
            const double X=D*FMath::Cos(A),Y=D*FMath::Sin(A);
            if(Final.In(X,Y)||Final.In(X+69,Y)||Final.In(X-69,Y)||
               Final.In(X,Y+69)||Final.In(X,Y-69))continue;
            const FVector Goal=Duel.Aim+Duel.Forward*X+Duel.Side*Y;
            if(F.Nav.Walkable(Goal)&&FBreadcrumbPath::Straight(F.Nav,Duel.Aim,Goal))return Goal;
        }
    }
    const auto Course=Breakshore::Demonstrate(C.Id,C.Pass,C.Turns,School==5?.47:1.,Duel.Mark);
    const FVector Along=Duel.Forward*Course.X;
    const FVector Across=Duel.Side*Course.Y;
    const FVector Goal=Duel.Aim+Along+Across;
    if(!Across.IsNearlyZero()&&!FBreadcrumbPath::Straight(F.Nav,Duel.Aim,Goal))
        return Duel.Aim+Along-Across;
    return Goal;
}

static bool Avoid(AField& F,FVisit& V,FVector Feet,FVector& Move,bool& Jump,bool Answering)
{
    const bool Grounded=F.GetCharacterMovement()->IsMovingOnGround();
    const FVector Here=F.GetActorLocation();
    bool Urgent=false;
    for(const auto& Mark:F.Zones){
        if(Mark.Spent||Mark.Life<=0)continue;
        const double Gap=FVector::Dist2D(Feet,Mark.Pos);
        if(Mark.Wave){
            const float Lead=FluxTactics::QuakeLead(Mark.Life,Gap);
            if(Grounded&&Lead>=0&&Lead<.24f&&F.Age-V.LastJump>.52f)Jump=true;
        }else if(Mark.Life<.64f&&Gap<Mark.Radius+77.){
            Move+=(Feet-Mark.Pos).GetSafeNormal2D()*1.65;
            Urgent|=Mark.Life<.21f&&Gap<Mark.Radius+10.;
        }
    }
    const auto Cue=FluxContact::BlastCue(F,Here);
    if(!Cue.Step.IsNearlyZero())Move=Cue.Step.GetSafeNormal2D();
    for(const auto& Bolt:F.Bolts){
        const double V2=Bolt.Velocity.SizeSquared();
        if(Bolt.Life<=0||V2<1.)continue;
        const double T=((Here-Bolt.Pos)|Bolt.Velocity)/V2;
        if(T<0.||T>.42||T>Bolt.Life)continue;
        const FVector Near=Bolt.Pos+Bolt.Velocity*T;
        if(FVector::DistSquared(Here+F.GetVelocity()*T,Near)>125.*125.)continue;
        if(T<.18)Urgent=true;
        if(Answering||T<.12)continue;
        auto Side=FVector(-Bolt.Velocity.Y,Bolt.Velocity.X,0).GetSafeNormal2D();
        if((Side|Move)<0)Side=-Side;
        if(!F.Nav.Walkable(Feet+Side*180.))Side=-Side;
        Move=Side;
        break;
    }
    return Urgent;
}

static void Pilot(AField& F,APlayerController& PC,FVisit& V,const FHostile* Boss,float Dt)
{
    const auto Feet=F.Nav.OnFloor(F.GetActorLocation());
    const auto Eye=F.Eye->GetComponentLocation();
    const auto* Duel=Boss?Boss->Diadem.Get():nullptr;
    const bool Active=Duel&&Duel->Run.Live();
    const bool Answering=Active&&F.Age-V.Tempo.LastPrime>=.21f;
    const int School=Duel?H::School(Duel->Run.Id):-1;
    const bool Rhythm=Answering&&School==2;
    const bool Finish=V.Tempo.Resolved>=2;
    const auto Seen=Choose(F,Boss,Feet,Eye,Finish,Rhythm);
    if(Seen.Unit)++V.Sees;
    auto* Target=Seen.Unit?Seen.Unit->Actor:nullptr;
    if(Target!=V.Target.Get()){V.Target=Target;V.Acquired=F.Age;}
    const bool Chief=Boss&&Seen.Unit==Boss;
    const auto* Pursue=Boss?Boss:Seen.Unit?Seen.Unit:Seen.Nearest;
    FVector Move=FVector::ZeroVector;
    const bool Reposition=Answering&&School!=2;
    if(Reposition){
        const auto& C=Duel->Run;
        const auto Goal=School==5&&C.FirstBeat?Duel->Aim:V.Answer;
        const double Brake=School==4?45.:School==5&&C.FirstBeat?62.:19.;
        if(FVector::DistSquared2D(Feet,Goal)>Brake*Brake)Move=Approach(F,V,Feet,Goal);
    }else if(Pursue){
        const bool Visible=Boss?Seen.BossVisible:Seen.Unit!=nullptr;
        const bool Close=FVector::DistSquared2D(Feet,Pursue->Pos)<2000.*2000.;
        if(Visible&&Close)Move=Orbit(F,*Pursue,Feet);
        else Move=Approach(F,V,Feet,Pursue->Pos);
    }
    FPad Pad;
    if(!Move.IsNearlyZero()&&F.GetVelocity().SizeSquared2D()<88.*88.)V.Blocked+=Dt;
    else V.Blocked=0;
    if(V.Blocked>.48f){
        V.Blocked=0;V.FreeUntil=F.Age+.37f;
        Pad.Jump=F.Age-V.LastJump>.85f&&F.GetCharacterMovement()->IsMovingOnGround();
    }
    if(F.Age<V.FreeUntil&&!Move.IsNearlyZero()){
        auto Side=FVector(-Move.Y,Move.X,0);
        const bool Left=F.Nav.Walkable(Feet-Side*167.);
        const bool Right=F.Nav.Walkable(Feet+Side*167.);
        if(Left==Right?(int(V.FreeUntil*1.7)%2==1):Left)Side=-Side;
        Move=(Move*.28+Side).GetSafeNormal2D();
    }
    const bool Urgent=Avoid(F,V,Feet,Move,Pad.Jump,Reposition);
    // The first safe lateral escape also exercises a real dodge and its
    // cooldown, even if the attacks thus far were completely avoidable.
    const bool Opening=Boss&&!V.Rolls&&V.Tempo.Resolved>0&&!Active&&F.Age-V.Tempo.LastResolve>.22f;
    const bool Attack=Boss&&Boss->Wind>0&&Boss->Wind<.18f;
    const auto Ahead=Move.GetSafeNormal2D();
    const bool Room=!Ahead.IsNearlyZero()&&F.Nav.Walkable(Feet+Ahead*260.)&&
        FBreadcrumbPath::Straight(F.Nav,Feet,Feet+Ahead*405.);
    Pad.Roll=!Pad.Jump&&F.DashCD<=0&&(Urgent||((Attack||Opening)&&Room));
    if(Pad.Jump)V.LastJump=F.Age;

    // No hitscan injection. Aiming has finite turn speed and an acquisition
    // delay on a newly visible target. Accuracy, spread, cover and recoil
    // remain controlled by the actual equipped weapon.
    auto Look=F.GetControlRotation();
    const FVector Toward=Seen.Unit?Seen.Aim-Eye:Move;
    bool Aligned=false;
    if(!Toward.IsNearlyZero()){
        const auto Want=Toward.Rotation();
        Look.Yaw=FMath::FixedTurn(Look.Yaw,Want.Yaw,Dt*293.);
        Look.Pitch=FMath::FixedTurn(Look.Pitch,Want.Pitch,Dt*194.);
        Look.Roll=0;
        PC.SetControlRotation(Look);
        Aligned=Seen.Unit&&F.Age-V.Acquired>=.115f&&(Look.Vector()|Want.Vector())>.9987;
    }
    Pad.Travel=FRotator(0,Look.Yaw,0).UnrotateVector(Move.GetClampedToMaxSize(1.));
    bool SafeShot=Aligned;
    if(Boss&&!Finish){
        // Preserve the chance to observe a second full attack. The same
        // logic must not accidentally kill the boss through a nearby add.
        if(Chief){
            const bool Beat=Rhythm&&(Duel->Run.Fraction()>.5f?!Duel->Run.FirstBeat:Duel->Run.FirstBeat);
            const bool WaitForRhythm=School==2&&(!Beat||Boss->HP<Boss->Max*.29f);
            const bool Hold=Boss->HP<Boss->Max*(V.Tempo.Resolved?.59f:.83f);
            SafeShot&=School==2?!WaitForRhythm:!Hold&&!Active;
        }else if(SafeShot){
            const auto Near=FMath::ClosestPointOnSegment(Boss->At(115),Eye,Seen.Aim);
            if(FVector::DistSquared(Near,Boss->At(115))<266.*266.)SafeShot=false;
        }
    }
    const bool Act=F.Age>=V.NextAction&&!Pad.Roll&&!Pad.Jump;
    Pad.Mend=Act&&F.Heal<=0&&F.HP<F.P->MaxHP()*.69f;
    Pad.Reload=Act&&!Pad.Mend&&!SafeShot&&!Rhythm&&F.Reload<=0&&F.Ammo<F.P->Magazine()*2/3;
    if(Pad.Mend||Pad.Reload)V.NextAction=F.Age+.35f;
    Pad.Shoot=SafeShot&&!Pad.Mend&&F.Reload<=0&&F.Ammo>0;
    Pad.Sight=Pad.Shoot&&!Pad.Roll&&!Reposition&&Seen.Range>710.;
    Pad.Send(PC,Dt);
}

static void Begin(AField& F,FRun& Run)
{
    Run.Visit={};
    auto& V=Run.Visit;
    const auto& Pair=Pairs[Run.Case];
    F.P=NewObject<UFluxSave>(GetTransientPackage());
    auto& P=*F.P;
    P.ProfileSlot=INDEX_NONE;
    P.CampaignSeed=F.Seed=Pair.Seed;
    P.JourneyId=P.Hero=P.PetSlot=0;
    P.Wave=Wave;P.CacheWave=0;P.Level=16;P.CycleSpec();
    F.Ready=true;F.Menu=F.Chart=F.Dead=F.Clear=false;F.Wait=0;
    F.Sector();
    V.Course=F.Nav;
    V.Profile=F.P.Get();V.HasProfile=true;
    V.LastAmmo=F.Ammo;V.LowHP=F.HP;V.LastFeet=F.GetActorLocation();
    UE_LOG(LogTemp,Display,TEXT("Crossing start id=%d seed=%d wave=%d plan=%d coast=%d host=%d siege=%d level=%d spec=%d weapon=%d hp=%.1f magazine=%d district=%s"),
        Pair.Rival,F.Seed,P.Wave,Pair.Plan,Pair.Coast,F.BossType,int(F.Opening.Siege.Enabled),P.Level,P.Spec,P.Equipped,F.HP,F.Ammo,*F.District);
}

static bool Deployed(AField& F,const FPairing& Pair,bool Siege)
{
    const auto& P=*F.P;
    const auto* Stage=Breakshore::Find(F.GetWorld());
    const int Plan=Breakshore::Card(uint32(F.LayoutSeed),P.Wave);
    const int Expected=H::Identity(Pair.Host,Pair.Seed,Wave);
    const int Selected=H::Select(F);
    const auto* Boss=Principal(F);
    const int Live=Boss&&Boss->Diadem?Boss->Diadem->Run.Id:-1;
    const auto Fresh=FluxFreshDistrictName(F.Seed,Wave);
    const int Profile=P.JourneyId==0&&P.Wave==Wave&&P.Spec==1&&P.Equipped==0&&P.Level==16;
    const int Ledger=!P.HighcourtLedger&&!P.HighcourtStars&&!P.BossKills&&!P.Kills;
    const int Host=F.HasBoss&&F.BossType==Pair.Host&&Selected==Pair.Rival&&Expected==Pair.Rival;
    const int Loadout=F.Ammo==P.Magazine()&&F.NextBoss==Wave&&F.Opening.Siege.Enabled==Siege;
    const int Stamp=F.Seed==Pair.Seed&&P.CampaignSeed==F.Seed&&P.BreakshoreWave==Wave;
    const int Map=Plan==Pair.Plan&&Breakshore::Coast(Plan)==Pair.Coast&&F.District==Fresh;
    // All fresh districts have windlass pads, including the original 350.
    // Only the coastal 30 attach a sea and active channels to that stage.
    const int Water=Stage&&Stage->Sites.District==Plan&&Stage->Sites.Num==Breakshore::Pads&&
        (Pair.Coast?Stage->Ocean.IsValid()&&!Stage->Sites.Channels.IsEmpty():
                    !Stage->Ocean.IsValid()&&Stage->Sites.Channels.IsEmpty());
    UE_LOG(LogTemp,Display,TEXT("Crossing selector id=%d profile=%d ledger=%d host=%d loadout=%d stamp=%d map=%d water=%d expected=%d selected=%d live=%d wave=%d next=%d journey=%d level=%d magazine=%d seed=%d deck=%d route=%d rain=%d plan=%d coast=%d sea=%d fresh=%s"),
        Pair.Rival,Profile,Ledger,Host,Loadout,Stamp,Map,Water,Expected,Selected,Live,P.Wave,F.NextBoss,P.JourneyId,P.Level,
        P.Magazine(),P.CampaignSeed,F.LayoutSeed,P.BreakshoreWave,P.RainfrontWave,Plan,Breakshore::Coast(Plan),
        Stage?Stage->Sites.District:-1,*Fresh);
    return Profile&&Ledger&&Host&&Loadout&&Stamp&&Map&&Water;
}

static void Status(const AField& F,const FRun& Run,const FHostile* B)
{
    const auto& V=Run.Visit;
    const auto Pos=F.GetActorLocation();
    const auto* Target=V.Target.Get();
    UE_LOG(LogTemp,Display,TEXT("Crossing progress id=%d age=%.3f hp=%.1f at=%.0f,%.0f,%.0f boss=%.1f gap=%.0f aim=%d left=%d alive=%d kills=%d ammo=%d shots=%d rolls=%d casts=%d results=%d"),
        Pairs[Run.Case].Rival,F.Age,F.HP,Pos.X,Pos.Y,Pos.Z,B?B->HP:0.f,
        B?FVector::Dist2D(Pos,B->Pos):-1.,int(Target!=nullptr),F.Left,F.Bots.Num(),F.P->Kills,
        F.Ammo,V.Rounds,V.Rolls,V.Tempo.Calls,V.Tempo.Resolved);
}

static const TCHAR* Observe(AField& F,FRun& Run,const FHostile* Boss)
{
    auto& V=Run.Visit;
    const auto& P=*F.P;
    const int Id=Pairs[Run.Case].Rival;
    const auto Pos=F.GetActorLocation();
    if(Pos.ContainsNaN()||!FMath::IsFinite(F.HP)||!FMath::IsFinite(F.Age))return TEXT("nonfinite player");
    ++V.Steps;
    V.LowHP=FMath::Min(V.LowHP,F.HP);V.Walked+=FVector::Dist2D(Pos,V.LastFeet);V.LastFeet=Pos;
    V.Most=FMath::Max(V.Most,int(F.Bots.Num()));
    V.Bolts=FMath::Max(V.Bolts,int(F.Bolts.Num()));
    V.Warnings=FMath::Max(V.Warnings,int(F.Zones.Num()));
    if(F.Ammo<V.LastAmmo)V.Rounds+=V.LastAmmo-F.Ammo;
    if(F.Ammo>V.LastAmmo&&V.Loading)++V.Reloads;
    V.Loading=F.Reload>0;V.LastAmmo=F.Ammo;
    if(F.Heal>0&&!V.Healing)++V.Heals;
    if(F.Evade>0&&!V.Defending)++V.Evades;
    if(F.DashCD>0&&!V.OldDash)++V.Rolls;
    V.Healing=F.Heal>0;V.Defending=F.Evade>0;V.OldDash=F.DashCD>0;
    if(F.Dead||F.HP<=0||F.Revived)return TEXT("pilot lost");
    if(F.Menu||F.Chart||!F.Ready||P.Equipped!=0||P.JourneyId!=0)return TEXT("unexpected control state");
    if(F.Age>=(Run.Siege?175.f:69.f))return TEXT("fight timeout");
    if(F.Age>=V.LogAt){Status(F,Run,Boss);V.LogAt=F.Age+4.f;}
    if(Boss){
        if(!Boss->Diadem||Boss->Diadem->Run.Id!=Id||Boss->Type!=Pairs[Run.Case].Host||
           !IsValid(Boss->Actor)||Boss->Pos.ContainsNaN()||!FMath::IsFinite(Boss->HP)||
           V.BossDown>=0||P.BossKills||P.HighcourtLedger)return TEXT("wrong or repeated warden");
        if(!V.WasBoss){
            if(Boss->Diadem->Run.Turns)return TEXT("missed arrival");
            V.WasBoss=true;V.BossUp=V.LastContact=F.Age;
            UE_LOG(LogTemp,Display,TEXT("Crossing arrival id=%d age=%.4f hp=%.1f"),Id,F.Age,Boss->HP);
        }
        const int Before=V.Tempo.Calls;
        if(const auto* Error=V.Tempo.Observe(*Boss,F.Age))return Error;
        if(V.Tempo.Calls!=Before){
            V.Answer=Destination(F,*Boss->Diadem);
            V.LastContact=F.Age;
        }
        if(Boss->HP<V.LastHP)V.LastContact=F.Age;
        V.LastHP=Boss->HP;
        if(F.Age-V.LastContact>17.f)return TEXT("warden stalled");
        if(F.Age-V.BossUp>=1.5f){
            // Renderer counters refer to a preceding frame. Aggregate over
            // the moving fight, never as a per-attack attribution.
            V.Samples.Add();
            BreakshoreReads::FAudit Audit;
            if(!BreakshoreReads::Inspect(F,Audit))return TEXT("invalid threat display");
            ++V.Audits;
            V.Bars=FMath::Max(V.Bars,Audit.Count);V.Response+=int(Audit.Response>0);
            V.ReadMs+=Audit.Millis;V.MaxReadMs=FMath::Max(V.MaxReadMs,Audit.Millis);
        }
    }else if(V.WasBoss&&V.BossDown<0){
        V.BossDown=F.Age;
        UE_LOG(LogTemp,Display,TEXT("Crossing defeat id=%d age=%.4f alive=%d left=%d hp=%.1f casts=%d repeats=%d results=%d"),
            Id,F.Age,F.Bots.Num(),F.Left,F.HP,V.Tempo.Calls,V.Tempo.PairsSeen,V.Tempo.Resolved);
        if(V.Tempo.Resolved<2||V.Tempo.PairsSeen<1)return TEXT("early defeat");
        if(P.BossKills!=1||P.LastRewardedBossWave!=Wave||P.HighcourtLedger!=(int64(1)<<Id))return TEXT("missing reward");
    }else if(!V.WasBoss&&!Run.Siege)return TEXT("missing warden");
    return nullptr;
}

static const TCHAR* FinishVisit(AField& F,FRun& Run)
{
    auto& V=Run.Visit;
    const auto& C=V.Tempo;
    const auto& P=*F.P;
    const auto& Pair=Pairs[Run.Case];
    const int Id=Pair.Rival;
    const int64 Bit=int64(1)<<Id;
    if(!V.WasBoss||V.BossDown<=V.BossUp||!F.Clear||F.Dead||F.HP<=0||F.BossPending||
        F.Left||F.Bots.Num()||P.Wave!=Wave+1||P.Kills<=1)return TEXT("sector did not clear");
    ++Run.Clears;
    const bool Medal=C.Counters>0||C.Slips>=2;
    if(P.BossKills!=1||P.LastRewardedBossWave!=Wave||P.HighcourtLedger!=Bit||
        P.HighcourtStars!=(Medal?Bit:0))return TEXT("claim or medal changed");
    ++Run.Rewards;
    if(Pair.Coast)++Run.Coasts;
    if(C.Resolved<2||!C.PairsSeen||C.PairsSeen!=C.Calls-1||
        C.Shortest<=0||C.Longest<C.Shortest)return TEXT("second attack not observed");
    ++Run.Repeats;
    V.Samples.Report(TEXT("Crossing"),Id,TEXT("Duel"));
    UE_LOG(LogTemp,Display,TEXT("Crossing tempo id=%d signatures=%d repeats=%d minGap=%.4f maxGap=%.4f ordinary=%d pairs=%d minWind=%.4f maxWind=%.4f counters=%d evaded=%d hits=%d"),
        Id,C.Calls,C.PairsSeen,C.Shortest,C.Longest,C.Standard,C.StandardPairs,C.StandardPairs?C.OrdinaryMin:0.f,C.OrdinaryMax,C.Counters,C.Slips,C.Hits);
    UE_LOG(LogTemp,Display,TEXT("Crossing field id=%d samples=%d bars=%d responses=%d meanReadMs=%.5f peakReadMs=%.5f pilotMs=%.5f peakPilotMs=%.5f maxAlive=%d maxBolts=%d maxZones=%d"),
        Id,V.Audits,V.Bars,V.Response,V.ReadMs/FMath::Max(1,V.Audits),V.MaxReadMs,
        V.SteeringMs/FMath::Max(1,V.Steps),V.MaxSteeringMs,V.Most,V.Bolts,V.Warnings);
    UE_LOG(LogTemp,Display,TEXT("Crossing result id=%d wave=%d coast=%d age=%.4f fight=%.4f kills=%d award=%d medal=%d hp=%.1f minHP=%.1f steps=%d travel=%.0f shots=%d reloads=%d rolls=%d evades=%d heals=%d"),
        Id,P.Wave,Pair.Coast,F.Age,V.BossDown-V.BossUp,P.Kills,P.BossKills,int(Medal),F.HP,V.LowHP,
        V.Steps,V.Walked,V.Rounds,V.Reloads,V.Rolls,V.Evades,V.Heals);
    if(V.Sees<20||V.Walked<820.||V.Audits<30||V.Audits!=V.Samples.Game.Num()||
       V.Rounds<16||!V.Reloads||!V.Rolls||!V.Evades)return TEXT("incomplete input or timing coverage");
    ++Run.DuelsWon;
    Run.Rounds+=V.Rounds;Run.Reloads+=V.Reloads;Run.Rolls+=V.Rolls;
    Run.Counters+=C.Counters;Run.StandardPairs+=C.StandardPairs;
    return nullptr;
}
}

void FluxCrossingTrial(AField& F,float Previous)
{
    namespace B=BreakshoreCrossing;
    static B::FRun Run;
    const auto* Command=FCommandLine::Get();
    if(Previous<=0||Run.Owner.Get()!=&F){
        Run={};Run.Owner=&F;
        int Requested=0;
        Run.Single=FParse::Value(Command,TEXT("FluxCrossingCase="),Requested);
        if(Run.Single)Run.Case=Requested>=1&&Requested<=B::Duels?Requested-1:INDEX_NONE;
        Run.Siege=FParse::Param(Command,TEXT("FluxSiege"));
    }
    if(Run.Ended)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    const float Dt=FMath::Clamp(F.Clock-Previous,.001f,.05f);
    auto Neutral=[&](){if(PC)B::FPad{}.Send(*PC,Dt);};
    auto Check=[&](bool OK,const TCHAR* What,bool Recoverable=false){
        ++Run.Checks;
        if(OK)return true;
        Neutral();
        if(F.P&&Run.Case>=0&&Run.Case<B::Duels){
            B::Status(F,Run,B::Principal(F));
            for(const auto& Unit:F.Bots){
                UE_LOG(LogTemp,Display,TEXT("Crossing survivor type=%d at=%.1f,%.1f,%.1f hp=%.2f wind=%.3f blocked=%.3f"),
                    Unit.Type,Unit.Pos.X,Unit.Pos.Y,Unit.Pos.Z,Unit.HP,Unit.Wind,Unit.Blocked);
            }
        }
        if(Recoverable&&Run.Case>=0&&Run.Case<B::Duels){
            Run.Rejected|=1<<Run.Case;
            UE_LOG(LogTemp,Display,TEXT("Crossing rejected id=%d case=%d reason=%s"),B::Pairs[Run.Case].Rival,Run.Case+1,What);
            if(!Run.Single&&Run.Case+1<B::Duels){
                Run.Visit.HasProfile=false;
                ++Run.Case;
                return false;
            }
        }
        F.TrialFail=Run.Ended=true;
        UE_LOG(LogTemp,Error,TEXT("Crossing FAIL %s case=%d clock=%.3f checks=%d clears=%d awards=%d rejected=%d"),
            What,Run.Case+1,F.Clock,Run.Checks,Run.Clears,Run.Rewards,Run.Rejected);
        FPlatformMisc::RequestExit(false);
        return false;
    };
    if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&F.P&&
        F.GetWorld()&&F.Eye&&PC&&F.GetCharacterMovement()&&F.P->GetOuter()==GetTransientPackage()&&
        !F.P->ReadOnly()&&!F.SaveFail&&!F.TrialFail&&!F.P->SaveRevision()&&
        FParse::Param(Command,TEXT("NoGamepad"))&&FParse::Param(Command,TEXT("RenderOffscreen"))&&
        Run.Case>=0&&Run.Case<B::Duels&&(!Run.Siege||Run.Single),TEXT("isolated rendering and profile")))return;
    if(!Check(F.Clock<295.f,TEXT("gameplay budget")))return;
    if(F.Clock<.34f){Neutral();return;}
    auto& V=Run.Visit;
    if(!V.HasProfile){
        Neutral();
        B::Begin(F,Run);
        ++Run.Checks;
        if(!B::Deployed(F,B::Pairs[Run.Case],Run.Siege)){
            // Keep the observed failure even if combat later succeeds. Only
            // continue controlling the exact intended, isolated live opponent.
            Run.Rejected|=1<<Run.Case;
            const auto* Arrived=B::Principal(F);
            const bool Intended=Arrived&&Arrived->Diadem&&Arrived->Diadem->Run.Id==B::Pairs[Run.Case].Rival;
            if(!Intended||Run.Single){Check(false,TEXT("campaign selector or loadout"),true);return;}
            UE_LOG(LogTemp,Display,TEXT("Crossing rejected id=%d case=%d reason=selector"),B::Pairs[Run.Case].Rival,Run.Case+1);
        }
    }
    if(!Check(V.Profile.Get()==F.P.Get()&&F.P->ProfileSlot==INDEX_NONE&&!F.P->SaveRevision(),
        TEXT("profile changed or written")))return;
    const auto* Boss=B::Principal(F);
    if(const auto* Error=B::Observe(F,Run,Boss)){
        const bool Safe=FMath::IsFinite(F.Age)&&FMath::IsFinite(F.HP)&&!F.GetActorLocation().ContainsNaN()&&
            !F.Bots.ContainsByPredicate([](const FHostile& Unit){
                return !IsValid(Unit.Actor)||Unit.Pos.ContainsNaN()||!FMath::IsFinite(Unit.HP);
            });
        Check(false,Error,Safe);return;
    }
    if(F.Clear){
        Neutral();
        if(const auto* Error=B::FinishVisit(F,Run)){Check(false,Error,true);return;}
        V.HasProfile=false;
        if(!Run.Single&&Run.Case+1<B::Duels){++Run.Case;return;}
        const int Expected=Run.Single?1:B::Duels;
        if(!Check(!Run.Rejected&&Run.Clears==Expected&&Run.DuelsWon==Expected&&Run.Rewards==Expected&&Run.Repeats==Expected&&
            (Run.Single||(Run.Coasts==3&&Run.StandardPairs>0&&Run.Counters>0)),TEXT("incomplete coverage")))return;
        Run.Ended=true;
        UE_LOG(LogTemp,Display,TEXT("Crossing %s PASS duels=%d clears=%d rewards=%d coasts=%d repeats=%d writes=0 checks=%d shots=%d reloads=%d rolls=%d counters=%d windPairs=%d elapsed=%.3f"),
            Run.Single?TEXT("diagnostic"):TEXT("complete"),Run.DuelsWon,Run.Clears,Run.Rewards,Run.Coasts,
            Run.Repeats,Run.Checks,Run.Rounds,Run.Reloads,Run.Rolls,Run.Counters,Run.StandardPairs,F.Clock);
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(F.Age<.18f){Neutral();return;}
    const double Started=FPlatformTime::Seconds();
    B::Pilot(F,*PC,V,Boss,Dt);
    const double Millis=(FPlatformTime::Seconds()-Started)*1000.;
    V.SteeringMs+=Millis;V.MaxSteeringMs=FMath::Max(V.MaxSteeringMs,Millis);
}
#endif
