#include "FluxRibbons.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FFluxPen::Reset(FVector At)
{
    for(auto& Section:Ink)Section.Reset();
    Count=0;
    Eye=At;
}
void FFluxPen::Line(int32 Tone,FVector A,FVector B,double W,double Taper)
{
    if(Count>=Limit||Tone<0||Tone>=Tones||W<.045||!FMath::IsFinite(W)||A.ContainsNaN()||B.ContainsNaN())return;
    FVector D=B-A;
    const double L=D.Size();
    if(L<.125)return;
    D/=L;
    // Avoid lighting up the inside of the first-person view. Preserve the
    // far end of a warning when the player is standing at the near end.
    constexpr double Near=38.;
    const FVector C=FMath::ClosestPointOnSegment(Eye,A,B);
    const double Gap2=FVector::DistSquared(C,Eye);
    if(Gap2<Near*Near)
    {
        const double Peak=(Eye-A)|D;
        const double Offset=FVector::DistSquared(A+Peak*D,Eye);
        const double Out=FMath::Sqrt(FMath::Max(0.,Near*Near-Offset));
        if(Peak<L*.5)A+=D*(Peak+Out);
        else B-=D*(L-Peak+Out);
        if(((B-A)|D)<.125)return;
    }
    const FVector R=(D^(FMath::Abs(D.Z)<.92?FVector::UpVector:FVector::ForwardVector)).GetSafeNormal();
    const FVector U=(R^D);
    FFluxStrokes& S=Ink[Tone];
    const int32 K=S.V.Num();
    const FVector Half=U*(-.5*W),Side=R*(.8660254038*W);
    const double Tip=FMath::Clamp(Taper,.04,1.7);
    S.V.Add(A+U*W);S.V.Add(A+Half+Side);S.V.Add(A+Half-Side);
    S.V.Add(B+U*(Tip*W));S.V.Add(B+(Half+Side)*Tip);S.V.Add(B+(Half-Side)*Tip);
    S.I.Append({K,K+1,K+2, K+3,K+5,K+4});
    for(int32 J=0;J<3;++J)
    {
        const int32 M=K+J,N=K+(J+1)%3;
        S.I.Append({M,M+3,N, N,M+3,N+3});
    }
    ++Count;
}
void FFluxPen::Arc(int32 Tone,FVector P,FVector R,FVector U,double Angle,double Turn,int32 Pieces,double W)
{
    if(Pieces<=0||W<.045)return;
    auto Spot=[&](double T){return P+R*FMath::Cos(T)+U*FMath::Sin(T);};
    FVector Prev=Spot(Angle);
    const int32 N=FMath::Min(Pieces,40);
    for(int32 J=1;J<=N&&Count<Limit;++J)
    {
        const FVector Next=Spot(Angle+Turn*J/N);
        Line(Tone,Prev,Next,W,1.);
        Prev=Next;
    }
}
void FFluxRibbons::Remove(int32 Handle)
{
    if(Handle)Pulses.RemoveAll([Handle](const FFluxPulse& P){return P.Handle==Handle;});
}
void FFluxRibbons::Queue(FFluxPulse::FShape Shape,int32 Event,int32 Family,FVector A,FVector B,double Seconds,double Phase,int32 Handle,double Width)
{
    if(!Shape||A.ContainsNaN()||B.ContainsNaN()||!FMath::IsFinite(Seconds)||Seconds<=0.||!FMath::IsFinite(Phase))return;
    FFluxPulse Next{Shape,A,B,0.,Seconds,Phase,Event,Family,Handle,Width};
    // Nonzero handles describe sustained fields and attack forecasts.
    // Replace in place, retaining priority over disposable motes.
    if(Handle)
    {
        if(auto* Prior=Pulses.FindByPredicate([Handle](const FFluxPulse& P){return P.Handle==Handle;}))
        {
            *Prior=Next;return;
        }
    }
    if(Pulses.Num()>=MaxPulses)
    {
        int32 Slot=Pulses.IndexOfByPredicate([](const FFluxPulse& P){return !P.Handle;});
        if(Slot==INDEX_NONE)return;
        Pulses.RemoveAt(Slot,1,EAllowShrinking::No);
    }
    Pulses.Add(Next);
}
void FFluxRibbons::Reset()
{
    Pulses.Reset();
    Pen.Reset(FVector::ZeroVector);
    for(float& Time:Quiet)Time=0;
    if(auto* M=Component.Get())
    {
        M->SetVisibility(false);
        M->ClearAllMeshSections();
    }
}
void FFluxRibbons::Frame(AField& F,float Dt)
{
    const double Step=FMath::Max(0.,double(Dt));
    for(float& Time:Quiet)Time=FMath::Max(0.f,Time-Dt);
    Pulses.RemoveAll([](const FFluxPulse& P){return P.Age>=P.Duration;});
    auto* M=Component.Get();
    if(Pulses.IsEmpty())
    {
        if(M&&M->IsVisible()){M->SetVisibility(false);M->ClearAllMeshSections();}
        return;
    }
    Pen.Reset(F.Eye->GetComponentLocation());
    for(int32 Pass=0;Pass<2;++Pass)
    {
        for(int32 J=Pulses.Num()-1;J>=0;--J)
        {
            auto& P=Pulses[J];
            if((P.Handle==0)!=(Pass==1))continue;
            if(Pen.Count<FFluxPen::Limit)P.Shape(Pen,P,P.Age/P.Duration);
            P.Age+=Step;
        }
    }
    if(!Pen.Count||F.Paints.Num()<FFluxPen::Tones)
    {
        if(M)M->SetVisibility(false);
        return;
    }
    if(!M)
    {
        M=NewObject<UProceduralMeshComponent>(&F);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);
        M->SetCastShadow(false);
        M->SetCanEverAffectNavigation(false);
        M->SetAbsolute(true,true,true);
        M->SetWorldTransform(FTransform::Identity);
        M->RegisterComponent();
        Component=M;
    }
    // Each stroke has a fixed triangular cross-section, so index buffers
    // and materials stay alive while phase changes and topology is stable.
    for(int32 Slot=0;Slot<FFluxPen::Tones;++Slot)
    {
        const auto& S=Pen.Ink[Slot];
        const FProcMeshSection* Was=M->GetProcMeshSection(Slot);
        if(S.V.IsEmpty())
        {
            if(Was&&Was->ProcVertexBuffer.Num())M->ClearMeshSection(Slot);
            continue;
        }
        if(Was&&Was->ProcVertexBuffer.Num()==S.V.Num())M->UpdateMeshSection(Slot,S.V,{}, {}, {}, {});
        else M->CreateMeshSection(Slot,S.V,S.I,{}, {}, {}, {},false);
        if(M->GetMaterial(Slot)!=F.Paints[Slot].Get())M->SetMaterial(Slot,F.Paints[Slot].Get());
    }
    M->SetVisibility(true);
}

