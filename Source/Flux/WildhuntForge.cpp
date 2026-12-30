#include "WildhuntForge.h"
#include "WildhuntForge.inl"
#include "WildhuntVisual.h"
#include "Wildhunt.h"
#include "Field.h"
#include "SilverLayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace WildhuntVisual
{
struct FCarapace
{
    TWeakObjectPtr<UProceduralMeshComponent> Hinge[4];
    TWeakObjectPtr<AField> Viewer;
    float Draw=0,Damage=0;
    int32 Wounds=0;
    bool Near=true;
};

namespace Forge
{
namespace
{
static_assert(UE_ARRAY_COUNT(Layout)==7&&UE_ARRAY_COUNT(Coats)==18);
UMaterialInterface* Metal()
{
    if(!FluxSilver::Enabled())return nullptr;
    static TWeakObjectPtr<UMaterialInterface> Saved;
    if(!Saved.IsValid())
        Saved=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_MechPlate.M_MechPlate"),nullptr,LOAD_Quiet|LOAD_NoWarn);
    return Saved.Get();
}

void Stamp(FProcMeshVertex& V,FColor Tint)
{
    // Project the 4K stamped steel in local centimetres. Using local axes
    // keeps the rolled grain fixed to a rotating wing or shutter.
    const FVector N=V.Normal;
    const auto U=((FMath::Abs(N.Z)>.97?FVector::ForwardVector:FVector::UpVector)^N).GetSafeNormal();
    V.Tangent=FProcMeshTangent(U,false);
    V.UV0=FVector2D(V.Position|U,V.Position|(N^U))/24.;
    V.Color=Tint;
}

struct FPattern
{
    FProcMeshSection Surface[3];
};

const FPattern& Pattern(EPart CastId)
{
    // Cache only immutable local geometry. No live actors or materials are
    // stored here, and paired mechanisms share one authored shape.
    static FPattern Bank[UE_ARRAY_COUNT(Layout)];
    FPattern& PatternData=Bank[int32(CastId)];
    if(!PatternData.Surface[0].ProcIndexBuffer.IsEmpty())return PatternData;
    const FCasting Range=Layout[int32(CastId)];
    auto Point=[](int32 Id)
    {
        const auto V=Points[Id];
        return FVector(V.X*.01,V.Y*.01,V.Z*.01);
    };
    for(int32 I=Range.First;I<Range.First+Range.Count;++I)
    {
        const auto Face=Faces[I];
        auto& Out=PatternData.Surface[Face.Paint==Signal?1:Face.Paint>=Scuff?2:0];
        const FVector A=Point(Face.A),B=Point(Face.B),C=Point(Face.C);
        const FVector N=((C-A)^(B-A)).GetSafeNormal();
        const unsigned Code=Coats[Face.Paint];
        auto Tint=FLinearColor::FromSRGBColor(FColor(uint8(Code>>16),uint8(Code>>8),uint8(Code))).ToFColor(false);
        Tint.A=(Code==0x80e6ff||Code==0xff6233)?180:0;
        for(const auto& P:{A,B,C})
        {
            Out.ProcIndexBuffer.Add(Out.ProcVertexBuffer.Num());
            auto& Vertex=Out.ProcVertexBuffer.AddDefaulted_GetRef();
            Vertex.Position=P;
            Vertex.Normal=N;
            Stamp(Vertex,Tint);
            Out.SectionLocalBox+=P;
        }
    }
    PatternData.Surface[2].bSectionVisible=false;
    return PatternData;
}

USceneComponent* Socket(const FHostile& B,int I)
{
    if(B.Type==Wildhunt::Prism)return I<2?B.Limb[2]:I==2?B.Limb[3]:B.Core;
    if(B.Type==Wildhunt::Weevil)return I<2?B.Visual.Extra[2]:B.Visual.Trunk;
    return I<2?B.Limb[I]:B.Core;
}

EPart Kind(int Type,int I)
{
    if(Type==Wildhunt::Prism)return I<2?EPart::Kite:I==2?EPart::Shoulder:EPart::Helm;
    if(Type==Wildhunt::Weevil)return I<2?EPart::Sickle:EPart::Fang;
    return I<2?EPart::Brake:EPart::Shutter;
}

void Wear(FCarapace& Rig,int32 Count)
{
    if(Count==Rig.Wounds)return;
    for(int I=0;I<4;++I)
    {
        if((I<Rig.Wounds)!=(I<Count))
            if(auto* Part=Rig.Hinge[I].Get())Part->SetMeshSectionVisible(2,I<Count);
    }
    Rig.Wounds=Count;
}

struct FTrack
{
    double Draw,Link,Recoil,Hit,Swing,Flutter,Wear;
};

FTransform Pivot(int Type,int I,const FTrack& T)
{
    const double Sign=(I%2)?1.:-1.;
    const double C=T.Draw,K=T.Recoil,H=T.Hit;
    const FVector Mirror(1.,Sign,1.);
    switch(Kind(Type,I))
    {
    case EPart::Kite:
    {
        // The inner stave curls up the inside of the kite, clear of the
        // visor. The longer outside stave opens into the projected panel.
        const double Arc=I?(-13.+7.*T.Link):(-13.+33.*T.Link);
        return FTransform(FRotator(4.*C-6.*K,Sign*(4.+5.*T.Link),Sign*(Arc-6.*H+3.*T.Wear)),
                          FVector(36.5+T.Link,-6.+Sign*(23.+T.Link),1.+3.*T.Link),Mirror);
    }
    case EPart::Shoulder:
        return FTransform(FRotator(-8.+11.*C+7.*K,-4.+7.*T.Swing,3.+17.*C+3.*H+T.Wear*8.),
                          FVector(-6.-1.5*K,10.+2.3*C,12.+3.2*C+T.Swing-2.*K));
    case EPart::Helm:
        return FTransform(FRotator(2.+9.*C-6.*H,1.6*T.Swing,1.2*T.Swing-4.*T.Wear),
                          FVector(-1.-K,0.,1.+2.8*C-.9*H));
    case EPart::Sickle:
        // The curved cases swing away from the mortar before the shell
        // leaves the cup. Their own recoil is in the pod's local frame.
        return FTransform(FRotator(3.+6.*C+6.*K,-Sign*(9.*C+2.*T.Swing),
                            Sign*(-8.+48.*C+7.*K+2.7*T.Swing-7.*T.Wear)),
                          FVector(-23.,Sign*(24.+2.*C),6.+C-1.4*K),Mirror);
    case EPart::Fang:
        return FTransform(FRotator(-5.+19.*C+3.*T.Swing-5.*K,Sign*(-9.+31.*C+3.*T.Swing-5.*H),
                                   Sign*(5.-9.*C+4.*H)),
                          FVector(36.+4.*C,Sign*(22.+1.5*T.Swing),-2.+2.*C),Mirror);
    case EPart::Brake:
        // Lift three slotted vanes as the optic tracks. Flutter drops all
        // the way to zero on lock, retaining the original frozen shot ray.
        return FTransform(FRotator(4.*T.Flutter-7.*K,Sign*(9.-18.*C+4.*T.Flutter),
                                   Sign*(22.-41.*C-4.*T.Flutter+13.*K+5.*T.Wear)),
                          FVector(-8.,Sign*26.,7.+2.*C),Mirror);
    case EPart::Shutter:
        // Two half races synchronously close outside the optical bore.
        return FTransform(FRotator(0.,0.,Sign*(19.*(1.-C)+8.*K)),
                          FVector(30.+7.*C-6.*K,Sign*(6.4*(1.-C)+1.8*K),0.),Mirror);
    }
    return FTransform::Identity;
}
}

// The original articulated bodies grouped polygons by flat paint. Bake
// all opaque swatches into one vertex-color section per joint. This pays
// for the new moving hardware without multiplying the body's draw calls.
// Keep the old signal instances so aiming, links and stagger can retint them.
void Plate(UProceduralMeshComponent& Mesh)
{
    auto* Coating=Metal();
    if(!Coating||Mesh.GetNumSections()<1)return;
    FProcMeshSection Shell;
    TArray<int32,TInlineAllocator<4>> Bright;
    for(int32 I=0;I<Mesh.GetNumSections();++I)
    {
        auto* Original=Mesh.GetProcMeshSection(I);
        auto* Paint=Cast<UMaterialInstanceDynamic>(Mesh.GetMaterial(I));
        if(!Original||!Paint)return;
        const FLinearColor Color=Paint->K2_GetVectorParameterValue(TEXT("Color"));
        const float Peak=FMath::Max3(Color.R,Color.G,Color.B);
        if(Peak>2.f){Bright.Add(I);continue;}
        if(Peak<=0.f)return;
        FColor Tint=Color.ToFColor(false);
        Tint.A=0;
        const int32 Offset=Shell.ProcVertexBuffer.Num();
        for(const auto& V:Original->ProcVertexBuffer)
        {
            auto& Vertex=Shell.ProcVertexBuffer.Add_GetRef(V);
            Stamp(Vertex,Tint);
        }
        for(uint32 Id:Original->ProcIndexBuffer)Shell.ProcIndexBuffer.Add(Offset+Id);
        Shell.SectionLocalBox+=Original->SectionLocalBox;
    }
    if(Shell.ProcVertexBuffer.IsEmpty())return;
    TArray<FProcMeshSection,TInlineAllocator<4>> Lenses;
    TArray<UMaterialInterface*,TInlineAllocator<4>> Materials;
    for(int32 I:Bright)
    {
        Lenses.Add(*Mesh.GetProcMeshSection(I));
        Materials.Add(Mesh.GetMaterial(I));
    }
    Mesh.ClearAllMeshSections();Mesh.EmptyOverrideMaterials();
    Mesh.SetProcMeshSection(0,Shell);Mesh.SetMaterial(0,Coating);
    for(int32 I=0;I<Lenses.Num();++I)
    {
        Mesh.SetProcMeshSection(I+1,Lenses[I]);Mesh.SetMaterial(I+1,Materials[I]);
    }
}

void Attach(FHostile& B)
{
    auto* Coating=Metal();
    auto* Lamp=B.Visual.Signal.Get();
    if(!Coating||!Lamp||B.Visual.Carapace)return;
    for(int I=0;I<4;++I)if(!IsValid(Socket(B,I)))return;
    auto Rig=MakeShared<FCarapace>();
    if(auto* PC=B.Actor->GetWorld()->GetFirstPlayerController())Rig->Viewer=Cast<AField>(PC->GetPawn());
    for(int I=0;I<4;++I)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(B.Actor,NAME_None,RF_Transient);
        Rig->Hinge[I]=Part;
        Part->SetupAttachment(Socket(B,I));
        Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetReceivesDecals(false);Part->SetCastShadow(false);
        const auto& Art=Pattern(Kind(B.Type,I));
        for(int32 J=0;J<3;++J)
        {
            Part->SetProcMeshSection(J,Art.Surface[J]);
            Part->SetMaterial(J,J==1?Lamp:Coating);
        }
        Part->RegisterComponent();
    }
    B.Visual.Carapace=MoveTemp(Rig);
}

float Intensity(const FHostile& B,float Wanted)
{
    if(const auto& Rig=B.Visual.Carapace)
    {
        if(const auto* Viewer=Rig->Viewer.Get())
        {
            const float Limit=FMath::Clamp(float(Viewer->OutputCab.Applied.Flash)*.01f,0.f,1.f);
            return FMath::Lerp(FMath::Min(1.5f,Wanted),Wanted,Limit);
        }
    }
    return Wanted;
}

void Animate(FHostile& B,float Dt,float Walk,float Draw,float Kick,float Hurt,bool Projecting,const FVector& Target)
{
    auto* Rig=B.Visual.Carapace.Get();
    if(!Rig)return;
    // Outside the longest firing range, keep just the fitted shell.
    // Hysteresis avoids toggling the hinge meshes on every strafe.
    const double Range=Rig->Near?2940.:2590.;
    const bool Show=FVector::DistSquared(B.Pos,Target)<Range*Range;
    if(Rig->Near!=Show)
    {
        for(auto& Joint:Rig->Hinge)if(auto* H=Joint.Get())H->SetVisibility(Show);
        Rig->Near=Show;
    }
    if(!Show)return;
    const bool Motion=!Rig->Viewer.IsValid()||Rig->Viewer->Tune[6]>.5f;
    const bool Quiet=B.Stun>0||B.Disrupt>0;
    const bool Fixed=B.Type==Wildhunt::Sentry&&B.Hunt.Locked&&B.Wind>0;
    const bool Link=B.Type==Wildhunt::Prism&&(Projecting||B.Hunt.Linked);
    const float Needed=Quiet?0.f:Projecting||Fixed?1.f:Draw;
    const float Lost=B.Max>0?FMath::Clamp(1.f-B.HP/B.Max,0.f,1.f):0.f;
    const float Step=FMath::Clamp(Dt,0.f,.1f);
    if(Needed>0.f||!Motion)Rig->Draw=Needed;
    else Rig->Draw=FMath::FInterpTo(Rig->Draw,0.f,Step,15.f);
    Rig->Damage=Motion?FMath::FInterpTo(Rig->Damage,Lost,Step,9.f):Lost;
    Wear(*Rig,Lost>=.55f?4:Lost>.0001f?2:0);
    const double Idle=Motion&&!Quiet&&!Fixed?1.-Rig->Draw:0.;
    for(int I=0;I<4;++I)
    {
        auto* Joint=Rig->Hinge[I].Get();
        if(!Joint)continue;
        const double Side=I%2?1.:-1.;
        const FTrack State={Rig->Draw,Link?Rig->Draw:0.,Motion?Kick:0.,Motion?Hurt:0.,
            Side*Idle*Walk*FMath::Sin(B.Phase),Idle*FMath::Sin(2.*B.Phase+Side*.7),
            Rig->Damage*(I%2?1.:.61)};
        Joint->SetRelativeTransform(Pivot(B.Type,I,State));
    }
}

void Retire(FHostile& B)
{
    if(auto* Rig=B.Visual.Carapace.Get())Wear(*Rig,4);
}
}

