#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "PrismRules.h"
#include "UnrealClient.h"

void FluxLodestarArtTrial(AField& F,float Previous)
{
    using namespace Lodestar;
    struct FStudy
    {
        TWeakObjectPtr<AField> Owner;
        float Start=0;
        int32 M=Sundog,Views=0,Ammo=0,Assertions=0;
        bool Started=false,Motion=false,Mounted=false,Transfer=false,Done=false,Sampled=false,Fired=false;
    };
    static FStudy S;
    if(Previous<=0||S.Owner.Get()!=&F){S=FStudy{};S.Owner=&F;}
    if(S.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    const float Time=F.Clock;
    const auto Input=FInputDeviceId::CreateFromInternalId(0);
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Check=[&](bool Pass,const TCHAR* Why)
    {
        ++S.Assertions;
        if(Pass||F.TrialFail)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("LodestarArt FAIL %s t=%.3f model=%d ammo=%d fire=%.3f reload=%.3f"),
            Why,Time,S.M,F.Ammo,F.Fire,F.Reload);
    };
    auto End=[&]()
    {
        S.Done=true;
        UE_LOG(LogTemp,Display,TEXT("LodestarArt complete %s views=%d assertions=%d"),
              F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Views,S.Assertions);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!F.P||!PC||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||Time>32)
    {Check(false,TEXT("isolated art trial required"));End();return;}
    if(F.TrialFail){End();return;}
    if(Time<.22f)return;
    if(!S.Started)
    {
        F.Proof.Enter(F,true);F.Menu=F.Tree=F.Proof.Console=false;
        F.Proof.Setup.Lane=3;F.Proof.Restart(F);
        F.P->StyleBits=4095;F.P->PrismMask=255;F.P->PrismRepair();
        S.Started=true;
    }
    if(S.M>Krait)
    {
        if(FScreenshotRequest::IsScreenshotRequested())return;
        F.P->Owned.AddUnique(0);F.P->Equip(0);F.Equip();
        Check(!F.LodeView.Active()&&!F.LodeView.Drive.IsValid(),TEXT("rig release"));
        for(auto& Part:F.VectorParts)Check(!Part->IsVisible(),TEXT("supplementary pieces retired"));
        Check(S.Views==25,TEXT("gallery size"));
        End();return;
    }
    auto Axis=[&](FKey K,bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Input,K,Down?1.f:0.f,Time-Previous,1,FPlatformTime::Cycles64()));
    };
    const int32 M=S.M;
    const TCHAR* Names[]={TEXT("Sundog"),TEXT("Chasm"),TEXT("Bellvine"),TEXT("Krait")};
    auto Snap=[&](const TCHAR* Pose)
    {
        ++S.Views;
        if(!Shots)return;
        Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("screenshot queue"));
        const FString File=FString(TEXT("Rig"))+Names[M-Sundog]+Pose+TEXT(".png");
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
    };
    if(S.Start<=0)
    {
        int32 Id=0;auto& Save=*F.P;
        while(Id<Save.GunCount()&&Save.Gun(Id).Model!=M)++Id;
        if(Id>=Save.GunCount()){Check(false,TEXT("missing receiver"));End();return;}
        Save.Owned.AddUnique(Id);
        Save.Skins[Id]=0;
        const int32 Pairing=Prism::Pair(1+(M-Sundog)%4,5+(M-Sundog)%4);
        Check(Save.PrismFit(Id,Pairing)&&Save.Equip(Id),TEXT("hardware seated"));
        F.Equip();F.FillMag();F.Swap=F.Cast=F.Kick=F.Fire=F.Reload=F.Aim=0;
        F.BlockTrigger=false;F.ToastTime=0;F.Cursor=Save.Owned.IndexOfByKey(Id);
        PC->SetControlRotation(FRotator(0,0,0));
        S.Ammo=F.Ammo;S.Start=Time;
        S.Motion=S.Mounted=S.Transfer=S.Sampled=S.Fired=false;
    }
    const float U=Time-S.Start;
    auto At=[&](float Dt){return Previous-S.Start<Dt&&U>=Dt;};
    const auto& Rig=F.LodeView;
    if(!Rig.Drive.IsValid()||Rig.Model!=M||!F.Weapon->GetNumSections()||!F.ReloadMag->GetNumSections())
    {Check(false,TEXT("assembly"));End();return;}
    Axis(EKeys::Gamepad_LeftTriggerAxis,U>.48f&&U<1.09f);
    // The two-shell charge starts an automatic magazine exchange. A later
    // single-shell tap leaves the support hand on the cycling cradle.
    Axis(EKeys::Gamepad_RightTriggerAxis,(U>1.32f&&U<(M==Chasm?1.89f:1.65f))||
         (M==Chasm&&U>3.08f&&U<3.2f));
    if(At(2.58f)||At(2.66f))
        PC->InputKey(FInputKeyEventArgs(nullptr,Input,EKeys::Gamepad_FaceButton_Left,
            At(2.58f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    if(At(.36f))
    {
        bool Glow=false;
        for(const auto& W:Rig.Lamps)Glow|=W.IsValid();
        Check(Glow,TEXT("moving signal material"));
        const int Count=M==Sundog?2:M==Bellvine?4:3;
        for(int I=0;I<F.VectorParts.Num();++I)
        {
            const auto* Part=F.VectorParts[I].Get();
            Check(Part->IsVisible()==(I<Count),TEXT("visibility after swap"));
            if(I<Count)Check(Part->GetNumSections()>0&&Part->GetAttachParent()==F.Weapon.Get(),TEXT("local attachment"));
        }
        const FVector TipLocal=F.Weapon->GetComponentTransform().InverseTransformPosition(Tip(F,1));
        Check(FMath::Abs(TipLocal.Y-(M==Chasm?2.25:0.))<.01&&FMath::Abs(TipLocal.Z-2.5)<.01,TEXT("bore"));
        Snap(TEXT("Hip"));
    }
    if(At(.9f)){Check(F.Aim>.93f,TEXT("aim"));Snap(TEXT("Sight"));}
    if(M==Chasm&&At(1.865f)){Check(F.Lode.Perfect(),TEXT("perfect charge"));Snap(TEXT("Prime"));}
    if(U>1.2f&&U<2.55f&&F.Ammo<S.Ammo)
    {
        S.Motion|=Rig.Stroke<-.5f;
        if(!S.Fired&&F.Energy>0)
        {
            Check(F.FlashLight->IsVisible(),TEXT("lamp available"));
            S.Fired=true;Snap(TEXT("Flash"));
        }
        if(M!=Chasm&&!S.Sampled&&S.Fired&&F.Energy<=0&&U>1.46f)
        {
            S.Sampled=true;
            Snap(TEXT("Cycle"));
        }
    }
    if(M==Chasm)
    {
        if(At(2.105f))
            Check(F.Ammo==0&&F.Reload>0&&F.Hands.DebugState(F).ContactError<.01,TEXT("spent pair transfers to magazine"));
        if(At(3.03f))
            Check(F.Ammo==F.P->Magazine()&&S.Transfer&&S.Mounted,TEXT("pair reload"));
        if(At(3.39f))
        {
            Check(F.Ammo==S.Ammo-1&&F.Reload<=0&&Rig.Cradle<-.8f,TEXT("single shell underbarrel draw"));
            const FVector Wrist=F.Weapon->GetRelativeTransform().InverseTransformPosition(F.Hands.DebugState(F).Wrist);
            Check(FMath::Abs(Wrist.X-(32.+Rig.Cradle))<.03,TEXT("cradle contact during travel"));
            S.Sampled=true;
            Snap(TEXT("Cycle"));
        }
        if(At(3.88f)||At(3.97f))
            PC->InputKey(FInputKeyEventArgs(nullptr,Input,EKeys::Gamepad_FaceButton_Left,
                At(3.88f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    }
    if(F.Reload>0)
    {
        const float T=1.f-F.Reload/F.P->ReloadTime();
        if(T>.31f&&!S.Transfer){S.Transfer=true;Snap(TEXT("Release"));}
        if(T>.53f&&!S.Mounted)
        {
            S.Mounted=true;
            Check(F.Hands.DebugState(F).ContactError<.01,TEXT("magazine seat"));
            Snap(TEXT("Feed"));
        }
    }
    else if(U>(M==Chasm?4.11f:2.98f))
    {
        Check(F.Ammo==F.P->Magazine()&&S.Transfer&&S.Mounted,TEXT("reload"));
        Check(S.Motion&&S.Fired&&S.Sampled,TEXT("lamp and mechanism during fire"));
        ++S.M;S.Start=0;
    }
}
#endif
