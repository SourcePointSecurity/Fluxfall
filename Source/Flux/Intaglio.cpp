#include "Intaglio.h"
#include "Field.h"
#include "PrismHardware.h"
#include "SilverLayer.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace Intaglio
{
struct FVertex { int16 X,Z; uint8 Next; };
struct FPlate { uint8 A,B,C; };
struct FStamp
{
    const FVertex* Edge;
    const FPlate* Face;
    int32 Count,Faces,Radius;
};
#include "IntaglioData.inl"
static_assert(UE_ARRAY_COUNT(Models)==62);

struct FFinishes
{
    TStrongObjectPtr<UMaterialInterface> Body,Dial;
    FFinishes()
    {
        Body.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Intaglio.M_Intaglio"),nullptr,LOAD_NoWarn|LOAD_Quiet));
        Dial.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_AssayDial.M_AssayDial"),nullptr,LOAD_NoWarn|LOAD_Quiet));
        if(!Body.IsValid()||!Dial.IsValid())
            UE_LOG(LogTemp,Display,TEXT("Intaglio unavailable, using floating loot labels"));
    }
};
static const FFinishes& Surface()
{
    static const FFinishes Finish;
    return Finish;
}

// The plate and its bevel are built only on receiver changes. Each stamped
// casting has an independent edge loop for each hole, island and cutout.
static void Mint(UProceduralMeshComponent& M,const FStamp& Die)
{
    TArray<FVector> Pos,Normal;
    TArray<int32> Index;
    TArray<FVector2D> UV,Polish;
    Pos.Reserve(Die.Count*4); Normal.Reserve(Die.Count*4);
    UV.Reserve(Die.Count*4); Polish.Reserve(Die.Count*4);
    Index.Reserve((Die.Count*6+Die.Faces*2)*3);
    auto Point=[&](double X,double Y,double Z,const FVector& N,double Edge)
    {
        Pos.Emplace(X,Y,Z);Normal.Add(N);
        UV.Emplace(X,Z);Polish.Emplace(Edge,double(&Die-Models)+.25);
    };
    auto Tri=[&](int32 A,int32 B,int32 C){Index.Add(A);Index.Add(B);Index.Add(C);};
    const double R=Die.Radius/640.;
    const int32 N=Die.Count;
    for(int32 Layer=0;Layer<4;++Layer)
    {
        const bool Side=Layer==1||Layer==2;
        const double Sign=Layer<2?-1.:1.;
        const double Width=Side?1.:.98;
        for(int32 J=0;J<N;++J)
        {
            const auto A=Die.Edge[J],B=Die.Edge[A.Next];
            const FVector Norm=Side?FVector(double(B.Z-A.Z),0.,double(A.X-B.X)).GetSafeNormal():FVector(0.,Sign,0.);
            Point(A.X*(Width/640.),Sign*(Side?R*.68:R),A.Z*(Width/640.),Norm,Side?1.:.02);
            if(Layer>0)
            {
                const int32 A0=(Layer-1)*N+J,B0=(Layer-1)*N+A.Next;
                Tri(A0,A0+N,B0);
                Tri(A0+N,B0+N,B0);
            }
        }
    }
    for(int32 J=0;J<Die.Faces;++J)
    {
        const auto Face=Die.Face[J];
        Tri(Face.A,Face.B,Face.C);
        Tri(Face.A+3*N,Face.C+3*N,Face.B+3*N);
    }
    M.CreateMeshSection(0,Pos,Index,Normal,UV,Polish,{},{},{},{},false);
    // The rotating dial physically sits underneath the impression. Depth
    // tests in both materials prevent highlight leakage through the world.
    // Tilt the plane toward eye height. A horizontal disc collapses into a
    // subpixel line on level ground when the reward is near the horizon.
    Pos={{-.48,-.43,-.145},{-.48,.43,-.545},{.48,.43,-.545},{.48,-.43,-.145}};
    UV={{0,0},{0,1},{1,1},{1,0}}; Index={0,1,2,0,2,3};
    M.CreateMeshSection(1,Pos,Index,{},UV,{},{},{},{},{},false);
}

static float Smooth(float X)
{
    const float T=FMath::Clamp(X,0.f,1.f);
    return T*T*(3.f-2.f*T);
}
}

