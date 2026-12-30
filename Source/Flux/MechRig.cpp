#include "Mech.h"
#include "Field.h"
#include "EscortMetal.h"
#include "SilverLayer.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Mech
{
namespace Rig
{
// The first finish matches MechFoundry.blend. The other three are original
// patinas. A warning retains its color across all four finishes.
static constexpr uint32 Enamel[Last][4][5]={
    {{0xa82f23,0xef6434,0x441a27,0x3a4851,0xcb9550},
     {0x7d3f1f,0xf89738,0x301c28,0x655164,0xdad9a7},
     {0x7d2957,0xd6567e,0x381731,0x613d61,0xefb850},
     {0x555e70,0x98acc4,0x24213c,0x982f26,0xc49761}},
    {{0x2a525f,0x609a97,0x172936,0x8f412f,0xd7a050},
     {0x59442b,0xbb8652,0x2b2533,0x2c635e,0xf1c786},
     {0x713428,0xbd7451,0x2f1921,0x365768,0xe2c592},
     {0x434966,0x767cad,0x22263c,0x964022,0xcf9261}},
    {{0x4d428d,0x9075cd,0x221c47,0x297e9f,0xc2d6e4},
     {0x2a6778,0x51bfb3,0x1e253c,0x5a3f87,0xd5adb9},
     {0x763a68,0xbf73bc,0x301a33,0x3d5bad,0xdeb17e},
     {0x2c4058,0x697f95,0x13243a,0x347f8e,0x90b4d8}},
    {{0xa0783e,0xdeaf61,0x412633,0x622747,0xeed9a8},
     {0x794768,0xc182a9,0x311b35,0x894626,0xf2c170},
     {0x523753,0x9a65a1,0x29192b,0x8e3044,0xc39a63},
     {0x927655,0xe7ca97,0x3f2939,0x41395a,0xe7b16b}},
    {{0x882234,0xe14841,0x38192b,0x39384c,0xd3994b},
     {0x56446b,0x9f6e97,0x221f31,0x852e38,0xd3b373},
     {0x3c4250,0x768597,0x181c2b,0x972c31,0xe7a256},
     {0x725332,0xca9554,0x301c25,0x653040,0xf3cc76}}
};
static constexpr uint32 Lamp[]={0xffcf64,0xff563b,0x5df6ff,0xff487f,0xff9346};
static FColor RGB(uint32 Packed){return FColor(uint8(Packed>>16),uint8(Packed>>8),uint8(Packed));}
static FVector V(FPoint P){return FVector(P.X,P.Y,P.Z);}
static FVector World(const FHostile& B,const FVector& Local)
{
    return B.At(85)+FRotator(0,B.Turn,0).RotateVector(Local*B.Scale);
}
static bool Casts(int K,int I)
{
    return I<2||(K==Wing&&I<6)||(K==Grave&&I>=4&&I<=5)||(K==Sun&&I<=5)||
           (K==Headsman&&(I==8||I==9||I==10||I==11))||(K==Rasp&&I<=3);
}
static void Light(const AField& F,FRig& R,const FTrack& T)
{
    auto* Signal=R.Signal.Get();
    if(!Signal)return;
    const float Flash=FMath::Clamp(F.OutputCab.Applied.Flash*.01f,0.f,1.f);
    const float Held=FMath::Clamp(float(T.Wind),0.f,1.f);
    const float Strike=FMath::Clamp(float(T.Shot+T.Hurt*.45),0.f,1.f);
    const int Level=FMath::RoundToInt(12*(1.25f+Flash*(Held*1.17f+Strike*.78f)));
    const int State=T.Open>.06?2:T.Super&&Held>.19f?1:0;
    const int Code=State*128+Level;
    if(Code==R.Glow)return;
    const auto Ink=State==2?FColor(104,238,255):State==1?FColor(255,57,37):RGB(Lamp[R.Kind-1]);
    auto Color=FLinearColor::FromSRGBColor(Ink)*(Level/12.f);
    Color.A=1.f;
    Signal->SetVectorParameterValue(TEXT("Color"),Color);
    R.Glow=Code;
}
static UMaterialInterface* Finish()
{
    if(!FluxSilver::Enabled())return nullptr;
    static TWeakObjectPtr<UMaterialInterface> Plate;
    if(!Plate.IsValid())Plate=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_MechPlate.M_MechPlate"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    return Plate.Get();
}
}

bool Bind(AField& F,FHostile& B,int K,int Paint,bool Far)
{
    if(!Valid(K)||Paint<0||Paint>=4||B.Maneuver.MachineRig||B.Wildlife||B.Walker||
       !IsInGameThread()||!IsValid(B.Actor)||!IsValid(B.Actor->GetRootComponent())||!B.Actor->GetWorld())return false;
    auto R=MakeShared<FRig>();
    R->Kind=K;R->Dye=Paint;R->Distant=Far;
    const auto Rest=Sample(K,FTrack{});
    R->Count=Rest.Spheres;
    auto Rollback=[&](){
        for(auto& Part:R->Contact)if(Part.IsValid())Part->DestroyComponent();
        for(auto& Part:R->Skin)if(Part.IsValid())Part->DestroyComponent();
        return false;
    };
    if(FApp::CanEverRender()){
        auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn|LOAD_Quiet);
        if(!Signal)return false;
        auto* MID=UMaterialInstanceDynamic::Create(Signal,B.Actor);
        if(!MID)return false;
        R->Signal=MID;
        auto* Plate=Rig::Finish();
        FColor Pigment[5];
        for(int I=0;I<5;++I)Pigment[I]=Rig::RGB(Rig::Enamel[K-1][Paint][I]);
        // Build both mesh levels before registering either. A missing asset
        // must leave the director's original soldier and loot seat usable.
        for(int I=0;I<Rest.Count;++I){
            auto* Part=NewObject<UProceduralMeshComponent>(B.Actor);
            R->Skin[I]=Part;
            Part->SetupAttachment(B.Actor->GetRootComponent());
            Part->SetCanEverAffectNavigation(false);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetReceivesDecals(false);
            Part->SetCastShadow(!Far&&Rig::Casts(K,I));
            const FString Key=FString::Printf(TEXT("mech_%d_%02d"),K,I);
            if(!EscortMetal::TintedPair(*Part,Key,MID,Pigment))return Rollback();
            if(Plate){
                Part->SetMaterial(0,Plate);
                Part->SetMaterial(Part->GetNumSections()/2,Plate);
            }
            if(Far)EscortMetal::Detail(*Part,true);
        }
        for(int I=0;I<Rest.Count;++I){
            auto* Part=R->Skin[I].Get();
            Part->RegisterComponent();
            if(!Part->IsRegistered())return Rollback();
        }
    }
    // Kinematic hit bodies are independent of the visible mesh's LOD and
    // registered even in a headless world. Ignore sight and pawn channels,
    // so a wing never becomes cover or pins the player against a wall.
    for(int I=0;I<Rest.Spheres;++I){
        auto* Shape=NewObject<USphereComponent>(B.Actor);
        R->Contact[I]=Shape;
        const auto& Ball=Rest.Body[I];
        Shape->SetupAttachment(B.Actor->GetRootComponent());
        Shape->InitSphereRadius(Ball.Radius);
        Shape->SetRelativeLocation(Rig::V(Rest.Map(Ball.Joint,Ball.At)));
        Shape->SetCanEverAffectNavigation(false);
        Shape->SetGenerateOverlapEvents(false);
        Shape->SetCollisionObjectType(ECC_PhysicsBody);
        Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
        Shape->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);
        Shape->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Shape->SetHiddenInGame(true);
        Shape->RegisterComponent();
        if(!Shape->IsRegistered())return Rollback();
    }
    B.Maneuver.MachineRig=R;
    if(R->Skin[1].IsValid())B.Core=R->Skin[1].Get();
    else B.Core=R->Contact[3].Get();
    Pose(F,B,{});
    return true;
}
void Pose(AField& F,FHostile& B,const FTrack& Track)
{
    if(!B.Maneuver.MachineRig)return;
    auto& R=*B.Maneuver.MachineRig;
    const auto State=Sample(R.Kind,Track);
    FTransform Local[Parts];
    bool Far=R.Distant;
    if(!R.Fresh&&F.Eye&&R.Skin[0].IsValid()){
        const double D=FVector::DistSquared(B.At(85),F.Eye->GetComponentLocation());
        const double Cutoff=(R.Distant?1570.:1920.)*B.Scale*(F.OutputCab.Applied.Compact?.78:1.);
        Far=D>Cutoff*Cutoff;
    }
    for(int I=0;I<State.Count;++I){
        const auto& J=State.Link[I];
        Local[I]=FTransform(FRotator(J.Pitch,J.Yaw,J.Roll),Rig::V(J.At));
        if(J.Parent>=0)Local[I]=Local[I]*Local[J.Parent];
        if(auto* Part=R.Skin[I].Get()){
            if(R.Distant!=Far){
                EscortMetal::Detail(*Part,Far);
                if(Rig::Casts(R.Kind,I))Part->SetCastShadow(!Far);
            }
            Part->SetRelativeTransform(Local[I],false,nullptr,ETeleportType::TeleportPhysics);
        }
    }
    for(int I=0;I<State.Spheres;++I){
        const auto& Ball=State.Body[I];
        R.Local[I]=Local[Ball.Joint].TransformPosition(Rig::V(Ball.At));
        R.Radius[I]=Ball.Radius;
        if(auto* Shape=R.Contact[I].Get())
            Shape->SetRelativeLocation(R.Local[I],false,nullptr,ETeleportType::TeleportPhysics);
    }
    const auto Marker=Rig::V(State.Outlet);
    R.Socket[0]=Local[State.Barrel].TransformPosition(Marker);
    R.Socket[1]=Local[State.Other].TransformPosition(R.Kind==Headsman?FVector(24,0,0):Marker);
    R.Fresh=false;R.Distant=Far;
    Rig::Light(F,R,Track);
}

