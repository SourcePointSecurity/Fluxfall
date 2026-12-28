#include "SummitVisual.h"
#include "OpalScore.h"
#include "Field.h"
#include "RailArt.h"
#include "SummitParts.h"
#include "KeeperParts.h"
#include "TideParts.h"
#include "CustodianParts.h"
#include "OpalParts.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace SummitVisual
{
namespace Detail
{
static FVector WorldPoint(const FHostile& B,SummitAct::V Point)
{
    return B.Pos+FRotator(0,B.Turn,0).RotateVector(FVector(Point.X,Point.Y,Point.Z)*B.Scale);
}
static SummitAct::FState Read(const FHostile& B)
{
    SummitAct::FState I;
    I.Kind=B.Type;I.Phase=B.CrownPhase;I.Tell=B.CrownTell;
    I.Lit=B.CrownLit;I.Broken=B.CrownBroken;
    I.Strike=B.Strike;I.Charge=B.CrownTellTime;I.Open=B.CrownOpen;I.Flash=B.Flash;
    I.Step=B.Phase;I.Stride=B.Stride;
    return I;
}
static const SummitAct::FPose& AtRest(const FHostile& B)
{
    // Immutable spawn samples support queries made before the visual bind.
    struct FDefaults
    {
        SummitAct::FPose P[3];
        FDefaults()
        {
            for(int N=0;N<3;++N)
            {
                SummitAct::FState I;
                I.Kind=SummitAct::Nacre+N;
                SummitAct::Solve(I,P[N],0);
            }
        }
    };
    static const FDefaults Fallback;
    return Fallback.P[B.Type-SummitAct::Nacre];
}
static void UpdateSignal(FRig& R,const SummitAct::FState& I,int N,bool Bespoke)
{
    auto* MID=R.Lamps[N].Get();
    if(!MID)return;
    const auto Lamp=Bespoke?CustodianRig::Lamp(I,R.Pose,N):SummitAct::Signal(I,R.Pose,N);
    const int Code=1+Lamp.Tone*128+Lamp.Level;
    if(R.Code[N]==Code)return;
    R.Code[N]=Code;
    MID->SetVectorParameterValue(TEXT("Color"),FLinearColor(Lamp.Color.X,Lamp.Color.Y,Lamp.Color.Z));
}
}
bool Bound(const FHostile& B)
{
    return B.CrownRig.IsValid()&&IsValid(B.Actor)&&!B.Actor->IsActorBeingDestroyed();
}
FVector Target(const FHostile& B,int32 Slot)
{
    if(Slot<0||Slot>2||!SummitAct::Parts(B.Type))return B.At(164);
    const auto& P=Bound(B)?B.CrownRig->Pose:Detail::AtRest(B);
    return Detail::WorldPoint(B,P.Target[Slot]);
}
FVector Muzzle(const FHostile& B,int32 Slot)
{
    if(Slot<0||Slot>2||!SummitAct::Parts(B.Type))return B.At(164);
    const auto& P=Bound(B)?B.CrownRig->Pose:Detail::AtRest(B);
    return Detail::WorldPoint(B,P.Muzzle[Slot]);
}
bool Body(const FHostile& B,int32 I,FVector& At,float& Radius)
{
    if(I<0||!SummitAct::Parts(B.Type))return false;
    const auto& P=Bound(B)?B.CrownRig->Pose:Detail::AtRest(B);
    if(I>=P.Bodies)return false;
    At=Detail::WorldPoint(B,P.Body[I].P);
    Radius=P.Body[I].R*B.Scale;
    return true;
}
void Pose(AField& F,FHostile& B,float Dt,float Speed)
{
    if(!Bound(B))return;
    auto& R=*B.CrownRig;
    const bool Wheels=B.Type==SummitAct::Anvil&&!(B.CrownFight&&B.CrownFight->Atlas);
    B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/210.f,0.f,1.f),Dt,13.f);
    B.Phase+=Dt*Speed*(Wheels?1.f/64.f:.035f)/FMath::Max(B.Scale,.01f);
    B.Actor->SetActorTransform(FTransform(FRotator(0,B.Turn,0),B.Pos,FVector(B.Scale)));
    const FVector Focus=B.Wind>0?B.Lock:F.GetActorLocation();
    const float Pitch=FMath::Clamp(float((Focus-B.At(211)).Rotation().Pitch),-14.f,14.f);
    R.Aim=FMath::FInterpTo(R.Aim,Pitch,Dt,9.f);
    auto I=Detail::Read(B);
    I.Age=F.Age;I.Aim=R.Aim;
    if(B.CrownFight&&B.CrownFight->Keeper&&R.Pieces==BellKeeper::Parts)BellKeeper::Pose(I,R.Pose,Dt);
    else if(B.CrownFight&&B.CrownFight->Atlas)
    {
        const auto& C=B.CrownFight->Beat;
        CustodianRig::Move(I,R.Pose,Dt,C);
    }
    else if(B.CrownFight&&B.CrownFight->Regalia)
    {
        const auto& Beat=B.CrownFight->Beat;
        if(Beat.Live())
        {
            const float Until=OpalScore::Release(Beat,OpalScore::Showing(Beat))-(Beat.Length-Beat.Left);
            if(Until>0&&Until<.61f)
            {
                I.Charge=SummitAct::Ease(1-Until/.61f);
                I.Lit=Beat.Live();I.Tell=Beat.Move;
            }
            else if(B.Strike>0)I.Lit=Beat.Live();
        }
        const float Fold=Beat.Play==SummitDuel::EPlay::Shift?SummitAct::Wave(Beat.U()*SummitAct::Half):0.f;
        OpalAct::Conduct(I,R.Pose,Dt,Fold);
    }
    else if(B.CrownFight&&B.CrownFight->Grown)TideGarden::Animate(I,R.Pose,Dt);
    else SummitAct::Solve(I,R.Pose,Dt);
    for(int N=0;N<R.Pieces;++N)
    {
        const auto& J=R.Pose.J[N];
        R.Part[N]->SetRelativeTransform(FTransform(FRotator(J.Pitch,J.Yaw,J.Roll),FVector(J.P.X,J.P.Y,J.P.Z),FVector(J.X,J.Y,J.Z)));
        if(SummitAct::Channel(N)>=0)Detail::UpdateSignal(R,I,N,B.CrownFight&&B.CrownFight->Atlas);
    }
}
bool Bind(AField& F,FHostile& B)
{
    const bool Keeper=B.CrownFight&&B.CrownFight->Keeper;
    const bool Grown=B.CrownFight&&B.CrownFight->Grown;
    const bool Choir=B.CrownFight&&B.CrownFight->Regalia;
    const bool Bespoke=B.CrownFight&&B.CrownFight->Atlas;
    const int Count=Bespoke?CustodianRig::Count(B.Type):Choir?OpalAct::Count(0):Grown?TideGarden::Count(B.Type):Keeper?BellKeeper::Parts:SummitAct::Parts(B.Type);
    const auto Piece=[&](int N)->const TCHAR*
    {
        return Bespoke?CustodianParts::Key(B.Type,N):Choir?OpalParts::Key(0,N):Grown?TideParts::Key(B.Type,N):Keeper?BellKeeper::Art[N]:SummitParts::Key(B.Type,N);
    };
    if(!Count||!IsValid(B.Actor)||!B.Actor->GetRootComponent())return false;
    if(B.CrownRig)return Bound(B);
    auto R=MakeShared<FRig>();
    R->Pieces=Count;
    const bool Nacre=B.Type==SummitAct::Nacre,Anvil=B.Type==SummitAct::Anvil;
    const FLinearColor Trim=Bespoke?(Nacre?FLinearColor(.29f,1.f,.77f):Anvil?FLinearColor(1.f,.19f,.64f):
        FLinearColor(1.f,.36f,.16f)):Choir?FLinearColor(.38f,.97f,.91f):Grown?(Nacre?FLinearColor(.15f,.96f,.82f):Anvil?
        FLinearColor(1.f,.44f,.09f):FLinearColor(.55f,.31f,1.f)):Nacre?FLinearColor(.25f,.96f,1.f):Anvil?FLinearColor(1.f,.34f,.07f):FLinearColor(.58f,.38f,1.f);
    for(int N=0;N<Count;++N)
    {
        auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
        R->Part[N]=M;M->SetupAttachment(B.Actor->GetRootComponent());
        const FString Name=Piece(N);
        const bool Dynamic=SummitAct::Channel(N)>=0;
        int Match=INDEX_NONE;
        if(!Dynamic)for(int J=0;J<N;++J)
            if(Name.Equals(Piece(J),ESearchCase::CaseSensitive)){Match=J;break;}
        if(Match!=INDEX_NONE)
        {
            M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetCanEverAffectNavigation(false);
            M->SetGenerateOverlapEvents(false);
            auto* From=R->Part[Match];
            for(int S=0;S<From->GetNumSections();++S)
            {
                M->SetProcMeshSection(S,*From->GetProcMeshSection(S));
                M->SetMaterial(S,From->GetMaterial(S));
            }
        }
        else R->Lamps[N]=RailArt::Load(M,Name,Trim,0,true);
        if(!M->GetNumSections()||(Dynamic&&!R->Lamps[N].IsValid()))
        {
            UE_LOG(LogTemp,Warning,TEXT("Summit missing part %s"),*Name);
            for(int J=0;J<=N;++J)R->Part[J]->DestroyComponent();
            return false;
        }
        M->SetCastShadow(Bespoke?CustodianRig::Shadow(B.Type,N):N<=5||(N>=9&&N<15)||(Anvil&&N>=15&&N<=16)||(Nacre&&(N==21||N==22)));
        R->Sections+=M->GetNumSections();
        for(int J=0;J<M->GetNumSections();++J)R->Triangles+=M->GetProcMeshSection(J)->ProcIndexBuffer.Num()/3;
    }
    B.CrownRig=R;
    // Stock hitscan and VectorFire upgrade near-Core shots even behind a
    // shutter. During these activities SummitCombat::Sample owns all crits.
    B.Core=(B.CrownFight&&(B.CrownFight->Estuary||B.CrownFight->Cantor||B.CrownFight->Passage))?nullptr:R->Part[1];
    B.Limb[0]=R->Part[9];B.Limb[1]=R->Part[Grown?(Anvil?20:18):Anvil?11:12];
    B.Limb[2]=R->Part[2];B.Limb[3]=R->Part[3];
    Pose(F,B,0,0);
    for(int N=0;N<Count;++N)R->Part[N]->RegisterComponent();
    return true;
}
}
