#include "VectorRig.h"
#include "RivetAction.h"
#include "Field.h"
#include "Finish.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace VectorKinetics
{
static const TCHAR* const Keys[]={TEXT("recurve"),TEXT("rampart"),TEXT("dynamo"),TEXT("skipper")};
static const float AimZoom[]={31.f,21.f,28.f,24.f};
static const float DisplayRoll[]={37.f,14.f,20.f,39.f};
static_assert(UE_ARRAY_COUNT(Keys)==UE_ARRAY_COUNT(AimZoom) && UE_ARRAY_COUNT(Keys)==UE_ARRAY_COUNT(DisplayRoll));

static bool Exists(const TCHAR* Name)
{
    return FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("Models")/(FString(Name)+TEXT(".tri")));
}

static FTransform Around(const FVector& Pivot,double Degrees)
{
    const FQuat Spin=FRotator(0,0,Degrees).Quaternion();
    return FTransform(Spin,Pivot-Spin.RotateVector(Pivot));
}
static FTransform Drum(const FTransform& Base,float Aim,float T)
{
    // The slug indexes one chamber under the receiver. Unwind before the hand
    // closes around the box, then swing out and back on the operator-side pin.
    const float Index=FMath::SmoothStep(.24f,.85f,Aim)*
        (1-FMath::SmoothStep(0.f,.075f,T)+FMath::SmoothStep(.84f,.99f,T));
    const float Out=FMath::SmoothStep(.03f,.16f,T)*(1-FMath::SmoothStep(.21f,.38f,T));
    const float In=FMath::SmoothStep(.47f,.64f,T)*(1-FMath::SmoothStep(.68f,.78f,T));
    return Around(FVector(12,0,-8),36*Index)*Around(FVector(12,-8.5,-5.9),22*(Out+In))*Base;
}

static FVector Wheel(int32 Side) {return FVector(36,30*Side,3.5);}
static FTransform String(int32 Side,double Travel)
{
    // Only the power strands move. Two separate return cables are in the frame.
    // Solve the outer tangent from the sliding nock to the fixed cam axis.
    const FVector Nock(12.32-Travel,Side*3.7,1.11);
    const FVector Center=Wheel(Side);
    const FVector D=Nock-Center;
    constexpr double Radius=5.72;
    const double L2=D.X*D.X+D.Y*D.Y;
    const double Base=Radius*Radius/L2;
    const double Tangency=Side*Radius*FMath::Sqrt(L2-Radius*Radius)/L2;
    const FVector End=Center+FVector(Base*D.X+Tangency*D.Y,Base*D.Y-Tangency*D.X,0);
    const FVector Delta=End-Nock;
    return FTransform(Delta.Rotation().Quaternion(),Nock,FVector(Delta.Size()/32.,1.,1.));
}

static float Rack(float T)
{
    return FMath::Sin(PI*FMath::Clamp((T-.65f)*4.f,0.f,1.f));
}
static float Travel(int32 Id,float Draw,float Pump,float Charge,float Kick,float T)
{
    const float Reload=Rack(T);
    switch(Id)
    {
    case 26:return 6.f*FMath::Clamp(Draw,0.f,1.f);
    case 27:return 4.5f*FMath::Max(FMath::Clamp(Pump,0.f,1.f),Reload);
    case 28:return 5.f*FMath::Max3(.68f*Charge,Kick,Reload);
    case 29:return 3.f*FMath::Max(Kick,Reload);
    default:return 0;
    }
}
}

