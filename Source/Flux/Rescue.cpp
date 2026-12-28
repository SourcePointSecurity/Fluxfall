#include "Rescue.h"
#include "Field.h"
#include "AudioFX.h"
#include "Carillon.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace DeadLetter
{
static bool Active(const AField& F)
{
    return F.Trek.Mode(F)&&!F.Trek.Pending&&F.Trek.Room==F.P->Wave&&!F.HasBoss
        &&!F.Dungeon.Active()&&!F.Summit.Active()&&!F.P->ReadOnly();
}
static bool Clear(const AField& F,FVector P)
{
    return !F.GetWorld()->LineTraceTestByChannel(F.Eye->GetComponentLocation(),P,ECC_Visibility,
        FCollisionQueryParams(NAME_None,false,&F));
}
static bool Within(const AField& F,FVector P,double Radius)
{
    FVector Feet=F.GetActorLocation();
    Feet.Z-=F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    return FMath::Abs(Feet.Z-P.Z)<=145.&&FVector::DistSquared2D(Feet,P)<=Radius*Radius;
}
static bool Sighted(const AField& F,FVector P)
{
    const FVector Offset=P-F.Eye->GetComponentLocation();
    const FVector Ray=F.GetControlRotation().Vector();
    const double Depth=FVector::DotProduct(Offset,Ray);
    // A little more angular tolerance at close range. Looking toward the
    // actual letter, rather than precisely at the small aerial, also works.
    return Depth>0.&&(Offset-Ray*Depth).Size()<=FMath::Clamp(Depth*.115,41.,60.);
}
static FLinearColor Color(const FRun& R)
{
    if(R.State==EState::Heroic)return {1.f,.32f,.085f};
    if(R.State==EState::Gone)return {.57f,.65f,.69f};
    if(R.State==EState::Window)return {1.f,.81f,.25f};
    return {.21f,.95f,.79f};
}
}

void FRescue::Release()
{
    if(Body.IsValid())Body->Destroy();
    Body.Reset();
    for(auto& Mesh:Parts)Mesh.Reset();
    for(auto& Lamp:Lamps)Lamp.Reset();
}

void FRescue::Reset(AField&)
{
    Release();
    *this=FRescue{};
}

bool FRescue::Deploy(AField& F)
{
    UWorld* World=F.GetWorld();
    const auto Sites=FluxObjectiveSites(World);
    const auto Survey=FluxSurveySites(World);
    auto Ground=[&](FVector P){return F.Nav.Walkable(P)&&FMath::Abs(F.Nav.OnFloor(P).Z)<1.;};
    auto ClearOfJobs=[&](FVector P){
        for(auto Q:Sites)if((Q-P).Size2D()<148.)return false;
        for(auto Q:Survey)if((Q-P).Size2D()<148.)return false;
        for(const auto& S:F.Supplies)if((S.Pos-P).Size2D()<138.)return false;
        return true;
    };
    const int32 Seed=int32(uint32(F.P->CampaignSeed)+7919u*uint32(Room));
    if(!Track.Plan(Seed,Ground,ClearOfJobs))return false;
    // Ground clearance is conservative. Confirm with world collision before
    // unpacking, so extra structures cannot put an aerial through a wall.
    const auto Sweep=FCollisionShape::MakeSphere(55.f);
    const FCollisionQueryParams Ignore(NAME_None,false,&F);
    const FVector Z(0,0,60.);
    for(int I=1;I<=24;++I)
        if(World->SweepTestByChannel(Track.Curve((I-1)/12.)+Z,Track.Curve(I/12.)+Z,
                                   FQuat::Identity,ECC_Visibility,Sweep,Ignore))return false;
    At=Track.A;
    AActor* A=World->SpawnActor<AActor>();
    if(!A)return false;
    Body=A;
    A->SetActorEnableCollision(false);
    auto* Root=NewObject<USceneComponent>(A);
    A->SetRootComponent(Root);
    Root->SetMobility(EComponentMobility::Movable);
    Root->RegisterComponent();
    A->SetActorLocation(At);
    for(int I=0;I<11;++I)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(A);
        Mesh->SetupAttachment(Root);
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCastShadow(false);
        Mesh->RegisterComponent();
        const TCHAR* Part=I==0?TEXT("letter_body"):I==1?TEXT("letter_dish"):I==2?TEXT("letter_drum"):
            I<5?TEXT("letter_flag"):TEXT("letter_foot");
        auto* MID=Carillon::Load(Mesh,Part);
        if(!Mesh->GetNumSections()){Release();return false;}
        if(I<2)Lamps[I]=MID;
        Parts[I]=Mesh;
    }
    Run.State=DeadLetter::EState::Asleep;
    Pose(F,0.f);
    return true;
}

