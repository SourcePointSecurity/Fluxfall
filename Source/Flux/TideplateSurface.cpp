#include "TideplateSurface.h"
#include "Field.h"
#include "Finish.h"
#if defined(FLUX_TIDEPLATE)
#include "SurfaceFinish.h"
#include "SilverLayer.h"
#include "IsleRules.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Tideplate
{
namespace Detail
{
struct FSeat
{
    double X,Y,Z,Radius,Sink;
};
struct FAnchor
{
    const TCHAR* Receiver;
    FSeat Side[2];
};
// These are centres of supported, nonmoving receiver panels. See Art/TideplateFit.py.
// The probe rasterizes the front and back of every frame against its static,
// machined, chased and trophy previews. No per-frame mesh scan is needed.
static constexpr FAnchor Anchors[]={
#include "TideplateFit.inl"
};
static_assert(UE_ARRAY_COUNT(Anchors)==139);
static const FAnchor* Locate(const FString& Name)
{
    if(!Name.EndsWith(TEXT("_frame"))&&!Name.EndsWith(TEXT("_preview")))return nullptr;
    FString Stem,Part;
    if(!Name.Split(TEXT("_"),&Stem,&Part))return nullptr;
    for(const auto& Anchor:Anchors)if(Stem==Anchor.Receiver)return &Anchor;
    return nullptr;
}
static const TCHAR* const Shapes[]={
    TEXT("tideplate_hart"),TEXT("tideplate_crab"),TEXT("tideplate_drake"),TEXT("tideplate_chart")
};
static const TCHAR* const Tiles[]={
    TEXT("/Game/Finish/T_Tide_Hart.T_Tide_Hart"),TEXT("/Game/Finish/T_Tide_Crab.T_Tide_Crab"),
    TEXT("/Game/Finish/T_Tide_Drake.T_Tide_Drake"),TEXT("/Game/Finish/T_Tide_Chart.T_Tide_Chart")
};
static_assert(UE_ARRAY_COUNT(Shapes)==Count&&UE_ARRAY_COUNT(Tiles)==Count);
constexpr int Triangles[]={1046,1452,798,1372};
static_assert(UE_ARRAY_COUNT(Triangles)==Count);
constexpr const TCHAR* Film=TEXT("/Game/Finish/M_Tideplate.M_Tideplate");
static TWeakObjectPtr<UMaterialInterface> Parent;
static TWeakObjectPtr<UTexture2D> Masks[Count];
static bool Missing[Count]{};
static int Brightness(const AField* F)
{
    return F?Light(F->Tune[6]>.5f,F->OutputCab.Applied.Flash):0;
}
static FLinearColor Drive(const AField* F,bool Shot=false)
{
    const int Glow=Brightness(F);
    // Game Time in material nodes and World::GetTimeSeconds pause together.
    // The idle tide stays on the GPU. Only a real shot writes a pulse stamp.
    const float Time=Shot&&Glow&&F&&F->GetWorld()?float(F->GetWorld()->GetTimeSeconds()):-1000.f;
    return FLinearColor(Glow>0?1.f:0.f,Time,Glow*.01f);
}
static void Update(UProceduralMeshComponent* Part,const FLinearColor& Next)
{
    if(!Part||!Parent.IsValid())return;
    for(int32 I=0;I<Part->GetNumSections();++I){
        auto* Coat=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(I));
        if(Coat&&Coat->GetBaseMaterial()==Parent.Get())Coat->SetVectorParameterValue(TEXT("TideDrive"),Next);
    }
}
struct FPigment
{
    FColor Tags;
    FLinearColor Shade;
};
static FPigment Match(FColor Key,int Id)
{
    const auto& Pair=Enamel::Coats[Id];
    const auto Body=Enamel::RGB(Pair.Body);
    const auto Foil=Enamel::RGB(Pair.Detail);
    const auto Wire=Enamel::RGB(Spec(Id).Wire);
    if(Key==FColor(255,53,92))return {FColor(255,255,0),Foil};
    if(Key==FColor(119,185,202))return {FColor(227,45,0),Foil};
    if(Key==FColor(244,230,193))return {FColor(171,12,0),Wire*1.18f};
    if(Key==FColor(217,163,94))return {FColor(135,0,35),Wire*.76f};
    if(Key==FColor(36,108,128))return {FColor(81,0,27),Body*1.4f};
    return {FColor(0,0,101),Body*.35f};
}
struct FRelief
{
    TArray<FVector> Point,Normal;
    TArray<FVector2D> UV;
    TArray<FColor> Ink;
    TArray<FProcMeshTangent> Basis;
    TArray<int32> Indices;
    void Add(const FSeat& Place,const FluxShapeData::FSection& Source,FColor Tag)
    {
        const double Sign=Place.Y>0.?1.:-1.;
        auto Mount=[&](FVector P){
            const double Depth=P.Y*(P.Y<0.?Place.Sink:Place.Radius);
            return FVector(Place.X+P.X*Place.Radius,Place.Y+Sign*Depth,Place.Z+P.Z*Place.Radius);
        };
        for(int32 I=0;I+2<Source.V.Num();I+=3){
            // Mirror the insert across the weapon centreline and reverse its
            // winding. Both sides use the authored forward direction.
            const FVector Frame[]={Mount(Source.V[I]),Mount(Source.V[I+(Sign>0.?1:2)]),Mount(Source.V[I+(Sign>0.?2:1)])};
            const FVector N=((Frame[2]-Frame[0])^(Frame[1]-Frame[0])).GetSafeNormal(1.e-16);
            FProcMeshTangent Axis;
            if(!FluxSurfaceFinish::FSurface::Tangent(N,Axis))continue;
            for(const auto& P:Frame){
                Indices.Add(Point.Num());
                Point.Add(P);Normal.Add(N);Basis.Add(Axis);Ink.Add(Tag);
                UV.Add(FVector2D(P.X,P.Z)/25.);
            }
        }
    }
    void Attach(UProceduralMeshComponent* Target,UMaterialInterface* Material,int Id,int32 Before)const
    {
        if(!Material||Point.IsEmpty())return;
        const int32 Section=Target->GetNumSections();
        // UV3 is unused by the finish and by the existing receiver. A distinct
        // seal stamp separates this optional suffix from the iron-sight cut.
        TArray<FVector2D> Stamp;
        Stamp.Init(FVector2D(-4100.-Id,Before),Point.Num());
        const TArray<FVector2D> Empty;
        Target->CreateMeshSection(Section,Point,Indices,Normal,UV,Empty,Empty,Stamp,Ink,Basis,false);
        Target->SetMaterial(Section,Material);
    }
};
}

