#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "Wildhunt.h"

namespace RivetGuardCheck
{
constexpr int32 Roles[]={0,1,2,4,7,9,10,15,16,18,19};
struct FView
{
    int32 Stage=0,Checks=0,Compare=0,Parades=0;
    float Since=0;
    bool Placed=false;
    uint64 Marks[3][4]={};
};
static bool Inspect(FHostile& B,int32 Tier,int32 House,bool Fitted,uint64& Mark)
{
    const auto& Rig=B.Sight;
    if(!IsValid(B.Actor)||Rig.Tier!=Tier||Rig.Detail.Fitted!=Fitted||
       Rig.Detail.House!=House||!Rig.Signal.IsValid())return false;
    Mark=0;
    int32 Draws=0,Lamps=0,Faces=0;
    for(int32 I=0;I<12;++I)
    {
        auto* M=Rig.Part[I];
        if(I>=SightlineVisual::Count(Tier)){if(M)return false;continue;}
        if(!IsValid(M)||M->GetOwner()!=B.Actor||!M->IsRegistered()||
           M->GetAttachParent()!=B.Actor->GetRootComponent()||M->GetComponentTransform().ContainsNaN()||
           !M->IsVisible()||M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
           (I<4&&M!=B.Limb[I])||M->GetNumSections()<1)return false;
        for(int32 J=0;J<M->GetNumSections();++J)
        {
            const auto* S=M->GetProcMeshSection(J);
            if(!S||S->ProcIndexBuffer.IsEmpty()||!M->GetMaterial(J))return false;
            ++Draws;
            Faces+=S->ProcIndexBuffer.Num()/3;
            if(M->GetMaterial(J)==Rig.Signal.Get()){++Lamps;continue;}
            if(!Fitted)continue;
            if(S->bEnableCollision||J!=0)return false;
            for(const auto& V:S->ProcVertexBuffer)
            {
                if(V.Color.A||V.Normal.ContainsNaN()||V.UV0.ContainsNaN())return false;
                Mark+=uint64(V.Color.R)+uint64(V.Color.G)*65537ull+uint64(V.Color.B)*4194329ull;
            }
        }
    }
    if(!Lamps||Rig.LightCode<0)return false;
    if(!Fitted)return true;
    const bool Duel=B.Type==0||B.Type==4;
    const int32 Cap=Duel?(Tier==0?13500:Tier==1?1950:1200):
        B.Type<=2?(Tier==0?13300:Tier==1?3720:1250):(Tier==0?8500:Tier==1?2600:900);
    if(Faces>Cap||Draws>(Duel?(Tier?8:15):(Tier==0?20:Tier==1?10:8))||!Mark)return false;
    const auto Sample=Wildhunt::Sample(B,3);
    const auto Point=Rig.Part[Tier?4:5]->GetComponentTransform().TransformPosition(
        FVector(18,0,Tier?79:12));
    return Sample.Critical&&FVector::Dist(Point,Sample.Center)<Sample.Radius;
}
}
void FluxRivetGuardTrial(AField& F,float Previous)
{
    using namespace RivetGuardCheck;
    static FView S;
    if(Previous<=0)S={};
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const bool Stock=FParse::Param(FCommandLine::Get(),TEXT("ClassicLivery"))||
        FParse::Param(FCommandLine::Get(),TEXT("ClassicPursuit"))||
        FParse::Param(FCommandLine::Get(),TEXT("BasicRailArt"))||StudioMotion::Legacy();
    auto End=[&](const TCHAR* Problem,int32 Lane=-1,int32 Tier=-1)
    {
        if(Problem)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("RivetGuard FAIL %s view=%d lane=%d tier=%d checks=%d"),Problem,S.Stage,Lane,Tier,S.Checks);
        }
        else UE_LOG(LogTemp,Display,TEXT("RivetGuard complete PASS roles=%d outfits=%d views=%d checks=%d classic=%d"),
            S.Compare,S.Parades*4,S.Stage,S.Checks,int32(Stock));
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {End(TEXT("disposable offscreen trial required"));return;}
    if(F.Clock>60){End(TEXT("timeout"));return;}
    F.Ready=true;
    if(F.Clock<.2f)return;
    F.Wait=.35f;
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.Eye){End(TEXT("camera missing"));return;}
    if(auto* H=PC->GetHUD())H->bShowHUD=false;
    if(Shots&&FScreenshotRequest::IsScreenshotRequested())return;
    if(S.Stage>=2*int32(UE_ARRAY_COUNT(Roles))){End(nullptr);return;}
    const int32 Type=Roles[S.Stage/2];
    const bool Parade=(S.Stage&1)!=0;
    const int32 Count=Parade?4:2;
    const bool Arrival=!S.Placed;
    if(Arrival)
    {
        for(auto& Other:F.Bots)if(IsValid(Other.Actor))Other.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Spawn=999;F.Left=60;
        F.HasBoss=F.BossPending=false;F.Anomaly=0;F.SavePending=false;
        F.Evade=F.Bind=F.Shield=F.ToastTime=0;F.SinceHit=4;F.HP=F.P->MaxHP();
        F.Swap=F.Reload=F.Fire=F.Kick=0;
        F.SetActorHiddenInGame(true);
        F.GetCharacterMovement()->StopMovementImmediately();
        F.GetCharacterMovement()->DisableMovement();
        F.SetActorLocation(FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),false,nullptr,ETeleportType::TeleportPhysics);
        F.P->Wave=3;F.P->JourneyId=1;
        for(int32 K=0;K<Count;++K)F.AddBot(Type);
        S.Since=F.Clock;S.Placed=true;
        FMemory::Memzero(S.Marks);
    }
    if(F.Bots.Num()!=Count){End(TEXT("population"));return;}
    const float Scale=F.Bots[0].Scale;
    const float Distance=(Type>=7?(Parade?402.f:276.f):(Parade?364.f:230.f))*Scale;
    for(int32 K=0;K<Count;++K)
    {
        const int32 House=Parade?K:K?S.Stage/2%4:-1;
        const bool Fitted=House>=0&&!Stock;
        auto& B=F.Bots[K];
        if(B.Type!=Type||B.Sight.Tier<0){End(TEXT("unexpected role"),K);return;}
        B.Pos=B.Prev=FVector(Distance,Scale*(K-.5f*(Count-1))*(Parade?139.f:142.f),0);
        B.Turn=180.f;
        B.Attack=999;B.HP=B.Max=4000;B.Stun=B.Dash=B.Strike=B.Flash=B.Guard=0;
        B.Phase=1.27f;B.Stride=0;
        B.Pattern=0;B.Lock=F.GetActorLocation();
        B.WindMax=.53f;B.Wind=Parade?.24f:0.f;
        auto& Detail=B.Sight.Detail;
        if(Arrival)
        {
            if(Detail.House<0||Detail.House>3){End(TEXT("seeded selection missing"),K);return;}
            Detail.House=int8(House);
            Detail.Offset=uint8(17+K*57);
            auto* Anchor=B.Limb[0];
            // First move away from the spawn tier so the actor reads the
            // selected test livery. Re-enter close with the same actor.
            if(!SightlineVisual::Retier(B,B.Sight.Tier==0?1:0)){End(TEXT("setup"),K);return;}
            for(int32 Tier:{0,1,2,1,0})
            {
                if(!SightlineVisual::Retier(B,Tier)){End(TEXT("tier change"),K,Tier);return;}
                F.Tune[6]=0;
                F.Anim(B,0,0);
                uint64 Mark;
                if(Detail.Rest!=0||Anchor!=B.Limb[0]||!Inspect(B,Tier,House,Fitted,Mark))
                {End(TEXT("rig, lamp, motion or budget"),K,Tier);return;}
                if(Fitted)
                {
                    if(!Tier)
                    {
                        TGuardValue<int32> ReturnLevel(F.OutputCab.Applied.Flash,100);
                        auto Bright=[&](int32 Percent){
                            F.OutputCab.Applied.Flash=Percent;
                            F.Anim(B,0,0);
                            const auto V=B.Sight.Signal->K2_GetVectorParameterValue(TEXT("Color"));
                            return FMath::Max3(V.R,V.G,V.B);
                        };
                        const auto Full=Bright(100);
                        const auto Dim=Bright(0);
                        if(Full<=0||Dim<=0||!FMath::IsNearlyEqual(Dim,Full*FluxOutput::Signal(0),.005f))
                        {End(TEXT("flash setting or warning floor"),K,Tier);return;}
                    }
                    auto& Prior=S.Marks[Tier][K];
                    if(Prior&&Prior!=Mark){End(TEXT("paint changed after tier transition"),K,Tier);return;}
                    for(int32 Other=0;Other<K;++Other)
                        if(S.Marks[Tier][Other]==Mark){End(TEXT("identical livery"),K,Tier);return;}
                    Prior=Mark;
                }
                ++S.Checks;
            }
        }
        F.Tune[6]=1;
        const auto Wind=B.Wind;
        F.Anim(B,.0166f,0);
        if(Detail.Fitted!=Fitted||B.Wind!=Wind||
           (Fitted&&(Parade?Detail.Rest!=0:Detail.Rest<=0)))
        {End(TEXT("attack ownership or idle blend"),K);return;}
    }
    PC->SetControlRotation((FVector(Distance,0,107*Scale)-F.Eye->GetComponentLocation()).Rotation());
    if(F.Clock-S.Since<.3f)return;
    for(int32 K=0;K<Count;++K)
    {
        uint64 Mark;
        auto& B=F.Bots[K];
        if(!Inspect(B,0,B.Sight.Detail.House,B.Sight.Detail.Fitted,Mark)||
           (B.Sight.Detail.Fitted&&S.Marks[0][K]!=Mark))
        {End(TEXT("another actor changed this costume"),K);return;}
    }
    const auto Name=FString::Printf(TEXT("RivetGuard_%02d_%s"),Type,Parade?TEXT("Parade"):TEXT("Compare"));
    if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    UE_LOG(LogTemp,Display,TEXT("RivetGuard frame %s"),*Name);
    if(Parade)++S.Parades;else ++S.Compare;
    ++S.Stage;S.Placed=false;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRivetGuardMotion,"Flux.Arena.RivetGuard",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRivetGuardMotion::RunTest(const FString&)
{
    using namespace RivetGuardMotion;
    int32 Slots[4]{};
    for(int32 Role:RivetGuardCheck::Roles)for(int32 K=0;K<128;++K)
    {
        FDetail H;
        H.Select(512,Role,K*.037f,K);
        if(H.House<0||H.House>=4)return false;
        ++Slots[int32(H.House)];
        const auto Pick=H.House;
        H.Select(990,Role,0,0);
        if(Pick!=H.House)return false;
        H.Fitted=true;H.Travel(1,0,false);
        if(H.Rest!=1)return false;
        H.Travel(.01f,0,true);
        if(H.Rest!=0)return false;
        H.Still=true;H.Travel(.3f,0,false);
        if(H.Rest!=0)return false;
    }
    for(auto K:Slots)if(!TestTrue(TEXT("all four crews recruited"),K>65))return false;
    return true;
}
#endif

