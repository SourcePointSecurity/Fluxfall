#include "LifelinePrivate.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "LifelineLearner.h"
#include "Wildhunt.h"
#include "PetBond.h"
#include "BlastCue.h"
#include "Tactics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

// Continue the real title-screen pilot in HarborRun.cpp. Read the same
// contacts, route and objectives that drive the player's HUD. The only
// outputs to the simulation are Xbox input events and a rate-limited look.
namespace LifelineHarbor
{
using namespace LifelineOps;

struct FPad
{
    FVector Travel=FVector::ZeroVector;
    FVector2D Thumb=FVector2D::ZeroVector;
    bool LT=false,RT=false,View=false,LB=false,RB=false;
    bool A=false,B=false,X=false,Y=false,Down=false,Right=false;
    void Write(APlayerController& PC,float Dt)const
    {
        const auto Device=FInputDeviceId::CreateFromInternalId(0);
        auto Key=[&](FKey K,bool Pressed)
        {
            if(PC.IsInputKeyDown(K)!=Pressed)
                PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,Pressed?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        };
        auto Axis=[&](FKey K,float Value)
        {
            PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,Value,Dt,1,FPlatformTime::Cycles64()));
        };
        Axis(EKeys::Gamepad_LeftX,float(Travel.Y));Axis(EKeys::Gamepad_LeftY,float(Travel.X));
        Axis(EKeys::Gamepad_RightX,float(Thumb.X));Axis(EKeys::Gamepad_RightY,float(Thumb.Y));
        Axis(EKeys::Gamepad_LeftTriggerAxis,LT?1.f:0.f);Axis(EKeys::Gamepad_RightTriggerAxis,RT?1.f:0.f);
        Key(EKeys::Gamepad_Special_Left,View);Key(EKeys::Gamepad_FaceButton_Bottom,A);
        Key(EKeys::Gamepad_FaceButton_Right,B);Key(EKeys::Gamepad_FaceButton_Left,X);
        Key(EKeys::Gamepad_FaceButton_Top,Y);Key(EKeys::Gamepad_LeftShoulder,LB);
        Key(EKeys::Gamepad_RightShoulder,RB);Key(EKeys::Gamepad_DPad_Down,Down);Key(EKeys::Gamepad_DPad_Right,Right);
    }
};

