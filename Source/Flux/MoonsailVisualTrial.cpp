#include "MoonsailVisual.h"
#include "MoonsailDrive.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Continuity.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace MoonsailGallery
{
struct FBlank final:FFluxStorage
{
    int32 Journey()const override{return 1;}
    EFluxRead Read(int32 I,TArray<uint8>&)override
    {return I>=0&&I<=1?EFluxRead::Missing:EFluxRead::Unreadable;}
    bool Write(int32,const TArray<uint8>&)override{return false;}
};
struct FFilm
{
    TWeakObjectPtr<AField> Owner;
    int32 Shot=-1,Checks=0;
    float Start=0,Hold=0;
    bool Done=false,Fresh=true;
};
struct FCut
{
    const TCHAR* Name;
    float Clock,Distance,Bearing,Height;
    int32 Phase,Action,Side;
    float Rise=0,Recoil=0,Interrupted=0,Landing=0;
};
static constexpr FCut Cuts[]={
    {TEXT("Arrival"),.41f,860,0,198,-1,0,-1},
    {TEXT("Portrait"),1.93f,742,21,236,0,0,-1},
    {TEXT("Port"),3.98f,826,0,244,0,1,1,.91f},
    {TEXT("Fire"),4.22f,838,0,244,0,1,1,0,.81f},
    {TEXT("Traverse"),5.36f,900,79,221,0,0,-1},
    {TEXT("Rain"),7.86f,751,-6,248,1,2,2,.93f},
    {TEXT("Volley"),8.09f,751,-6,248,1,2,2,0,.78f},
    {TEXT("Vanes"),11.32f,726,0,240,2,3,0,.91f},
    {TEXT("Aperture"),11.41f,424,0,236,2,3,0,.95f},
    {TEXT("Break"),13.42f,733,-16,215,2,0,2,0,0,.83f},
    {TEXT("Far"),14.5f,3040,0,220,2,0,-1},
    {TEXT("Fold"),16.25f,835,39,218,3,0,-1,0,0,0,.418f},
    {TEXT("Rest"),17.22f,775,-8,185,3,0,-1,0,0,0,.97f}
};

static bool CheckParts(const FHostile& B,int32 Tier)
{
    using namespace MoonsailVisual;
    if(!IsBound(B))return false;
    const auto& R=*B.MoonRig;
    if(R.Tier!=Tier||R.Sections[0]!=Count+8||R.Sections[1]!=Count+8||
       R.Triangles[0]>40500||R.Triangles[1]>8100||B.Core!=R.Part[1])return false;
    for(int32 L=0;L<4;++L)if(B.Limb[L]!=R.Part[9+L])return false;
    int32 Visible=0,Emitters[6]={};
    for(int32 J=0;J<Count;++J)
    {
        auto* M=R.Part[J];
        if(!IsValid(M)||!M->IsRegistered()||M->GetOwner()!=B.Actor||!M->IsVisible()||
           M->GetAttachParent()!=B.Actor->GetRootComponent()||M->GetComponentTransform().ContainsNaN()||
           M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)return false;
        const int32 Lamp=MoonsailDrive::Lamp(J);
        if(M->GetNumSections()!=2*(1+int32(Lamp>=0)))return false;
        for(int32 I=0;I<M->GetNumSections();++I)
        {
            auto* Section=M->GetProcMeshSection(I);
            if(!Section||Section->ProcIndexBuffer.IsEmpty()||!M->GetMaterial(I)||
               Section->bSectionVisible!=((I>=R.Near[J])==(Tier==1)))return false;
            if(!Section->bSectionVisible)continue;
            ++Visible;
            if(Lamp>=0&&R.Lamps[Lamp].Get()==M->GetMaterial(I))++Emitters[Lamp];
        }
    }
    if(Visible!=R.Sections[Tier]||!Core(B).Equals(B.Core->GetComponentLocation(),.04))return false;
    if(B.Moon.Phase>=0&&B.Moon.Phase<3&&
        !Core(B).Equals(B.Actor->GetActorTransform().TransformPosition(FVector(63,0,220)),.04))return false;
    for(int32 L=0;L<6;++L)
    {
        FVector P;float Radius=0;
        if(!R.Lamps[L].IsValid()||R.Keys[L]<0||Emitters[L]!=(L==3||L==4?2:1)||
           !Body(B,L,P,Radius)||P.ContainsNaN()||FMath::Abs(Radius-B.Scale*MoonsailDrive::Radius(L))>.01f)return false;
        if(L==1||L==2)
        {
            const auto Pivot=R.Part[16+L]->GetComponentTransform();
            if(!P.Equals(Pivot.GetLocation(),.04)||!Tip(B,L-1).Equals(Pivot.TransformPosition(FVector(22,0,0)),.04))return false;
        }
    }
    FVector Invalid;float InvalidRadius=0;
    return !Body(B,-1,Invalid,InvalidRadius)&&!Body(B,6,Invalid,InvalidRadius);
}
}

