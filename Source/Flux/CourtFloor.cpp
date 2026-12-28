#include "FoldedCourt.h"
#include "Field.h"
#include "ThunderRun.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace FoldedCourt
{
// The contact test uses the same local frame as this ink. Stamp once at lock,
// including raised paths. A bad seam cancels the cast instead of hiding a hit.
bool Paint(AField& F,FHostile& B)
{
    auto& U=B.Court;
    if(!IsValid(B.Actor)||!F.Paints.IsValidIndex(7))return false;
    const int Color=U.Kind==Veilmoth?3:0;
    if(!F.Paints[7]||!F.Paints[Color])return false;
    const FVector Right(-U.Axis.Y,U.Axis.X,0.);
    auto World=[&](float X,float Y){return U.Origin+X*U.Axis+Y*Right;};
    TArray<FVector> Points[2];
    TArray<int32> Tris;
    bool OK=true;
    Sketch(U.Kind,[&](float X,float Y,float A,float C,float Width){
        if(!OK)return;
        const int First=Points[0].Num();
        for(int J=0;J<2&&OK;++J)
            OK=Thunder::FFront::Ribbon(F.Nav,World(X,Y),World(A,C),Width,J==0,[&](FVector P){
                if(FMath::Abs(P.Z-U.Origin.Z)>274.)OK=false;
                Points[J].Add(P);
            })&&OK;
        if(Points[0].Num()!=Points[1].Num())OK=false;
        for(int I=First;I+3<Points[0].Num();I+=2)Tris.Append({I,I+1,I+2,I+2,I+1,I+3});
    });
    if(!OK||Tris.IsEmpty())return false;
    // A level gaze hides the ground directly under the reticle. Lift one
    // backed bolt per strip near the far edge. Same mesh, no extra draws.
    if(U.Kind==Veilmoth)
    {
        for(double S:{-1.,1.})
        {
            const FVector Root=F.Nav.OnFloor(World(-310.f,float(Gap*S)))+FVector(0,0,109);
            const int Base=Points[0].Num();
            for(int Layer=0;Layer<2;++Layer)
            {
                auto V=[&](double Y,double Z)
                {
                    Points[Layer].Add(Root+U.Axis*(Layer*1.4)+
                        Right*(Y*(Layer?1.:1.36))+FVector(0,0,Z*(Layer?1.:1.23)));
                };
                V(-5,20);V(12,20);V(0,3);V(13,3);V(-12,-22);V(-1,-4);V(-14,-4);
            }
            for(int N:{0,1,2,0,2,6,6,2,5,2,3,5,3,4,5})Tris.Add(Base+N);
        }
    }
    auto* Band=U.Tape.Get();
    if(!Band)
    {
        Band=NewObject<UProceduralMeshComponent>(B.Actor,NAME_None,RF_Transient);
        Band->SetCanEverAffectNavigation(false);
        Band->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Band->SetGenerateOverlapEvents(false);
        Band->SetCastShadow(false);
        Band->SetReceivesDecals(false);
        Band->SetAbsolute(true,true,true);
        Band->SetWorldTransform(FTransform::Identity);
        Band->SetComponentTickEnabled(false);
        Band->RegisterComponent();
        U.Tape=Band;
    }
    if(!Band->IsRegistered())return false;
    for(int J=0;J<2;++J)
    {
        Band->CreateMeshSection(J,Points[J],Tris,{},{},{},{},false);
        Band->SetMaterial(J,F.Paints[J?Color:7].Get());
    }
    Band->SetVisibility(true);
    return true;
}
}
