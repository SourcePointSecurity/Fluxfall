#include "BrandCharm.h"
#include "Carillon.h"
#include "Field.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace WeatherTally
{
static void Shine(UMaterialInstanceDynamic* M,FLinearColor Color)
{
    Color.A=1;
    if(M)M->SetVectorParameterValue(TEXT("Color"),Color);
}
static void Move(UProceduralMeshComponent& Mesh,const FTransform& Local)
{
    if(!Mesh.GetRelativeTransform().Equals(Local,1.e-5))Mesh.SetRelativeTransform(Local);
    if(Mesh.bHiddenInGame)Mesh.SetHiddenInGame(false);
    if(!Mesh.IsVisible())Mesh.SetVisibility(true);
}
}

void FBrandCharm::Hide()
{
    for(auto& Ref:Part)
        if(auto* C=Ref.Get())
        {
            // Returning from the workbench can restore component visibility
            // recursively. A stale trophy should stay hidden even then.
            if(!C->bHiddenInGame)C->SetHiddenInGame(true);
            if(C->IsVisible())C->SetVisibility(false);
        }
    Swing={};PoseNow={};Rank=0;
}
void FBrandCharm::Fit(AField& F,int32 Next)
{
    static constexpr const TCHAR* Names[2][5]={
        {TEXT("beacon_tally_arm"),TEXT("beacon_tally_hinge"),TEXT("beacon_tally_kiln"),
         TEXT("beacon_tally_kiln_l"),TEXT("beacon_tally_kiln_r")},
        {TEXT("beacon_tally_arm"),TEXT("beacon_tally_hinge"),TEXT("beacon_tally_storm"),
         TEXT("beacon_tally_storm_l"),TEXT("beacon_tally_storm_r")}
    };
    Hide();Kind=Next;Complete=true;Lit=-1;
    for(int32 I=0;I<5;++I)
    {
        auto* C=Part[I].Get();
        if(!C)
        {
            C=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
            C->SetupAttachment(F.Weapon.Get());
            C->SetMobility(EComponentMobility::Movable);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetCanEverAffectNavigation(false);
            C->SetGenerateOverlapEvents(false);
            C->SetCastShadow(false);
            C->SetReceivesDecals(false);
            C->SetVisibility(false);C->SetHiddenInGame(true);
            if(!FParse::Param(FCommandLine::Get(),TEXT("ClassicDepth")))
                C->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
            C->RegisterComponent();
            Part[I]=C;
        }
        if(I>=2||C->GetNumSections()==0)
        {
            // Preserve source swatches for miniature enamel. This loader
            // accepts beacon_ names and tracks their red-channel emitter.
            auto* Signal=Carillon::Load(C,Names[Kind-1][I]);
            if(I>=2)Lamp[I-2]=Signal;
            if(I==0)
            {
                for(auto& Ref:Band)Ref.Reset();
                for(int32 J=0;J<C->GetNumSections();++J)
                {
                    auto* M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(J));
                    if(!M)continue;
                    const FLinearColor Key=M->K2_GetVectorParameterValue(TEXT("Color"));
                    if(Key.R>3.95f)Band[Key.G<.25f?0:Key.G<2.f?1:2]=M;
                }
            }
        }
        Complete&=C->GetNumSections()>0&&C->GetAttachParent()==F.Weapon.Get();
    }
    for(int32 J=0;J<3;++J)Complete&=Lamp[J].IsValid()&&Band[J].IsValid();
}
void FBrandCharm::Pose(AField& F,float Dt)
{
    using namespace WeatherTally;
    const auto& Brands=F.Brands;
    const int32 K=Brands.Meter.Kind;
    if(!K&&!Kind)return;
    const int32 R=Bands(K,Brands.Meter.Tier);
    const int32 Seat=F.Hardware.Receiver;
    const bool Side=F.Hardware.Modules[1].Part!=0;
    const bool Core=CaravanLaw::Signature(F.Patterns.Arsenal.Rig.Type);
    const FFoot* Base=Foot(Seat,Side,Core);
    if(!R||!Base||!F.Weapon||!F.Weapon->IsVisible()||F.Weapon->bHiddenInGame||F.StyleView>=0||
       !F.Weapon->GetNumSections()||!Brands.Live(F)||FBossBrands::Worn(*F.P,Brands.Equipped)!=K)
    {
        Suspend();
        return;
    }
    if(Kind!=K)Fit(F,K);
    if(!Complete){Suspend();return;}
    const int32 Layout=State(Side,Core);
    const bool NewRun=Epoch!=Brands.Epoch||WeaponId!=Brands.Equipped||
        Layout!=Configuration||Seat!=Receiver;
    if(NewRun)
    {
        Swing={};Epoch=Brands.Epoch;WeaponId=Brands.Equipped;
        Receiver=Seat;Configuration=Layout;
    }
    const bool Quiet=F.OutputCab.Applied.Flash<100;
    if(Rank!=R||Quiet!=Dim)
    {
        Rank=R;Dim=Quiet;Lit=-1;
        for(int32 J=0;J<3;++J)
            Shine(Band[J].Get(),J<Rank?FBossBrands::Ink(K)*(Dim?.81f:1.51f):FLinearColor(.066f,.045f,.031f));
    }
    const FQuat Hinge=FRotator(Angle,Facing,0).Quaternion();
    const FTransform& Gun=F.Weapon->GetComponentTransform();
    const FVector Up=Hinge.UnrotateVector(Gun.InverseTransformVectorNoScale(FVector::UpVector));
    FSample Read;
    Read.Clock=F.Age;Read.Heading=Gun.GetRotation().Rotator().Yaw;
    Read.Gravity=FMath::RadiansToDegrees(FMath::Atan2(Up.Y,FMath::Max(.18,Up.Z)));
    Read.Kick=F.Kick;Read.Sight=F.Aim;Read.Flash=Brands.Flash;
    Read.Move=F.Tune[6]>=.5f;Read.Dim=Dim;
    PoseNow=Swing.Tick(Brands.Meter,Read,Dt);
    if(FMath::Abs(Lit-PoseNow.Glow)>.015)
    {
        Lit=PoseNow.Glow;
        const auto Color=FBossBrands::Ink(K)*float(Lit);
        Shine(Lamp[0].Get(),Color);
        Shine(Lamp[1].Get(),Color*.84f);
        Shine(Lamp[2].Get(),Color*.84f);
    }
    const FVector End(Base->X,Base->Y-Base->Travel,Base->Z);
    const FVector Hook=End+Hinge.GetAxisX()*Pin;
    const FQuat Bob=FRotator(Angle,Facing,PoseNow.Swing).Quaternion();
    const bool Fire=K==HuntBrand::Kilnheart;
    const FTransform Main(Bob,Hook);
    for(const auto& Ref:Part)if(!Ref.IsValid()){Complete=false;Hide();return;}
    Move(*Part[0].Get(),FTransform(FRotator(0,-90,0),End,FVector(Base->Travel,1,1)));
    Move(*Part[1].Get(),FTransform(Hinge,Hook));
    Move(*Part[2].Get(),Main);
    for(int32 J=0;J<2;++J)
    {
        const double Sign=J?1.:-1.;
        const FVector Joint=Fire?FVector(.052,.661*Sign,-1.236):FVector(-.066,.48*Sign,-1.199);
        const FQuat Pivot=FRotator(0,PoseNow.Face*Sign,PoseNow.Open*Sign).Quaternion();
        Move(*Part[J+3].Get(),FTransform(Bob*Pivot,Main.TransformPosition(Joint)));
    }
}

