#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
#include "PolarGallery.h"
namespace FluxVista
{
// Fixed selector witnesses. Wave 8 also distinguishes both migration paths.
struct FFixture { int Wave, Layout, Crossings; const TCHAR* Name; };
constexpr FFixture Tour[]={
    {30,238327,2,TEXT("Kestrel Dam")},
    { 8, 64109,4,TEXT("Star Loom")},
    {35,277922,2,TEXT("Saffron Viaduct")},
    {23,182894,3,TEXT("Orchid Reactor")}
};

// Restore the same active saves that owned these four bridge layouts. A
// fresh sector now draws from the larger deck even at the same layout seed.
static void RestoreHighline(UFluxSave& P,int Wave)
{
    P.Wave=Wave;
    PolarGallery::Restore44(P);
    P.DriftWave=P.RelayfallWave=0;
    P.StormRosterWave=P.CarillonRosterWave=P.RootwakeRosterWave=P.SummitRosterWave=0;
}

struct FRun
{
    TWeakObjectPtr<AField> Owner;
    int Step=-2, Count=0, Probes=0, SweepCount=0;
    float Started=0;
    bool Placed=false, Captured=false, Ended=false;
    FVector Anchor{}, Focus{};
    Highline::FSpan Hero;
};

// Test the actual cooked physics scene. Center and both flanks must carry
// the pawn across each seam with matching height and walkable normals.
bool Inspect(AField& F,const Highline::FSpan& S,FRun& Run)
{
    auto* World=F.GetWorld();
    const FCollisionQueryParams Params(NAME_None,false,&F);
    float Radius,Half;
    F.GetCapsuleComponent()->GetScaledCapsuleSize(Radius,Half);
    const auto Capsule=FCollisionShape::MakeCapsule(Radius,Half);
    auto Open=[&](FVector A,FVector B) {
        return !World->LineTraceTestByChannel(A,B,ECC_Visibility,Params);
    };
    for (int Lateral:{-284,0,284})
    {
        FVector Last=FVector::ZeroVector;
        // Use intervals contained in a single plane so that a sweep cannot
        // cut across a convex lip. Verify each plane away from shared edges.
        double Keys[]={-S.Outer(),-S.HalfDeck(),S.HalfDeck(),S.Outer()};
        for(int Section=0;Section<3;++Section)
        {
            for(int J=0;J<=8;++J)
            {
                double X=Keys[Section]+(Keys[Section+1]-Keys[Section])*J/8.;
                FVector At=F.Nav.OnFloor(S.At(X,Lateral,0));
                if(!F.Nav.Walkable(At))return false;
                if(J>0 && J<8)
                {
                    FHitResult Contact;
                    if(!World->LineTraceSingleByChannel(Contact,At+FVector(0,0,245),
                       At-FVector(0,0,105),ECC_Visibility,Params) || Contact.bStartPenetrating ||
                       !F.GetCharacterMovement()->IsWalkable(Contact) ||
                       FMath::Abs(Contact.ImpactPoint.Z-At.Z)>1.0) return false;
                    ++Run.Probes;
                }
                const FVector Top=At+FVector(0,0,Half+8.);
                if(J>0)
                {
                    if(World->SweepTestByChannel(Last,Top,FQuat::Identity,ECC_Pawn,Capsule,Params))return false;
                    ++Run.SweepCount;
                }
                Last=Top;
            }
        }
    }
    for(int Side:{-1,1})
    {
        // At standing eye height, only one half of each parapet is open.
        for(int End:{-1,1})
        {
            const double X=End*255.;
            const bool Window=Open(S.At(X,0,510),S.At(X,Side*634.,510));
            if(Window!=(End!=Side) || Open(S.At(X,0,402),S.At(X,Side*634.,402)))return false;
        }
        if(Highline::GroundPath(F.Nav.Spans,S.At(0,0,360),S.At(0,Side*705.,0),Open))return false;
        if(!Highline::GroundPath(F.Nav.Spans,S.At(0,0,360),S.At(Side*S.Outer(),0,0),Open))return false;
    }
    return true;
}
}
#endif

