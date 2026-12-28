#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "LastStandPolicy.h"
#include "WatchPlan.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace LastStand
{
// Sample the preceding game tick. HP deltas include every source. A final
// lethal contact can remove its actor before observation, so it is censored.
struct FSightLog
{
    float Stamp=0,Next=0,Armor=0,HP=0,Tracking=0,Exposed=0,OnHead=0,Before=0,After=0;
    bool Seen=false,Open=false,Head=false;
    int Breaks=0,Reset=0,Cracks=0,Charges=0;
    void Read(const AField& F,const FHostile& B,float Start,bool Primary)
    {
        if(B.Type<24||B.Type>26)return;
        const bool Active=B.Exposure>0||(B.Type!=24&&B.Stun>0);
        const bool Peel=Seen&&B.Armor<Armor;
        const bool Repair=Seen&&B.Armor>Armor;
        const bool Enter=Seen&&!Open&&Active;
        const bool Leave=Seen&&Open&&!Active;
        const float Dt=Seen?F.Clock-Stamp:0;
        const float Delta=Seen?FMath::Max(0.f,HP-B.HP):0;
        if(Primary)Tracking+=Dt;
        if(Head)OnHead+=Dt;
        if(Open){Exposed+=Dt;After+=Delta;}else Before+=Delta;
        Breaks+=int(Enter);Reset+=int(Repair);Cracks+=int(Peel);
        const TCHAR* Event=!Seen?TEXT("arrive"):Repair?TEXT("repair"):
            Enter?TEXT("open"):Leave?TEXT("close"):Peel?TEXT("crack"):
            B.Discharges!=Charges?TEXT("charge"):TEXT("sample");
        if(!Seen||Enter||Leave||Repair||Peel||B.Discharges!=Charges||F.Clock>=Next){
            UE_LOG(LogTemp,Display,TEXT("LastStand plate event=%s t=%.3f type=%d hp=%.2f armor=%.3f exposure=%.3f stun=%.3f charges=%d aimed=%d head=%d"),
                Event,F.Clock-Start,B.Type,B.HP,B.Armor,B.Exposure,B.Stun,B.Discharges,int(Primary),int(Head));
            Next=F.Clock+.5f;
        }
        Seen=true;Stamp=F.Clock;Armor=B.Armor;HP=B.HP;Open=Active;Charges=B.Discharges;
    }
    void Report(int Type,float Duration,bool Complete)const
    {
        if(!Seen)return;
        UE_LOG(LogTemp,Display,TEXT("LastStand armor type=%d complete=%d lifetime=%.3f tracking=%.3f head=%.3f cracks=%d opened=%d repairs=%d exposed=%.3f closed_loss=%.1f open_loss=%.1f last_hp=%.1f"),
            Type,int(Complete),Duration,Tracking,OnHead,Cracks,Breaks,Reset,Exposed,Before,After,HP);
    }
};


struct FAttempt
{
    FSightLog Meter;
    float Since=0,Progress=0,Special=0,Seen=0,Flash=0,BossAt=-1,BossDown=-1,SeenHits=0;
    int Ammo=0,Shots=0,Issued=0,Down=0,Peak=0,Charge=0,Pressure=0,Heavy=0,Carry=0,Boss=0;
    int Reloads=0,StartHP=0,Heals=0,Power=0,Turn=0,ShellBlock=0,Chase=0,Alerts=0;
    float HP=0,HealthLow=0,Lost=0,Stalled=0,Hint=0;
    double Track=0;
    FVector Foot{};
    FRotator LastBearing=FRotator::ZeroRotator;
    TWeakObjectPtr<AActor> Target,Picket;
    FServo Yaw,Pitch;
    FFluxNav Nav;
    bool Charging=false,Reload=false,Recovery=false,PowerWait=false,Passed=false,Mismatch=false;
    void Report(const AField& F,const TCHAR* Reason)const
    {
        const auto& D=F.Redoubt;
        UE_LOG(LogTemp,Display,TEXT("LastStand %s area=%d wave=%d elapsed=%.2f roster=%d/%d down=%d peak=%d roles=%d,%d,%d,%d commander=%d shots=%d reloads=%d moves_m=%.1f aim_samples=%d heal=%d power=%d hp_low=%.1f lost=%.1f core=%d=>%d defenses=%d,%d,%d turret=%d frozen=%d decoy=%d stops=%d block=%d leaks=%d runner=%d slip=%d nav=%d fallback=%d blind=%.2f"),
            Reason,D.Area,D.Ticket.Wave,F.Clock-Since,D.Issued,D.Plan.Total,D.Downed,Peak,Charge,Heavy,Pressure,Carry,Boss,
            Shots,Reloads,Track*.01,Turn,Heals,Power,HealthLow,Lost,StartHP,D.Core,D.Ticket.Rank[0],D.Ticket.Rank[1],D.Ticket.Rank[2],
            D.Fired,D.Frozen,D.Diverted,D.Stops,ShellBlock,D.Smashed,int(D.Runner),int(D.Slipped),Chase,int(Passed),Stalled);
    }
    void Observe(AField& F)
    {
        const auto& D=F.Redoubt;
        const auto Here=F.GetActorLocation();
        if(F.Ammo<Ammo)Shots+=Ammo-F.Ammo;
        Ammo=F.Ammo;
        if(F.Reload>0&&!Reload)++Reloads;
        Reload=F.Reload>0;
        if(F.Heal>0&&!Recovery)++Heals;
        Recovery=F.Heal>0;
        if(F.HeroCD>0&&!PowerWait)++Power;
        PowerWait=F.HeroCD>0;
        if(F.HP<HP)Lost+=HP-F.HP;
        HP=F.HP;
        HealthLow=FMath::Min(HealthLow,HP);
        Track+=FVector::Dist2D(Here,Foot);
        Foot=Here;
        Peak=FMath::Max(Peak,F.Bots.Num());
        if(D.Issued!=Issued||D.Downed!=Down){Progress=F.Clock;Down=D.Downed;}
        if(D.Issued>Issued){
            const auto U=D.Plan.Pick(Issued++);
            // Placement is the last operation capable of creating a bot in
            // the prior world tick. Check the real actor before counting it.
            if(F.Bots.IsEmpty()){Mismatch=true;return;}
            const auto& Last=F.Bots.Last();
            if(Last.Breach.Door!=U.Gate||Last.Breach.Role!=U.Job||Last.Type!=U.Actor||!Last.Actor){Mismatch=true;return;}
            if(Issued==1&&D.Ticket.Wave==1)Picket=Last.Actor;
            if(U.Job==RedoubtWave::Carrier)++Carry;
            else if(U.Job==RedoubtWave::Commander){
                Boss=U.Actor;BossAt=F.Clock;
                UE_LOG(LogTemp,Display,TEXT("LastStand commander wave=%d type=%d time=%.2f core=%d hp=%.1f power=%.1f"),D.Ticket.Wave,Boss,F.Clock-Since,D.Core,Last.Max,F.P->Damage());
            }else if(U.Job==RedoubtWave::Breaker)++Heavy;
            else if(U.Job==RedoubtWave::Charge)++Charge;
            else ++Pressure;
        }
        if(D.Message.StartsWith(TEXT("Intercepted"))){
            if(!Charging||D.Hint>Hint+.08f)++ShellBlock;
            Charging=true;
        }else Charging=false;
        Hint=D.Hint;
        float Mass=0;bool Present=false;
        for(const auto& B:F.Bots){Mass+=B.HP;Passed|=B.Breach.Past;Present|=B.Boss();
            if(B.Boss())Meter.Read(F,B,BossAt,B.Actor==Target.Get());
        }
        if(BossAt>=0&&!Present&&BossDown<0&&!F.Dead){
            BossDown=F.Clock;
            Meter.Report(Boss,BossDown-BossAt,true);
            UE_LOG(LogTemp,Display,TEXT("LastStand defeated wave=%d type=%d lifetime=%.2f"),D.Ticket.Wave,Boss,BossDown-BossAt);
        }
        if(Mass<SeenHits-.5f)Progress=F.Clock;
        SeenHits=Mass;
    }
};

struct FSession
{
    TWeakObjectPtr<AField> Field;
    TWeakObjectPtr<UFluxSave> Owner;
    FAttempt Wave;
    RedoubtBank::FPass Before,Expected;
    FKey Held;
    double Wall=0;
    int Area=0,Length=6,Keep=5,Seed=757,Phase=0,Frames=0,Done=0,Wipes=0,Buys=0,Spend=0,Pay=0;
    int Campaign=0,Kills=0,Elite=0,Focus=-1,Views=0,SnapMask=0,Bought=-1;
    int Shots=0,Fired=0,Snared=0,Diverted=0,Leaked=0,Blocked=0,Guards=0;
    int StartKills=0,Notes=0;
    double Meters=0;
    float Start=0,Release=0,Next=0;
    bool Terminal=false,Isolated=false,Intercept=false,Camera=false,Stock=false,Weak=false,Photos=false;
    bool Placed=false,Primed=false,Loading=false;
    void Stop(AField& F,const TCHAR* Why)
    {
        Terminal=true;
        const auto& D=F.Redoubt;
        if(Why){
            if(Wave.BossDown<0)Wave.Meter.Report(Wave.Boss,F.Clock-Wave.BossAt,false);
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("LastStand FAIL %s area=%d mode=%d phase=%d sim=%.2f wall=%.2f cleared=%d board=%d shop=%d active=%d wave=%d core=%d hp=%.1f fired=%d aim=%s pawn=%s hint=%s"),
                Why,Area,Length,Phase,F.Clock,FPlatformTime::Seconds()-Wall,Done,int(D.Board),int(D.Shop),int(D.Active()),D.Ticket.Wave,D.Core,F.HP,Wave.Shots,
                *F.GetControlRotation().ToString(),*F.GetActorLocation().ToString(),*D.Message);
            for(const auto& B:F.Bots){
                UE_LOG(LogTemp,Display,TEXT("LastStand survivor actor=%d job=%d lane=%d hp=%.1f at=%s wind=%.2f idle=%.2f fallback=%d"),
                    B.Type,B.Breach.Role,B.Breach.Door,B.HP,*B.Pos.ToString(),B.Wind,B.Breach.Idle,int(B.Breach.Past));
            }
        }else{
            UE_LOG(LogTemp,Display,TEXT("LastStand complete PASS area=%d length=%d intercept=%d seed=%d sim=%.2f wall=%.2f frames=%d cleared=%d commanders=%d deaths=%d buys=%d spend=%d shots=%d walk_m=%.1f turret=%d snare=%d diverted=%d leaks=%d blocks=%d merch=%d wins=%d views=%d"),
                Area,Length,int(Intercept),Seed,F.Clock,FPlatformTime::Seconds()-Wall,Frames,Done,Guards,Wipes,Buys,Spend,Shots,Meters,Fired,Snared,Diverted,Leaked,Blocked,Pay,
                RedoubtBank::Wins(*F.P,Area),Views);
        }
        FPlatformMisc::RequestExit(false);
    }
    void Capture(int Mask,const TCHAR* Label)
    {
        if(!Photos||(SnapMask&Mask)||FScreenshotRequest::IsScreenshotRequested())return;
        SnapMask|=Mask;
        FString File=FString::Printf(TEXT("LastStand%d_%02d_%s%s.png"),Area,Length,Weak?TEXT("Weak_"):TEXT(""),Label);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
        ++Views;
    }
    bool Safe(const AField& F)const
    {
        const auto& P=*F.P;
        return P.JourneyId==1&&P.Wave==Keep&&P.CampaignSeed==Seed&&!P.TrekLane&&!P.TrekHall&&P.TrekPaid==(Keep-1)/4&&
            P.EliteRewardWave==Elite&&P.LastRewardedBossWave==Campaign&&P.BossKills==Kills&&P.SaveRevision()==0;
    }
};