struct FPilot
{
    TWeakObjectPtr<AField> Owner;
    FFluxNav Course;
    FVector LastGoal=FVector::ZeroVector;
    int32 Deaths=0,Stage=-1,Clips=0,Ammo=-1,Attempts=0,Radio=0,Orders=0;
    float Start=0,NextAction=0,NextTurn=0,NextSplit=0,NextCall=0,LastJump=-5;
    float Broadcast=0,Blocked=0,Unstick=0,Contest=0,ChartAt=0;
    bool Planned=false;
    // Slower camera reactions are a separate, optional depth fixture.
    // Normal fresh tours retain their original full-speed controller.
    bool Drift=false,Learner=false,RescuePilot=false;
    int32 ReturnFrames=0;
    FLanceLesson Lesson;
    FTrainingStick Trainer;
    int32 DirectTurns=0;
    float Acquired=0;
    TWeakObjectPtr<AActor> AimTarget;
    ECall Message=ECall::Shelters;
    bool Ended=false,Between=false,BossSeen=false,PetSeen=false;
    void Depart(const AField& F,const FRun& R)
    {
        ++Attempts;Course=F.Nav;Stage=-1;Between=BossSeen=PetSeen=false;
        LastGoal=FVector::ZeroVector;NextTurn=NextAction=Blocked=Unstick=Contest=0;
        Broadcast=ChartAt=0;Planned=false;NextCall=F.Clock+.45f;Orders=Radio=0;Ammo=-1;Clips=0;
        UE_LOG(LogTemp,Display,TEXT("LifelineHarbor sortie hero=%d attempt=%d seed=%u layout=%d jobs=%d,%d warden=%d budget=%.1f district=%s"),
            F.P->Hero,Attempts,R.Route.Seed,F.LayoutSeed,int(R.Route.Jobs[0]),int(R.Route.Jobs[1]),R.Route.Boss,R.Route.Time,*F.District);
    }
    // LT settles before View, then move the centred right stick only after
    // the command wheel is visible. Return to neutral before combat resumes.
    bool Signal(const AField& F,const FRun& R,FPad& Keys,bool Aligned,bool RingAim)
    {
        const float T=F.Clock;
        if(Broadcast<=0&&T>=NextCall&&F.GetCharacterMovement()->IsMovingOnGround()&&!F.Slip.Traveling()&&
           !F.Mobility.Launch&&!F.Mobility.Airborne&&!F.PadFeel.BlockLeft)
        {
            const bool Rescue=F.HP<F.P->MaxHP()*(Learner?.47f:.62f)||R.Upright()<(Learner?2:Wing);
            const bool Supply=!Learner&&R.Manifest.Stage==EStage::Lift&&R.Aboard;
            if(R.SupportCD<=0&&R.Manifest.OrderCharge>=1&&(Rescue||(Supply&&!Orders)))
                Message=ECall::Shelters;
            else if(Lesson.Enabled&&Lesson.TryCall(RingAim,
                R.Aboard&&R.Contested&&R.LanceTip.Visible()&&R.StrikeCD<=0&&
                R.Manifest.OrderCharge>=Cost(ECall::Barrage),R.Support))
                Message=ECall::Barrage;
            else if(!Learner&&!Radio&&Aligned&&R.Ward.IsValid()&&R.Manifest.Stage==EStage::Warden&&R.Manifest.OrderCharge>=2&&R.StrikeCD<=0)
                Message=ECall::Barrage;
            else return false;
            Broadcast=T;
        }
        if(Broadcast<=0)return false;
        const float Age=T-Broadcast;
        Keys.LT=Age<.92f;
        Keys.View=Age>=.18f&&Age<.82f;
        if(R.Choosing&&Age>=.48f&&Age<.75f)
            Keys.Thumb=FVector2D(Message==ECall::Shelters?.86:-.86,-.5);
        if(Age>=1.10f)
        {
            Broadcast=0;NextCall=T+2.f;
            // The lesson counts confirmed paid calls in the depth observer.
            if(Message==ECall::Barrage){if(!Lesson.Enabled)++Radio;}
            else ++Orders;
        }
        return true;
    }
    // Use a private destination flood. A navigation correction in the
    // controller must never repoint the enemies' shared pursuit field.
    FVector Steer(const AField& F,FVector Feet,FVector Goal,float Dt,bool& Jump)
    {
        if(F.Clock>=NextTurn||FVector::DistSquared(LastGoal,Goal)>320.*320.)
        {
            NextTurn=F.Clock+.31f;LastGoal=Goal;Course.Update(Goal);
        }
        FVector Heading=FBreadcrumbPath::Straight(F.Nav,Feet,Goal)?
            (Goal-Feet).GetSafeNormal2D():Course.Direction(Feet);
        if(Heading.IsNearlyZero())Heading=(Goal-Feet).GetSafeNormal2D();
        Blocked=F.GetVelocity().SizeSquared2D()<88.*88.?Blocked+Dt:0;
        if(Blocked>.46f)
        {
            Blocked=0;Unstick=F.Clock+.38f;
            Jump=F.Clock-LastJump>.85f&&F.GetCharacterMovement()->IsMovingOnGround();
        }
        if(F.Clock<Unstick)
        {
            const FVector Side(-Heading.Y,Heading.X,0);
            const bool Left=F.Nav.Walkable(Feet-Side*132.),Right=F.Nav.Walkable(Feet+Side*132.);
            const bool Turn=Left==Right?(int(Unstick*1.9f)%2==1):Right;
            Heading=(Heading*.32+Side*(Turn?1.:-1.)).GetSafeNormal2D();
        }
        return Heading;
    }
};