FString Requirement(const UFluxSave& Profile,int Id)
{
    if(!Printed(Id))return {};
    const auto Wins=Spec(Id).Wins;
    const auto Index=Offset(Id);
    const FString Which=Index<BrassIsles::Guardians?FString(ANSI_TO_TCHAR(BrassIsles::Names[Index])):FString(TEXT("all three guardians"));
    return FString::Printf(TEXT("Warden wins   %d / %d     or clear %s in Expedition"),FMath::Max(0,Profile.BossKills),Wins,*Which);
}

UMaterialInterface* Resolve(int Id)
{
    if(!Printed(Id)||!FluxSilver::Enabled())return nullptr;
    static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("NoSurfaceFinish"))||
        FParse::Param(FCommandLine::Get(),TEXT("ClassicTideplate"));
    const int I=Offset(Id);
    if(Legacy||Detail::Missing[I])return nullptr;
    if(!Detail::Parent.IsValid()){
        auto* Film=LoadObject<UMaterialInterface>(nullptr,Detail::Film,nullptr,LOAD_NoWarn|LOAD_Quiet);
#if WITH_EDITOR
        // The first preview may be the first use of this shader in an editor
        // session. Finish this material before asking for its parameters.
        if(Film)Film->EnsureIsComplete();
#endif
        Detail::Parent=Film;
    }
    auto& Mask=Detail::Masks[I];
    auto* Tile=Mask.Get();
    if(!Tile){
        Tile=LoadObject<UTexture2D>(nullptr,Detail::Tiles[I],nullptr,LOAD_NoWarn|LOAD_Quiet);
#if WITH_EDITOR
        // GetSizeX/Y report the temporary checkerboard during an editor
        // texture build. Only classify a tile after that build is complete.
        if(Tile)Tile->BlockOnAnyAsyncBuild();
#endif
        if(Detail::Parent.IsValid()&&Tile&&!Tile->SRGB&&!Tile->VirtualTextureStreaming&&
           Tile->GetSizeX()==2048&&Tile->GetSizeY()==2048){
            // A procedural receiver has no baked texture streaming bounds.
            Tile->bForceMiplevelsToBeResident=true;
            Mask=Tile;
        }
    }
    if(Detail::Parent.IsValid()&&Mask.IsValid())return Detail::Parent.Get();
    Detail::Missing[I]=true;
    UE_LOG(LogTemp,Display,TEXT("Unavailable Tideplate %d, material=%s tile=%s size=%dx%d sRGB=%d virtual=%d, retaining Workshop finish"),
        Id,*GetNameSafe(Detail::Parent.Get()),*GetNameSafe(Tile),Tile?Tile->GetSizeX():0,Tile?Tile->GetSizeY():0,
        Tile?int(Tile->SRGB):-1,Tile?int(Tile->VirtualTextureStreaming):-1);
    return nullptr;
}