int Samples(const FHostile& B){return B.Maneuver.MachineRig?B.Maneuver.MachineRig->Count:0;}
Wildhunt::FBodySample Sample(const FHostile& B,int Slot)
{
    if(Slot<0||Slot>=Samples(B))return {B.At(85),0.f,false};
    const auto& R=*B.Maneuver.MachineRig;
    return {Rig::World(B,R.Local[Slot]),R.Radius[Slot]*B.Scale,Slot==3};
}
FVector Body(const FHostile& B){return Sample(B,1).Center;}
FVector Lens(const FHostile& B){return Sample(B,3).Center;}
FVector Muzzle(const FHostile& B,int Side)
{
    return B.Maneuver.MachineRig?Rig::World(B,B.Maneuver.MachineRig->Socket[Side?1:0]):B.At(85);
}
bool Confirm(const FHostile& B,int Slot,const FVector& From,const FVector& To,float Radius)
{
    // The common weapon solver performs the cheap analytic broad phase
    // and the cover test. Confirm only candidates against their live Chaos
    // shape. A spell may have moved the root earlier in this same tick.
    if(Slot<0||Slot>=Samples(B))return true;
    auto* Shape=B.Maneuver.MachineRig->Contact[Slot].Get();
    if(!Shape||!Shape->IsPhysicsStateCreated())return true;
    const auto Hit=Sample(B,Slot);
    const FVector Offset=Shape->GetComponentLocation()-Hit.Center;
    FHitResult Contact;
    if(FVector::DistSquared(From,Hit.Center)<=FMath::Square(Hit.Radius+Radius))return true;
    if(Radius>.01f)return Shape->SweepComponent(Contact,From+Offset,To+Offset,FQuat::Identity,
        FCollisionShape::MakeSphere(Radius),false);
    return Shape->LineTraceComponent(Contact,From+Offset,To+Offset,FCollisionQueryParams::DefaultQueryParam);
}

