#include "Sunprint.h"
#include "Field.h"
#include "AudioFX.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace SunprintFX
{
    static_assert(SunprintLaw::Schools==FArcCombat::Schools);
    static bool Clear(const AField& F,FVector A,FVector B)
    {
        return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
    }
    static bool Quiet(const AField& F)
    {
        return F.Tune[6]<.5f||F.OutputCab.Applied.Flash<=25;
    }
    static bool Full(const AField& F)
    {
        return !Quiet(F)&&F.OutputCab.Applied.Flash>=75&&!F.OutputCab.Applied.Compact;
    }
    static int Hue(int School)
    {
        constexpr int Palette[SunprintLaw::Schools]={1,0,1,4,1,3,4,0};
        return School>=0&&School<SunprintLaw::Schools?Palette[School]:4;
    }
    static FLinearColor Light(int School)
    {
        switch(Hue(School))
        {
            case 0:return {1.f,.42f,.13f};
            case 1:return {.17f,.61f,1.f};
            case 3:return {.69f,.47f,1.f};
            default:return {.31f,1.f,.74f};
        }
    }

    // Three actor identities at most. Combat may swap-remove an entry on each hit.
    struct FPick
    {
        TWeakObjectPtr<AActor> Actor;
        double Score=0;
    };
    struct FPlan
    {
        FPick Set[SunprintLaw::MaxTargets];
        int Count=0;
        void Add(AActor* Actor,double Score,int Limit)
        {
            if(!IsValid(Actor)||Limit<=0||Limit>SunprintLaw::MaxTargets)return;
            int I=0;
            while(I<Count&&Set[I].Score<=Score)++I;
            if(I>=Limit)return;
            if(Count<Limit)++Count;
            for(int J=Count-1;J>I;--J)Set[J]=Set[J-1];
            Set[I]={Actor,Score};
        }
        int Find(const AField& F,int Slot)const
        {
            const auto* Key=Set[Slot].Actor.Get();
            if(!Key)return INDEX_NONE;
            return F.Bots.IndexOfByPredicate([Key](const FHostile& B){return B.Actor==Key&&B.HP>0;});
        }
    };

    // Small jets follow the actual fire cone. Clip each short stream before cover.
    static void Wave(AField& F,const Crew::FCast& K,FVector Eye,FRotator Look)
    {
        if(!Full(F))return;
        const FVector Core=Eye+FVector(0,0,-40);
        if(!Clear(F,Eye,Core))return;
        const double Radius=FMath::Min(850.,double(K.Range));
        const int Steps=10;
        for(int I=0;I<=Steps&&F.Sparks.Num()<266;++I)
        {
            const double Offset=K.Radius*(2.*I/Steps-1.);
            const auto Fan=FRotator(Look.Pitch*.6,Look.Yaw+Offset,0.);
            const auto Dir=Fan.Vector();
            const double End=Radius*(1.-.19*FMath::Abs(Offset)/K.Radius);
            const FVector At=Core+Dir*147.;
            if(!Clear(F,Core,Core+Dir*End))continue;
            auto* Jet=F.Sprite(I%3==2?2:0,At,FVector(5,26+End*.036,3));
            Jet->SetWorldRotation(Fan);
            constexpr float Life=.24f;
            F.Sparks.Add({Jet,Dir*((End-147.)/Life),Life});
        }
    }
    static void Edge(AField& F,FVector Origin,FVector End,int HueIndex,bool Bright,bool Ray)
    {
        if(Quiet(F)||!Clear(F,Origin,End))return;
        F.TraceLight(Origin,End,HueIndex,Bright?2.4f:1.7f,.15f);
        if(!Full(F))return;
        const FVector Dir=(End-Origin).GetSafeNormal();
        if(Ray&&Bright)
        {
            const FVector Side=FVector::CrossProduct(Dir,FVector::UpVector).GetSafeNormal();
            const FVector Knee=Origin+(End-Origin)*.64+Side*16.;
            if(Clear(F,Origin,Knee)&&Clear(F,Knee,End))
            {
                F.TraceLight(Origin,Knee,4,1.3f,.11f);
                F.TraceLight(Knee,End,4,1.3f,.11f);
            }
        }
        F.Motes.Emit(F,AetherFX::ECue::Spark,End,-Dir);
    }
}