void FRescue::Pose(AField& F,float Dt)
{
    using namespace DeadLetter;
    const FVector Next=Track.Curve(Run.Leg);
    const float Travel=float((Next-At).Size2D());
    if(Travel>.001f)Heading=FMath::FixedTurn(Heading,float((Next-At).Rotation().Yaw),270.f*Dt);
    At=Next;
    Body->SetActorLocationAndRotation(At,FRotator(0,Heading,0));
    const bool Motion=F.Tune[6]>.5f;
    const bool Showing=Run.State==EState::Window||Run.State==EState::Heroic;
    const float Open=Showing?1.f:Run.Escort()?.36f:0.f;
    Fold=FMath::FInterpConstantTo(Fold,Open,Dt,2.8f);
    const float Lift=FMath::SmoothStep(0.f,1.f,Fold);
    Spin=FMath::Fmod(Spin+Travel*4.f+(Showing&&Motion?Dt*130.f:0.f),360.f);
    auto Transform=[&](int Index,FVector Location,FRotator Rotation){
        if(auto* Part=Parts[Index].Get())Part->SetRelativeLocationAndRotation(Location,Rotation);
    };
    Transform(0,{0,0,37},FRotator::ZeroRotator);
    Transform(1,{13,0,55},{-44.f+44.f*Lift,0,0});
    Transform(2,{-12,0,61},{-Spin,0,0});
    for(int I=0;I<2;++I)Transform(3+I,{0,I?20.:-20.,47},{0,I?0.:180.,-5.-40.*Lift});
    // Tripod groups stay planted for half a stride. Blend back to neutral
    // when stopped. Joint sockets are wider than the maximum translation.
    Stride=FMath::Fmod(Stride+Travel/48.f,1.f);
    const float Pace=(Motion?1.f:.4f)*FMath::Min(1.f,Travel/FMath::Max(.001f,Dt*90.f));
    for(int I=0;I<6;++I)
    {
        const float Phase=FMath::Fmod(Stride+.5f*(I&1),1.f);
        const float Shift=Pace*(3.7f-FMath::Min(Phase,1.f-Phase)*14.8f);
        const float Up=Phase>.5f?Pace*4.2f*FMath::Square(FMath::Sin(2.f*PI*Phase)):0.f;
        const int Side=I>=3?1:-1;
        Transform(5+I,{double(I%3-1)*21.+Shift,Side*19.,31.+Up},{0,Side*90.,0});
    }
    const FLinearColor LampColor=Color(Run)*(.92f+.017f*F.OutputCab.Applied.Flash);
    for(auto& Lamp:Lamps)if(auto* M=Lamp.Get())M->SetVectorParameterValue(TEXT("Color"),LampColor);
}

void FRescue::Down(AField& F,const FHostile& B)
{
    if(Run.State!=DeadLetter::EState::Heroic||!DeadLetter::Active(F)||F.P->Wave!=Room||F.HP<=0||F.Dead||F.Clear||
       B.Boss()||!B.Actor||B.HP>0||Run.Kills>=2||!F.BossPending)return;
    for(const auto& Actor:Counted)if(B.Actor==Actor.Get())return;
    if(Run.Record(DeadLetter::Within(F,At,920.)&&DeadLetter::Clear(F,Dish())))Counted[Run.Kills-1]=B.Actor;
}

