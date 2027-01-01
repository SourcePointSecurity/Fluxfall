#include "BreakshoreLandmarks.h"
#include "BreakshoreLandmarkRules.h"
#include "BreakshoreRules.h"
#include "Fathom.h"
#include "Field.h"
#include "PolarGallery.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxLandmarkCoverage,"Flux.Breakshore.Landmarks",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxLandmarkCoverage::RunTest(const FString&)
{
    namespace L=BreakshoreLandmarks;
    static_assert(L::Coverage==Breakshore::First);
    int Kinds=0;
    TSet<FString> Outlines;
    for(int Card=0;Card<Breakshore::Count;++Card){
        for(int Tier=0;Tier<4;++Tier){
            const bool Visible=L::Enabled(Card,Breakshore::Coast(Card),Tier,false);
            if(Visible!=(Card<L::Coverage&&Tier<3)||L::Enabled(Card,0,Tier,true)||L::Enabled(Card,1,Tier,false))
                return TestTrue(TEXT("Historical, coastal and classic exclusions"),false);
        }
        if(Card>=L::Coverage)continue;
        const auto Site=L::Design(Card,0,false);
        Kinds|=1<<Site.Kind;
        Outlines.Add(FString::Printf(TEXT("%.0f/%.0f/%.0f/%d"),Site.Offset,Site.Half,Site.Rise,Site.Ribs));
        if(L::Primary(Site.Kind)<0||L::Primary(Site.Kind)>=L::Sources||Site.Rise<790.||Site.Rise>970.)
            return TestTrue(TEXT("Twelve district-specific northern features"),false);
        for(int Climate=0;Climate<4;++Climate){
            const auto Copy=L::Design(Card,Climate,true);
            if(Copy.Rise!=Site.Rise||Copy.Offset!=Site.Offset||Copy.Half!=Site.Half||
               Copy.Kind!=Site.Kind||Copy.Ribs!=Site.Ribs||Copy.Budget()!=L::MaxSparse)
                return TestTrue(TEXT("Stable bearing under climate and reduced-detail changes"),false);
        }
    }
    return TestTrue(TEXT("Every old district has a distinct design"),Kinds==4095&&Outlines.Num()==L::Coverage);
}
#endif