bool FPilotRites::Live(const AField& F)const
{
    return Running&&F.P&&F.P->Hero==Kit.Hero&&F.ActiveCrew.Hero==Kit.Hero&&F.ActiveCrew.Stamp==Kit.Stamp&&
        !F.Dead&&!F.Clear&&F.HP>0&&F.Eye&&F.GetWorld();
}
void FPilotRites::Release(AField& F,bool Complete)
{
    if(auto* Part=Device.Get())Part->DestroyComponent();
    Device.Reset();
    Signal.Reset();
    if(Running&&F.ActiveCrew.Hero==Kit.Hero)F.PowerTime=0;
    Subject.Reset();
    Pending=Running=false;
    if(!Complete)return;
    Result=1.15f;
    FluxSoundAtGain(F.GetWorld(),Kit.Hero==Crew::Suri?901:905,.45f);
}
void FPilotRites::Reset(AField& F)
{
    Release(F,false);
    *this=FPilotRites{};
}
void FPilotRites::Begin(AField& F)
{
    Reset(F);
    if(!F.P||!F.GetWorld()||!F.Eye||!SunprintLaw::Operator(F.ActiveCrew.Hero))return;
    Kit=F.ActiveCrew;
    Level=F.P->Level;
    Last=F.GetActorLocation();
    Running=true;
    Gauge.Start(Kit);
    F.PowerTime=Kit.Duration;
    const bool Ray=Kit.Hero==Crew::Suri;
    FluxSoundAtGain(F.GetWorld(),Ray?898:902,.65f);

    // This is the same hand-sized companion piece held by the animated character.
    // Missing cosmetic content must never consume a firing opportunity or stop combat.
    auto* Part=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
    Part->SetAbsolute(true,true,true);
    Part->SetCanEverAffectNavigation(false);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCastShadow(false);
    Part->SetVisibility(false);
    FluxLoadMesh(Part,Ray?TEXT("suri_device"):TEXT("kest_device"));
    if(!Part->GetNumSections()){Part->DestroyComponent();return;}
    for(int32 J=0;J<Part->GetNumMaterials();++J)
    {
        auto* Dye=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(J));
        if(!Dye)continue;
        const auto Color=Dye->K2_GetVectorParameterValue(TEXT("Color"));
        if((Ray?Color.G:Color.B)>3.95f){Signal=Dye;break;}
    }
    Part->RegisterComponent();
    Device=Part;
    Pose(F,0);
}

void FPilotRites::Spell(AField& F,int32 School)
{
    if(!Live(F)||F.Menu||!Gauge.Feed(Kit,School))return;
    if(Kit.Hero==Crew::Kest&&Gauge.Elapsed>=NextSound)
    {
        FluxSoundAtGain(F.GetWorld(),903,.48f);
        NextSound=float(Gauge.Elapsed)+.55f;
    }
    Pulse=.23;
}

void FPilotRites::Contact(AField& F,const FHostile& Bot,float Sent)
{
    if(!Live(F)||F.Menu||Pending||!Gauge.Ray(Kit,Sent,F.Age)||Bot.HP<=0||!IsValid(Bot.Actor))return;
    const auto Eye=F.Eye->GetComponentLocation(),At=Wildhunt::Body(Bot);
    if(FVector::DistSquared(Eye,At)>Kit.Range*Kit.Range||!SunprintFX::Clear(F,Eye,At))return;
    // The triggering bullet has not dealt its own damage yet. A pending optical
    // image defers the response until no live references to this foe remain.
    Subject=Bot.Actor;
    Launch=Sent;
    Spot=At;
    Pending=true;
}

