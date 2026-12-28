#include "MaelVisual.h"
#include "Field.h"
#include "RailArt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace MaelVisual
{
namespace Detail
{
constexpr int K=11,H=21;
static const TCHAR* Key(bool Kraken,int N)
{
    if(Kraken)
    {
        static const TCHAR* const Hull[]={TEXT("hull"),TEXT("pilot"),TEXT("turbine"),TEXT("mantle")};
        static const TCHAR* const Leg[]={TEXT("leg"),TEXT("shin"),TEXT("foot")};
        if(N<4)return Hull[N];
        if(N<16)return Leg[(N-4)%3];
        if(N<28)return (N-16)%6==5?TEXT("siphon"):TEXT("hose");
        if(N<36)return TEXT("streamer");
        return N<38?TEXT("fang"):TEXT("fin");
    }
    static const TCHAR* const Arms[]={TEXT("leg"),TEXT("shin"),TEXT("foot")};
    if(N<2)return N?TEXT("heart"):TEXT("hull");
    if(N<8)return Arms[(N-2)%3];
    if(N<26)return (N-8)%6==5?TEXT("jaw"):(N-8)%6==4?TEXT("skull"):TEXT("neck");
    if(N<30)return TEXT("tail");
    return (N&1)?TEXT("talon"):TEXT("arm");
}
static int Channel(bool Kraken,int N)
{
    if(Kraken)return N==21?0:N==27?1:N==1?2:N==2?3:INDEX_NONE;
    return N==12?0:N==18?1:N==24?2:N==1?3:INDEX_NONE;
}
static FVector Global(const FHostile& B,const MaelKinetics::V3& V)
{
    return B.Pos+FRotator(0,B.Turn,0).RotateVector(FVector(V.X,V.Y,V.Z)*B.Scale);
}
static void Cue(FRig& R,const MaelKinetics::FState& Input,int N)
{
    auto* MID=R.Lamps[N].Get();
    if(!MID)return;
    const int C=Channel(Input.Kraken,N);
    if(C<0)return;
    const bool Pilot=C==(Input.Kraken?2:1);
    const bool Lit=(Input.Lit&(1<<C))!=0,Broken=(Input.Broken&(1<<C))!=0;
    const int State=Pilot&&Input.Open>0?5:C==3?(Input.Rage?6:0):Broken?1:
        Input.Raise>.12f&&((1<<C)&Input.Want)?3:Lit?2:0;
    const float Level=State==2?3.2f+4*R.Pose.Active[C]+.43f*FMath::Sin(Input.Time*20):
        State==1?.13f:State==3?4.f:State==5?5.8f:State==6?3.4f:1.48f;
    const int Code=State*128+FMath::RoundToInt(Level*6);
    if(R.Code[N]==Code)return;
    R.Code[N]=Code;
    const FLinearColor Idle=Input.Kraken?FLinearColor(.08f,.78f,1):FLinearColor(.05f,1,.55f);
    const FLinearColor Color=State==1?FLinearColor(.44f,.44f,.53f):State==2?FLinearColor(1,.64f,.082f):
        State==3||State==6?FLinearColor(1,.075f,.021f):State==5?FLinearColor(.64f,1,.99f):Idle;
    MID->SetVectorParameterValue(TEXT("Color"),Color*(float(Code%128)/6.f));
}
}
bool Bound(const FHostile& B){return B.Mael.IsValid()&&IsValid(B.Actor)&&!B.Actor->IsActorBeingDestroyed();}
FVector Target(const FHostile& B,int32 Slot)
{
    if(Slot<0||Slot>2)return B.At(164);
    if(Bound(B))return Detail::Global(B,B.Mael->Pose.Target[Slot]);
    if(B.Type==Detail::K)return Slot==2?B.At(164):Detail::Global(B,{54,Slot?83.f:-83.f,119});
    return Detail::Global(B,{18,58.f*(Slot-1),Slot==1?164.f:145.f});
}
FVector Muzzle(const FHostile& B,int32 Slot)
{
    return Slot>=0&&Slot<3&&Bound(B)?Detail::Global(B,B.Mael->Pose.Muzzle[Slot]):Target(B,Slot);
}
void Pose(AField& F,FHostile& B,float Dt,float Speed)
{
    if(!Bound(B))return;
    auto& R=*B.Mael;
    const auto& U=B.Surge;
    B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/250.f,0.f,1.f),Dt,13.f);
    B.Phase+=Dt*Speed*.038f/FMath::Max(B.Scale,.01f);
    const FVector AimAt=(B.Wind>0||U.Raise>.25f)?B.Lock:F.GetActorLocation();
    if((B.Wind<=0||B.Wind>=.42f)&&U.Raise<=.25f)
        B.Turn=FMath::FixedTurn(B.Turn,float((AimAt-B.Pos).Rotation().Yaw),Dt*370.f);
    B.Actor->SetActorTransform(FTransform(FRotator(0,B.Turn,0),B.Pos,FVector(B.Scale)));
    R.Aim=FMath::FInterpTo(R.Aim,float((AimAt-B.At(152)).Rotation().Pitch),Dt,11.f);
    MaelKinetics::FState I;
    I.Cast=int(U.Pattern);I.Want=U.Want;
    I.Kraken=B.Type==Detail::K;I.Rage=U.Rage;I.Lit=U.Lit;I.Broken=U.Broken;
    I.Time=F.Age;I.Step=B.Phase;I.Walk=B.Stride;I.Aim=R.Aim;
    I.Charge=U.Charge;I.Open=U.Open;I.Struck=FMath::Max(float(U.Struck),B.Flash);
    I.Raise=U.Raise;I.Disabled=B.Stun;
    MaelKinetics::Solve(I,R.Pose,Dt);
    for(int N=0;N<R.Pieces;++N)
    {
        const auto& J=R.Pose.J[N];
        R.Part[N]->SetRelativeTransform(FTransform(FRotator(J.Pitch,J.Yaw,J.Roll),FVector(J.P.X,J.P.Y,J.P.Z),FVector(J.Sx,J.Sy,J.Sy)));
        if(Detail::Channel(I.Kraken,N)!=INDEX_NONE)Detail::Cue(R,I,N);
    }
}
bool Bind(AField& F,FHostile& B)
{
    if(B.Type!=Detail::K&&B.Type!=Detail::H)return false;
    static const bool Old=FParse::Param(FCommandLine::Get(),TEXT("LegacyMael"));
    if(Old||!IsValid(B.Actor)||!B.Actor->GetRootComponent())return false;
    if(B.Mael)return true;
    const bool Kraken=B.Type==Detail::K;
    const FString Prefix=Kraken?TEXT("mael_k_"):TEXT("mael_h_");
    auto R=MakeShared<FRig>();
    R->Pieces=Kraken?40:34;
    for(int N=0;N<R->Pieces;++N)
    {
        const TCHAR* Name=Detail::Key(Kraken,N);
        auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
        R->Part[N]=M;M->SetupAttachment(B.Actor->GetRootComponent());
        const bool Signal=Detail::Channel(Kraken,N)!=INDEX_NONE;
        // Both paired and serial links share authored sections. Each active
        // head retains its own color instance so one counter dims one socket.
        int Match=INDEX_NONE;
        if(!Signal)for(int J=0;J<N;++J)
            if(!FCString::Strcmp(Name,Detail::Key(Kraken,J))){Match=J;break;}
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
        else R->Lamps[N]=RailArt::Load(M,Prefix+Name,Kraken?FLinearColor(.06f,.87f,.97f):FLinearColor(.22f,1,.47f),0,true);
        if(!M->GetNumSections()||(Signal&&!R->Lamps[N].IsValid()))
        {
            UE_LOG(LogTemp,Warning,TEXT("Maelstrom fallback: %s%s"),*Prefix,Name);
            for(int J=0;J<=N;++J)R->Part[J]->DestroyComponent();
            return false;
        }
        M->SetCastShadow(N==0||Signal||(Kraken?N>=4&&N<16:N>=2&&N<8));
        R->Sections+=M->GetNumSections();
        for(int J=0;J<M->GetNumSections();++J)R->Triangles+=M->GetProcMeshSection(J)->ProcIndexBuffer.Num()/3;
    }
    B.Mael=R;B.Core=R->Part[Kraken?2:1];
    B.Limb[0]=R->Part[Kraken?4:2];B.Limb[1]=R->Part[Kraken?7:5];
    B.Limb[2]=R->Part[Kraken?16:30];B.Limb[3]=R->Part[Kraken?22:32];
    Pose(F,B,0,0);
    for(int I=0;I<R->Pieces;++I)R->Part[I]->RegisterComponent();
    return true;
}
}