#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace BreakshoreLandmarks
{
namespace Walkthrough
{
// One drawing per shape followed by each of the four direction crowns.
static constexpr int Cards[]={9,1,192,35,84,72,2,334,0,200,199,221,34,21,142,183,350};
constexpr int Views=16;
static_assert(UE_ARRAY_COUNT(Cards)==Views+1);
static_assert(Breakshore::Coast(Cards[Views])==Breakshore::Strand);
struct FSurvey
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Last[2];
    int Sector=0,Frame=0,Step=0,Checks=0,Films=0,Retired=0,Models=0,Letters=0,Sea=0;
    int Sections=0,Peak=0,Mask=0;
    int64 PeakBytes=0,OriginalBytes=0;
    double MaxMs=0.,SumMs=0.;
    bool Done=false;
};
static bool Camera(AField& F,APlayerController& PC,int Index,const FPlan& Site)
{
    const bool Sign=Index>=Families;
    const double Yaw=Sign?90.*(Index-Families):0.;
    const auto Out=FRotator(0,Yaw,0).Vector();
    const auto Across=FVector(-Out.Y,Out.X,0.);
    const auto Target=Sign?Out*10515.+FVector(0,0,864.):
                            Out*11150.+Across*Site.Offset+FVector(0,0,Site.Rise+611.);
    const double Rise=F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.;
    const auto CameraOffset=F.Eye->GetComponentLocation()-F.GetActorLocation();
    const auto* World=F.GetWorld();
    const auto Q=FCollisionQueryParams(NAME_None,false,&F);
    const double Prefer=Sign?8590.:Index%3==0?5920.:Index%3==1?7160.:7680.;
    const double Shift=Sign?0.:Site.Offset+(Index%2?870.:-870.);
    F.Nav.Update(FVector::ZeroVector);
    double Best=-1.e8;
    FVector View=FVector::ZeroVector;
    for(int X=0;X<10;++X){
        const double Advance=Sign?7990.+156.*X:5530.+352.*X;
        for(int Side=-5;Side<=5;++Side){
            const auto P=F.Nav.OnFloor(Out*Advance+Across*(Shift+Side*316.));
            if(!F.Nav.Connected(P))continue;
            const auto Stand=P+FVector(0,0,Rise);
            const auto Eye=Stand+CameraOffset;
            if(World->OverlapBlockingTestByChannel(Stand,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(34.f,81.f),Q))continue;
            if(World->LineTraceTestByChannel(Eye,Target,ECC_Visibility,Q))continue;
            double Score=10000.-FMath::Abs(Advance-Prefer)-FMath::Abs(Side)*396.;
            for(double Edge:{-1.,1.}){
                const auto Corner=Target+Across*(Edge*(Sign?222.:713.));
                if(World->LineTraceTestByChannel(Eye,Corner,ECC_Visibility,Q))Score-=3300.;
                if(World->LineTraceTestByChannel(Eye,Target+FVector(0,0,Edge*(Sign?88.:437.)),ECC_Visibility,Q))Score-=2130.;
            }
            if(Score>Best){Best=Score;View=Stand;}
        }
    }
    if(Best<=-1.e8)return false;
    F.SetActorLocation(View,false,nullptr,ETeleportType::TeleportPhysics);
    PC.SetControlRotation((Target-F.Eye->GetComponentLocation()).Rotation());
    F.Eye->SetFieldOfView(Sign?73.f:Index%3==0?89.f:76.f);
    if(auto* HUD=PC.GetHUD())HUD->bShowHUD=Sign;
    return true;
}
}