struct FContact
{
    int32 Index=INDEX_NONE,Nearby=0;
    double Range=1.e9,Grade=1.e9;
    FVector Hit=FVector::ZeroVector;
    bool Primary=false;
    void Scan(const AField& F,const FRun& R,FVector Feet,FVector Eye,int32 Hunt,const FPilot& S)
    {
        for(int32 I=0;I<F.Bots.Num();++I)
        {
            const auto& B=F.Bots[I];
            if(B.HP<=0||B.Cloaked)continue;
            const double Gap=FVector::Dist2D(Feet,B.Pos);
            if(Gap<860.)++Nearby;
            const bool Blocking=R.Manifest.Stage==EStage::Lift&&FVector::DistSquared2D(B.Pos,R.Site[Pad])<530.*530.;
            const bool Kept=S.Learner&&S.AimTarget.Get()==B.Actor;
            if(S.Learner&&!InReach(Gap,(B.Pos-Eye).GetSafeNormal()|F.GetControlRotation().Vector(),
                                   Blocking||I==Hunt,Kept))continue;
            const double Priority=Gap*(Blocking?.14:I==Hunt?.58:1.)*(Kept?.76:1.);
            if(Priority>=Grade||Gap>7900.)continue;
            for(int32 Point=0;Point<3;++Point)
            {
                // Center mass first on regulars. Wardens can have visible
                // opening windows that require their marked weak point.
                const int32 Slot=S.Learner&&!B.Boss()?Point+1:3-Point;
                const auto AimAt=Slot==3&&B.Boss()?Wildhunt::Aim(B):Wildhunt::Sample(B,Slot).Center;
                if(!Clear(F,Eye,AimAt))continue;
                Grade=Priority;Index=I;Range=Gap;Hit=AimAt;Primary=I==Hunt;
                break;
            }
        }
    }
};

static bool Evade(AField& F,FPilot& S,FVector Feet,FVector& Move,bool& Jump)
{
    bool Dash=false;
    const bool Grounded=F.GetCharacterMovement()->IsMovingOnGround();
    for(const auto& Mark:F.Zones)
    {
        if(Mark.Spent||Mark.Life<=0)continue;
        const double Gap=FVector::Dist2D(Feet,Mark.Pos);
        if(Mark.Wave)
        {
            const float Lead=FluxTactics::QuakeLead(Mark.Life,Gap);
            if(Grounded&&Lead>=0&&Lead<.24f&&F.Clock-S.LastJump>.52f)Jump=true;
        }
        else if(Mark.Life<.72f&&Gap<Mark.Radius+90.f)
        {
            Move+=(Feet-Mark.Pos).GetSafeNormal2D()*1.53;
            if(Mark.Life<.15f&&Gap<Mark.Radius+10.f)Dash=true;
        }
    }
    const auto Cue=FluxContact::BlastCue(F,F.GetActorLocation());
    if(!Cue.Step.IsNearlyZero())Move=Cue.Step.GetSafeNormal2D();
    return Dash;
}

