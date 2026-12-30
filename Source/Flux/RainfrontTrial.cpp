#include "Rainfront.h"
#include "RainfrontPlans.h"
#include "Field.h"
#include "PolarGallery.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRainDeck,"Flux.Arena.Rainfront",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRainDeck::RunTest(const FString&)
{
    using namespace Rainfront;
    for(uint32 Seed=0;Seed<128;++Seed)for(int Pass=0;Pass<4;++Pass){
        bool Seen[Count]{};
        int Earlier=Pass*First,Waterways=0;
        for(int At=0;At<Count;++At){
            const int Wave=Pass*Count+At+1;
            const auto Key=uint32(Seed*2753189u)+uint32(Wave)*7919u;
            const int Id=Card(Key,Wave);
            if(Id<0||Id>=Count||Seen[Id])return TestTrue(TEXT("Duplicate map before the end of the circuit"),false);
            Seen[Id]=true;
            if(Id>=First){
                if(!Valid(Id-First)||!Atlas[Id-First].Name[0])return TestTrue(TEXT("Missing itinerary"),false);
                ++Waterways;
            }else{
                ++Earlier;
                if(Id!=Causeway::Card(Seed*2753189u+uint32(Earlier)*7919u,Earlier))
                    return TestTrue(TEXT("Prior draws left their original order"),false);
            }
        }
        if(Waterways!=Extra)return TestTrue(TEXT("Census"),false);
    }
    return TestTrue(TEXT("Every itinerary keeps its original draw order"),true);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRainReact,"Flux.Combat.WetReactions",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRainReact::RunTest(const FString&)
{
    using namespace Rainfront;
    for(int M=0;M<32;++M){
        auto Hit=React(M&1?5.f:4.f,M&2?4.01f:4.f,M&4?5.f:4.f,M&8?5.f:4.f,M&16?.1f:0.f,4.f);
        if(Hit!=((M&3)!=1?Waiting:M&4?Arc:M&8?Rainfront::Freeze:M&16?Steam:Waiting))
            return TestTrue(TEXT("Availability, contact or expiry"),false);
    }
    for(int I=0;I<Extra;++I)for(int K=0;K<Pools;++K){
        int Beats=0;
        for(int Frame=0;Frame<600;++Frame){
            auto Wave=Tide(I,K,Frame/60.);
            if(Wave.Rise<0||Wave.Rise>1.00001||Wave.Time<0||Wave.Time>=10)return false;
            Beats+=int(Wave.Crest);
        }
        if(Beats<101||Beats>202)return TestTrue(TEXT("Missing pulse"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxRainfrontTrial(AField& F,float Previous)
{
    namespace R=Rainfront;
    struct FWitness {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UProceduralMeshComponent> Gone;
        FRotator Rest;
        FVector Start;
        FString District;
        int N=0,Phase=0,Frame=0,Checks=0,Images=0,Entries=0,Procs=0,Old=0,Retries=0,Motion=0,Blocked=0;
        bool Finished=false;
    };
    static FWitness Run;
    if(Previous<=0||Run.Owner.Get()!=&F){Run={};Run.Owner=&F;}
    if(Run.Finished)return;
    const auto* Args=FCommandLine::Get();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* World=F.GetWorld();
    const bool Plain=FParse::Param(Args,TEXT("PlainRainfront"));
    const bool Photos=FParse::Param(Args,TEXT("FluxShots"));
    const int N=Run.N;
    auto End=[&](bool Pass){
        F.TrialFail|=!Pass;Run.Finished=true;
        UE_LOG(LogTemp,Display,TEXT("Rainfront complete %s biomes=%d entries=%d reactions=%d blocked=%d old=%d retries=%d motion=%d shaded=%d views=%d checks=%d writes=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Run.N,Run.Entries,Run.Procs,Run.Blocked,Run.Old,Run.Retries,Run.Motion,
            int(!Plain),Run.Images,Run.Checks,F.P?int(F.P->SaveRevision()):-1);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool OK,const TCHAR* Note){
        ++Run.Checks;
        if(!OK){
            UE_LOG(LogTemp,Error,TEXT("Rainfront FAIL %s zone=%d phase=%d frame=%d t=%.2f type=%s"),
                Note,N,Run.Phase,Run.Frame,F.Clock,*F.District);
            End(false);
        }
        return OK;
    };
    if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&World&&PC&&F.P&&
        F.P->GetOuter()==GetTransientPackage()&&!F.SaveFail&&!F.P->SaveRevision()&&!F.TrialFail&&
        FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
        F.Clock<180.f,TEXT("isolated controller session")))return;
    if(F.Clock<.21f||(Photos&&FScreenshotRequest::IsScreenshotRequested()))return;
    auto& P=*F.P;
    if(N==10){
        End(Run.Entries==10&&Run.Procs==30&&Run.Blocked==10&&Run.Old==10&&Run.Retries==10&&
            Run.Motion==40&&Run.Images==20&&P.SaveRevision()==0);
        return;
    }
    auto Freeze=[&]{
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
        F.Opening.Active=false;F.Left=99;F.Spawn=999;F.HasBoss=F.BossPending=false;F.Anomaly=0;
        F.Shield=F.Evade=F.ToastTime=F.Bind=F.Fire=F.Reload=F.Swap=F.Hurt=0;F.HP=P.MaxHP();F.SinceHit=6;
        F.GetCharacterMovement()->StopMovementImmediately();
    };
    const int Id=N==7?157:N*10+N;
    auto Shot=[&](const TCHAR* What){
        ++Run.Images;
        if(Photos)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Rain%02d_%s.png"),N,What),false,false);
    };
    if(Run.Phase==0){
        F.Menu=F.Chart=false;F.Ready=true;P.JourneyId=0;
        P.PetSlot=0;P.Level=24;P.CampaignSeed=F.Seed=757;
        P.Wave=PolarGallery::Sector(F.Seed,R::First+Id);
        if(!Check(P.Wave>0,TEXT("playable draw outside a court")))return;
        PolarGallery::Restore192(P);P.CacheMask=5;F.Sector();Freeze();
        const auto Name=FluxDistrictName(F.LayoutSeed,false,false,false,false,false,false,false,P.Wave);
        if(!Check(F.District==Name&&P.CacheMask==5&&P.RainfrontWave==0&&!R::Find(World),TEXT("old regional map and looted caches")))return;
        ++Run.Old;Run.Phase=1;return;
    }
    if(Run.Phase==1){
        P.CacheWave=0;F.Sector();Freeze();
        if(!Check(F.District==ANSI_TO_TCHAR(R::Atlas[Id].Name)&&F.BiomeLabel==ANSI_TO_TCHAR(R::Regions[N])&&
            P.RainfrontWave==P.Wave&&R::Find(World),TEXT("new district draw, label and stamp")))return;
        Run.District=F.District;Run.Gone=R::Find(World)->Face[0];Run.Phase=2;return;
    }
    if(Run.Phase==2){
        P.CacheMask=5;F.Sector();Freeze();
        if(!Check(P.CacheMask==5&&F.District==Run.District&&R::Find(World)&&P.RainfrontWave==P.Wave&&
            Run.Gone.Get()!=R::Find(World)->Face[0].Get(),TEXT("preserved draw and retired art on retry")))return;
        ++Run.Retries;Run.Phase=3;return;
    }
    auto* Stage=R::Find(World);
    if(Stage&&Run.Phase==3)
        UE_LOG(LogTemp,Display,TEXT("Rainfront form id=%d plan=%d ready=%d art=%d shaded=%d"),Id,Stage->Sites.Id,int(Stage->Sites.Ready()),Stage->Art,int(Stage->Special));
    if(!Check(Stage&&Stage->Sites.Id==Id&&Stage->Sites.Ready()&&Stage->Art==14&&Stage->Special!=Plain,
        TEXT("all 14 rig, channel and trim components")))return;
    const auto& Site=Stage->Sites;
    if(Run.Phase==3){
        if(!N&&!Plain){
            auto* T=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Finish/T_Whitewater.T_Whitewater"));
            if(!Check(T&&T->GetSizeX()==4096&&T->GetSizeY()==4096&&!T->SRGB&&T->CompressionSettings==TC_BC7,
                TEXT("4K linear source and BC7")))return;
        }
        F.Nav.Update(FVector::ZeroVector);
        for(int Q=0;Q<4;++Q){
            auto* Glass=Stage->Face[Q].Get();
            if(!Check(Glass&&Stage->Lens[Q].IsValid()&&Glass->GetNumSections()==1&&
                Glass->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&Stage->Hand[Q].IsValid()&&
                Stage->Rotor[Q].IsValid()&&F.Nav.Walkable(Site.Lake[Q])&&F.Nav.Connected(Site.Lake[Q]),
                TEXT("navigable basin and rotating assembly")))return;
            if(!Plain){
                const auto Path=Stage->Lens[Q]->GetMaterial()->GetName();
                if(!Check(Path==(Site.Flow()==R::Water?TEXT("M_Whitewater"):TEXT("M_RainGlass")),
                    TEXT("expected surface")))return;
            }
            const auto Post=Site.Plinth[Q];
            if(!Check(World->LineTraceTestByChannel(Post+FVector(-496,0,114),Post+FVector(496,0,114),ECC_Visibility,
                FCollisionQueryParams(NAME_None,false,&F)),TEXT("physical plinth cover")))return;
        }
        Run.Rest=Stage->Rotor[0]->GetRelativeRotation();
        const auto Center=Site.Lake[0];
        const auto View=Site.Plinth[0];
        const auto Forward=(Center-View).GetSafeNormal2D();
        Run.Start=View+Forward*951.;
        Run.Start.Z=650.;
        F.GetCharacterMovement()->DisableMovement();
        F.SetActorLocation(Run.Start,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((View+FVector(0,0,1104)-Run.Start).Rotation());
        F.Eye->SetFieldOfView(90);
        Run.Frame=0;Run.Phase=4;return;
    }
    ++Run.Frame;
    if(Run.Phase==4){
        if(Run.Frame==33){
            if(!Check(!Stage->Rotor[0]->GetRelativeRotation().Equals(Run.Rest,3.),
                TEXT("independent rotor motion")))return;
            for(int Q=0;Q<R::Pools;++Q){
                const auto L=Stage->Hand[Q]->GetComponentLocation();
                if(!Check(L.Z>3.&&L.Z<13.&&Stage->Rotor[Q]->GetComponentLocation().Z>1290.,
                    TEXT("needle and rotor mounts")))return;
                ++Run.Motion;
            }
            Shot(TEXT("Skyline"));return;
        }
        if(Run.Frame<37)return;
        const FVector Spot=Site.Lake[0];
        F.SetActorLocation(Spot+FVector(520,0,182),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(-21.,180.,0.));
        Run.Frame=0;Run.Phase=5;return;
    }
    if(Run.Phase==5){
        if(Run.Frame==10){
            F.ImpactFX(Site.Lake[0],FVector::UpVector,1);
            if(!Check(Stage->NextShot>Stage->Time,TEXT("weapon contact produces water movement")))return;
        }
        if(Run.Frame==14){Shot(TEXT("Channel"));return;}
        if(Run.Frame<18)return;
        const double Period=8.5+.5*(Id%4);
        Stage->Time=Period-.29*(Id%7)+.19;Stage->Next=0;
        Stage->Advance(World,0);
        F.SetActorLocation(Site.Lake[0]+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        F.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        Stage->PlayerStep[0]=-1;
        const int Earlier=Stage->Entered;
        F.DashCD=4;F.HeroCD=6;F.Shield=0;F.Magic.Mana=0;F.Magic.MaxMana=90;
        Stage->Touch(F);Stage->Touch(F);
        if(!Check(Stage->Entered==Earlier+1&&(
           Site.Flow()==R::Water?F.Magic.Mana==18:
           Site.Flow()==R::Gale?F.DashCD==0:
           Site.Flow()==R::Cold?F.Shield>0:
           F.HeroCD>4.4f&&F.HeroCD<4.5f),TEXT("one matching benefit per flow window")))return;
        ++Run.Entries;
        F.GetCharacterMovement()->DisableMovement();
        F.SetActorLocation(Site.Lake[0]+FVector(0,0,345),false,nullptr,ETeleportType::TeleportPhysics);
        Stage->PlayerStep[0]=-1;Stage->Touch(F);
        if(!Check(Stage->Entered==Earlier+1,TEXT("no activation in air")))return;
        for(int J=0;J<4;++J)F.AddBot(1);
        if(!Check(F.Bots.Num()==4,TEXT("four live contacts")))return;
        // Use the real encounter damage path. No animation fixtures own HP.
        for(int J=0;J<4;++J){
            auto& B=F.Bots[J];B.Pos=B.Prev=Site.Lake[0]+FVector((J-1.5)*182.,59.*(J%2),0.);
            B.Actor->SetActorLocation(B.At(85));B.Stun=0;B.Attack=900;
            B.HP=B.Max=50000;B.Variant=0;B.WaterLock=B.WellUntil=0;
        }
        Stage->Touch(F);
        const auto& A=F.Bots[0];
        if(!Check(Stage->Primes>=4&&(Site.Flow()==R::Water?A.SoakedUntil>F.Age:
            Site.Flow()==R::Cold?A.ChilledUntil>F.Age:Site.Flow()==R::Gale?A.Stun>0:A.Burn>0),
            TEXT("hostile environmental contact")))return;
        for(int K=1;K<=3;++K){
            auto& B=F.Bots[0];
            for(auto& Other:F.Bots){
                Other.Burn=Other.WaterLock=Other.ArcUntil=Other.ChilledUntil=Other.SoakedUntil=0;
                Other.WaterReply=0;
            }
            B.SoakedUntil=F.Age+4;
            if(K==R::Arc)B.ArcUntil=F.Age+1;
            if(K==R::Steam)B.Burn=1;
            if(K==R::Freeze)B.ChilledUntil=F.Age+3;
            const float HP=B.HP,Adjacent=F.Bots[1].HP;
            F.WaterLinks.Time=0;F.WaterLinks.Step(F);
            if(!Check(B.HP<HP&&B.WaterReply==K&&B.WaterLock>F.Age&&B.SoakedUntil==0&&
                (K==R::Freeze?B.Stun>.9f&&F.Bots[1].HP==Adjacent:F.Bots[1].HP<Adjacent),
                TEXT("conduct, freeze and steam reactions")))return;
            const auto Current=B.HP;
            B.SoakedUntil=F.Age+2;F.WaterLinks.Time=0;F.WaterLinks.Step(F);
            if(!Check(Current==B.HP,TEXT("reaction lockout")))return;
            ++Run.Procs;
        }
        // Fire across the actual plinth. An enemy with a clean trace
        // conducts above, the same target on the far side must not.
        for(int J=0;J<4;++J){
            auto& B=F.Bots[J];B.Burn=B.SoakedUntil=B.ArcUntil=B.ChilledUntil=B.WaterLock=0;
            B.Pos=B.Prev=Site.Plinth[0]+FVector(J==0?-414.:414.,J*9.,0.);
            B.Actor->SetActorLocation(B.At(85));
        }
        auto& B=F.Bots[0];
        const float Before=F.Bots[1].HP;
        B.ArcUntil=B.SoakedUntil=F.Age+1;F.WaterLinks.Time=0;F.WaterLinks.Step(F);
        if(!Check(B.WaterReply==R::Arc&&F.Bots[1].HP==Before,TEXT("cover stops the arc")))return;
        ++Run.Blocked;
        F.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        ++Run.N;Run.Phase=Run.Frame=0;return;
    }
}
#endif
