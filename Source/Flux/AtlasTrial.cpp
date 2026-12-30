#include "AtlasVisual.h"
#include "AtlasRelief.h"
#include "AtlasSlope.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AtlasChecks.h"
#include "AtlasCatalog.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAtlasTest,"Flux.Weatherline.Atlas",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxAtlasTest::RunTest(const FString&)
{
    int Count=0;
    const int Line=AtlasMotion::CheckAtlas(Count);
    return TestEqual(TEXT("All route, clearance, cable, vane, cycle and pause checks pass"),Line,0)&&
           TestTrue(TEXT("Complete district survey"),Count>1200000);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAtlasSurfaceTest,"Flux.Weatherline.AtlasSurface",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxAtlasSurfaceTest::RunTest(const FString&)
{
    AtlasRelief::FHeadwaters Sources{};
    int32 Index=0,Total=0;
    for(const auto& S:AtlasArt::HearthriftAir)
    {
        if(S.Kind!=2)continue;
        if(Index>=3)return TestTrue(TEXT("Three source banks"),false);
        const auto& First=AtlasArt::Edges[S.First];
        auto Point=[](const double* Q){return AtlasMotion::V{Q[0],Q[1],Q[2]};};
        auto& Bank=Sources.Banks[Index++];
        Bank.Seat(Point(First.Mid),Point(First.Side),Point(First.Bend));
        for(int32 K=0;K<=S.Across;++K)
        {
            const double U=double(K)/S.Across,X=U*2.-1.;
            const auto P=Bank.Mid+Bank.Half*X+Bank.Bow*(1.-X*X);
            const auto A=AtlasRelief::Project(1,0,true,P,{0,0,1},Sources);
            const auto B=AtlasRelief::Project(1,0,false,P,{0,0,1},Sources);
            if(A.Lip<.98||A.Lip!=B.Lip||A.Fill!=1.||B.Fill!=0.||A.U!=B.U||A.VCoord!=B.VCoord)
                return TestTrue(TEXT("A continuous lip across both sections"),false);
            int32 Prior=-1;
            for(int32 I=0;I<S.Count;++I)
            {
                const auto D=AtlasRelief::Deposit(U,double(I)/(S.Count-1),S.Phase);
                if((I==0&&D!=0)||D<Prior||D>221||(I>=3&&D<207))
                    return TestTrue(TEXT("Crust develops gradually after the spring"),false);
                Prior=D;
                ++Total;
            }
        }
    }
    return TestEqual(TEXT("Three streams"),Index,3)&&TestEqual(TEXT("All channel vertices"),Total,323);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAtlasRidgeTest,"Flux.Weatherline.AtlasRidge",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxAtlasRidgeTest::RunTest(const FString&)
{
    for(double Radius:{173.,246.,360.})
    {
        const bool Ring=Radius<300.;
        const AtlasMotion::V P{-Radius,-.4,53.};
        const auto A=AtlasSlope::Map(P,.495,Ring,2,.13);
        const auto B=AtlasSlope::Map(P,-.495,Ring,2,.13);
        const auto Centre=AtlasSlope::Map({Radius,.1,23.},0.,Ring,2,.13);
        const double Step=A.U-B.U;
        if(std::abs(Step-std::round(Step))>.00001||std::abs(Step)<12.||A.Across!=B.Across||
           Centre.Strength>=.22||A.Strength<.77)return TestTrue(TEXT("Seam and firing lane"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "Arena.h"
#include "Fathom.h"
#include "Field.h"
#include "NightglassPanorama.h"
#include "PolarGallery.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace AtlasVisual::Tour
{
struct FView
{
    const TCHAR* Title;
    int32 Wave,Region,Plan;
    double Seconds;
    float Lens;
    bool Still=false;
    // Elevated cross section in centimetres, alongside standard eye height.
    double X=0.;
};
static constexpr FView Frames[]={
    // The fresh 757 expedition draws Noon Chapel. Its Foundry sky is
    // independent of the campaign's third biome at this wave.
    {TEXT("Expedition"),1,1,-1,-1.,94.f},
    {TEXT("Frostharp"),1,2,0,-1.,94.f},
    {TEXT("FrostharpWest"),14,2,25,27.,52.f},
    {TEXT("FrostharpEast"),14,2,25,74.,52.f},
    {TEXT("Hearthrift"),189,1,12,16.,94.f},
    {TEXT("HearthriftAsh"),49,1,31,2.,53.f},
    {TEXT("HearthriftFire"),49,1,31,66.,53.f},
    {TEXT("HearthriftStill"),49,1,31,-1.,53.f,true},
    {TEXT("Rainwright"),139,3,21,4.,94.f},
    {TEXT("RainwrightPort"),152,3,35,4.,43.f},
    {TEXT("RainwrightLeft"),152,3,35,4.,52.f,false,-1510.},
    {TEXT("RainwrightRight"),152,3,35,4.,52.f,false,1510.},
    {TEXT("RainwrightStill"),152,3,35,-1.,43.f,true},
    {TEXT("Preserved"),47,0,22,2.,94.f}
};
struct FTake
{
    TWeakObjectPtr<AField> Host;
    TWeakObjectPtr<UFluxSave> Profile;
    TWeakObjectPtr<UProceduralMeshComponent> Prior;
    int32 Index=0;
    float At=0;
    bool Staged=false,Finished=false;
};
static FVector Eye(const FView& V){return {V.X,0.,V.X==0.?166.:2600.};}
static bool Frame(AField& F,const FView& V)
{
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!PC->PlayerCameraManager)return false;
    const bool Expedition=V.Plan<0;
    F.P->JourneyId=Expedition?1:0;
    F.P->Wave=V.Wave;
    if(Expedition)F.P->CacheWave=0;
    else PolarGallery::Restore44(*F.P);
    F.P->BeaconWave=F.P->SummitRosterWave=0;
    F.P->Equip(0);
    if(Expedition&&!Driftbound::Book(*F.P,Driftbound::Temper,F.P->Equipped))return false;
    F.Tune[6]=V.Still?0.f:1.f;
    F.OutputCab.Applied.Flash=V.Still?0:100;
    F.Sector();
    if(F.Trek.Pending||(Expedition&&!Driftbound::Signed(*F.P)))return false;
    F.Spawn=999;F.Left=26;F.Anomaly=0;F.ToastTime=0;
    F.Menu=F.Chart=F.HasBoss=F.BossPending=F.LineOps.Present=false;
    for(auto& B:F.Bots)
    {
        if(B.Pursuit.Kind)Thunder::Release(B);
        if(B.Beacon)TitanBeam::End(B);
        StormWarden::Silence(B);
        if(IsValid(B.Actor))B.Actor->Destroy();
    }
    F.Bots.Reset();F.Squad.Reset();
    if(auto* HUD=PC->GetHUD())HUD->bShowHUD=Expedition;
    if(Expedition)
    {
        PC->HiddenActors.Remove(&F);
        F.AddBot(0);
        if(F.Bots.Num()!=1||!IsValid(F.Bots[0].Actor))return false;
        auto& B=F.Bots[0];
        B.Pos=B.Prev=FVector(1830,0,0);B.Phase=.82f;B.Turn=180;
        B.Attack=999;B.Strike=B.Stun=B.Flash=B.Wind=0;
        F.Anim(B,0,0);
    }
    else PC->HiddenActors.AddUnique(&F);
    auto* Site=const_cast<Nightglass::FPanorama*>(Nightglass::Probe(F.GetWorld()));
    const int32 Expected=Expedition?Causeway::Card(uint32(F.LayoutSeed),V.Wave):V.Plan;
    const int32 Stamp=Expedition?V.Wave:0;
    if((Expedition&&Expected!=Causeway::First+3)||F.P->CausewayWave!=Stamp||F.P->WildcoastWave!=Stamp||
       !Site||Site->Climate!=V.Region||Site->District!=Expected)
    {
        UE_LOG(LogTemp,Error,TEXT("Atlas %s setup plan=%d/%d climate=%d/%d causeway=%d wildcoast=%d"),
            V.Title,Site?Site->District:-1,Expected,Site?Site->Climate:-1,V.Region,F.P->CausewayWave,F.P->WildcoastWave);
        return false;
    }
    Site->Range.ReviewAt=V.Seconds;
    Site->ReviewAt=V.Seconds;
    F.GetCharacterMovement()->StopMovementImmediately();
    F.GetCharacterMovement()->DisableMovement();
    F.SetActorLocation(Eye(V)-FVector(0,0,68),false,nullptr,ETeleportType::TeleportPhysics);
    FRotator Look=FRotator::ZeroRotator;
    if(!Expedition&&V.Region!=0)
    {
        const auto Pose=AtlasMotion::Pose(V.Region,V.Plan,Site->Mood,Site->Skyline,FMath::Max(0.,V.Seconds));
        const auto Target=Pose.At(0,{0.,0.,V.Region==1?129.:V.Region==2?143.:3.});
        // The elevated pair uses identical projection and camera axes.
        Look=(FVector(Target.X,Target.Y,Target.Z)*100.-FVector(0,0,Eye(V).Z)).Rotation();
    }
    PC->SetControlRotation(Look);
    PC->PlayerCameraManager->SetFOV(V.Lens);
    return F.LayoutSeed==757+7919*V.Wave&&F.Biome==(Expedition?3:1+V.Region);
}

static bool Inspect(AField& F,const FView& V,FTake& T)
{
    const auto* Site=Nightglass::Probe(F.GetWorld());
    auto Fail=[&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Error,TEXT("Atlas view %s failed %s, profile=%d sector=%d biome=%d time=%.2f"),
              V.Title,Reason,F.P->JourneyId,F.P->Wave,F.Biome,Site?Site->Range.PosedAt:-1.);
        return false;
    };
    if(!Site||!F.Eye||F.Trek.Pending||F.Bots.Num()!=int32(V.Plan<0))return Fail(TEXT("play state"));
    if(FVector::Dist(F.Eye->GetComponentLocation(),Eye(V))>9.)return Fail(TEXT("camera"));
    if(const auto* Old=T.Prior.Get())if(Old->IsRegistered())return Fail(TEXT("old sector release"));
    const auto& R=Site->Range;
    auto* Layer=Site->Part[0].Get();
    auto* Owner=Layer?Layer->GetOwner():nullptr;
    if(!IsValid(Owner)||!Owner->ActorHasTag(TEXT("FluxArena")))return Fail(TEXT("arena owner"));
    const bool Active=V.Region!=0&&!Disabled();
    const bool Air=Active&&Effects();
    const int32 Pieces=Active?AtlasMotion::Pieces(V.Region):0;
    TInlineComponentArray<UProceduralMeshComponent*> All(Owner);
    int32 Count=0,Surfaces=0;
    for(auto* P:All)
    {
        Count+=int32(P->ComponentHasTag(TEXT("AtlasRange")));
        Surfaces+=int32(P->ComponentHasTag(TEXT("AtlasWake")));
    }
    if(Count!=Pieces||Surfaces!=int32(Air)||R.Present()!=Active||R.Lamp.IsValid()!=Active||
       R.Wake.IsValid()!=Air||R.Air.IsValid()!=Air)return Fail(TEXT("assembly and atmosphere selection"));
    if(Active)
    {
        if(R.Zone!=Site->Climate||R.District!=Site->District||R.Mood!=Site->Mood||R.Split!=Site->Skyline)
            return Fail(TEXT("matched panorama"));
        if(V.Still)
        {
            if(R.PosedAt!=0.||R.Clock.Time!=0.||R.Flash!=0)return Fail(TEXT("reduced settings"));
        }
        else if((V.Seconds<0.?R.PosedAt<.2:R.PosedAt!=V.Seconds)||R.Flash!=100)return Fail(TEXT("pose clock"));
    }
    const auto Pose=AtlasMotion::Pose(R.Zone,R.District,R.Mood,R.Split,R.PosedAt);
    const TCHAR* Args=FCommandLine::Get();
    const bool Plain=FParse::Param(Args,TEXT("PlainFinish"))||FParse::Param(Args,TEXT("ClassicAtlasFinish"));
    const bool Require=FParse::Param(Args,TEXT("FluxAtlasSurface"));
    const bool Ridge=FParse::Param(Args,TEXT("FluxAtlasRidge"));
    int32 Hills=0,Terraces=0;
    for(auto* P:All)
    {
        const bool Mountain=P->ComponentHasTag(TEXT("AtlasHills"));
        if(!Mountain&&!P->ComponentHasTag(TEXT("AtlasTerrace")))continue;
        if(Disabled()||Plain||P->CastShadow||P->IsCollisionEnabled()||P->CanEverAffectNavigation())
            return Fail(TEXT("ridge compatibility"));
        if(!Mountain&&P!=Site->Part[NightglassMotion::Terraces].Get())return Fail(TEXT("terrace ownership"));
        if(P->GetNumSections()!=(Mountain?3:2))return Fail(TEXT("ridge section count"));
        int32 Total=0;
        for(int32 K=0;K<P->GetNumSections();++K)
        {
            auto* S=P->GetProcMeshSection(K);
            auto* Mat=Cast<UMaterialInstanceDynamic>(P->GetMaterial(K));
            if(!S||!Mat||!Mat->GetBaseMaterial()||Mat->GetBaseMaterial()->GetFName()!=TEXT("M_AtlasRidge"))
                return Fail(TEXT("ridge material"));
            const auto Tone=Mat->K2_GetVectorParameterValue(TEXT("Color"));
            if(Tone.B<.02f||Tone.B>1.01f||S->bEnableCollision)return Fail(TEXT("ridge pigment"));
            Total+=S->ProcIndexBuffer.Num()/3;
            for(const auto& Q:S->ProcVertexBuffer)
            {
                if(Q.UV1.ContainsNaN()||Q.UV2.ContainsNaN()||Q.UV3.ContainsNaN()||
                   FMath::Abs(Q.Position.Z*.01-Q.UV2.X)>.002||Q.UV3.X<.15||Q.UV3.X>1.001||
                   FMath::Abs(Q.UV3.Y)>1.001)return Fail(TEXT("ridge projection"));
            }
        }
        constexpr int32 Counts[]={3552,3840,2616,3120};
        if(Total!=(Mountain?3120:Counts[V.Region]))return Fail(TEXT("ridge topology"));
        (Mountain?Hills:Terraces)+=Total;
    }
    if(Ridge&&!Plain&&!Disabled()&&(!Terraces||bool(Hills)!=(V.Region==2)))return Fail(TEXT("ridge selection"));
    UE_LOG(LogTemp,Display,TEXT("Atlas ridge view=%s hills=%d terraces=%d"),V.Title,Hills,Terraces);
    int32 OpaqueFaces=0,AirFaces=0,Sections=0,Coated=0,Banks=0;
    for(int32 I=0;I<Pieces+int32(Air);++I)
    {
        const bool Sheet=I==Pieces;
        auto* C=Sheet?R.Air.Get():R.Parts[I].Get();
        if(!C||!C->IsRegistered()||!C->IsVisible()||C->IsCollisionEnabled()||C->GetGenerateOverlapEvents()||
           C->CastShadow||C->CanEverAffectNavigation()||C->GetOwner()!=Owner||
           C->GetAttachParent()!=(I?R.Parts[0].Get():Owner->GetRootComponent())||
           C->GetNumSections()!=(I?1:2))return Fail(TEXT("component isolation"));
        const auto M=C->GetComponentTransform();
        for(const AtlasMotion::V Q:{AtlasMotion::V{},AtlasMotion::V{1.,2.,3.},AtlasMotion::V{-9.,6.,1.}})
        {
            const auto P=Pose.At(Sheet?0:I,Q);
            const FVector Measured=M.TransformPosition(FVector(Q.X,Q.Y,Q.Z)*(100./AtlasMotion::Scale));
            if(FVector::Dist(Measured,FVector(P.X,P.Y,P.Z)*100.)>.15)return Fail(TEXT("pivot pose"));
        }
        for(int32 J=0;J<C->GetNumSections();++J)
        {
            ++Sections;
            const auto* S=C->GetProcMeshSection(J);
            if(!S||S->bEnableCollision||!C->GetMaterial(J)||S->ProcIndexBuffer.IsEmpty())return Fail(TEXT("draw section"));
            auto* Material=C->GetMaterial(J)->GetMaterial();
            const bool Dressed=Material&&Material->GetFName()==TEXT("M_AtlasSurface");
            if(Dressed)
            {
                if(Plain||Sheet)return Fail(TEXT("unexpected coating"));
                ++Coated;
            }
            (Sheet?AirFaces:OpaqueFaces)+=S->ProcIndexBuffer.Num()/3;
            for(const auto& Vertex:S->ProcVertexBuffer)
            {
                const auto P=M.TransformPosition(Vertex.Position);
                if(P.ContainsNaN()||FMath::Abs(P.Y)<19000.||P.SizeSquared()>115000.*115000.)
                    return Fail(TEXT("sky volume"));
                if(Dressed)
                {
                    const int32 Kind=V.Region==1?0:V.Region==2&&I==0?1:2;
                    if(Vertex.UV1.ContainsNaN()||Vertex.UV2.ContainsNaN()||Vertex.UV3.ContainsNaN()||
                       Vertex.UV2.X!=Kind||FMath::Abs(Vertex.UV2.Y)>1.00001||
                       Vertex.UV3.X<0.||Vertex.UV3.X>1.||Vertex.UV3.Y<0.||Vertex.UV3.Y>1.)
                        return Fail(TEXT("baked local surface coordinates"));
                }
                if(Sheet&&Vertex.UV1.X==2.&&Vertex.UV0.Y==0.)
                {
                    ++Banks;
                    if(Vertex.Color.A!=(Coated?0:255))return Fail(TEXT("molten deposit onset"));
                }
            }
        }
    }
    if(Active)
    {
        if((Coated||(!Plain&&Require))&&Coated!=Pieces+int32(V.Region==1))return Fail(TEXT("complete finish"));
        if(Air&&V.Region==1&&Banks!=17)return Fail(TEXT("source bank vertex count"));
        constexpr int32 Solid[]={0,9138,9388,9138},Mist[]={0,1432,1360,560};
        if(OpaqueFaces!=Solid[V.Region]||AirFaces!=(Air?Mist[V.Region]:0)||Sections>7)return Fail(TEXT("budget"));
        if(Air)
        {
            const auto State=R.Wake->K2_GetVectorParameterValue(TEXT("AtlasState"));
            const FLinearColor Expect(float(R.PosedAt),V.Still?.24f:float(Pose.Power),V.Still?0.f:1.f);
            if(!Expect.Equals(State,.0001f))return Fail(TEXT("wake parameter"));
        }
        const auto Actual=R.Lamp->K2_GetVectorParameterValue(TEXT("Color"));
        const auto Rest=V.Region==1?FLinearColor(1.03f,.177f,.032f):FLinearColor(.195f,.518f,.564f);
        const FLinearColor Lit(float(Pose.Glow.X),float(Pose.Glow.Y),float(Pose.Glow.Z));
        if(!Actual.Equals(V.Still?Rest:Lit,.0001f))return Fail(TEXT("signal intensity"));
    }
    UE_LOG(LogTemp,Display,TEXT("Atlas surface view=%s coat=%d banks=%d plain=%d"),V.Title,Coated,Banks,int32(Plain));
    T.Prior=Active?R.Parts[0].Get():Layer;
    uint32 Digest=2166136261u;
    auto Add=[&](double Value){Digest=(Digest^uint32(FMath::RoundToInt(Value*10.)))*16777619u;};
    for(const auto& Row:FluxMap(F.GetWorld()))
    {
        Add(Row.Kind);
        for(int32 I=0;I<3;++I){Add(Row.Center[I]);Add(Row.Half[I]);}
    }
    for(const auto& Spot:FluxObjectiveSites(F.GetWorld())){Add(Spot.X);Add(Spot.Y);Add(Spot.Z);}
    UE_LOG(LogTemp,Display,TEXT("Atlas view=%s wave=%d climate=%d district=%d map=%08x rng=%d sections=%d solid=%d air=%d seconds=%.3f"),
        V.Title,V.Wave,V.Region,Site->District,Digest,F.Dice.GetCurrentSeed(),Sections,OpaqueFaces,AirFaces,R.PosedAt);
    return true;
}
}

void FluxAtlasTrial(AField& F,float Previous)
{
    namespace Visit=AtlasVisual::Tour;
    static Visit::FTake T;
    if(Previous<=0.f||T.Host.Get()!=&F)
    {
        T=Visit::FTake{};
        T.Host=&F;
        T.Profile=F.P.Get();
    }
    if(T.Finished)return;
    auto Stop=[&](const TCHAR* Reason)
    {
        T.Finished=true;
        if(Reason||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Atlas FAIL shot=%d reason=%s"),T.Index,Reason?Reason:TEXT("external check"));
        }
        else UE_LOG(LogTemp,Display,TEXT("Atlas complete PASS classic=%d weather=%d views=%d"),
                    int32(AtlasVisual::Disabled()),FluxAir::Mode(),T.Index);
        FPlatformMisc::RequestExit(false);
    };
    const TCHAR* Args=FCommandLine::Get();
    if(!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Automation||F.Story||!F.P||
       T.Profile.Get()!=F.P.Get()||F.Seed!=757||F.P->CampaignSeed!=757||
       !FParse::Param(Args,TEXT("FluxTrial"))||!FParse::Param(Args,TEXT("FluxAtlas"))||
       !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("NoGamepad")))
    {Stop(TEXT("requires disposable offscreen run"));return;}
    if(F.Clock>65.f){Stop(TEXT("timeout"));return;}
    F.Ready=true;F.SavePending=false;
    if(F.Clock<.2f||FScreenshotRequest::IsScreenshotRequested())return;
    if(T.Index>=int32(UE_ARRAY_COUNT(Visit::Frames))){Stop(nullptr);return;}
    const auto& V=Visit::Frames[T.Index];
    if(!T.Staged)
    {
        if(!Visit::Frame(F,V)){Stop(TEXT("camera, district or sector setup"));return;}
        T.Staged=true;T.At=F.Clock;
        return;
    }
    if(F.Clock-T.At<.94f)return;
    if(!Visit::Inspect(F,V,T)){Stop(TEXT("inspection"));return;}
    if(FParse::Param(Args,TEXT("FluxShots")))
    {
        const FString Stem=AtlasVisual::Disabled()?TEXT("ClassicAtlas"):
            AtlasVisual::Effects()?TEXT("Atlas"):TEXT("SparseAtlas");
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Stem+V.Title+TEXT(".png")),false,false);
    }
    ++T.Index;T.Staged=false;
}
#endif