#if !UE_BUILD_SHIPPING
bool Inspect(const FHostile& B)
{
    if(!B.Maneuver.MachineRig||!IsValid(B.Actor)||B.Scale<=0||!FMath::IsFinite(B.Scale))return false;
    const auto& R=*B.Maneuver.MachineRig;
    const auto Rest=Sample(R.Kind,FTrack{});
    if(!Valid(R.Kind)||R.Dye<0||R.Dye>3||R.Count!=Rest.Spheres||R.Fresh||Lens(B).ContainsNaN()||
       Body(B).ContainsNaN()||Muzzle(B).ContainsNaN()||Muzzle(B,1).ContainsNaN())return false;
    for(int I=0;I<Rest.Spheres;++I){
        auto* Shape=R.Contact[I].Get();
        const auto S=Sample(B,I);
        if(!Shape||!Shape->IsRegistered()||!Shape->IsPhysicsStateCreated()||Shape->GetOwner()!=B.Actor||
           Shape->GetCollisionEnabled()!=ECollisionEnabled::QueryOnly||Shape->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Ignore||
           Shape->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Ignore||!Shape->GetComponentLocation().Equals(S.Center,.065)||
           !FMath::IsNearlyEqual(Shape->GetScaledSphereRadius(),S.Radius,.05f)||S.Critical!=(I==3))return false;
        if(FApp::CanEverRender()){
            const auto& Ball=Rest.Body[I];
            auto* Joint=R.Skin[Ball.Joint].Get();
            if(!Joint||!Joint->GetComponentTransform().TransformPosition(Rig::V(Ball.At)).Equals(S.Center,.075))return false;
        }
    }
    if(!FApp::CanEverRender())return true;
    if(!R.Signal.IsValid()||R.Glow<0||B.Core!=R.Skin[1].Get())return false;
    auto* Plate=Rig::Finish();
    if(FluxSilver::Enabled()&&!Plate)return false;
    for(int I=0;I<Rest.Count;++I){
        auto* Part=R.Skin[I].Get();
        if(!Part||!Part->IsRegistered()||Part->GetOwner()!=B.Actor||Part->IsCollisionEnabled()||
           Part->GetComponentTransform().ContainsNaN()||Part->GetAttachParent()!=B.Actor->GetRootComponent())return false;
        const int N=Part->GetNumSections();
        if((N!=2&&N!=4)||(I==1&&N!=4))return false;
        for(int J=0;J<N;++J){
            const auto* Section=Part->GetProcMeshSection(J);
            if(!Section||Section->ProcIndexBuffer.IsEmpty()||Section->bEnableCollision||
               Section->bSectionVisible!=((J>=N/2)==R.Distant)||!Part->GetMaterial(J))return false;
            if(J%(N/2)==0){if(Plate&&Part->GetMaterial(J)!=Plate)return false;}
            else if(Part->GetMaterial(J)!=R.Signal.Get())return false;
        }
    }
    const auto At=R.Skin[Rest.Barrel]->GetComponentTransform().TransformPosition(Rig::V(Rest.Outlet));
    return At.Equals(Muzzle(B),.075);
}
#endif
}
