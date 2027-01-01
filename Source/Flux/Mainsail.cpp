#include "Mainsail.h"
#include "Field.h"
#include "ArmorShop.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Mainsail
{
static bool Enabled()
{
    static const bool Draw=FApp::CanEverRender()&&!FParse::Param(FCommandLine::Get(),TEXT("BareRig"))&&
       !FParse::Param(FCommandLine::Get(),TEXT("BasicRailArt"));
    return Draw;
}

void FView::Remove()
{
    if(auto* C=Drape.Get()){
        C->SetVisibility(false);
        C->DestroyComponent();
    }
    *this=FView{};
}

void FView::Park()
{
    Flow.Sleep();
    if(auto* C=Drape.Get())C->SetVisibility(false);
}

bool FView::AttachedTo(const AActor* Owner)const
{
    const auto* C=Drape.Get();
    if(!C)return Worn<0;
    return Owner&&C->GetOwner()==Owner&&C->IsRegistered()&&C->GetAttachParent()==Owner->GetRootComponent()&&
      !C->IsSimulatingPhysics()&&C->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
      (!Flexible||Textile.IsValid());
}

static void Drive(UMaterialInstanceDynamic& M,const FShape& V,FName LoadKey,FName VectorKey)
{
    M.SetVectorParameterValue(LoadKey,FLinearColor(float(V.Drag),float(V.Side),float(V.Rise),float(V.Twist)));
    M.SetVectorParameterValue(VectorKey,FLinearColor(float(V.X),float(V.Y),float(V.Wave),float(V.Curl)));
}

void FView::Tick(AField& F,AActor& Actor,const FTransform& Chest,const FVector& Run,
                 double Yaw,double Dt,double Crouch,bool Hidden)
{
    if(!Enabled()||!F.P)return;
    namespace A=FluxAttire;
    const auto& Gear=F.P->Attire;
    const int32 Item=Gear.At(A::Cloak);
    if(Item<0){
        if(Worn>=0)Remove();
        return;
    }
    if(Hidden){Park();return;}
    const int32 Dye=Gear.Paint(Item),Bars=Gear.Code(Item),Grade=Gear.Tier(Item);
    if(Worn!=Item||Dye!=Color||Bars!=Skills||Grade!=Tier||Mantle!=Gear.Mantle){
        Remove();
        Worn=Item;Color=Dye;Skills=Bars;Tier=Grade;Mantle=Gear.Mantle;
        auto* C=NewObject<UProceduralMeshComponent>(&Actor);
        C->SetupAttachment(Actor.GetRootComponent());
        C->ComponentTags.Add(FName(TEXT("FluxDrape")));
        C->SetMobility(EComponentMobility::Movable);
        C->SetGenerateOverlapEvents(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        if(!Assemble(*C,*F.P,Item,Mantle,Length,Flexible,Textile)){
            C->DestroyComponent();
            return;
        }
        C->SetCastShadow(true);
        C->SetBoundsScale(1.96f);
        C->RegisterComponent();
        Drape=C;
    }
    auto* C=Drape.Get();
    if(!C)return;
    C->SetVisibility(true);
    // Anchor the rigid clasp to the chest. It follows shoulder turns but not
    // a deep forward pitch that would bury the fabric in the operator.
    const FVector Yoke=Chest.TransformPosition(FVector(-15.7,0.,-3.5));
    const double Bearing=.64*Chest.Rotator().Yaw;
    const double Height=Fit(Yoke.Z,Length);
    C->SetRelativeTransform(FTransform(FRotator(0.,Bearing,0.),Yoke,FVector(.98,.92,Height)));
    auto* Material=Textile.Get();
    if(!Flexible||!Material)return;
    const auto& Art=F.Ward.Kit.Weave;
    const int32 Effect=A::Cape(Item);
    const double Phase=Unit((F.Age-Art.Started)/.73);
    const bool Live=Art.Moving&&Effect>=0&&Effect==Art.Color&&Art.Worn==Item&&Phase<1.;
    const double Flash=Live?std::sin(Phase*3.141592653589793):0.;
    const double Time=F.PadLink.Protection.Visible()?0.:Dt;
    static const bool Plain=FParse::Param(FCommandLine::Get(),TEXT("PlainCapeFlight"));
    const bool Animate=F.Tune[6]>.5f&&!Plain;
    Flow.Step(Time,Yaw+Bearing,Run.X,Run.Y,Run.Z,Crouch,Breeze(F.GetWorld()),Flash,Animate);
    static const FName Load(TEXT("LiveLoad")),Axis(TEXT("LiveBearing"));
    static const FName LastLoad(TEXT("PriorLoad")),LastAxis(TEXT("PriorBearing")),Burst(TEXT("Burst"));
    Drive(*Material,Flow.Now,Load,Axis);
    Drive(*Material,Flow.Before,LastLoad,LastAxis);
    auto Light=Live?CapeFlight::Gleam(Effect)*float(.34*Flash*F.OutputCab.Applied.Flash*.01):FLinearColor::Black;
    Light.A=Live?float(Phase):0.f;
    Material->SetVectorParameterValue(Burst,Light);
}
}
