#include "ArsenalFire.h"
#include "SurfContact.h"
#include "ArsenalArc.h"
#include "ArsenalBudget.h"
#include "FarSound.h"
#include "Field.h"
#include "ShotSweep.h"
#include "ShotCredit.h"
#include "FluxWeakspot.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace AtelierTrace
{
using namespace Nightglass::Projectile;
struct FPath
{
    FVector At=FVector::ZeroVector,Speed=FVector::ZeroVector;
    TWeakObjectPtr<AActor> Previous[3];
    double Travelled=0,Elapsed=0;
    int Depth=0;
    bool Skip=false,Done=false,Draw=false;
};
enum class EResult{Advance,Reflect,Stop};
static float Shine(const AField& F)
{
    return FMath::Clamp(FluxOutput::Lamp(F.OutputCab.Applied.Flash),0.f,1.f);
}
static FLinearColor Glow(const Arsenal::FPlan& V)
{
    return FLinearColor::FromSRGBColor(FAfterstormRig::Tint(Arsenal::ModelFor(V.Id)));
}
static FVector Direction(AField& F,const Arsenal::FPlan& V,const FQuat& Aim,float Spread,int J)
{
    const auto Offset=Arsenal::Pattern(V,J);
    const auto Dir=(Aim.GetAxisX()+Aim.GetAxisY()*FMath::Tan(FMath::DegreesToRadians(Offset.Right*Spread))+
                   Aim.GetAxisZ()*FMath::Tan(FMath::DegreesToRadians(Offset.Up*Spread))).GetSafeNormal();
    const float Width=FMath::DegreesToRadians(Offset.Noise*Spread);
    return Width<=0?Dir:F.Proof.Active?F.Proof.Spread.VRandCone(Dir,Width):FMath::VRandCone(Dir,Width);
}
static FVector Velocity(const Arsenal::FPlan& V,FVector Dir,double Gravity)
{
    const auto& D=Arsenal::Rule(V.Id);
    auto Speed=Dir*Arsenal::Velocity(D);
    Speed.Z+=Arsenal::Rise(D,Gravity,V.Aim);
    return Speed;
}
static Arsenal::FInput Read(AField& F,float Dt,bool Held)
{
    const auto Speed=F.GetVelocity();
    const auto Axes=FRotator(0,F.GetControlRotation().Yaw,0).Quaternion();
    const auto* Movement=F.GetCharacterMovement();
    return {Dt,F.Aim,float(Speed|Axes.GetAxisY()),float(Speed|Axes.GetAxisX()),
            F.Ammo,F.P->Magazine(),Held,Movement&&Movement->IsFalling()};
}
}