struct FPad
{
    FSession& Run;
    APlayerController& PC;
    float T,Dt;
    const FInputDeviceId Device=FInputDeviceId::CreateFromInternalId(0);
    void Key(FKey K,bool Down)const{
        PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    }
    void Tap(FKey K)const{
        if(Run.Held.IsValid())Key(Run.Held,false);
        Key(K,true);Run.Held=K;Run.Release=T+.067f;
    }
    void Axis(FKey K,double Amount)const{
        PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,float(Clamp(Amount,-1.,1.)),Dt,1,FPlatformTime::Cycles64()));
    }
    void Feed(FVector2D Walk,FVector2D Look,bool ADS,bool Shoot)const{
        Axis(EKeys::Gamepad_LeftY,Walk.X);Axis(EKeys::Gamepad_LeftX,Walk.Y);
        Axis(EKeys::Gamepad_RightX,Look.X);Axis(EKeys::Gamepad_RightY,Look.Y);
        Axis(EKeys::Gamepad_LeftTriggerAxis,ADS?1.:0.);
        Axis(EKeys::Gamepad_RightTriggerAxis,Shoot?1.:0.);
    }
    void Rest(bool ADS=false)const{Feed(FVector2D::ZeroVector,FVector2D::ZeroVector,ADS,false);}
};

