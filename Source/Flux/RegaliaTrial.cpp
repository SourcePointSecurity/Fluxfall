#include "Regalia.h"
#if !UE_BUILD_SHIPPING
#include "RegaliaRig.h"
#include "Field.h"
#include "PolarGallery.h"
#include "StormWarden.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace Regalia::Study
{
struct FView
{
    const TCHAR* Label;
    int X;
    float Wind,Strike,Turn,Age;
};
constexpr FView Views[]={
    {TEXT("Idle"),1350,0,0,180,1.8f},
    {TEXT("Tell"),1350,.03f,0,180,2.57f},
    {TEXT("Cast"),1350,0,.33f,180,2.61f},
    {TEXT("Cameo"),453,.50f,0,201,2.10f},
    {TEXT("Range"),2950,.03f,0,180,2.57f}
};
constexpr int Per=UE_ARRAY_COUNT(Views);
constexpr const TCHAR* Character[]={TEXT("Sun"),TEXT("Forge"),TEXT("Oracle")};
constexpr int Tour[]={189,47,139};
constexpr int Before[]={5448,5072,4532};
constexpr float Sizing[]={1.8f,2.f,1.65f};

struct FGallery
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<USceneComponent> Prior;
    int Index=0;
    float Since=0;
    bool Set=false,Done=false;
};
static bool Compose(AField& F,FGallery& State,int Style,const FView& V)
{
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC)return false;
    if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
    if(State.Index%Per==0)
    {
        F.P->Wave=Tour[Style];
        PolarGallery::Restore44(*F.P);
        F.P->Equip(0);F.P->BeaconWave=0;F.Sector();
        if(State.Prior.IsValid()&&State.Prior->IsRegistered())return false;
        F.GetCharacterMovement()->StopMovementImmediately();
        F.GetCharacterMovement()->DisableMovement();
        F.Spawn=999;F.Left=20;F.Anomaly=0;F.HasBoss=true;F.BossPending=false;
        F.Menu=false;F.Chart=false;F.ToastTime=0;F.LineOps.Present=false;
        for(auto& B:F.Bots)
        {
            StormWarden::Silence(B);
            if(IsValid(B.Actor))B.Actor->Destroy();
        }
        F.Bots.Reset();F.Squad.Reset();
        F.SetActorLocation(FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        F.AddBot(Begin+Style);
        if(F.Bots.Num()!=1)return false;
        State.Prior=F.Bots[0].Core;
    }
    if(!State.Prior.IsValid()||F.Bots.Num()!=1||F.Bots[0].Core!=State.Prior.Get())return false;
    auto& B=F.Bots[0];
    B.Pos=B.Prev=FVector(V.X,0,0);
    B.Lock=F.GetActorLocation();B.Turn=V.Turn;
    B.Phase=.56f;B.Stride=0;B.Strafe=0;B.Attack=999;
    B.Strike=V.Strike;B.Stun=B.Flash=B.Dash=0;
    B.Wind=V.Wind;B.WindMax=.8f;F.Age=V.Age;
    F.Anim(B,0,0);
    const auto Aim=B.Core->GetComponentLocation()-FVector(0,0,166);
    PC->SetControlRotation(Aim.Rotation());
    return true;
}
static bool Inspect(AField& F,int Style,const FView& V)
{
    if(F.Bots.Num()!=1||!F.Eye||!F.Weapon||!F.Weapon->IsVisible())return false;
    auto& B=F.Bots[0];
    if(B.Type!=Begin+Style||!IsValid(B.Actor)||!IsValid(B.Core)||!FMath::IsNearlyEqual(B.Scale,Sizing[Style]))return false;
    if(Wildhunt::SampleCount(B)!=4)return false;
    for(int I=0;I<4;++I)
    {
        const auto Test=Wildhunt::Sample(B,I);
        if(!Test.Center.Equals(B.At(35+43*I),.01)||Test.Critical!=(I==3)||
           !FMath::IsNearlyEqual(Test.Radius,(I==3?28.f:39.f)*B.Scale))return false;
    }
    const auto Point=B.Core->GetComponentLocation();
    const auto Expected=B.Actor->GetActorTransform().TransformPosition(Anchor<FVector>(Core));
    if(!Point.Equals(Expected,.02))return false;
    if(FVector::DotProduct(F.Eye->GetForwardVector(),(Point-F.Eye->GetComponentLocation()).GetSafeNormal())<.99)return false;
    const float X=V.Wind>0?1-V.Wind/.8f:0;
    const float W=X*X*(3-2*X);
    const float T=V.Strike/.34f;
    const float H=T*T*(3-2*T);
    if(!B.Core->GetRelativeScale3D().Equals(FVector(1+.29f*W),.001))return false;
    int Tagged=0,TriangleCount=0,Sections=0;
    UMaterialInstanceDynamic* Arms=nullptr;
    TInlineComponentArray<UProceduralMeshComponent*> Group(B.Actor);
    if(Group.Num()!=Joints)return false;
    int Seen=0;
    for(auto* M:Group)
    {
        if(!M->IsRegistered()||!M->IsVisible()||M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)return false;
        if(M->ComponentHasTag(TEXT("Regalia")))++Tagged;
        int I=Body;
        if(M==B.Core)I=Core;
        for(int J=0;J<4;++J)if(M==B.Limb[J])I=J;
        Seen|=1<<I;
        int Local=0;
        for(int J=0;J<M->GetNumSections();++J)
        {
            const auto* Section=M->GetProcMeshSection(J);
            if(!Section||Section->bEnableCollision||!Section->bSectionVisible||!M->GetMaterial(J))return false;
            Local+=Section->ProcIndexBuffer.Num()/3;
            ++Sections;
        }
        TriangleCount+=Local;
        if(Classic())continue;
        if(Local!=Faces[Style][Piece[I]]||M->GetGenerateOverlapEvents()||M->CanEverAffectNavigation())return false;
        if(Dynamic(Piece[I]))
        {
            auto* Mid=Cast<UMaterialInstanceDynamic>(M->GetMaterial(1));
            if(!Mid)return false;
            const auto Want=Light(Style,I==Core,W,H,0,false);
            const auto Actual=Mid->K2_GetVectorParameterValue(TEXT("Color"));
            if(!Actual.Equals(FLinearColor(Want.R,Want.G,Want.B,1),.005f))return false;
            if(I!=Core)
            {
                if(Arms&&Mid!=Arms)return false;
                Arms=Mid;
            }
        }
    }
    if(Seen!=63||Tagged!=(Classic()?0:Joints)||TriangleCount!=(Classic()?Before[Style]:Assembled(Style)))return false;
    if(!Classic()&&(Sections>21||Sections<9||!Arms))return false;
    UE_LOG(LogTemp,Display,TEXT("Regalia %s%s district=%s triangles=%d sections=%d camera=%d core=%s tell=%.3f classic=%d"),
        Character[Style],V.Label,*F.District,TriangleCount,Sections,V.X,*Point.ToCompactString(),W,int32(Classic()));
    return true;
}
}
void FluxRegaliaTrial(AField& F,float Previous)
{
    using namespace Regalia::Study;
    static FGallery State;
    if(Previous<=0||State.Owner.Get()!=&F){State=FGallery{};State.Owner=&F;}
    if(State.Done)return;
    auto Finish=[&](const TCHAR* Reason)
    {
        State.Done=true;
        if(Reason||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Regalia FAILED frame=%d reason=%s"),State.Index,Reason?Reason:TEXT("trial"));
        }
        else UE_LOG(LogTemp,Display,TEXT("Regalia complete PASS classic=%d views=%d"),int32(Regalia::Classic()),State.Index);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||F.Proof.Active||F.Seed!=757||F.P->CampaignSeed!=757||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Finish(TEXT("requires disposable 757 offscreen run"));return;}
    if(F.Clock>65.f){Finish(TEXT("timeout"));return;}
    if(F.Clock<.21f)return;
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    F.Ready=true;F.SavePending=false;F.Wait=.35f;
    if(Shots&&FScreenshotRequest::IsScreenshotRequested())return;
    if(State.Index>=Per*Regalia::Styles){Finish(nullptr);return;}
    const int Style=State.Index/Per;
    const auto& V=Views[State.Index%Per];
    if(!State.Set)
    {
        if(!Compose(F,State,Style,V)){Finish(TEXT("deployment"));return;}
        F.Wait=.35f;State.Since=F.Clock;State.Set=true;return;
    }
    if(F.Clock-State.Since<.67f)return;
    if(!Inspect(F,Style,V)){Finish(TEXT("sockets, masks or pose"));return;}
    if(Shots)
    {
        const FString Name=FString(Regalia::Classic()?TEXT("ClassicRegalia"):TEXT("Regalia"))+Character[Style]+V.Label;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    }
    ++State.Index;State.Set=false;
}
#endif