// Confirmed hits use the standard offensive snapshot, coin, hero, mastery,
// weapon action, prism, pattern, bench and temper gates. A multi-ray launch has
// one contact ledger for all rows, including a delayed skip or falling seed.
struct FAtelierShot
{
    Arsenal::FPlan Plan;
    FFluxOffense Offense;
    FFluxShotCredit Credit;
    TWeakObjectPtr<UFluxSave> Owner;
    TWeakObjectPtr<AActor> Prior,First;
    TArray<AtelierTrace::FPath,TInlineAllocator<9>> Paths;
    uint32 Stamp=0;
    int32 Ammo=0,Wave=0,Count=0;
    float Power=0.f;
    bool Special=false,Critical=false,Practice=false,Proof=false;
    FVector Tip=FVector::ZeroVector;
    bool Muzzle=false;
    bool Live(const AField& F)const
    {
        return Owner.IsValid()&&F.P.Get()==Owner.Get()&&F.P->Wave==Wave&&F.Ready&&!F.Dead&&!F.Clear&&
            F.HP>0&&F.Practice==Practice&&F.Proof.Active==Proof;
    }
    bool Current(const AField& F)const
    {
        return Live(F)&&F.Afterstorm.Stamp==Stamp&&F.Afterstorm.Gun==Plan.Id&&
            F.P->Equipped==Plan.Id&&F.Reload<=0&&F.Swap<=0&&!F.Menu&&F.Wait<=0;
    }
    // A fork selects its subjects before damage mutates the actor list.
    // The second leg of a fork needs a clear route from the first subject.
    void Branch(AField& F,const FVector& Site,const AActor* Hit,float Damage)
    {
        using namespace Nightglass::Projectile;
        const auto& D=Arsenal::Rule(Plan.Id);
        const bool Extra=Arsenal::Tune(Plan.Id)==8;
        const bool Blast=D.Gift==Arsenal::EGift::Blast;
        const bool Arc=D.Gift==Arsenal::EGift::Chain||(Extra&&!Blast);
        if(!Arc&&!Blast)return;
        const int Limit=Arc&&!Extra?2:3;
        TWeakObjectPtr<AActor> List[3];
        FVector P[4]={Site,Site,Site,Site};
        for(int J=0;J<Limit;++J){
            const FVector From=Arc?P[J]:Site;
            double Best=Arc?527.+D.House*34.+(Extra?121.:0.):317.+D.Rays*8.+(Extra?175.:0.);
            for(const auto& B:F.Bots){
                if(B.Actor==Hit||!IsValid(B.Actor)||B.HP<=0)continue;
                if((J>0&&List[0].Get()==B.Actor)||(J>1&&List[1].Get()==B.Actor))continue;
                const FVector At=FluxWeakspot::Center(B,105);
                const double Gap=FVector::Dist(From,At);
                if(Gap<.5||Gap>=Best||!Reach(F,From,At))continue;
                Best=Gap;List[J]=B.Actor;P[J+1]=At;
            }
            if(!List[J].IsValid())break;
        }
        for(int J=0;J<Limit&&Live(F);++J){
            const int Target=Find(F,List[J].Get());
            if(!F.Bots.IsValidIndex(Target))continue;
            const auto From=Arc?P[J]:Site;
            if(AtelierTrace::Shine(F)>.05f&&F.Sparks.Num()<217)
                F.TraceLight(From,P[J+1],Arsenal::Lamp(D),Arc?1.47f:2.23f,.109f);
            const float Factor=Arc?(J==0?.51f:J==1?.34f:.22f):.29f;
            F.Damage(Target,Damage*Factor,false,Plan.Id);
        }
    }
    bool Impact(AField& F,AtelierTrace::FPath& Path,const Nightglass::Projectile::FContact& Touch,const FVector& Incoming)
    {
        const int Id=Plan.Id;
        if(!F.Bots.IsValidIndex(Touch.Index)||Path.Depth>=3)return false;
        auto& B=F.Bots[Touch.Index];
        if(!IsValid(B.Actor)||B.HP<=0||Touch.Slot<0||Touch.Slot>=Wildhunt::SampleCount(B))return false;
        for(int J=0;J<Path.Depth;++J)if(Path.Previous[J].Get()==B.Actor)return false;
        const auto Place=Wildhunt::Sample(B,Touch.Slot).Center;
        const TWeakObjectPtr<AActor> Actor=B.Actor;
        const auto& D=Arsenal::Rule(Id);
        const bool Crit=Touch.Critical;
        const bool Trait=Plan.Boost||(Plan.Marked&&Prior.IsValid()&&Arsenal::Technique(Plan,Prior==Actor));
        const bool FirstBonus=Trait&&!Special;
        const bool Weakened=B.HP<=.40f*B.Max;
        Credit.Incoming=Incoming;Credit.BodySlot=Touch.Slot;
        const float Mult=Credit.Multiplier(F,B,Id,Crit,Plan.Aim,float(Path.Travelled),Ammo,Offense.S,&Offense,Trait);
        if(Mult<=0.f)return false;
        if(!Count){
            First=Actor;
            if(Proof)F.Proof.Current.Contact(Crit);
        }
        const bool Relic=!Count&&Offense.Chain&&++F.Arc%4==0;
        const FVector Origin=Relic?FluxWeakspot::ChainOrigin(B,Place):Place;
        ++Count;Critical|=Crit;
        if(Trait&&!B.Boss()&&!Proof){
            B.Stun=FMath::Max(B.Stun,Arsenal::Stun(Plan));
            if(D.Gift==Arsenal::EGift::Scorch){
                const float Heat=.133f*Power*Plan.Rays;
                if(B.Burn<=0||B.HeatDamage<Heat){
                    B.HeatSource=Id;B.Burn=1.46f;B.HeatDamage=Heat;
                }
            }
        }
        if(FirstBonus){
            Special=true;
            if(Current(F)){
                F.Afterstorm.Flash=.284f;
                if(Plan.Marked&&D.Gift==Arsenal::EGift::Quick)F.Fire*=.6f;
                F.Lantern.Technique(F,Id,Place);
            }
            const float Light=AtelierTrace::Shine(F);
            if(Light>0&&F.Sparks.Num()<218){
                const auto Hue=AtelierTrace::Glow(Plan)*(1.78f*Light);
                F.Flare(Place,Hue,D.Gift==Arsenal::EGift::Blast?195.f:97.f,.185f,1,1.93f,true);
            }
        }
#if !UE_BUILD_SHIPPING
        if(Current(F)){
            ++F.Afterstorm.Contacts;
            if(Path.Depth>0)++F.Afterstorm.Passes;
            if(FirstBonus)++F.Afterstorm.Tech;
        }
#endif
        const float Factor=Arsenal::Contact(Plan,Path.Depth,Trait,Crit,Weakened);
        Path.Previous[Path.Depth++]=Actor;
        F.Damage(Touch.Index,Power*Mult*Factor,Crit,Id);
        if(FirstBonus&&Live(F))Branch(F,Place,Actor.Get(),Power*float(Plan.Rays));
        if(Relic&&Live(F))FFluxShotCredit::Chain(F,Origin,Id,Power,Offense.RelicGrade);
        return Trait&&Path.Depth<Plan.Passes;
    }

