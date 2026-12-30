#include "HighcourtArt.h"
#include "HighcourtArt.inl"
#include "Field.h"
#include "Carillon.h"
#include "DriftOrrery.h"
#include "MaelVisual.h"
#include "Rootwake.h"
#include "SummitVisual.h"
#include "TitanBeam.h"
#include "FluxShapeData.h"
#include "SilverLayer.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

namespace HighcourtArt
{
namespace Studio
{
using namespace Motion;
static_assert(FRig::Capacity==MaxLinks);
constexpr uint8 Substrate[14]={0,0,1,1,2,2,3,3,4,5,6,7,8,9};
constexpr const TCHAR* Dies[6]={
    TEXT("Cinder"),TEXT("Arc"),TEXT("Brine"),TEXT("Sun"),TEXT("Void"),TEXT("Rime")
};
static FColor Color(unsigned int C){return {uint8(C>>16),uint8(C>>8),uint8(C)};}
static FVector Point(const FTriple& P){return {P.X,P.Y,P.Z};}

// The host owns every socket transform. Aiming, recoil, folding, gait,
// bob, turn, passage scale and wreck movement remain in the host rig.
static USceneComponent* Mount(FHostile& B,int Slot)
{
    auto* Parent=B.Actor->GetRootComponent();
    if(Slot==0)return Parent;
    if(Slot==1){
        if(B.Beacon)return B.Beacon->Hull;
        if(B.Mael)return B.Mael->Part[0];
        if(B.Orrery.Hull)return B.Orrery.Hull;
        if(B.Chimes)return B.Chimes->Hull;
        if(B.Bloom)return B.Bloom->Hull;
        if(B.CrownRig)return B.CrownRig->Part[0];
        return Parent;
    }
    if(B.Mael&&Slot>=10&&Slot<10+MaelKinetics::Capacity)return B.Mael->Part[Slot-10];
    if(B.CrownRig&&Slot>=10&&Slot<10+SummitAct::Capacity)return B.CrownRig->Part[Slot-10];
    if(Slot==2){
        if(B.Chimes)return B.Chimes->Pendulum;
        if(B.Bloom)return B.Bloom->Iris;
        return B.Core;
    }
    if(Slot==3||Slot==4){
        const int Side=Slot-3;
        if(B.Beacon)return B.Beacon->Fist[Side];
        if(B.Orrery.Hull)return B.Orrery.Lance[Side];
        if(B.Chimes)return B.Chimes->Arm[Side];
        if(B.Bloom)return B.Bloom->Arm[Side];
        return B.Limb[2+Side];
    }
    if(Slot==8||Slot==9)return B.Limb[Slot-8];
    if(B.Beacon){
        if(Slot==10||Slot==11)return B.Beacon->Lamp[Slot-10];
        if(Slot==12||Slot==13)return B.Beacon->Arm[Slot-12];
        if(Slot==14||Slot==15)return B.Beacon->Glass[Slot-14];
    }
    if(B.Type==26&&Slot>=10&&Slot<=13)return B.Limb[Slot-10];
    if(B.Orrery.Hull){
        if(Slot==10||Slot==11)return B.Orrery.Sail[Slot-10];
        if(Slot>=12&&Slot<=14)return B.Orrery.Dial[Slot-12];
    }
    if(B.Chimes){
        if(Slot>=10&&Slot<=12)return B.Chimes->Bell[Slot-10];
        if(Slot==13)return B.Chimes->Crown;
        if(Slot==14)return B.Chimes->Spire;
    }
    if(B.Bloom){
        if(Slot>=10&&Slot<=15)return B.Bloom->Petal[Slot-10];
        if(Slot==16||Slot==17)return B.Bloom->Tip[Slot-16];
        if(Slot==18)return B.Bloom->Ring;
    }
    return nullptr;
}

static bool Tile(const UTexture2D* Texture,int Dim)
{
    if(!IsValid(Texture))return false;
#if WITH_EDITOR
    // A new source texture may still expose the engine's small stand-in
    // resource. Validate source dimensions on that frame. Keep the real
    // object bound so the material automatically sees the compiled tile.
    if(Texture->IsDefaultTexture())return Texture->GetImportedSize()==FIntPoint(Dim,Dim);
#endif
    return Texture->GetSizeX()==Dim&&Texture->GetSizeY()==Dim;
}
static UMaterialInterface* Glaze(FHostile& B,FRig& R)
{
    if(!FluxSilver::Enabled())return FluxSilver::Gear();
    const int Element=Cards[R.Id].Element;
    auto* Main=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Highcourt.M_Highcourt"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    auto* Plate=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Finish/T_Highcourt.T_Highcourt"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    const FString Label=FString::Printf(TEXT("/Game/Finish/T_Highcourt_%s.T_Highcourt_%s"),Dies[Element],Dies[Element]);
    auto* Foil=LoadObject<UTexture2D>(nullptr,*Label,nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(Main&&Tile(Plate,4096)&&Tile(Foil,2048)){
        if(auto* Coat=UMaterialInstanceDynamic::Create(Main,B.Actor)){
            Coat->SetTextureParameterValue(TEXT("Press"),Plate);
            Coat->SetTextureParameterValue(TEXT("Die"),Foil);
            R.Stock=Plate;
            R.Die=Foil;
            R.Finished=true;
            return Coat;
        }
    }
    return FluxSilver::Gear();
}

// One draw section for the armor and at most two more for live lights.
// Signed local projection travels with each part. Preserve sharp edges,
// smooth matching facets along curved carapaces and use a real tangent
// basis for both packed normal fields.
struct FBatch
{
    FProcMeshSection Section;
    void Add(const FVector* V,const FVector& N,FColor Paint,double Pitch)
    {
        auto& Vertices=Section.ProcVertexBuffer;
        auto& Indices=Section.ProcIndexBuffer;
        const FVector A=N.GetAbs();
        const bool XY=A.Z>FMath::Max(A.X,A.Y);
        const bool YZ=!XY&&A.X>A.Y;
        const FVector Along=YZ?FVector::RightVector:FVector::ForwardVector;
        const FVector Across=XY?FVector::RightVector:FVector::UpVector;
        const bool Flip=((N^Along)|Across)<0.;
        for(int K=0;K<3;++K){
            Indices.Add(Vertices.Num());
            auto& Vertex=Vertices.AddDefaulted_GetRef();
            Vertex.Position=V[K];
            Vertex.Normal=N;
            Vertex.Color=Paint;
            Vertex.UV0=FVector2D((V[K]|Along)/Pitch+.5,(V[K]|Across)/Pitch+.5);
            Vertex.Tangent=FProcMeshTangent(Along,Flip);
            Section.SectionLocalBox+=V[K];
        }
    }
    void Finish(bool Smooth)
    {
        Section.bEnableCollision=false;
        auto& V=Section.ProcVertexBuffer;
        const int Count=V.Num();
        if(!Count)return;
        TMap<FVector,int32> Roots;
        TArray<int32> Next;
        TArray<FVector> Raw;
        if(Smooth){
            Next.SetNumUninitialized(Count);
            Raw.Reserve(Count);
            Roots.Reserve(Count/3);
            for(int I=0;I<Count;++I){
                Raw.Add(V[I].Normal);
                int32& First=Roots.FindOrAdd(V[I].Position,INDEX_NONE);
                Next[I]=First;
                First=I;
            }
        }
        for(int I=0;I<Count;++I){
            auto& P=V[I];
            if(Smooth){
                const FVector Old=Raw[I];
                FVector Sum=FVector::ZeroVector;
                // A cap can have many coincident corners. Bound traversal
                // even if an individual file has been replaced locally.
                int Remaining=48;
                for(int J=Roots.FindChecked(P.Position);J!=INDEX_NONE&&Remaining-->0;J=Next[J]){
                    if(P.Color==V[J].Color&&(Old|Raw[J])>.824)Sum+=Raw[J];
                }
                if(!Sum.IsNearlyZero())P.Normal=Sum.GetSafeNormal();
            }
            const FVector T=P.Tangent.TangentX;
            P.Tangent.TangentX=(T-P.Normal*(P.Normal|T)).GetSafeNormal();
        }
    }
};
static bool Stamp(FRig& R,int Index,UMaterialInterface* GlazeMat)
{
    const auto& Card=Cards[R.Id];
    const auto& Link=Card.Link[Index];
    const FString Key=FString::Printf(TEXT("hca_%02d_%02d.tri"),R.Id,Index);
    const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/Key;
    const int64 Bytes=IFileManager::Get().FileSize(*Path);
    if(Bytes<=0||Bytes>FluxShapeData::MaxBytes)return false;
    FString Source;
    if(!FFileHelper::LoadFileToString(Source,*Path))return false;
    FBatch Batch[3];
    FColor Swatch[14],Linear[14];
    for(int I=0;I<14;++I){
        Swatch[I]=Color(Card.Ink[I]);
        Linear[I]=FLinearColor::FromSRGBColor(Swatch[I]).ToFColor(false);
        Linear[I].A=R.Finished&&I<12?uint8(Substrate[I]*32):0;
    }
    const double Pitch=96.*Card.Size;
    int Read=0;
    const bool Good=FluxShapeData::ForEachFace(Source.GetCharArray().GetData(),Source.Len(),[&](FColor Dye,const FVector* P){
        if(++Read>Link.Count)return false;
        int I=0;
        while(I<14&&Swatch[I]!=Dye)++I;
        if(I>=14)return false;
        for(int K=0;K<3;++K)if(P[K].GetAbsMax()>900.)return false;
        const FVector N=((P[2]-P[0])^(P[1]-P[0])).GetSafeNormal();
        if(N.IsNearlyZero())return false;
        const int Pass=I<12?0:I-11;
        Batch[Pass].Add(P,N,Pass?FColor::White:Linear[I],Pitch);
        return true;
    });
    if(!Good||Read!=Link.Count||Batch[0].Section.ProcIndexBuffer.IsEmpty())return false;
    auto* Mesh=R.Mesh[Index].Get();
    int Slot=0;
    for(int I=0;I<3;++I){
        if(Batch[I].Section.ProcIndexBuffer.IsEmpty())continue;
        Batch[I].Finish(I==0);
        Mesh->SetProcMeshSection(Slot,Batch[I].Section);
        Mesh->SetMaterial(Slot++,I?R.Light[I-1].Get():GlazeMat);
    }
    if(Slot!=Link.Sections)return false;
    R.Sections+=Slot;
    R.Triangles+=Read;
    return true;
}

static void Check(AField& F,FHostile& B,FRig& R,int Sector)
{
    const auto Box=Clearance(Cards[R.Id],Sector);
    const auto& Root=B.Actor->GetActorTransform();
    const auto Center=Root.TransformPosition(Point(Box.Center));
    const auto Half=Point(Box.Half)*Root.GetScale3D().GetAbs();
    FCollisionQueryParams Params(NAME_None,false,&F);
    Params.AddIgnoredActor(B.Actor);
    const bool Blocked=B.Actor->GetWorld()->OverlapBlockingTestByChannel(
        Center,Root.GetRotation(),ECC_Pawn,FCollisionShape::MakeBox(Half),Params);
    ++R.Queries;
    if(Blocked&&R.Goal[Sector]<.5f)++R.Folds;
    R.Goal[Sector]=Blocked?1.f:0.f;
}

static void Illuminate(const AField& F,FRig& R)
{
    const float Flash=FMath::Clamp(F.OutputCab.Applied.Flash*.01f,0.f,1.f);
    const auto& C=Cards[R.Id];
    const float Tell=R.Signal[0],Hit=R.Signal[1],Open=R.Signal[2],Surge=R.Signal[3];
    for(int I=0;I<2;++I){
        auto* Material=R.Light[I].Get();
        if(!Material)continue;
        const float Hot=I?Tell*.59f+Hit*.81f+Surge*.38f:Tell+Surge*.33f;
        const int Reveal=FMath::RoundToInt(Open*12.f);
        const int Level=FMath::RoundToInt(12.f*((I?1.67f:.96f)+R.Signal[4]*.27f+
            Flash*(Hot*1.31f+Open*.65f)));
        const int State=Level+Reveal*128;
        if(R.Last[I]==State)continue;
        R.Last[I]=State;
        const auto Paint=FLinearColor::FromSRGBColor(Color(C.Ink[12+I]));
        const auto Cold=FLinearColor(.091f,.864f,1.f);
        const float Filter=Reveal*(I?.078f:.031f);
        FLinearColor Glow=(Paint*(1.f-Filter)+Cold*Filter)*(Level/12.f);
        Glow.A=1.f;
        Material->SetVectorParameterValue(TEXT("Color"),Glow);
    }
}
}

bool FRig::Bound() const
{
    if(!Motion::Valid(Id)||!Light[0].IsValid()||!Light[1].IsValid())return false;
    if(Finished&&(!Studio::Tile(Stock.Get(),4096)||!Studio::Tile(Die.Get(),2048)))return false;
    const auto& Card=Motion::Cards[Id];
    if(Parts<=0||Parts!=Card.Count||Sections!=Card.Sections||Triangles!=Card.Triangles)return false;
    const AActor* Host=nullptr;
    for(int I=0;I<Parts;++I){
        const auto* M=Mesh[I].Get();
        if(!M||!M->IsRegistered()||!IsValid(M->GetOwner())||!IsValid(M->GetAttachParent())||
           M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
           M->GetNumSections()!=Card.Link[I].Sections||M->GetComponentTransform().ContainsNaN())return false;
        if(!Host)Host=M->GetOwner();
        if(Host!=M->GetOwner())return false;
        const int Parent=Card.Link[I].Parent;
        if(Parent>=0&&M->GetAttachParent()!=Mesh[Parent].Get())return false;
    }
    return true;
}

TSharedPtr<FRig> Fit(AField& F,FHostile& B,int Id)
{
    if(!Motion::Valid(Id)||!IsInGameThread()||!IsValid(B.Actor)||
       !IsValid(B.Actor->GetRootComponent())||!B.Actor->GetWorld())return {};
    const auto& Card=Motion::Cards[Id];
    if(Card.Chassis!=B.Type||Card.Count<=0||Card.Count>FRig::Capacity)return {};
    auto R=MakeShared<FRig>();
    R->Id=Id;
    R->Started=F.Age;
    R->Side=Id%4;
    auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    auto* Plate=Studio::Glaze(B,*R);
    if(!Signal||!Plate)return {};
    for(auto& Light:R->Light){
        Light=UMaterialInstanceDynamic::Create(Signal,B.Actor);
        if(!Light.IsValid())return {};
    }
    // Construction is transactional. Failure cannot disturb any host
    // component, weak point, hit body, aim transform or simulation state.
    auto Cancel=[&]()->TSharedPtr<FRig>{
        for(int I=FRig::Capacity-1;I>=0;--I)
            if(auto* M=R->Mesh[I].Get())M->DestroyComponent();
        return {};
    };
    for(int I=0;I<Card.Count;++I){
        const auto& Link=Card.Link[I];
        if(Link.Parent>=I)return Cancel();
        auto* Parent=Link.Parent<0?Studio::Mount(B,Link.Socket):R->Mesh[Link.Parent].Get();
        if(!IsValid(Parent)||Parent->GetOwner()!=B.Actor)return Cancel();
        auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
        R->Mesh[I]=M;
        M->SetupAttachment(Parent);
        M->SetRelativeLocation(Studio::Point(Link.At));
        M->SetCanEverAffectNavigation(false);
        M->SetGenerateOverlapEvents(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCastShadow(Link.Count>=680&&I<12);
        M->SetReceivesDecals(false);
        if(!Studio::Stamp(*R,I,Plate))return Cancel();
        ++R->Parts;
    }
    for(int I=0;I<Card.Count;++I){
        auto* Part=R->Mesh[I].Get();
        Part->RegisterComponent();
        if(!Part->IsRegistered())return Cancel();
    }
    Pose(F,B,*R,0.f,0.f,0.f,0);
    if(!R->Bound())return Cancel();
    return R;
}

void Pose(AField& F,FHostile& B,FRig& Rig,float Tell,float Open,float Surge,int Phase)
{
    if(!Motion::Valid(Rig.Id)||!IsValid(B.Actor)||!B.Actor->GetWorld())return;
    const auto& Card=Motion::Cards[Rig.Id];
    if(B.Type!=Card.Chassis||Rig.Parts!=Card.Count)return;
    const bool First=Rig.LastAge<0.f||F.Age<Rig.LastAge;
    const double Dt=First?0.:FMath::Clamp(double(F.Age-Rig.LastAge),0.,.2);
    Rig.LastAge=F.Age;
    if(First||F.Age>=Rig.Next){
        const int Count=First?4:1;
        for(int I=0;I<Count;++I){
            Studio::Check(F,B,Rig,Rig.Side);
            Rig.Side=(Rig.Side+1)%4;
        }
        Rig.Next=F.Age+.09f;
    }
    Motion::Follow(Rig.Signal,Rig.Cover,Rig.Goal,Tell,B.Strike/.27,Open,Surge,Phase,Dt,First);
    Rig.Rotor+=Dt*Motion::Rate(Rig.Signal);
    const double Time=double(F.Age-Rig.Started);
    for(int I=0;I<Rig.Parts;++I){
        auto* Part=Rig.Mesh[I].Get();
        if(!Part)continue;
        const auto At=Motion::Sample(Card.Link[I],Time,Rig.Rotor,Rig.Signal,Rig.Cover);
        Part->SetRelativeLocationAndRotation(FVector(At.X,At.Y,At.Z),FRotator(At.Pitch,At.Yaw,At.Roll),
                                            false,nullptr,ETeleportType::TeleportPhysics);
    }
    Studio::Illuminate(F,Rig);
}
}
