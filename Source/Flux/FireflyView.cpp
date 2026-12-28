#include "FireflyView.h"
#include "FireflyMotion.h"
#include "CrewRules.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace FireflyView
{
namespace Motion=FireflyMotion;
struct FLamp
{
    TWeakObjectPtr<UMaterialInstanceDynamic> Material;
    int32 Index=0;
    FLinearColor Dye;
    FLinearColor Previous=FLinearColor::Transparent;
};
struct FRig
{
    TWeakObjectPtr<AField> Owner;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Parts;
    TArray<FLamp> Lamps;
    int32 Hero=INDEX_NONE;
    int32 Score=0;
    float LastHit=-1;
};

void Release(TSharedPtr<FRig>& Rig)
{
    if(!Rig)return;
    for(auto& Ref:Rig->Parts)if(auto* C=Ref.Get())C->DestroyComponent();
    Rig.Reset();
}

static FString CharmName(bool Scout,int32 Index)
{
    // The loader's beacon family supports both lacquer and signal sections.
    const char* Name=Scout?Motion::FoxNames[Index]:Motion::BellNames[Index];
    return FString(Scout?TEXT("beacon_foxfire_"):TEXT("beacon_peal_"))+UTF8_TO_TCHAR(Name);
}
static FLinearColor Violet(){return FLinearColor::FromSRGBColor(FColor(178,139,255));}
static FLinearColor Gold(){return FLinearColor::FromSRGBColor(FColor(241,188,88));}
bool Bind(AField& F,TSharedPtr<FRig>& Rig,int32 Hero)
{
    Release(Rig);
    const bool Scout=Hero==Crew::Rill;
    if((!Scout&&Hero!=Crew::Orris)||!F.GetWorld())return false;
    Rig=MakeShared<FRig>();
    Rig->Owner=&F;
    Rig->Hero=Hero;
    const int32 Count=Scout?Motion::FoxCount:Motion::BellCount;
    Rig->Parts.Reserve(Count);
    for(int32 I=0;I<Count;++I)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
        Rig->Parts.Emplace(Part);
        Part->SetAbsolute(true,true,true);
        Part->SetCanEverAffectNavigation(false);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(Scout);
        Part->SetVisibility(false);
        FluxLoadMesh(Part,CharmName(Scout,I));
        if(!Part->GetNumSections()){Release(Rig);return false;}
        // Shape reserves R=255 in this family for a signal section, initially
        // multiplied by four. Remap the violet marker here, before first draw.
        for(int32 K=0;K<Part->GetNumMaterials();++K)
        {
            auto* Dye=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(K));
            if(!Dye)continue;
            const FLinearColor Color=Dye->K2_GetVectorParameterValue(TEXT("Color"));
            if(Color.R<3.95f)continue;
            const FLinearColor Base=Scout?FLinearColor(Color.R*.25f,Color.G*.25f,Color.B*.25f,1.f):
                                     Color.B>2.f?Violet():Gold();
            Rig->Lamps.Add(FLamp{Dye,I,Base});
        }
        Part->RegisterComponent();
    }
    return true;
}

static void Hide(FRig& Rig)
{
    for(auto& Part:Rig.Parts)if(auto* C=Part.Get();C&&C->IsVisible())C->SetVisibility(false);
}
static void Place(FRig& Rig,const Motion::Joint* Joints,FVector Center,FQuat Frame,float Fade,bool Open,double Scale=1.)
{
    const AField* F=Rig.Owner.Get();
    if(!F||Fade<.015f){Hide(Rig);return;}
    const bool Scout=Rig.Hero==Crew::Rill;
    const float Flash=FMath::Clamp(F->OutputCab.Applied.Flash*.01f,0.f,1.f);
    const double Size=Scale*(F->Tune[6]>.5f?.22+.78*Motion::Smooth(Fade):1.);
    for(int32 I=0;I<Rig.Parts.Num();++I)
    {
        auto* C=Rig.Parts[I].Get();
        if(!C)continue;
        const auto& J=Joints[I];
        const FRotator Angles(FMath::RadiansToDegrees(-J.Ry),FMath::RadiansToDegrees(J.Rz),FMath::RadiansToDegrees(-J.Rx));
        const FVector P=Center+Frame.RotateVector(FVector(J.At.X,J.At.Y,J.At.Z)*Size);
        C->SetWorldTransform(FTransform(Frame*Angles.Quaternion(),P,FVector(Size*J.Scale)));
        if(!C->IsVisible())C->SetVisibility(true);
    }
    for(auto& Lamp:Rig.Lamps)
    {
        auto* M=Lamp.Material.Get();
        if(!M)continue;
        FLinearColor Dye=Lamp.Dye;
        if(!Scout)
        {
            if(Lamp.Index>=Motion::Chimes)Dye=Rig.Score>Lamp.Index-Motion::Chimes?Gold():Violet();
            if(Lamp.Index==Motion::Ripple)Dye=Open?Gold():Violet();
        }
        const float Peak=Scout?2.05f:1.62f;
        const float Gain=FMath::Lerp(.70f,Peak*float(Joints[Lamp.Index].Light),Flash)*Fade;
        FLinearColor Next=Dye*Gain;
        Next.A=1.f;
        if(!Lamp.Previous.Equals(Next,.008f))
        {
            M->SetVectorParameterValue(TEXT("Color"),Next);
            Lamp.Previous=Next;
        }
    }
}

