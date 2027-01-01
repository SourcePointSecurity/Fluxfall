#include "BreakshoreVistas.h"
#include "Fairwind.h"
#include "BreakshoreVistaRules.h"
#include "BreakshoreRules.h"
#include "Fathom.h"
#include "Field.h"
#include "PolarGallery.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxDistrictVistas,"Flux.Breakshore.Vistas",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxDistrictVistas::RunTest(const FString&)
{
    namespace V=BreakshoreVista;
    int CoastCount=0,Travel=0;
    int Carvings=0,Flights=0,Early=0;
    for(int District=0;District<450;++District){
        const int Coast=Breakshore::Coast(District);
        CoastCount+=int(Coast!=0);
        for(int Climate=0;Climate<4;++Climate){
            const auto Plan=V::Design(District,Climate,Coast);
            if(Plan.Id!=District||Plan.Carving<0||Plan.Carving>=V::Carvings||
               Plan.Paint<0||Plan.Paint>=8||Plan.Teeth<5||Plan.Teeth>10||
               Plan.Flight<0||Plan.Flight>=V::Flights||Plan.Fliers(true)>=Plan.Fliers(false)||
               (Coast&&Plan.Flight!=V::Terns))return TestTrue(TEXT("Identity, sea birds and sparse budgets"),false);
            Carvings|=1<<Plan.Carving;Flights|=1<<Plan.Flight;
            if(District<44)Early|=1<<Plan.Carving;
            for(int Index=0;Index<Plan.Fliers(false);++Index)for(int Frame=0;Frame<64;++Frame){
                const double T=Frame*1.431;
                const auto A=V::Passage(Plan,Index,T);
                const auto B=V::Passage(Plan,Index,T+1./24.);
                if(!(A.Radius>16500.&&A.Radius<24600.&&A.Height>505.&&A.Height<8150.&&
                    A.Size>=.79&&A.Size<=1.05&&std::abs(A.Bank)<.25&&std::abs(A.Flap)<=1.&&
                    std::abs(B.Heading-A.Heading)<.004&&std::abs(B.Height-A.Height)<48.))
                    return TestTrue(TEXT("Distant flight paths remain bounded and continuous"),false);
                ++Travel;
            }
        }
    }
    AddInfo(FString::Printf(TEXT("450 districts, four climates and %d flight samples"),Travel));
    return TestTrue(TEXT("All crests, wing plans and thirty coastal sites"),
        CoastCount==30&&Carvings==(1<<V::Carvings)-1&&Carvings==Early&&Flights==(1<<V::Flights)-1);
}
#endif