static void Drive(AField& F,APlayerController& PC,FPilot& S,const FRun& R,FPad& Keys,float Dt)
{
    const auto& P=*F.P;
    const auto Feet=Floor(F),Eye=F.Eye->GetComponentLocation();
    const int32 Hunt=Find(F,R.Tender.Paused?R.Tender.Blocker:R.Tender.Leg.Moving()?R.Tender.Patrol:R.Hunting?R.Quarry:R.Ward);
    const bool Lift=R.Manifest.Stage==EStage::Lift;
    FContact Threat;
    Threat.Scan(F,R,Feet,Eye,Hunt,S);
    const bool Seen=Threat.Index>=0;
    bool Jump=false,Scan=false,Helping=false;
    FVector Destination=R.Target(F);
    // Prioritise a casualty we can actually reach. The medic may already
    // have another assignment. Keep a final approach inside the lift ring.
    const bool ProtectRing=StayAtPad(Lift,R.Extracting||R.Aboard,S.RescuePilot);
    double Best=ProtectRing?372.:840.;
    for(const auto& A:R.Team)
    {
        const double Gap=FVector::Dist2D(Feet,A.Feet);
        if(!A.Down()||Gap>=Best||A.Bleed<2.f||!F.Nav.Connected(A.Feet))continue;
        if(ProtectRing&&FVector::Dist2D(A.Feet,R.Site[Pad])>355.)continue;
        Destination=A.Feet;Helping=true;Best=Gap;
    }
    if(Helping&&Lift&&!ProtectRing)++S.ReturnFrames;
    if(!Helping&&R.Manifest.Working()&&R.Job()==EJob::Listen)
    {
        const FVector Sensor=Destination+FVector(0,0,116);
        if(FVector::Dist(Eye,Sensor)<2070.&&Clear(F,Eye,Sensor)&&(!Seen||Threat.Range>475.||R.Charge>1.05f))
            Scan=true;
    }
    const bool Pursue=Hunt>=0&&!Helping;
    const bool Duel=Pursue&&Threat.Primary&&Threat.Range<2050.;
    const double Stop=Helping?136.:Lift?172.:165.;
    const bool Travel=!Scan&&!Duel&&(Pursue||!Close(F,Feet,Destination,Stop));
    FVector Move=Travel?S.Steer(F,Feet,Destination,Dt,Jump):FVector::ZeroVector;
    if(!Travel)S.Blocked=0;
    auto Look=F.GetControlRotation();
    const bool Fighting=Seen&&!Scan;
    const FVector Toward=Scan?Destination+FVector(0,0,116)-Eye:Fighting?Threat.Hit-Eye:Move;
    bool Aligned=false;
    if(S.Drift||S.Learner)
    {
        AActor* Contact=Seen?F.Bots[Threat.Index].Actor:nullptr;
        if(Contact!=S.AimTarget.Get()){S.AimTarget=Contact;S.Acquired=F.Clock;}
    }
    FVector2D Axes=FVector2D::ZeroVector;
    if(!Toward.IsNearlyZero())
    {
        const auto Want=Toward.Rotation();
        if(S.Learner)
        {
            const auto Delta=(Want-Look).GetNormalized();
            const double Error=FMath::Sqrt(Delta.Yaw*Delta.Yaw+Delta.Pitch*Delta.Pitch);
            Aligned=Fighting&&PatientTrigger(F.Clock-S.Acquired,Error,Threat.Range);
            if(!F.PadFeel.BlockLook)
            {
                const double Rate=FluxPad::SightMultiplier(F.PadFeel.Config,F.Aim);
                const auto Raw=S.Trainer.Move(Delta.Yaw,Delta.Pitch*F.Tune[4],F.Stick.X,F.Stick.Y,
                    225.*Rate*F.Tune[0],165.*Rate*F.Tune[1],Dt,F.Tune[3]);
                Axes=FVector2D(Raw.X,Raw.Y);
            }
            else S.Trainer.Center();
        }
        else
        {
            Look.Yaw=FMath::FixedTurn(Look.Yaw,Want.Yaw,Dt*(S.Drift?168.:320.));
            Look.Pitch=FMath::FixedTurn(Look.Pitch,Want.Pitch,Dt*(S.Drift?129.:215.));
            Look.Roll=0;
            PC.SetControlRotation(Look);++S.DirectTurns;
            Aligned=Fighting&&(Look.Vector()|Want.Vector())>.9983;
            if(S.Drift)Aligned&=F.Clock-S.Acquired>.18f;
        }
    }
    else if(S.Learner)S.Trainer.Center();
    const bool RingAim=S.Lesson.Enabled&&Aligned&&Seen&&
        FVector::DistSquared2D(F.Bots[Threat.Index].Pos,R.Site[Pad])<=Block*Block;
    if(S.Signal(F,R,Keys,Aligned&&Threat.Primary&&Threat.Range<4400.,RingAim))
    {
        if(S.Learner)S.Trainer.Center();
        return;
    }
    if(S.Learner)Keys.Thumb=Axes;
    const FRotator Facing(0,Look.Yaw,0);
    if(Duel)
    {
        const float Side=int(F.Clock/1.6f)%2?.87f:-.87f;
        const double Step=Threat.Range<825.?-.77:Threat.Range>1680.?.61:0.;
        Move=Facing.RotateVector(FVector(Step,Side,0));
        if(!F.Nav.Walkable(Feet+Move*180.))Move=Facing.RotateVector(FVector(Step,-Side,0));
    }
    const bool Dodge=!Scan&&Evade(F,S,Feet,Move,Jump);
    if(Jump)S.LastJump=F.Clock;
    Keys.Travel=Facing.UnrotateVector(Move.GetClampedToMaxSize(1.));
    if(S.Drift&&!Dodge)Keys.Travel*=.84;
    if(S.Learner)
    {
        if(F.PadFeel.BlockMove)Keys.Travel=FVector::ZeroVector;
        else if(!Dodge)Keys.Travel*=.79;
    }
    if(R.Guiding()&&!Helping&&!Pursue&&!R.Tender.Returning&&!Dodge&&
       FVector::DistSquared2D(Feet,R.Tender.Feet)>975.*975.)Keys.Travel*=.67;
    Keys.A=Jump;
    Keys.B=!Jump&&F.DashCD<=0&&Dodge;
    Keys.RT=Aligned;
    if(Scan){Keys.LT=true;return;}
    const int32 Lane=P.Calling()%3;
    const bool Act=F.Clock>=S.NextAction&&!Keys.A&&!Keys.B;
    if(S.Learner)
    {
        // A first sortie without learned ability chains. Hip fire while
        // crossing ground. Release LT before using a shoulder button.
        const bool Heal=Act&&F.Heal<=0&&F.HP<.57f*P.MaxHP();
        const bool Nova=Act&&!Heal&&F.Pulse<=0&&(Threat.Nearby>=3||Threat.Range<375.);
        const bool Reload=Act&&!Heal&&!Nova&&!Seen&&F.Ammo<P.Magazine()/3&&F.Reload<=0;
        const bool Neutral=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)<.13f;
        Keys.LT=!Travel&&Aligned&&Threat.Range>1050.&&!Dodge&&!Heal&&!Nova&&!Reload;
        Keys.LB=Heal&&Neutral;Keys.RB=Nova&&Neutral;Keys.X=Reload&&Neutral;
        if(Keys.LB||Keys.RB||Keys.X)S.NextAction=F.Clock+.92f;
        return;
    }
    const bool Heal=Act&&F.Heal<=0&&F.HP<.74f*P.MaxHP();
    const bool Nova=Act&&!Heal&&F.Pulse<=0&&(Threat.Nearby>=2||Threat.Range<465.);
    const bool Cast=Act&&!Heal&&!Nova&&Aligned;
    const bool Signature=Cast&&F.Calling.CD<=0&&!F.Calling.Active();
    const bool Art=Cast&&!Signature&&!F.Arts.Slots[Lane].Up&&F.Arts.Slots[Lane].CD<=0;
    const bool Spark=Cast&&!Signature&&!Art&&F.Magic.Cooldown[0]<=0&&F.Magic.Mana>=P.Spell(0).Cost;
    const bool Power=Cast&&!Signature&&!Art&&!Spark&&F.HeroCD<=0;
    const bool Flame=Cast&&!Signature&&!Art&&!Spark&&!Power&&F.Magic.Cooldown[1]<=0&&F.Magic.Mana>=P.Spell(1).Cost;
    const bool Reload=Act&&!Heal&&!Nova&&!Seen&&F.Ammo<P.Magazine()/2&&F.Reload<=0;
    const bool Aimed=!Travel&&Aligned&&Threat.Range>810.&&!Dodge;
    Keys.LT=Signature||Spark||Flame||(Aimed&&!Art&&!Heal&&!Nova);
    Keys.Y=Signature||Art;
    Keys.LB=Heal||Spark||(Art&&Lane==0);
    Keys.RB=Nova||Flame||(Art&&Lane==2);
    Keys.X=Reload||(Art&&Lane==1);
    Keys.Down=Power;
    if(Keys.X||Keys.Y||Keys.Down||Keys.LB||Keys.RB)S.NextAction=F.Clock+.45f;
}
}