static void Fight(AField& F,const FPad& Pad)
{
    auto& J=Pad.Run;
    auto& R=J.Wave;
    auto& D=F.Redoubt;
    const auto& P=*F.P;
    const auto T=F.Clock,Dt=Pad.Dt;
    const auto Here=F.GetActorLocation();
    const auto Eye=F.Eye->GetComponentLocation();
    auto Look=F.GetControlRotation();
    auto Facing=Look.Vector();
    double Best=1.e9,Range=1.e9,Closest=1.e9,Threat=1.e9;
    int Near=0,Target=-1,Chase=-1,Guard=-1;
    R.Meter.Head=false;
    FVector Aim=Eye,Goal{};
    for(int I=0;I<F.Bots.Num();++I){
        const auto& B=F.Bots[I];
        const auto& Job=B.Breach;
        const double Dist=FVector::Dist(Here,B.Pos);
        if(Dist<Closest){Closest=Dist;Chase=I;}
        if(Dist<1050.)++Near;
        const double Center=B.Pos.Size2D();
        if(Job.Active>0&&!Job.Decoy&&B.Wind<Threat){Threat=B.Wind;Guard=I;}
        // In wave one, leave the lead charge for the new turret until
        // its first shot. Engage the escort normally, abandon that plan if
        // the lead charge starts winding up, or the approach takes too long.
        if(B.Actor==R.Picket.Get()&&!D.Fired&&Job.Active<=0&&D.Since<25.f&&Center>565.)continue;
        const double S=Weight(Job.Role,Dist,Center,FVector::DotProduct((B.Pos-Here).GetSafeNormal2D(),Facing),
            Job.Active,B.Wind,Job.Decoy,B.Actor==R.Target.Get(),B.Wind>0);
        if(S>=Best||Dist>10250.)continue;
        // Preserve the torso fallback for partial cover and use the same
        // stock target choice on all other waves and enemies.
        const bool Precision=J.Weak&&B.Type>=24&&B.Type<=26;
        for(int Slot:{4,3,2,1,0}){
            if(Slot==4&&!Precision)continue;
            const FVector Pt=Slot==4?Wildhunt::Sample(B,3).Center:
                Slot==3&&B.Boss()?Wildhunt::Aim(B):Wildhunt::Sample(B,Slot).Center;
            if(F.GetWorld()->LineTraceTestByChannel(Eye,Pt,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
            R.Meter.Head=Slot==4;
            Aim=Pt;Best=S;Range=Dist;Target=I;break;
        }
    }
    const bool Seen=Target>=0;
    const bool Boss=Seen&&F.Bots[Target].Boss();
    const bool Following=Seen&&F.Bots[Target].Actor==R.Target.Get()&&T-R.Seen<Dt*1.6f;
    bool Contact=false;
    if(Seen){
        const auto& B=F.Bots[Target];
        if(B.Actor!=R.Target.Get()){R.Target=B.Actor;R.Flash=T+.112f;++R.Turn;}
        if(B.Breach.Active>0)J.Capture(16,TEXT("Breach"));
        if(Boss&&T>R.BossAt+.63f)J.Capture(8,TEXT("Commander"));
        R.Seen=T;
    }else if(Chase>=0){
        R.Stalled=FMath::Max(R.Stalled,T-R.Seen);
        if(T>J.Next){
            R.Nav.Update(F.Bots[Chase].Pos);
            J.Next=T+.24f;++R.Chase;
        }
        Aim=F.Bots[Chase].At(105);
    }else{
        R.Seen=T;
        if(D.Issued<D.Plan.Total){
            const auto* Site=WatchPlan::Read(F.GetWorld());
            const int Lane=D.Plan.Lane(D.Issued);
            Aim=(Site->Spawn[2*Lane]+Site->Spawn[2*Lane+1])*.5+FVector(0,0,145);
        }
    }
    if(Guard>=0){
        // Head to the predicted shell path. It is often safer to move into
        // the post's beam than to wait for the next magazine at low core.
        const auto& B=F.Bots[Guard];
        Goal=B.Pos*.47;
        Contact=true;
    }
    if(D.Threat>0&&!Contact){Goal=FVector::ZeroVector;Contact=true;}
    FVector Move=FVector::ZeroVector;
    if(Contact){
        Move=(Goal-Here).GetSafeNormal2D()*Clamp(FVector::Dist2D(Goal,Here)/330.,0.,1.);
        if(D.Threat>1||Threat<.37f)Move=(-Here).GetSafeNormal2D()*Clamp(Here.Size2D()/207.,0.,1.);
    }else if(!Seen&&Chase>=0&&T-R.Seen>.25f&&F.Bots[Chase].Actor!=R.Picket.Get()){
        Move=R.Nav.Direction(Here).GetSafeNormal2D();
        if(Move.IsNearlyZero())Move=(Aim-Here).GetSafeNormal2D();
    }else{
        const auto Forward=(Aim-Eye).GetSafeNormal2D();
        const double Orbit=(int(T/1.82f)&1)?-.64:.64;
        // Patrol a circle with a clear tangent instead of staying planted at the objective.
        const double Distance=Range>4200.?950.:Range<520.?1330.:745.;
        const auto Anchor=Forward*Distance+FVector(-Forward.Y,Forward.X,0)*Orbit*911.;
        Move=((Anchor-Here)/680.).GetClampedToMaxSize2D(1.);
        if(Seen&&Range<610.)Move-=Forward*.89;
    }
    for(const auto& Zone:F.Zones)if(!Zone.Spent&&Zone.Life<1.12f&&FVector::Dist2D(Here,Zone.Pos)<Zone.Radius+125.){
        Move+=(Here-Zone.Pos).GetSafeNormal2D()*1.66;
    }
    for(const auto& Bolt:F.Bolts){
        const auto Offset=Here-Bolt.Pos;
        const double Closing=FVector::DotProduct(Offset,Bolt.Velocity)/FMath::Max(1.,Bolt.Velocity.SizeSquared());
        if(Closing<.05||Closing>.56)continue;
        const auto Miss=Offset-Bolt.Velocity*Closing;
        if(Miss.Size2D()<196.)Move+=Miss.GetSafeNormal2D()*1.48;
    }
    FVector2D Turn=FVector2D::ZeroVector;
    bool ADS=false,Shoot=false;
    if(!Aim.Equals(Eye)){
        const auto Need=(Aim-Eye).Rotation();
        if(J.Camera){
            // Optional differential. Same decisions but bypasses right stick
            // latency to help separate aim tuning from encounter reliability.
            Look.Yaw=FMath::FixedTurn(Look.Yaw,Need.Yaw,225.*Dt);
            Look.Pitch=FMath::FixedTurn(Look.Pitch,Need.Pitch,165.*Dt);
            Look.Roll=0;
            Pad.PC.SetControlRotation(Look);
        }
        const auto Gap=(Need-Look).GetNormalized();
        // Only the past two visible bearings, never an enemy intent or trajectory.
        const auto Advance=Following?(Need-R.LastBearing).GetNormalized():FRotator::ZeroRotator;
        if(Seen)R.LastBearing=Need;
        const double Error=FMath::Sqrt(Gap.Yaw*Gap.Yaw+Gap.Pitch*Gap.Pitch);
        const double Rate=FluxPad::SightMultiplier(F.PadFeel.Config,F.Aim);
        if(!J.Camera){
            Turn.X=R.Yaw.Input(Gap.Yaw+TargetLead(Advance.Yaw,Dt),Pad.PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX),F.Stick.X,
                225.*F.Tune[0]*Rate,Dt,F.Tune[3]);
            Turn.Y=R.Pitch.Input(Gap.Pitch+TargetLead(Advance.Pitch,Dt),Pad.PC.GetInputAnalogKeyState(EKeys::Gamepad_RightY),F.Stick.Y,
                165.*F.Tune[1]*Rate,Dt,F.Tune[3]);
        }
        ADS=Seen&&Error<12.&&Range>675.;
        Shoot=Seen&&Error<Clamp((Boss?3110.:1940.)/Range,.58,5.5)&&T>=R.Flash;
    }
    const auto Drive=FRotator(0,Look.Yaw,0).UnrotateVector(Move.GetClampedToMaxSize2D(1.));
    if(Drive.ContainsNaN()||Turn.ContainsNaN()){J.Stop(F,TEXT("non-finite input"));return;}
    const float Left=Pad.PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
    const bool Heal=F.HP<P.MaxHP()*.69f&&F.Heal<=0;
    const bool Pulse=!Heal&&F.Pulse<=0&&(Near>=2||Closest<510.);
    if(Heal||Pulse)ADS=false;
    Pad.Feed({Drive.X,Drive.Y},Turn,ADS,Shoot);
    if(Pad.Run.Held.IsValid()||T<R.Special)return;
    auto Button=[&](FKey K){Pad.Tap(K);R.Special=T+.36f;};
    if(Heal||Pulse){
        if(Left<.13f)Button(Heal?EKeys::Gamepad_LeftShoulder:EKeys::Gamepad_RightShoulder);
    }else if(Shoot&&F.HeroCD<=0&&(Boss||Near>=3))Button(EKeys::Gamepad_DPad_Down);
    else if(Shoot&&ADS&&Left>.8f&&(Boss||Near>=2||Contact||F.Bots[Target].HP>129.)){
        for(int I:{0,1}){
            const int School=P.SpellSlot(I);
            if(School>=0&&School<UE_ARRAY_COUNT(F.Magic.Cooldown)&&F.Magic.Cooldown[School]<=0&&F.Magic.Mana>=P.Spell(School).Cost){
                Button(I?EKeys::Gamepad_RightShoulder:EKeys::Gamepad_LeftShoulder);break;
            }
        }
    }else if(!Seen&&F.Ammo<P.Magazine()*.43&&F.Reload<=0&&D.Delay>1.1f)Button(EKeys::Gamepad_FaceButton_Left);
}

static void TestIntercept(AField& F,const FPad& Pad)
{
    // Separate collision fixture, never executed during endurance runs. The
    // first real charge is brought to range; do not inject damage or a shell.
    auto& J=Pad.Run;auto& D=F.Redoubt;
    Pad.Rest();
    if(F.Dead){
        if(!J.Primed||F.HP>0||!D.Defeat||!D.Briefing||F.Wait<=0||D.Stops!=1||D.Smashed||D.Core!=100||
            D.Cashed||!D.Ticket.Matches(*F.P)){J.Stop(F,TEXT("lethal intercept settlement"));return;}
        UE_LOG(LogTemp,Display,TEXT("LastStand lethal PASS hp=%.2f dead=1 wave=1 core=100 stops=1 loss=0"),F.HP);
        J.Phase=50;J.Start=F.Clock;return;
    }
    if(F.HP<=0){J.Stop(F,TEXT("interception left a lethal input frame"));return;}
    if(D.Since>8){J.Stop(F,TEXT("no guard contact"));return;}
    if(!J.Placed&&D.Issued==1&&!F.Bots.IsEmpty()){
        J.Placed=true;
        const auto* Site=WatchPlan::Read(F.GetWorld());
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(Site->Center+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),false,nullptr,ETeleportType::TeleportPhysics);
        auto& Bot=F.Bots[0];Bot.Prev=Bot.Pos=FVector(488,0,0);
        if(Bot.Actor)Bot.Actor->SetActorLocation(Bot.At(85));
    }
    if(!J.Primed&&J.Placed&&!F.Bots.IsEmpty()&&F.Bots[0].Breach.Active>1.2f){
        J.Primed=true;F.HP=1;F.Shield=0;F.SinceHit=.61f;
    }
}
}