void FRescue::Step(AField& F,float Dt)
{
    using namespace DeadLetter;
    if(!F.Trek.Mode(F)&&!Room)return;
    if(Room&&Run.State==EState::Absent)return;
    if(!DeadLetter::Active(F)||F.Dead||F.HP<=0||F.Clear||F.GetActorLocation().Z< -300.||
       (Room&&Room!=F.P->Wave))
    {
        if(Room)Reset(F);
        return;
    }
    if(!F.Ready||F.Menu||F.Chart||F.Wait>0||Dt<=0)return;
    if(!Room)
    {
        Room=F.P->Wave;
        if(Post(F.P->CampaignSeed,Room)!=Room||F.P->RescuePaidWave>=Room||
           !F.BossPending||!Deploy(F))return;
    }
    if(Run.State==EState::Absent)return;
    Dt=FMath::Min(Dt,.1f);
    if(Run.Finished())
    {
        Run.Since+=Dt;
        if(Body.IsValid())
        {
            if(!F.BossPending||Run.Since>.54)Release();
            else Pose(F,Dt);
        }
        return;
    }
    if(!Body.IsValid()){Run.State=EState::Absent;return;}
    const int Remaining=F.Left+F.Bots.Num();
    const bool Closed=!F.BossPending||F.Bots.ContainsByPredicate([](const FHostile& B){return B.Principal();});
    if(Closed||(Run.State==EState::Asleep&&Remaining<6))
    {
        Release();
        if(!Run.Escort()){Run.State=EState::Absent;return;}
        Run.LostLink();
        // A quiet local fold, never a global warning over a boss entrance.
        if(Linked)FluxWorldSound(F.GetWorld(),509,Dish(),.27f,950.f);
        return;
    }
    Enough=Remaining>=5;
    Visible=FVector::DistSquared2D(F.GetActorLocation(),At)<=FMath::Square(2100.)&&DeadLetter::Clear(F,Dish());
    InReach=Visible&&Within(F,At,445.);
    Linked=Visible&&Within(F,At,920.);
    const bool Watch=InReach&&Sighted(F,Dish());
    if(!Heard&&Visible&&Within(F,At,1070.))
    {
        Heard=true;
        FluxWorldSound(F.GetWorld(),503,Dish(),.52f,1960.f);
    }
    const bool Idle=!F.Firing&&F.Reload<=0&&F.Swap<=0&&F.Fire<=0;
    const auto Cue=Run.Tick(Dt,{InReach,Linked,Watch,F.Aim>.55f,Idle,Enough});
    // No allocations or pose updates while sleeping in an untouched room.
    if(Run.State==EState::Asleep)return;
    Pose(F,Dt);
    int32 Sound=0;
    switch(Cue)
    {
    case ECue::Start: Sound=504;break;
    case ECue::Raise: Sound=505;break;
    case ECue::Boost: Sound=506;break;
    case ECue::Quiet: Sound=509;break;
    case ECue::HeroicPay:
    case ECue::NormalPay:
    {
        const bool Hard=Cue==ECue::HeroicPay;
        if(Credit(*F.P,Room,Hard))
        {
            F.SavePending=true;
            F.Message(FString::Printf(TEXT("DEAD LETTER%s   +%d ALLOY   +%d GUN XP"),Hard?TEXT("  /  HEROIC"):TEXT(""),Alloy(Hard),Mastery(Hard)),Hard?508:507);
        }
        break;
    }
    default:break;
    }
    if(Sound)FluxWorldSound(F.GetWorld(),Sound,Dish(),.6f,1800.f);
}

