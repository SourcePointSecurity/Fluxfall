#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PrismRules.h"
#include "UnrealClient.h"

void FluxBrassArtTrial(AField& F,float Previous)
{
    using namespace Brassline;
    struct FView
    {
        TWeakObjectPtr<AField> Owner;
        int32 Model=Bobbin,Photos=0,Tests=0,Clip=0;
        float Start=0;
        bool Ready=false,Closed=false,Shot=false,Cycled=false,Off=false,Replaced=false,Seated=false;
    };
    static FView S;
    if(S.Owner.Get()!=&F||Previous<=0){S=FView{};S.Owner=&F;}
    if(S.Closed)return;
    const auto M=S.Model;
    const float Time=F.Clock;
    auto* PC=Cast<APlayerController>(F.GetController());
    const bool Photos=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Check=[&](bool Yes,const TCHAR* Note)
    {
        ++S.Tests;
        if(Yes||F.TrialFail)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("BrassArt FAIL %s model=%d t=%.3f at=%.3f reload=%.3f ammo=%d"),
            Note,M,Time,Time-S.Start,F.Reload,F.Ammo);
    };
    auto Finish=[&]()
    {
        S.Closed=true;
        UE_LOG(LogTemp,Display,TEXT("BrassArt complete %s views=%d assertions=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Photos,S.Tests);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!PC||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||Time>32)
        Check(false,TEXT("disposable art profile required"));
    if(F.TrialFail){Finish();return;}
    if(Time<.21f)return;
    if(!S.Ready)
    {
        F.Proof.Enter(F,true);F.Menu=F.Tree=F.Proof.Console=false;
        F.Proof.Setup.Lane=3;F.Proof.Restart(F);
        F.P->StyleBits=4095;F.P->PrismMask=255;F.P->PrismRepair();
        S.Ready=true;
    }
    if(M>Shrike)
    {
        if(FScreenshotRequest::IsScreenshotRequested())return;
        F.P->Owned.AddUnique(0);F.P->Equip(0);F.Equip();
        Check(!F.BrassView.Active()&&!F.BrassView.Drive.IsValid(),TEXT("rig released"));
        for(auto& Part:F.VectorParts)Check(!Part->IsVisible(),TEXT("no leaked mechanism"));
        Check(S.Photos==28,TEXT("gallery length"));Finish();return;
    }
    if(!S.Start)
    {
        auto& P=*F.P;
        const int32 Id=336+(M-Bobbin)*16;
        if(P.GunCount()<=Id||P.Gun(Id).Model!=M){Check(false,TEXT("base gun"));Finish();return;}
        P.Owned.AddUnique(Id);P.Skins[Id]=0;
        Check(P.PrismFit(Id,Prism::Pair(1+(M-Bobbin)%4,5+(M-Bobbin)%4))&&P.Equip(Id),TEXT("attachments"));
        F.Equip();F.FillMag();F.Swap=F.Cast=F.Kick=F.Fire=F.Reload=F.Aim=0;
        F.BlockTrigger=false;F.ToastTime=0;F.Cursor=P.Owned.IndexOfByKey(Id);
        PC->SetControlRotation(FRotator(0,0,0));
        S.Start=Time;S.Clip=F.Ammo;
        S.Shot=S.Cycled=S.Off=S.Replaced=S.Seated=false;
    }
    const TCHAR* Titles[]={TEXT("Bobbin"),TEXT("Ratchet"),TEXT("Accord"),TEXT("Shrike")};
    auto Snap=[&](const TCHAR* Pose)
    {
        ++S.Photos;
        if(!Photos)return;
        Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("no overlap"));
        const auto File=FString(TEXT("Rig"))+Titles[M-Bobbin]+Pose+TEXT(".png");
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
    };
    const float U=Time-S.Start;
    auto At=[&](float T){return Previous-S.Start<T&&U>=T;};
    const auto Input=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey Key,bool On)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Input,Key,On?1.f:0.f,Time-Previous,1,FPlatformTime::Cycles64()));
    };
    Axis(EKeys::Gamepad_LeftTriggerAxis,U>.49f&&U<1.09f);
    Axis(EKeys::Gamepad_RightTriggerAxis,U>1.34f&&U<(M==Accord?1.89f:M==Shrike?1.66f:1.48f));
    if(At(2.63f)||At(2.71f))
        PC->InputKey(FInputKeyEventArgs(nullptr,Input,EKeys::Gamepad_FaceButton_Left,
            At(2.63f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    const auto& Rig=F.BrassView;
    if(!Rig.Drive.IsValid()||Rig.Model!=M||!F.Weapon->GetNumSections()||!F.ReloadMag->GetNumSections())
        {Check(false,TEXT("moving assembly"));Finish();return;}
    if(At(.40f))
    {
        bool Lit=false;
        for(auto& Signal:Rig.Lamps)Lit|=Signal.IsValid();
        Check(Lit,TEXT("authored lamp key"));
        for(int I=0;I<4;++I)
        {
            auto* A=F.VectorParts[I].Get();
            const bool Needed=I!=2||M==Accord||M==Shrike;
            Check(A->IsVisible()==Needed&&(!Needed||(A->GetNumSections()&&A->GetAttachParent()==F.Weapon.Get())),TEXT("mounted parts"));
        }
        constexpr double X[]={73,66,76,34};
        Check(F.Weapon->GetComponentTransform().InverseTransformPosition(Tip(F)).Equals({X[M-Bobbin],0,2.5},.01),TEXT("muzzle seat"));
        Snap(TEXT("Ready"));
    }
    if(At(.89f)){Check(F.Aim>.94f,TEXT("aim"));Snap(TEXT("Zoom"));}
    if(!S.Shot&&U>1.3f&&U<2.1f&&F.Ammo<S.Clip&&F.Energy>0)
    {
        S.Shot=true;
        Check(Rig.Stroke<-.25f&&F.FlashLight->IsVisible(),TEXT("muzzle and bolt"));
        if(M==Shrike)Check(!F.VectorParts[2]->IsVisible(),TEXT("single rocket handoff"));
        Snap(TEXT("Flash"));
    }
    if(At(M==Ratchet?1.55f:M==Accord?1.78f:1.51f))
    {
        Check(S.Shot,TEXT("shot sampled"));
        if(M==Ratchet)
        {
            auto Wrist=F.Weapon->GetRelativeTransform().InverseTransformPosition(F.Hands.DebugState(F).Wrist);
            Check(Rig.Cradle<-.65f&&FMath::Abs(Wrist.X-(32.+Rig.Cradle))<.03,TEXT("pump follows support"));
        }
        if(M==Bobbin)Check(F.Ammo<=S.Clip-2,TEXT("pair released"));
        if(M==Accord)Check(F.Brass.Rotor()>.3f,TEXT("sustained feed"));
        S.Cycled=true;Snap(TEXT("Return"));
    }
    if(F.Reload>0)
    {
        const float R=1.f-F.Reload/F.P->ReloadTime();
        if(R>.215f&&!S.Off){S.Off=true;Snap(TEXT("Drop"));}
        if(R>.417f&&!S.Replaced)
        {
            if(M==Accord)Check(!F.VectorParts[0]->IsVisible()&&!F.ReloadMag->IsVisible(),TEXT("belt leaves with feed"));
            S.Replaced=true;Snap(TEXT("Exchange"));
        }
        if(R>.61f&&!S.Seated)
        {
            Check(F.Hands.DebugState(F).ContactError<.01,TEXT("magazine seating"));
            if(M==Accord)Check(F.VectorParts[0]->IsVisible(),TEXT("belt returned"));
            S.Seated=true;Snap(TEXT("Load"));
        }
    }
    else if(U>3.f)
    {
        Check(S.Cycled&&S.Off&&S.Replaced&&S.Seated&&F.Ammo==F.P->Magazine(),TEXT("full reload"));
        S.Start=0;++S.Model;
    }
}
#endif
