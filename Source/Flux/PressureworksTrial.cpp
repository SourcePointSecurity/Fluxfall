#include "Pressureworks.h"
#include "Field.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPressureworks,"Flux.Arena.Pressureworks",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPressureworks::RunTest(const FString&)
{
    using namespace Pressureworks;
    for(unsigned Seed=0;Seed<32768;++Seed){
        int Early=0,Far=0;
        for(int I=0;I<3;++I){
            Early|=1<<int(Choice(Seed,I));
            Far|=1<<int(Choice(Seed,I+3));
            if(Choice(Seed,I)==Choice(Seed,I+3))return TestTrue(TEXT("Different outer approaches"),false);
        }
        if(Early!=7||Far!=7)return TestTrue(TEXT("Full rotation"),false);
    }
    for(auto K:{EKind::Jack,EKind::Bell,EKind::Reel})
        for(int FPS:{20,24,30,60,100,120,144,240}){
            FImpulse S{ThrowDistance(K,500.f),ThrowTime(K)};
            float Sum=0;
            for(int J=0;J<FPS*2;++J)Sum+=S.Travel(1.f/FPS);
            if(S.Speed()>0||S.Travel(.016f)>0||!FMath::IsNearlyEqual(Sum,S.Span,.002f))
                return TestTrue(TEXT("Independent of refresh rate"),false);
        }
    for(auto K:{EKind::Jack,EKind::Bell,EKind::Reel})for(int N=0;N<240;++N){
        const double Age=N/120.;
        const auto J=Gear(K,Age,false),Again=Gear(K,Age+2.,false),Quiet=Gear(K,Age,true);
        if(!FMath::IsNearlyEqual(J.Piston,Again.Piston,.0001)||!FMath::IsNearlyEqual(J.Clapper,Again.Clapper,.0001)||
           !FMath::IsNearlyEqual(J.Hood,Again.Hood,.0001)||Quiet.Piston||Quiet.Skirt||Quiet.Clapper||Quiet.Lock||
           Quiet.Counter||Quiet.Wheel||Quiet.Hood||Quiet.Rock||Quiet.Lamp!=.53f)
            return TestTrue(TEXT("Exact two-second loop and neutral reduced motion"),false);
    }
    return TestTrue(TEXT("Only eligible ordinary bodies move"),
        CanMove(2,false,false,false,false)&&!CanMove(2,false,false,true,false)&&
        !CanMove(2,true,false,false,false)&&!CanMove(2,false,false,false,true)&&
        !CanMove(2,false,true,false,false)&&!CanMove(29,false,false,false,false)&&
        !Enabled(1,1,true,true,false,false)&&!Enabled(1,1,false,true,true,true));
}
#endif

