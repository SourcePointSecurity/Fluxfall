#include "Undertow.h"
#include "Field.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

namespace Undertow
{
namespace Shop
{
struct FStrip
{
    TArray<FVector> P,N;
    TArray<int32> Order;
    void Add(FVector A,FVector B,FVector C)
    {
        const FVector V=((C-A)^(B-A)).GetSafeNormal();
        Order.Add(P.Add(A)); Order.Add(P.Add(B)); Order.Add(P.Add(C));
        N.Add(V); N.Add(V); N.Add(V);
    }
};

template <typename T>
T* Part(AActor* Owner)
{
    T* Mesh=NewObject<T>(Owner);
    Mesh->SetupAttachment(Owner->GetRootComponent());
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);
    return Mesh;
}

// Bake repeated placements into one set of swatches. Each sector loads its
// own theme, retaining no text or geometry cache for any previous level.
struct FBench
{
    FMachine& Gear;
    AActor* Owner;
    UMaterialInterface* Lit;
    UMaterialInterface* Signal;
    TMap<FColor,UMaterialInstanceDynamic*> Paint;

    UMaterialInstanceDynamic* Color(FColor Original)
    {
        if(auto** Cached=Paint.Find(Original))return *Cached;
        UMaterialInstanceDynamic* M=UMaterialInstanceDynamic::Create(Original.R==255?Signal:Lit,Owner);
        const FColor Light[]={{75,234,255},{255,211,113},{113,255,211},{255,118,50}};
        const FColor Value=Original==FColor(255,250,255)?Light[Gear.Plan.Theme()]:Original;
        M->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Value));
        Paint.Add(Original,M);
        return M;
    }

    UProceduralMeshComponent* Build(FString Name,const TArray<FPort>& At)
    {
        const FString File=FPaths::ProjectContentDir()/TEXT("Models")/(Name+TEXT(".tri"));
        TArray<FString> Rows,Values;
        if(At.IsEmpty()||!FFileHelper::LoadFileToStringArray(Rows,*File)||Rows.Num()>10000)
        {
            UE_LOG(LogTemp,Warning,TEXT("Undertow mesh unavailable %s"),*File);
            return nullptr;
        }
        const FVector Pivot=At.Num()==1?At[0].At:FVector::ZeroVector;
        TArray<FTransform> Frames;
        for(auto& Item:At)Frames.Add(FTransform(FRotator(0,Item.Yaw,0),Item.At-Pivot));
        TMap<FColor,FStrip> Strips;
        for(const FString& Row:Rows)
        {
            Row.ParseIntoArrayWS(Values);
            if(Values.Num()!=12)continue;
            const FColor C(FCString::Atoi(*Values[0]),FCString::Atoi(*Values[1]),FCString::Atoi(*Values[2]));
            auto Read=[&](int I)
            {
                return FVector(FCString::Atod(*Values[I]),FCString::Atod(*Values[I+1]),FCString::Atod(*Values[I+2]));
            };
            const FVector A=Read(3),B=Read(6),D=Read(9);
            auto& Set=Strips.FindOrAdd(C);
            for(auto& T:Frames)Set.Add(T.TransformPosition(A),T.TransformPosition(B),T.TransformPosition(D));
        }
        if(Strips.IsEmpty())return nullptr;
        UProceduralMeshComponent* Mesh=Part<UProceduralMeshComponent>(Owner);
        Mesh->SetRelativeLocation(Pivot);
        int32 I=0;
        for(auto& Pair:Strips)
        {
            auto& Set=Pair.Value;
            Mesh->CreateMeshSection(I,Set.P,Set.Order,Set.N,TArray<FVector2D>{},{},{},false);
            Mesh->SetMaterial(I++,Color(Pair.Key));
            Gear.Triangles+=Set.Order.Num()/3;
        }
        Mesh->RegisterComponent();
        Gear.Sections+=I; ++Gear.Meshes;
        return Mesh;
    }
};
}