const TCHAR* FFluxVectorRig::Asset(int32 Id)
{
    return Handles(Id)?VectorKinetics::Keys[Id-26]:Enamel::Model(Id);
}
float FFluxVectorRig::Zoom(int32 Id,float LegacyZoom)
{
    return Handles(Id)?VectorKinetics::AimZoom[Id-26]:LegacyZoom;
}
void FFluxVectorRig::Preview(AField& F,int32 Id,int32 Finish,int32 Item)
{
    BenchTilt=Handles(Id)?VectorKinetics::DisplayRoll[Id-26]:12.f;
    if(AuroraBook::Handles(Id))
    {
        constexpr float Angle[]={32.f,19.f,23.f,21.f,29.f,20.f};
        BenchTilt=Angle[Id-AuroraBook::Fanlight];
    }
    if(Highwater::SharedRig(Id))
    {
        constexpr float Angle[]={22.f,19.f,28.f,26.f};
        BenchTilt=Angle[Highwater::Socket(Id)-AfterstormBook::Mainspring];
    }
    Receiver(F.DisplayGun.Get(),F.P.Get(),Id,Finish,Item);
}
// Same high-detail, one-piece receiver for the workshop and the shoulder
// camera. Do not borrow the live weapon or the menu's display component.
void FFluxVectorRig::Receiver(UProceduralMeshComponent* Mesh,const UFluxSave* Profile,int32 Id,int32 Finish,int32 Item)
{
    if(!Mesh)return;
    const FString Name(Asset(Id));
    const TCHAR* Prize=Profile?FAuroraRig::InstrumentPreview(*Profile,Item):nullptr;
    if(!Prize)Prize=FAuroraRig::Unique(Item);
    if(Prize)Load(Mesh,Prize,Finish);
    const bool Machined=!Prize&&FRivetAction::Machined(Id);
    if(Machined)Load(Mesh,Name+TEXT("_machined_preview"),Finish);
    if((!Prize&&!Machined)||!Mesh->GetNumSections())Load(Mesh,Name+TEXT("_preview"),Finish);
    if(!Mesh->GetNumSections())
    {
        // A partial art deployment should still show the correct receiver.
        Load(Mesh,Name+TEXT("_frame"),Finish);
    }
}

void FFluxVectorRig::Bind(AField& F,int32 Id,int32 Finish,UProceduralMeshComponent* Action)
{
    Bound=Handles(Id)?Id:INDEX_NONE;
    Drive=Action;
    Lamp.Reset();
    Digits.Reset();Shown=INDEX_NONE;
    Animated=SplitBolt=Loaded=false;
    HipOffset=FVector::ZeroVector;
    RollBias=Slide=0;
    LastGlow=-1;
    for(auto& Part:F.VectorParts)
    {
        Part->SetVisibility(false);
        Part->SetRelativeTransform(FTransform::Identity);
        if(Part->GetNumSections())Part->ClearAllMeshSections();
    }
    if(Bound==INDEX_NONE)return;
    auto Extra=[&](EExtra Slot,const TCHAR* Mesh)
    {
        UProceduralMeshComponent* Part=F.VectorParts[Slot].Get();
        auto* Emission=Load(Part,FString(Mesh),Finish);
        if(Slot==RotorLeft)Lamp=Emission;
        return Part->GetNumSections()>0;
    };
    Animated=Action && Action->GetNumSections() && F.Weapon->GetNumSections() && F.ReloadMag->GetNumSections();
    if(Bound==26 && Animated)
    {
        Animated=Extra(RotorLeft,TEXT("recurve_cam")) && Extra(CamRight,TEXT("recurve_cam"));
        if(Animated && VectorKinetics::Exists(TEXT("recurve_string")))
        {
            Extra(CableLeft,TEXT("recurve_string"));
            Extra(CableRight,TEXT("recurve_string"));
        }
        if(Animated && VectorKinetics::Exists(TEXT("recurve_carrier")) && VectorKinetics::Exists(TEXT("recurve_bolt"))
            && Extra(Chamber,TEXT("recurve_bolt")))
        {
            Load(Action,TEXT("recurve_carrier"),Finish);
            SplitBolt=Action->GetNumSections()>0;
            if(!SplitBolt)Load(Action,TEXT("recurve_action"),Finish);
        }
    }
    if(Bound==28 && Animated)Animated=Extra(RotorLeft,TEXT("dynamo_rotor"));
    if(Bound==29 && Animated)Animated=Extra(RotorLeft,TEXT("skipper_rotor"));
    if(!Animated)
    {
        // No half-built assembly and no duplicate magazine over the preview.
        UE_LOG(LogTemp,Warning,TEXT("Vector rig missing a required mesh for %s, using assembled preview"),Asset(Id));
        if(Action)Action->ClearAllMeshSections();
        F.ReloadMag->ClearAllMeshSections();
        Load(F.Weapon.Get(),FString(Asset(Id))+TEXT("_preview"),Finish);
        return;
    }
    F.ReloadMag->SetRelativeTransform(FTransform::Identity);
    Step(F,0);
    RestoreVisibility(F);
}

