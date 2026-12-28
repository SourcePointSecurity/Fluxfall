#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
#include "Loadout.h"
#include "Resonance.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxGardenTest,"Flux.Furnace.Garden",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxGardenTest::RunTest(const FString&)
{
    using namespace GlassGarden;
    using R=FLoadoutRules;
    auto Copy=[](UFluxSave* Profile)->UFluxSave*
    {
        TArray<uint8> Bytes;
        if(!UGameplayStatics::SaveGameToMemory(Profile,Bytes))return nullptr;
        return Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    };
    auto* Old=NewObject<UFluxSave>();
    Old->Wave=14;Old->CampaignSeed=757;Old->Normalize();
    Old->EquipSpell(0,4);Old->EquipSpell(1,5);
    for(int K=0;K<6;++K)
    {
        auto& Book=Old->Spellbooks[K];
        Book.Experience=1540;Book.HuntSteps=K==3?0:4;Book.Grade=3;Book.BookRank=17+K;
        for(int I:{0,1,2,3,4,5,4,7})Old->SpellLearn(K,I);
    }
    Old->RitualSlot=5;
    Old->Presets[0]=R::Capture(*Old,1);
    Old->Spellbooks.SetNum(6);
    auto* P=Copy(Old);
    if(!TestNotNull(TEXT("Six schools in memory"),P))return false;
    P->Normalize();
    if(!TestTrue(TEXT("Add the two records once"),P->Spellbooks.Num()==8&&P->SchoolCount==FArcCombat::Schools))return false;
    TestTrue(TEXT("Six-school save preserves spell pair and focus"),P->SpellSlot(0)==4&&P->SpellSlot(1)==5&&P->Spell(5).Focused);
    FString Why;
    TestTrue(TEXT("Earlier preset still works"),R::Same(Old->Presets[0],P->Presets[0])&&R::Preview(*P,P->Presets[0],Why)!=nullptr);
    for(int K=0;K<6;++K)
        TestTrue(TEXT("Earlier rank, title and tome"),P->SpellRank(K,67)==1&&P->TomeRank(K)==17+K&&P->SpellMK(K)==12);
    for(int K:{6,7})
    {
        const int Hunter=K==6?9:17;
        TestTrue(TEXT("No unearned account progress"),!P->RitualOwned(K)&&P->SpellPoints(K)==1&&!P->TomeGrade(K));
        TestTrue(TEXT("Tracking preserves equipped focus"),P->RitualAction(K,false,false)&&P->RitualSlot==K-1);
        TestTrue(TEXT("No practice bonus or unrelated ordinary kill"),P->RitualCredit(Hunter,false,true)<0&&P->RitualCredit(1,false,false)<0);
        for(int I=0;I<2;++I)
        {
            TestTrue(TEXT("One tracked quarry and bonus per wave"),P->RitualCredit(Hunter,false,false)==K&&P->RitualCredit(Hunter,false,false)<0&&
                P->RitualProgress(K)==(I+1)*2);
            ++P->Wave;
        }
        TestTrue(TEXT("Tracking cleared"),P->RitualOwned(K)&&P->RitualTarget<0);
        const auto Raw=P->Spell(K);
        TestTrue(TEXT("Focus trades damage for utility"),P->RitualAction(K,false,false)&&P->Spell(K).Focused&&
            P->Spell(K).Damage<Raw.Damage&&(K==6?P->Spell(K).Radius>Raw.Radius&&P->Spell(K).Reach<Raw.Reach:P->Spell(K).Interval<Raw.Interval));
        P->AwardSpellXP(K,1540);
        for(int I:{0,1,2,3,4,5,4})TestTrue(TEXT("Rank prerequisite"),P->SpellLearn(K,I));
        TestTrue(TEXT("Mutually exclusive masteries"),P->SpellLearn(K,66)&&!P->SpellLearn(K,67)&&P->Spell(K).Mode==1&&
            P->SpellRefund(K,66)&&P->SpellLearn(K,67)&&P->Spell(K).Mode==2&&P->Spell(K).Count==11-K);
        TestTrue(TEXT("Equip expanded pair"),P->EquipSpell(K-6,K));
        for(int Other=0;Other<8;++Other)if(Other!=K)
            TestTrue(TEXT("Both spell orders react"),ArcPair::Rule(K,Other)&&ArcPair::Rule(Other,K));
    }
    P->Presets[1]=R::Capture(*P,2);
    auto* Q=Copy(P);
    if(!TestNotNull(TEXT("Eight schools in memory"),Q))return false;
    Q->Normalize();Q->Normalize();
    TestTrue(TEXT("Expanded preset and ranks survive both directions"),R::Commit(*Q,Q->Presets[0],Why)&&Q->Spell(5).Focused&&
        R::Commit(*Q,Q->Presets[1],Why)&&Q->Spell(7).Focused&&Q->RitualOwned(6)&&Q->SpellSlot(0)==6&&Q->SpellSlot(1)==7&&
        Q->Spell(6).Mode==2&&Q->Spell(7).Mode==2);
    TestTrue(TEXT("Nearest segment contact and wall ties"),Cross(260,0,200,100,false)==160.&&Cross(300,0,200,100,true)<0&&Cross(100,10201,200,100,false)<0);
    FShutter Iris;Iris.Begin(8,16);
    TestTrue(TEXT("Finite capacity and channel"),Iris.Duration==10&&Iris.Shots==4);
    Iris.Step(.4f,1,false,true,true);
    Iris.Step(.01f,1,false,false,false);
    TestTrue(TEXT("Interrupted aim cannot emit a beam"),!Iris.Held&&!Iris.Step(.02f,1,false,false,true).Strength&&Iris.Shots==4);
    return !HasAnyErrors();
}
#endif

void FluxGardenTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode||!F.P)return;
    struct FStudy
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UBoxComponent> Wall;
        TWeakObjectPtr<UProceduralMeshComponent> OldBlade;
        FVector Base{};
        int Checks=0,Shots=0,Hits=0,Launched=0;
        bool Done=false;
    };
    static FStudy S;
    if(Previous<=0||S.Owner.Get()!=&F){S=FStudy{};S.Owner=&F;}
    if(S.Done)return;
    const float T=F.Clock;
    auto& M=F.Magic;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    const bool Pictures=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto At=[&](float When){return Previous<When&&T>=When;};
    auto During=[&](float A,float B){return T>=A&&T<B;};
    auto Axis=[&](FKey Key,bool Held){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Held?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));};
    auto Tap=[&](float When,FKey K)
    {
        if(At(When)||At(When+.08f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool Good,const TCHAR* Text)
    {
        ++S.Checks;if(Good)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Garden FAILED %s t=%.3f casts %d/%d hits %d/%d pulses %d intercepted %d beams %d charge %.2f"),
            Text,T,M.Casts[6],M.Casts[7],M.Hits[6],M.Hits[7],M.Bursts,M.Intercepts,M.Beams,M.SunCharge());
    };
    auto Unblock=[&](){if(auto* Wall=S.Wall.Get())Wall->DestroyComponent();S.Wall.Reset();};
    auto Block=[&](double X)
    {
        auto* Wall=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings());
        Wall->SetBoxExtent(FVector(7,1430,300));Wall->SetWorldLocation(S.Base+FVector(X,0,120));
        Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
        Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Wall->RegisterComponent();S.Wall=Wall;
    };
    auto Finish=[&]()
    {
        Unblock();S.Done=true;
        UE_LOG(LogTemp,Display,TEXT("Garden complete %s checks=%d views=%d"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Checks,S.Shots);
        FPlatformMisc::RequestExit(false);
    };
    auto Snap=[&](const TCHAR* Stem)
    {
        ++S.Shots;
        if(Pictures)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Stem)+TEXT(".png")),false,false);
    };
    auto Set=[&](int I,double X,double Y)
    {
        auto& B=F.Bots[I];B.Pos=B.Prev=S.Base+FVector(X,Y,0);
        B.Attack=B.Stun=100;B.HP=B.Max=300000;B.Variant=0;B.Turn=180;
        F.Anim(B,1.f/60,0);
    };
    auto Build=[&](int Id,int Mode)
    {
        F.P->SpellReset(Id);
        if(Mode)
        {
            for(int I:{0,1,2,3,4,5,4})F.P->SpellLearn(Id,I);
            F.P->SpellLearn(Id,Mode==1?6:7);
        }
        const auto Stats=F.P->Spell(Id);
        Check(Stats.Mode==Mode&&Stats.Damage>0&&Stats.Reach>0,TEXT("cast mode"));
        M.Mana=M.MaxMana;M.Cooldown[Id]=0;F.ToastTime=0;F.SpellNoteTime=0;
    };
    if(T>18||F.Dead||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Check(false,TEXT("isolated offscreen fixture lifetime"));Finish();return;}
    if(At(.11f))
    {
        Check(!F.Practice&&!F.Story&&!F.Proof.Active,TEXT("campaign profile only"));
        if(F.TrialFail){Finish();return;}
        F.P->CampaignSeed=F.Seed=757;F.P->Wave=1;F.P->CacheWave=0;F.P->Equip(0);
        F.Ready=true;F.Sector();F.Left=12;F.Spawn=999;F.BossPending=false;
        F.Tune[5]=F.Tune[6]=F.Tune[7]=0;
        for(auto& Supply:F.Supplies)if(Supply.Actor)Supply.Actor->Destroy();
        F.Supplies.Reset();
        auto Runway=[&](FVector P)
        {
            for(int X=-100;X<=2400;X+=125)for(int Y=-900;Y<=900;Y+=150)
            {
                const FVector Q=P+FVector(X,Y,0);
                if(!F.Nav.Walkable(Q)||FMath::Abs(F.Nav.OnFloor(Q).Z)>1.)return false;
            }
            if(F.GetWorld()->OverlapBlockingTestByChannel(P+FVector(1160,0,156),FQuat::Identity,ECC_Visibility,
                FCollisionShape::MakeBox(FVector(1280,910,146)),FCollisionQueryParams(NAME_None,false,&F)))return false;
            S.Base=P;return true;
        };
        bool Ok=Runway(FVector::ZeroVector);
        for(int J=0;!Ok&&J<1600;++J)Ok=Runway(FVector(416*((J%40)-20),416*((J/40)-20),0));
        for(int I=0;I<3;++I)if(!F.Bots.IsValidIndex(I))F.AddBot(0);
        if(!Ok||F.Bots.Num()!=3){Check(false,TEXT("flat test lane"));Finish();return;}
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(S.Base+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        F.Nav.Update(F.GetActorLocation());
        Set(0,2090,650);Set(1,2010,-595);Set(2,2350,20);
        F.P->AwardSpellXP(6,1540);F.P->AwardSpellXP(7,1540);
        F.P->EquipSpell(0,6);F.P->EquipSpell(1,7);
        Build(6,2);Build(7,0);
        PC->SetControlRotation(FRotator(-8.,0.,0.));
        Block(94);
        Check(!M.Cast(F,6)&&M.Mana==M.MaxMana&&!M.Casts[6]&&M.Buds.IsEmpty(),TEXT("thorns cannot grow through cover"));
        Unblock();F.BlockTrigger=false;
    }
    if(T<.12f)return;
    if(F.Bots.Num()!=3){Check(false,TEXT("target persistence"));Finish();return;}
    F.SavePending=false;
    PC->SetControlRotation((T<1.56f||During(5.15f,6.86f)||T>14.51f)?
        FRotator(-8.,0.,0.):(F.Bots[1].At(113)-F.Eye->GetComponentLocation()).Rotation());
    Axis(EKeys::Gamepad_LeftTriggerAxis,During(.33f,.78f)||During(1.67f,3.24f)||During(3.65f,4.63f)||
        During(7.31f,8.92f)||During(9.5f,10.67f)||During(11.05f,11.79f));
    Tap(.48f,EKeys::Gamepad_LeftShoulder);
    if(At(.63f))
    {
        Check(M.Casts[6]==1&&M.Cooldown[6]>0,TEXT("LT and left bumper"));
        Snap(TEXT("GardenSow"));
    }
    if(At(.94f))
    {
        Check(M.ActiveRoots()==5&&M.Buds.Num()==5,TEXT("five roots armed in a fan"));
        if(F.TrialFail){Finish();return;}
        S.OldBlade=M.Buds[0].Vine;
        Check(S.OldBlade.IsValid()&&M.Buds[0].Flower.IsValid()&&M.Buds[4].Ready,TEXT("both model layers bound and ready"));
        Snap(TEXT("GardenHedge"));
    }
    if(At(1.03f))
    {
        if(M.Buds.Num()!=5){Check(false,TEXT("fan lost"));Finish();return;}
        F.Shield=0;
        const FVector A=M.Buds[0].Point-S.Base;
        Set(0,A.X,A.Y-105.);
        const FVector C=M.Buds[2].Point+FVector(0,0,105);
        F.Bolt(C+FVector(390,0,0),C-FVector(660,0,0),2400.f,20.f);
    }
    if(At(1.19f))Snap(TEXT("GardenCatch"));
    if(At(1.48f))
    {
        Check(M.Intercepts==1&&M.Bursts>=2&&M.Hits[6]>=1&&F.Shield>=F.P->MaxHP()*.039f,TEXT("separate body and projectile pulses with one shield grant"));
        Check(M.ActiveRoots()>=1&&M.ActiveRoots()<4,TEXT("spent pods cannot intercept twice"));
    }
    if(At(1.56f))
    {
        M.Prune();
        Check(!S.OldBlade.IsValid(),TEXT("stem released"));
        Set(0,890,-17);Set(1,1440,16);Set(2,2090,29);
    }
    Tap(1.83f,EKeys::Gamepad_RightShoulder);
    if(At(2.04f))
    {
        Check(M.Casts[7]==1&&M.SunShots()==2&&M.Facet[1].IsValid(),TEXT("LT and right bumper"));
        Snap(TEXT("GardenPrism"));
    }
    if(At(2.76f))
    {
        Check(M.SunCharge()>.62f&&!M.Beams&&M.SunAwards==1,TEXT("charge crossing without premature release"));
        Snap(TEXT("GardenIris"));
    }
    if(At(3.31f))Snap(TEXT("GardenRay"));
    if(At(3.59f))
    {
        Check(M.Beams==1&&M.Hits[7]==3&&M.SunShots()==1&&M.DamageDone[7]>0,TEXT("one release pierces exactly three standing targets"));
        S.Hits=M.Hits[7];
    }
    Tap(4.36f,EKeys::G);
    if(At(4.8f))
    {
        Check(F.Menu&&F.Tree&&F.School==6&&!M.SunCharge()&&M.SunShots()==1&&M.Beams==1,TEXT("menu interrupts charged aim"));
        Snap(TEXT("GardenThornwake"));
    }
    Tap(4.94f,EKeys::G);
    if(At(5.15f))
    {
        Check(!F.Menu&&M.Beams==1,TEXT("resume does not fire"));
        M.EndGarden();Build(6,1);
        Set(0,2090,650);Set(1,2010,-595);Set(2,2350,20);
        S.Launched=M.Bursts;S.Hits=M.Hits[6];
    }
    Tap(5.34f,EKeys::One);
    if(At(5.79f))
    {
        UE_LOG(LogTemp,Display,TEXT("Garden furrow requested=%d planted=%d active=%d heading=%.1f reach=%.1f"),
            F.P->Spell(6).Count,M.Buds.Num(),M.ActiveRoots(),F.GetControlRotation().Yaw,F.P->Spell(6).Reach);
        for(const auto& Pod:M.Buds)UE_LOG(LogTemp,Display,TEXT("Garden furrow pod %s pulse %.3f intercept=%d"),
            *(Pod.Point-S.Base).ToString(),Pod.PulseAt,int(Pod.Caught));
        Check(M.ActiveRoots()==5&&M.Buds.Num()==5,TEXT("five successive traps"));
        if(M.Buds.Num()!=5){Finish();return;}
        const FVector A=M.Buds[0].Point,B=M.Buds[4].Point;
        Check(B.X-A.X>945.&&FMath::Abs(B.Y-A.Y)<5,TEXT("straight furrow"));
        Snap(TEXT("GardenFurrow"));
    }
    if(At(5.91f)&&M.Buds.Num()==5)
    {
        const FVector A=M.Buds[0].Point-S.Base;
        Set(0,A.X-80.,A.Y);
    }
    if(At(6.04f))
    {
        Check(M.Bursts==S.Launched+1,TEXT("first pulse"));
        Snap(TEXT("GardenFirst"));
    }
    if(At(6.46f))
    {
        Check(M.Bursts==S.Launched+2&&M.Hits[6]==S.Hits+2,TEXT("aftershock hits once 420 ms later"));
        Snap(TEXT("GardenAfter"));
    }
    if(At(6.86f))
    {
        M.EndGarden();Build(7,1);
        Set(0,890,-17);Set(1,1440,16);Set(2,2090,29);
        S.Hits=M.Hits[7];S.Launched=M.Beams;
    }
    Tap(7.09f,EKeys::Two);
    if(At(8.39f))Snap(TEXT("GardenAuto"));
    if(At(9.15f))
    {
        Check(M.LensAuto()&&M.Beams==S.Launched+1&&M.Hits[7]==S.Hits+3,TEXT("full held pulse only, no second beam on release"));
        M.EndGarden();Build(7,2);
        Set(0,1175,-178);Set(1,1150,0);Set(2,1330,172);
        S.Hits=M.Hits[7];S.Launched=M.Beams;
    }
    Tap(9.32f,EKeys::Two);
    if(At(10.75f))Snap(TEXT("GardenNova"));
    if(At(10.93f))
    {
        Check(M.Beams==S.Launched+1&&M.Hits[7]==S.Hits+3&&F.Bots[0].HP>F.Bots[1].HP,TEXT("starburst and two lower damage contacts"));
        Block(690);S.Hits=M.Hits[7];S.Launched=M.Beams;
    }
    if(At(11.97f))
    {
        Check(M.Beams==S.Launched+1&&M.Hits[7]==S.Hits,TEXT("divider stops both penetrating and radial damage"));
        Unblock();M.CloseLens();
    }
    const auto View=EKeys::Gamepad_Special_Left,Y=EKeys::Gamepad_FaceButton_Top,A=EKeys::Gamepad_FaceButton_Bottom;
    Tap(12.12f,EKeys::G);Tap(12.31f,View);Tap(12.49f,A);
    auto Hunt=[&](int K,int Target)
    {
        Check(F.Rituals.Open&&F.Rituals.Row==K&&F.P->RitualTarget==K,TEXT("controller hunt"));
        for(int I=0;I<2;++I)
        {
            Check(F.P->RitualCredit(Target,false,false)==K,TEXT("hunter mark"));
            ++F.P->Wave;
        }
    };
    if(At(12.63f))Hunt(6,9);
    Tap(12.71f,A);
    if(At(12.87f))
    {
        Check(F.P->Spell(6).Focused,TEXT("equip Mossmantle"));
        Snap(TEXT("GardenMoss"));
    }
    Tap(13.01f,View);Tap(13.21f,Y);
    if(At(13.37f))
    {
        Check(F.School==7&&F.Tree&&!F.Rituals.Open,TEXT("Sun Lens tab"));
        Snap(TEXT("GardenSunLens"));
    }
    Tap(13.51f,View);Tap(13.68f,A);
    if(At(13.82f))Hunt(7,17);
    Tap(13.94f,A);
    if(At(14.11f))
    {
        Check(F.P->Spell(7).Focused&&!F.P->Spell(6).Focused,TEXT("equip Daybreak"));
        Snap(TEXT("GardenDaybreak"));
    }
    Tap(14.24f,View);Tap(14.43f,EKeys::G);
    if(At(14.71f))
    {
        Check(!F.Menu&&S.Shots==15,TEXT("gallery complete"));
        F.P->Wave=1;Build(6,0);Build(7,0);
        Set(0,2090,650);Set(1,2010,-595);Set(2,2350,20);
        Check(M.Cast(F,6)&&M.Cast(F,7)&&M.ActiveRoots()==3&&M.Facet[0].IsValid(),TEXT("two concurrent schools"));
        S.OldBlade=M.Facet[0];
        F.Sector();
        Check(!M.PendingHits()&&!M.SunSeconds()&&!M.ActiveRoots()&&!S.OldBlade.IsValid(),TEXT("clear all persistent effects on transition"));
        Finish();
    }
#endif
}