void FPilotRites::Volley(AField& F)
{
    const bool Ray=Kit.Hero==Crew::Suri;
    if(!Gauge.Ready(Kit)||(Ray?!Pending:Gauge.Elapsed<Scan))return;
    if(Ray)Pending=false;
    else Scan=Gauge.Elapsed+.06; // Hold pressure if there is no target in front.
    SunprintFX::FPlan Plan;
    const FVector Eye=F.Eye->GetComponentLocation();
    const auto Look=F.GetControlRotation();
    const auto Heading=Look.Vector();
    const double Threshold=FMath::Cos(FMath::DegreesToRadians(double(Kit.Radius)));
    const bool Bright=Ray&&Gauge.Bright>0;
    const int Count=Gauge.Targets(Kit);
    const float Force=Gauge.Damage(Kit,Level);
    FVector Center=Ray?Spot:F.GetActorLocation();

    // Anchor to the actual shot recipient. A lethal bullet can still split light
    // from the last visible impact, but never spends a charge on an empty room.
    if(Ray)
    {
        const AActor* Key=Subject.Get();
        const auto* LiveFoe=Key?F.Bots.FindByPredicate([Key](const FHostile& B){return B.Actor==Key&&B.HP>0;}):nullptr;
        if(LiveFoe)Center=Wildhunt::Body(*LiveFoe);
        if(FVector::DistSquared(Eye,Center)>Kit.Range*Kit.Range||!SunprintFX::Clear(F,Eye,Center))return;
        if(LiveFoe)Plan.Add(LiveFoe->Actor,-1.,Count);
        else if(Count<2)return;
    }
    if(!Ray||Count>1)
    {
        for(const auto& B:F.Bots)
        {
            if(B.HP<=0||!IsValid(B.Actor)||(Ray&&B.Actor==Subject.Get()))continue;
            const auto End=Wildhunt::Body(B),D=End-Center;
            const double Dist=D.SizeSquared();
            if(Ray)
            {
                if(Dist>Kit.Radius*Kit.Radius||FVector::DistSquared(Eye,End)>Kit.Range*Kit.Range)continue;
            }
            else if(Dist>Kit.Range*Kit.Range||(Heading|D.GetSafeNormal())<Threshold)continue;
            if(!SunprintFX::Clear(F,Eye,End)||!SunprintFX::Clear(F,Center,End))continue;
            Plan.Add(B.Actor,Dist,Count);
        }
    }
    if(!Gauge.Commit(Kit,Plan.Count,Launch,F.Age))return;
    Pulse=.32;
    if(!Ray)
    {
        const float Grant=SunprintLaw::Barrier(F.P->MaxHP(),F.Shield,Kit.Shield);
        F.Shield+=Grant;
        Granted+=Grant;
        SunprintFX::Wave(F,Kit,Eye,Look);
    }
    F.Paths.Signal(F,Ray?SlipPaths::EGoal::Ray:SlipPaths::EGoal::Jet);
    FluxSoundAtGain(F.GetWorld(),Ray?(Bright?900:899):904,.55f);
    auto* Part=Device.Get();
    const auto Origin=Part&&Part->IsVisible()?Part->GetComponentLocation():Eye+Look.RotateVector(FVector(76,-17,-9));
    if(Ray&&Plan.Set[0].Actor!=Subject)SunprintFX::Edge(F,Origin,Center,SunprintFX::Hue(Gauge.School),Bright,true);
    for(int J=0;J<Plan.Count&&Live(F);++J)
    {
        const int I=Plan.Find(F,J);
        if(I==INDEX_NONE)continue;
        const FVector End=Wildhunt::Body(F.Bots[I]);
        const bool Split=Ray&&Plan.Set[J].Actor!=Subject;
        const int Hue=Ray?(Bright?SunprintFX::Hue(Gauge.School):4):0;
        SunprintFX::Edge(F,Split?Center:Origin,End,Hue,Bright,Ray);
        F.Damage(I,Force);
    }
}

