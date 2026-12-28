#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "BattalionMotion.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace BattalionCheck
{
constexpr int32 Roles[]={7,9,10,15,16,18,19};
struct FState
{
    int32 Stage=0,Views=0,Swaps=0,Checks=0;
    float Since=0;
    bool Spawned=false;
};
static bool Inspect(const FHostile& B,bool Legacy,int32& Sections,int32& Triangles)
{
    const auto& Rig=B.Sight;
    if(!IsValid(B.Actor)||B.Actor->IsActorBeingDestroyed()||B.Actor->IsHidden())return false;
    if(Legacy)
    {
        for(auto* Limb:B.Limb)if(!IsValid(Limb))return false;
        return Rig.Tier==INDEX_NONE;
    }
    const auto* Lamp=Rig.Signal.Get();
    if(Rig.Tier<0||Rig.Tier>2||!Lamp||Rig.LightCode<0)return false;
    if(!IsValid(B.Core)||B.Core!=Rig.Part[Rig.Tier==0?5:4])return false;
    const int32 Before=Sections,PriorTriangles=Triangles;
    for(int32 I=0;I<12;++I)
    {
        auto* Mesh=Rig.Part[I];
        if(I>=SightlineVisual::Count(Rig.Tier)){if(Mesh)return false;continue;}
        if(!IsValid(Mesh)||!Mesh->IsRegistered()||Mesh->GetOwner()!=B.Actor||
            Mesh->GetAttachParent()!=B.Actor->GetRootComponent()||!Mesh->IsVisible()||
            Mesh->GetNumSections()<1||Mesh->GetComponentTransform().ContainsNaN()||
            Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
            (I<4&&Mesh!=B.Limb[I]))return false;
        Sections+=Mesh->GetNumSections();
        for(int32 J=0;J<Mesh->GetNumSections();++J)
        {
            auto* Section=Mesh->GetProcMeshSection(J);
            if(!Section||!Mesh->GetMaterial(J)||Section->ProcIndexBuffer.IsEmpty())return false;
            Triangles+=Section->ProcIndexBuffer.Num()/3;
        }
    }
    const auto& Sample=Wildhunt::Sample(B,3);
    const auto Eye=Rig.Part[Rig.Tier?4:5]->GetComponentTransform().TransformPosition({Rig.Tier?19.:18.,0,Rig.Tier?79.:12.});
    return Sample.Critical&&FVector::Dist(Eye,Sample.Center)<Sample.Radius&&
           Triangles-PriorTriangles<=(Rig.Tier==0?8500:Rig.Tier==1?2600:900)&&
           Sections-Before<=(Rig.Tier==0?48:Rig.Tier==1?18:11);
}
}
void FluxBattalionTrial(AField& F,float Previous)
{
    using namespace BattalionCheck;
    static FState State;
    if(Previous<=0)State={};
    const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("LegacyBattalion"))||
                      FParse::Param(FCommandLine::Get(),TEXT("LegacyRigs"));
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto End=[&](const TCHAR* Reason)
    {
        if(Reason)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Battalion FAIL %s stage=%d t=%.2f"),Reason,State.Stage,F.Clock);
        }
        else UE_LOG(LogTemp,Display,TEXT("Battalion complete PASS legacy=%d views=%d swaps=%d checks=%d"),
            int32(Legacy),State.Views,State.Swaps,State.Checks);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {End(TEXT("requires offscreen disposable trial"));return;}
    if(F.Clock>55){End(TEXT("timeout"));return;}
    F.Ready=true;
    if(F.Clock<.2f||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    if(State.Stage>=18){End(nullptr);return;}
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.Eye){End(TEXT("camera"));return;}
    const int32 V=State.Stage;
    const bool Solo=V<7,Crowd=V==17;
    const int32 Phase=V>=9&&!Crowd?(V-9)%4:-1;
    const int32 Count=Crowd?18:Solo?1:4;
    const float Depth=Solo?339.f:V==7?1480.f:V==8?3010.f:Crowd?598.f:589.f;
    const auto Position=[&](int32 I)
    {
        const int32 Cols=Crowd?6:4;
        const double Lateral=Solo?0.:(I%Cols-(Cols-1)*.5)*(Crowd?173.:247.);
        return FVector(Depth+(Crowd?(I/Cols)*415:0),Lateral,0);
    };
    if(!State.Spawned)
    {
        for(auto& Bot:F.Bots)if(IsValid(Bot.Actor))Bot.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Spawn=999;F.Left=60;
        F.HasBoss=F.BossPending=false;F.Anomaly=0;F.SavePending=false;
        F.Evade=F.Bind=F.Shield=F.ToastTime=0;F.SinceHit=4;F.HP=F.P->MaxHP();
        F.Swap=F.Reload=F.Fire=F.Kick=0;
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator::ZeroRotator);
        for(int32 I=0;I<Count;++I)
        {
            F.AddBot(Roles[Solo?V:(I+((!Crowd&&V>=13)||V==8?3:0))%7]);
            auto& B=F.Bots.Last();
            B.Max=B.HP=500;B.Attack=120;B.Lock=F.GetActorLocation();
            B.Pos=B.Prev=Position(I);B.Phase=0;B.Variant=0;
            B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
        }
        F.LodTimer=0;
        State.Spawned=true;State.Since=F.Clock;
    }
    if(F.Bots.Num()!=Count){End(TEXT("unexpected population"));return;}
    // Pose deterministic moments without emitting actual projectiles. Reset
    // the frozen tableau each tick, then let normal field animation run.
    const FVector LookAt(Depth,0,Solo?99*F.Bots[0].Scale:121);
    PC->SetControlRotation((LookAt-F.Eye->GetComponentLocation()).Rotation());
    const float T=F.Clock-State.Since;
    int32 Close=0,Mid=0,Parts=0,Sections=0,Triangles=0;
    for(int32 I=0;I<Count;++I)
    {
        auto& B=F.Bots[I];
        B.Pos=B.Prev=Position(I);
        B.WindMax=.76f;B.Wind=Phase==0?.128f:0.f;
        B.Strike=Phase==1?.22f:0.f;B.Flash=Phase==2?.13f:0.f;
        B.Stun=Phase==3?.51f:0.f;
        B.Dash=B.Type==16&&Phase==1?.22f:0;B.Guard=B.Type==15&&Phase==1?.8f:0;B.Phase=I*.57f+.53f;
        B.Stride=Phase==0||Phase==3?0.f:.5f;B.Strafe=0;
        B.Lock=F.GetActorLocation();
        B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
        if(Solo)B.Turn+=12;
        F.Anim(B,0,0);
        if(!Inspect(B,Legacy,Sections,Triangles)){End(TEXT("rig, material, visibility or eye"));return;}
        ++State.Checks;
        if(!Legacy)
        {
            const int32 Tier=B.Sight.Tier;
            Close+=int32(Tier==0);Mid+=int32(Tier==1);
            Parts+=SightlineVisual::Count(Tier);
            if(Phase==0&&B.Sight.LightCode<27){End(TEXT("warning lamp"));return;}
        }
    }
    if(Close>4||Close+Mid>11||Parts>118){End(TEXT("shared budget"));return;}
    if(T<(Crowd?2.1f:Solo?.35f:.7f))return;
    if(!Legacy)
    {
        const bool Stable=Crowd?(Close==4&&Mid==7):V==7?Mid==4:V==8?(Close+Mid==0):Close==Count;
        if(!Stable){if(T>5)End(TEXT("tier convergence"));return;}
        if(Solo)
        {
            auto& B=F.Bots[0];
            auto* const Anchor=B.Limb[0];
            const auto Before=Wildhunt::Sample(B,3).Center;
            for(int32 Tier:{1,2,0,2,1,0})
            {
                int32 S=0,Tris=0;
                if(!SightlineVisual::Retier(B,Tier)||B.Limb[0]!=Anchor||B.Sight.Tier!=Tier||
                    !Before.Equals(Wildhunt::Sample(B,3).Center,.001)||!Inspect(B,false,S,Tris))
                {End(TEXT("swap continuity"));return;}
                ++State.Swaps;
            }
        }
    }
    static const TCHAR* Names[]={TEXT("Sentinel"),TEXT("Harvester"),TEXT("Mender"),TEXT("Bastion"),TEXT("Scorpion"),TEXT("Sapper"),TEXT("Monk"),TEXT("Middle"),
        TEXT("Long"),TEXT("Wind"),TEXT("Strike"),TEXT("Hurt"),TEXT("Stun"),TEXT("WindB"),TEXT("StrikeB"),TEXT("HurtB"),TEXT("StunB"),TEXT("Crowd")};
    const FString Name=FString(Legacy?TEXT("BattalionOld"):TEXT("Battalion"))+Names[V];
    static_assert(UE_ARRAY_COUNT(Names)==18);
    if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    UE_LOG(LogTemp,Display,TEXT("Battalion view=%s close=%d middle=%d parts=%d sections=%d triangles=%d"),
        *Name,Close,Mid,Parts,Sections,Triangles);
    ++State.Views;++State.Stage;State.Spawned=false;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBattalionKinematics,"Flux.Battalion.Motion",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBattalionKinematics::RunTest(const FString&)
{
    TestFalse(TEXT("No opt in for airborne units"),BattalionMotion::Supports(17));
    TestFalse(TEXT("Never bind a warden"),BattalionMotion::Supports(32));
    int32 Index=0;
    for(int32 Type:BattalionCheck::Roles)
    {
        TestEqual(TEXT("Stable mesh order"),BattalionMotion::Index(Type),Index++);
        for(int Tier=0;Tier<3;++Tier)
        {
            SightlineMotion::FJoint J[12];
            for(int Frame=0;Frame<120;++Frame)
            {
                const float T=Frame/120.f;
                const SightlineMotion::FInput Input={Type,Tier,14*T,.8f,.45f,4*T,T<.5f?2*T:0.f,
                    FMath::Clamp((.67f-T)*2,0.f,.34f),T>.7f?.08f:0.f,T>.9f?.38f:0.f,-11.f,1.f};
                const float Power=BattalionMotion::Evaluate(Input,Input.Strike,Input.Strike,J);
                const auto P=Tier?SightlineMotion::At(J[4],19,0,79):SightlineMotion::At(J[5],18,0,12);
                if(!FMath::IsFinite(Power+P.X+P.Y+P.Z)||FVector(P.X,P.Y,P.Z-79).SizeSquared()>=28*28||
                   (Frame==59&&Power<6.f)||Power<=0)
                {
                    AddError(FString::Printf(TEXT("Lamp or eye %d/%d frame %d"),Type,Tier,Frame));
                    return false;
                }
            }
        }
    }
    return true;
}
#endif
