#include "MoonPack.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonPackTest,"Flux.Moonwell.Pack",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FMoonPackTest::RunTest(const FString&)
{
    using namespace MoonPack;
    FBudget Budget;
    Budget.Start(Guard,1);
    for(int J=0;J<4;++J)
    {
        TestTrue(TEXT("one block per volley"),Budget.Block()&&!Budget.Block());
        Budget.Tick(1.99f);
        TestFalse(TEXT("before cadence"),Budget.Ready());
        Budget.Tick(.02f);
    }
    TestFalse(TEXT("fourth is last"),Budget.Block());
    Budget.Start(Guard,2);Budget.Block();Budget.Tick(4);Budget.Block();
    TestTrue(TEXT("only one counter"),FMath::IsNearlyEqual(Budget.Power(false,false),1.47f));
    Budget.Contact(false,false);
    TestFalse(TEXT("spent"),Budget.Counter);
    Budget.Start(Hart,1);
    TestTrue(TEXT("range"),!Budget.Rush(true,499)&&!Budget.Rush(true,1711)&&Budget.Rush(true,700));
    Budget.Tick(1.61f);
    TestTrue(TEXT("switch rush"),!Budget.Rush(false,700)&&Budget.Rush(true,700));
    Budget.Start(Hart,2);Budget.Contact(true,false);Budget.Contact(false,false);
    TestEqual(TEXT("follows bound to quarry"),Budget.Follow,2);
    Budget.Contact(false,true);Budget.Contact(false,true);Budget.Contact(false,true);
    TestEqual(TEXT("two only"),Budget.Follow,0);
    Budget.Start(10,-4);
    TestTrue(TEXT("safe defaults"),Budget.Form==Hound&&!Budget.Gift&&!Budget.Ready());
    return true;
}
#endif

void FluxPackTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode||!F.P)return;
    struct FRun
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UBoxComponent> Wall;
        FVector Base=FVector::ZeroVector;
        int Stage=0,Views=0,Checks=0,Hits=0;
        float Start=0;
        bool Done=false;
    };
    static FRun R;
    if(R.Owner.Get()!=&F||Previous<=0){R={};R.Owner=&F;}
    if(R.Done||F.Clock<.25f)return;
    auto& M=F.Magic;
    const float T=F.Clock-R.Start;
    auto Go=[&](int Stage){R.Start=F.Clock;R.Stage=Stage;};
    auto Check=[&](bool Ok,const TCHAR* Tag)
    {
        ++R.Checks;
        if(Ok)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Pack FAILED %s step=%d t=%.3f hits=%d blocks=%d rush=%d"),
               Tag,R.Stage,T,M.Hits[3],M.Interceptions,M.RushHits);
    };
    auto Finish=[&]()
    {
        if(R.Wall.IsValid())R.Wall->DestroyComponent();
        R.Done=true;
        UE_LOG(LogTemp,Display,TEXT("Pack complete %s checks=%d views=%d casts=%d hits=%d mana=%d blocks=%d counters=%d rush=%d/%d pursuits=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),R.Checks,R.Views,M.Casts[3],M.Hits[3],M.ManaBites,
            M.Interceptions,M.Counters,M.RushHits,M.RushStarts,M.Pursuits);
        FPlatformMisc::RequestExit(false);
    };
    auto Snap=[&](int I,const TCHAR* Name)
    {
        if(R.Views!=I)return;
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        ++R.Views;
    };
    if(F.Clock>36||F.Proof.Active||F.Dead||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
        Check(false,TEXT("unexpected timeout, runtime or profile"));
    if(F.TrialFail){Finish();return;}
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Button=[&](FKey K,bool State)
    {
        if(PC->IsInputKeyDown(K)!=State)
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,State?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Move=[&](int I,double X,double Y)
    {
        FHostile& B=F.Bots[I];
        B.Stun=100;B.HP=B.Max=100000;B.Prev=B.Pos=R.Base+FVector(X,Y,0);
        F.Anim(B,1.f/60,0);
    };
    auto ReadySpell=[&](int Kind,int Gift)
    {
        F.P->SelectWolf(Kind,Gift);
        const auto Kit=F.P->Spell(3);
        Check(Kit.Form==Kind&&Kit.Gift==Gift&&Kit.Count==1,TEXT("prepared form"));
        M.Mana=M.MaxMana;M.Cooldown[3]=0;
    };
    auto Wall=[&]()
    {
        auto* Box=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings());
        Box->SetBoxExtent(FVector(13,980,440));
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Box->SetWorldLocation(R.Base+FVector(796,0,142));
        Box->RegisterComponent();R.Wall=Box;
    };
    if(R.Stage==0)
    {
        F.Ready=true;F.P->Wave=1;F.Seed=F.P->CampaignSeed=757;
        F.P->CacheWave=0;F.Sector();
        F.Left=1;F.Spawn=999;F.BossPending=false;
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();
        auto Lane=[&](FVector P)
        {
            for(int X:{0,720,1370})for(int Y:{-420,0,420})
                if(!F.Nav.Walkable(P+FVector(X,Y,0))||FMath::Abs(F.Nav.OnFloor(P+FVector(X,Y,0)).Z)>1.)return false;
            if(F.GetWorld()->OverlapBlockingTestByChannel(P+FVector(645,0,224),FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeBox(FVector(942,578,216)),FCollisionQueryParams(NAME_None,false,&F)))return false;
            R.Base=P;return true;
        };
        bool Ok=Lane(FVector::ZeroVector);
        for(int J=0;!Ok&&J<900;++J)Ok=Lane(FVector(512*((J%30)-15),512*((J/30)-15),0));
        F.AddBot(0);F.AddBot(0);
        if(!Ok||F.Bots.Num()!=2){Check(false,TEXT("runway and targets"));Finish();return;}
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(R.Base+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        F.Nav.Update(F.GetActorLocation());
        Move(0,975,0);Move(1,359,379);
        F.P->MoonShield=4;F.P->MoonHart=4;F.P->AwardSpellXP(3,100);
        F.P->EquipSpell(1,3);ReadySpell(0,2);
        Go(1);return;
    }
    F.SavePending=false;F.ToastTime=0;
    if(F.Bots.Num()!=2){Check(false,TEXT("target population"));Finish();return;}
    PC->SetControlRotation((R.Base+FVector(990,0,87)-F.Eye->GetComponentLocation()).Rotation());
    switch(R.Stage)
    {
    case 1:
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftTriggerAxis,T<.42f?1.f:0.f,
                      F.Clock-Previous,1,FPlatformTime::Cycles64()));
        Button(EKeys::Gamepad_LeftTrigger,T<.42f);
        Button(EKeys::Gamepad_RightShoulder,T>.18f&&T<.31f);
        if(T>.52f)
        {
            Check(M.Casts[3]==1&&M.ActiveWolves()==1&&M.Form()==0,TEXT("trigger chord"));
            Check(M.Command.Get()==F.Bots[0].Actor,TEXT("reticle overrides nearer rival"));
            Snap(0,TEXT("PackPoint"));
            Go(2);
        }
        break;
    case 2:
        if(M.Hits[3]>0)
        {
            Check(M.ManaBites==1&&F.Bots[0].HP<F.Bots[0].Max,TEXT("scent, contact and priority"));
            Snap(1,TEXT("PackScent"));Go(3);
        }
        else if(T>2)Check(false,TEXT("initial contact"));
        break;
    case 3:
        if(T<.46f)break;
        Move(0,1200,0);Move(1,1330,365);
        PC->SetControlRotation(FRotator(-27,7,0));
        ReadySpell(1,2);
        Check(M.Cast(F,3)&&M.ActiveWolves()==1&&M.GuardLeft()==3,TEXT("replace spirit"));
        F.SinceHit=2;F.Evade=0;
        R.Hits=M.Hits[3];
        F.Bolt(F.GetActorLocation()+FVector(480,0,0),F.GetActorLocation(),860,1);
        Go(4);break;
    case 4:
        PC->SetControlRotation(FRotator(-24,-12,0));
        if(T>.18f)Snap(2,TEXT("PackWatch"));
        if(M.Interceptions)
        {
            Check(M.Interceptions==1&&M.Primed()&&M.GuardLeft()==2,TEXT("arrival caught once"));
            F.Bolt(F.GetActorLocation()+FVector(129,0,0),F.GetActorLocation(),880,1);
            Go(5);
        }
        else if(T>1)Check(false,TEXT("guard missed"));
        break;
    case 5:
        if(T>.24f)
        {
            Check(M.Interceptions==1&&F.SinceHit<.4f,TEXT("next projectile passes"));
            Check(M.Form()==1,TEXT("retains form"));Go(6);
        }
        break;
    case 6:
        if(M.Counters==1)
        {
            Check(M.Hits[3]>R.Hits&&!M.Primed(),TEXT("counter spent"));
            Snap(3,TEXT("PackRiposte"));Go(7);
        }
        else if(T>2)Check(false,TEXT("no counter"));
        break;
    case 7:
        if(T<.48f)break;
        Move(0,1350,0);Move(1,1360,340);
        ReadySpell(2,2);
        Check(M.Cast(F,3)&&!M.GuardLeft()&&M.Form()==2,TEXT("switch to hart"));
        R.Hits=M.Hits[3];
        Go(8);break;
    case 8:
        if(M.RushStarts>0)
        {
            Wall();Go(9);
        }
        else if(T>1)Check(false,TEXT("rush start"));
        break;
    case 9:
        if(T<.62f)break;
        Check(M.RushHits==0&&!M.Rushing()&&M.WolfAt.X<R.Base.X+796&&R.Hits==M.Hits[3],TEXT("wall abort"));
        if(R.Wall.IsValid())R.Wall->DestroyComponent();
        ReadySpell(2,2);Check(M.Cast(F,3),TEXT("hart redeploy"));
        F.P->SelectWolf(1,1);Go(10);break;
    case 10:
        if(T>.52f&&M.Rushing())Snap(4,TEXT("PackRush"));
        if(M.RushHits)
        {
            Check(M.RushStarts==2&&M.RushHits==1&&M.Form()==2,TEXT("rush hit after form swap"));
            Snap(5,TEXT("PackHart"));Go(11);
        }
        else if(T>2)Check(false,TEXT("dash never arrived"));
        break;
    case 11:
        if(M.Pursuits>=2)
        {
            Check(M.Pursuits==2&&R.Views==6,TEXT("two linked bites and six compositions"));
            M.WolfTime=.10f;
            Go(12);
        }
        else if(T>3)Check(false,TEXT("follow cadence"));
        break;
    case 12:
        if(T>.35f)
        {
            Check(!M.ActiveWolves()&&!M.Rushing()&&!M.Primed()&&!M.GuardLeft(),TEXT("expiry cleanup"));
            Finish();
        }
        break;
    }
    if(F.TrialFail&&!R.Done)Finish();
#endif
}
