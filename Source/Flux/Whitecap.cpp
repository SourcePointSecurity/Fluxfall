#include "Whitecap.h"
#include "Field.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace Whitecap
{
void FWeather::Begin(AActor* Owner,Longreach::FPlan&& Plan,const TArray<Longreach::FPort>& Ribs)
{
    Gear.Begin(Owner,MoveTemp(Plan),&Ribs);
}
void FWeather::ResetMotion()
{
    if(auto* M=Movement.Get())
    {
        M->GroundFriction=Friction;
        M->BrakingDecelerationWalking=Decel;
        Movement.Reset();
    }
}
void FWeather::Restore()
{
    ResetMotion();
    Gear.Stop();
}
void FWeather::Move(AField& F,float Dt,bool Sprint,bool Aiming,FVector Input)
{
    if(!On()||Dt<=0)return;
    auto* M=F.GetCharacterMovement();
    auto* World=F.GetWorld();
    if(!M||F.Dead||F.Wait>0||F.Menu||!F.Ready||F.Clear||F.Proof.Active)
    {
        ResetMotion();
        return;
    }
    const FVector Here=F.GetActorLocation();
    const bool Ground=M->IsMovingOnGround()&&F.Slide<=0&&!F.Slip.Traveling();
    const auto Velocity=F.GetVelocity();
    FSignal In;
    In.Speed=Velocity.Size2D();
    In.Ground=Ground;In.Aim=Aiming;In.Sprint=Sprint;
    In.Indoor=FluxIceRoof(World,Here);
    In.Turn=Input|Velocity.GetSafeNormal2D();
    const FCollisionQueryParams Query(NAME_None,false,&F);
    for(int I=0;I<Gear.Plan.Lanes.Num();++I)
    {
        const auto& Crossing=Gear.Plan.Lanes[I];
        const auto Local=Crossing.Local(Here);
        if(Local.X>=0&&Local.X<=Length&&FMath::Abs(Local.Y)<=Half&&Here.Z>=43.&&Here.Z<154.)
        {
            In.Lane=I;
            In.Along=FMath::Abs(Input|Crossing.Axis);
            break;
        }
    }
    for(int I=0;I<Gear.Plan.Consoles.Num();++I)
    {
        const auto& Plug=Gear.Plan.Consoles[I];
        const FVector Light=Plug.At+FRotator(0,Plug.Yaw,0).RotateVector({49.,0.,110.});
        if(In.Indoor&&FVector::DistSquared2D(Here,Light)<=BeaconRange*BeaconRange&&
            !World->LineTraceTestByChannel(Here,Light,ECC_Visibility,Query))
        {
            In.Beacon=I;
            break;
        }
    }
    const auto Last=Run;
    Run.Step(Dt,In);
    Lane=In.Lane;
    if(Brake>0)Brake-=Dt;
    if(Run.Braking)
    {
        Brake=.32f;
        FluxSound(World,193);
        F.LineOps.Feedback(F,.25f,.078f,false);
    }
    if(Run.Slides!=Last.Slides)
    {
        Brake=0;FluxSound(World,192);
        F.LineOps.Feedback(F,.28f,.072f,false);
    }
    if(Run.Heats!=Last.Heats)
    {
        FluxSound(World,194);
        F.LineOps.Feedback(F,.38f,.103f,false);
    }
    if(Run.Saves!=Last.Saves)FluxSound(World,191);
    if(Run.Warnings!=Last.Warnings)FluxSound(World,189);
    if(Run.Fronts!=Last.Fronts)FluxSound(World,190);
    // Preserve wheel, armor, stick and skill modifiers. Adjust the walking
    // simulation only. Collision, acceleration and step-up remain with CMC.
    M->MaxWalkSpeed*=Run.PlayerRate();
    if(Run.Active()||(Brake>0&&Ground&&Lane>=0))
    {
        if(!Movement.IsValid())
        {
            Friction=M->GroundFriction;
            Decel=M->BrakingDecelerationWalking;
            Movement=M;
        }
        M->GroundFriction=Run.Active()?Grip:BrakeGrip;
        M->BrakingDecelerationWalking=Run.Active()?Coast:StopRate;
        if(Run.Active())
        {
            if(Sprint)M->MaxWalkSpeed*=SurfaceBoost;
            else M->MaxWalkSpeed=FMath::Max(M->MaxWalkSpeed,FMath::Min(1570.f,In.Speed));
            Peak=FMath::Max(Peak,In.Speed);
        }
    }
    else ResetMotion();
    Gear.Online=true;
    Gear.Armed=Run.Sky==ESky::Front?2:Run.Sky==ESky::Warning?1:0;
    Gear.Flying=Run.Sky==ESky::Front?0:-1;
    for(int K=0;K<2;++K)Gear.Cool[K]=K==Run.Pad?Run.Charge/ChargeTime:0;
    Gear.Viewer(Here);
    Gear.Advance(World,Dt);
}
float FWeather::EnemyRate(UWorld* World,const FHostile& B)const
{
    if(!On()||Run.Power<=0||B.Boss()||B.Flying()||B.Dash>0||B.Wind>0)return 1.f;
    return Run.EnemyRate(FluxIceRoof(World,B.At(91)),false);
}
}

