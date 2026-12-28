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

// The proof profile belongs only to the nonshipping trial. Sample the actual
// input, sight and reload paths instead of overriding the meshes for captures.
void FluxAuroraArtTrial(AField& F,float Previous)
{
    using namespace AuroraBook;
    struct FView
    {
        TWeakObjectPtr<AField> Owner;
        int32 Model=Fanlight,Photos=0,Tests=0,Stock=0;
        float Start=0,NearFov=0;
        bool Ready=false,Closed=false,Shot=false,Cycled=false,Off=false,Replaced=false,Seated=false;
        bool Trigger=false,Pump=false;
    };
    static FView S;
    if(S.Owner.Get()!=&F||Previous<=0){S=FView{};S.Owner=&F;}
    if(S.Closed)return;
    const int32 M=S.Model;
    const float Time=F.Clock;
    auto* PC=Cast<APlayerController>(F.GetController());
    const bool Photos=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const bool Old=FOpticMount::Classic();
    auto Check=[&](bool Yes,const TCHAR* Note)
    {
        ++S.Tests;
        if(Yes||F.TrialFail)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("AuroraArt FAIL %s model=%d t=%.3f at=%.3f reload=%.3f ammo=%d"),
            Note,M,Time,Time-S.Start,F.Reload,F.Ammo);
    };
    auto Finish=[&]()
    {
        S.Closed=true;
        UE_LOG(LogTemp,Display,TEXT("AuroraArt complete %s views=%d assertions=%d classic=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Photos,S.Tests,int(Old));
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!PC||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||Time>58)
        Check(false,TEXT("requires disposable offscreen visual profile"));
    if(F.TrialFail){Finish();return;}
    if(Time<.21f)return;
    if(!S.Ready)
    {
        F.Proof.Enter(F,true);F.Menu=F.Tree=F.Proof.Console=false;
        F.Proof.Setup.Lane=3;F.Proof.Restart(F);
        F.P->StyleBits=4095;F.P->PrismMask=255;F.P->PrismRepair();
        S.Ready=true;
    }
    if(M>Tine)
    {
        if(FScreenshotRequest::IsScreenshotRequested())return;
        F.P->Owned.AddUnique(0);F.P->Equip(0);F.Equip();
        Check(!F.AuroraView.Active()&&!F.AuroraView.Drive.IsValid(),TEXT("rig release"));
        for(auto& Part:F.VectorParts)Check(!Part->IsVisible(),TEXT("no leaked motion"));
        Check(S.Photos==48,TEXT("gallery length"));Finish();return;
    }
    const int32 Index=M-Fanlight;
    const bool Prize=(Index%2)==0;
    const int32 Base=First+Index*Variants;
    const int32 Id=Prize?Weapon(Index/2):Base;
    if(!S.Start)
    {
        auto& P=*F.P;
        if(P.GunCount()<=Id||P.Gun(Id).Model!=M){Check(false,TEXT("missing receiver"));Finish();return;}
        if(Prize)
        {
            P.Owned.AddUnique(Base);P.Equip(Base);F.Equip();
            auto CountIndices=[&](int32 GunId)
            {
                F.VectorView.Preview(F,M,0,GunId);
                int32 Count=0;
                for(int32 N=0;N<F.DisplayGun->GetNumSections();++N)
                    if(const auto* Section=F.DisplayGun->GetProcMeshSection(N))Count+=Section->ProcIndexBuffer.Num();
                return Count;
            };
            const int32 Regular=CountIndices(Base);
            const int32 Rare=CountIndices(Id);
            Check(Regular>0&&Rare>Regular,TEXT("dungeon silhouette on bench"));
            Check(!F.AuroraView.Bound[4]&&F.AuroraView.SignatureZone<0,TEXT("standard receiver geometry"));
        }
        P.Owned.AddUnique(Id);P.Skins[Id]=0;
        if(Index!=0&&M!=Tine)
            Check(P.PrismFit(Id,Prism::Pair(Index,4+Index)),TEXT("attachment pairing"));
        Check(P.Equip(Id),TEXT("equipped"));
        F.Equip();F.FillMag();F.Swap=F.Cast=F.Kick=F.Fire=F.Reload=F.Aim=0;
        F.BlockTrigger=false;F.ToastTime=0;F.Cursor=P.Owned.IndexOfByKey(Id);
        PC->SetControlRotation(FRotator(0,0,0));
        S.Start=Time;S.Stock=F.Ammo;
        S.Shot=S.Cycled=S.Off=S.Replaced=S.Seated=S.Trigger=S.Pump=false;
    }
    static const TCHAR* const Titles[]={TEXT("Sunspoke"),TEXT("Tapper"),TEXT("Counterflow"),TEXT("Longspur"),TEXT("Lockwing"),TEXT("Tine")};
    auto Snap=[&](const TCHAR* Pose)
    {
        ++S.Photos;
        if(!Photos)return;
        Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("no overlap"));
        const auto File=FString(Old?TEXT("Iron"):TEXT("Rig"))+Titles[Index]+Pose+TEXT(".png");
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
    };
    const float U=Time-S.Start;
    auto At=[&](float T){return Previous-S.Start<T&&U>=T;};
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey Key,bool On)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,On?1.f:0.f,Time-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Press=[&](FKey Key,float T)
    {
        if(At(T)||At(T+.09f))
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    Axis(EKeys::Gamepad_LeftTriggerAxis,U>.41f&&U<1.48f);
    Axis(EKeys::Gamepad_RightTriggerAxis,U>1.81f&&U<((M==Cicada||M==Stoker)?2.29f:2.f));
    Press(EKeys::Gamepad_LeftThumbstick,1.04f);
    Press(EKeys::Gamepad_FaceButton_Left,3.12f);
    const auto& Rig=F.AuroraView;
    if(!Rig.Drive.IsValid()||Rig.Model!=M||!F.Weapon->GetNumSections()||!F.ReloadMag->GetNumSections())
        {Check(false,TEXT("moving assembly"));Finish();return;}
    if(At(.31f))
    {
        Check(Rig.Lamps[0].IsValid(),TEXT("receiver signal"));
        Check(Rig.SignatureZone==Zone(Id),TEXT("correct dungeon"));
        Check(F.Hands.DebugState(F).Valid,TEXT("two handed pose"));
        for(int I=0;I<6;++I)
        {
            auto* A=F.VectorParts[I].Get();
            const bool Needed=I!=4||Prize;
            Check(A->IsVisible()==(Needed&&(I!=5||Old))&&(!Needed||(A->GetNumSections()&&A->GetAttachParent()==F.Weapon.Get())),TEXT("assembly and sights"));
        }
        if(Prize)Check(Rig.Lamps[5].IsValid(),TEXT("dungeon emitter"));
        const auto Local=F.Weapon->GetComponentTransform().InverseTransformPosition(Rig.Tip(F));
        Check(Local.Equals(FVector(AuroraMotion::Barrel[Index],0,2.5),.01),TEXT("muzzle plane"));
        Snap(TEXT("Ready"));
    }
    const bool FirstView=At(.947f),SecondView=At(1.41f);
    if(FirstView||SecondView)
    {
        Check(F.Aim>.98f&&F.Optic.Ring.High==(SecondView&&!Old),TEXT("aim and boost"));
        Check(F.Sights.Ready()!=Old,TEXT("correct sight type"));
        if(FirstView)S.NearFov=F.Eye->FieldOfView;
        if(!Old)
        {
            const auto Inverse=F.Eye->GetComponentTransform().Inverse();
            const auto Aim=Inverse.TransformPosition(F.Sights.Center());
            const auto Rim=Inverse.TransformPosition(F.Sights.Rim());
            const double Radius=FVector::Dist(Aim,Rim);
            Check(Aim.X>2.&&Radius/Aim.X>.03&&FMath::Sqrt(Aim.Y*Aim.Y+Aim.Z*Aim.Z)<Radius*.21,TEXT("optic center"));
            if(SecondView)Check(F.Eye->FieldOfView<S.NearFov-3,TEXT("optical power"));
        }
        Snap(FirstView?TEXT("Aim"):TEXT("Boost"));
    }
    if(U>1.79f&&U<2.83f)
    {
        const auto Hand=F.Hands.DebugState(F);
        const double Pull=F.VectorParts[3]->GetRelativeRotation().Pitch;
        if(Hand.TriggerYaw<-1.0&&FMath::Abs(Pull-1.2*Hand.TriggerYaw)<.08)S.Trigger=true;
        if(M==Tapper&&Rig.Cradle<-.6f)
        {
            auto Wrist=F.Weapon->GetRelativeTransform().InverseTransformPosition(Hand.Wrist);
            Check(FMath::Abs(Wrist.X-(32.+Rig.Cradle))<.035,TEXT("offhand on pump"));
            S.Pump=true;
        }
        if(!S.Shot&&F.Ammo<S.Stock)
        {
            S.Shot=true;
            Check(Rig.Stroke<-.11f&&F.Energy>0&&F.FlashLight->IsVisible(),TEXT("muzzle and bolt"));
            Snap(TEXT("Flash"));
        }
        if(At(2.083f))
        {
            Check(S.Shot,TEXT("shot sampled"));
            S.Cycled=true;Snap(TEXT("Return"));
        }
    }
    if(F.Reload>0)
    {
        const float R=1.f-F.Reload/F.P->ReloadTime();
        if(R>.182f&&!S.Off){S.Off=true;Snap(TEXT("Drop"));}
        if(R>.417f&&!S.Replaced)
        {
            if(M==Cicada)Check(!F.VectorParts[0]->IsVisible()&&!F.ReloadMag->IsVisible(),TEXT("tape disconnect"));
            S.Replaced=true;Snap(TEXT("Exchange"));
        }
        if(R>.646f&&!S.Seated)
        {
            Check(F.Hands.DebugState(F).ContactError<.01,TEXT("magazine seating"));
            S.Seated=true;Snap(TEXT("Load"));
        }
    }
    else if(U>3.54f)
    {
        Check(S.Cycled&&S.Trigger&&(M!=Tapper||S.Pump),TEXT("linked motion"));
        Check(S.Off&&S.Replaced&&S.Seated&&F.Ammo==F.P->Magazine(),TEXT("full reload"));
        S.Start=0;++S.Model;
    }
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Finish.h"
#include "Gunplay.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAuroraPoseTrial,"Flux.Aurora.ReceiverMotion",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FAuroraPoseTrial::RunTest(const FString&)
{
    using namespace AuroraBook;
    int32 Seen=0;
    for(int32 M=Fanlight;M<=Tine;++M)
    {
        const FString Prefix=Enamel::Model(M);
        TestEqual(TEXT("Catalog receiver"),FAuroraRig::Identify(Prefix+TEXT("_frame")),M);
        TestEqual(TEXT("Match box or magazine"),Gunplay::Detachable(M),M!=Cicada);
        const int32 I=M-Fanlight;
        for(int32 Hz:{24,30,60,90,144,240})
        {
            AuroraMotion::FDrive D;
            D.Fire(M,.16f,1,true);
            for(int J=0;J<=Hz;++J)
            {
                const float T=float(J)/Hz;
                D.Advance(1.f/Hz,1-T,T,1);
                const auto Links=D.Solve(M,J!=1,J>1);
                const auto Trigger=AuroraMotion::Trigger(Links.Kick);
                if(Links.Return<0.f||Links.Return>1.f||Links.Stroke>0.f||
                    Links.Stroke<-AuroraMotion::Slides[I]||Trigger.Pitch>0.f||
                    (J==0&&Links.Stroke>=-.1f)||(J==Hz&&Links.Stroke!=0.f)||
                    (M==Tapper&&Links.Motion[0].Shift.X!=Links.Cradle)||
                    (M==Cicada&&Links.Present[0]!=(J>1))||
                    ((M==Longspur||M==Fanlight)&&Links.Present[2]!=(J!=1)))
                    return TestTrue(TEXT("Mechanical limits and payload visibility"),false);
                ++Seen;
            }
            TestTrue(TEXT("Actuator rack on magazine seating"),D.Solve(M,true,true,.76f).Stroke<-.5f);
        }
    }
    for(int32 ZoneId=0;ZoneId<3;++ZoneId)
        TestNotNull(TEXT("Dungeon inspection kit"),FAuroraRig::Unique(Weapon(ZoneId)));
    return TestTrue(TEXT("Sampled all mechanical families"),Seen==6*(24+30+60+90+144+240+6));
}
#endif
