#include "Field.h"
#include "Hero.h"
#include "OperatorReels.h"
#include "OperatorModels.h"
#include "AfterimageRig.h"
#include "ProceduralMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "FluxShapeData.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
namespace DeckhandsValidation
{
#include "DeckhandsTrim.inl"
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxDeckhandsTest,"Flux.Studio.Deckhands",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxDeckhandsTest::RunTest(const FString&)
{
    using namespace Afterimage;
    constexpr int32 Expected[]={17012,18538,22200,19680,24382,22264,21124,28884,28776,24568};
    TSet<FString> Bound;
    int32 Total=0;
    for(int32 Index=0;Index<10;++Index)
    {
        const int32 Pilot=Index+12;
        int32 Faces=0;
        for(int32 J=0;J<=JointCount;++J)
        {
            const FString Name=J==JointCount?DeckhandsValidation::Stands[Index]:
                J>=ThighL?DeckhandsValidation::Trim[Index][J-ThighL]:Mesh(Pilot,J);
            if(!TestTrue(TEXT("Distinct deck key"),!Name.IsEmpty()&&!Bound.Contains(Name)))return false;
            Bound.Add(Name);
            if(J>=ThighL&&J<JointCount)
                if(!TestTrue(TEXT("Legacy combat part retained"),Name!=Mesh(Pilot,J)&&*Mesh(Pilot,J)))return false;
            FString Data;
            FluxShapeData::FParts Sections;
            const auto Path=FPaths::ProjectContentDir()/TEXT("Models")/(Name+TEXT(".tri"));
            if(!TestTrue(*Name,FFileHelper::LoadFileToString(Data,*Path)&&
               FluxShapeData::Read(Data.GetCharArray().GetData(),Data.Len(),Sections)&&Sections.Num()>1))return false;
            double Highest=-1000.;
            for(const auto& Section:Sections)
            {
                Faces+=Section.Value.Faces.Num();
                if(J==JointCount)for(const FVector& V:Section.Value.V)Highest=FMath::Max(Highest,V.Z);
            }
            if(J==JointCount)TestTrue(TEXT("Boot contact plane"),FMath::Abs(Highest+49.)<.0001);
        }
        TestEqual(TEXT("Turntable triangles"),Faces,Expected[Index]);
        Total+=Faces;
        for(int32 Move=0;Move<3;++Move)
        {
            FTransform FirstPose[JointCount],SecondPose[JointCount];
            Pose(Pilot,EMove(Move),0.f,FirstPose);
            Pose(Pilot,EMove(Move),.295f,SecondPose);
            TestFalse(TEXT("Original instrument clip"),FirstPose[Afterimage::Device].Equals(SecondPose[Afterimage::Device],.01));
            for(int32 J=0;J<JointCount;++J)
                if(!TestTrue(TEXT("Original socket"),!SecondPose[J].ContainsNaN()&&SecondPose[J].GetRotation().IsNormalized()))return false;
        }
    }
    TestEqual(TEXT("Articulated parts and platforms"),Bound.Num(),190);
    TestEqual(TEXT("Turntable triangle budget"),Total,227428);
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace DeckhandsReplay
{
struct FSession
{
    TWeakObjectPtr<UProceduralMeshComponent> Pool[Afterimage::JointCount+1];
    FTransform Rest[5]{},Fixed[5]{};
    TArray<uint8> Original;
    double Reach=0.,Stride=0.,Tool=0.;
    int32 Frames=0,Parts=0,Cloth=0,Shots=0;
};
}

void FluxDeckhandsFlightTest(AField& F,APlayerController& PC,float Prev)
{
    using namespace Afterimage;
    using namespace DeckhandsReplay;
    static FSession Replay;
    static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicDeckhands"))||FStudioPortrait::Classic();
    const auto& Suit=F.Deck.CastRig;
    const float Now=F.Clock;
    const auto Pad=FInputDeviceId::CreateFromInternalId(0);
    auto Due=[&](float T){return Prev<T&&T<=Now;};
    auto Press=[&](FKey Key,float T){
        if(Due(T)||Due(T+.071f))
            PC.InputKey(FInputKeyEventArgs(nullptr,Pad,Key,Due(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Snapshot=[&](){
        TArray<uint8> Bytes;
        UGameplayStatics::SaveGameToMemory(F.P.Get(),Bytes);
        return Bytes;
    };
    auto Check=[&](bool Pass,const TCHAR* Note){
        if(!Pass){
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Deckhands FAIL %s t=%.3f hero=%d deck=%d bound=%d full=%d active=%.3f shots=%d"),
                Note,Now,F.P->Hero,F.Deck.Selected,Suit.Last,int(Suit.Whole),Suit.Performance,Replay.Shots);
            FPlatformMisc::RequestExit(false);
        }
        return Pass;
    };
    auto Capture=[&](const FString& Name){
        ++Replay.Shots;
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    };
    auto Part=[&](int32 J){
        return J==Body?F.DisplayGun.Get():J==Head?F.Deck.Drive.Get():Suit.Part[J].Get();
    };
    if(Prev<=0.f){
        Replay=FSession{};
        F.Tune[6]=1;
        Replay.Original=Snapshot();
        if(!Check(!Replay.Original.IsEmpty(),TEXT("preview isolation snapshot")))return;
    }
    // Walk through the first twelve on the controller. This also exercises
    // the transition from a different rig to the shared component pool.
    constexpr float Hop=.24f,Lead=.27f;
    constexpr int32 Markers[]={HandL,HandR,BootL,BootR,Afterimage::Device};
    for(int32 H=1;H<12;++H)
        Press(H&1?EKeys::Gamepad_DPad_Right:EKeys::Gamepad_RightShoulder,Lead+(H-1)*Hop);
    const float Begin=Lead+11*Hop;
    const float Length=Classic?.83f:9.23f;
    const float End=Begin+10*Length;
    if(!Check(Now<=End+5.f,TEXT("sequence watchdog")))return;
    for(int32 Pilot=12;Pilot<=21;++Pilot)
    {
        const float Start=Begin+(Pilot-12)*Length;
        Press(Pilot&1?EKeys::Gamepad_DPad_Right:EKeys::Gamepad_RightShoulder,Start);
        if(!Classic&&Now>Start+1.f&&Now<=Start+9.f&&Suit.Last==Pilot&&Suit.Performance>.98){
            const bool Sprint=Now>=Start+7.8f;
            for(int32 K=0;K<5;++K){
                const auto* C=Part(Markers[K]);
                if(!Check(C&&C->IsVisible(),TEXT("limb visible through gesture")))return;
                if(K<4&&(K>=2)!=Sprint)continue;
                const auto& Location=C->GetRelativeTransform();
                double& Peak=K==4?Replay.Tool:K>=2?Replay.Stride:Replay.Reach;
                for(const FVector& Tip:{FVector::ZeroVector,FVector(0.,0.,-9.),FVector(8.,0.,0.)})
                    Peak=FMath::Max(Peak,FVector::Dist(Replay.Rest[K].TransformPosition(Tip),Location.TransformPosition(Tip)));
            }
        }
        for(int32 M=0;M<(Classic?1:3);++M)
        {
            if(!Due(Start+(Classic?.59f:M==0?.79f:M==1?3.66f:8.65f)))continue;
            if(!Check(Available(Pilot)&&F.Deck.Selected==Pilot&&F.Deck.Shown==Pilot&&Suit.Last==Pilot&&
               Suit.Whole!=Classic&&F.Deck.Mechanism==Pilot&&F.Deck.Visible&&!F.Deck.Fitting&&!F.Ready&&
               F.Deck.Portrait.Active==INDEX_NONE&&F.P->Hero==0&&Replay.Original==Snapshot(),
               TEXT("controller selection or profile isolation")))return;
            if(!Check((M?Suit.Performance>.98:Suit.Performance==0.)&&!Suit.StageRoot.ContainsNaN()&&
               FMath::Abs(Suit.StandOffset+(Classic?0.:89.))<.001,TEXT("stationary footbed or blend")))return;
            int32 Triangles=0,Coated=0,Lower=0;
            for(int32 J=0;J<=JointCount;++J)
            {
                auto* C=Part(J);
                if(Classic&&J>Waist){
                    if(!Check(!C||!C->IsVisible(),TEXT("legacy limb leakage")))return;
                    continue;
                }
                if(Pilot==12&&M==0)Replay.Pool[J]=C;
                if(!Check(C&&C==Replay.Pool[J].Get()&&C->IsVisible()&&C->IsRegistered()&&!C->IsCollisionEnabled()&&
                    !C->GetComponentTransform().ContainsNaN()&&C->GetComponentTransform().GetRotation().IsNormalized()&&
                    (J==Body||C->GetAttachParent()==F.DisplayGun.Get())&&C->GetNumSections()>0,
                    TEXT("pooled skeleton binding")))return;
                int32 Covered=0;
                for(int32 K=0;K<C->GetNumSections();++K)
                {
                    const auto* Geometry=C->GetProcMeshSection(K);
                    auto* Coat=Cast<UMaterialInstanceDynamic>(C->GetMaterial(K));
                    if(!Check(Geometry&&!Geometry->ProcIndexBuffer.IsEmpty()&&Coat,TEXT("missing surface")))return;
                    Triangles+=Geometry->ProcIndexBuffer.Num()/3;
                    const auto* Weave=Cast<UTexture2D>(Coat->K2_GetTextureParameterValue(TEXT("LacquerTile")));
                    if(!Weave)continue;
                    if(!Check(Weave==OperatorModels::Cloth()&&Weave->GetSizeX()==4096&&Weave->GetSizeY()==4096&&
                       !Weave->SRGB&&!Weave->VirtualTextureStreaming,TEXT("fabric detail")))return;
                    ++Covered;
                }
                if(J>=ThighL&&J<=BootR){
                    if(!Check(Covered>=2,TEXT("greave or shoe uncoated")))return;
                    Lower+=Covered;
                }
                ++Replay.Parts;
                Coated+=Covered;
            }

            if(!Check(Triangles>(Classic?7500:17000)&&Coated>30&&F.Reel.Playing==FReel::Hero(Pilot)&&
               F.Reel.Frame>=0&&F.Reel.Surface.IsValid(),TEXT("costume or playable footage")))return;
            Replay.Cloth+=Coated;
            if(!Classic&&M==0){
                Replay.Reach=Replay.Stride=Replay.Tool=0.;
                for(int32 K=0;K<5;++K)Replay.Rest[K]=Part(Markers[K])->GetRelativeTransform();
            }
            if(M==2){
                UE_LOG(LogTemp,Display,TEXT("Deckhands motion pilot=%d cast=%.3f step=%.3f device=%.3f"),
                   Pilot,Replay.Reach,Replay.Stride,Replay.Tool);
                if(!Check(Replay.Reach>8.&&Replay.Stride>20.&&Replay.Tool>8.,TEXT("gesture motion")))return;
            }
            int32 ViewX=0,ViewY=0;
            PC.GetViewportSize(ViewX,ViewY);
            auto Project=[&](int32 J,FVector2D& Point){
                const FVector Pivot=J==Head?FVector(0.,0.,24.):J==Waist?FVector(0.,0.,-54.):
                    J==BootL||J==BootR?FVector(7.,0.,-9.):FVector::ZeroVector;
                const auto P=Part(J)->GetComponentTransform().TransformPosition(Pivot);
                return PC.ProjectWorldLocationToScreen(P,Point)&&
                   Point.X>0.&&Point.Y>0.&&Point.X<ViewX&&Point.Y<ViewY;
            };
            FVector2D Brow(0.,0.),LeftFoot(0.,0.),RightFoot(0.,0.),Instrument(0.,0.);
            if(!Check(Project(Head,Brow)&&Project(Classic?Waist:BootL,LeftFoot)&&Project(Classic?Waist:BootR,RightFoot)&&
               Project(Afterimage::Device,Instrument)&&LeftFoot.Y>Brow.Y&&RightFoot.Y>Brow.Y,TEXT("visible extremities")))return;
            UE_LOG(LogTemp,Display,TEXT("Deckhands pilot=%d mode=%d legacy=%d faces=%d weave=%d legs=%d head=%.2f left=%.2f right=%.2f tool=%.2f"),
               Pilot,M,int(Classic),Triangles,Coated,Lower,Brow.Y,LeftFoot.Y,RightFoot.Y,Instrument.Y);
            ++Replay.Frames;
            Capture(FString::Printf(TEXT("Deckhands%02d%s"),Pilot,
               Classic?TEXT("Classic"):M==0?TEXT("Stand"):M==1?TEXT("Cast"):TEXT("Step")));
        }
    }
    if(!Classic&&Due(End+.01f))F.Tune[6]=0;
    if(!Classic&&Due(End+.19f)){
        for(int32 K=0;K<5;++K)Replay.Fixed[K]=Part(Markers[K])->GetRelativeTransform();
    }
    if(!Classic&&Due(End+.59f)){
        for(int32 K=0;K<5;++K){
            if(!Check(Replay.Fixed[K].Equals(Part(Markers[K])->GetRelativeTransform(),.0001)&&
                Suit.Performance==0.,TEXT("reduced motion")))return;
        }
        F.Tune[6]=1;
    }
    if(Now>End+.65f&&Now<End+1.87f){
        const float Axis=Now>End+.73f&&Now<End+1.62f?.96f:0.f;
        PC.InputKey(FInputKeyEventArgs(nullptr,Pad,EKeys::Gamepad_RightY,Axis,Now-Prev,1,FPlatformTime::Cycles64()));
    }
    if(Due(End+1.94f)){
        if(!Check(F.Deck.Study.Zoom>.94&&Suit.Performance==0.&&Replay.Original==Snapshot(),TEXT("zoom isolation")))return;
        Capture(Classic?TEXT("DeckhandsClassicLook"):TEXT("DeckhandsLook"));
    }
    Press(EKeys::Gamepad_FaceButton_Bottom,End+2.21f);
    if(Due(End+2.67f)){
        const int32 Expected=Classic?10:30;
        if(!Check(F.Ready&&F.P->Hero==21&&!F.Deck.Visible&&!Suit.Whole&&Suit.Last==INDEX_NONE&&
           !F.DisplayGun->IsVisible()&&Replay.Frames==Expected&&Replay.Shots==Expected+1&&
           Replay.Parts==Expected*(Classic?12:19),TEXT("Kest deploy cleanup")))return;
        for(int32 J=Head;J<=JointCount;++J){
            const auto* C=Part(J);
            if(!Check(!C||!C->IsVisible(),TEXT("component leaked after launch")))return;
        }
        UE_LOG(LogTemp,Display,TEXT("Deckhands complete PASS pilots=10 legacy=%d clips=%d meshes=%d coated=%d shots=%d zoom=1 still=%d equipped=21"),
           int(Classic),Replay.Frames,Replay.Parts,Replay.Cloth,Replay.Shots,int(!Classic));
        FPlatformMisc::RequestExit(false);
    }
}
#endif