// A compact per-station detail pass. The station renderer owns two ISMs,
// shared mesh palettes and the near/far rotary assembly. The two alert
// swatches switch to dashed horizontal gusts and a rising lamp helix.
void Longreach::FStation::PolarMarks()
{
    for(int I=0;I<2;++I)
    {
        auto* ISM=Gust[I].Get();
        if(!ISM)continue;
        const auto& Lane=Plan.Lanes[I];
        const auto& Port=Plan.Consoles[I];
        const int Code=Cool[I]>=1.f?4:Cool[I]>0.f?3:Armed;
        if(Code!=Last[I]&&Signal[I].IsValid())
        {
            const FLinearColor Tint[]={{1.61f,.714f,.143f},{2.71f,.84f,.124f},{.24f,1.84f,2.31f},
                                        {2.78f,1.43f,.39f},{.251f,2.28f,1.27f}};
            Signal[I]->SetVectorParameterValue(TEXT("Color"),Tint[FMath::Clamp(Code,0,4)]);
            Last[I]=Code;
        }
        Lines.Reset();
        for(int J=0;J<16;++J)
        {
            const double Angle=22.5*J+Seconds*33.;
            const double Lift=J%2?11.:11.+Cool[I]*128.;
            const auto Point=Port.At+FRotator(0,Angle,0).Vector()*82.+FVector(0,0,Lift);
            Lines.Emplace(FRotator(0,Angle+90.,0),Point,FVector(.261,.044,.038));
        }
        // Keep all streaks under the eye line. Telegraph vibration at
        // the margins well before the front reaches its full velocity.
        for(int J=0;J<22;++J)for(int S:{-1,1})
        {
            const double Time=J*.27289+Seconds*(Armed==2?.45:Armed==1?.18:.061);
            const double Delta=Time-FMath::FloorToDouble(Time);
            const double X=147.+Delta*(Whitecap::Length-294.);
            const double Y=(Armed==2?216.+73.*FMath::Sin(Time*12.1+J):317.)*S;
            const double Z=Armed==2?6.+12.*(J%7):Armed==1?21.+14.*FMath::Sin(Time*17.):6.;
            Lines.Emplace(FRotator(0,Lane.Yaw,0),Lane.At(X,Y,Z),
                FVector(Armed==2?1.65:Armed==1?.93:.57,.033,.027));
        }
        if(!ISM->GetInstanceCount())ISM->AddInstances(Lines,false,false,false);
        else ISM->BatchUpdateInstancesTransforms(0,Lines,false,true,true);
    }
}
