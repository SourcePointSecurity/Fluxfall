#include "ChannelLife.h"
#include "TidepoolMotion.h"
#include "Breakshore.h"
#include "Field.h"
#include "Fathom.h"
#include "FluxShapeData.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// Distant channels submit nothing. Only the nearest school gets a single
// section, one material, one bounded upload, and no actor or collision tick.
namespace ChannelLife
{
namespace Studio
{
struct FFace
{
    FVector P[3];
    FVector Normal,Tangent;
    FVector2D UV[3];
    FColor Swatch;
};
struct FGuide
{
    TArray<FFace> Mesh[3][Limbs];
    int Total[3]{};
    bool Ready=false;
    FGuide()
    {
        static const TCHAR* Family[]={TEXT("sailfish"),TEXT("courier"),TEXT("kingfisher")};
        static const TCHAR* Leaf[]={TEXT(""),TEXT("_port"),TEXT("_star"),TEXT("_stern")};
        for(int I=0;I<3;++I)for(int J=0;J<Limbs;++J){
            auto& Group=Mesh[I][J];
            const int Expected=Faces[I][J];
            const auto Path=FPaths::ProjectContentDir()/TEXT("Models")/
                FString::Printf(TEXT("pool_%s%s.tri"),Family[I],Leaf[J]);
            FString Text;
            if(!FFileHelper::LoadFileToString(Text,*Path)||Text.Len()>140000)return;
            Group.Reserve(Expected);
            const bool OK=FluxShapeData::ForEachFace(Text.GetCharArray().GetData(),Text.Len(),
                [&](FColor Paint,const FVector* Points){
                if(Group.Num()>=Expected)return false;
                auto& Face=Group.AddDefaulted_GetRef();
                Face.Normal=((Points[2]-Points[0])^(Points[1]-Points[0])).GetSafeNormal();
                Face.Tangent=(Points[1]-Points[0]).GetSafeNormal();
                if(!Face.Tangent.IsNormalized()||!Face.Normal.IsNormalized())return false;
                const auto Cross=Face.Normal^Face.Tangent;
                const auto Hue=(uint32(Paint.R)<<16)|(uint32(Paint.G)<<8)|Paint.B;
                Face.Swatch=FLinearColor::FromSRGBColor(Paint).ToFColor(false);
                Face.Swatch.A=Hue==0x7debef?160:Hue==0xeca843?96:J>0&&I!=1?64:32;
                for(int V=0;V<3;++V){
                    const auto& P=Points[V];
                    if(P.ContainsNaN()||P.GetAbsMax()>57.)return false;
                    Face.P[V]=P;
                    Face.UV[V]={double(P|Face.Tangent)*.071,double(P|Cross)*.071};
                }
                return true;
            });
            if(!OK||Group.Num()!=Expected)return;
            Total[I]+=Expected;
        }
        Ready=true;
    }
};
static const FGuide& Wildlife(){
    static const FGuide Kit;
    return Kit;
}
static FQuat Rotate(FJoint Spot){
    return FRotator(Spot.Pitch,Spot.Yaw,Spot.Roll).Quaternion();
}
static FVector Point(FJoint Spot){return FVector(Spot.X,Spot.Y,Spot.Z);}
}

struct FFlock
{
    FMotion Movement;
    TWeakObjectPtr<UProceduralMeshComponent> Shape;
    TArray<FVector> V,N;
    TArray<FProcMeshTangent> Grain;
    int Water=0,District=-1,Count=0;
    bool Built=false,Calm=false,Local=false;
    double Next=0.;
#if !UE_BUILD_SHIPPING
    int Uploads=0,Hops=0;
    double Peak=0.;
#endif
    int Nearby(const Breakshore::FSite& Sites,const FVector& At)const
    {
        // Hysteresis prevents constant rebuilds when two channels meet.
        const bool Was=Sites.Channels.IsValidIndex(Movement.Seat);
        if(Was&&FVector::DistSquared2D(Sites.Channels[Movement.Seat].Origin,At)<1730.*1730.)
            return Movement.Seat;
        int Found=-1;
        double Best=Was?2650.*2650.:2340.*2340.;
        for(int I=0;I<Sites.Channels.Num();++I){
            const double Delta=FVector::DistSquared2D(Sites.Channels[I].Origin,At);
            if(Delta<Best){Best=Delta;Found=I;}
        }
        return Found;
    }
    void Place(const Breakshore::FChannel& Lane,UProceduralMeshComponent& Show)
    {
        const auto& Kit=Studio::Wildlife();
        const int Size=Kit.Total[Water-1]*Count*3;
        TArray<int32> Index;
        TArray<FVector2D> UV;
        TArray<FColor> Paint;
        V.Reset(Size);N.Reset(Size);Grain.Reset(Size);
        if(!Built){Index.Reserve(Size);UV.Reserve(Size);Paint.Reserve(Size);}
        const auto Base=Lane.Forward.Rotation().Quaternion();
        for(int I=0;I<Count;++I){
            const auto Pose=Movement.At(Water,District,I,Calm);
            const auto Origin=Lane.Origin+Base.RotateVector(Studio::Point(Pose.Body));
            const auto Parent=Base*Studio::Rotate(Pose.Body);
            for(int J=0;J<Limbs;++J){
                const auto Part=Pose.Part[J];
                const auto Pivot=Studio::Point(Part);
                const auto Spin=Parent*Studio::Rotate(Part);
                const auto Pin=Origin+Parent.RotateVector(Pivot)*Pose.Scale;
                const auto Offset=Pin-Spin.RotateVector(Pivot)*Pose.Scale;
                for(const auto& Face:Kit.Mesh[Water-1][J]){
                    const auto Light=Spin.RotateVector(Face.Normal);
                    const auto Texture=Spin.RotateVector(Face.Tangent);
                    for(int K=0;K<3;++K){
                        if(!Built){
                            Index.Add(V.Num());
                            UV.Add(Face.UV[K]);
                            Paint.Add(Face.Swatch);
                        }
                        V.Add(Offset+Spin.RotateVector(Face.P[K])*Pose.Scale);
                        N.Add(Light);
                        Grain.Emplace(Texture,false);
                    }
                }
            }
        }
        if(!Built){
            Show.CreateMeshSection(0,V,Index,N,UV,Paint,Grain,false);
            Built=Show.IsRegistered();
        }else Show.UpdateMeshSection(0,V,N,{},{},Grain);
#if !UE_BUILD_SHIPPING
        ++Uploads;
#endif
    }
};
TSharedPtr<FFlock> Build(AActor* Along,const Breakshore::FSite& Sites)
{
    const int Quality=FluxAir::Mode();
    const int Region=Breakshore::Coast(Sites.District);
    if(!Region||!IsValid(Along)||!Along->GetRootComponent()||Sites.Channels.IsEmpty()||
       Quality==0||Quality==3||FParse::Param(FCommandLine::Get(),TEXT("QuietPools")))return nullptr;
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Fairwind.M_Fairwind"),nullptr,LOAD_NoWarn);
    if(!Paint||!Studio::Wildlife().Ready)return nullptr;
    auto School=MakeShared<FFlock>();
    auto* M=NewObject<UProceduralMeshComponent>(Along,NAME_None,RF_Transient);
    // Register the empty component now. Its owner keeps it alive until the
    // first approach even when an operator spends minutes inland.
    M->SetupAttachment(Along->GetRootComponent());
    M->SetMobility(EComponentMobility::Movable);
    M->SetCanEverAffectNavigation(false);
    M->SetGenerateOverlapEvents(false);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetCastShadow(Quality==2);
    M->SetReceivesDecals(false);
    M->SetVisibleInRayTracing(false);
    M->SetMaterial(0,Paint);
    M->ComponentTags.Add(TEXT("Tidepool"));
    M->RegisterComponent();
    M->SetVisibility(false);
    School->Shape=M;
    School->Count=Actors(Region,Quality==1);
    School->Water=Region;School->District=Sites.District;
    return School;
}
void Gather(const TSharedPtr<FFlock>& Flock,const Breakshore::FSite& Sites,const AField& F,double Time)
{
    if(!Flock||Time<Flock->Next||Flock->District!=Sites.District)return;
    auto* M=Flock->Shape.Get();
    if(!M)return;
    auto& S=*Flock;
    const auto Here=F.GetActorLocation();
    const int Seat=S.Nearby(Sites,Here);
    const bool Still=F.Tune[6]<=.5f;
    const bool Same=Seat==S.Movement.Seat;
    const bool Hidden=Seat<0;
    S.Next=Time+(Hidden?.123:Still?.084:S.Count==1?.066:1./30.)-1.e-6;
    if(!S.Movement.Update(Time,Seat,Still)){
        if(S.Local){M->SetVisibility(false);S.Local=false;}
        return;
    }
    if(Same&&Still&&S.Calm&&S.Local)return;
#if !UE_BUILD_SHIPPING
    const auto Begin=FPlatformTime::Seconds();
#endif
    const auto& Lane=Sites.Channels[Seat];
    if(!Still&&F.GetVelocity().SizeSquared2D()>168.*168.&&FVector::DistSquared2D(Here,Lane.Origin)<297.*297.)
        S.Movement.Disturb(Seat);
    S.Calm=Still;
    S.Place(Lane,*M);
    if(!S.Local){M->SetVisibility(true);S.Local=true;}
#if !UE_BUILD_SHIPPING
    S.Peak=FMath::Max(S.Peak,(FPlatformTime::Seconds()-Begin)*1000000.);
#endif
}
void Scatter(const TSharedPtr<FFlock>& Flock,int Channel)
{
    if(!Flock||Flock->Calm||!Flock->Local)return;
    const bool Moved=Flock->Movement.Disturb(Channel);
#if !UE_BUILD_SHIPPING
    if(Moved)++Flock->Hops;
#else
    (void)Moved;
#endif
}
#if !UE_BUILD_SHIPPING
bool Observe(const TSharedPtr<FFlock>& Flock,int Channel,FVector& Target)
{
    if(!Flock||!Flock->Local||!Flock->Built||Flock->Movement.Seat!=Channel||Flock->V.IsEmpty())return false;
    const int Body=3*Studio::Wildlife().Mesh[Flock->Water-1][0].Num();
    if(Body<=0||Body>Flock->V.Num())return false;
    FBox Bounds(ForceInit);
    for(int I=0;I<Body;++I)Bounds+=Flock->V[I];
    Target=Bounds.GetCenter();
    return !Target.ContainsNaN();
}
bool Review(const TSharedPtr<FFlock>& Flock,int Channel,bool Quiet,int& Triangles,int& Movements,double& Worst)
{
    if(!Flock||!Flock->Built||!Flock->Local||Flock->Calm!=Quiet||Flock->Movement.Seat!=Channel)return false;
    const auto& S=*Flock;
    auto* M=S.Shape.Get();
    if(!M||!M->IsRegistered()||!M->IsVisible()||M->IsCollisionEnabled()||M->GetGenerateOverlapEvents()||
       M->GetNumSections()!=1||!M->GetMaterial(0)||M->GetMaterial(0)->GetName()!=TEXT("M_Fairwind"))return false;
    const auto* Mesh=M->GetProcMeshSection(0);
    Triangles=S.Count*Studio::Wildlife().Total[S.Water-1];
    Movements=S.Hops;
    Worst=S.Peak;
    if(!Mesh||Mesh->bEnableCollision||Mesh->ProcIndexBuffer.Num()!=Triangles*3||S.V.Num()!=Triangles*3||
       S.N.Num()!=S.V.Num()||Mesh->ProcVertexBuffer.Num()!=S.V.Num()||S.Uploads<(Quiet?1:3))return false;
    for(int K=0;K<S.V.Num();++K)if(S.V[K].ContainsNaN()||!S.N[K].IsNormalized())return false;
    return true;
}
#endif
}
