#include "SurfContact.h"
#if !UE_BUILD_SHIPPING
#include "Breakshore.h"
#include "Saltwater.h"
#include "Field.h"
#include "PolarGallery.h"
#include "Engine/World.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace Breakshore
{
bool CheckSea(const FStage& Stage);
void SprayTrial(AField& F,float Previous)
{
    struct FStudy
    {
        TWeakObjectPtr<AField> Owner;
        int Course=0,Frame=0,Breath=0,Checks=0,Shots=0,Stops=0,Pairs=0,Seats=0,Control=0,Base=0;
        bool Done=false;
    };
    static FStudy Run;
    if(Previous<=0||Run.Owner.Get()!=&F){Run={};Run.Owner=&F;}
    if(Run.Done)return;
    auto* World=F.GetWorld();
    auto* PC=Cast<APlayerController>(F.GetController());
    const auto* Args=FCommandLine::Get();
    const bool Pictures=FParse::Param(Args,TEXT("FluxShots"));
    const bool Plain=FParse::Param(Args,TEXT("ClassicSpray"));
    auto Finish=[&](bool Pass){
        F.TrialFail|=!Pass;Run.Done=true;
        UE_LOG(LogTemp,Display,TEXT("SurfTrial complete %s classic=%d coasts=%d tests=%d channels=%d blocked=%d combos=%d bullets=%d photos=%d writes=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),int(Plain),Run.Course,Run.Checks,Run.Seats,Run.Stops,Run.Pairs,Run.Control,
            Run.Shots,F.P?int(F.P->SaveRevision()):-1);
        FPlatformMisc::RequestExit(false);
    };
    auto Guard=[&](bool Good,const TCHAR* Reason){
        ++Run.Checks;
        if(Good)return true;
        UE_LOG(LogTemp,Error,TEXT("SurfTrial FAIL %s coast=%d frame=%d t=%.4f"),Reason,Run.Course,Run.Frame,F.Clock);
        Finish(false);return false;
    };
    if(!Guard(PC&&World&&F.GetCharacterMovement()&&F.P&&F.Eye&&F.TrialMode&&F.Test&&!F.Automation&&!F.Practice&&
       !F.Proof.Active&&!F.Story&&!F.TrialFail&&!F.SaveFail&&F.P->GetOuter()==GetTransientPackage()&&
       !F.P->SaveRevision()&&F.Clock<160.f&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
       FParse::Param(Args,TEXT("NoGamepad")),TEXT("disposable test only")))return;
    if(F.Clock<.22f||(Pictures&&FScreenshotRequest::IsScreenshotRequested()))return;
    const int SitesUnderTest=Plain?3:30;
    if(Run.Course==SitesUnderTest){
        Finish(Run.Seats>=SitesUnderTest*5&&Run.Stops==(Plain?0:SitesUnderTest)&&Run.Pairs==(Plain?0:SitesUnderTest)&&
            Run.Control==SitesUnderTest&&Run.Shots==(Pictures?(Plain?9:12):0));
        return;
    }
    const int Kind=Run.Course%3+1;
    const int Index=Run.Course/3;
    const int District=ShoreCard(Kind,Index);
    auto& P=*F.P;
    auto Cleanup=[&](){
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
        F.Opening.Active=F.HasBoss=F.BossPending=false;F.Left=90;F.Spawn=999;F.Anomaly=0;
        F.HP=P.MaxHP();F.SinceHit=6;F.Evade=F.Hurt=F.ToastTime=F.Turbo=F.Bind=0;
        F.GetCharacterMovement()->StopMovementImmediately();
    };
    if(!Run.Frame){
        F.Menu=F.Chart=false;F.Ready=true;P.JourneyId=0;P.PetSlot=0;P.Level=34;P.Equip(0);
        P.CampaignSeed=F.Seed=757;
        P.Wave=PolarGallery::Sector(F.Seed,District);P.CacheWave=0;
        if(!Guard(P.Wave>0,TEXT("coast dealt on a regular wave")))return;
        F.Sector();Cleanup();
        F.Tune[6]=Index==1?0.f:1.f;
    }
    auto* Stage=Find(World);
    if(!Guard(Stage&&Stage->Sites.District==District&&Stage->Ocean.IsValid(),TEXT("ocean on correct site")))return;
    const auto& Sites=Stage->Sites.Channels;
    const int Seat=Sites.IndexOfByPredicate([](const FChannel& At){return At.Origin.Equals(FVector(4000.,0.,0.),1.);});
    if(!Guard(Seat>=0&&Sites.Num()>=5,TEXT("arrival channel")))return;
    const auto& Lane=Sites[Seat];
    const auto At=Lane.At(0.,0.,0.);
    auto Photo=[&](const TCHAR* Action){
        if(!Pictures||Index)return;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Surf%d%s.png"),Kind,Action),false,false);
        ++Run.Shots;
    };
    FSurfView View{};
    if(!Run.Frame){
        if(!Guard(CheckSea(*Stage)&&SampleSurf(*Stage,View)&&!View.Wet&&!View.Primed&&!View.Shots&&!View.Tests,
            TEXT("fresh pool after replacing district")))return;
        Run.Base=View.Vertices;
        for(const auto& L:Sites){
            if(!Guard(!Spray(F,L.Origin,FVector::RightVector)&&!Spray(F,L.At(0,0,105),FVector::UpVector)&&
                !Spray(F,L.Origin,FVector::UpVector,-1.f),TEXT("ignore walls, upper decks and invalid contacts")))return;
            ++Run.Seats;
        }
        F.SetActorLocation(Lane.At(-495.,0.,98.),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((At-F.Eye->GetComponentLocation()).Rotation());
        ++Run.Frame;return;
    }
    if(!Plain&&!Index&&Run.Breath<73){
        const int Step=++Run.Breath;
        if(Step<43)return;
        if(Step<66){
            FVector Aim;
            if(!Guard(ObservePool(*Stage,Seat,Aim),TEXT("find the leader in the living shoal")))return;
            if(Step==43){
                const auto Floor=FVector(Aim.X,Aim.Y,At.Z);
                F.SetActorLocation(Floor-Lane.Forward*236.+FVector(0.,0.,98.),false,nullptr,ETeleportType::TeleportPhysics);
            }
            // Leave a little negative space past the animal so the reticle
            // doesn't cover its eyes. Follow with the real first-person camera.
            PC->SetControlRotation((Aim+Lane.Side*49.-F.Eye->GetComponentLocation()).Rotation());
            if(Step==58)Photo(TEXT("Wild"));
            return;
        }
        if(Step==66)F.SetActorLocation(Lane.At(-495.,0.,98.),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((At-F.Eye->GetComponentLocation()).Rotation());
        return;
    }
    const int Frame=++Run.Frame;
    if(Frame==4){
        F.Ammo=P.Magazine();F.Reload=F.Fire=F.Swap=F.Kick=0.f;
        PC->SetControlRotation((At-F.Eye->GetComponentLocation()).Rotation());
        const int Before=F.Ammo;
        F.Shoot();
        if(!Guard(F.Ammo==Before-1&&SampleSurf(*Stage,View)&&View.Tests==int(!Plain)&&View.Shots==int(!Plain),
            TEXT("real Kestrel round struck the water once")))return;
        ++Run.Control;
    }
    if(Frame==11){
        if(!Guard(SampleSurf(*Stage,View)&&View.Vertices==Run.Base&&((View.Airborne>0)==(!Plain&&Index!=1)),
            TEXT("constant mesh size and motion-aware ballistic spray")))return;
        Photo(TEXT("Crown"));
    }
    if(Frame<26)return;
    if(Frame==26){
        for(int I=0;I<4;++I)F.AddBot(1);
        if(!Guard(F.Bots.Num()==4,TEXT("four ground targets")))return;
        for(int I=0;I<4;++I){
            auto& B=F.Bots[I];
            B.HP=B.Max=100000;B.Stun=4;B.Wind=B.Dash=B.Lift=0;B.Attack=900;
            B.SoakedUntil=B.ArcUntil=B.ChilledUntil=B.Burn=B.WaterLock=0;
            B.Variant=B.WaterReply=0;B.Type=1;
            B.Pos=B.Prev=Lane.At(I==2?419.:I==3?21.:157.,I==0?-114.:I==1?114.:0.,I==3?242.:0.);
            B.Actor->SetActorLocation(B.At(85.f));
        }
        auto* Fixture=World->SpawnActor<AActor>();
        if(!Guard(IsValid(Fixture),TEXT("temporary cover")))return;
        auto* Wall=NewObject<UBoxComponent>(Fixture);
        Fixture->SetRootComponent(Wall);
        Wall->InitBoxExtent(FVector(23.,23.,111.));
        Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
        Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Wall->SetCanEverAffectNavigation(false);
        Wall->SetWorldLocation(Lane.At(78.5,57.,92.));Wall->RegisterComponent();
        auto& Lead=F.Bots[0];
        const bool Visible=F.Calling.Visible(F,At+FVector(0,0,31),Lead.At(56.f),Lead.Actor);
        const bool Hidden=!F.Calling.Visible(F,At+FVector(0,0,31),F.Bots[1].At(56.f),F.Bots[1].Actor);
        const auto HP=Lead.HP;
        for(int I=0;I<24;++I)F.ImpactFX(At,FVector::UpVector,19);
        Fixture->Destroy();
        if(!Guard(Visible&&Hidden&&(Lead.SoakedUntil>F.Age)==!Plain&&!F.Bots[1].SoakedUntil&&
            !F.Bots[2].SoakedUntil&&!F.Bots[3].SoakedUntil&&HP==Lead.HP&&SampleSurf(*Stage,View)&&
            View.Primed==int(!Plain)&&View.Tests==(Plain?0:2)&&View.Shots==(Plain?0:2),
            TEXT("one spray pulse per volley, no raw damage, blocked and distant enemies remain dry")))return;
        if(!Plain){
            ++Run.Stops;
            const int K=1+Run.Course%3;
            if(K==Rainfront::Arc)Lead.ArcUntil=F.Age+2.f;
            if(K==Rainfront::Steam)Lead.Burn=1.f;
            if(K==Rainfront::Freeze)Lead.ChilledUntil=F.Age+3.f;
            F.WaterLinks.Time=0;F.WaterLinks.Step(F);
            if(!Guard(Lead.HP<HP&&Lead.WaterReply==K&&Lead.WaterLock>F.Age&&!Lead.SoakedUntil,
                TEXT("right elemental reaction consumes the mark")))return;
            ++Run.Pairs;
        }
        auto& Long=F.Bots[2];
        Long.WaterLock=Long.SoakedUntil=Long.ArcUntil=0;
        Stage->Advance(.13f);
        Stage->EnterSea(F,true);
        if(!Guard((Long.SoakedUntil>F.Age)==!Plain&&!Lead.SoakedUntil&&!F.Bots[3].SoakedUntil,
            TEXT("ground contact, reaction delay and height exclusion")))return;
        // Remove the suspended height control before showing the exchange.
        F.Bots[3].Actor->Destroy();F.Bots.RemoveAt(3);
    }
    if(Frame==30)Photo(TEXT("Link"));
    if(Frame==40)Photo(TEXT("Flow"));
    if(Frame<47)return;
    if(!Plain&&!Guard(ReviewPool(*Stage,Seat,Index==1),TEXT("living channel, safe geometry and motion response")))return;
    if(!Guard(SampleSurf(*Stage,View)&&View.Vertices==Run.Base&&CheckSea(*Stage)&&!F.Dead&&!F.Clear&&
        !P.SaveRevision(),TEXT("kept the play surface, no persistence")))return;
    if(!Guard((Plain||Index==1)?View.Crowns==0&&View.Height==0.:
        View.Crowns>0&&View.Height>16.&&View.Height<74.,TEXT("breaker-aligned spray and quiet motion")))return;
    UE_LOG(LogTemp,Display,TEXT("SurfTrial rim district=%d samples=%d height=%.2f"),
        District,View.Crowns,View.Height);
    UE_LOG(LogTemp,Display,TEXT("SurfTrial run district=%d seat=%d wet=%d spray=%d primed=%d vertices=%d"),
        District,Seat,View.Wet,View.Shots,View.Primed,View.Vertices);
    Cleanup();Run.Breath=Run.Frame=0;++Run.Course;
}
}
#endif