void AField::VistaTest(float Previous)
{
#if !UE_BUILD_SHIPPING
    static FluxVista::FRun Run;
    if(Run.Owner.Get()!=this || Previous<=0)
    {
        Run=FluxVista::FRun{};
        Run.Owner=this;
    }
    if(Run.Ended)return;
    auto Finish=[&](const TCHAR* Reason)
    {
        Run.Ended=true;
        if(Reason || TrialFail)
        {
            TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("VistaTest complete FAIL step=%d district=%s at=%s reason=%s"),
                Run.Step,*District,*GetActorLocation().ToString(),Reason?Reason:TEXT("external failure"));
        }
        else UE_LOG(LogTemp,Display,TEXT("VistaTest complete PASS views=%d floor=%d sweeps=%d"),
            Run.Count,Run.Probes,Run.SweepCount);
        FPlatformMisc::RequestExit(false);
    };
    if(!Test || !TrialMode || Practice || !P || !Controller || Seed!=757 || P->CampaignSeed!=757 ||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) ||
       !FParse::Param(FCommandLine::Get(),TEXT("FluxVista")))
    {
        Finish(TEXT("requires offscreen disposable trial"));return;
    }
    if(Clock>36.f) { Finish(TEXT("gallery timeout"));return; }
    auto* PC=CastChecked<APlayerController>(Controller);
    auto* Movement=GetCharacterMovement();
    const bool CaptureFrames=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    Ready=true;
    SavePending=false;
    auto Quiet=[&]()
    {
        for(auto& Unit:Bots)if(Unit.Actor)Unit.Actor->Destroy();
        Bots.Reset();
        Spawn=999;Left=1;BossPending=false;
        Anomaly=0;
        Movement->GravityScale=1;
        Movement->StopMovementImmediately();
        Movement->DisableMovement();
        Weapon->SetHiddenInGame(true,true);
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
    };
    // The same campaign wave resolves to three distinct maps depending on
    // which geometry selector owned its cache. Exercise the real deployment,
    // including the missing cache item, without touching any serialized save.
    if(Run.Step<0)
    {
        if(Clock<.12f)return;
        const bool Legacy=Run.Step==-2;
        FluxVista::RestoreHighline(*P,8);
        P->CacheMask=1;P->DistrictWave=Legacy?0:8;P->HighlineWave=0;
        Sector();Quiet();
        if(District!=(Legacy?TEXT("Ring Road"):TEXT("Floodgate")) || !Nav.Spans.IsEmpty() ||
           LayoutSeed!=FluxVista::Tour[1].Layout || P->CacheWave!=8 || P->CacheMask!=1 ||
           P->HighlineWave!=0 || P->DistrictWave!=(Legacy?0:8) || P->DriftWave || P->WildcoastWave ||
           Supplies.ContainsByPredicate([](const FSupply& Item){return Item.Type==4 && Item.CacheBit==1;}))
        {
            Finish(TEXT("pinned old selector or claimed cache changed"));return;
        }
        UE_LOG(LogTemp,Display,TEXT("VistaTest migration OK wave=8 map=%s"),*District);
        P->CacheWave=0;
        ++Run.Step;
        return;
    }
    if(Run.Step>=12)
    {
        Finish(Run.Count==12 && Run.Probes==693 && Run.SweepCount==792 ? nullptr:TEXT("incomplete coverage"));return;
    }
    const int Index=Run.Step/3, View=Run.Step%3;
    const auto& Fixture=FluxVista::Tour[Index];
    const float HalfHeight=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if(!Run.Placed)
    {
        if(View==0)
        {
            FluxVista::RestoreHighline(*P,Fixture.Wave);
            Sector();Quiet();
            if(District!=Fixture.Name || LayoutSeed!=Fixture.Layout || Nav.Spans.Num()!=Fixture.Crossings ||
               P->DriftWave || P->RelayfallWave || P->CausewayWave || P->WildcoastWave ||
               P->HighlineWave!=P->Wave || P->DistrictWave!=P->Wave || P->CacheWave!=P->Wave || P->CacheMask!=0)
            {
                Finish(TEXT("unexpected selector, cache or span count"));return;
            }
            for(const auto& Span:Nav.Spans)
            {
                if(!FluxVista::Inspect(*this,Span,Run))
                {
                    UE_LOG(LogTemp,Error,TEXT("VistaTest span at=%s vertical=%d floor=%d swept=%d"),
                         *Span.Center.ToString(),int(Span.Vertical),Run.Probes,Run.SweepCount);
                    Finish(TEXT("unsafe surface, capsule lane, parapet or sight"));return;
                }
            }
            Run.Hero=Nav.Spans[Index==3?Nav.Spans.Num()-1:0];
            UE_LOG(LogTemp,Display,TEXT("VistaTest OK district=%d wave=%d map=%s spans=%d floor=%d sweeps=%d"),
                32+Index,P->Wave,*District,Nav.Spans.Num(),Run.Probes,Run.SweepCount);
        }
        const auto& S=Run.Hero;
        // Frame toward the city instead of looking outward over the boundary.
        const FVector Inward=S.Local(FVector::ZeroVector);
        const double Sign=Inward.X>=0.?1.:-1.;
        const double Shoulder=Inward.Y>=0.?1.:-1.;
        if(View==0)
        {
            Run.Anchor=S.At(-Sign*(S.Outer()+615.),-Shoulder*(Index==2?2760.:1960.),Index==3?3020.:2560.);
            Run.Anchor.X=FMath::Clamp(Run.Anchor.X,-9570.,9570.);
            Run.Anchor.Y=FMath::Clamp(Run.Anchor.Y,-9570.,9570.);
            Run.Focus=S.At(0,0,Index==2?738.:865.);
        }
        else if(View==1)
        {
            Run.Anchor=S.At(-Sign*(S.Outer()+137.),Shoulder*(Index==1?125.:70.),HalfHeight+5.);
            Run.Focus=S.At(0,0,Index==2?725.:908.);
        }
        else
        {
            Run.Anchor=S.At(-Sign*(S.HalfDeck()-112.),-Sign*236.,Highline::Rise+HalfHeight+5.);
            Run.Focus=S.At(Sign*(S.HalfDeck()+393.),Sign*74.,Highline::Rise+(Index==2?231.:135.));
        }
        Movement->StopMovementImmediately();
        SetActorLocation(Run.Anchor,false,nullptr,ETeleportType::TeleportPhysics);
        if(View!=0)Movement->SetMovementMode(MOVE_Falling);
        PC->SetControlRotation((Run.Focus-Eye->GetComponentLocation()).Rotation());
        Run.Started=Clock;
        Run.Placed=true;
        return;
    }
    const float Elapsed=Clock-Run.Started;
    if(Elapsed<.7f)return;
    if(!Run.Captured)
    {
        const FVector Here=GetActorLocation();
        const double FootZ=Here.Z-HalfHeight;
        if(FVector::Dist2D(Here,Run.Anchor)>12. ||
           (View>0 && (!Movement->IsMovingOnGround() ||
             FMath::Abs(FootZ-(View==2?Highline::Rise:0.))>5. ||
             FMath::Abs(FootZ-Highline::Floor(Nav.Spans,Here))>5.)))
        {
            Finish(TEXT("camera capsule drifted or failed to settle"));return;
        }
        if(View==2 && GetWorld()->LineTraceTestByChannel(Eye->GetComponentLocation(),Run.Focus,ECC_Visibility,
           FCollisionQueryParams(NAME_None,false,this)))
        {
            Finish(TEXT("deck view obstructed"));return;
        }
        const TCHAR* Suffix=View==0?TEXT("Overview"):View==1?TEXT("Approach"):TEXT("Deck");
        const FString Id=FString::Printf(TEXT("Highline%d%s"),32+Index,Suffix);
        if(CaptureFrames)
        {
            if(FScreenshotRequest::IsScreenshotRequested())return;
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Id+TEXT(".png")),false,false);
        }
        UE_LOG(LogTemp,Display,TEXT("VistaTest shot %s capture=%d foot=%.1f"),*Id,int(CaptureFrames),FootZ);
        ++Run.Count;Run.Captured=true;
        return;
    }
    if(Elapsed<.99f || (CaptureFrames && FScreenshotRequest::IsScreenshotRequested()))return;
    Run.Placed=Run.Captured=false;
    ++Run.Step;
#endif
}