void Prepare(UProceduralMeshComponent* Receiver,UMaterialInstanceDynamic* Coat,int Id)
{
    if(!Receiver||!Coat||!Printed(Id)||!Detail::Parent.IsValid()||Coat->GetBaseMaterial()!=Detail::Parent.Get())return;
    Coat->SetTextureParameterValue(TEXT("TideStencil"),Detail::Masks[Offset(Id)].Get());
    Coat->SetVectorParameterValue(TEXT("TideInk"),Enamel::RGB(Spec(Id).Wire));
    Coat->SetVectorParameterValue(TEXT("TideDrive"),Detail::Drive(Cast<AField>(Receiver->GetOwner())));
}

const TCHAR* Seal(int Id,const FString& Name)
{
    return Printed(Id)&&Detail::Locate(Name)?Detail::Shapes[Offset(Id)]:nullptr;
}

void Fit(UProceduralMeshComponent* Receiver,const FString& Name,int Id,const FluxShapeData::FParts& SealParts)
{
    if(!Receiver||!Printed(Id)||SealParts.IsEmpty())return;
    const auto* Socket=Detail::Locate(Name);
    if(!Socket)return;
    const int32 Before=Receiver->GetNumSections();
    auto* Surface=Resolve(Id);
    if(Surface){
        auto* Coat=UMaterialInstanceDynamic::Create(Surface,Receiver);
        if(!Coat)return;
        Prepare(Receiver,Coat,Id);
        const auto& Swatch=Enamel::Coats[Id];
        Coat->SetVectorParameterValue(TEXT("Color"),Enamel::RGB(Swatch.Body));
        Coat->SetVectorParameterValue(TEXT("Foil"),Enamel::RGB(Swatch.Detail));
        Coat->SetScalarParameterValue(TEXT("TideSeal"),1.f);
        Coat->SetScalarParameterValue(TEXT("Finish"),float(Id));
        Detail::FRelief All;
        for(const auto& Pair:SealParts){
            const auto Paint=Detail::Match(Pair.Key,Id);
            for(const auto& Side:Socket->Side)All.Add(Side,Pair.Value,Paint.Tags);
        }
        All.Attach(Receiver,Coat,Id,Before);
        return;
    }
    // The base geometry remains visible and legible when optional materials
    // are off. No collider, child actor, light or emitter is introduced.
    auto* Plain=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(!Plain)return;
    for(const auto& Pair:SealParts){
        const auto Paint=Detail::Match(Pair.Key,Id);
        auto* Coat=UMaterialInstanceDynamic::Create(Plain,Receiver);
        if(!Coat)continue;
        Coat->SetVectorParameterValue(TEXT("Color"),Paint.Shade);
        Detail::FRelief Group;
        for(const auto& Side:Socket->Side)Group.Add(Side,Pair.Value,Paint.Tags);
        Group.Attach(Receiver,Coat,Id,Before);
    }
}