#if !UE_BUILD_SHIPPING
const UProceduralMeshComponent* FBrandCharm::Component(int32 I)const
{
    return I>=0&&I<5?Part[I].Get():nullptr;
}
bool FBrandCharm::Shown()const
{
    for(const auto& Ref:Part)
        if(const auto* C=Ref.Get();C&&C->IsVisible()&&!C->bHiddenInGame)return true;
    return false;
}
bool FBrandCharm::Valid(const AField& F)const
{
    if(!Complete||Receiver!=F.Hardware.Receiver||Kind!=F.Brands.Meter.Kind||
        Rank!=F.Brands.Meter.Tier||WeaponId!=F.Brands.Equipped||Epoch!=F.Brands.Epoch)return false;
    for(const auto& Ref:Part)
    {
        const auto* C=Ref.Get();
        if(!C||C->GetAttachParent()!=F.Weapon.Get()||!C->GetNumSections()||
           !C->IsVisible()||C->bHiddenInGame||C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
           C->GetRelativeTransform().ContainsNaN())return false;
    }
    for(int32 J=0;J<3;++J)
    {
        auto* Mark=Band[J].Get();
        if(!Mark||!Lamp[J].IsValid())return false;
        const auto Color=Mark->K2_GetVectorParameterValue(TEXT("Color"));
        if((FMath::Max3(Color.R,Color.G,Color.B)>.5f)!=(J<Rank))return false;
    }
    return true;
}
#endif