    // The endpoint always lies on the tested segment. QueryIgnoring performs
    // UE line or sphere collision and then resolves reachable enemy samples,
    // supplies and directional shields inside that first blocking distance.
    AtelierTrace::EResult Segment(AField& F,AtelierTrace::FPath& Path,const FVector& Goal,FVector& Normal)
    {
        using namespace Nightglass::Projectile;
        using Result=AtelierTrace::EResult;
        const auto& D=Arsenal::Rule(Plan.Id);
        while(Live(F)){
            const FVector Delta=Goal-Path.At;
            const double Length=Delta.Size();
            if(Length<.00001)return Result::Advance;
            const FVector Forward=Delta/Length;
            const double Remain=D.Reach-Path.Travelled;
            if(Remain<.001)return Result::Stop;
            const AActor* Ignore=Path.Depth>0?Path.Previous[Path.Depth-1].Get():nullptr;
            const auto Touch=QueryIgnoring(F,Path.At,Path.At+Forward*FMath::Min(Remain,Length),Arsenal::Radius(D.Flight),Ignore);
#if !UE_BUILD_SHIPPING
            ++F.Atelier.Sweeps;
#endif
            Path.At+=Forward*Touch.Travel;
            Path.Travelled+=Touch.Travel;
            if(Touch.Kind==EKind::Air)return Length>=Remain?Result::Stop:Result::Advance;
            if(Touch.Kind==EKind::Enemy){
                if(Impact(F,Path,Touch,Forward))continue;
                return Result::Stop;
            }
            if(Touch.Kind==EKind::Panel){
                F.PanelImpact(Path.At,Power);
#if !UE_BUILD_SHIPPING
                ++F.Atelier.Panels;
#endif
            }
            if(Touch.Kind==EKind::Supply)F.Trigger(Touch.Index,Plan.Id);
            if(Touch.Kind==EKind::Surface){
                const bool Wet=!Touch.Inside&&Breakshore::Spray(F,Path.At-Touch.Normal*Arsenal::Radius(D.Flight),Touch.Normal);
                if(!Wet&&Path.Draw&&F.Sparks.Num()<211&&AtelierTrace::Shine(F)>0)F.Burst(Path.At,2,false);
                if(!Path.Skip&&Touch.Normal.IsNormalized()&&Arsenal::Reflect(D.Flight,Touch.Inside,Touch.Normal.Z,Forward|Touch.Normal)){
                    Path.Skip=true;Normal=Touch.Normal;
#if !UE_BUILD_SHIPPING
                    ++F.Atelier.Reflected;
#endif
                    return Result::Reflect;
                }
#if !UE_BUILD_SHIPPING
                ++F.Atelier.Stopped;
#endif
            }
            return Result::Stop;
        }
        return Result::Stop;
    }
    void Draw(AField& F,const AtelierTrace::FPath& Path,FVector From,FVector To,bool Initial,bool Flying)const
    {
        if(!Path.Draw||F.Sparks.Num()>=216||AtelierTrace::Shine(F)<=0||FVector::DistSquared(From,To)<.5)return;
        if(Initial&&Muzzle&&Nightglass::Projectile::Reach(F,Tip,To))From=Tip;
        const float Width=Flying?(Plan.Boost?3.93f:2.61f):(Plan.Boost?2.21f:1.16f);
        F.TraceLight(From,To,Arsenal::Lamp(Arsenal::Rule(Plan.Id)),Width,Flying?.059f:Plan.Boost?.119f:.072f);
    }
    void Beam(AField& F,AtelierTrace::FPath& Path,const FVector& Eye,const FVector& Dir,const FQuat& Aim,int J)
    {
        const int Steps=Arsenal::Samples(Arsenal::Rule(Plan.Id).Flight);
        const FVector Right=Aim.GetAxisY(),Up=Aim.GetAxisZ();
        for(int N=1;N<=Steps&&Live(F);++N){
            const auto U=Arsenal::Knot(Plan,J,N);
            const FVector Next=Eye+Dir*U.Run+Right*U.Side+Up*U.Up;
            FVector Normal=FVector::ZeroVector;
            const auto From=Path.At;
            const auto Hit=Segment(F,Path,Next,Normal);
            Draw(F,Path,From,Path.At,N==1,false);
            if(Hit==AtelierTrace::EResult::Reflect){
                const auto Out=Arsenal::Rebound(Dir,Normal,1.,1.);
                Path.At+=Normal*.12;
                const FVector Point=Path.At;
                const double Span=FMath::Max(0.,Arsenal::Rule(Plan.Id).Reach-Path.Travelled)*.69;
                Segment(F,Path,Point+Out*Span,Normal);
                Draw(F,Path,Point,Path.At,false,false);
            }
            if(Hit!=AtelierTrace::EResult::Advance)break;
        }
    }
    bool Tick(AField& F,float Dt)
    {
        if(!Live(F))return false;
        const auto& Rule=Arsenal::Rule(Plan.Id);
        const double Gravity=Arsenal::Gravity(Rule,F.GetWorld()->GetGravityZ());
        bool Active=false;
        for(auto& Path:Paths){
            if(Path.Done||!Live(F))continue;
            double Rest=FMath::Clamp(double(Dt),0.,.10);
            FVector Stroke=Path.At;
            bool FirstSegment=Path.Elapsed<=0;
            for(int N=0;N<12&&Rest>.000001&&!Path.Done&&Live(F);++N){
                const double Step=FMath::Min(Rest,Arsenal::MaxStep);
                const auto Shift=Arsenal::Travel(Path.Speed,Gravity,Step);
                const double Start=Path.Travelled;
                FVector Normal=FVector::ZeroVector;
                const auto Hit=Segment(F,Path,Path.At+Shift,Normal);
                const double Fraction=Hit==AtelierTrace::EResult::Reflect?
                    FMath::Clamp((Path.Travelled-Start)/FMath::Max(.001,Shift.Size()),0.,1.):1.;
                const double Used=Step*Fraction;
                Path.Speed.Z+=Gravity*Used;
                Path.Elapsed+=Used;Rest-=Used;
                if(Hit==AtelierTrace::EResult::Reflect){
                    Draw(F,Path,Stroke,Path.At,FirstSegment,true);
                    Path.Speed=Arsenal::Rebound(Path.Speed,Normal,.862,.736);
                    Path.At+=Normal*.165;Stroke=Path.At;FirstSegment=false;
                }
                Path.Done=Hit==AtelierTrace::EResult::Stop||Path.Elapsed>Arsenal::MaxAge;
            }
            if(Live(F))Draw(F,Path,Stroke,Path.At,FirstSegment,true);
            Active|=!Path.Done;
        }
        return Active&&Live(F);
    }