#if !UE_BUILD_SHIPPING
bool Study()
{
    using namespace Forge;
    // This part also runs in a NullRHI trial. Test the deployed table,
    // including the actual mirrored transforms and the optical opening.
    int32 Poses=0;
    for(int32 Type=Wildhunt::Prism;Type<=Wildhunt::Sentry;++Type)
    {
        int32 Total=0;
        for(int I=0;I<4;++I)
        {
            const auto Model=Kind(Type,I);
            const auto& Part=Pattern(Model);
            for(const auto& Layer:Part.Surface)
            {
                if(Layer.ProcVertexBuffer.IsEmpty()||Layer.bEnableCollision||
                   Layer.ProcIndexBuffer.Num()!=Layer.ProcVertexBuffer.Num())return false;
                for(const auto& V:Layer.ProcVertexBuffer)
                    if(!V.Normal.IsNormalized()||!V.Tangent.TangentX.IsNormalized()||
                       FMath::Abs(V.Normal|V.Tangent.TangentX)>.0001)return false;
                Total+=Layer.ProcIndexBuffer.Num()/3;
            }
            for(int K=0;K<=20;++K)
            {
                const double C=K*.05;
                for(int State=0;State<3;++State)
                {
                    const FTrack Track={C,C,State==1?1.:0.,State==2?1.:0.,State-1.,State-1.,C};
                    const FTransform Frame=Pivot(Type,I,Track);
                    if(Frame.ContainsNaN()||!Frame.GetRotation().IsNormalized())return false;
                    ++Poses;
                    if(Model!=EPart::Kite&&Model!=EPart::Shutter)continue;
                    for(const auto& Layer:Part.Surface)for(const auto& V:Layer.ProcVertexBuffer)
                    {
                        const FVector P=Frame.TransformPosition(V.Position);
                        const double Y=Model==EPart::Kite?P.Y+6.:P.Y;
                        if(Y*Y+P.Z*P.Z<12.*12.)return false;
                    }
                }
            }
        }
        if(Total<1500||Total>3300)return false;
    }
    UE_LOG(LogTemp,Display,TEXT("Wildhunt forge PASS assemblies=3 joints=12 poses=%d clear=1"),Poses);
    return true;
}