void FMachine::Begin(AActor* Owner,FPlan&& Source)
{
    Plan=MoveTemp(Source);
    Loop.Begin(Owner,84+Plan.Theme(),Plan.Stand,.31f,5870.f);
    auto* Lit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Cladding.M_Cladding"));
    auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(!Lit||!Signal||!Cube)return;
    Shop::FBench Bench{*this,Owner,Lit,Signal,{}};
    const TCHAR* Themes[]={TEXT("abyss"),TEXT("salt"),TEXT("bloom"),TEXT("caldera")};
    const FString Name=FString(TEXT("undertow_"))+Themes[Plan.Theme()];
    for(int32 K=0;K<2;++K)
    {
        const TCHAR* Suffix=K?TEXT("_lo"):TEXT("");
        Core[K]=Bench.Build(Name+TEXT("_base")+Suffix,{{Plan.Stand,Plan.Yaw}});
        Rotor[K]=Bench.Build(Name+TEXT("_rotor")+Suffix,{{Plan.Stand+FVector(0,0,380),Plan.Yaw}});
        if(K)
        {
            if(auto* Body=Core[K].Get())Body->SetVisibility(false);
            if(auto* Wheel=Rotor[K].Get())Wheel->SetVisibility(false);
        }
    }
    Bench.Build(Name+TEXT("_portal"),Plan.Doors);
    TArray<FPort> Vents,Panels;
    for(const auto& Door:Plan.Doors)
    {
        const FVector P=Door.At+FRotator(0,Door.Yaw,0).RotateVector({-59,1006,150});
        Panels.Add({P,Door.Yaw+180.});
        // A local angled wash catches the raised crest even when the long
        // interior is in shadow. It reaches neither of the shutter apertures.
        static const FLinearColor Tints[]={{.66f,.85f,1.f},{1.f,.85f,.69f},{.85f,.75f,1.f},{1.f,.76f,.62f}};
        auto* Wash=NewObject<UPointLightComponent>(Owner);
        Wash->SetupAttachment(Owner->GetRootComponent());
        Wash->SetMobility(EComponentMobility::Movable);
        Wash->SetRelativeLocation(P+FRotator(0,Door.Yaw,0).RotateVector({-353.,-97.,284.}));
        Wash->SetLightColor(Tints[Plan.Theme()]);
        Wash->SetSourceRadius(82.f);
        Wash->SetSpecularScale(.28f);
        Wash->SetIntensity(9700.f);
        Wash->SetAttenuationRadius(735.f);
        Wash->SetMaxDrawDistance(4800.f);
        Wash->SetCastShadows(false);
        Wash->RegisterComponent();
    }
    Bench.Build(FString::Printf(TEXT("undertow_story%d"),First+Plan.Id),Panels);
    for(const auto& Run:Plan.Runs)
    for(int K:{-1,1})
        Vents.Add({Run.At(-Run.Half+78.,K*(Run.Half>1200.?323.:490.),9.),Run.Axis.Rotation().Yaw+180.+K*25.});
    Bench.Build(TEXT("undertow_vent"),Vents);
    Glow=Bench.Color(FColor(255,184,74));
    auto* Lamps=Shop::Part<UInstancedStaticMeshComponent>(Owner);
    Lamps->SetStaticMesh(Cube);
    Lamps->SetMaterial(0,Glow.Get());
    Lamps->SetCullDistances(3100,4200);
    Chase=Lamps;
    Animate();
    Lamps->RegisterComponent();
}

void FMachine::Animate()
{
    auto* Lamps=Chase.Get();
    if(!Lamps)return;
    const bool On=State==EPhase::Live,Ready=State==EPhase::Charging;
    const double U=Cycle(Time);
    const double Pulse=.5+.5*FMath::Sin(11.*Time);
    const FLinearColor Tint=On?FLinearColor(.13f,1.2f,.91f):Ready?
        FLinearColor(1.f,.53f,.11f)*float(.62+.75*Pulse):FLinearColor(.132f,.159f,.2f);
    if(auto* M=Glow.Get())M->SetVectorParameterValue(TEXT("Color"),Tint);
    Lights.Reset();
    for(auto& Run:Plan.Runs)
    {
        const int N=Run.Half>1200.?15:6;
        const double Speed=On?2.62:Ready?.88:.12;
        const double T=(On?U-Charge:Ready?U:U-Charge-Surge)*Speed;
        const double Yaw=Run.Axis.Rotation().Yaw;
        for(int J=0;J<N;++J)
        {
            const double X=(Run.Half-77.)*(2.*(J+T-FMath::FloorToDouble(T))/N-1.);
            for(double S:{-1.,1.})
            {
                // Paired arrowheads on the ground point down the run. Low
                // uprights bloom along the occupied boundary only while live.
                Lights.Emplace(FRotator(0,Yaw+29.*S,0),Run.At(X,S*53.,3.17),FVector(.14,1.01,.004));
                const double H=On?12.+11.*(1.+FMath::Sin(J*.85+Time*6.)):Ready?5.+9.*Pulse:1.;
                Lights.Emplace(FRotator(0,Yaw,0),Run.At(X,S*156.,3.+H*.5),FVector(.08,.027,H*.01));
            }
        }
    }
    if(Lamps->GetInstanceCount()==0)Lamps->AddInstances(Lights,false,false,false);
    else Lamps->BatchUpdateInstancesTransforms(0,Lights,false,true,true);
}

