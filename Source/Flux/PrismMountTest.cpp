#include "PrismHardware.h"
#include "AuroraBook.h"
#include "Field.h"
#include "PrismRules.h"
#include "Finish.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSeatSweep,"Flux.Prismforge.Seats",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSeatSweep::RunTest(const FString&)
{
    using namespace PrismHardware;
    int32 Checked=0,Sliding=0;
    for(int32 N=0;const auto* Seat=Find(N);++N)
    {
        ++Checked;
        Sliding+=Seat->Traveling?1:0;
        for(bool Side:{false,true})
        {
            const FTransform Holder=Seat->Local(Side,true);
            const FTransform Part=Seat->Local(Side,false);
            const FVector A=Holder.TransformPosition({0.,0.,-.5});
            const FVector B=Holder.TransformPosition({0.,0.,.5});
            const FVector Axis=Side?FVector(0,-1,0):FVector::UpVector;
            const FVector Foot=Part.TransformPosition(Side?FVector::ZeroVector:FVector(0,0,-2.9));
            if(Holder.ContainsNaN()||Part.ContainsNaN()||Holder.GetScale3D().GetMin()<.1||
                FMath::PointDistToSegment(Foot,A,B)>.001||((B-A)|Axis)<=0.||
                (Side?(A.Y<Seat->Flank||Foot.Y>=Seat->Flank):(A.Z>Seat->Top||Foot.Z<=Seat->Top)))
            {
                AddError(FString::Printf(TEXT("Disconnected fitting for receiver %d side %d"),N,int32(Side)));
                return false;
            }
        }
    }
    TestTrue(TEXT("Unknown receiver has no mount"),Find(-1)==nullptr&&Find(999)==nullptr);
    TestEqual(TEXT("Dynamic rails"),Sliding,4);
    // The base five receivers each have a second, legacy mount.
    TestEqual(TEXT("Supported receivers"),Checked,AfterstormBook::Palisade+1+5);
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
void FPrismHardware::Trial(AField& F,float Previous)
{
    using namespace PrismHardware;
    struct FSweep
    {
        TWeakObjectPtr<AField> Field;
        int32 Tested=0,Slides=0,Views=0;
        bool Done=false;
    };
    static FSweep Run;
    if(Run.Field.Get()!=&F){Run=FSweep{};Run.Field=&F;}
    if(Run.Done)return;
    const float T=F.Clock;
    const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("ClassicReceivers"));
    auto At=[&](float S){return Previous<S&&T>=S;};
    auto Check=[&](bool OK,const TCHAR* S){
        if(OK)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Mounts FAILED %s t=%.3f receiver=%d checked=%d slides=%d views=%d"),S,T,Receiver,Run.Tested,Run.Slides,Run.Views);
    };
    auto End=[&](){
        Run.Done=true;
        UE_LOG(LogTemp,Display,TEXT("Mounts complete %s legacy=%d families=%d slides=%d views=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),int32(Legacy),Run.Tested,Run.Slides,Run.Views);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||T>22)
    {Check(false,TEXT("requires isolated rendered trial"));End();return;}
    auto Shot=[&](const TCHAR* S){
        ++Run.Views;
        if(!Gallery)return;
        Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("frame queue clear"));
        const FString Name=(Legacy?FString(TEXT("MountOld")):FString(TEXT("Mount")))+S+TEXT(".png");
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
    };
    if(At(.14f))
    {
        F.Proof.Enter(F,true);F.Menu=F.Tree=F.Proof.Console=false;
        F.P->PrismMask=255;F.P->PrismRepair();
        F.Proof.Setup.Lane=3;F.Proof.Restart(F);
        F.P->StyleBits=4095;
        Check(F.Fittings.Num()==Count&&Slide.IsValid()&&Slide->GetAttachParent()==F.Weapon.Get(),TEXT("component tree"));
    }
    if(F.TrialFail){End();return;}
    if(T<.15f)return;
    auto& Save=*F.P;
    auto Select=[&](int32 Model,int Code){
        int32 Id=0;
        while(Id<Save.GunCount()&&Save.Gun(Id).Model!=Model)++Id;
        if(Id>=Save.GunCount()){Check(false,TEXT("missing receiver"));return;}
        Save.Owned.AddUnique(Id);
        Check(Save.PrismFit(Id,Code)&&Save.Equip(Id),TEXT("fit and equip"));
        F.Equip();F.FillMag();F.Swap=F.Kick=F.Cast=F.Fire=F.Reload=0;F.BlockTrigger=false;
        F.Cursor=Save.Owned.IndexOfByKey(Id);F.ToastTime=0;
    };
    auto Verify=[&](int Group,bool Expected,int Kit){
        for(int32 I=0;I<SlotCount;++I)
        {
            const int J=Group+I*2;
            const auto& Mod=Modules[J/2];
            auto* Part=F.Fittings[J].Get();auto* Foot=F.Fittings[J+1].Get();
            const int32 Id=Prism::Part(Kit,I);
            const bool Visible=Expected&&Id!=0;
            Check(Part->IsVisible()==Visible&&Foot->IsVisible()==Visible,TEXT("piece and shoe visibility"));
            if(!Visible)continue;
            Check(Mod.Part==Id&&Part->GetNumSections()&&Foot->GetNumSections(),TEXT("slot geometry"));
            Check(Mod.Beacon.IsValid()&&Mod.Edge.IsValid()&&Mod.Gold==Save.PrismGold(Id),TEXT("independent lamp and trim"));
            Check(Part->GetAttachParent()==(Group==Bench?F.DisplayGun.Get():F.Weapon.Get()),TEXT("bounded parent"));
            if(Group==Twin)
            {
                const auto& Map=F.VectorParts[I?0:1]->GetRelativeTransform();
                Check(Part->GetRelativeScale3D().Y<0&&Part->GetRelativeLocation().Equals(Map.TransformPosition(Mod.Piece.GetTranslation()),.001),TEXT("mirror and offhand recoil"));
            }
        }
    };
    if(At(.38f))
    {
        for(int32 M=0;M<Highwater::ModelCount&&!F.TrialFail;++M)
        {
            const int32 Kit=Prism::Pair(1+M%4,5+(M/3)%4);
            Select(M,Kit);
            const int32 Index=Legacy&&M<=4?39+M:(M>=39?Highwater::Socket(M)+5:M);
            const auto* Seat=Find(Index);
            Check(Seat&&Receiver==Index,TEXT("receiver table indexed correctly"));
            if(!Seat)break;
            if(M==35)F.GlassView.Restore(F);
            Move(F);
            Verify(0,true,Kit);Verify(Twin,M==35,Kit);Verify(Bench,false,0);
            if(Seat->Traveling)
            {
                Slide->SetRelativeLocation(FVector(-2.05,0,0));
                Move(F);
                Check(F.Fittings[0]->GetRelativeLocation().Equals(Modules[0].Piece.GetTranslation()+FVector(-2.05,0,0),.001)
                    &&F.Fittings[2]->GetRelativeLocation().Equals(Modules[1].Piece.GetTranslation(),.001),TEXT("moving rail with fixed flank"));
                ++Run.Slides;
                Slide->SetRelativeLocation(FVector::ZeroVector);
            }
            F.Menu=true;F.Proof.Console=false;F.StyleView=4;F.DisplayStyle(Save.Equipped);
            Verify(0,false,0);Verify(Twin,false,0);Verify(Bench,true,Kit);
            F.HideStyle();F.Menu=false;
            Verify(0,true,Kit);Verify(Bench,false,0);
            ++Run.Tested;
        }
        if(F.TrialFail){End();return;}
        Select(0,Prism::Pair(1,5));
        Save.PrismMastery[0].Total=Prism::Cap;Move(F);
        Check(Modules[0].Gold&&!Modules[1].Gold,TEXT("mastered optic independent of coupler"));
    }
    auto* PC=CastChecked<APlayerController>(F.Controller);
    auto Axis=[&](FKey Key,bool Down){
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,Down?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
    };
    Axis(EKeys::Gamepad_LeftTriggerAxis,T>1.37f&&T<2.40f);
    Axis(EKeys::Gamepad_RightTriggerAxis,(T>3.15f&&T<3.25f)||(T>6.27f&&T<6.44f)||(T>7.39f&&T<7.54f));
    if(At(1.18f))Shot(TEXT("Hip"));
    if(At(1.95f)){Check(F.Aim>.95f&&Modules[0].Gold,TEXT("aim with optic"));Shot(TEXT("Aim"));}
    if(At(2.56f))Select(5,Prism::Pair(2,6));
    if(At(2.94f))Shot(TEXT("Scope"));
    if(At(3.04f))Select(2,Prism::Pair(3,7));
    if(At(3.39f))Shot(TEXT("Pump"));
    if(At(3.96f))Select(25,Prism::Pair(4,8));
    if(At(4.45f))Shot(TEXT("Link"));
    if(At(4.95f))Select(26,Prism::Pair(1,8));
    if(At(5.51f))Shot(TEXT("Recurve"));
    if(At(5.91f))Select(30,Prism::Pair(2,5));
    if(At(6.40f))Shot(TEXT("Cadence"));
    if(At(6.98f))Select(35,Prism::Pair(3,6));
    if(At(7.54f)){Verify(Twin,true,Prism::Pair(3,6));Shot(TEXT("Duet"));}
    if(At(8.10f))Select(38,Prism::Pair(4,7));
    if(At(8.57f))Shot(TEXT("Crown"));
    if(At(9.f)){Select(0,Prism::Pair(0,5));Verify(0,true,Prism::Pair(0,5));}
    if(At(9.53f))Shot(TEXT("Drop"));
    if(At(10.15f))
    {
        Select(0,Prism::Pair(1,8));F.Menu=true;F.Proof.Console=false;F.Tree=false;
        F.InspectYaw=-15;F.StyleView=4;F.DisplayStyle(Save.Equipped);
    }
    if(At(10.81f)){Verify(Bench,true,Prism::Pair(1,8));Verify(0,false,0);Shot(TEXT("Studio"));}
    if(At(11.21f)){F.HideStyle();F.Menu=false;Select(0,0);}
    if(At(11.89f))
    {
        Check(F.Weapon->IsVisible()&&!F.DisplayGun->IsVisible(),TEXT("close studio"));
        Verify(0,false,0);Verify(Twin,false,0);Verify(Bench,false,0);
        Shot(TEXT("Clean"));
    }
    if(T>12.13f&&!FScreenshotRequest::IsScreenshotRequested())
    {
        Check(Run.Tested==Highwater::ModelCount&&Run.Slides==(Legacy?3:4)&&Run.Views==12,TEXT("complete receiver run"));
        End();
    }
    else if(F.TrialFail)End();
}
#endif

