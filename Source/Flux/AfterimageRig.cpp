#include "AfterimageRig.h"
#include "Field.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace Afterimage
{
namespace Animation
{
struct FJointKey
{
    int16 X,Y,Z,QX,QY,QZ,QW;
    FVector Position() const {return FVector(X*.01,Y*.01,Z*.01);}
    FQuat Rotation() const {return FQuat(QX/32767.,QY/32767.,QZ/32767.,QW/32767.).GetNormalized();}
};
struct FClip
{
    const FJointKey* Data;
    int32 Frames;
    float Duration;
};
#include "AfterimageMotion.inl"
#include "SolsticeMotion.inl"
#include "FurnaceMotion.inl"
#include "FireflyMotion.inl"
#include "SunprintMotion.inl"
static_assert(UE_ARRAY_COUNT(SunprintMesh0)==JointCount && UE_ARRAY_COUNT(SunprintMesh1)==JointCount);
static_assert(UE_ARRAY_COUNT(SunprintClips)==2 && UE_ARRAY_COUNT(SunprintClips[0])==3);
static_assert(UE_ARRAY_COUNT(FoxbellMesh0)==JointCount && UE_ARRAY_COUNT(FoxbellMesh1)==JointCount);
static_assert(UE_ARRAY_COUNT(FoxbellClips)==2 && UE_ARRAY_COUNT(FoxbellClips[0])==3);
static_assert(UE_ARRAY_COUNT(FoundryMesh0)==JointCount && UE_ARRAY_COUNT(FoundryMesh1)==JointCount);
static_assert(UE_ARRAY_COUNT(FoundryClips)==2 && UE_ARRAY_COUNT(FoundryClips[0])==3);
static_assert(UE_ARRAY_COUNT(SolMesh0)==JointCount && UE_ARRAY_COUNT(SolMesh1)==JointCount);
static_assert(UE_ARRAY_COUNT(SolClips)==2 && UE_ARRAY_COUNT(SolClips[0])==3);
static_assert(UE_ARRAY_COUNT(Parents)==JointCount && UE_ARRAY_COUNT(Mesh0)==JointCount && UE_ARRAY_COUNT(Mesh1)==JointCount);
}
const TCHAR* Mesh(int32 Pilot,int32 Joint)
{
    if(!Available(Pilot)||Joint<0||Joint>=JointCount)return TEXT("");
    if(Pilot>=20)return Pilot==20?Animation::SunprintMesh0[Joint]:Animation::SunprintMesh1[Joint];
    if(Pilot>=18)return Pilot==18?Animation::FoxbellMesh0[Joint]:Animation::FoxbellMesh1[Joint];
    if(Pilot>=16)return Pilot==16?Animation::FoundryMesh0[Joint]:Animation::FoundryMesh1[Joint];
    if(Pilot>=14)return Pilot==14?Animation::SolMesh0[Joint]:Animation::SolMesh1[Joint];
    return Pilot==12?Animation::Mesh0[Joint]:Animation::Mesh1[Joint];
}
void Pose(int32 Pilot,EMove Move,float Seconds,FTransform* Out)
{
    if(!Out)return;
    if(!Available(Pilot)||int32(Move)>2||!FMath::IsFinite(Seconds))
    {
        for(int32 J=0;J<JointCount;++J)Out[J]=FTransform::Identity;
        return;
    }
    const int32 M=int32(Move);
    const auto& C=Pilot<14?Animation::Clips[Pilot-12][M]:
        Pilot<16?Animation::SolClips[Pilot-14][M]:
        Pilot<18?Animation::FoundryClips[Pilot-16][M]:
        Pilot<20?Animation::FoxbellClips[Pilot-18][M]:Animation::SunprintClips[Pilot-20][M];
    const double Time=FMath::Fmod(double(FMath::Max(Seconds,0.f)),double(C.Duration))*C.Frames/C.Duration;
    const int32 Frame=FMath::Min(C.Frames-1,int32(FMath::FloorToInt(Time)));
    const double T=Time-Frame;
    const auto* A=C.Data+Frame*JointCount;
    const auto* B=C.Data+((Frame+1)%C.Frames)*JointCount;
    for(int32 J=0;J<JointCount;++J)
    {
        const FQuat Q=FQuat::FastLerp(A[J].Rotation(),B[J].Rotation(),T).GetNormalized();
        const FTransform Local(Q,FMath::Lerp(A[J].Position(),B[J].Position(),T));
        const int32 Parent=Animation::Parents[J];
        Out[J]=Parent<0?Local:Local*Out[Parent];
    }
}

void FPresentation::Hide()
{
    if(Last==INDEX_NONE)return;
    for(auto& Ref:Part)if(auto* C=Ref.Get())C->SetVisibility(false);
    Last=INDEX_NONE;
}
void FPresentation::Update(AField& F,int32 Pilot,TWeakObjectPtr<UProceduralMeshComponent>& Drive,int32& Mechanism)
{
    if(!Available(Pilot)){Hide();return;}
    const bool Changed=Pilot!=Last;
    FTransform Sockets[JointCount];
    Pose(Pilot,EMove::Deck,F.Tune[6]>.5f?F.Clock:0.f,Sockets);
    // Body is the display receiver. The original deck drive carries the
    // articulated head and returns to Lyra or Beryl when browsing back.
    for(int32 J=Head;J<=Waist;++J)
    {
        auto& Ref=J==Head?Drive:Part[J];
        const bool Create=!Ref.IsValid();
        if(Create)
        {
            auto* New=NewObject<UProceduralMeshComponent>(&F);
            New->SetupAttachment(F.DisplayGun);
            New->SetCanEverAffectNavigation(false);
            New->SetGenerateOverlapEvents(false);
            New->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            New->SetCastShadow(false);
            New->RegisterComponent();
            Ref=New;
        }
        auto* C=Ref.Get();
        if(Create||Changed)
        {
            static const TCHAR* const Stand[]={TEXT("echo_stand"),TEXT("ferris_stand"),TEXT("kora_stand"),TEXT("vale_stand"),TEXT("juno_stand"),TEXT("cairn_stand"),TEXT("rill_stand"),TEXT("orris_stand"),TEXT("suri_stand"),TEXT("kest_stand")};
            static_assert(UE_ARRAY_COUNT(Stand)==10);
            const TCHAR* Name=J==Waist?Stand[Pilot-12]:Mesh(Pilot,J);
            FluxLoadMesh(C,Name);
        }
        if(!C->IsVisible())C->SetVisibility(true);
        C->SetRelativeTransform(J==Waist?FTransform::Identity:Sockets[J]);
    }
    Mechanism=Last=Pilot;
}
}