bool FIntaglio::Enabled()
{
    static const bool Plain=FParse::Param(FCommandLine::Get(),TEXT("SimpleDrops"));
    return !Plain&&FluxSilver::Enabled();
}
void FIntaglio::Warm()
{
    if(Enabled())Intaglio::Surface();
}
bool FIntaglio::Print(AField& F,FVector At,int32 Id,float Minimum)
{
    if(!F.P||Id<0||Id>=F.P->GunCount()||At.ContainsNaN())return false;
    const int32 Tier=F.P->Rarity(Id);
    auto& Trails=F.Trails;
    if(Trails.Num()>=Limit)
    {
        // A saturated burst may evict a lower-rarity label, never a reward.
        int32 Lowest=0;
        for(int32 I=1;I<Trails.Num();++I)
            if(Trails[I].Tier<Trails[Lowest].Tier||
              (Trails[I].Tier==Trails[Lowest].Tier&&Trails[I].Life<Trails[Lowest].Life))Lowest=I;
        if(Tier<=Trails[Lowest].Tier)return false;
        Trails.RemoveAtSwap(Lowest);
    }
    const float Span=FMath::Max(Minimum,1.48f+.15f*FMath::Min(Tier,8));
    int32 Stack=0;
    for(const auto& Other:Trails)if(FVector::DistSquared(At,Other.Origin)<175.*175.)++Stack;
    if(++Next==0)++Next;
    const int32 Receiver=PrismHardware::Resolve(F.P->Gun(Id).Model);
    Trails.Add({At,Span,F.P->LootColor(Id),Id,Span,Tier,Receiver,Next,At,
                Stack==0?0:(Stack%2==0?-1:1)*(1+((Stack-1)/2)%2),false});
    return true;
}
void FIntaglio::FSlot::Hide()
{
    if(auto* M=Shape.Get())M->SetVisibility(false);
    Serial=0;
}
bool FIntaglio::FSlot::Show(AField& F,const FReceipt& Ticket,float Gain)
{
    if(Ticket.Receiver<0||Ticket.Receiver>=int32(UE_ARRAY_COUNT(Intaglio::Models)))return false;
    auto* M=Shape.Get();
    if(!M)
    {
        const auto& Assets=Intaglio::Surface();
        if(!Assets.Body.IsValid()||!Assets.Dial.IsValid())return false;
        M=NewObject<UProceduralMeshComponent>(&F);
        M->SetAbsolute(true,true,true);
        M->SetMobility(EComponentMobility::Movable);
        M->SetCastShadow(false);
        M->SetReceivesDecals(false);
        M->SetCanEverAffectNavigation(false);
        M->SetGenerateOverlapEvents(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetVisibility(false);
        auto* Surface=UMaterialInstanceDynamic::Create(Assets.Body.Get(),M);
        auto* Orbit=UMaterialInstanceDynamic::Create(Assets.Dial.Get(),M);
        M->SetMaterial(0,Surface);M->SetMaterial(1,Orbit);
        M->RegisterComponent();Shape=M;Enamel=Surface;Dial=Orbit;
        Receiver=INDEX_NONE;
    }
    if(!Enamel.IsValid()||!Dial.IsValid())return false;
    if(Receiver!=Ticket.Receiver)
    {
        Intaglio::Mint(*M,Intaglio::Models[Ticket.Receiver]);
        Receiver=Ticket.Receiver;
    }
    if(Serial!=Ticket.Serial)
    {
        Serial=Ticket.Serial;
        Enamel->SetVectorParameterValue(TEXT("AlloyTint"),Ticket.Tint);
        Dial->SetVectorParameterValue(TEXT("AlloyTint"),Ticket.Tint);
    }
    const float T=1.f-Ticket.Life/Ticket.Span;
    const FLinearColor Span(T,Gain,float(Ticket.Tier),1.f);
    Enamel->SetVectorParameterValue(TEXT("Progress"),Span);
    Dial->SetVectorParameterValue(TEXT("Progress"),Span);
    const FVector Delta=Ticket.Location-F.Eye->GetComponentLocation();
    const float Scale=Intaglio::Smooth(T*7.5f)*Intaglio::Smooth((1.f-T)*5.5f);
    const double Width=FMath::Clamp(Delta.Size()*.161,33.,106.)*(.05+.95*Scale);
    const double Turn=Gain*FMath::Sin(T*5.8-.54);
    FRotator R=Delta.Rotation();
    R.Yaw+=90.+Turn*22.;
    R.Roll=FMath::Clamp(Delta.Rotation().Pitch,-38.,19.);
    R.Pitch=5.+Turn*5.;
    M->SetWorldTransform(FTransform(R,Ticket.Location,FVector(Width)));
    M->SetVisibility(true);
    return true;
}
void FIntaglio::Refresh(AField& F)
{
    if(!F.Trails.Num())
    {
        for(auto& Slot:Slots)if(Slot.Serial)Slot.Hide();
        return;
    }
    const bool Draw=Enabled()&&F.Ready&&F.P&&F.Eye&&!F.Menu&&!F.Dead&&!F.Clear&&F.StyleView<0&&F.Aim<.18f;
    const float Gain=FluxOutput::Lamp(F.OutputCab.Applied.Flash);
    const FVector Eye=F.Eye?F.Eye->GetComponentLocation():FVector::ZeroVector;
    const FVector Right=F.Eye?F.Eye->GetRightVector():FVector::RightVector;
    const FVector Forward=F.Eye?F.Eye->GetForwardVector():FVector::ForwardVector;
    TArray<FReceipt*,TInlineAllocator<Limit>> Order;
    for(auto& Trail:F.Trails)
    {
        Trail.Shown=false;
        const float Age=1.f-Trail.Life/Trail.Span;
        const float Lift=31.f+23.f*Intaglio::Smooth(Age*4.f)+6.f*Gain*FMath::Sin(Age*6.28f);
        Trail.Location=Trail.Origin+FVector(0.,0.,Lift)+Right*(Trail.Lane*114.);
        // Keep a firing lane around the reticle. Smoothly lift nearby
        // impressions over it without changing the actual world drop.
        const FVector Relative=Trail.Location-Eye;
        const double Depth=FVector::DotProduct(Relative,Forward);
        if(Draw&&Depth>190.)
        {
            const FVector Up=F.Eye->GetUpVector();
            const float Side=FMath::Abs(FVector::DotProduct(Relative,Right))/Depth;
            const float Above=FVector::DotProduct(Relative,Up)/Depth;
            const float Need=(1.f-Intaglio::Smooth((Side-.07f)/.102f))*
                       (1.f-Intaglio::Smooth((FMath::Abs(Above)-.052f)/.093f));
            Trail.Location+=Up*(Need*FMath::Max(.0f,.108f-Above)*FMath::Min(Depth,980.));
        }
        const FVector V=Trail.Location-Eye;
        if(!Draw||Trail.Life<=0||V.SizeSquared()<192.*192.||V.SizeSquared()>4600.*4600.||
           FVector::DotProduct(V.GetSafeNormal(),Forward)<.34)continue;
        Order.Add(&Trail);
    }
    Order.Sort([](const FReceipt& A,const FReceipt& B)
    {
        return A.Tier==B.Tier?A.Serial>B.Serial:A.Tier>B.Tier;
    });
    if(Order.Num()>Pool)Order.SetNum(Pool,EAllowShrinking::No);
    for(auto& Slot:Slots)
        if(Slot.Serial&&!Order.ContainsByPredicate([&](const FReceipt* Item){return Item->Serial==Slot.Serial;}))
            Slot.Hide();
    for(auto* Ticket:Order)
    {
        FSlot* Free=nullptr;
        for(auto& Slot:Slots)
        {
            if(Slot.Serial==Ticket->Serial){Free=&Slot;break;}
            if(!Free&&!Slot.Serial)Free=&Slot;
        }
        if(Free)Ticket->Shown=Free->Show(F,*Ticket,Gain);
    }
}
void FIntaglio::Reset()
{
    for(auto& Slot:Slots)
    {
        if(auto* Shape=Slot.Shape.Get())Shape->DestroyComponent();
        Slot=FSlot{};
    }
}