void Trial(AField& F,float Previous)
{
    static Walkthrough::FSurvey T;
    if(Previous<=0||T.Owner.Get()!=&F){T={};T.Owner=&F;}
    if(T.Done)return;
    const auto* Args=FCommandLine::Get();
    const bool Screens=FParse::Param(Args,TEXT("FluxShots"));
    const bool Sparse=FluxAir::Mode()!=2;
    const int Index=T.Sector;
    const int District=Walkthrough::Cards[Index];
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* World=F.GetWorld();
    auto End=[&](bool OK){
        T.Done=true;F.TrialFail|=!OK;
        UE_LOG(LogTemp,Display,TEXT("LandmarkTrial footprint cpuBuffers=%lld cachedOriginals=%lld buildMeanMs=%.3f buildPeakMs=%.3f lights=0 ticks=0"),
            static_cast<long long>(T.PeakBytes),static_cast<long long>(T.OriginalBytes),T.SumMs/FMath::Max(1,Index),T.MaxMs);
        UE_LOG(LogTemp,Display,TEXT("LandmarkTrial complete %s models=%d signs=%d districts=%d retired=%d coast=%d sections=%d peak=%d views=%d checks=%d writes=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),T.Models,T.Letters,Index,T.Retired,T.Sea,T.Sections,T.Peak,T.Films,T.Checks,F.P?int(F.P->SaveRevision()):-1);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool Valid,const TCHAR* What){
        ++T.Checks;
        if(!Valid){
            UE_LOG(LogTemp,Error,TEXT("LandmarkTrial FAIL %s visit=%d district=%d name=%s phase=%d frame=%d"),
                What,Index,District,*F.District,T.Step,T.Frame);
            End(false);
        }
        return Valid;
    };
    if(!Check(F.TrialMode&&F.Test&&!F.Automation&&!F.Practice&&!F.Proof.Active&&F.P&&PC&&World&&F.Eye&&
        F.P->GetOuter()==GetTransientPackage()&&!F.SaveFail&&!F.P->SaveRevision()&&!F.TrialFail&&
        FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
        F.Clock<180.f&&FluxAir::Mode()<3,TEXT("isolated display and disposable profile")))return;
    F.Wait=.45f;
    if(F.Clock<.34f||(Screens&&FScreenshotRequest::IsScreenshotRequested()))return;
    if(!T.Step){
        auto& P=*F.P;
        P.CampaignSeed=F.Seed=757;P.Level=25;P.JourneyId=0;P.PetSlot=0;
        P.Wave=PolarGallery::Sector(F.Seed,District);P.CacheWave=0;
        if(!Check(P.Wave>0,TEXT("reachable live campaign card")))return;
        F.Menu=F.Chart=false;F.Ready=true;F.Sector();F.Wait=.45f;
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();F.ClearHazards();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
        F.Opening.Active=F.HasBoss=F.BossPending=false;F.Left=99;F.Spawn=999;F.Anomaly=0;
        F.HP=P.MaxHP();F.SinceHit=6;F.Evade=F.Hurt=F.ToastTime=F.Bind=F.Fire=F.Swap=F.Reload=0;
        F.GetCharacterMovement()->StopMovementImmediately();F.GetCharacterMovement()->DisableMovement();
        F.Age=4.f;
        if(Index){
            for(const auto& Old:T.Last)if(!Check(!Old.IsValid()||!Old->IsRegistered(),TEXT("prior scene retired")))return;
            ++T.Retired;
        }
        ++T.Step;T.Frame=0;return;
    }
    if(T.Step==1){
        if(++T.Frame<4)return;
        FAudit Audit;
        if(!Check(Inspect(World,Audit),TEXT("finite bounds, no navigation, collisions or ticks")))return;
        if(Index==Walkthrough::Views){
            if(!Check(Audit.Sections==0&&Breakshore::Coast(District)!=0,TEXT("coast has separate scenery")))return;
            ++T.Sea;
            End(T.Models==Families&&T.Letters==4&&T.Mask==4095&&T.Retired==Walkthrough::Views&&
                T.Films==Walkthrough::Views&&T.Sections==2&&T.Peak<=MaxFull&&T.Sea==1);return;
        }
        const auto Plan=Design(District,0,Sparse);
        if(!Check(Audit.Sections==2&&Audit.Triangles<=Plan.Budget()&&Audit.Height>=1800.&&
            Audit.Surfaces[0]>=Library[Primary(Plan.Kind)].Faces&&Audit.Bytes<4*1024*1024&&
            Audit.LibraryBytes<3*1024*1024,TEXT("two sections and bounded CPU storage")))return;
        for(int S=1;S<=4;++S)if(!Check(Audit.Surfaces[S]>=54&&Audit.Surfaces[S]<160,TEXT("readable direction crowns")))return;
        if(!Check(Walkthrough::Camera(F,*PC,Index,Plan),TEXT("reachable unobstructed viewpoint")))return;
        for(int J=0;J<2;++J)T.Last[J]=Audit.Mesh[J];
        T.PeakBytes=FMath::Max(T.PeakBytes,Audit.Bytes);T.OriginalBytes=FMath::Max(T.OriginalBytes,Audit.LibraryBytes);
        T.MaxMs=FMath::Max(T.MaxMs,Audit.BuildMs);T.SumMs+=Audit.BuildMs;
        T.Sections=FMath::Max(T.Sections,Audit.Sections);T.Peak=FMath::Max(T.Peak,Audit.Triangles);
        if(Index<Families){
            if(!Check(Plan.Kind==Index&&!(T.Mask&(1<<Plan.Kind)),TEXT("one of each northern feature")))return;
            T.Mask|=1<<Plan.Kind;++T.Models;
        }else ++T.Letters;
        ++T.Step;T.Frame=0;return;
    }
    ++T.Frame;
    if(T.Frame==12){
        ++T.Films;
        if(Screens)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Landmark%02d_%03d.png"),Index,District),false,false);
    }
    if(T.Frame>=16){++T.Sector;T.Step=T.Frame=0;}
}
}
#endif
