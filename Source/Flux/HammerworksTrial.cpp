#include "Pressureworks.h"
#include "Field.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxHammerworks,"Flux.Arena.Hammerworks",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxHammerworks::RunTest(const FString&)
{
    using namespace Pressureworks;
    for(int Id=0;Id<EdgeLaw::Count;++Id){
        auto Stats=EdgeLaw::Sheet(Id,1200,5,12,1480,0);
        const double Cone=FMath::Cos(FMath::DegreesToRadians(Stats.Degrees));
        if(!InStroke(Stats.Reach+28.,1.,Stats.Reach,Cone)||InStroke(Stats.Reach+28.01,1.,Stats.Reach,Cone)||
           InStroke(150.,.87,Stats.Reach,Cone)||InStroke(150.,-1.,Stats.Reach,Cone)||
           InStroke(.25,1.,Stats.Reach,Cone))return TestTrue(TEXT("Front cone and reach"),false);
    }
    for(auto Kind:{EKind::Bell,EKind::Jack,EKind::Reel})for(int Distance=0;Distance<1200;++Distance){
        const float Base=ThrowDistance(Kind,float(Distance));
        const float Swing=Toss(Kind,float(Distance),true);
        if(Toss(Kind,float(Distance),false)!=Base||Swing<Base||
           (Kind==EKind::Bell&&Swing>FMath::Max(0.f,Distance-101.f)))
            return TestTrue(TEXT("Heavy strokes keep a clear bell centre"),false);
    }
    return TestTrue(TEXT("Heavy speed and toll"),
        LaunchSpeed(EKind::Reel,true)>Pace(EKind::Reel)&&LaunchSpeed(EKind::Jack,true)>Pace(EKind::Jack)&&
        TollRadius(false)==BellRadius&&TollRadius(true)==735.);
}
#endif

