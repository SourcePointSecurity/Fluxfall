#include "Rootwake.h"
#include "Field.h"
#include "Campaign.h"
#include "HighcourtRules.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#if !UE_BUILD_SHIPPING
#include "Railhead.h"
#include "Rainfront.h"
#include "Wildcoast.h"
#include "Causeway.h"
#include "Longreach.h"
#include "Whitecap.h"
#include "Undertow.h"
#include "Skyvault.h"
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRootwakeTest,"Flux.Wardens.Rootwake",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRootwakeTest::RunTest(const FString& Parameters)
{
    using namespace Rootwake;
    bool Marks=true,Safe=true,Ground=true;
    for(int A=-1;A<=Petals;++A)for(int B=-1;B<=Petals;++B)
    {
        FBuds Pairing;
        const bool Valid=A!=B&&A>=0&&B>=0&&A<Petals&&B<Petals;
        Marks&=Pairing.Begin(A,B)==Valid;
        if(!Valid)continue;
        for(int I:{A,B})
        {
            Marks&=Pairing.Begin(A,B)&&Pairing.Remaining()==2&&!Pairing.Break(I,false);
            Marks&=Pairing.Break(I,true)&&!Pairing.Break(I,true)&&Pairing.Remaining()==1;
            Marks&=Pairing.Break(A+B-I,true)&&Pairing.Complete()&&Pairing.Remaining()==0;
        }
    }
    for(int Phase=0;Phase<3;++Phase)for(int I=0;I<8;++I)
    {
        const auto P=FPattern::Pick(I,Phase);
        Safe&=P.Tell()-Reveal>=1.65f&&P.Count()<=6&&!Window(P.Tell(),P.Tell())&&Window(Lock,P.Tell());
        Safe&=FMath::Abs(P.Impact(true)-P.Impact(false)*.7f)<.01f&&P.Pruned(P.Count()-1,true)==(P.Move!=EMove::Quake);
        for(int L=0;L<P.Count();++L)
        {
            if(P.Move==EMove::Shears)Safe&=FMath::Abs(P.Lateral(L))>=280.;
            if(P.Move==EMove::Roots)Safe&=P.Delay(L)>=1.f&&P.Radius(L)<180.f;
        }
        Safe&=Pair(I,0)!=Pair(I,1);
    }
    for(int Lift=0;Lift<=15;++Lift)for(int H=-8;H<=8;++H)
    {
        const auto Joint=FRotator(Pitch(Lift,H),45.,0).RotateVector({84,0,-35});
        Ground&=FMath::Abs(120.+H+Joint.Z-85.-Lift)<.001;
    }
    TestTrue(TEXT("Either mark first, distinct direct hits, one interrupt"),Marks);
    TestTrue(TEXT("Lock and escape budgets preserved"),Safe&&Gap(800.,0.,800.,300.)&&!Gap(800.,0.,800.,93.));
    TestTrue(TEXT("Guide operating distance"),!GuideRange(50.*50.)&&GuideRange(1200.*1200.)&&!GuideRange(3800.*3800.));
    TestTrue(TEXT("Toe contact and stride"),Ground);
    return Marks&&Safe&&Ground;
}
#endif

void FluxRootwakeTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode||!F.P)return;
    struct FPlot
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UBoxComponent> Wall;
        TWeakObjectPtr<AActor> Body;
        FVector Base=FVector::ZeroVector,Flower=FVector::ZeroVector,From=FVector::ZeroVector;
        float HP=0,WallHP=0,Last=-100,Before=0,Jump=-100,DeadAt=0,Peak=0;
        int Step=0,Shots=0,Ammo=0,First=-1,AtWall=0,Blocked=0;
        bool AimChecked=false,Side=false,Back=false,Return=false,Done=false,Rose=false,Button=false;
    };
    static FPlot T;
    if(Previous<=0||T.Owner.Get()!=&F){T=FPlot{};T.Owner=&F;}
    if(T.Done)return;
    const bool Harvest=FParse::Param(FCommandLine::Get(),TEXT("FluxHarvest"));
    auto Check=[&](bool OK,const TCHAR* What)
    {
        if(OK){UE_LOG(LogTemp,Display,TEXT("Rootwake OK %s"),What);}
        else
        {
            F.TrialFail=true;
            const auto* R=F.Bots.IsEmpty()?nullptr:F.Bots[0].Bloom.Get();
            UE_LOG(LogTemp,Error,TEXT("Rootwake FAILED %s step=%d clock=%.3f position=%s hp=%.2f ammo=%d tells=%d fired=%d marks=%d"),
                What,T.Step,F.Clock,*F.GetActorLocation().ToString(),float(F.HP),F.Ammo,R?R->Tells:-1,R?R->Fired:-1,R?R->Severed:-1);
        }
    };
    auto Exit=[&]()
    {
        T.Done=true;
        if(T.Wall.IsValid())T.Wall->DestroyComponent();
        if(Harvest){UE_LOG(LogTemp,Display,TEXT("Harvest complete %s views=%d"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"),T.Shots-9);}
        else {UE_LOG(LogTemp,Display,TEXT("Rootwake complete %s shots=%d"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"),T.Shots);}
        FPlatformMisc::RequestExit(false);
    };
    const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Shot=[&](int Number,const TCHAR* Name)
    {
        if(T.Shots!=Number)return;
        if(Gallery&&(!Harvest||Number>=9))FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        ++T.Shots;
        UE_LOG(LogTemp,Display,TEXT("Rootwake shot %s"),Name);
    };
    if(F.Clock<.21f)return;
    if(F.Clock>66||F.Dead||F.Practice||F.Proof.Active||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        Check(false,TEXT("requires disposable offscreen campaign and completion before timeout"));
        Exit();return;
    }
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey Key,float Value)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Box=[&](FVector Pos,FVector Extent,ECollisionChannel Channel)
    {
        auto* Shape=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings());
        Shape->SetBoxExtent(Extent);
        Shape->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
        Shape->SetCollisionResponseToChannel(Channel,ECR_Block);
        Shape->SetWorldLocation(Pos);
        Shape->RegisterComponent();
        return Shape;
    };
    auto* P=F.P.Get();
    if(T.Step==0)
    {
        // Keep both deployments for the original first draw. Rehearse the
        // timed duel on a natural base-form draw with enough space. Highcourt
        // layers an independent set of tells and strikes over this moveset.
        constexpr int Limit=6;
        TArray<int,TInlineAllocator<Limit>> Seeds;
        for(int Seed=757;Seed<5000&&Seeds.Num()<Limit;++Seed)
            if(FluxRun::Encounter(Seed,8)==Rootwake::Type&&
               (Seeds.IsEmpty()||!Highcourt::Valid(Highcourt::Identity(Rootwake::Type,Seed,8))))
                Seeds.Add(Seed);
        Check(!Seeds.IsEmpty(),TEXT("wave 8 hunt available"));
        if(F.TrialFail){Exit();return;}
        auto* World=F.GetWorld();
        const FCollisionQueryParams Query(NAME_None,false,&F);
        const FVector Half(1196,1325,300);
        const auto Room=FCollisionShape::MakeBox(Half);
        bool Found=false;
        for(int Attempt=0;Attempt<Seeds.Num()&&!Found;++Attempt)
        {
            const int Witness=Seeds[Attempt];
            F.Seed=P->CampaignSeed=Witness;
            P->Wave=8;P->CacheWave=0;P->CacheMask=0;F.Ready=true;
            auto Live=[&]()
            {
                return P->CampaignSeed==Witness&&F.Seed==Witness&&P->Wave==8&&P->CacheWave==8&&
                    F.LayoutSeed==Witness+8*7919&&F.HasBoss&&F.BossType==Rootwake::Type&&
                    F.Bots.Num()==1&&F.Bots[0].Bloom.IsValid();
            };
            F.Sector();
            const FString District=F.District;
            Check(Live()&&!District.IsEmpty(),TEXT("real campaign first deployment"));
            if(F.TrialFail){Exit();return;}
            P->CacheMask=5;F.Sector();
            Check(Live()&&F.District==District&&P->CacheMask==5,TEXT("real campaign boss selection, spawn and redeploy"));
            Check(F.Anomaly==0&&F.Zones.IsEmpty()&&F.Bolts.IsEmpty(),TEXT("quiet boss start"));
            if(F.TrialFail){Exit();return;}
            const bool Variant=Highcourt::Valid(Highcourt::Identity(Rootwake::Type,Witness,8));
            Check(F.Bots[0].Diadem.IsValid()==Variant,TEXT("campaign boss form survives redeploy"));
            if(F.TrialFail){Exit();return;}
            if(Variant)continue;
            F.Left=1;F.Spawn=999;F.BossPending=false;
            for(auto& Item:F.Supplies)Item.Actor->Destroy();
            F.Supplies.Reset();

            // Nonblocking terrain can divert a jump, change strafe speed
            // or intercept shots. Keep the whole room off its swept area.
            struct FBand{FVector Center,Reach;};
            TArray<FBand,TInlineAllocator<32>> Avoid;
            auto Band=[&](FVector A,FVector B,double Radius)
            {
                Avoid.Add(FBand{(A+B)*.5,(A-B).GetAbs()*.5+Half+FVector(Radius+54.)});
            };
            if(const auto* Rail=FluxRailhead(World))
            {
                const auto& Track=Rail->Plan.Track;
                Band(Track.At(-Railhead::HalfTrack,0.),Track.At(Railhead::HalfTrack,0.),Railhead::HalfStrip);
            }
            if(const auto* Wind=FluxWind(World))for(const auto& Lane:Wind->Plan.Lanes)
                Band(Lane.At(-Longreach::Width,0.),Lane.At(4100.,0.),245.);
            if(const auto* Ice=FluxWinter(World))for(const auto& Lane:Ice->Gear.Plan.Lanes)
                Band(Lane.At(0.,0.),Lane.At(Whitecap::Length,0.),Whitecap::Half);
            if(const auto* Tide=FluxTides(World))for(const auto& Lane:Tide->Plan.Runs)
            {
                const double Span=Lane.Half>=1200.?FMath::Max(2925.,Lane.Half):Lane.Half;
                Band(Lane.At(-Span,0.),Lane.At(Span,0.),Undertow::Spread);
            }
            if(const auto* Sky=FluxSkyvault(World))
                Band(Sky->Plan.Axis.At(-Sky->Plan.Reach,0.),Sky->Plan.Axis.At(Sky->Plan.Reach,0.),Skyvault::Trigger);
            if(const auto* Rain=Rainfront::Find(World);Rain&&Rain->Sites.Ready())
                for(const auto& Lake:Rain->Sites.Lake)Band(Lake,Lake,975.);
            if(const auto* Coast=Wildcoast::Find(World);Coast&&Coast->SitesPlan.Active())
                for(const auto& Well:Coast->SitesPlan.Wells)Band(Well,Well,975.);
            if(const auto* Bells=Causeway::Find(World);Bells&&Bells->Sites.Active())
                for(const auto& Bell:Bells->Sites.Bells)Band(Bell,Bell,975.);
            for(int I=0;I<F.Slip.Layout.Count;++I)
            {
                const auto& RunUp=F.Slip.Layout.Points[I].RunUp;
                const FVector At(RunUp.X,RunUp.Y,RunUp.Z);
                Band(At,At,360.);
            }
            int Tried=0,NavBlocked=0,Traffic=0,Physical=0,Spacing=0;
            auto Runway=[&](FVector Start)
            {
                ++Tried;
                const auto Center=Start+FVector(687,0,308);
                for(const auto& Stop:Avoid)
                {
                    const auto Delta=(Center-Stop.Center).GetAbs();
                    if(Delta.X<=Stop.Reach.X&&Delta.Y<=Stop.Reach.Y){++Traffic;return false;}
                }
                for(int X:{0,600,1200})for(int Y:{-520,0,520})
                {
                    const auto At=Start+FVector(X,Y,0);
                    if(!F.Nav.Walkable(At)||FMath::Abs(F.Nav.OnFloor(At).Z)>1.){++NavBlocked;return false;}
                }
                // Both elemental pauses give the boss time to strafe.
                // Keep the fitted whip radius clear beyond that path.
                for(const auto Channel:{ECC_Pawn,ECC_Visibility})
                    if(World->OverlapBlockingTestByChannel(Center,FQuat::Identity,Channel,Room,Query))
                    {++Physical;return false;}
                T.Base=Start;return true;
            };
            Found=Runway(FVector::ZeroVector);
            // Preserve the 512 cm scan order, then fill only its gaps.
            // At most 14,400 starts on the original map and 3,600 per retry.
            for(int Grid=512;!Found&&Grid>=(Attempt?256:128);Grid/=2)
            {
                Spacing=Grid;
                for(int Y=-7680;!Found&&Y<7680;Y+=Grid)for(int X=-7680;!Found&&X<7680;X+=Grid)
                {
                    if((X==0&&Y==0)||(Grid<512&&X%(2*Grid)==0&&Y%(2*Grid)==0))continue;
                    Found=Runway(FVector(X,Y,0));
                }
            }
            UE_LOG(LogTemp,Display,TEXT("Rootwake runway draw=%d/%d campaign=%d layout=%d district=%s grid=%d tried=%d terrain=%d nav=%d blocked=%d found=%d base=%s"),
                Attempt+1,Seeds.Num(),Witness,F.LayoutSeed,*District,Spacing,Tried,Traffic,NavBlocked,Physical,int(Found),*T.Base.ToString());
        }
        Check(Found&&!F.Bots[0].Diadem,TEXT("physical runway clear"));
        if(!Found){Exit();return;}
        P->Owned.AddUnique(0);P->GunXP[0]=0;P->Rolls[0]=FFluxRoll{};P->Equip(0);F.Equip();
        F.Swap=F.Kick=0;T.HP=F.HP;T.Ammo=F.Ammo;
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(T.Base+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        auto& Boss=F.Bots[0];
        Boss.Turn=180;Boss.Prev=Boss.Pos=T.Base+FVector(1210,0,0);
        F.Anim(Boss,1.f/60.f,0);
        const auto& Rig=*Boss.Bloom;
        Check(Rig.Pieces==21&&Rig.Triangles>=18000&&Rig.Triangles<=29999&&Rig.Sections<=110,
              TEXT("21 rendered pieces under budget"));
        bool Loaded=true;
        for(const auto& Signal:Rig.Light)Loaded&=Signal.IsValid();
        Check(Loaded,TEXT("six individual pod, two whip and iris materials"));
        T.Body=Boss.Actor;T.Step=1;
    }
    F.SavePending=false;F.ToastTime=0;
    if(T.Step==11)
    {
        if(F.Clock>T.DeadAt+.29f)Shot(10,TEXT("WakeCollapse"));
        if(F.Clock>T.DeadAt+.91f)Shot(11,TEXT("WakeShed"));
        if(F.Clock>T.DeadAt+Rootwake::Collapse+.25f)
        {
            Check(!T.Body.IsValid()&&F.Wrecks.IsEmpty()&&T.Shots==12,TEXT("actor released after exit and twelve views"));
            Exit();
        }
        return;
    }
    if(F.Bots.Num()!=1||!F.Bots[0].Bloom.IsValid())
    {
        Check(false,TEXT("one isolated live boss"));Exit();return;
    }
    auto& B=F.Bots[0];
    auto& R=*B.Bloom;
    const FVector Here=F.GetActorLocation();
    const double Side=Here.Y-T.Base.Y;
    const double X=Here.X-T.Base.X;
    const float Elapsed=B.WindMax-B.Wind;
    float Right=0,Forward=0,Trigger=0,Zoom=0;
    auto Target=B.At(207);
    const bool Active=Rootwake::Active(B);
    auto Shoot=[&](bool Allow)
    {
        if(Allow&&F.Clock-T.Last>.33f)T.Last=F.Clock;
        if(F.Clock-T.Last<.062f)Trigger=1;
    };
    auto Probe=[&](FVector Point,bool Pull)
    {
        FRotator View=(Point-F.Eye->GetComponentLocation()).Rotation();
        View.Yaw+=.68;
        const double Prior=View.Yaw;
        F.PadFeel.Assist(F,View,1.f/60.f,true);
        return Pull?(F.PadFeel.Assisted&&View.Yaw<Prior):(!F.PadFeel.Assisted&&View.Yaw==Prior);
    };
    if(!T.AimChecked&&T.Step==1&&Active&&Elapsed>.4f)
    {
        T.AimChecked=true;
        auto& Pad=F.PadFeel;
        const auto Saved=Pad;
        const float OldAim=F.Aim,OldTune=F.Tune[5];
        F.Aim=1.f;F.Tune[5]=1.f;
        Pad.BlockLeft=Pad.BlockMove=Pad.BlockLook=false;
        Pad.MoveRaw={0.,.72};Pad.LookRaw={};
        Pad.Config.V[FluxPad::Mode]=1;
        Pad.Config.V[FluxPad::AssistGain]=1;
        int Tested=0;
        for(int I=0;I<Rootwake::Petals;++I)
            if(R.Buds.Target(I)&&Probe(Rootwake::Bud(B,I),true))++Tested;
        const auto Spot=Rootwake::Aim(B);
        bool Clear=Tested==2;
        Pad.Config.V[FluxPad::AssistGain]=0;Clear&=Probe(Spot,false);
        Pad.Config.V[FluxPad::AssistGain]=1;
        F.Tune[5]=0;Clear&=Probe(Spot,false);F.Tune[5]=1;
        Pad.MoveRaw={};Clear&=Probe(Spot,false);
        Pad.Config.V[FluxPad::Mode]=0;
        Clear&=Probe(Spot,true);
        Pad.BlockLeft=true;Clear&=Probe(Spot,false);Pad.BlockLeft=false;
        auto* Cover=Box((Spot+Here)*.5,FVector(10,637,365),ECC_Visibility);
        Clear&=Probe(Spot,false);Cover->DestroyComponent();
        Pad=Saved;F.Aim=OldAim;F.Tune[5]=OldTune;
        Check(Clear,TEXT("both reticle choices, radial and classic preference, disabled pull, modal block and cover"));
    }
    if(T.Step==1)
    {
        if(R.Age>.63f)Shot(0,TEXT("WakeRise"));
        if(R.Tells==1&&Active&&Elapsed>.55f)Shot(1,TEXT("WakeNectar"));
        if(R.Tells==1&&R.Locked)
        {
            if(Side>=265.)T.Side=true;
            if(!T.Side)Right=1;
        }
        if(R.Fired==1)
        {
            Check(R.Seeds==3&&F.Bolts.Num()==3&&Side>205.&&FMath::Abs(R.Goal.Y-T.Base.Y)<25.,
                TEXT("left stick dodges frozen three-seed attack"));
            T.Step=2;
        }
    }
    if(T.Step==2)
    {
        if(R.Fired==1&&B.Strike<.14f)Shot(2,TEXT("WakeStrafe"));
        if(R.Fired==2)
        {
            Check(R.Roots==3&&F.Zones.Num()==3&&F.HP==T.HP,TEXT("first volley unharmed, root ground markers armed"));
            Shot(3,TEXT("WakeRoot"));
            T.Step=3;
        }
    }
    if(T.Step==3)
    {
        if(X<-239.)T.Back=true;
        if(!T.Back)Forward=-1;
        if(R.Tells==3&&R.Locked)Shot(4,TEXT("WakeShears"));
        if(R.Fired==3)
        {
            Check(T.Back&&F.Zones.IsEmpty()&&F.HP==T.HP&&R.Seeds==7&&R.Blocked==0,
                TEXT("stick retreat clears all roots, four shears fired with gap"));
            T.Step=4;
        }
    }
    if(T.Step==4)
    {
        if(R.Fired==4&&R.Shock==1)
        {
            if(!F.Zones.IsEmpty())
            {
                const auto& Wave=F.Zones[0];
                const float Radius=100.f+FMath::Max(0.f,2.6f-Wave.Life)*1000.f;
                const double Distance=FVector::Dist2D(Here,Wave.Pos)-Radius;
                if(!T.Rose&&Distance<345.)
                {
                    Check(Wave.Wave&&Distance>173.&&F.HP==T.HP,TEXT("held centre between both shears, ring approaching"));
                    T.Jump=F.Clock;T.Rose=true;
                }
                T.Peak=FMath::Max(T.Peak,float(Here.Z-T.Base.Z));
                if(T.Rose&&Distance<155.)Shot(5,TEXT("WakeCrest"));
                if(Wave.Spent&&Distance<-112.)
                {
                    Check(T.Peak>170&&F.HP==T.HP&&R.Warned&&!F.Slip.Riding(),TEXT("controller jump over real damage front"));
                    T.Step=5;
                }
            }
        }
    }
    if(T.Step==5)
    {
        if(R.Tells==5)
        {
            Zoom=1;
            Target=Rootwake::Aim(B);
            if(Active&&!R.Severed&&Elapsed>.61f)
            {
                Shoot(true);
                // Force a single contact test on this root cast.
                if(T.First<0)for(int I=0;I<Rootwake::Petals;++I)if(R.Buds.Target(I)){T.First=I;break;}
            }
            if(R.Severed==1&&!R.Pairs&&B.Wind>.05f)
            {
                Check(T.First>=0&&!R.Buds.Target(T.First)&&R.Buds.Remaining()==1&&
                    !Rootwake::Sample(B,Rootwake::PodFirst+T.First).Critical,
                    TEXT("actual shot disables one matching diamond"));
                T.Step=6;
            }
        }
    }
    if(T.Step==6&&R.Fired==5)
    {
        Check(R.Roots==5&&F.Zones.Num()==2&&F.Zones[0].Power<11.f&&R.Pairs==0,
              TEXT("one mark prunes final lane and reduces power by thirty percent"));
        Shot(6,TEXT("WakeFray"));
        T.Step=7;
    }
    if(T.Step==7)
    {
        if(X>-81.)T.Return=true;
        if(!T.Return)Forward=1;
        if(R.Tells==6&&Active)
        {
            Zoom=1;
            Target=Rootwake::Aim(B);
            if(R.Severed==2)Shot(7,TEXT("WakeCut"));
            if(Elapsed>.49f)Shoot(true);
        }
        if(R.Pairs==1)
        {
            Check(T.Return&&F.HP==T.HP&&R.Severed==3&&R.Fired==5&&R.Tells==6&&F.Ammo<=T.Ammo-3&&
                B.Stun>1.f&&B.Exposure>2.4f&&!Active,TEXT("two controller hits cancel a full cast and stun the plant"));
            T.Step=8;
            T.Before=B.HP;
            if(Harvest)
            {
                // The harvest route branches before aiming for the opened eye.
                T.Shots=9;
                T.From=Here;T.Last=F.Clock;
                double Best=1.e6;
                for(auto& Flower:R.Rain.Sites)
                {
                    double Dist=FVector::Dist2D(Flower.Base,Here);
                    if(Dist<Best){T.Flower=Flower.Base;Best=Dist;}
                }
                Check(Best>261.&&Best<1090.,TEXT("reachable flower and initial movement distance"));
                UE_LOG(LogTemp,Display,TEXT("Harvest starts %.0f cm away"),Best);
                F.Magic.Mana=T.Before=F.Magic.MaxMana*.19f;
                T.Step=20;
            }
        }
    }
    if(T.Step==20)
    {
        Zoom=0;Trigger=0;
        const float Since=F.Clock-T.Last;
        Target=T.Flower+FVector(0,0,28);
        if(Since>.27f)Shot(9,TEXT("HarvestReach"));
        if(Since>.37f&&R.Rain.Spent==0)Forward=1;
        if(Since>.37f&&R.Rain.Spent==0&&FVector::Dist2D(Here,T.Flower)<327.)Shot(10,TEXT("HarvestGate"));
        if(R.Rain.Spent>0)
        {
            T.Step=21;T.DeadAt=F.Clock;
            Check(T.Shots==11&&B.Exposure>0&&FVector::Dist2D(Here,T.From)>100.&&
                FVector::Dist2D(Here,T.Flower)<=Rootwake::FRainfall::Reach+26.&&
                R.Rain.Spent==1&&R.Rain.Grant==15.f&&F.Magic.Mana>=T.Before+14.9f&&
                !R.Rain.Open(B),TEXT("continuous left stick harvest gets full grant"));
        }
        else if(Since>2.49f)Check(false,TEXT("reach before iris closes"));
    }
    if(T.Step==21)
    {
        Target=T.Flower+FVector(0,0,36);
        if(F.Clock-T.DeadAt>.10f)Shot(11,TEXT("HarvestClaim"));
        if(F.Clock-T.DeadAt>.37f&&!FScreenshotRequest::IsScreenshotRequested())
        {
            Check(R.Rain.Spent==1&&T.Shots==12&&!R.Rain.Open(B),TEXT("bloom consumed after controller release"));
            Exit();return;
        }
    }
    if(T.Step==8)
    {
        Zoom=1;
        Target=Rootwake::Eye(B);
        if(B.Exposure<2.30f)Shot(8,TEXT("WakeEye"));
        if(B.Exposure<2.04f&&T.Before==B.HP)Shoot(true);
        if(B.HP<T.Before)
        {
            const auto Old=F.PadFeel;const float OldTune=F.Tune[5];F.Tune[5]=1;
            F.PadFeel.Config.V[FluxPad::Mode]=0;
            F.PadFeel.Config.V[FluxPad::AssistGain]=1;
            const auto Spot=Rootwake::Eye(B);
            const bool Live=Probe(Spot,true);
            R.Alive=false;
            const bool Quiet=Probe(Spot,false)&&!Rootwake::Sample(B,3).Critical&&Rootwake::Hint(B).IsEmpty();
            R.Alive=true;F.PadFeel=Old;F.Tune[5]=OldTune;
            Check(Live&&Quiet,TEXT("open eye guide active, retired eye guide silent"));
            Check(B.Exposure>1.1f&&Rootwake::Sample(B,3).Critical&&F.ConfirmCrit>0,TEXT("opened iris receives direct critical shot"));
            Check(R.Rain.Open(B)&&R.Rain.Sites.Num()>=2,TEXT("visible flowering sites when two marks break"));
            if(R.Rain.Sites.Num()>=2)
            {
                const auto& Patch=R.Rain.Sites[0];
                const FVector Base=Patch.Base;
                Check(Patch.Mesh.IsValid()&&Patch.Lamp.IsValid()&&Patch.Mesh->GetComponentLocation().Equals(Base,.05)&&
                    Patch.Mesh->GetComponentScale().Z>1.,TEXT("world planted bloom and charged lens"));
                const float BeforeMana=F.Magic.Mana;
                F.Magic.Mana=F.Magic.MaxMana;
                F.SetActorLocation(Base+FVector(102,0,98),false,nullptr,ETeleportType::TeleportPhysics);
                Check(R.Rain.Collect(F,B)==0&&R.Rain.Spent==0,TEXT("full mana cannot consume opening"));
                auto* Delay=Box(Base+FVector(51,0,64),FVector(7,66,57),ECC_Visibility);
                F.Magic.Mana=F.Magic.MaxMana-9;
                Check(R.Rain.Collect(F,B)==0&&R.Rain.Spent==0,TEXT("solid cover denies harvest"));
                Delay->DestroyComponent();
                const float Grant=R.Rain.Collect(F,B);
                F.Magic.Mana-=18;
                F.SetActorLocation(R.Rain.Sites[1].Base+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
                Check(Grant==9&&R.Rain.Spent==1&&R.Rain.Collect(F,B)==0&&!R.Rain.Open(B),TEXT("cap mana at maximum and share one charge per pair"));
                F.Magic.Mana=BeforeMana;F.SetActorLocation(Here,false,nullptr,ETeleportType::TeleportPhysics);
            }
            F.Damage(0,FMath::Max(0.f,B.HP-B.Max*.47f));
            Check(B.Enraged&&R.Phase==1&&B.Exposure>1.f,TEXT("phase change preserves exposed iris"));
            T.Step=9;
        }
    }
    if(T.Step==9)
    {
        if(R.Tells==7&&R.Locked&&Active&&!T.Wall.IsValid())
        {
            Check(B.Exposure<=0&&R.Pattern.Phase==1,TEXT("next tell has fresh difficulty after full recovery"));
            // The stationary pilot took the first elemental call before
            // this divider went up. Verify that hit independently, then
            // require the real gun and root wave to do exactly zero damage.
            const auto& Call=F.BossPact.Score;
            const float Expected=16.f*(1.032f+.05f*7);
            Check(!Call.Live&&Call.Tagged&&Call.Placed==1&&Call.Resolved==1&&!Call.Won&&
                FMath::IsNearlyEqual(T.HP-F.HP,Expected,.02f),TEXT("one pact hit before the divider"));
            T.WallHP=F.HP;
            T.Wall=Box((Here+B.Pos)*.5+FVector(0,0,200),FVector(36,1190,566),ECC_Visibility);
            T.Before=B.HP;T.AtWall=F.Ammo;
            T.Last=F.Clock;
        }
        if(T.Wall.IsValid())
        {
            Target=Rootwake::Aim(B);
            if(F.Clock-T.Last<.08f)Trigger=1;
        }
        if(R.Fired==6&&R.Shock==2&&F.Zones.IsEmpty())
        {
            Check(T.Wall.IsValid()&&F.HP==T.WallHP&&R.Severed==3&&F.Ammo<T.AtWall&&B.HP==T.Before,
                TEXT("divider stops gun and emitted root wave"));
            if(T.Wall.IsValid())T.Wall->DestroyComponent();
            T.Wall.Reset();T.Step=10;
        }
    }
    if(T.Step==10)
    {
        if(R.Tells==8&&R.Locked&&Active&&!T.Wall.IsValid())
        {
            T.Wall=Box((Here+B.Pos)*.5+FVector(0,0,200),FVector(36,1190,566),ECC_Visibility);
            T.Blocked=R.Blocked;
        }
        if(R.Fired==7)
        {
            Check(R.Blocked==T.Blocked+5&&R.Seeds==7&&F.Bolts.IsEmpty(),TEXT("cover clips all five projected shears"));
            if(T.Wall.IsValid())T.Wall->DestroyComponent();
            T.Wall.Reset();B.Attack=1.23f;
            auto* Roof=Box(B.Pos+FVector(0,0,336),FVector(445,445,35),ECC_Pawn);
            R.Screened=FVector(1.e8);
            F.Anim(B,0,0);
            Check(B.Scale<.63f&&Rootwake::Eye(B).Z<B.Pos.Z+260.&&Rootwake::Sample(B,3).Radius==58.f*B.Scale,
                  TEXT("physical enemy and hit volumes fit low arch"));
            Roof->DestroyComponent();
            R.Screened=FVector(1.e8);
            F.Damage(0,FMath::Max(0.f,B.HP-B.Max*.23f));
            T.Step=12;
        }
    }
    if(T.Step==12&&R.Tells>=9&&Active)
    {
        if(Elapsed>.53f)Shot(9,TEXT("WakeOvergrow"));
        if(Elapsed>1.01f)
        {
            UE_LOG(LogTemp,Display,TEXT("Rootwake recovery phase=%d pattern=%d health=%.4f scale=%.4f full=%.4f clearance=%.4f base=%s boss=%s"),
                R.Phase,R.Pattern.Phase,B.HP/B.Max,B.Scale,R.Full,R.Room,*T.Base.ToString(),*B.Pos.ToString());
            Check(R.Phase==2&&R.Pattern.Phase==2&&B.Scale>.95f,TEXT("third tempo and full size in open street"));
            const int Kills=P->BossKills;
            F.Damage(0,B.HP*2.1f);
            F.Left=1;F.Spawn=999;
            Check(F.Bots.IsEmpty()&&P->BossKills==Kills+1&&P->LastRewardedBossWave==P->Wave&&
                F.Wrecks.Num()==1&&F.Wrecks[0].Bloom.IsValid()&&!F.Wrecks[0].Bloom->Alive,
                TEXT("one boss reward and articulated defeat"));
            T.Step=11;T.DeadAt=F.Clock;
        }
    }
    const bool Press=F.Clock-T.Jump<.11f;
    if(Press!=T.Button)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_FaceButton_Bottom,
            Press?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        T.Button=Press;
    }
    PC->SetControlRotation((Target-F.Eye->GetComponentLocation()).Rotation());
    Axis(EKeys::Gamepad_LeftX,Right);Axis(EKeys::Gamepad_LeftY,Forward);
    Axis(EKeys::Gamepad_LeftTriggerAxis,Zoom);Axis(EKeys::Gamepad_RightTriggerAxis,Trigger);
    if(F.TrialFail)Exit();
#endif
}