void FPilotRites::Pose(AField& F,float Dt)
{
    auto* Part=Device.Get();
    if(!Part)return;
    const bool Ray=Kit.Hero==Crew::Suri;
    const double Age=Gauge.Elapsed;
    const bool Motion=F.Tune[6]>=.5f;
    const double Light=SunprintLaw::Limit(double(F.OutputCab.Applied.Flash)*.01,1.);
    const double Fill=Ray?1.-SunprintLaw::Limit((Gauge.Next-Age)/Kit.Interval,1.):SunprintLaw::Limit(Gauge.Pressure,1.);
    const double Reaction=Motion?Pulse/.32:0.;
    const double Fade=Motion?SunprintLaw::Limit(FMath::Min(Age/.13,(Kit.Duration-Age)/.15),1.):1.;
    const double Lift=Motion?FMath::Sin(Age*3.77)*.76+1.1*Reaction:0.;
    const auto Look=F.GetControlRotation().Quaternion();
    const double Lens=FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(F.Eye->FieldOfView*.5,5.,65.)))/
                      FMath::Tan(FMath::DegreesToRadians(47.));
    const FVector Origin=F.Eye->GetComponentLocation();
    const FVector At=Origin+Look.RotateVector(FVector(89.-3.*Reaction,-33.*Lens,(-12.+Lift)*Lens));
    const double Scale=Lens*Fade*.82;
    const bool Blocked=Fade<.04||F.Slip.Traveling()||F.GetWorld()->SweepTestByChannel(Origin,At,FQuat::Identity,
        ECC_Visibility,FCollisionShape::MakeSphere(float(9.71*Scale)),FCollisionQueryParams(NAME_None,false,&F));
    if(Blocked)
    {
        if(Part->IsVisible())Part->SetVisibility(false);
        return;
    }
    if(Motion)
    {
        const double Speed=Ray?15.+(Gauge.Bright>0?38.:0.)+148.*Reaction:73.+161.*Fill+199.*Reaction;
        Turn=FMath::Fmod(Turn+Dt*Speed,360.);
    }
    const auto Facing=Look*FRotator(-5.-7.*Reaction,168.+Reaction*9.,Motion?Turn:0.).Quaternion();
    Part->SetWorldTransform(FTransform(Facing,At,FVector(Scale)));
    if(!Part->IsVisible())Part->SetVisibility(true);
    if(auto* Lamp=Signal.Get())
    {
        const auto Paint=Ray?(Gauge.Bright?SunprintFX::Light(Gauge.School):FLinearColor(.19f,1.f,.86f)):
            FLinearColor::LerpUsingHSV(FLinearColor(.19f,.81f,1.f),FLinearColor(1.f,.32f,.08f),float(Fill));
        FLinearColor Dye=Paint*float(.65+Light*Fade*(.31+.42*Fill+.43*Reaction));
        Dye.A=1;
        Lamp->SetVectorParameterValue(TEXT("Color"),Dye);
    }
}

void FPilotRites::Update(AField& F,float Dt)
{
    if(!Running)
    {
        if(Result>0&&!F.Menu)Result=FMath::Max(0.f,Result-Dt);
        return;
    }
    if(!Live(F)){Reset(F);return;}
    if(F.Menu||!(Dt>0))return;
    const auto Here=F.GetActorLocation();
    const bool Travel=F.Slip.Traveling();
    const double Moved=Travel?0.:FVector::Dist2D(Here,Last);
    Last=Here;
    Pulse=FMath::Max(0.,Pulse-Dt);
    if(Travel)Pending=false;
    else Volley(F);
    if(!Live(F)){Reset(F);return;}
    Gauge.Advance(Kit,Dt,Moved);
    if(!Gauge.Live(Kit)){Release(F,true);return;}
    Pose(F,Dt);
}
