#include "Highcourt.h"
#include "Field.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Highcourt
{
FLinearColor Tone(int Id)
{
    if(!Valid(Id))return FLinearColor::White;
    switch(Cards[Id].Kind){
        case EKind::Cinder:return {2.90f,.29f,.041f};
        case EKind::Rime:return {.43f,1.44f,2.8f};
        case EKind::Void:return {1.89f,.37f,3.65f};
        case EKind::Sun:return {2.78f,1.59f,.21f};
        case EKind::Brine:return {.14f,1.93f,1.52f};
        case EKind::Arc:return {1.68f,2.14f,.37f};
    }
    return FLinearColor::White;
}
namespace Ink
{
// A dual line marks the real boundary. Tiny insets show the dangerous
// side even when it continues off-screen. No decals on walls or enemies.
struct FMesh
{
    TArray<FVector> V,N;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    TArray<FProcMeshTangent> Tangent;
    TArray<int32> Faces;
    int Point(FVector2D P,double Height){
        N.Add(FVector::UpVector);
        Tangent.Emplace(1.,0.,0.);
        UV.Add(P/512.);
        Colors.Add(FColor::White);
        return V.Emplace(P.X,P.Y,Height);
    }
    void Quad(FVector2D A,FVector2D B,FVector2D C,FVector2D D,double Z){
        const int J=Point(A,Z);Point(B,Z);Point(C,Z);Point(D,Z);
        auto Face=[&](int U,int W,int X){
            const double Area=FVector::CrossProduct(V[W]-V[U],V[X]-V[U]).Z;
            if(FMath::Abs(Area)<.000001)return;
            Faces.Add(U);Faces.Add(Area>0?X:W);Faces.Add(Area>0?W:X);
        };
        Face(J,J+1,J+2);Face(J,J+2,J+3);
    }
    void Put(UProceduralMeshComponent& M,int Id){
        M.CreateMeshSection(Id,V,Faces,N,UV,Colors,Tangent,false);
    }
};
static void Outline(FMesh& Band,FMesh& Fill,const FStroke& S,int Slot)
{
    const bool Hole=S.A==S.C&&S.B==S.D;
    const FVector2D A(S.A,S.B),B(S.C,S.D);
    const FVector2D V=Hole?FVector2D(1.,0.):(B-A).GetSafeNormal();
    const FVector2D W(-V.Y,V.X);
    // A precomputed frame is shared by the arc and both straight edges.
    const double Floor=.35*Slot,H=Floor+1.9;
    auto Edge=[&](FVector2D U,FVector2D X,FVector2D D,FVector2D E){
        Band.Quad(U+D*S.R,X+E*S.R,X+E*(S.R-13.),U+D*(S.R-13.),H);
        Band.Quad(U+D*(S.R-29.),X+E*(S.R-29.),X+E*(S.R-32.),U+D*(S.R-32.),H);
        Fill.Quad(U+D*(S.R-13.),X+E*(S.R-13.),X,U,Floor);
    };
    const int Steps=Hole?28:18;
    for(int L=0;L<(Hole?1:2);++L){
        const FVector2D P=L?B:A;
        auto Dir=[&](int J){
            const double Phi=UE_DOUBLE_PI*J/Steps;
            return (W*FMath::Cos(Phi)-V*FMath::Sin(Phi))*(L?-1.:1.);
        };
        for(int J=0;J<Steps;++J){
            const FVector2D X=Dir(J),Y=Dir(J+1);
            Edge(P,P,X,Y);
            if(J%3==1)Band.Quad(P+X*(S.R-43.),P+Y*(S.R-43.),P+(Y+X)*(.5*S.R-28),P+X*(S.R-43.),H);
            if(Hole)Edge(P,P,-X,-Y);
        }
    }
    if(Hole)return;
    Edge(A,B,W,W);Edge(A,B,-W,-W);
    const int N=FMath::Max(1,FMath::FloorToInt((B-A).Size()/94.));
    for(int J=0;J<N;++J)for(int L:{-1,1}){
        const auto T=A+(B-A)*((J+.5)/N)+W*(L*(S.R-46.));
        Band.Quad(T-V*17.,T+V*17.,T-W*(L*16.),T-V*17.,H);
    }
}
static bool Create(AField& F,FHostile& B)
{
    auto& H=*B.Diadem;
    auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
    if(!Signal||!IsValid(B.Actor)||!F.GetWorld())return false;
    auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
    M->SetupAttachment(B.Actor->GetRootComponent());
    M->SetMobility(EComponentMobility::Movable);
    M->SetAbsolute(true,true,true);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetGenerateOverlapEvents(false);
    M->SetCanEverAffectNavigation(false);
    M->SetCastShadow(false);
    M->SetCullDistance(12500.);
    auto* Hot=UMaterialInstanceDynamic::Create(Signal,M);
    auto* Cool=UMaterialInstanceDynamic::Create(Signal,M);
    if(!Hot||!Cool){M->DestroyComponent();return false;}
    M->SetMaterial(0,Hot);M->SetMaterial(1,Cool);
    M->RegisterComponent();
    H.Ink=Hot;H.Bed=Cool;H.Paint=M;
    return true;
}
}
void DrawStamp(AField& F,FHostile& B)
{
    auto& H=*B.Diadem;
    if(!H.Paint.IsValid()&&!Ink::Create(F,B))return;
    auto* Mesh=H.Paint.Get();
    // The owner moves and can change scale when enraged. The target never follows.
    Mesh->SetWorldTransform(FTransform(H.Forward.Rotation(),H.Aim+FVector(0,0,11.)));
    Ink::FMesh Frame,Gauge;
    for(int J=0;J<H.Mark.Size;++J)Ink::Outline(Frame,Gauge,H.Mark.Stroke[J],J);
    Frame.Put(*Mesh,0);Gauge.Put(*Mesh,1);
    Mesh->SetVisibility(true);
    H.Ink->SetVectorParameterValue(TEXT("Color"),Tone(H.Run.Id));
    H.Bed->SetVectorParameterValue(TEXT("Color"),FLinearColor(.19f,.029f,.011f));
    ++H.Draws;
}
static FVector Thread(const FFight& H,double X,double Y,double Z)
{
    return H.Aim+H.Forward*X+H.Side*Y+FVector(0,0,Z);
}
void Release(AField& F,FHostile& B,bool Broken)
{
    auto& H=*B.Diadem;
    const auto& R=H.Run;
    const auto K=Cards[R.Id].Kind;
    H.Flash=1.f;
    const FLinearColor Hue=Broken?FLinearColor(.13f,2.2f,1.2f):Tone(R.Id);
    if(H.Ink.IsValid())H.Ink->SetVectorParameterValue(TEXT("Color"),Hue*1.45f);
    if(H.Bed.IsValid())H.Bed->SetVectorParameterValue(TEXT("Color"),Hue*.31f);
    const bool Ice=K==EKind::Rime||K==EKind::Brine||K==EKind::Void;
    if(Broken){
        F.Flare(B.At(116),Hue,247,.39f,0,1.45f);
        F.Burst(B.At(93),16,true);
        F.TraceLight(H.Aim+FVector(0,0,24),B.At(122),1,6.8f,.17f);
        return;
    }
    FRandomStream Random(997*R.Id+92*R.Pass+R.Turns);
    for(int N=0;N<H.Mark.Size;++N){
        const auto& S=H.Mark.Stroke[N];
        const FVector P=Thread(H,S.A,S.B,18.),Q=Thread(H,S.C,S.D,18.);
        const int Pieces=FMath::Clamp(1+int(FVector::Dist(P,Q)/241.),1,6);
        if(Pieces>1)F.TraceLight(P,Q,Ice?1:0,9.f,.193f);
        F.Flare((P+Q)*.5,Hue,float(S.R*1.17),.265f,0,1.56f,true);
        for(int J=0;J<Pieces;++J){
            const FVector At=P+(Q-P)*((J+.5)/Pieces);
            for(int Kth=0;Kth<3;++Kth){
                const FVector D=H.Forward*Random.FRandRange(-213.f,213.f)+H.Side*Random.FRandRange(-228.f,228.f);
                const double Up=Random.FRandRange(280.f,728.f);
                switch(K){
                    case EKind::Brine:
                        F.Particle(At,D+FVector(0,0,Up),FVector(20,4,6),.41f,true);
                        break;
                    case EKind::Rime:
                        F.Particle(At,D*.56+FVector(0,0,Up*.72),FVector(43,7,7),.365f,true);
                        break;
                    case EKind::Arc:
                        if(!Kth){
                            const FVector Crown=At+FVector(0,0,223);
                            const FVector Joint=At+D*.19+FVector(0,0,124);
                            F.TraceLight(At,Joint,1,5.2f,.115f);
                            F.TraceLight(Joint,Crown,1,4.1f,.132f);
                        }else F.Particle(At,D+FVector(0,0,Up),FVector(17,2,3),.22f,true);
                        break;
                    case EKind::Void:
                        F.Particle(At-D*.42+FVector(0,0,148.),D+FVector(0,0,-141.),FVector(25,6,3),.345f,true);
                        break;
                    case EKind::Sun:
                        F.Particle(At,D*1.82+FVector(0,0,Up*.38),FVector(26,2,3),.31f,false);
                        break;
                    default:
                        F.Particle(At,D+FVector(0,0,Up),FVector(18,4,4),.49f,false);break;
                }
            }
        }
    }
}
void Pulse(AField& F,FHostile& B,float Dt)
{
    auto& H=*B.Diadem;
    H.TurnTime+=Dt;H.Trail-=Dt;
    H.Flash=FMath::Max(0.f,H.Flash-Dt*3.45f);
    if(!H.Paint.IsValid())return;
    if(!H.Run.Live()){
        if(H.Flash<.08f)H.Paint->SetVisibility(false);
        return;
    }
    const float Factor=1.f-H.Run.Fraction();
    const auto Hue=Tone(H.Run.Id);
    const auto Urgent=FLinearColor(2.14f,.114f,.043f);
    const auto Wave=.5f+.5f*FMath::Sin(H.TurnTime*7.f+Factor*3.f);
    if(H.Ink.IsValid())
        H.Ink->SetVectorParameterValue(TEXT("Color"),(Hue*(1.f-.56f*Factor)+Urgent*(.56f*Factor))*(.82f+.17f*Wave+.41f*Factor));
    if(H.Bed.IsValid())H.Bed->SetVectorParameterValue(TEXT("Color"),Urgent*(.067f+.155f*Factor));
    if(H.Trail>0)return;
    H.Trail=.095f;
    // Raising sparks make the edge visible to a player standing on it,
    // in first person, even when most of the footprint is below the view.
    for(int J=0;J<H.Mark.Size;++J){
        const auto& S=H.Mark.Stroke[J];
        const double U=.5+.42*FMath::Cos((J*1.6+H.TurnTime*7.));
        const double A=FMath::Atan2(S.D-S.B,S.C-S.A)+UE_DOUBLE_HALF_PI;
        for(double Sign:{-1.,1.}){
            const FVector Tip=Thread(H,S.A+U*(S.C-S.A)+Sign*S.R*FMath::Cos(A),
                                    S.B+U*(S.D-S.B)+Sign*S.R*FMath::Sin(A),13.);
            F.Particle(Tip,FVector(0,0,119.+329.*Factor),FVector(12.+8.*Factor,2.6,2.6),.21f,Factor<.49f);
        }
    }
}
}