void FluxLastStand(AField& F,float Previous)
{
    using namespace LastStand;
    static FSession J;
    const auto T=F.Clock;
    if(J.Field.Get()!=&F||Previous<=0){
        J=FSession{};
        J.Field=&F;J.Owner=F.P.Get();J.Wall=FPlatformTime::Seconds();
    }
    if(J.Terminal)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.P||F.P.Get()!=J.Owner.Get()||F.TrialFail||!F.Test||!F.TrialMode||F.Practice||F.Story||F.Proof.Active){
        J.Stop(F,TEXT("isolated session required"));return;
    }
    auto& P=*F.P;
    auto& D=F.Redoubt;
    ++J.Frames;
    const float Age=T-J.Start;
    auto Go=[&](int Stage){J.Phase=Stage;J.Start=T;};
    auto Check=[&](bool Valid,const TCHAR* Note){if(!Valid)J.Stop(F,Note);return Valid;};
    if(!Check(FPlatformTime::Seconds()-J.Wall<210.&&T<1450.f,TEXT("clock ceiling")))return;
    if(!Check(J.Phase==22||Age<18.f,TEXT("handoff timeout")))return;
    if(!J.Isolated){
        J.Isolated=true;
        const auto* Cmd=FCommandLine::Get();
        const bool Offscreen=FParse::Param(Cmd,TEXT("RenderOffscreen"));
        const bool Null=FParse::Param(Cmd,TEXT("NullRHI"));
        J.Photos=FParse::Param(Cmd,TEXT("FluxShots"));
        J.Intercept=FParse::Param(Cmd,TEXT("StandIntercept"));
        J.Stock=FParse::Param(Cmd,TEXT("WatchStock"));
        J.Weak=FParse::Param(Cmd,TEXT("StandWeak"));
        J.Camera=FParse::Param(Cmd,TEXT("StandCamera"));
        FParse::Value(Cmd,TEXT("Watch="),J.Area);
        FParse::Value(Cmd,TEXT("Waves="),J.Length);
        FParse::Value(Cmd,TEXT("EndureSeed="),J.Seed);
        FParse::Value(Cmd,TEXT("WatchKeep="),J.Keep);
        if(!Check((Offscreen||Null)&&(!J.Photos||(Offscreen&&!Null))&&FParse::Param(Cmd,TEXT("NoGamepad"))&&
           FParse::Param(Cmd,TEXT("FluxLastStand"))&&!P.ReadOnly()&&!P.SaveRevision()&&
           RedoubtBank::Location(J.Area)&&RedoubtBank::LengthOK(J.Length)&&J.Seed>0&&(!J.Weak||(J.Length==18&&!J.Intercept))&&
           (J.Keep==5||(!J.Stock&&!J.Intercept&&(J.Keep==17||J.Keep==49||J.Keep==101))),TEXT("check trial flags")))return;
    }
    if(T<.15f)return;
    const FPad Pad{J,*PC,T,FMath::Clamp(T-Previous,.001f,.05f)};
    if(J.Held.IsValid()&&T>=J.Release){Pad.Key(J.Held,false);J.Held=FKey();}
    if(J.Phase&&(!J.Safe(F)||F.SaveFail)){J.Stop(F,TEXT("Expedition state changed"));return;}
    const auto OK=EKeys::Gamepad_FaceButton_Bottom;
    if(J.Phase!=22)Pad.Rest(J.Phase==3&&Age<.178f);
    switch(J.Phase){
    case 0:
        // This is the only player build fixture. Ordinary equipment, casts,
        // unlocks, incoming damage and all 6/18 waves are left live afterwards.
        P.JourneyId=1;P.CampaignSeed=F.Seed=J.Seed;P.Wave=J.Keep;P.Level=J.Stock?5:16+(J.Keep-5)*3/2;P.Spec=J.Stock?0:1;
        P.Hero=0;P.Kills=J.Stock?51:121+24*(J.Keep-5);P.Equipped=0;P.Owned={0,1};P.GunXP[0]=J.Stock?80:600+480*(J.Keep-5);
        P.PeakAt=P.CacheWave=P.TrekLane=P.TrekHall=P.TrekSeals=0;P.TrekPaid=(J.Keep-1)/4;
        P.RedoubtSerial=0;P.RedoubtThrough=0;P.RedoubtRun.Reset();P.RedoubtMedals.Reset();
        J.Kills=P.BossKills;J.Elite=P.EliteRewardWave;J.Campaign=P.LastRewardedBossWave;J.StartKills=P.Kills;
        F.Ready=true;F.Sector();
        UE_LOG(LogTemp,Display,TEXT("LastStand start area=%d mode=%d keep=%d seed=%d intercept=%d stick=%d stock=%d weak=%d level=%d gun=%d mk=%d magazine=%d dmg=%.1f hp=%.1f"),
            J.Area,J.Length,J.Keep,J.Seed,int(J.Intercept),int(!J.Camera),int(J.Stock),int(J.Weak),P.Level,P.Equipped,P.GunLevel(0),P.Magazine(),P.Damage(),P.MaxHP());
        Go(1);return;
    case 1:
        if(Age<.42f)return;
        if(!Check(F.Trek.Choosing(F)&&!D.Active()&&J.Safe(F),TEXT("not at unsigned keep")))return;
        Pad.Tap(EKeys::Gamepad_Special_Right);Go(2);return;
    case 2:
        if(Age<.36f||!F.Trek.Routes.Open||!F.Trek.Routes.Focus.Neutral)return;
        Go(3);return;
    case 3:
        if(Age<.51f||!F.Trek.Routes.Hub.Nav.Open||!F.Trek.Routes.Hub.Nav.Neutral)return;
        Pad.Tap(EKeys::Gamepad_LeftThumbstick);Go(4);return;
    case 4:
        if(Age<.39f||!D.Board||!D.Neutral)return;
        if(J.Area)Pad.Tap(J.Area==1?EKeys::Gamepad_DPad_Right:EKeys::Gamepad_DPad_Left);
        Go(5);return;
    case 5:
        if(Age<.32f)return;
        if(!Check(D.Area==J.Area&&D.Length==6&&!RedoubtBank::Held(P),TEXT("site selection")))return;
        if(J.Length==18)Pad.Tap(EKeys::Gamepad_FaceButton_Top);
        Go(6);return;
    case 6:
        if(Age<.28f)return;
        if(!Check(D.Length==J.Length&&RedoubtBank::Eligible(P,D.Focus),TEXT("duration and focus")))return;
        J.Focus=D.Focus;
        Pad.Tap(OK);Go(7);return;
    case 7:
        if(Age<.26f||!D.Neutral||!D.Discard)return;
        Pad.Tap(OK);Go(9);return;
    case 9:
    case 10:{
        if(!D.Active()||!D.Shop||!D.Neutral||Age<.25f)return;
        const auto* Site=WatchPlan::Read(F.GetWorld());
        if(!Check(Site&&Site->Id==J.Area&&D.Length==J.Length&&F.Bots.IsEmpty()&&D.Ticket.Wave==J.Done+1&&
           D.Ticket.Matches(P)&&D.Core==D.Ticket.Core&&D.Focus==J.Focus&&D.ArtReady(),TEXT("dirty briefing")))return;
        if(J.Phase==9){
            if(J.Loading&&!Check(D.Ticket.Scrap==J.Expected.Scrap&&D.Core==J.Expected.Core&&
                D.Ticket.Rank[0]==J.Expected.Rank[0]&&D.Ticket.Rank[1]==J.Expected.Rank[1]&&
                D.Ticket.Rank[2]==J.Expected.Rank[2],TEXT("checkpoint carry")))return;
            J.Loading=false;
            if(!J.Done)J.Capture(1,TEXT("Shop"));
        }
        const auto& Ticket=D.Ticket;
        const int Choice=J.Intercept?-1:Item(D.Core,Ticket.Rank,Ticket.Wave,J.Length);
        const int Cost=RedoubtBank::Cost(Ticket,Choice);
        if(Choice<0||Cost<0||Ticket.Scrap<Cost){
            J.Before=Ticket;Pad.Tap(EKeys::Gamepad_FaceButton_Left);Go(20);return;
        }
        if(Choice!=D.Pick){
            Pad.Tap((D.Pick+3)%4==Choice?EKeys::Gamepad_DPad_Left:EKeys::Gamepad_DPad_Right);Go(10);return;
        }
        J.Bought=Choice;J.Before=Ticket;
        Pad.Tap(OK);Go(11);return;
    }
    case 11:{
        if(Age<.29f||!D.Neutral)return;
        const int Cost=RedoubtBank::Cost(J.Before,J.Bought);
        const bool Right=J.Bought==3?D.Core==FMath::Min(100,J.Before.Core+RedoubtBank::RepairAmount):
            D.Ticket.Rank[J.Bought]==J.Before.Rank[J.Bought]+1;
        if(!Check(Right&&Cost>0&&D.Ticket.Scrap==J.Before.Scrap-Cost&&D.Ticket.Matches(P),TEXT("unexpected purchase")))return;
        ++J.Buys;J.Spend+=Cost;
        UE_LOG(LogTemp,Display,TEXT("LastStand shop wave=%d item=%d price=%d left=%d core=%d ranks=%d,%d,%d"),
            J.Done+1,J.Bought,Cost,D.Ticket.Scrap,D.Core,D.Ticket.Rank[0],D.Ticket.Rank[1],D.Ticket.Rank[2]);
        Go(10);return;
    }
    case 20:
        if(D.Shop||Age<.18f)return;
        if(!Check(D.Active()&&!F.Menu&&!F.Dead&&!F.Wait&&!D.Issued&&D.Ticket.Matches(P)&&
            D.Ticket.Wave==J.Done+1&&D.Plan.Wave==D.Ticket.Wave,TEXT("wave launch")))return;
        J.Wave=FAttempt{};J.Wave.Nav=F.Nav;
        J.Wave.Foot=F.GetActorLocation();J.Wave.StartHP=D.Core;
        J.Wave.Since=J.Wave.Progress=J.Wave.Seen=T;
        J.Wave.HealthLow=J.Wave.HP=F.HP;J.Wave.Ammo=F.Ammo;
        J.Next=0;J.Notes=0;
        UE_LOG(LogTemp,Display,TEXT("LastStand wave %d area=%d gates=%d expected=%d elite=%d scrap=%d hp=%.1f dmg=%.1f"),
            D.Plan.Wave,D.Area,D.Plan.Lanes,D.Plan.Total,int(D.Plan.Warden()),D.Ticket.Scrap,F.HP,P.Damage());
        Go(22);return;
    case 22:{
        if(!Check(D.Active()&&!D.Shop&&D.Ticket.Wave==J.Done+1&&WatchPlan::Read(F.GetWorld()),TEXT("lost venue")))return;
        if(J.Intercept){TestIntercept(F,Pad);return;}
        auto& R=J.Wave;
        R.Observe(F);
        if(R.Mismatch||D.Issued!=R.Issued||D.Downed+F.Bots.Num()!=D.Issued||F.Bots.Num()>D.Plan.Live()||(!F.Dead&&F.HP<=0)){
            J.Stop(F,TEXT("roster, spawn budget or lethal frame"));return;
        }
        if(F.Dead||F.Clear){
            Pad.Rest();
            if(F.Dead&&R.BossDown<0)R.Meter.Report(R.Boss,T-R.BossAt,false);
            R.Report(F,F.Dead?TEXT("death"):TEXT("clear"));
            J.Shots+=R.Shots;J.Fired+=D.Fired;J.Snared+=D.Frozen;J.Diverted+=D.Diverted;
            J.Meters+=R.Track*.01;J.Blocked+=R.ShellBlock;J.Leaked+=D.Smashed;
            J.Expected=D.Ticket;J.Loading=true;
            if(F.Dead){
                if(!Check(D.Defeat&&!D.Cashed&&D.Ticket.Matches(P)&&++J.Wipes<=3,TEXT("death settlement or retry limit")))return;
                Go(30);return;
            }
            const bool Elite=D.Plan.Warden(),Final=D.Ticket.Wave==J.Length;
            const auto& Prize=D.Receipt;
            const auto& Plan=D.Plan;
            const int Reward=FMath::Min(RedoubtBank::ScrapCap-D.Ticket.Scrap,RedoubtBank::Grant(D.Ticket.Wave,D.Core==D.Ticket.Core,D.Runner));
            if(!Check(D.Cashed&&D.Core>0&&D.Issued==Plan.Total&&D.Downed==Plan.Total&&
                Prize.Wave==D.Ticket.Wave&&Prize.Scrap==Reward&&Prize.Core==D.Core&&Prize.Final==Final&&
                (Prize.Id>=0)==Elite&&((R.Carry==1)==(Plan.Bonus>=0))&&(!Elite||R.Boss==Plan.Pick(Plan.Guard).Actor),
                TEXT("wave settlement")))return;
            ++J.Done;
            if(Elite){
                ++J.Guards;J.Pay+=Prize.XP;
                const int Required=Final?J.Focus:D.Ticket.Local[J.Done==12?1:0];
                if(!Check(Prize.Id==Required&&Prize.XP==RedoubtBank::GunPay(J.Done,J.Length)&&
                    Prize.Alloy==RedoubtBank::MetalPay(J.Done,J.Length)&&P.Owned.Contains(Prize.Id),TEXT("guardian receipt")))return;
            }
            UE_LOG(LogTemp,Display,TEXT("LastStand bank wave=%d reward=%d bonus=%d id=%d weaponxp=%d alloy=%d kills=%d level=%d"),
                J.Done,Prize.Scrap,Prize.Extra,Prize.Id,Prize.XP,Prize.Alloy,P.Kills-J.StartKills,P.Level);
            J.Expected.Core=D.Core;J.Expected.Scrap+=Reward;
            if(Final){J.Capture(32,TEXT("Paid"));Go(31);return;}
            if(!Check(RedoubtBank::Read(P).Wave==J.Done+1,TEXT("advance once")))return;
            Go(30);return;
        }
        if(Age>106.f||T-R.Progress>25.f||F.GetActorLocation().Z< -300.f||F.Menu){
            R.Report(F,TEXT("stalled"));J.Stop(F,TEXT("stalled or modal"));return;
        }
        if(T-R.Progress>10.f&&J.Notes<1){R.Report(F,TEXT("slow"));++J.Notes;}
        if(D.Issued>2&&R.Shots>0)J.Capture(2,TEXT("Contact"));
        if(D.Fired&&D.Frozen)J.Capture(4,TEXT("Defense"));
        Fight(F,Pad);return;
    }
    case 30:
        if(F.Dead||F.Clear||F.Wait>0)return;
        Go(D.Shop?9:20);return;
    case 31:
        if(Age<.6f)return;
        if(!Check(D.Cashed&&D.Closing&&!RedoubtBank::Held(P)&&RedoubtBank::Wins(P,J.Area)==J.Length/6&&
           RedoubtBank::LongWins(P,J.Area)==(J.Length==18?1:0)&&J.Done==J.Length&&J.Guards==J.Length/6&&
           J.Shots>0&&J.Meters>30&&J.Buys>=2&&J.Fired>0&&P.Kills>J.StartKills&&J.Safe(F),TEXT("final ledger or input coverage")))return;
        J.Stop(F,nullptr);return;
    case 50:
        if(F.Dead||F.Wait>0||!D.Shop||!D.Neutral)return;
        if(!Check(D.Active()&&!D.Cashed&&D.Core==100&&D.Ticket.Wave==1&&D.Ticket.Scrap==RedoubtBank::InitialScrap&&
            !RedoubtBank::Wins(P,J.Area)&&D.Ticket.Matches(P)&&J.Safe(F),TEXT("failed return from lethal")))return;
        J.Stop(F,nullptr);return;
    default:J.Stop(F,TEXT("unknown phase"));return;
    }
}
#endif
