#include "Field.h"
#include "MachinedPose.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

void FluxRivetArtTrial(AField& F,float Previous)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxShoulder"))){
        extern void FluxShoulderTrial(AField&,float);
        FluxShoulderTrial(F,Previous);return;
    }
    struct FGallery
    {
        TWeakObjectPtr<AField> Owner;
        int32 Index=0,Checks=0,Fit=0,Photos=0,Before=0,Launched=0,Ammo=0;
        float Since=0,Shot=-1;
        bool Started=false,Closed=false,Taken=false;
    };
    static FGallery S;
    if(S.Owner.Get()!=&F||Previous<=0){S=FGallery{};S.Owner=&F;}
    if(S.Closed)return;
    const float Time=F.Clock;
    const bool Old=FRivetAction::Classic();
    const bool Frames=FParse::Param(FCommandLine::Get(),TEXT("FluxMachinedArt"));
    const bool Plain=Old||FParse::Param(FCommandLine::Get(),TEXT("ClassicMachined"));
    auto* PC=Cast<APlayerController>(F.GetController());
    auto& Rig=F.RivetFX;
    auto Check=[&](bool Pass,const TCHAR* Why)
    {
        ++S.Checks;
        if(Pass||F.TrialFail)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("RivetArt FAIL %s fit=%d shot=%d t=%.3f"),Why,S.Fit,S.Index,Time);
    };
    auto Finish=[&]()
    {
        S.Closed=true;
        UE_LOG(LogTemp,Display,TEXT("RivetArt complete %s checks=%d families=%d shots=%d cases=%d bounces=%d peak=%d frames=%d classic=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Checks,S.Fit,Rig.Reports,Rig.Launches,Rig.Bounces,Rig.Peak,S.Photos,int(Old));
        if(Frames)UE_LOG(LogTemp,Display,TEXT("MachinedArt complete %s classic=%d photos=%d"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"),int(Plain),S.Photos);
        FPlatformMisc::RequestExit(false);
    };
    Check(F.Test&&F.TrialMode&&PC&&F.P&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&Time<58.f,TEXT("requires disposable offscreen trial"));
    if(F.TrialFail){Finish();return;}
    if(Time<.23f)return;
    if(!S.Started)
    {
        F.Proof.Enter(F,true);F.Menu=F.Tree=F.Proof.Console=false;
        F.Proof.Setup.Lane=3;F.Proof.Restart(F);
        S.Started=true;
    }
    auto Equip=[&](int32 M)
    {
        int32 Id=0;
        while(Id<F.P->GunCount()&&F.P->Gun(Id).Model!=M)++Id;
        if(Id>=F.P->GunCount()){Check(false,TEXT("catalogue gap"));return;}
        F.P->Owned.AddUnique(Id);
        F.P->Equipped=Id;F.Equip();F.FillMag();
        F.Swap=F.Cast=F.Kick=F.Fire=F.Reload=F.Aim=0;
        F.BlockTrigger=false;F.ToastTime=0;F.Cursor=F.P->Owned.IndexOfByKey(Id);
        PC->SetControlRotation(FRotator(0,0,0));
        Check(Rig.Replaces(M)!=Old,TEXT("bound or classic"));
        if(Frames)Check(Rig.HasMachined()==(!Plain&&MachinedPose::Handles(M)),TEXT("jacket, motor and teardown"));
        FVector Origin,Axis;
        Check(Rig.Port(F,Origin,Axis)!=Old,TEXT("datum available"));
        if(!Old)
        {
            const auto& P=Rivet::Ports[M];
            const auto Local=F.Weapon->GetComponentTransform().InverseTransformPosition(Origin);
            Check(Local.Equals(FVector(P.X,P.Y,P.Z),.01)&&FMath::Abs(Axis.SizeSquared()-1)<.001,TEXT("directional datum"));
        }
    };
    // One real equip per tick. The gallery then exercises accepted controller reports.
    if(S.Fit<Rivet::Families){Equip(S.Fit++);return;}
    static constexpr int32 Gallery[]={0,2,5,6,7,8,9,10,11,12,24,31,35,40,44,48,50,52};
    static constexpr int32 Six[]={5,6,7,8,9,12};
    if(S.Index==(Frames?int32(UE_ARRAY_COUNT(Six)):int32(UE_ARRAY_COUNT(Gallery))))
    {
        if(FScreenshotRequest::IsScreenshotRequested())return;
        Check(S.Photos==(Frames?19:int32(UE_ARRAY_COUNT(Gallery))+2),TEXT("complete gallery"));
        if(Old)Check(!Rig.Live()&&!Rig.Reports&&!Rig.Launches,TEXT("baseline has no Rivet work"));
        else Check(Rig.Bounces>0&&Rig.Launches>(Frames?2:5)&&Rig.Peak<=Rivet::PoolSize,TEXT("world contacts and cap"));
        Rig.Reset();Check(!Rig.Live(),TEXT("teardown"));
        Finish();return;
    }
    const int M=Frames?Six[S.Index]:Gallery[S.Index];
    if(!S.Since)
    {
        Equip(M);S.Since=Time;S.Before=Rig.Reports;S.Launched=Rig.Launches;
        S.Shot=-1;S.Ammo=F.Ammo;S.Taken=false;
    }
    const float U=Time-S.Since;
    auto At=[&](float T){return Previous-S.Since<T&&U>=T;};
    auto Image=[&](const TCHAR* Moment)
    {
        ++S.Photos;
        if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
        Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("distinct frames"));
        const auto Name=Frames?FString::Printf(TEXT("Machined%s%02d%s.png"),Plain?TEXT("Old"):TEXT("New"),M,Moment):
                       FString::Printf(TEXT("Rivet%s%02d%s.png"),Old?TEXT("Old"):TEXT("New"),M,Moment);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
    };
    const auto Pad=FInputDeviceId::CreateFromInternalId(0);
    const bool Sustained=M==10||M==31||M==35||M==24;
    auto Axis=[&](FKey Key,bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Pad,Key,Down?1.f:0.f,Time-Previous,1,FPlatformTime::Cycles64()));
    };
    Axis(EKeys::Gamepad_LeftTriggerAxis,Frames?U<.67f:(M==0||M==9||M==31||M==50)&&U<.91f);
    if(Frames)
    {
        if(At(.29f))Image(TEXT("Sight"));
        if(At(.98f))Image(TEXT("Hip"));
        if(M==7&&At(1.43f))Image(TEXT("Exchange"));
    }
    Axis(EKeys::Gamepad_RightTriggerAxis,U>.35f&&U<(M==40?.77f:Sustained?.92f:.48f));
    if(S.Shot<0&&F.Ammo<S.Ammo)S.Shot=Time;
    const float Wait=M==2?.267f:M==5?.161f:.072f;
    if(S.Shot>=0&&Time-S.Shot>=Wait&&!S.Taken)
    {
        S.Taken=true;Image(TEXT("Cycle"));
    }
    if(M==7&&(At(.85f)||At(.94f)))
        PC->InputKey(FInputKeyEventArgs(nullptr,Pad,EKeys::Gamepad_FaceButton_Left,At(.85f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    if(M==31||M==10)
    {
        if(At(1.13f))PC->SetControlRotation(FRotator(-46,61,0));
        if(At(1.57f))Image(TEXT("Floor"));
    }
    if(U>(M==31||M==10||M==7?1.84f:1.19f))
    {
        Check(S.Taken&&(Old||Rig.Reports>S.Before),TEXT("trigger reached the receiver"));
        if(!Old&&Rivet::Gas(M))Check(S.Launched==Rig.Launches,TEXT("thermal pressure only"));
        S.Since=0;++S.Index;
    }
}
#endif
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRivetMotionCheck,"Flux.Rivet.ReceiverMotion",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FRivetMotionCheck::RunTest(const FString&)
{
    for(int32 I=0;I<Rivet::Families;++I)
    {
        const auto Seat=Rivet::Ports[I];
        TestTrue(TEXT("outside receiver"),Seat.Y>0&&Seat.Y<14&&Seat.Z<9);
        Rivet::FCycle Cycle;Cycle.Press(I,.3f);
        TestEqual(TEXT("Each wheel feed retains fired brass"),Cycle.Held,Seat.Feed==Rivet::EFeed::Hold?1:0);
        if(Seat.Feed==Rivet::EFeed::Belt){
            const auto Case=Rivet::Launch(I,41,false),Link=Rivet::Launch(I,42,true);
            TestTrue(TEXT("Link tumbles underneath its case"),Case.Up>0&&Link.Up<0&&Case.Side>Link.Side);
        }
        for(int J=0;J<144;++J)
        {
            Cycle.Step(.01f);
            const auto Pose=Cycle.Sample(I,0);
            if(Pose.X>0||Pose.Mist<0||Pose.Mist>1)return TestTrue(TEXT("bounded stroke"),false);
        }
        TestTrue(TEXT("cooldown"),Cycle.Heat==0&&Cycle.Sample(I,0).Mist==0);
    }
    return !HasAnyErrors();
}
#endif