#if !UE_BUILD_SHIPPING
namespace BreakshoreVista
{
void Trial(AField& F,float Previous)
{
    static constexpr int Cards[]={0,1,2,7,11,27,35,40,50,72,93,116,142,183,192,221,334,350,394,438};
    constexpr int Samples=UE_ARRAY_COUNT(Cards);
    struct FReplay
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UProceduralMeshComponent> Last;
        FStatus Stop;
        Fairwind::FCheck Anchorage;
        int Visit=0,Step=0,Frame=0,Checks=0,Shots=0,Held=0,Peak=0,Marine=0,Mask=0;
        bool Finished=false;
    };
    static FReplay T;
    if(Previous<=0||T.Owner.Get()!=&F){T={};T.Owner=&F;}
    if(T.Finished)return;
    const auto* Command=FCommandLine::Get();
    const bool Pictures=FParse::Param(Command,TEXT("FluxShots"));
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* World=F.GetWorld();
    auto End=[&](bool Good){
        F.TrialFail|=!Good;T.Finished=true;
        UE_LOG(LogTemp,Display,TEXT("BreakshoreVista complete %s districts=%d motion=%d flights=%d coasts=%d peak=%d views=%d checks=%d writes=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),T.Visit,T.Held,T.Mask,T.Marine,T.Peak,T.Shots,T.Checks,
            F.P?int(F.P->SaveRevision()):-1);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool Good,const TCHAR* Why){
        ++T.Checks;
        if(!Good){
            UE_LOG(LogTemp,Error,TEXT("BreakshoreVista FAIL %s visit=%d step=%d frame=%d district=%s"),
                Why,T.Visit,T.Step,T.Frame,*F.District);
            End(false);
        }
        return Good;
    };
    if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&F.P&&World&&PC&&
        F.P->GetOuter()==GetTransientPackage()&&!F.SaveFail&&!F.P->SaveRevision()&&!F.TrialFail&&
        FParse::Param(Command,TEXT("NoGamepad"))&&FParse::Param(Command,TEXT("RenderOffscreen"))&&
        F.Clock<180.f&&(FluxAir::Mode()==1||FluxAir::Mode()==2),TEXT("isolated field and visible weather")))return;
    if(F.Clock<.21f||(Pictures&&FScreenshotRequest::IsScreenshotRequested()))return;
    if(T.Visit==Samples){
        End(T.Shots==Samples&&T.Held==Samples&&T.Marine==3&&T.Mask==15&&T.Peak>0);
        return;
    }
    const int District=Cards[T.Visit];
    const int Water=Breakshore::Coast(District);
    if(!T.Step){
        auto& P=*F.P;
        P.CampaignSeed=F.Seed=757;P.Level=25;P.JourneyId=0;P.PetSlot=0;
        P.Wave=PolarGallery::Sector(F.Seed,District);
        if(!Check(P.Wave>0,TEXT("playable district")))return;
        F.Menu=F.Chart=false;F.Ready=true;P.CacheWave=0;F.Tune[6]=1.f;
        F.Sector();
        for(auto& Enemy:F.Bots)if(IsValid(Enemy.Actor))Enemy.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
        F.Opening.Active=F.HasBoss=F.BossPending=false;F.Left=99;F.Spawn=999;F.Anomaly=0;
        F.HP=P.MaxHP();F.SinceHit=6;F.Evade=F.Hurt=F.ToastTime=F.Turbo=F.Bind=0;
        auto* Movement=F.GetCharacterMovement();
        Movement->StopMovementImmediately();Movement->DisableMovement();
        const bool Near=T.Visit%3==1;
        // Frame the left medallion from the guaranteed central aisle. Rainfront
        // layouts can place a tall, opaque column beside the gate approach.
        const auto Eye=Water?FVector(6360.,-166.,223.):Near?FVector(1150.,-42.,178.):FVector(-49.,0.,194.);
        F.SetActorLocation(Eye,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(Water?FRotator(-4.,1.,0.):Near?FRotator(7.,-24.,0.):FRotator(7.,0.,0.));
        T.Frame=0;T.Step=1;
        return;
    }
    ++T.Frame;
    if(T.Frame<12)return;
    FStatus Status;
    if(!Check(Inspect(Probe(World),Status)&&Status.District==District,TEXT("two nonblocking batched meshes with the expected plan")))return;
    Fairwind::FCheck Fleet;
    if(!Check(Fairwind::Inspect(Fairwind::Probe(World),Fleet)&&Fleet.Tide==Water&&
        Fleet.Sail==(Water?3:0)&&Fleet.Flights==(Water?2:1)&&Fleet.Models==(Water?17:1)&&
        Fleet.Sections==(Water?9:1),TEXT("solid distant landmarks, moving fleet and geometry cap")))return;
    if(T.Step==1){
        if(!Check(!Fleet.Quiet&&Fleet.Clock>0.,TEXT("active moving convoys")))return;
        UE_LOG(LogTemp,Display,TEXT("Fairwind PASS district=%d models=%d sails=%d flights=%d sections=%d triangles=%d"),
            District,Fleet.Models,Fleet.Sail,Fleet.Flights,Fleet.Sections,Fleet.Faces);
        if(!Check(!Status.Suspended&&Status.Travel>0.&&(!T.Last.IsValid()||!T.Last->IsRegistered())&&
            (!Water||Status.Flight==Terns),TEXT("retired prior art, moving overflight and seabirds")))return;
        T.Last=Status.Emblem;T.Peak=FMath::Max(T.Peak,Status.Triangles);T.Mask|=1<<Status.Flight;T.Marine+=Water!=0;
        if(Pictures)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("BreakshoreVista%03d.png"),District),false,false);
        UE_LOG(LogTemp,Display,TEXT("BreakshoreVista sample id=%d route=%d fliers=%d paint=%d faces=%d %s"),
            District,Status.Flight,Status.Fliers,Status.Palette,Status.Triangles,*F.District);
        ++T.Shots;F.Tune[6]=0.f;T.Frame=0;T.Step=2;
    }else if(T.Step==2){
        if(!Check(Status.Suspended,TEXT("local reduced-motion setting suspends both meshes")))return;
        if(!Check(Fleet.Quiet,TEXT("suspended convoy")))return;
        T.Anchorage=Fleet;
        T.Stop=Status;T.Frame=0;T.Step=3;
    }else if(T.Step==3){
        if(!Check(Status.Suspended&&Status.Travel==T.Stop.Travel&&Status.Swing==T.Stop.Swing,
            TEXT("reduced motion holds the last pose")))return;
        if(!Check(Fleet.Quiet&&T.Anchorage.Clock==Fleet.Clock&&T.Anchorage.Witness.Equals(Fleet.Witness,.001),
            TEXT("mooring remains fixed while motion is reduced")))return;
        F.Tune[6]=1.f;T.Frame=0;T.Step=4;
    }else{
        if(!Check(!Status.Suspended&&Status.Travel>T.Stop.Travel&&Status.Swing!=T.Stop.Swing&&
            Status.Triangles==T.Stop.Triangles,TEXT("motion resumes with fixed topology")))return;
        if(!Check(!Fleet.Quiet&&Fleet.Clock>T.Anchorage.Clock&&Fleet.Faces==T.Anchorage.Faces&&
            FVector::Distance(Fleet.Witness,T.Anchorage.Witness)>2.,TEXT("route resumes without rebuilding fleet")))return;
        ++T.Held;++T.Visit;T.Frame=0;T.Step=0;
    }
}
}
#endif
