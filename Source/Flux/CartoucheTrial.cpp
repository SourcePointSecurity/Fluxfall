#include "Cartouche.h"
#if !UE_BUILD_SHIPPING
#include "Arena.h"
#include "Field.h"
#include "StormWarden.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace Cartouche
{
struct FProbe
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Last;
    int32 Id=0,Views=0,Pass=0,Peak=0;
    float Since=0;
    bool End=false;
};
static bool CheckScene(UWorld* W,FProbe& R)
{
    if(R.Last.IsValid())return false;
    int32 Parts=0,Triangles=0;
    for(TActorIterator<AActor> A(W);A;++A)
    {
        if(!A->ActorHasTag(TEXT("FluxArena")))continue;
        TInlineComponentArray<UProceduralMeshComponent*> Meshes;
        A->GetComponents(Meshes);
        for(auto* Part:Meshes)
        {
            if(!IsValid(Part)||!Part->ComponentHasTag(TEXT("FluxCartouche")))continue;
            if(!Part->IsRegistered()||Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
               Part->CanEverAffectNavigation()||Part->GetGenerateOverlapEvents()||Part->CastShadow||
               Part->GetNumSections()!=1||!Part->GetMaterial(0))return false;
            auto* S=Part->GetProcMeshSection(0);
            if(!S||S->bEnableCollision||!S->bSectionVisible||S->ProcIndexBuffer.Num()%3||
               S->ProcVertexBuffer.IsEmpty()||!S->SectionLocalBox.IsValid||
               S->SectionLocalBox.Min.Z<0.||S->SectionLocalBox.Max.Z>213.)return false;
            Triangles+=S->ProcIndexBuffer.Num()/3;
            ++Parts;R.Last=Part;
        }
    }
    const bool Expected=R.Id<12&&!Disabled(R.Id>=9);
    UE_LOG(LogTemp,Display,TEXT("Cartouche scene=%d batches=%d triangles=%d expected=%d"),R.Id,Parts,Triangles,int32(Expected));
    R.Peak=FMath::Max(R.Peak,Triangles);
    return Expected?(Parts==2&&Triangles>=2800&&Triangles<=12672):Parts==0;
}
}

void FluxCartoucheTrial(AField& F,float Previous)
{
    static Cartouche::FProbe Probe;
    auto& R=Probe;
    if(Previous<=0||R.Owner.Get()!=&F){R=Cartouche::FProbe{};R.Owner=&F;}
    if(R.End)return;
    auto Fail=[&](const TCHAR* Why)
    {
        UE_LOG(LogTemp,Error,TEXT("Cartouche FAIL scene=%d pass=%d %s"),R.Id,R.Pass,Why);
        R.End=F.TrialFail=true;FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* World=F.GetWorld();
    if(!F.Test||!F.TrialMode||!World||!PC||F.Practice||F.Proof.Active||F.TrialFail||F.Clock>110.f||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Fail(TEXT("requires disposable offscreen trial"));return;}
    if(F.Clock<.42f||FScreenshotRequest::IsScreenshotRequested())return;
    F.Ready=true;F.Menu=F.Chart=F.Clear=F.SavePending=false;
    F.Wait=0;F.Spawn=600;F.Left=12;F.BossPending=false;F.Evade=2;F.ToastTime=0;
    if(F.Weapon)F.Weapon->SetHiddenInGame(true,true);
    if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
    const bool Vault=R.Id<9;
    if(R.Pass==0)
    {
        if(!R.Id)
        {
            for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
            F.Bots.Reset();
        }
        if(R.Id==16)
        {
            if(R.Views!=8){Fail(TEXT("missing view"));return;}
            UE_LOG(LogTemp,Display,TEXT("Cartouche complete PASS scenes=16 views=%d peak=%d"),R.Views,R.Peak);
            R.End=true;FPlatformMisc::RequestExit(false);return;
        }
        const int32 Zone=Vault?3+R.Id/3:R.Id==15?-1:R.Id-9;
        BuildArena(World,757+7919*(R.Id+1),1,false,false,false,false,false,false,false,1,false,false,false,Zone,Vault?R.Id:-1);
        F.Nav.Init(World);
        if(!Cartouche::CheckScene(World,R)){Fail(TEXT("geometry, registration or stale scene"));return;}
        if((Vault&&R.Id%3!=0)||R.Id>=12){++R.Id;return;}
        R.Pass=1;
        R.Since=F.Clock;
    }
    const FVector Feet=R.Pass==2?(Vault?FVector(905,2200,0):FVector(460,3370,0)):
        (Vault?FVector(22,410,0):FVector(68,615,0));
    const FVector Look=R.Pass==2?(Vault?FVector(1320,2640,84):FVector(60,3780,86)):
        (Vault?FVector(434,710,84):FVector(520,907,84));
    F.GetCharacterMovement()->StopMovementImmediately();
    F.SetActorLocation(Feet+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
    PC->SetControlRotation((Look-Feet-FVector(0,0,162)).Rotation());
    if(F.Clock-R.Since<.56f)return;
    const FString Name=FString::Printf(TEXT("Cartouche%s%02d%s"),Cartouche::Disabled(!Vault)?TEXT("Ref"):TEXT(""),R.Id,
        R.Pass==2?TEXT("Boot"):TEXT("Shield"));
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    ++R.Views;
    if(R.Pass==1&&(R.Id==0||R.Id==9)){R.Pass=2;R.Since=F.Clock;}
    else{R.Pass=0;++R.Id;}
}
#endif
