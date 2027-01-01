#include "Breakshore.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Breakshore
{
namespace RelayArt
{
// One unlit section per pad. The painted rim is the contact test's exact
// radius. The wind vanes are double sided so they read from both approaches.
static void Disc(UProceduralMeshComponent& Mesh,int WindType)
{
    FProcMeshSection Section;
    Section.bEnableCollision=false;
    auto Quad=[&](FVector A,FVector B,FVector C,FVector D){
        const int Offset=Section.ProcVertexBuffer.Num();
        const FVector Normal=((C-A)^(B-A)).GetSafeNormal();
        for(const auto& P:{A,B,C,D}){
            auto& V=Section.ProcVertexBuffer.AddDefaulted_GetRef();
            V.Position=P;
            V.Normal=Normal;
            V.UV0=FVector2D(.5+P.X/(2.*Radius),.5+P.Y/(2.*Radius));
            V.Color=FColor::White;
            V.Tangent=FProcMeshTangent((B-A).GetSafeNormal(),false);
            Section.SectionLocalBox+=P;
        }
        for(int I:{0,1,2,0,2,3,2,1,0,3,2,0})Section.ProcIndexBuffer.Add(Offset+I);
    };
    auto Point=[](double T,double R,double Z){
        return FVector(FMath::Cos(T)*R,FMath::Sin(T)*R,Z);
    };
    for(int I=0;I<72;++I){
        const double A=I*UE_DOUBLE_PI/36.,B=(I+1)*UE_DOUBLE_PI/36.;
        Quad(Point(A,Radius-6.,0),Point(B,Radius-6.,0),Point(B,Radius,0),Point(A,Radius,0));
        if(I%18<14){
            const double Z=2.+5.*(I%18);
            Quad(Point(A,Radius-34.,Z),Point(B,Radius-34.,Z+5.),
                Point(B,Radius-34.,Z+9.),Point(A,Radius-34.,Z+4.));
        }
        if(I%6<4)Quad(Point(A,206.,1),Point(B,206.,1),Point(B,227.,1),Point(A,227.,1));
    }
    // A unique number of spokes identifies each regional effect without colour.
    const int Spokes=WindType+3;
    for(int I=0;I<Spokes;++I){
        const double T=I*2.*UE_DOUBLE_PI/Spokes;
        for(int S:{-1,1})Quad(Point(T,151.,1),Point(T+.39*S,85.,1),
            Point(T+.39*S,65.,1),Point(T,119.,1));
        Quad(Point(T,57.,1),Point(T+.13,57.,1),Point(T+.13,22.,1),Point(T,22.,1));
    }
    Mesh.SetProcMeshSection(0,Section);
}
static FLinearColor Color(EWind Mode)
{
    switch(Mode){
        case EWind::Heat:return {2.29f,.747f,.143f};
        case EWind::Charge:return {1.41f,.535f,2.8f};
        case EWind::Frost:return {.451f,1.54f,2.532f};
        default:return {.062f,2.09f,1.36f};
    }
}
}

FLinearColor FStage::Hue(int Index)const
{
    if(Index<0||Index>=Sites.Num||Time<Run.Due[Index])return {.16f,.21f,.25f};
    if(Run.Last>=0&&Run.Last!=Index&&Time<=Run.Deadline)return {2.36f,1.61f,.36f};
    return RelayArt::Color(Wind(Sites.District));
}
const TCHAR* FStage::Reward()const
{
    switch(Wind(Sites.District)){
        case EWind::Heat:return TEXT("Power cooled");
        case EWind::Charge:return TEXT("Mana restored");
        case EWind::Frost:return TEXT("Shield raised");
        default:return TEXT("Dodge restored");
    }
}
void FStage::Start(AActor* Owner,const FSite& Layout)
{
    if(!IsValid(Owner)||!Owner->GetRootComponent()||Layout.Num<=0||Layout.Num>Pads)return;
    auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
    if(!Signal)return;
    Sites.District=Layout.District;
    Sites.Channels=Layout.Channels;
    BuildSea(Owner);
    for(int N=0;N<Layout.Num;++N){
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        auto* Ink=UMaterialInstanceDynamic::Create(Signal,Mesh);
        if(!Ink){Mesh->DestroyComponent();continue;}
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(false);
        Mesh->SetCullDistance(11400.f);
        Mesh->SetRelativeLocation(Layout.Pad[N]+FVector(0,0,6.));
        RelayArt::Disc(*Mesh,int(Wind(Layout.District)));
        Mesh->SetMaterial(0,Ink);
        Mesh->RegisterComponent();
        if(!Mesh->IsRegistered()){Mesh->DestroyComponent();continue;}
        const int I=Sites.Num;
        Sites.Add(Layout.Pad[N],Layout.Heading[N]);
        Dial[I]=Mesh;
        Light[I]=Ink;
    }
    Advance(0.f);
}
void FStage::Advance(float Dt)
{
    if(Sites.Num<1||!(Dt>=0&&Dt<4.f))return;
    Time+=Dt;
    if(Time<Next)return;
    Next=Time+1./30.;
    AdvanceSea();
    for(int I=0;I<Sites.Num;++I){
        auto* Disc=Dial[I].Get();
        auto* Glow=Light[I].Get();
        if(!Disc||!Glow)continue;
        const double Spin=Sites.Heading[I]+(I%2?-1.:1.)*Time*27.;
        Disc->SetRelativeRotation(FRotator(0,Spin,0));
        const bool Linked=Run.Last>=0&&Run.Last!=I&&Time<=Run.Deadline;
        const int State=Time<Run.Due[I]?0:Linked?2:1;
        if(State!=LastLight[I]){
            Glow->SetVectorParameterValue(TEXT("Color"),Hue(I));
            LastLight[I]=State;
        }
    }
}
void FStage::Touch(AField& F)
{
    if(!F.P||F.Dead||F.Clear||F.HP<=0||!F.Ready||F.Menu||F.Chart||F.Automation||
       F.Practice||F.Proof.Active||F.Wait>0||F.Trek.Choosing(F)||F.ConfirmQuit||F.Swarm.Resting(F))return;
    const auto Here=F.GetActorLocation();
    const auto* Motor=F.GetCharacterMovement();
    const bool Ground=Motor&&Motor->IsMovingOnGround()&&!F.Slip.Riding()&&!F.Slip.IsTethered();
    if(Ocean)EnterSea(F,Ground);
    const int I=Ground?Sites.At(Here):-1;
    // A jump or a pause on the spot does not give the same pad a second entry.
    if(I<0){
        if(Sites.At(FVector(Here.X,Here.Y,0))<0)Run.Enter(-1,Time,0.);
        return;
    }
    if(!Dial[I].IsValid()||!Light[I].IsValid())return;
    const auto Pass=Run.Enter(I,Time,F.GetVelocity().Size2D());
    if(Pass==EPass::None)return;
    const bool LinkMade=Pass==EPass::Pair;
    // Haste uses normal acceleration, footing, ADS speed and player steering.
    // It never overrides a dash impulse, changes jump height or steers a shot.
    F.Turbo=FMath::Max(F.Turbo,LinkMade?3.35f:2.4f);
    const auto Mode=Wind(Sites.District);
    const auto Hub=Sites.Pad[I]+FVector(0,0,10);
    const auto Color=RelayArt::Color(Mode);
    F.Flare(Hub,Color,245,.43f,1,1.94f,true);
    FluxWorldSound(F.GetWorld(),2416+int(Mode),Hub,.53f,2200.f);
    for(int J=0;J<10;++J){
        const auto Radial=FRotator(0,36.*J,0).Vector();
        const auto Drift=Radial*95.+FVector(0,0,85.+(J%3)*46.)+F.GetVelocity()*.28;
        F.Particle(Hub+Radial*217.,Drift,{1.45,1.45,5.5},.41f,Mode==EWind::Frost||Mode==EWind::Spray);
    }
    if(!LinkMade){
        if(!Explained&&F.ToastTime<=0){
            F.Message(TEXT("HASTE   /   Cross another gold ring in 14s to link"),13);
            Explained=true;
        }
        return;
    }
    switch(Mode){
        case EWind::Heat:F.HeroCD=FMath::Max(0.f,F.HeroCD-2.85f);break;
        case EWind::Charge:F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+23.f);break;
        case EWind::Frost:F.Shield=FMath::Max(F.Shield,F.P->MaxHP()*.17f);break;
        default:F.DashCD=0;break;
    }
    if(F.ToastTime<=0)F.Message(FString(TEXT("RELAY LINK   /   "))+Reward(),449);
    // Only nearby, visible combatants can be primed by the gust. The familiar
    // status system owns the damage and resistances on a subsequent weapon hit.
    int Shown=0;
    for(auto& B:F.Bots){
        if(B.HP<=0||B.Max<=0||B.Cloaked||B.StitchProtected||B.Moon.Active||B.Caravan.Kind||
           !IsValid(B.Actor)||FVector::DistSquared(B.Pos,Hub)>1230.*1230.)continue;
        const FVector Point=B.At(84);
        if(!F.Calling.Visible(F,Here,Point,B.Actor))continue;
        if(Mode==EWind::Frost)B.ChilledUntil=FMath::Max(B.ChilledUntil,F.Age+1.85f);
        else if(Mode==EWind::Spray)B.SoakedUntil=FMath::Max(B.SoakedUntil,F.Age+2.5f);
        else if(Mode==EWind::Charge)B.ArcUntil=FMath::Max(B.ArcUntil,F.Age+1.5f);
        else B.Marked=FMath::Max(B.Marked,1.7f);
        F.TraceLight(Hub,Point,Mode==EWind::Heat?0:1,3.f,.17f);
        F.Flare(Point,Color,111,.35f,0,1.36f);
        if(++Shown==5)break;
    }
}
}