    void Finish(AField& F)
    {
#if !UE_BUILD_SHIPPING
        ++F.Atelier.Arrived;
#endif
        if(!Current(F))return;
        auto& Controller=F.Afterstorm;
        auto& Cycle=Controller.Atelier;
        const int Id=Plan.Id;
        const auto& D=Arsenal::Rule(Id);
        const int Model=Arsenal::ModelFor(Id);
        if(Cycle.Confirm(Plan,Count,Critical,Special)&&Controller.Clock<=0){
            FluxSoundAtGain(F.GetWorld(),Arsenal::Audio(Model,2),.39f);
            Controller.Clock=.322f;
        }
        if(Arsenal::Mark(D.Pump)&&Count>0)Controller.Anchor=First;
        if(Special){
            if(D.Gift==Arsenal::EGift::Return&&(D.Pump!=Arsenal::EPump::Low||!Cycle.Reclaimed)){
                Cycle.Reclaimed=true;
                F.Ammo=FMath::Min(F.Ammo+1,F.P->Magazine());F.Mags.Add(Id,F.Ammo);
            }
            FluxSoundAtGain(F.GetWorld(),Arsenal::Audio(Model,3),.585f);
        }
    }
};

bool FAfterstormFire::AtelierStep(AField& F,float Dt)
{
    const auto State=AtelierTrace::Read(F,Dt,Cycle.Held);
    const auto& D=Arsenal::Rule(Gun);
    const int Model=Arsenal::ModelFor(Gun);
    if(Atelier.Step(Gun,State)&&Clock<=0.f){
        FluxSoundAtGain(F.GetWorld(),Arsenal::Audio(Model,2),.429f);
        Clock=.317f;
    }
    if(!Atelier.Life)Anchor.Reset();
    Cycle.Charged=Atelier.Primed;
    Cycle.Energy=Atelier.Focus;
    if(Arsenal::Flying(D.Flight)&&State.Aim>.87f)F.Atelier.Guide(F,State);
    return Cycle.Held;
}