namespace
{
struct FFluxCounterFace {double X,Y,Z,Size;};
constexpr FFluxCounterFace CounterFaces[]={
    {-.03,-4.27,7.98,.73},{-8.09,-5.53,6.88,.88},
    {-6.88,4.76,7.66,.72},{-3.19,0,8.11,.64}
};
constexpr uint8 SegmentBits[10]={119,36,93,109,46,107,123,37,127,111};
struct FFluxDigitBatch
{
    TArray<FVector> Points,Normals;
    TArray<int32> Indices;
    void Quad(double X,double Y,double Z,double Width,double Height)
    {
        const int32 I=Points.Num();
        const double A=Width*.5,B=Height*.5;
        Points.Append({FVector(X,Y-A,Z-B),FVector(X,Y+A,Z-B),FVector(X,Y+A,Z+B),FVector(X,Y-A,Z+B)});
        for(int J=0;J<4;++J)Normals.Add(FVector(-1,0,0));
        Indices.Append({I,I+1,I+2,I,I+2,I+3});
    }
    void Apply(UProceduralMeshComponent& Panel,int32 Index) const
    {
        Panel.CreateMeshSection(Index,Points,Indices,Normals,{},{},{},false);
    }
};
}

// The four Blender displays carry sample numbers for the workbench. In play
// an inset glass layer masks the static legend and drives real seven-segment LEDs.
void FFluxVectorRig::Readout(AField& F)
{
    if(!Animated || !Handles(Bound))return;
    const int32 Value=FMath::Clamp(F.Ammo,0,999);
    if(Shown==Value)return;
    auto& Panel=*F.VectorParts[Counter].Get();
    const auto& Face=CounterFaces[Bound-26];
    const bool First=Shown==INDEX_NONE;
    if(First)
    {
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
        if(!Base)return;
        auto* Glass=UMaterialInstanceDynamic::Create(Base,&Panel);
        auto* Display=UMaterialInstanceDynamic::Create(Base,&Panel);
        if(!Glass || !Display)return;
        Glass->SetVectorParameterValue(TEXT("Color"),FLinearColor(.002f,.005f,.011f,1));
        FFluxDigitBatch Mask;
        Mask.Quad(Face.X-.414,Face.Y,Face.Z,Face.Size*2.63,Face.Size*2.35);
        Mask.Apply(Panel,0);
        Panel.SetMaterial(0,Glass);
        Panel.SetMaterial(1,Display);
        Digits=Display;
    }
    const int32 Width=Value<100?2:3;
    const double Scale=Width==2?Face.Size:.682*Face.Size;
    FFluxDigitBatch Lit;
    for(int32 J=0;J<Width;++J)
    {
        const int32 FromRight=Width-J-1;
        const int32 Digit=(Value/(FromRight==0?1:FromRight==1?10:100))%10;
        const double Mid=Face.Y+(J-(Width-1)*.5)*1.27*Scale;
        for(int32 K=0;K<7;++K)
        {
            if(!(SegmentBits[Digit]&(1<<K)))continue;
            const bool Flat=K%3==0;
            const double Side=Flat?0:K%3==1?-.46:.46;
            const double Height=Flat?1.-K/3.:(K<3?.5:-.5);
            Lit.Quad(Face.X-.49,Mid+Side*Scale,Face.Z+Height*Scale,
                     Scale*(Flat?.85:.18),Scale*(Flat?.18:.79));
        }
    }
    Lit.Apply(Panel,1);
    if(Digits.IsValid())
    {
        const FLinearColor Color=Value<=2?FLinearColor(2.65f,.145f,.034f,1):
            (Bound==27?FLinearColor(1.9f,.68f,.14f,1):FLinearColor(.13f,1.7f,2.1f,1));
        Digits->SetVectorParameterValue(TEXT("Color"),Color);
    }
    Shown=Value;
    Panel.SetVisibility(F.Weapon->IsVisible());
}

