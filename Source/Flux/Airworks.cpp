#include "Airworks.h"
#include "Galleria.h"
#include "Arena.h"
#include "SkyCards.h"
#include "Field.h"
#include "FluxShapeData.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

namespace Airworks
{
bool Classic()
{
    static const bool Off=FParse::Param(FCommandLine::Get(),TEXT("ClassicAirworks"));
    return Off||Galleria::Classic();
}

namespace Casting
{
struct FFace
{
    FVector A,B,C;
    FColor Tint;
};
struct FMould
{
    TArray<FFace> Faces;
    bool Tried=false;
    void Read(int32 Type,int32 Part)
    {
        Tried=true;
        const TCHAR* const Names[]={TEXT("smelter"),TEXT("dynamo"),TEXT("brine")};
        const TCHAR* const End[]={TEXT(""),TEXT("_rotor"),TEXT("_trunk")};
        const FString Model=FString::Printf(TEXT("airworks_%s%s.tri"),Names[Type],End[Part]);
        const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/Model;
        const int64 Size=IFileManager::Get().FileSize(*Path);
        FString Raw;
        if(Size<=0||Size>512*1024||!FFileHelper::LoadFileToString(Raw,*Path))return;
        const int32 Counts[][3]={{3854,378,1036},{3926,306,1066},{3719,450,1066}};
        const int32 Expected=Counts[Type][Part];
        Faces.Reserve(Expected);
        const bool Good=FluxShapeData::ForEachFace(Raw.GetCharArray().GetData(),Raw.Len(),[&](FColor C,const FVector* V)
        {
            if(Faces.Num()>=Expected)return false;
            for(int32 J=0;J<3;++J)
            {
                const FVector& P=V[J];
                if(P.ContainsNaN())return false;
                if(Part==1)
                {
                    if(P.X < -1.71||P.X>3.21||P.Y*P.Y+P.Z*P.Z>57.01*57.01)return false;
                }
                else if(P.X<0.||P.X>15.51||FMath::Abs(P.Z)>85.||
                   P.Y<(Part==0?-151.:146.)||P.Y>(Part==0?155.:416.))return false;
            }
            if(((V[2]-V[0])^(V[1]-V[0])).SizeSquared()<=1.e-6)return false;
            // R255 encodes milk-glass, filaments and the arc tubes.
            const bool Lit=C.R==255;
            if(Lit&&C.G==250&&C.B==254)C=FColor(116,229,255);
            else if(Lit&&C.G==233&&C.B==174)C=FColor(215,248,255);
            else if(Lit&&C.G==184&&C.B==71)C=FColor(143,247,193);
            FColor Paint=FLinearColor::FromSRGBColor(C).ToFColor(false);
            Paint.A=Lit?189:15;
            Faces.Add(FFace{V[0],V[1],V[2],Paint});
            return true;
        });
        if(!Good||Faces.Num()!=Expected)Faces.Empty();
    }
};

static const TArray<FFace>& Bank(EBank Type,int32 Part)
{
    // Game-thread only. One immutable, bounded CPU template per shipped mesh.
    // Neither sections, dynamic materials nor gameplay references live here.
    static FMould Moulds[3][3];
    FMould& M=Moulds[int32(Type)][Part];
    if(!M.Tried)M.Read(int32(Type),Part);
    return M.Faces;
}

static FColor Pigment(const FVector& Q,FColor Color,bool Motor)
{
    if(Color.A>32)return Color;
    // Cavity patina in the unscaled casting space. Neutral turbine shading
    // leaves all moving blade highlights to the physical light direction.
    const double Front=FMath::Clamp((Q.X-2.)*.12,0.,1.);
    const double Foot=FMath::Clamp((24.-Q.Z)*.010,0.,1.);
    const double Heat=Motor?1.:.81+.23*Front-.16*Foot;
    // A little bounced light inside the hood retains blade separation at dusk.
    if(Motor)Color.A=38;
    Color.R=uint8(FMath::Clamp(Heat*Color.R+.5,0.,255.));
    Color.G=uint8(FMath::Clamp(Heat*Color.G+.5,0.,255.));
    Color.B=uint8(FMath::Clamp(Heat*Color.B+.5,0.,255.));
    return Color;
}

struct FInsert
{
    FProcMeshSection Mesh;
    int32 PrevA=INDEX_NONE,PrevB=INDEX_NONE;
    void Reserve(int32 Count)
    {
        Mesh.ProcIndexBuffer.Reserve(Count*3);
        Mesh.ProcVertexBuffer.Reserve(Count*9/4);
    }
    void CastRows(const TArray<FFace>& Data,const FSurvey& S,bool Motor)
    {
        const FVector Scale(S.Depth(),S.Size,S.Size);
        for(const auto& Face:Data)
        {
            const FVector A=Face.A*Scale,B=Face.B*Scale,C=Face.C*Scale;
            const FVector N=((C-A)^(B-A)).GetSafeNormal();
            const FVector U=((FMath::Abs(N.Z)>.97?FVector::ForwardVector:FVector::UpVector)^N).GetSafeNormal();
            const FVector V=N^U;
            const auto Vertex=[&](const FVector& P,FColor Tint)
            {
                const int32 J=Mesh.ProcVertexBuffer.AddDefaulted();
                FProcMeshVertex& Vert=Mesh.ProcVertexBuffer[J];
                Vert.Position=P;Vert.Normal=N;Vert.Tangent=FProcMeshTangent(U,false);
                Vert.Color=Tint;
                Vert.UV0=FVector2D((P|U)/150.,(P|V)/150.);
                Mesh.SectionLocalBox+=P;
                return J;
            };
            const FColor CA=Pigment(Face.A,Face.Tint,Motor),CC=Pigment(Face.C,Face.Tint,Motor);
            const auto& Buffer=Mesh.ProcVertexBuffer;
            const bool Same=PrevA!=INDEX_NONE&&Buffer[PrevA].Position==A&&Buffer[PrevB].Position==C
                &&Buffer[PrevA].Normal.Equals(N,1.e-8)&&Buffer[PrevA].Color==CA&&Buffer[PrevB].Color==CC;
            const int32 OldB=PrevB;
            if(!Same)PrevA=Vertex(A,CA);
            PrevB=Vertex(B,Pigment(Face.B,Face.Tint,Motor));
            Mesh.ProcIndexBuffer.Add(PrevA);Mesh.ProcIndexBuffer.Add(PrevB);
            Mesh.ProcIndexBuffer.Add(Same?OldB:Vertex(C,CC));
        }
    }
    UProceduralMeshComponent* Put(AActor* Owner,UMaterialInterface* Material,const FSurvey& S,const FQuat& Rotation,bool Motor)
    {
        auto* C=NewObject<UProceduralMeshComponent>(Owner);
        C->SetMobility(EComponentMobility::Movable);
        C->SetupAttachment(Owner->GetRootComponent());
        const FVector Base=Motor?FVector(S.HubX(),S.HubY(),S.Z):FVector(S.BaseX(),S.BaseY(),S.Z);
        C->SetRelativeLocationAndRotation(Base,Rotation);
        C->SetCanEverAffectNavigation(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetCastShadow(false);
        C->SetReceivesDecals(false);
        C->ComponentTags.Add(Motor?TEXT("AirworksRotor"):TEXT("AirworksCabinet"));
        Mesh.bEnableCollision=false;
        C->SetProcMeshSection(0,Mesh);
        C->SetMaterial(0,Material);
        // The cabinet gets the longer cutoff. Its asymmetric trunk offsets
        // its bounds origin. A loose impeller must never float by itself.
        C->SetCullDistance(float(Range(S.Size)+(Motor?0.:S.HalfWidth()+100.*S.Size)));
        C->RegisterComponent();
        return C;
    }
};
static FQuat Clocking(double Angle)
{
    return FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Angle));
}
bool SurveyWalls(FSchedule& Schedule,const TArray<Galleria::FSite>& Sites,const TArray<FFluxMapRect>& Parcels,
                        const TMap<int32,TArray<FTransform>>& Batches,int32 District,int32 Climate,
                        int32 SolidMask,int32 RoundMask,int32 MovingMask)
{
    constexpr int MaxRooms=96,MaxPieces=64000;
    TArray<FRoom> Rooms;
    if(Sites.Num()>MaxRooms)return false;
    double Low=DBL_MAX,High=-DBL_MAX;
    for(int32 J=0;J<Sites.Num();++J)
    {
        const Galleria::FSite& S=Sites[J];
        if(S.Shell==Galleria::EShell::Tram)continue;
        const FVector Axis=FRotator(0.,S.Yaw,0.).Vector();
        const int X=FMath::RoundToInt(Axis.X),Y=FMath::RoundToInt(Axis.Y);
        if(!Axis.Equals(FVector(X,Y,0.),.000001))continue;
        Rooms.Add(FRoom{{int(S.Shell),int(S.Kit),District,Climate,J,S.Height},
            S.Base.X,S.Base.Y,S.Base.Z,X,Y});
        Low=FMath::Min(Low,S.Base.Z+86.);
        High=FMath::Max(High,S.Base.Z+588.);
    }
    static_assert(Railhead::First==80&&Skyvault::First==104&&Skyvault::Count==128);
    if(District>=Railhead::First&&District<Skyvault::Count)
    {
        int Ordinal=Sites.Num();
        for(const auto& P:Parcels)
        {
            if(P.Kind!=2)continue;
            FRoom Room{};
            if(!Discover(District,Climate,Ordinal,P.Center.X,P.Center.Y,P.Center.Z,P.Half.X,P.Half.Y,Room))continue;
            if(Rooms.Num()>=MaxRooms)return false;
            ++Ordinal;
            Rooms.Add(Room);
            Low=FMath::Min(Low,Room.Z+86.);
            High=FMath::Max(High,Room.Z+Room.Place.Height);
        }
    }
    if(Rooms.IsEmpty())return false;
    Rooms.Sort([](const FRoom& A,const FRoom& B){return Before(A,B);});

    TArray<FStock> Stock;
    Stock.Reserve(2048);
    for(const auto& Group:Batches)
    {
        if(Group.Key&MovingMask)continue;
        const bool Solid=(Group.Key&SolidMask)&&!(Group.Key&RoundMask);
        for(const FTransform& T:Group.Value)
        {
            const FVector Half=T.GetScale3D().GetAbs()*50.;
            const FVector P=T.GetLocation();
            if(P.Z+Half.X+Half.Y+Half.Z<Low||P.Z-Half.X-Half.Y-Half.Z>High)continue;
            const FQuat& R=T.GetRotation();
            const FVector A=R.GetAxisX().GetAbs(),B=R.GetAxisY().GetAbs(),C=R.GetAxisZ().GetAbs();
            const FVector E=A*Half.X+B*Half.Y+C*Half.Z;
            if(P.Z+E.Z<Low||P.Z-E.Z>High)continue;
            if(Stock.Num()>=MaxPieces)return false; // never speculate past a truncated survey
            const bool Box=Solid&&C.Z>.999999&&FMath::Max(A.X,A.Y)>.999999&&FMath::Abs(A.X+A.Y-1.)<.000001;
            Stock.Add(FStock{P.X,P.Y,P.Z,E.X,E.Y,E.Z,Box});
        }
    }
    Schedule.Fit(Rooms.GetData(),Rooms.Num(),Stock);
    return Schedule.Count>0;
}
static void Aim(USpotLightComponent& Lens,const FSurvey& S)
{
    constexpr float Tones[][3]={{1.f,.48f,.16f},{.31f,1.f,.79f},{.46f,.78f,1.f}};
    const auto& H=Tones[int(S.Bank)];
    Lens.SetLightColor(FLinearColor(H[0],H[1],H[2]));
    // Wash from the top edge onto the gauge. The whole projected cone
    // ends at most 19 cm behind the face (walls here are >=47 cm thick).
    const double Size=FMath::Min(1.2,S.Size);
    const double Offset=95.*Size;
    const double Lateral=3.*Size;
    const FVector Origin(S.BaseX()+S.NX*Offset-S.NY*Lateral,
                         S.BaseY()+S.NY*Offset+S.NX*Lateral,S.Z+34.*Size);
    Lens.SetRelativeLocationAndRotation(Origin,FVector(-S.NX,-S.NY,-.31).Rotation());
    Lens.SetSourceRadius(float(9.*Size));
    Lens.SetSoftSourceRadius(float(14.*Size));
    Lens.SetAttenuationRadius(float(Offset+19.));
}
}