void FAtelierTransit::Launch(AField& F)
{
    auto& Control=F.Afterstorm;
    const int Id=Control.Gun;
    if(!Arsenal::Gun(Id)||!F.P||F.P->Equipped!=Id||F.Ammo<1)return;
    const int M=Arsenal::ModelFor(Id);
    const auto& D=Arsenal::Rule(Id);
    const bool Delayed=Arsenal::Flying(D.Flight);
    if(Delayed&&Live.Num()>=Arsenal::Capacity)return;
    const int Report=FarSound::Rattle(M,F.Ammo,F.P->Magazine(),Arsenal::Audio(M,0));
    auto Shot=MakeShared<FAtelierShot>();
    auto& S=*Shot;
    S.Owner=F.P.Get();S.Practice=F.Practice;S.Proof=F.Proof.Active;S.Wave=F.P->Wave;
    S.Stamp=Control.Stamp;S.Prior=Control.Anchor;
    // Re-evaluate the magazine conditions at the precise shot boundary. One
    // slow rendering frame may include several legitimate cadence steps.
    if(D.Pump==Arsenal::EPump::Low||D.Pump==Arsenal::EPump::Opening)
        Control.Atelier.Step(Id,AtelierTrace::Read(F,0,Control.Cycle.Held));
    S.Plan=Control.Atelier.Plan(Id,F.Aim);
    if(F.Proof.Active){F.Proof.Start(F);F.Proof.Current.Round();}
    F.Prism.Launch(F);
    S.Offense=FFluxShotCredit::Capture(F);
    S.Power=F.P->Damage()*(F.Relay>0?1.35f:1.f)*S.Plan.Damage;
    const float Base=F.P->IntervalFor(Id)*(F.P->Hero==0&&F.PowerTime>0?F.ActiveCrew.ShotInterval:1.f);
    const float Delay=FMath::Max(.011f,Base*S.Plan.Delay);
    S.Ammo=--F.Ammo;F.Mags.Add(Id,F.Ammo);F.Fire=Delay;
    Control.Atelier.Spend(S.Plan);
    Control.Phase=(Control.Phase+1)%6;
    Control.Cycle.Post=.14f;
    F.RivetFX.Press(M,Delay);
    F.Kick=F.Rebound=S.Plan.Impulse;
    F.BankSpeed+=S.Plan.Impulse*((Control.Phase&1)?-13.7f:13.7f);
    F.LineOps.Recoil(F,S.Plan.Impulse*.676f,D.Port==56?.078f:.047f,S.Plan.Boost&&D.Period>=401);
#if !UE_BUILD_SHIPPING
    if(!Control.Shots&&ArsenalBudget::Measure())
        ArsenalBudget::Trigger.Shot(M,int32(D.Pump),F.Clock,Delay,S.Plan.Boost);
    ++Control.Shots;++Launched;
#endif
    const auto Aim=F.GetControlRotation().Quaternion();
    const FVector Eye=F.Eye->GetComponentLocation();
    S.Tip=F.AfterstormView.Tip(F);
    S.Muzzle=F.AfterstormView.Active()&&!S.Tip.ContainsNaN()&&FVector::DistSquared(Eye,S.Tip)<285.*285.&&
        Nightglass::Projectile::Reach(F,Eye,S.Tip);
    const float Spread=FMath::Max(0.f,F.P->SpreadFor(Id)*F.Prism.Spread());
    for(int J=0;J<S.Plan.Rays&&S.Live(F);++J){
        const FVector Dir=AtelierTrace::Direction(F,S.Plan,Aim,Spread,J);
        auto& Path=S.Paths.AddDefaulted_GetRef();
        Path.At=Eye;
        Path.Draw=J==0||(J>=S.Plan.Rays-2&&(Delayed||Arsenal::Samples(D.Flight)==1));
        if(Delayed)Path.Speed=AtelierTrace::Velocity(S.Plan,Dir,F.GetWorld()->GetGravityZ());
        else S.Beam(F,Path,Eye,Dir,Aim,J);
    }
    if(Delayed&&S.Live(F))Live.Add(Shot);
    else S.Finish(F);
    if(S.Current(F))F.AfterstormView.Shot(F,Delay,S.Plan.Boost||S.Special,S.Muzzle);
    F.BenchFX.Report(F,Report);
}