void Fox(FRig& Rig,FVector Feet,float Facing,float Stride,float Speed,float Glow,float Fade,float Seconds)
{
    const AField* F=Rig.Owner.Get();
    if(!F||Rig.Hero!=Crew::Rill)return;
    Motion::Joint Parts[Motion::FoxCount];
    Motion::RunFox(Parts,Stride,Speed,Glow,Seconds,F->Tune[6]>.5f);
    Place(Rig,Parts,Feet,FRotator(0,Facing,0).Quaternion(),Fade,false);
}
void Peal(FRig& Rig,FVector At,FRotator Look,float Progress,bool Open,int32 Notes,float Fade,float Seconds,double Lens)
{
    const AField* F=Rig.Owner.Get();
    if(!F||Rig.Hero!=Crew::Orris)return;
    if(Notes>Rig.Score)Rig.LastHit=Seconds;
    Rig.Score=FMath::Clamp(Notes,0,6);
    const FQuat Frame=Look.Quaternion();
    // Keep the entire instrument on the near side of cover, including the
    // swept volume of the outside chimes. The HUD continues to give timing.
    if(!F->Eye||!F->GetWorld()||F->GetWorld()->SweepTestByChannel(
        F->Eye->GetComponentLocation(),At,Frame,ECC_Visibility,FCollisionShape::MakeBox(FVector(7.5,11,14)*Lens),
        FCollisionQueryParams(NAME_None,false,F)))
    {
        Hide(Rig);
        return;
    }
    Motion::Joint Parts[Motion::BellCount];
    Motion::StrikeBell(Parts,Progress,Open,Rig.Score,Seconds,Rig.LastHit,F->Tune[6]>.5f);
    Place(Rig,Parts,At,Frame,Fade,Open,Lens);
}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "FluxShapeData.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireflyCharmsTest,"Flux.Firefly.Charms.PartsAndMotion",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FFireflyCharmsTest::RunTest(const FString&)
{
    namespace M=FireflyMotion;
    for(const bool Scout:{false,true})
    {
        for(int32 I=0;I<(Scout?M::FoxCount:M::BellCount);++I)
        {
            const FString Name=FireflyView::CharmName(Scout,I);
            const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/(Name+TEXT(".tri"));
            FString Data;
            FluxShapeData::FParts Sections;
            if(!TestTrue(*Name,FFileHelper::LoadFileToString(Data,*Path)&&
                FluxShapeData::Read(Data.GetCharArray().GetData(),Data.Len(),Sections)&&Sections.Num()>0))return false;
        }
    }
    M::Joint Dog[M::FoxCount],Bell[M::BellCount];
    for(int32 K=0;K<=144;++K)
    {
        M::RunFox(Dog,K,710,.84,1.,true);
        for(int32 Leg=0;Leg<4;++Leg)
        {
            const double Z=Dog[M::Limbs+Leg*3+2].At.Z;
            if(!TestTrue(TEXT("Ankle travel"),Z>4.99&&Z<17.01))return false;
        }
    }
    M::StrikeBell(Bell,.5,true,4,.9,.8,false);
    TestTrue(TEXT("Four collected chimes remain distinct in quiet mode"),
        Bell[M::Chimes+3].Scale>Bell[M::Chimes+4].Scale&&Bell[M::Cup].Rx==0);
    return true;
}
#endif