void FluxMoonsailVisualTrial(AField& F,float Previous)
{
    using namespace MoonsailGallery;
    static FFilm S;
    if(S.Owner.Get()!=&F){S=FFilm{};S.Owner=&F;}
    if(S.Done)return;
    const auto* Args=FCommandLine::Get();
    const bool Shots=FParse::Param(Args,TEXT("FluxShots"));
    auto End=[&](const TCHAR* Reason)
    {
        S.Done=true;
        if(Reason)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("MoonsailVisual FAIL %s stage %d"),Reason,S.Shot);
        }
        else UE_LOG(LogTemp,Display,TEXT("MoonsailVisual complete PASS views=%d checks=%d"),S.Shot,S.Checks);
        FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||!F.P||!F.Eye||
       !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("FluxTrial"))||
       !FParse::Param(Args,TEXT("RenderOffscreen"))){End(TEXT("isolated trial required"));return;}
    if(F.Clock>110||F.TrialFail||F.Dead||F.Clear){End(TEXT("timeout or interrupted"));return;}
    if(F.Clock<.2f)return;
    if(S.Shot<0)
    {
        // FFluxContinuity records the storage identity on the in-memory save.
        static FBlank Blank;
        F.P=FFluxContinuity::Load(Blank);
        if(!F.P||F.P->JourneyId!=1||F.P->ReadOnly()){End(TEXT("disposable journey"));return;}
        F.P->CampaignSeed=F.Seed=757;F.P->Wave=8;F.P->Level=10;F.P->Equipped=0;F.P->TrekPaid=1;
        if(!Driftbound::Book(*F.P,Driftbound::Temper,0)){End(TEXT("route"));return;}
        F.P->TrekSeals=7;F.Ready=true;F.Sector();
        if(!F.Aviary.Enter(F)||!F.Aviary.Ready){End(TEXT("venue"));return;}
        S.Shot=0;
    }
    // Keep the actual venue and owner. Block regular simulation after the
    // trial dispatch so the same cut remains on screen until capture.
    F.Wait=.35f;
    if(auto* H=PC->GetHUD())H->bShowHUD=false;
    if(F.Bots.Num()!=1||!MoonsailVisual::IsBound(F.Bots[0])){End(TEXT("actor"));return;}
    if(F.Clock<S.Hold||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    auto& B=F.Bots[0];
    if(S.Shot>=int32(UE_ARRAY_COUNT(Cuts)))
    {
        MoonsailVisual::Release(B);
        if(B.Core||B.MoonRig||!IsValid(B.Actor)||B.Limb[0]||B.Limb[3]){End(TEXT("release"));return;}
        MoonsailVisual::Release(B);
        if(!MoonsailVisual::Bind(F,B)||!CheckParts(B,0)){End(TEXT("second bind"));return;}
        End(nullptr);return;
    }
    const auto& Cut=Cuts[S.Shot];
    auto& M=B.Moon;
    M.Phase=Cut.Phase;M.Action=Cut.Action;M.Side=Cut.Side;
    M.Entrance=MoonsailDrive::Sat(Cut.Clock/1.65f);M.Fall=Cut.Landing;
    M.Target=Cut.Rise>0?Cut.Side:INDEX_NONE;
    M.Raise=Cut.Rise;M.Strike=Cut.Recoil;M.Stagger=Cut.Interrupted;
    B.Turn=180+Cut.Bearing;B.Phase=Cut.Clock-F.Clock;B.Flash=0;
    auto& Rig=*B.MoonRig;
    Rig.Forward=FMath::Sin(Cut.Clock*2.9f)*.82f;Rig.Slip=FMath::Sin(Cut.Clock*2.6f)*.8f;
    Rig.Banners=Cut.Phase<1?0.f:Cut.Phase==1?.5f:1.f;
    auto Place=[&](float Dist)
    {
        F.GetCharacterMovement()->StopMovementImmediately();
        const FVector P=B.Pos+FVector(-Dist,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.);
        F.SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);
    };
    if(S.Fresh&&S.Shot==1)
    {
        int32 Expect=1;
        for(int32 D:{2830,2430,2100,2430})
        {
            if(D==2100)Expect=0;
            Place(float(D));MoonsailVisual::Pose(F,B,0,0);
            if(!CheckParts(B,Expect)){End(TEXT("tier"));return;}
        }
    }
    Place(Cut.Distance);
    MoonsailVisual::Pose(F,B,S.Fresh?FMath::Clamp(F.Clock-Previous,.001f,.025f):0.f,0);
    if(!CheckParts(B,int32(Cut.Distance>2760))){End(TEXT("parts or sockets"));return;}
    PC->SetControlRotation((B.At(Cut.Height)-F.Eye->GetComponentLocation()).Rotation());
    ++S.Checks;
    if(S.Fresh){S.Start=F.Clock;S.Fresh=false;return;}
    if(F.Clock-S.Start<(Cut.Recoil>0||Cut.Interrupted>0?.056f:.19f))return;
    const auto Name=FString(TEXT("Moonsail"))+Cut.Name;
    if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    UE_LOG(LogTemp,Display,TEXT("MoonsailVisual view %s"),*Name);
    ++S.Shot;S.Fresh=true;S.Hold=F.Clock+.3f;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonsailSocketMatrix,"Flux.Moonsail.Matrices",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FMoonsailSocketMatrix::RunTest(const FString&)
{
    for(int32 I=0;I<720;++I)
    {
        MoonsailDrive::Motion M;
        M.Clock=I/60.f;M.Forward=.54f;M.Slip=.71f;
        M.Phase=I/240;M.Action=1+M.Phase;M.Target=I%3;
        M.Raise=(I%120)/119.f;
        MoonsailDrive::Frame P;
        MoonsailDrive::Solve(P,M);
        for(const auto& J:P.Part)
        {
            const auto Q=J.Place(17,6,9);
            const FTransform Matrix(FRotator(J.Pitch,J.Yaw,J.Roll).Quaternion(),
                FVector(J.At.X,J.At.Y,J.At.Z),FVector(J.SX,1,1));
            if(!Matrix.TransformPosition(FVector(17,6,9)).Equals(FVector(Q.X,Q.Y,Q.Z),.001))
            {AddError(TEXT("Moonsail matrix mismatch"));return false;}
        }
    }
    return true;
}
#endif
