#include "Fathom.h"
#include "FrameSamples.h"
#include "Field.h"
#include "PolarGallery.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAirTest,"Flux.Arena.Fathom",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxAirTest::RunTest(const FString& Parameters)
{
    FluxAir::FPattern P;
    P.Sky.Clear();
    P.Sky.Stamp({810,0,520},{170,425,18},true);
    P.Sky.Stamp({-190,0,110},{40,350,110},false);
    P.Sky.Drain();
    if(P.Sky.Ceiling({810,0,90})<=520||P.Sky.Ceiling({180,0,30})||P.Sky.Lips.IsEmpty())
        return TestTrue(TEXT("Roof projection, lip drains and a clean street"),false);
    int32 Drips=0,Contacts=0;
    for(int32 Zone=0;Zone<4;++Zone)
        for(int32 Tier:{1,2})
        {
            P.Climate=Zone;
            P.Tier=Tier;
            P.Salt=7237;
            bool Valid=true;
            const FluxAir::FView View{{0,0,166},FVector::ForwardVector};
            uint32 Digest[2]={};
            int32 Cards=0;
            for(int32 Pass=0;Pass<2;++Pass)
                for(int32 N=0;N<22;++N)
                {
                    const auto Stats=P.Sample(.107*N,View,[&](int32 Layer,const FluxAir::FCard& Card)
                    {
                        const double Extent=.5*FMath::Sqrt(Card.Width*Card.Width+Card.Length*Card.Length);
                        const FVector Offset=Card.P-View.Eye;
                        const double Side=FVector::CrossProduct(Offset,View.Forward).Size();
                        Valid&=Side-Extent>.052*Offset.Size()&&
                            Card.P.Z-(Card.Flat?0.:Extent)>P.Sky.Ceiling(Card.P,Extent)&&
                            !Card.P.ContainsNaN()&&Card.Gain>0.&&Card.Heat>=0.&&Card.Heat<=1.;
                        ++Cards;
                        if(Card.Flat)++Contacts;
                        Digest[Pass]=(Digest[Pass]^uint32(FMath::RoundToInt(Card.P.X+Card.P.Z*2.+Card.Gain*30.)))*16777619u;
                    });
                    Drips+=Stats.Drips;
                    for(int32 I=0;I<FluxAir::Layers;++I)Valid&=Stats.Sent[I]<=P.Budget(I);
                }
            if(!Valid||Cards<40||Digest[0]!=Digest[1])
                return TestTrue(TEXT("Repeatable card placement, exposure and clean sight"),false);
        }
    return TestTrue(TEXT("Wet surfaces and free cornices"),Drips>0&&Contacts>0);
}
#endif