void FPlant::Build(AActor* Owner,const TArray<Galleria::FSite>& Sites,const TArray<FFluxMapRect>& Parcels,
                   const TMap<int32,TArray<FTransform>>& Batches,int32 District,int32 Climate,
                   int32 SolidMask,int32 RoundMask,int32 MovingMask)
{
    if(!Owner||!Owner->GetRootComponent()||Rows.Count)return;
    const bool Hide=Classic();
#if !UE_BUILD_SHIPPING
    if(Hide&&!FParse::Param(FCommandLine::Get(),TEXT("FluxAirworks")))return;
#else
    if(Hide)return;
#endif
    FSchedule Fit;
    if(!Casting::SurveyWalls(Fit,Sites,Parcels,Batches,District,Climate,SolidMask,RoundMask,MovingMask))return;
#if !UE_BUILD_SHIPPING
    Study=Fit;
    if(Hide)return;
#endif
    auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_Quiet|LOAD_NoWarn);
    if(!Finish)return;
    for(int32 K=0;K<Fit.Count;++K)
    {
        const FSurvey& S=Fit.Slots[K];
        const auto& Body=Casting::Bank(S.Bank,0);
        const auto& Rotor=Casting::Bank(S.Bank,1);
        if(Body.IsEmpty()||Rotor.IsEmpty()||(S.Long&&Casting::Bank(S.Bank,2).IsEmpty()))continue;
        const int32 I=Rows.Count;
        const int32 Cost=Faces(S.Bank,S.Long);
        if(Rows.Triangles+Cost>FaceBudget)continue;
        FBanks& Unit=Units[I];
        Unit.Frame=FVector(S.NX,S.NY,0.).Rotation().Quaternion();
        Casting::FInsert Enclosure,Motor;
        Enclosure.Reserve(Cost-Rotor.Num());
        Motor.Reserve(Rotor.Num());
        Enclosure.CastRows(Body,S,false);
        if(S.Long)Enclosure.CastRows(Casting::Bank(S.Bank,2),S,false);
        Motor.CastRows(Rotor,S,true);
        if(Enclosure.Mesh.ProcIndexBuffer.Num()+Motor.Mesh.ProcIndexBuffer.Num()!=Cost*3)continue;
        Unit.Body=Enclosure.Put(Owner,Finish,S,Unit.Frame,false);
        Unit.Fan=Motor.Put(Owner,Finish,S,Unit.Frame*Casting::Clocking(FGovernor::Starting(S,I)),true);
        Rows.Slots[Rows.Count++]=S;
        Rows.Triangles+=Cost;
    }
    Drive.Start(Rows);
    for(int I=0;I<LampCount&&I<Rows.Count;++I)
    {
        auto* L=NewObject<USpotLightComponent>(Owner);
        L->SetupAttachment(Owner->GetRootComponent());
        L->SetMobility(EComponentMobility::Movable);
        L->ComponentTags.Add(TEXT("AirworksWash"));
        L->SetVisibility(false);
        L->SetIntensity(0.f);
        L->SetVolumetricScatteringIntensity(0.f);
        L->SetSpecularScale(.18f);
        L->SetCastShadows(false);
        L->SetInnerConeAngle(16.f);
        L->SetOuterConeAngle(36.f);
        L->SetAttenuationRadius(134.f);
        L->SetMaxDrawDistance(1850.f);
        L->RegisterComponent();
        Beams[I].Lens=L;
    }
}
void FPlant::Step(UWorld* World,float Dt)
{
    if(!Rows.Count||!World||Dt<=0.f)return;
    auto* PC=World->GetFirstPlayerController();
    const auto* Field=PC?Cast<AField>(PC->GetPawn()):nullptr;
    if(!Field||!Field->Eye)return;
    const FVector Eye=Field->Eye->GetComponentLocation();
    const FVector Axis=Field->Eye->GetForwardVector();
    const FView View{Eye.X,Eye.Y,Eye.Z,Axis.X,Axis.Y,Axis.Z};
    const double Scale=FMath::Clamp(double(Field->OutputCab.Applied.Flash)/100.,0.,1.);
    Drive.Advance(Rows,View,Dt,Field->Tune[6]>.5f,Scale,
        [this](int I,double Angle)
        {
            if(auto* Fan=Units[I].Fan.Get())
                Fan->SetRelativeRotation(Units[I].Frame*Casting::Clocking(Angle));
        },
        [this](int K,int I,double Level)
        {
            FBeam& Beam=Beams[K];
            if(auto* Light=Beam.Lens.Get())
            {
                const FSurvey& S=Rows.Slots[I];
                if(Beam.Mount!=I)
                {
                    Casting::Aim(*Light,S);
                    Beam.Mount=I;
                }
                const double Amount=FMath::Min(1.2,S.Size);
                Light->SetIntensity(float(90.*Amount*Amount*Level));
                Light->SetVisibility(Level>0.);
            }
        });
}
}