void FRescue::Draw(AFluxHUD& H,const AField& F,UCanvas& Canvas)const
{
    using namespace DeadLetter;
    if(!Room||Run.State==EState::Absent||Run.State==EState::Paid||F.Menu||F.Chart||!F.Ready||F.Dead||
       F.Clear||F.HP<=0||!F.BossPending||!F.P||F.P->Wave!=Room||F.Firing)return;
    const bool Commit=Run.State==EState::Window&&Run.Hold>0.;
    if(F.Aim>.13f&&!Commit)return;
    const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    const float C=Canvas.SizeX*.5f,M=Canvas.SizeY*.5f;
    const FLinearColor Ink(.008f,.017f,.032f,.96f),Text(.95f,.98f,1.f),Signal=Color(Run);
    auto Rect=[&](float X,float Y,float W,float L,FLinearColor Tint){H.DrawRect(Tint,X,Y,W*U,L*U);};
    if(Visible&&!Run.Finished()&&!Commit&&Body.IsValid())
    {
        // One small closed envelope, positioned at the actual aerial.
        const auto V=H.Project(At+FVector(0,0,Run.State==EState::Asleep?95.:110.));
        if(V.Z>0&&V.X>35*U&&V.X<Canvas.SizeX-35*U&&V.Y>122*U&&V.Y<Canvas.SizeY-151*U&&
            (FMath::Abs(V.X-C)>32*U||FMath::Abs(V.Y-M)>36*U)&&
            ((Run.State==EState::Asleep&&!Within(F,At,750.))||FMath::Abs(V.X-C)>245*U||FMath::Abs(V.Y-M-62*U)>31*U))
        {
            const float X=float(V.X),Y=float(V.Y);
            Rect(X-15*U,Y-10*U,30,20,Ink);
            Rect(X-11*U,Y-7*U,22,14,Signal);
            Rect(X-9*U,Y-5*U,18,10,Ink);
            for(float S:{-1.f,1.f})H.DrawLine(X,Y+1*U,X+10*S*U,Y-6*U,Signal,2*U);
        }
    }
    FString Label;
    double Meter=-1.;
    switch(Run.State)
    {
    case EState::Asleep:
        if(!Visible||!Within(F,At,750.))return;
        Label=InReach?TEXT("DEAD LETTER    Look at the courier to link"):TEXT("DEAD LETTER    Approach the courier");
        Meter=Run.Hold/Alert;break;
    case EState::Window:
        if(Commit){Label=TEXT("Hold aim    Heroic    2 kills in 13s or no payout");Meter=Run.Hold/Challenge;}
        else
        {
            if(!InReach&&Enough)Label=TEXT("Close in for heroic    Or follow for 15 Alloy");
            else if(Enough)Label=TEXT("LT / RMB on dish    2 kills for 36    /    Wait for 15");
            else Label=TEXT("Standard delivery    Follow for 15 Alloy");
            Meter=1.-Run.Since/Decision;
        }
        break;
    case EState::Heroic:
        Label=FString::Printf(TEXT("HEROIC    %d / 2 kills    %ds    %s"),Run.Kills,int32(FMath::CeilToInt(Countdown-Run.Since)),
            !Linked?TEXT("Return to courier"):Run.Kills>=2?TEXT("Stay close"):TEXT("Fight near courier"));
        Meter=1.-Run.Since/Countdown;break;
    case EState::Carry:
    case EState::Normal:
        if(!Linked)Label=TEXT("Courier out of sight    Return to reconnect");
        else Label=Run.State==EState::Carry?TEXT("Follow the courier    Stop ahead"):TEXT("Follow the courier    15 Alloy");
        Meter=Linked?Run.Leg*.5:1.-Run.Lost/6.5;break;
    case EState::Gone:
        if(Run.Since>2.05)return;
        Label=TEXT("Courier offline    Expedition continues");break;
    default:return;
    }
    if(Run.Escort()&&!Linked&&Run.Lost>2.5&&Run.State!=EState::Heroic)
    {
        Label=TEXT("Out of radio range    Return to the courier");
        Meter=1.-Run.Lost/6.5;
    }
    // The courier and Sky Tithe visit distinct rooms. Their prompt can
    // share this dock without obscuring active weapon or danger cues.
    const float X=30*U,Y=(F.OutputCab.Applied.Compact?190.f:217.f)*U;
    FString Upper,Lower;
    if(!Label.Split(TEXT("    "),&Upper,&Lower)){Upper=TEXT("DEAD LETTER");Lower=Label;}
    Lower.ReplaceInline(TEXT("    "),TEXT("  "));
    Rect(X,Y,266,55,Ink);
    Rect(X,Y,3,55,Signal);
    if(Meter>=0.)Rect(X,Y+52*U,266.f*float(FMath::Clamp(Meter,0.,1.)),3,Signal);
    FluxText(&Canvas,Upper,X+14*U,Y+5*U,16*U,Signal);
    FluxText(&Canvas,Lower,X+14*U,Y+28*U,15*U,Text);
}