#if !UE_BUILD_SHIPPING
void FluxPressureworksTrial(AField& F,float Previous)
{
    using namespace Pressureworks;
    struct FFixture
    {
        int Mode=0,Phase=0,Views=0,Activations=0,Contacts=0,Impacts=0,Returns=0;
        int Pick=-1,Stock=0,Ammo=0,Layouts=0;
        float Start=0,Health=0;
        bool Done=false;
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<AActor> Fence,Expired,Retry;
    };
    static FFixture T;
    if(Previous<=0||T.Owner.Get()!=&F){T=FFixture{};T.Owner=&F;}
    if(T.Done)return;
    auto* P=F.P.Get();auto* PC=Cast<APlayerController>(F.GetController());
    auto& R=F.Opening.Pressure;
    auto Fail=[&](const TCHAR* Why){
        const double X=F.Bots.IsEmpty()?-1.:F.Bots[0].Pos.X;
        UE_LOG(LogTemp,Error,TEXT("Pressureworks complete FAIL %s mode=%d phase=%d rigs=%d fired=%d touched=%d hits=%d wall=%d bank=%d target=%.2f clock=%.2f"),
             Why,T.Mode,T.Phase,R.Machines.Num(),R.Activated,R.Touches,R.Impacts,R.Collisions,R.Banks,X,F.Clock);
        if(auto* A=T.Fence.Get())A->Destroy();
        F.TrialFail=T.Done=true;FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!PC||!P||F.Automation||F.Practice||F.Proof.Active||P->GetOuter()!=GetTransientPackage()||
       !F.GetWorld()||F.Clock>90.f||F.TrialFail||F.SaveFail||!FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||
       FParse::Param(FCommandLine::Get(),TEXT("FluxResume"))){Fail(TEXT("isolated profile"));return;}
    auto Next=[&](int Phase){T.Phase=Phase;T.Start=F.Clock;};
    auto Press=[&](float Trigger){
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                         EKeys::Gamepad_RightTriggerAxis,Trigger,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    auto View=[&](const TCHAR* Step){
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
            const auto Name=FString::Printf(TEXT("Pressure_%d_%s.png"),T.Mode,Step);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
        }
        ++T.Views;
    };
    const float Elapsed=F.Clock-T.Start;
    if(Elapsed>6.f){Fail(TEXT("timeout"));return;}
    if(!T.Phase){
        if(T.Mode>=3){
            if(T.Layouts!=3||T.Views!=6||T.Activations!=3||T.Contacts!=3||T.Impacts!=1||T.Returns<1){
                Fail(TEXT("totals"));return;
            }
            UE_LOG(LogTemp,Display,TEXT("Pressureworks complete PASS routes=3 machines=3 views=6 triggers=3 contacts=3 slams=1 banks=%d friendly=0"),T.Returns);
            T.Done=true;FPlatformMisc::RequestExit(false);return;
        }
        P->JourneyId=T.Mode;P->Wave=1;P->CacheWave=0;P->PetSlot=0;
        P->CampaignSeed=F.Seed=T.Mode==1?861:757;
        P->Owned={0,1};P->Equipped=0;P->TrekHall=1;P->TrekLane=Driftbound::Temper;P->TrekGun=0;
        P->TrekPaid=P->SwarmPaidWave=P->TrekSeals=0;
        F.Ready=true;F.Menu=F.Chart=F.GateEnabled=false;F.Wait=0;
        F.Sector();
        if(!F.Opening.Siege.Enabled||!F.BossPending||T.Retry.IsValid()||T.Expired.IsValid()){
            Fail(TEXT("sector cleanup or -FluxSiege"));return;
        }
        F.Tune[6]=T.Mode==1?0.f:1.f;
        F.OutputCab.Applied.Flash=T.Mode==1?0:100;
        int Mask=0;T.Pick=-1;
        for(int I=0;I<R.Machines.Num();++I){
            auto& M=R.Machines[I];
            if(!M.Parent.IsValid()||M.Parent->GetActorEnableCollision()||!Site(M.Source.X,M.Source.Y)||
               !F.Nav.Walkable(M.Source)||!R.Caption(M.Parent.Get())){Fail(TEXT("safe machine"));return;}
            for(auto& Part:M.Part)if(!Part.Model.IsValid()||!Part.Lamp.IsValid()||
               !Part.Model->GetNumSections()||!Part.Model->IsRegistered()){
                Fail(TEXT("art load"));return;
            }
            Mask|=1<<int(M.Kind);
            if(int(M.Kind)==T.Mode&&T.Pick<0)T.Pick=I;
            else T.Retry=M.Parent;
        }
        if(Mask!=7||T.Pick<0||R.Machines.Num()>Cap){Fail(TEXT("live placement"));return;}
        ++T.Layouts;
        F.Opening.Active=false;F.Anomaly=0;F.Spawn=999;F.Left=21;
        for(auto& C:F.Bots){StormWarden::Silence(C);if(C.Actor)C.Actor->Destroy();}
        F.Bots.Reset();
        F.Nav.Update(F.GetActorLocation());
        F.SetActorLocation(F.Nav.OnFloor(FVector::ZeroVector)+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        // A physical wall in the protected centre lane makes the collision
        // fixture deterministic across room decks. The second body is behind
        // cover, still inside the bell radius, and must see zero damage.
        auto* Wall=F.GetWorld()->SpawnActor<AActor>();
        if(!Wall){Fail(TEXT("wall spawn"));return;}
        T.Fence=Wall;
        auto* Panel=NewObject<UStaticMeshComponent>(Wall);
        Wall->SetRootComponent(Panel);
        Panel->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
        Panel->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Panel->SetCollisionResponseToAllChannels(ECR_Ignore);Panel->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Panel->SetCanEverAffectNavigation(false);
        Panel->SetMaterial(0,F.Paints[7]);Panel->RegisterComponent();
        Wall->SetActorLocation(FVector(1210,0,122));Wall->SetActorScale3D(FVector(.32,4.,2.44));
        auto& M=R.Machines[T.Pick];T.Expired=M.Parent;
        auto* Supply=F.Supplies.FindByPredicate([&](const FSupply& S){return S.Actor==M.Parent.Get();});
        if(!Supply){Fail(TEXT("supply registration"));return;}
        M.Source=Supply->Pos=F.Nav.OnFloor(FVector(703,0,0));
        M.Parent->SetActorLocationAndRotation(M.Source,FRotator(0,0,0));
        int32 Faces=0;
        for(auto& Part:M.Part){
            auto* Mesh=Part.Model.Get();
            if(!Mesh||Mesh->GetNumSections()>10){Fail(TEXT("machine materials"));return;}
            for(int32 Group=0;Group<Mesh->GetNumSections();++Group){
                const auto* S=Mesh->GetProcMeshSection(Group);
                if(!S||S->bEnableCollision||S->ProcIndexBuffer.IsEmpty()){Fail(TEXT("machine section"));return;}
                Faces+=S->ProcIndexBuffer.Num()/3;
            }
        }
        if(Faces<4500||Faces>=6000){Fail(TEXT("missing fittings or machine budget"));return;}
        // Exercise both motion settings on all three physical actors, including
        // zero flash with motion enabled. Return to the current gameplay pose.
        auto MachinePose=[&](float Age,float Motion,int32 Brightness){
            TGuardValue<decltype(F.Age)> Time(F.Age,Age);
            TGuardValue<float> Shaking(F.Tune[6],Motion);
            TGuardValue<decltype(F.OutputCab.Applied.Flash)> Flash(F.OutputCab.Applied.Flash,Brightness);
            M.Next=0;Idle(F,M);
            return M.Part[2].Model->GetRelativeTransform();
        };
        const auto Rest=MachinePose(.04f,0,100);
        const auto Still=MachinePose(.54f,1,0);
        const auto Move=MachinePose(.04f,1,100);
        const auto Later=MachinePose(.74f,1,100);
        if(!Rest.Equals(Still,.001)||Move.Equals(Later,.001)||Move.ContainsNaN()||Later.ContainsNaN())
        {Fail(TEXT("running gear or reduced motion"));return;}
        M.Next=0;Idle(F,M);
        for(double X:{965.,1315.}){
            F.AddBot(2);
            auto& B=F.Bots.Last();
            B.Pos=B.Prev=F.Nav.OnFloor(FVector(X,0,0));B.Door={};B.HP=B.Max=30000.f;
            B.Stun=40;B.Wind=B.Strike=B.Flash=0;B.Attack=99;
            F.Anim(B,0,0);
        }
        F.Fire=F.Swap=F.Reload=F.Kick=0;F.ToastTime=0;
        T.Ammo=F.Ammo;T.Health=F.HP;T.Stock=F.Supplies.Num();
        PC->SetControlRotation((M.Source+FVector(0,0,67)-F.Eye->GetComponentLocation()).Rotation());
        Next(1);return;
    }
    if(F.Bots.Num()!=2||!R.Machines.IsValidIndex(T.Pick)||F.Left!=19||!F.BossPending||
       F.Bots[1].HP!=F.Bots[1].Max||F.HP!=T.Health){Fail(TEXT("cover, operator or wave drift"));return;}
    F.Spawn=999;P->PetSlot=0;
    auto& M=R.Machines[T.Pick];auto& Target=F.Bots[0];
    if(T.Phase==1){
        PC->SetControlRotation((M.Source+FVector(0,0,67)-F.Eye->GetComponentLocation()).Rotation());
        if(Elapsed<.38f)return;
        View(TEXT("Ready"));Next(2);return;
    }
    if(T.Phase==2){
        if(Elapsed<.13f)return;
        PC->SetControlRotation((M.Source+FVector(0,0,67)-F.Eye->GetComponentLocation()).Rotation());
        if(!M.Broken&&Elapsed<.35f){Press(1.f);return;}
        Press(0.f);
        if(!M.Broken||R.Activated!=1||F.Ammo!=T.Ammo-1||F.Supplies.Num()!=T.Stock-1||
           R.Caption(M.Parent.Get())||M.OriginGun!=P->Equipped){
            Fail(TEXT("trigger registration"));return;
        }
        ++T.Activations;Next(3);return;
    }
    Press(0.f);
    if(T.Phase==3){
        if(Elapsed<.31f)return;
        if(!R.Touches||Target.HP>=Target.Max){Fail(TEXT("contact"));return;}
        View(TEXT("Break"));Next(4);return;
    }
    if(T.Phase==4){
        if(M.Parent.IsValid())return;
        if(T.Expired.IsValid()||M.Parent.IsValid()||!R.Shoves.IsEmpty()||R.Impacts!=1||R.Broken!=1||R.Activated!=1||
           R.Touches!=1||F.Supplies.Num()!=T.Stock-1){Fail(TEXT("direct hit, cooldown or cleanup"));return;}
        if(T.Mode==0){
            if(Target.Pos.X<1080||Target.Pos.X>1170||R.Collisions!=1||Target.Max-Target.HP<110||!R.Debris){
                Fail(TEXT("piston wall slam"));return;
            }
        }else if(T.Mode==1){
            if(Target.Pos.X>=900||Target.Pos.X<755||Target.ChilledUntil<=F.Age||R.Collisions||!M.Reduced||R.Debris){
                Fail(TEXT("reduced effects pull"));return;
            }
        }else if(!R.Banks||R.Banks>MaxBounces||Target.ArcUntil<=F.Age||R.Collisions||!R.Debris){
            Fail(TEXT("arc bank"));return;
        }
        T.Contacts+=R.Touches;T.Impacts+=R.Collisions;T.Returns+=R.Banks;
        if(auto* A=T.Fence.Get())A->Destroy();
        ++T.Mode;Next(0);
    }
}
#endif