void FFluxVectorRig::RestoreVisibility(AField& F) const
{
    const bool Show=Animated && F.Weapon->IsVisible();
    for(int32 I=0;I<F.VectorParts.Num();++I)
    {
        auto* Part=F.VectorParts[I].Get();
        Part->SetVisibility(Show && Part->GetNumSections()>0 && (I!=Chamber || (SplitBolt && Loaded)));
    }
}

void FFluxVectorRig::Glow(float Level)
{
    // The material belongs to the moving pack, never the inventory or a glove.
    // Quantization avoids dirtying a stationary material at idle.
    Level=FMath::RoundToInt(Level*24.f)/24.f;
    if(Level==LastGlow || !Lamp.IsValid())return;
    LastGlow=Level;
    const FLinearColor Plasma=FLinearColor::FromSRGBColor(FColor(71,234,255));
    Lamp->SetVectorParameterValue(TEXT("Color"),Plasma*Level);
}

void FFluxVectorRig::Step(AField& F,float ReloadT)
{
    auto* Action=Drive.Get();
    if(!Animated || !Action)return;
    const float Aim=FMath::Clamp(F.Aim,0.f,1.f);
    const float Bow=FMath::Clamp(float(F.Vector.Draw),0.f,1.f);
    const float Pump=FMath::Clamp(float(F.Vector.Pump),0.f,1.f);
    const float Charge=FMath::Clamp(float(F.Vector.Charge),0.f,1.f);
    const float Phase=FMath::Fmod(float(F.Vector.Roll),360.f);
    const float Kick=F.Swap>0?0.f:FMath::Clamp(F.Kick,0.f,1.f);
    const float Hip=(1-Aim)*(1-FMath::SmoothStep(0.f,.16f,ReloadT)*(1-FMath::SmoothStep(.7f,1.f,ReloadT)));
    Slide=VectorKinetics::Travel(Bound,Bow,Pump,Charge,Kick,ReloadT);
    Action->SetRelativeLocation(FVector(-Slide,0,0));
    switch(Bound)
    {
    case 26:
    {
        HipOffset=FVector(2,-2.15,-1.1)*Hip;
        RollBias=Hip*(1.3f*Bow-.65f);
        for(int32 I=0;I<2;++I)
        {
            const int32 Side=I?1:-1;
            const FQuat Spin=FRotator(0,58.f*Side*Bow,0).Quaternion();
            F.VectorParts[RotorLeft+I]->SetRelativeTransform(
                FTransform(Spin,VectorKinetics::Wheel(Side),FVector(1,Side,1)));
            F.VectorParts[CableLeft+I]->SetRelativeTransform(VectorKinetics::String(Side,Slide));
        }
        if(SplitBolt)
        {
            const bool HasBolt=Bow>.075f && (F.Ammo>0 || ReloadT>.74f);
            F.VectorParts[Chamber]->SetRelativeLocation(FVector(40-Slide,0,2.5));
            if(Loaded!=HasBolt)
            {
                Loaded=HasBolt;
                F.VectorParts[Chamber]->SetVisibility(Loaded && F.Weapon->IsVisible());
            }
        }
        break;
    }
    case 27:
    {
        HipOffset=FVector(-.91*Pump,0,-.53*Pump)*Hip;
        RollBias=Hip*2.3f*Pump;
        // Field just assigned its normal drop transform. Compose once before
        // the support hand samples the live magazine socket this frame.
        const FTransform Base=F.ReloadMag->GetRelativeTransform();
        F.ReloadMag->SetRelativeTransform(VectorKinetics::Drum(Base,Aim,ReloadT));
        break;
    }
    case 28:
    {
        const float Oscillation=FMath::Sin(FMath::DegreesToRadians(Phase)*3.f);
        HipOffset=FVector(-Charge*1.27,-Charge*.73,Charge*.15*Oscillation)*Hip;
        RollBias=Hip*Charge*(-1.5f+.27f*Oscillation);
        F.VectorParts[RotorLeft]->SetRelativeLocationAndRotation(FVector(46,0,2.5),FRotator(0,0,Phase));
        Glow(1.2f+Charge*Charge*(4.f+.48f*Oscillation)+.74f*Kick);
        break;
    }
    case 29:
        HipOffset=FVector(1.2,-1.3,-.7)*Hip;
        RollBias=Hip*(-2.1f+2.9f*Kick);
        F.VectorParts[RotorLeft]->SetRelativeLocationAndRotation(FVector(38,0,2.5),FRotator(0,Phase,0));
        Glow(2.f+Kick*2.7f);
        break;
    default: break;
    }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxVectorMachineTest,"Flux.Vector.Machines",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxVectorMachineTest::RunTest(const FString& Parameters)
{
    using namespace VectorKinetics;
    TestFalse(TEXT("Existing families retain their original action"),FFluxVectorRig::Handles(25));
    TestFalse(TEXT("Future slots cannot overrun component table"),FFluxVectorRig::Handles(30));
    TestEqual(TEXT("Draw retracts the nock"),Travel(26,1,0,0,0,0),6.f);
    TestEqual(TEXT("Pump tracks the support wrist"),Travel(27,0,1,0,0,0),4.5f);
    TestEqual(TEXT("Sled keeps room for recoil"),Travel(28,0,0,1,0,0),3.4f);
    TestEqual(TEXT("Disc pusher kick"),Travel(29,0,0,0,1,0),3.f);
    const FVector Hub(12,0,-8), Pivot(12,-8.5,-5.9);
    TestTrue(TEXT("Index rotates in place"),
        Drum(FTransform::Identity,1,0).TransformPosition(Hub).Equals(Hub,.0001));
    TestTrue(TEXT("Hinge remains fixed during removal"),
        Drum(FTransform::Identity,0,.18f).TransformPosition(Pivot).Equals(Pivot,.0001));
    TestTrue(TEXT("Held ADS returns to same pocket"),
        Drum(FTransform::Identity,1,1).Equals(Drum(FTransform::Identity,1,0),.0001));
    for(int32 I=0; I<=100; ++I)
    {
        const double TravelCm=6.*I/100.;
        for(int32 Side : {-1,1})
        {
            const FTransform Cable=VectorKinetics::String(Side,TravelCm);
            const FVector Span=Cable.TransformVector(FVector(32,0,0));
            const FVector Contact=Cable.TransformPosition(FVector(32,0,0));
            const FVector Radius=Contact-Wheel(Side);
            if(!FMath::IsNearlyEqual(Radius.Size(),5.72,.0001) ||
               FMath::Abs(FVector::DotProduct(Span,Radius))>.001 ||
               !Cable.GetLocation().Equals(FVector(12.32-TravelCm,Side*3.7,1.11),.0001))
            {
                AddError(FString::Printf(TEXT("Cable missed cam at %d percent, side %d"),I,Side));
                return false;
            }
        }
    }
    return true;
}
#endif