int32 ReceiverSections(UProceduralMeshComponent& Receiver,int ExpectedId)
{
    // The signature reader still validates every original triangle and
    // position. Only recognize a complete contiguous, marked pair of seals.
    // Any mismatch leaves the entire receiver in the original strict check.
    const int32 All=Receiver.GetNumSections();
    if(All<2)return All;
    const auto* Last=Receiver.GetProcMeshSection(All-1);
    if(!Last||Last->ProcVertexBuffer.IsEmpty())return All;
    const auto Stamp=Last->ProcVertexBuffer[0].UV3;
    if(Stamp.ContainsNaN()||Stamp.X>-4100.-First||Stamp.X<=-4100.-Limit||Stamp.Y<1.||Stamp.Y>=All)return All;
    const int32 Id=int32(-4100.-Stamp.X),Before=int32(Stamp.Y);
    if(!Printed(Id)||(ExpectedId!=INDEX_NONE&&ExpectedId!=Id)||Stamp!=FVector2D(-4100.-Id,Before))return All;
    if(All-Before!=1&&All-Before!=6)return All;
    int32 Total=0;
    for(int32 Section=Before;Section<All;++Section){
        const auto* Q=Receiver.GetProcMeshSection(Section);
        if(!Q||Q->bEnableCollision||Q->ProcVertexBuffer.IsEmpty()||Q->ProcIndexBuffer.Num()!=Q->ProcVertexBuffer.Num())return All;
        const int32 N=Q->ProcVertexBuffer.Num();
        if(N%6||N>Detail::Triangles[Offset(Id)]*6)return All;
        for(int32 I=0;I<N;++I){
            const auto& V=Q->ProcVertexBuffer[I];
            if(V.UV3!=Stamp||Q->ProcIndexBuffer[I]!=uint32(I)||V.Position.ContainsNaN()||
                V.Position.Z>=4.1||V.Position.Z<=-2.75||FMath::Abs(V.Position.Y)>=8.3)return All;
        }
        Total+=N;
    }
    return Total==Detail::Triangles[Offset(Id)]*6?Before:All;
}

void Flash(AField& F)
{
    const auto* P=F.P.Get();
    if(!P||!P->Skins.IsValidIndex(P->Equipped)||!Printed(P->Skins[P->Equipped])||!Detail::Brightness(&F))return;
    Detail::Update(F.Weapon.Get(),Detail::Drive(&F,true));
}

void Sync(AField& F,int32& LastLight)
{
    const int Next=Detail::Brightness(&F);
    if(Next==LastLight)return;
    LastLight=Next;
    if(!Detail::Parent.IsValid())return;
    const auto State=Detail::Drive(&F);
    Detail::Update(F.Weapon.Get(),State);
    Detail::Update(F.DisplayGun.Get(),State);
    Detail::Update(F.ReloadMag.Get(),State);
    Detail::Update(Cast<UProceduralMeshComponent>(F.GetDefaultSubobjectByName(TEXT("Action"))),State);
    for(const auto& Part:F.VectorParts)Detail::Update(Part.Get(),State);
}

#if !UE_BUILD_SHIPPING
bool Inspect(UProceduralMeshComponent* Receiver,int Id,bool Shaded,int Motion)
{
    if(!Receiver||!Printed(Id)||Receiver->GetNumSections()<3)return false;
    const int32 Core=ReceiverSections(*Receiver,Id);
    int Seals=0,Paint=0;
    auto Reject=[&](const TCHAR* Why,int32 Section=INDEX_NONE){
        UE_LOG(LogTemp,Display,TEXT("Tideplate inspection %s mesh=%s id=%d section=%d core=%d total=%d seals=%d paint=%d shaded=%d motion=%d"),
            Why,*GetNameSafe(Receiver),Id,Section,Core,Receiver->GetNumSections(),Seals,Paint,int(Shaded),Motion);
        return false;
    };
    if(Core!=Receiver->GetNumSections()-(Shaded?1:6))return Reject(TEXT("seal geometry"));
    for(int32 I=0;I<Receiver->GetNumSections();++I){
        auto* M=Cast<UMaterialInstanceDynamic>(Receiver->GetMaterial(I));
        const auto* Geometry=Receiver->GetProcMeshSection(I);
        if(!M||!Geometry||Geometry->ProcVertexBuffer.IsEmpty())continue;
        if(Shaded&&M->GetBaseMaterial()==Detail::Parent.Get()){
            if(!Detail::Masks[Offset(Id)].IsValid()||M->K2_GetTextureParameterValue(TEXT("TideStencil"))!=Detail::Masks[Offset(Id)].Get())
                return Reject(TEXT("stencil"),I);
            if(Motion>=0&&FMath::RoundToInt(M->K2_GetVectorParameterValue(TEXT("TideDrive")).R)!=Motion)
                return Reject(TEXT("motion"),I);
            if(M->K2_GetScalarParameterValue(TEXT("TideSeal"))>.5f){
                if(Geometry->ProcIndexBuffer.Num()<3000||Geometry->bEnableCollision)return Reject(TEXT("indices or collision"),I);
                ++Seals;
            }else ++Paint;
        }
        if(!Shaded&&I>=Receiver->GetNumSections()-6&&Geometry->ProcIndexBuffer.Num()>=6)++Seals;
    }
    if(Shaded?Seals!=1||Paint==0:Seals!=6)return Reject(TEXT("coating"));
    return true;
}
#endif
}
#endif