#if !UE_BUILD_SHIPPING
void FluxHammerworksTrial(AField& F,float Previous)
{
    using namespace Pressureworks;
    struct FRunState
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<AActor> Cover;
        int Route=0,Step=0,Machine=-1,Serial=0,Hits=0,Training=0,Stock=0,Ammo=0,Views=0,Heavy=0;
        float Zero=0,HP=0;
        bool Done=false;
    };
    static FRunState T;
    if(Previous<=0||T.Owner.Get()!=&F){T=FRunState{};T.Owner=&F;}
    if(T.Done)return;
    auto& R=F.Opening.Pressure;auto& Edge=F.Blades;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* P=F.P.Get();
    auto Fail=[&](const TCHAR* What){
        UE_LOG(LogTemp,Error,TEXT("Hammerworks complete FAIL route=%d step=%d %s serial=%d hits=%d heavy=%d machines=%d touch=%d elapsed=%.3f"),
               T.Route,T.Step,What,Edge.Serial,Edge.Hits,int(Edge.Heavy),R.Activated,R.Touches,F.Clock-T.Zero);
        if(T.Cover.IsValid())T.Cover->Destroy();
        F.TrialFail=T.Done=true;FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!PC||!P||F.Automation||F.Practice||F.Proof.Active||P->GetOuter()!=GetTransientPackage()||
       !F.GetWorld()||F.Clock>60.f||F.TrialFail||F.SaveFail||!FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||
       FParse::Param(FCommandLine::Get(),TEXT("FluxResume"))){Fail(TEXT("isolated profile"));return;}
    const float Time=F.Clock-T.Zero;
    auto At=[&](float When){return Previous-T.Zero<When&&Time>=When;};
    auto Tap=[&](float When){
        if(!At(When)&&!At(When+.07f))return;
        const FKey Key=T.Route==0?EKeys::Gamepad_RightThumbstick:T.Route==1?EKeys::Gamepad_DPad_Left:EKeys::Gamepad_RightShoulder;
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
                     At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Shot=[&](const TCHAR* Suffix){
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
            const auto File=FString::Printf(TEXT("Hammerworks_%d_%s.png"),T.Route,Suffix);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
        }
        ++T.Views;
    };
    if(T.Step==0){
        if(T.Route==3){
            if(T.Views!=6||T.Heavy!=3){Fail(TEXT("totals"));return;}
            UE_LOG(LogTemp,Display,TEXT("Hammerworks complete PASS layouts=3 swings=9 enemyFirst=3 blocked=3 heavy=3 impacts=3 views=6 extraXP=0"));
            T.Done=true;FPlatformMisc::RequestExit(false);return;
        }
        P->JourneyId=0;P->Wave=1;P->CacheWave=0;P->PetSlot=0;P->CampaignSeed=F.Seed=757;
        P->QuickEnabled=false;P->Equipped=0;P->Owned={0,1};
        F.Ready=true;F.Wait=0;F.Menu=F.Chart=F.GateEnabled=false;
        F.Sector();F.Anomaly=0;F.Evade=30;F.Opening.Active=false;F.Spawn=999;F.Left=21;
        P->Edges.Layout=T.Route;P->Edges.Equip(0);P->PetSlot=0;
        for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
        F.Bots.Reset();
        T.Machine=R.Machines.IndexOfByPredicate([](const FMachine& M){return int(M.Kind)==T.Route;});
        if(T.Machine<0||!F.Opening.Siege.Enabled||!F.BossPending){Fail(TEXT("placement or -FluxSiege"));return;}
        auto& M=R.Machines[T.Machine];
        auto* Pack=F.Supplies.FindByPredicate([&](const FSupply& S){return S.Actor==M.Parent.Get();});
        if(!M.Parent.IsValid()||!Pack){Fail(TEXT("supply absent"));return;}
        F.SetActorLocation(F.Nav.OnFloor(FVector::ZeroVector)+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        M.Source=Pack->Pos=F.Nav.OnFloor(FVector(195,0,0));
        M.Parent->SetActorLocationAndRotation(M.Source,FRotator::ZeroRotator);
        F.AddBot(2);
        auto& Victim=F.Bots[0];
        Victim.Pos=Victim.Prev=F.Nav.OnFloor(FVector(137,0,0));
        Victim.HP=Victim.Max=45000;Victim.Stun=90;Victim.Attack=99;Victim.Wind=0;Victim.Door={};
        F.Anim(Victim,0,0);
        F.Fire=F.Swap=F.Reload=F.Aim=F.Kick=F.ToastTime=0;
        T.Zero=F.Clock;T.Serial=Edge.Serial;T.Hits=Edge.Hits;T.Training=P->Edges.Marks(0);
        T.Stock=F.Supplies.Num();T.Ammo=F.Ammo;T.HP=F.HP;
        PC->SetControlRotation(FRotator(-24,0,0));T.Step=1;return;
    }
    if(F.Bots.Num()!=1||!R.Machines.IsValidIndex(T.Machine)||Time>6.f||F.HP!=T.HP||
       F.Ammo!=T.Ammo||F.Left!=20||!F.BossPending){Fail(TEXT("wave or operator drift"));return;}
    auto& Victim=F.Bots[0];auto& M=R.Machines[T.Machine];
    F.Spawn=999;F.Evade=20;P->PetSlot=0;
    PC->SetControlRotation((M.Source+FVector(0,0,76)-F.Eye->GetComponentLocation()).Rotation());
    Tap(.33f);Tap(.87f);Tap(1.41f);
    if(T.Step==1&&Time>.76f){
        if(Edge.Hits!=T.Hits+1||Edge.Serial!=T.Serial+1||P->Edges.Marks(0)!=T.Training+1||M.Broken||
           R.Activated||Victim.HP>=Victim.Max){Fail(TEXT("enemy precedence"));return;}
        Victim.Pos=Victim.Prev=F.Nav.OnFloor(FVector(T.Route==1?890.:549.,0,0));Victim.HP=Victim.Max;
        F.Anim(Victim,0,0);
        auto* Wall=F.GetWorld()->SpawnActor<AActor>();
        if(!Wall){Fail(TEXT("cover spawn"));return;}
        T.Cover=Wall;
        auto* Box=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Box);
        Box->SetBoxExtent(FVector(7,140,220));Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Box->SetGenerateOverlapEvents(false);Box->RegisterComponent();
        Wall->SetActorLocation(FVector(115,0,125));
        T.Step=2;
    }
    if(T.Step==2&&Time>1.26f){
        if(!T.Cover.IsValid()||Edge.Serial!=T.Serial+2||Edge.Hits!=T.Hits+1||R.Activated||M.Broken||
           P->Edges.Marks(0)!=T.Training+1||Victim.HP!=Victim.Max){Fail(TEXT("blocked strike"));return;}
        T.Cover->Destroy();T.Step=3;
    }
    if(T.Step==3&&Time>1.36f){Shot(TEXT("Ready"));T.Step=4;}
    if(T.Step==4&&Time>1.84f){
        if(!M.Broken||!M.Heavy||R.Activated!=1||Edge.Serial!=T.Serial+3||Edge.Hits!=T.Hits+1||
           !Edge.Heavy||F.Supplies.Num()!=T.Stock-1||P->Edges.Marks(0)!=T.Training+1||F.Pulse>0){
            Fail(TEXT("heavy stroke"));return;
        }
        ++T.Heavy;Shot(TEXT("Contact"));T.Step=5;
    }
    if(T.Step==5&&!M.Parent.IsValid()){
        if(R.Touches!=1||R.Broken!=1||Victim.HP>=Victim.Max||P->Edges.Marks(0)!=T.Training+1||
           !R.Shoves.IsEmpty()||R.Activated!=1||Edge.Hits!=T.Hits+1||
           (T.Route==1&&Victim.Pos.X>=615.)){Fail(TEXT("delayed contact"));return;}
        ++T.Route;T.Step=0;
    }
}
#endif