void FluxLifelineTour(AField& F,APlayerController& PC,float Previous)
{
    using namespace LifelineHarbor;
    static FPilot S;
    if(S.Owner.Get()!=&F){S=FPilot{};S.Owner=&F;S.Start=F.Clock;}
    if(S.Ended)return;
    const float T=F.Clock,Dt=FMath::Max(.001f,T-Previous);
    FPad Keys;
    auto Fail=[&](const TCHAR* Why)
    {
        FPad{}.Write(PC,Dt);
        F.TrialFail=S.Ended=true;
        UE_LOG(LogTemp,Error,TEXT("HarborRun journey FAIL %s route=3 hero=%d seed=%d time=%.2f stage=%d deaths=%d hp=%.1f bots=%d"),
           Why,F.P?F.P->Hero:-1,F.Seed,T-S.Start,S.Stage,S.Deaths,F.HP,F.Bots.Num());
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||F.SaveFail||
       !F.P||!F.Eye||!F.Lifeline.Live||!F.Ready||(F.Menu&&!(F.Chart&&S.ChartAt>0))||F.GateEnabled||F.P->ProfileSlot!=1||
       F.P->JourneyId!=FluxJourney::Lifeline||F.P->ReadOnly()||F.P->SaveRevision())
    {
        Fail(TEXT("deployment or isolation"));return;
    }
    if(T>=1199.f){Fail(TEXT("timeout"));return;}
    const auto& P=*F.P;
    const auto& R=*F.Lifeline.Live;
    if(!S.Attempts||(S.Between&&!F.Dead&&F.Wait<=0))S.Depart(F,R);
    if(F.Dead)
    {
        if(!S.Between)
        {
            S.Between=true;++S.Deaths;
            UE_LOG(LogTemp,Display,TEXT("LifelineHarbor loss hero=%d reason=%d stage=%d remaining=%.2f revives=%d kills=%d"),
               P.Hero,int(R.Manifest.Reason),S.Stage,R.Manifest.Time,R.Saves,P.Kills);
            if(P.Wave!=1||P.LifelineFreight!=0||P.LifelineLosses!=S.Deaths){Fail(TEXT("loss bank"));return;}
        }
        Keys.Write(PC,Dt);return;
    }
    if(F.Clear)
    {
        const auto& Path=R.Tender;
        const int32 Jobs=R.Manifest.Load-(R.Manifest.Side?3:0)-2-Path.Leg.Stores;
        UE_LOG(LogTemp,Display,TEXT("LifelineHarbor tender hero=%d stops=%d rescued=%d depots=%d meters=%.2f recoveries=%d docked=%d"),
            P.Hero,Path.Leg.Count,Path.Leg.Done,Path.Leg.Stores,Path.Travelled*.01f,Path.Recoveries,int(Path.Arrived));
        if(Path.Leg.Count&&(!Path.Leg.Delivered()||!Path.Arrived||Path.Leg.Stores!=P.Hero%2))
        {Fail(TEXT("rescue route"));return;}
        UE_LOG(LogTemp,Display,TEXT("LifelineHarbor partner hero=%d pet=%d visible=%d contacts=%d assists=%d replies=%d"),
            P.Hero,P.PetSlot,int(S.PetSeen),F.Pets.Contacts,F.Pets.Assists,F.Pets.Answers);
        UE_LOG(LogTemp,Display,TEXT("LifelineHarbor receipt hero=%d attempt=%d jobs=%d intercept=%d lift=%.2f contested=%.2f saved=%d revives=%d squadFire=%d squadKills=%d shots=%d support=%d freight=%d remaining=%.2f"),
           P.Hero,S.Attempts,Jobs,int(S.BossSeen),R.Manifest.Hold,S.Contest,R.Spared,R.Saves,R.AlliedFire,R.Assists,S.Clips,R.Support,R.Reward.Freight,R.Manifest.Time);
        if(!S.BossSeen||Jobs!=2||!R.Aboard||R.Contested||R.Manifest.Reason!=EEnd::Lift||R.Manifest.Hold<R.Route.Hold||
           R.Spared<1||R.Spared>Wing||!R.AlliedFire||S.Clips<=0||P.Kills<=0||P.Wave!=2||P.LifelineFreight<4||
           P.LifelineFreight!=R.Reward.Freight||P.LifelineLosses!=S.Deaths||S.Attempts!=S.Deaths+1)
        {
            Fail(TEXT("rescue or bank"));return;
        }
        Keys.Write(PC,Dt);S.Ended=true;
        UE_LOG(LogTemp,Display,TEXT("HarborRun journey PASS route=3 hero=%d class=%d branch=%d seed=%d time=%.2f kills=%d objectives=%d boarded=1 deaths=%d writes=0"),
            P.Hero,P.Calling(),P.Calling()%3,F.Seed,T-S.Start,P.Kills,R.Spared,S.Deaths);
        FPlatformMisc::RequestExit(false);return;
    }
    if(F.Wait>0){Keys.Write(PC,Dt);return;}
    if(R.Wave!=1||P.Wave!=1||P.LifelineFreight){Fail(TEXT("unexpected stage"));return;}
    if(P.PetSlot!=FieldPet::Starter(FluxJourney::Lifeline)){Fail(TEXT("fresh partner"));return;}
    if(!S.PetSeen&&F.Pets.Id==P.PetSlot&&F.Pets.Playing(F)&&!F.PetEscort.Source(F).IsNearlyZero())S.PetSeen=true;
    if(F.Ammo<S.Ammo)S.Clips+=S.Ammo-F.Ammo;
    S.Ammo=F.Ammo;
    if(R.Manifest.Stage==EStage::Warden&&R.Ward.IsValid())S.BossSeen=true;
    if(R.Aboard&&R.Contested)S.Contest+=Dt;
    // Half the roster opts into the alternate risk via the live chart.
    if(!S.Planned&&(P.Hero%2)&&R.Tender.Leg.Moving()&&S.Broadcast<=0&&R.Recovery<=0)
    {
        if(S.ChartAt<=0)S.ChartAt=T;
        const float At=T-S.ChartAt;
        Keys.Right=At>.19f&&At<.31f;
        Keys.X=At>.52f&&At<.64f;
        Keys.B=At>.85f&&At<.97f;
        if(At>1.15f)
        {
            if(F.Menu||F.Chart||!R.Tender.Leg.Supply){Fail(TEXT("depot chart"));return;}
            S.Planned=true;S.ChartAt=0;
        }
        Keys.Write(PC,Dt);return;
    }
    if(S.Stage!=int(R.Manifest.Stage)||T>=S.NextSplit)
    {
        S.Stage=int(R.Manifest.Stage);S.NextSplit=T+20.f;
        const auto Feet=Floor(F),Goal=R.Target(F);
        if(R.Tender.Leg.Started)
            UE_LOG(LogTemp,Display,TEXT("LifelineHarbor route hero=%d leg=%d depot=%d chosen=%d meters=%.1f tether=%.1f paused=%d rescues=%d"),
                P.Hero,R.Tender.Leg.Done,int(R.Tender.Leg.Supply),int(R.Tender.Leg.Chosen),R.Tender.Travelled*.01f,
                FVector::Dist2D(Feet,R.Tender.Feet)*.01,int(R.Tender.Paused),R.Tender.Recoveries);
        UE_LOG(LogTemp,Display,TEXT("LifelineHarbor split hero=%d stage=%d elapsed=%.2f remaining=%.2f station=%d here=%.0f,%.0f,%.0f goal=%.0f,%.0f,%.0f work=%.2f hold=%.2f active=%d revives=%d hp=%.1f kills=%d support=%d"),
            P.Hero,S.Stage,T-S.Start,R.Manifest.Time,R.Station(),Feet.X,Feet.Y,Feet.Z,Goal.X,Goal.Y,Goal.Z,R.Charge,R.Manifest.Hold,R.Upright(),R.Saves,F.HP,P.Kills,R.Support);
    }
    if(R.Recovery<=0&&F.HP>0)Drive(F,PC,S,R,Keys,Dt);
    else S.Broadcast=0;
    Keys.Write(PC,Dt);
}
#include "LifelineDepth.inl"
#endif
