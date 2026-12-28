#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "PrismRules.h"
#include "UnrealClient.h"

void FluxDepthTrial(AField& F,float Previous)
{
    static TWeakObjectPtr<AField> Owner;
    static TWeakObjectPtr<UStaticMeshComponent> Wall;
    static int32 Views;
    static bool Finished;
    const float T=F.Clock;
    if(Previous<=0||Owner.Get()!=&F)
    {
        Owner=&F;Wall.Reset();Views=0;Finished=false;
    }
    if(Finished)return;
    const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicDepth"));
    const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto End=[&](const TCHAR* Why)
    {
        Finished=true;
        if(Wall.IsValid())F.Recycle(Wall.Get());
        if(Why)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Depth FAIL %s t=%.3f"),Why,T);
        }
        else UE_LOG(LogTemp,Display,TEXT("Depth complete PASS classic=%d views=%d"),int32(Classic),Views);
        FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.Test||!F.TrialMode||!F.P||F.Proof.Active||F.Practice||F.TrialFail||F.Story||T>10||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {End(TEXT("disposable editor trial required"));return;}
    auto At=[&](float S){return Previous<S&&S<=T;};
    auto& P=*F.P;
    auto Equip=[&](int32 Model)
    {
        int32 Id=0;
        while(Id<P.GunCount()&&P.Gun(Id).Model!=Model)++Id;
        if(Id>=P.GunCount())return false;
        P.Owned.AddUnique(Id);P.PrismMask=255;P.PrismRepair();
        if(!P.PrismFit(Id,Prism::Pair(2,6))||!P.Equip(Id))return false;
        F.Equip();F.FillMag();F.Cast=F.Kick=F.Reload=F.Swap=F.Fire=0;F.BlockTrigger=false;
        F.Hands.Reset(F);return true;
    };
    auto Snap=[&](const TCHAR* Name)
    {
        if(Finished)return;
        ++Views;
        if(!F.Weapon->IsVisible()||F.Weapon->GetNumSections()==0||F.DisplayGun->IsVisible())
        {End(TEXT("equipment visibility"));return;}
        if(!Gallery)return;
        if(FScreenshotRequest::IsScreenshotRequested()){End(TEXT("frame queue"));return;}
        auto File=FString::Printf(TEXT("Depth%s%s.png"),Classic?TEXT("Old"):TEXT(""),Name);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
    };
    F.Ready=true;F.Spawn=999;F.BossPending=false;F.Left=10;F.HP=P.MaxHP();F.ToastTime=0;
    if(At(.15f))
    {
        PC->SetControlRotation(FRotator::ZeroRotator);
        P.Hero=P.Spec=0;P.Level=150;P.RepairLens();P.LensSelect(0,1);F.Technique.Change(F);
        if(!Equip(0)){End(TEXT("receiver"));return;}
    }
    if(At(.76f))Snap(TEXT("Open"));
    if(At(1.1f))
    {
        // A matte card in the same place as a full-height wall at contact.
        // Its flat RGB permits an offline comparison of missing geometry.
        auto* Card=F.Sprite(6,F.Eye->GetComponentLocation()+FVector(44,0,0),FVector(2,420,320));
        auto* Tint=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal")),&F);
        if(!Tint){End(TEXT("test material"));return;}
        Tint->SetVectorParameterValue(TEXT("Color"),FLinearColor(.082f,.208f,.106f));
        Card->SetMaterial(0,Tint);
        Wall=Card;
    }
    if(At(1.67f))Snap(TEXT("Hip"));
    PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_LeftTriggerAxis,
        T>=1.99f&&T<2.84f?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
    if(At(2.63f))
    {
        if(F.Aim<.9f){End(TEXT("aim"));return;}
        Snap(TEXT("Aim"));
    }
    if(At(3.0f)&&!Equip(35)){End(TEXT("duet"));return;}
    if(At(3.78f))Snap(TEXT("Pair"));
    if(At(4.26f)&&!Equip(8)){End(TEXT("long weapon"));return;}
    if(At(5.02f))Snap(TEXT("Long"));
    if(At(5.34f))
    {
        if(!Wall.IsValid()||Wall->IsCollisionEnabled()){End(TEXT("card collision"));return;}
        F.Recycle(Wall.Get());Wall.Reset();
    }
    if(At(5.96f))Snap(TEXT("Reset"));
    if(T>6.26f&&!FScreenshotRequest::IsScreenshotRequested())End(Views==6?nullptr:TEXT("incomplete"));
}
#endif