bool Inspect(const FHostile& B,FInspection& State)
{
    using namespace Forge;
    State=FInspection{};
    const auto* Rig=B.Visual.Carapace.Get();
    if(!FluxSilver::Enabled())return !Rig;
    if(!Rig||!Rig->Near||!B.Visual.Signal.IsValid()||!IsValid(B.Actor))return false;
    const auto* Trunk=Cast<UProceduralMeshComponent>(B.Visual.Trunk);
    if(!Trunk||GetNameSafe(Trunk->GetMaterial(0))!=TEXT("M_MechPlate"))return false;
    for(int I=0;I<4;++I)
    {
        auto* Piece=Rig->Hinge[I].Get();
        if(!Piece||!Piece->IsRegistered()||!Piece->IsVisible()||Piece->GetOwner()!=B.Actor||
           Piece->GetAttachParent()!=Socket(B,I)||
           Piece->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Piece->GetGenerateOverlapEvents()||
           Piece->GetNumSections()!=3||Piece->GetMaterial(0)!=Trunk->GetMaterial(0)||
           Piece->GetMaterial(2)!=Piece->GetMaterial(0)||Piece->GetMaterial(1)!=B.Visual.Signal.Get()||
           Piece->GetComponentTransform().ContainsNaN()||Piece->Bounds.SphereRadius<1.)return false;
        for(int32 J=0;J<3;++J)
        {
            auto* Layer=Piece->GetProcMeshSection(J);
            if(!Layer||!Layer->ProcIndexBuffer.Num()||Layer->bEnableCollision)return false;
            if(J==2)State.Scars+=Layer->bSectionVisible?1:0;
            else if(!Layer->bSectionVisible)return false;
            State.Triangles+=Layer->ProcIndexBuffer.Num()/3;
        }
    }
    State.Main=Rig->Hinge[0]->GetRelativeTransform();
    State.Accessory=Rig->Hinge[2]->GetRelativeTransform();
    State.Draw=Rig->Draw;
    const auto Color=B.Visual.Signal->K2_GetVectorParameterValue(TEXT("Color"));
    State.Amber=Color.R>Color.G&&Color.G>Color.B;
    return State.Scars==Rig->Wounds&&State.Triangles>=1500&&State.Triangles<=3300;
}
#endif
}