void FAtelierTransit::Tick(AField& F,float Dt)
{
    if(Live.IsEmpty())return;
    if(!F.Ready||!F.P||F.Dead||F.Clear||F.HP<=0){Reset();return;}
    if(F.Menu||F.Wait>0||Dt<=0)return;
    for(int I=Live.Num()-1;I>=0;--I){
        if(!Live.IsValidIndex(I))continue;
        const auto Current=Live[I];
        if(!Current||!Current->Tick(F,Dt)){
            if(Live.IsValidIndex(I)&&Live[I]==Current)Live.RemoveAtSwap(I,1,EAllowShrinking::No);
            if(Current)Current->Finish(F);
        }
    }
}

void FAtelierTransit::Guide(AField& F,const Arsenal::FInput& State)
{
    using namespace Nightglass::Projectile;
    const auto& Control=F.Afterstorm;
    if(Control.GuideClock>0||F.Sparks.Num()>171||AtelierTrace::Shine(F)<.41f||State.Held)return;
    F.Afterstorm.GuideClock=.083f;
    const auto Plan=Control.Atelier.Plan(Control.Gun,State.Aim);
    const auto& D=Arsenal::Rule(Plan.Id);
    const double G=F.GetWorld()->GetGravityZ();
    const double Pull=Arsenal::Gravity(D,G);
    FVector Point=F.Eye->GetComponentLocation();
    FVector Speed=AtelierTrace::Velocity(Plan,F.GetControlRotation().Vector(),G);
    bool Skipped=false;
    for(int I=0;I<17&&F.Sparks.Num()<201;++I){
        const double Step=.0625;
        const auto Span=Arsenal::Travel(Speed,Pull,Step);
        const auto Dir=Span.GetSafeNormal();
        // Terrain only. This guide never locates or highlights hidden actors.
        const auto Touch=QueryIgnoring(F,Point,Point+Span,Arsenal::Radius(D.Flight),nullptr,false);
        const auto End=Point+Dir*Touch.Travel;
        if(I>=2&&Touch.Travel>37.){
            F.TraceLight(End-Dir*FMath::Min(21.,Touch.Travel),End,Arsenal::Lamp(D),1.33f,.094f);
        }
        Speed.Z+=Pull*Step*FMath::Clamp(Touch.Travel/FMath::Max(.001,Span.Size()),0.,1.);
        Point=End;
        if(Touch.Kind==EKind::Air)continue;
        if(Touch.Kind!=EKind::Surface||Skipped||!Touch.Normal.IsNormalized()||
           !Arsenal::Reflect(D.Flight,Touch.Inside,Touch.Normal.Z,Dir|Touch.Normal))break;
        Skipped=true;Point+=Touch.Normal*.165;
        Speed=Arsenal::Rebound(Speed,Touch.Normal,.862,.736);
    }
}
