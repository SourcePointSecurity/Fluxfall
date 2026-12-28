#include "RangeSign.h"
#include "Field.h"
#include "RailArt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace BrassSign
{
bool Classic()
{
    static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("ClassicSemaphore"));
    return Legacy;
}
const TCHAR* File(int Variant,int Part)
{
    static const TCHAR* const Files[]={
        TEXT("semaphore_chain_l"),TEXT("semaphore_chain_r"),
        TEXT("semaphore_arrows_l"),TEXT("semaphore_arrows_r"),
        TEXT("semaphore_seal_l"),TEXT("semaphore_seal_r"),
        TEXT("semaphore_tooth")};
    return Files[Part<2?Variant*2+Part:6];
}
bool FSign::Ready()const
{
    for(const auto& T:Tile)if(!T.IsValid())return false;
    for(const auto& M:Light)if(!M.IsValid())return false;
    return true;
}
void FSign::Hide()
{
    if(!Visible)return;
    for(auto& T:Tile)if(T.IsValid())T->SetVisibility(false);
    Visible=false;
}
void FSign::Bind(const FHostile& B,int Study)
{
    Hide();*this=FSign{};
    if(Classic()||!Rehearsal::Valid(Study)||!IsValid(B.Actor)||!B.Actor->GetRootComponent())return;
    for(int K=0;K<Pieces;++K)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(B.Actor);
        Tile[K]=Mesh;
        Mesh->SetupAttachment(B.Actor->GetRootComponent());
        if(K<3)Light[K]=RailArt::Load(Mesh,File(Study,K),FLinearColor(1,.46f,.045f),0,true);
        else
        {
            // Six timeslices share a single animated material, independent transforms.
            auto* Source=Tile[2].Get();
            for(int J=0;J<Source->GetNumSections();++J)
            {
                Mesh->SetProcMeshSection(J,*Source->GetProcMeshSection(J));
                Mesh->SetMaterial(J,Source->GetMaterial(J));
            }
        }
        if(!Mesh->GetNumSections()||(K<3&&!Light[K].IsValid()))
        {
            for(auto& T:Tile)if(T.IsValid())T->DestroyComponent();
            *this=FSign{};
            UE_LOG(LogTemp,Warning,TEXT("Range semaphore unavailable (%s), using light brackets"),File(Study,K));
            return;
        }
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCastShadow(false);
        Mesh->SetVisibility(false);
        Mesh->SetRelativeLocation(FVector(0,0,Height));
    }
    for(auto& T:Tile)T->RegisterComponent();
}
bool FSign::Pose(const FDisplay& Display)
{
    if(Display.Target<0||!Ready()){Hide();return false;}
    Visible=true;
    if(Signal!=Display.Signal||Mint!=Display.Mint)
    {
        Signal=Display.Signal;Mint=Display.Mint;
        const float E=Signal*.14f;
        const FLinearColor Ink=Mint?FLinearColor(.12f*E,E,.63f*E):FLinearColor(E,.46f*E,.045f*E);
        for(auto& M:Light)M->SetVectorParameterValue(TEXT("Color"),Ink);
    }
    for(int K=0;K<Pieces;++K)
    {
        const auto& A=Display.Piece[K];
        auto* T=Tile[K].Get();
        if(A.Show)T->SetRelativeTransform(FTransform(FRotator(0,0,A.Roll),FVector(A.X,A.Y,A.Z),
            FVector(A.Scale,A.Scale*A.Length,A.Scale)));
        if(T->IsVisible()!=A.Show)T->SetVisibility(A.Show);
    }
    return true;
}
#if !UE_BUILD_SHIPPING
bool FSign::Inspect(const FHostile& B,bool Active,bool Success)const
{
    if(Classic())return !Ready()&&!Visible;
    if(!Ready()||Visible!=Active||(Active&&Mint!=Success)||!IsValid(B.Actor))return false;
    for(int K=0;K<Pieces;++K)
    {
        const auto* M=Tile[K].Get();
        if(!M->IsRegistered()||M->GetAttachParent()!=B.Actor->GetRootComponent()||
            M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||M->CanEverAffectNavigation())return false;
        if(!M->IsVisible()){if(Active&&(K<2||Success))return false;continue;}
        if(!Active||FVector::Dist(M->GetComponentLocation(),B.At(Height))>36.)return false;
    }
    return true;
}
#endif
}