void FMachine::Advance(UWorld* World,float Dt)
{
    Loop.Feed();
    const bool FirstFrame=Time==0.;
    Time+=Dt;
    const EPhase Before=State;
    State=Phase(Time);
    if(FirstFrame||State!=Before)
    {
        Struck.Reset(); Played=false;
        const int32 Cue=State==EPhase::Live?81:State==EPhase::Charging?80:82;
        for(auto& Run:Plan.Runs)FluxWorldSound(World,Cue,Run.Center,.47f,3780.f);
    }
    constexpr double Idle[]={7.,11.,5.,18.},Rapid[]={40.,63.,33.,90.};
    const int32 Theme=Plan.Theme();
    const double Swell=State==EPhase::Live?1.:State==EPhase::Charging?
        FMath::Square(Cycle(Time)/Charge):FMath::Max(0.,1.-(Cycle(Time)-Charge-Surge)*1.4);
    Angle+=Dt*(Idle[Theme]+(Rapid[Theme]-Idle[Theme])*Swell)*(Plan.Id%2?-1.:1.);
    if(FMath::Abs(Angle)>=360.)Angle+=Angle>0.?-360.:360.;
    if(auto* Spin=Rotor[Far?1:0].Get())Spin->SetRelativeRotation(FRotator(0,Angle,0));
    if(Time>=NextStep||Before!=State)
    {
        Animate();
        NextStep=Time+(State==EPhase::Wait?.083:.033);
    }
}

void FMachine::Move(AField& F,bool Sprint,FVector Intent)
{
    const FVector P=F.GetActorLocation();
    const bool Low=FVector::DistSquared(P,Plan.Stand)>FMath::Square(Far?3120.:3630.);
    if(Low!=Far&&Core[0].IsValid()&&Core[1].IsValid()&&Rotor[0].IsValid()&&Rotor[1].IsValid())
    {
        Far=Low;
        Rotor[Far?1:0]->SetRelativeRotation(FRotator(0,Angle,0));
        for(int32 I=0;I<2;++I)
        {
            Core[I]->SetVisibility(I==int32(Far));
            Rotor[I]->SetVisibility(I==int32(Far));
        }
    }
    Riding=false;
    if(State!=EPhase::Live)return;
    UCharacterMovementComponent* Movement=F.GetCharacterMovement();
    if(Sprint&&Movement->IsMovingOnGround())
    {
        for(auto& Run:Plan.Runs)
        {
            if(!Run.CanRide(P,Intent))continue;
            Riding=true;
            Movement->MaxWalkSpeed*=Boost;
            if(!Played)
            {
                ++Catches; Played=true;
                F.LineOps.Feedback(F,.17f,.069f,false);
                FluxWorldSound(F.GetWorld(),83,P,.55f,1390.f);
            }
            break;
        }
    }
    // No impulse or teleport. Do not interrupt bosses, hovering targets,
    // melee already out of range, or the same actor twice in one surge.
    for(auto& Bot:F.Bots)
    {
        if(Bot.HP<=0||Bot.Boss()||Bot.Flying()||Bot.Type==Wildhunt::Sentry||Bot.Lift>75.f||!IsValid(Bot.Actor)||Plan.Lane(Bot.Pos)<0)continue;
        const TWeakObjectPtr<AActor> Handle(Bot.Actor);
        if(Struck.Contains(Handle))continue;
        Struck.Add(Handle);
        Bot.Stun=FMath::Max(Bot.Stun,.83f);Bot.Wind=Bot.Dash=0.f;
        Bot.Attack=FMath::Max(Bot.Attack,1.16f);
        F.Flare(Bot.At(29),FLinearColor(.15f,1.2f,1.7f),65,.19f,2);
        ++Stuns;
    }
}

bool FMachine::Block(FVector A,FVector B,FVector& Hit)const
{
    return State==EPhase::Live&&Plan.Intercept(A,B,Hit);
}

void FMachine::Stop()
{
    // Source is a component of the actor being destroyed by ClearFluxArena.
    Loop.Voice.Reset();
    Struck.Reset();Riding=false;
}
}