#if !UE_BUILD_SHIPPING
namespace FluxAir::QA
{
enum class EScene { Snow, Relay, Copper, Spore, Storm, Ripples, Door, Interior, Shelter };
struct FScene { EScene Scene; int32 Wave; const TCHAR* Label; };
constexpr FScene Views[]={
    {EScene::Snow,1,TEXT("Snow")},
    {EScene::Relay,1,TEXT("Relay")},
    {EScene::Copper,2,TEXT("Copper")},
    {EScene::Spore,3,TEXT("Spore")},
    {EScene::Storm,4,TEXT("Storm")},
    {EScene::Ripples,7,TEXT("Ripples")},
    {EScene::Door,7,TEXT("Door")},
    {EScene::Interior,7,TEXT("Interior")},
    {EScene::Shelter,11,TEXT("Shelter")}
};
struct FTour
{
    TWeakObjectPtr<AField> Pawn;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Prior;
    int32 Index=0,N=0,Bots=0,Drips=0,Contacts=0,Zones=0;
    FVector Eye=FVector::ZeroVector,Aim=FVector::ZeroVector;
    bool Done=false;
    double Start=0.,Work=0.;
    int32 Steps=0;
    TArray<double> Samples;
    FFluxFrameSamples Counters;
};

static bool Setup(AField& F,FTour& Run,const FScene& Shot)
{
    UWorld* World=F.GetWorld();
    F.P->Wave=Shot.Wave;
    PolarGallery::Restore44(*F.P);
    F.P->BeaconWave=0;
    F.P->Equip(0);
    F.Sector();
    if(Run.Prior.IsValid()&&Run.Prior->IsRegistered())return false;
    const auto* Air=FluxWeatherProbe(World);
    if(!Air||Air->Actual!=Mode())return false;
    Run.Prior=Air->Parts[0].ISM;
    Run.Zones|=1<<(F.Biome-1);
    F.GetCharacterMovement()->StopMovementImmediately();
    F.GetCharacterMovement()->DisableMovement();
    F.Spawn=999;F.Left=24;F.Anomaly=0;F.BossPending=false;F.ToastTime=0;
    for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
    F.Bots.Reset();Run.Bots=0;
    Run.Eye={0,0,166};Run.Aim={1230,0,139};
    FCollisionQueryParams Params(NAME_None,false,&F);
    auto Blocked=[&](FVector A,FVector B){return World->LineTraceTestByChannel(A,B,ECC_Visibility,Params);};
    auto Unit=[&](int32 Type,FVector Position)
    {
        const int Count=F.Bots.Num();
        F.AddBot(Type);
        if(F.Bots.Num()!=Count+1)return false;
        auto& B=F.Bots.Last();
        B.Pos=B.Prev=Position;B.Attack=50;B.Stun=20;B.Variant=0;B.Turn=180;B.HP=B.Max=30000;
        if(!B.Actor||B.Type!=Type)return false;
        B.Actor->SetActorLocation(B.At(85));
        ++Run.Bots;
        return true;
    };
    if(Shot.Scene==EScene::Snow||Shot.Scene==EScene::Storm)
    {
        Run.Aim={1060,0,115};
        if(!Unit(0,{1050,0,0})||!Unit(1,{1080,221,0})||!Unit(2,{1260,-260,0}))return false;
    }
    else if(Shot.Scene==EScene::Relay)
    {
        if(!F.LineOps.Present)return false;
        const FVector At=F.LineOps.Site;
        Run.Aim=At+FVector(0,0,32);
        bool Clear=false;
        for(int32 I=0;I<48;++I)
        {
            const FVector P=At-FRotator(0,22.5*(I%16),0).Vector()*(695.-139.*(I/16));
            const FVector Eye=P+FVector(0,0,166);
            if(F.Nav.Walkable(P)&&!Blocked(Eye,Run.Aim)&&!Blocked(Eye,At+FVector(0,0,8)))
            {
                Run.Eye=Eye;Clear=true;break;
            }
        }
        if(!Clear)return false;
    }
    else if(Shot.Scene==EScene::Door||Shot.Scene==EScene::Interior)
    {
        const auto* Room=FluxMap(World).FindByPredicate([](const FFluxMapRect& R){
            return R.Kind==2&&R.Half.X>1730&&R.Half.Y>1730;
        });
        if(!Room||F.District!=TEXT("Archive"))return false;
        const FVector O=Room->Center;
        auto Sill=[&](FVector D){return Blocked(O+D*1480.+FVector(0,0,83),O+D*1860.+FVector(0,0,83));};
        const bool X=Sill(FVector::ForwardVector);
        if(X==Sill(FVector::RightVector))return false;
        const FVector D=X?FVector::RightVector:FVector::ForwardVector;
        const FVector Side=FVector::CrossProduct(FVector::UpVector,D);
        if(Shot.Scene==EScene::Door)
        {
            Run.Eye=O+D*1230.+Side*85.+FVector(0,0,166);
            Run.Aim=O+D*2370.+FVector(0,0,103);
            if(Blocked(Run.Eye,O+D*1889.+FVector(0,0,153)))return false;
        }
        else
        {
            Run.Eye=O-D*1390.+FVector(0,0,166);
            Run.Aim=O+Side*284.+FVector(0,0,218);
        }
        if(!Blocked(Run.Eye,Run.Eye+FVector(0,0,980))||!F.Nav.Walkable(Run.Eye))return false;
    }
    else if(Shot.Scene==EScene::Shelter)
    {
        if(F.District!=TEXT("Levity Quay"))return false;
        Run.Eye={3780,0,166};Run.Aim={4665,547,267};
    }
    else if(Shot.Scene==EScene::Ripples)Run.Aim={400,135,18};
    else if(Shot.Scene==EScene::Spore)Run.Aim={1750,-365,404};
    else Run.Aim={1510,241,224};
    F.SetActorLocation(Run.Eye-FVector(0,0,68),false,nullptr,ETeleportType::TeleportPhysics);
    CastChecked<APlayerController>(F.Controller)->SetControlRotation((Run.Aim-Run.Eye).Rotation());
    Run.Start=0;Run.Samples.Reset();
    return true;
}

static bool Survey(AField& F,FTour& Run,const FScene& Shot,const FField& Air)
{
    const FVector Direction=(Run.Aim-Run.Eye).GetSafeNormal();
    if(FVector::Dist(Run.Eye,F.Eye->GetComponentLocation())>6.||(Direction|F.GetControlRotation().Vector())<.998||
       !F.Weapon||F.Weapon->GetNumSections()<1||!F.Weapon->IsVisible()||F.Bots.Num()!=Run.Bots||
       (Shot.Scene==EScene::Relay&&!F.LineOps.Present))return false;
    bool Active=Air.Actual==1||Air.Actual==2;
    const auto& P=Air.Pattern;
    int32 Slots=0,Total=0,Batches=0,Legacy=0;
    uint32 Digest=2166136261u;
    auto Hash=[&](double V){Digest=(Digest^uint32(FMath::RoundToInt(V*10.)))*16777619u;};
    for(const auto& R:FluxMap(F.GetWorld()))
    {
        Hash(R.Center.X);Hash(R.Center.Y);Hash(R.Half.X);Hash(R.Half.Y);Hash(R.Kind);
        if(!Active||R.Kind!=2)continue;
        for(double X:{-.82,0.,.82})for(double Y:{-.82,0.,.82})
            if(P.Sky.Ceiling(R.Center+FVector(X*R.Half.X,Y*R.Half.Y,0))<250)return false;
    }
    for(const auto& V:FluxObjectiveSites(F.GetWorld())){Hash(V.X);Hash(V.Y);}
    for(TActorIterator<AActor> It(F.GetWorld());It;++It)
        if(It->ActorHasTag(TEXT("FluxArena"))&&!It->IsActorBeingDestroyed())
        {
            TInlineComponentArray<UInstancedStaticMeshComponent*> Groups(*It);
            for(auto* C:Groups)
            {
                const int32 N=C->GetInstanceCount();
                Total+=N;
                if(C->ComponentHasTag(TEXT("FluxWeather")))
                {
                    ++Batches;Slots+=N;
                    if(C->CastShadow||C->IsCollisionEnabled()||!C->IsRegistered()||!C->GetMaterial(0)||
                       C->GetMaterial(0)->GetBaseMaterial()->GetName()!=TEXT("M_Fathom"))return false;
                }
                if(C->ComponentHasTag(TEXT("FluxOldWeather")))Legacy+=N;
            }
        }
    if(Total<500||Batches!=(Active?3:0)||(Air.Actual==3?Legacy<576:Legacy>0))return false;
    int32 Live=0;
    if(Active)
    {
        if(P.Climate!=F.Biome-1||Air.Frames<2||FVector::Dist(Run.Eye,Air.LastEye)>10.||
            (Direction|Air.LastForward)<.998||P.Sky.Tops.Num()!=FCanopy::Side*FCanopy::Side)return false;
        if((Shot.Scene==EScene::Door||Shot.Scene==EScene::Interior||Shot.Scene==EScene::Shelter)&&!Air.Sheltered)return false;
        for(int32 I=0;I<Layers;++I)
        {
            const auto& Burst=Air.Parts[I];
            if(!Burst.ISM.IsValid()||Burst.ISM->GetInstanceCount()!=P.Budget(I)||Burst.Live>P.Budget(I))return false;
            Live+=Burst.Live;
            for(int32 J=0;J<Burst.Live;++J)
            {
                const auto& Pose=Burst.Pose[J];
                const FVector At=Pose.GetLocation();
                const double E=50.*Pose.GetScale3D().Size2D();
                const double Below=I==Surface&&P.Climate==Downpour?0.:E;
                if(Pose.ContainsNaN()||Burst.Light[J*2]<=0||At.Z-Below<=P.Sky.Ceiling(At,E))return false;
            }
        }
        if(Shot.Scene!=EScene::Door&&Shot.Scene!=EScene::Interior&&Shot.Scene!=EScene::Relay&&Live<3)return false;
    }
    UE_LOG(LogTemp,Display,TEXT("FluxWeather census shot=%s mode=%d zone=%d layout=%08x instances=%d batches=%d slots=%d old=%d live=%d clipped=%d roofReject=%d sheltered=%d lips=%d buildMs=%.3f"),
        Shot.Label,Air.Actual,F.Biome-1,Digest,Total,Batches,Slots,Legacy,Live,Air.Last.Clipped,Air.Last.Covered,
        int(Air.Sheltered),P.Sky.Lips.Num(),Air.BuildMs);
    return true;
}
}
#endif

void FluxWeatherTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    using namespace FluxAir::QA;
    static FTour Run;
    if(Run.Pawn.Get()!=&F||Previous<=0){Run=FTour{};Run.Pawn=&F;}
    if(Run.Done)return;
    const int32 Setting=FluxAir::Mode();
    const bool Active=Setting==1||Setting==2;
    auto Stop=[&](const TCHAR* Reason)
    {
        Run.Done=true;
        if(Reason||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("FluxWeather complete FAIL mode=%d index=%d reason=%s district=%s"),
                Setting,Run.Index,Reason?Reason:TEXT("prior fault"),*F.District);
        }
        else UE_LOG(LogTemp,Display,TEXT("FluxWeather complete PASS mode=%d shots=%d zones=%d drips=%d wetFrames=%d"),
            Setting,Run.Index,Run.Zones,Run.Drips,Run.Contacts);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||!F.P||F.Seed!=757||F.P->CampaignSeed!=757||
       !F.Controller||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        Stop(TEXT("requires a disposable offscreen trial"));return;
    }
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const bool Profile=!Shots&&FParse::Param(FCommandLine::Get(),TEXT("FluxWeatherProfile"));
    if(F.Clock>(Profile?142.f:46.f)){Stop(TEXT("timeout"));return;}
    if(F.Clock<.13f)return;
    if(Run.Index>=int32(UE_ARRAY_COUNT(Views)))
    {
        Stop(Run.Zones!=15||(Active&&!Run.Contacts)?TEXT("missing climate or wet contacts"):nullptr);
        return;
    }
    const auto& Shot=Views[Run.Index];
    F.Ready=true;F.Menu=false;F.SavePending=false;
    if(!Run.N)
    {
        if(!Setup(F,Run,Shot)){Stop(TEXT("view, arena or material setup"));return;}
        ++Run.N;return;
    }
    const auto* Air=FluxWeatherProbe(F.GetWorld());
    if(!Air||Air->Actual!=Setting){Stop(TEXT("missing air field or unexpected fallback"));return;}
    if(Active&&Air->Pattern.Climate==FluxAir::Downpour)
    {
        Run.Drips+=Air->Last.Drips;
        Run.Contacts+=Air->Last.Sent[FluxAir::Surface]>0;
    }
    if(Run.N==36)
    {
        if(!Survey(F,Run,Shot,*Air)){Stop(TEXT("view, cover, material, instances or target census"));return;}
        const FString Name=FString::Printf(TEXT("Weather%d%s"),Setting,Shot.Label);
        if(Shots)
        {
            if(FScreenshotRequest::IsScreenshotRequested()){Stop(TEXT("screenshot overlap"));return;}
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        }
        UE_LOG(LogTemp,Display,TEXT("FluxWeather shot %s wave=%d save=%d eye=%s aim=%s"),*Name,Shot.Wave,
            int(Shots),*Run.Eye.ToString(),*Run.Aim.ToString());
    }
    if(Profile&&Run.N>=59)
    {
        const double Now=FPlatformTime::Seconds();
        if(Run.Start>0){Run.Samples.Add((Now-Run.Start)*1000.);Run.Counters.Add();}
        else {Run.Work=Air->Work;Run.Steps=Air->Frames;}
        Run.Start=Now;
    }
    if(++Run.N<(Profile?220:48))return;
    if(Shots&&FScreenshotRequest::IsScreenshotRequested())return;
    if(Profile)
    {
        auto& Times=Run.Samples;
        Run.Counters.Report(TEXT("Weather"),Setting,Shot.Label);
        Run.Counters.Reset();
        Times.Sort();
        const int32 Steps=Air->Frames-Run.Steps;
        if(Times.Num()!=160||(Active&&(Steps<70||Steps>160))){Stop(TEXT("profile sample or refresh cadence"));return;}
        UE_LOG(LogTemp,Display,TEXT("FluxWeather wallMs shot=%s mode=%d samples=%d p50=%.3f p95=%.3f p99=%.3f steps=%d newCpuMsPerFrame=%.4f"),
            Shot.Label,Setting,Times.Num(),Times[79],Times[151],Times[158],Steps,(Air->Work-Run.Work)/160.);
    }
    ++Run.Index;Run.N=0;
#endif
}
