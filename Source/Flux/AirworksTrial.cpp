#include "Airworks.h"
#include "CausewayRules.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Galleria.h"
#include "PolarGallery.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace Airworks::Study
{
struct FShot
{
    const TCHAR* Name;
    int32 Card;
    bool Outside;
    int32 Preferred;
    bool Still=false;
    bool Wide=false;
};
// Pin only the two historical LightTrial plans. Use the active deck for the
// early general campaign district and the later refrigeration hall.
static constexpr FShot Views[]={
    {TEXT("Shop"),0,false,-1},
    {TEXT("Street"),0,true,-1},
    {TEXT("ColdHall"),64,false,2},
    {TEXT("ColdStill"),64,false,2,true},
    {TEXT("Rail"),90,false,0},
    {TEXT("Sky"),110,false,2},
    {TEXT("Power"),30,false,1},
    {TEXT("Copper"),29,false,0,false,true},
    {TEXT("Firebox"),29,false,0}
};
struct FRun
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> PrevFan;
    TWeakObjectPtr<USpotLightComponent> PrevBeam;
    FVector Camera{},Focus{};
    double Angle=0.;
    float Started=0.f;
    int32 Loaded=-1,Index=0,Mount=-1;
    bool Waiting=false,Done=false;
};
static bool Load(AField& F,FRun& S,const FShot& V)
{
    if(S.Loaded==V.Card)return true;
    if(V.Card==29||V.Card==30)
    {
        F.P->Wave=V.Card==29?9:71;
        PolarGallery::Restore44(*F.P);
        F.P->BeaconWave=0;
    }
    else
    {
        F.P->Wave=PolarGallery::Sector(757,V.Card);
        if(F.P->Wave<=0)return false;
        F.P->CacheWave=0;
    }
    F.P->Equip(0);
    F.Sector();
    if(S.PrevFan.IsValid()&&S.PrevFan->IsRegistered())return false;
    if(S.PrevBeam.IsValid()&&S.PrevBeam->IsRegistered())return false;
    S.Loaded=V.Card;
    F.GetCharacterMovement()->StopMovementImmediately();
    F.GetCharacterMovement()->DisableMovement();
    F.Spawn=999;F.Left=28;F.Anomaly=0;F.BossPending=false;F.HasBoss=false;
    for(auto& B:F.Bots){StormWarden::Silence(B);if(IsValid(B.Actor))B.Actor->Destroy();}
    F.Bots.Reset();
    if(V.Card==29)return F.District==TEXT("Furnace Mile");
    if(V.Card==30)return F.District==TEXT("Sky Garden");
    return Breakshore::Card(uint32(F.LayoutSeed),F.P->Wave)==V.Card;
}
static bool Set(AField& F,FRun& S,const FShot& V)
{
    if(!Load(F,S,V))return false;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* Scene=Airworks::Probe(F.GetWorld());
    if(!PC||!Scene||Scene->Study.Count<1)return false;
    F.ToastTime=0;F.Menu=F.Chart=false;F.LineOps.Present=false;
    F.Tune[6]=V.Still?0.f:1.f;
    if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
    const auto& Plan=Scene->Study;
    if(Scene->Rows.Count!=(Classic()?0:Plan.Count))return false;
    if(!Classic())
    {
        S.PrevFan=Scene->Units[0].Fan;
        S.PrevBeam=Scene->Beams[0].Lens;
    }
    FCollisionQueryParams Query(NAME_None,false,&F);
    const auto Blocked=[&](FVector A,FVector B){return F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,Query);};
    S.Mount=-1;
    if(V.Wide)
    {
        // Same eye and aim as Aperture22Copper.
        const auto* Hall=FluxMap(F.GetWorld()).FindByPredicate([](const FFluxMapRect& R){
            return R.Kind==2&&R.Half.X>1730.&&R.Half.Y>1730.;
        });
        if(!Hall)return false;
        const FVector O=Hall->Center;
        const auto Sill=[&](FVector D){return Blocked(O+D*1480.+FVector(0,0,83),O+D*1860.+FVector(0,0,83));};
        const bool X=Sill(FVector::ForwardVector);
        if(X==Sill(FVector::RightVector))return false;
        const FVector Along=X?FVector::RightVector:FVector::ForwardVector;
        const FVector Right=FVector::CrossProduct(FVector::UpVector,Along);
        S.Camera=O-Along*1390.+FVector(0,0,166);
        S.Focus=O+Right*284.+FVector(0,0,218);
        int32 FarWall=0;
        for(int I=0;I<Plan.Count;++I)
        {
            const FSurvey& R=Plan.Slots[I];
            const FVector Q=FVector(R.X,R.Y,R.Z)-O;
            if(!R.Exterior&&FMath::Abs((Q|Along)-1696.)<.1&&FMath::Abs(Q|Right)<1300.)
            {++FarWall;S.Mount=I;}
        }
        if(FarWall!=2||!F.Nav.Walkable(S.Camera))return false;
    }
    else
    {
        double Best=-1.;
        for(int I=0;I<Plan.Count;++I)
        {
            const FSurvey& R=Plan.Slots[I];
            if(R.Exterior!=V.Outside||(V.Preferred>=0&&int(R.Bank)!=V.Preferred))continue;
            const FVector N(R.NX,R.NY,0.),Side(-R.NY,R.NX,0.);
            const FVector Mid(R.BaseX(),R.BaseY(),R.Z);
            const FVector Aim=Mid+N*20.+Side*(R.Long?38.:0.)*R.Size;
            for(double D:{380.,290.,460.,220.,650.})
            {
                const double RangeCM=FMath::Max(220.,R.Size*D);
                for(double Shift:{.13,-.13,.35,-.35,0.,.54,-.54})
                {
                    const FVector Eye=FVector(Mid.X,Mid.Y,166.)+N*RangeCM+Side*(RangeCM*Shift);
                    const double Weight=1200.+R.Size*180.-FMath::Abs(D-380.)-FMath::Abs(Shift-.13)*100.;
                    if(Weight<=Best||!F.Nav.Walkable(Eye)||Blocked(Eye,Aim)||
                       Blocked(Eye,Mid+N*20.-Side*66.*R.Size)||
                       Blocked(Eye,Mid+N*20.+Side*81.*R.Size))continue;
                    Best=Weight;S.Mount=I;S.Camera=Eye;S.Focus=Aim;
                }
            }
        }
        if(S.Mount<0)return false;
    }
    S.Angle=Scene->Drive.Fans[S.Mount].Angle;
    F.SetActorLocation(S.Camera-FVector(0.,0.,68.),false,nullptr,ETeleportType::TeleportPhysics);
    PC->SetControlRotation((S.Focus-S.Camera).Rotation());
    return true;
}
static bool Verify(AField& F,FRun& S,const FShot& V)
{
    const FPlant* Scene=Airworks::Probe(F.GetWorld());
    if(!Scene||!F.Eye||!F.Bots.IsEmpty()||FVector::Dist(S.Camera,F.Eye->GetComponentLocation())>12.)return false;
    const int32 Count=Scene->Rows.Count;
    if(Count<0||Count>Limit||Count!=(Classic()?0:Scene->Study.Count))return false;
    int32 Running=0,Lit=0,Lenses=0,Frames=0,Motors=0,Vertices=0,Tris=0;
    for(TActorIterator<AActor> It(F.GetWorld());It;++It)
    {
        if(!It->ActorHasTag(TEXT("FluxArena"))||It->IsActorBeingDestroyed())continue;
        TInlineComponentArray<USpotLightComponent*> Pool(*It);
        for(auto* Lamp:Pool)if(Lamp->ComponentHasTag(TEXT("AirworksWash")))
        {
            if(!Lamp->IsRegistered()||Lamp->CastShadows)return false;
            ++Lenses;if(Lamp->IsVisible())++Lit;
        }
        TInlineComponentArray<UProceduralMeshComponent*> Pieces(*It);
        for(auto* P:Pieces)
        {
            const bool Fan=P->ComponentHasTag(TEXT("AirworksRotor"));
            if(!Fan&&!P->ComponentHasTag(TEXT("AirworksCabinet")))continue;
            if(Fan)++Motors;else ++Frames;
            if(!P->IsRegistered()||!P->IsVisible()||P->GetNumSections()!=1||
               P->CanEverAffectNavigation()||P->GetGenerateOverlapEvents()||
               P->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||!P->GetMaterial(0))return false;
            const auto* Section=P->GetProcMeshSection(0);
            if(!Section||!Section->bSectionVisible||Section->bEnableCollision||
               Section->ProcIndexBuffer.IsEmpty()||Section->ProcIndexBuffer.Num()%3)return false;
            Tris+=Section->ProcIndexBuffer.Num()/3;
            Vertices+=Section->ProcVertexBuffer.Num();
            bool Luminous=false;
            for(const auto& Q:Section->ProcVertexBuffer)
            {
                if(!Q.Normal.IsNormalized()||!Q.Tangent.TangentX.IsNormalized()||Q.UV0.ContainsNaN()||
                   Q.Position.ContainsNaN()||FMath::Abs(Q.Normal|Q.Tangent.TangentX)>.0001)return false;
                Luminous|=Q.Color.A>32;
            }
            if(!Fan&&!Luminous)return false;
        }
    }
    if(Lenses!=FMath::Min(LampCount,Count)||Lit>LampCount||Motors!=Count||Frames!=Count||
       Tris!=Scene->Rows.Triangles||Tris>FaceBudget)return false;
    for(int I=0;I<Count;++I)
    {
        auto* Body=Scene->Units[I].Body.Get();
        auto* Fan=Scene->Units[I].Fan.Get();
        const auto& R=Scene->Rows.Slots[I];
        if(!Body||!Fan||!Body->GetComponentLocation().Equals(FVector(R.BaseX(),R.BaseY(),R.Z),.01)||
           !Fan->GetComponentLocation().Equals(FVector(R.HubX(),R.HubY(),R.Z),.01))return false;
        const FVector Mid(R.X,R.Y,R.Z),N(R.NX,R.NY,0.);
        if(!Fan->GetForwardVector().Equals(N,.0001)||!Body->GetForwardVector().Equals(N,.0001))return false;
        if(!F.GetWorld()->LineTraceTestByChannel(Mid+N*20.,Mid-N*9.,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))return false;
        Running+=int(Scene->Drive.Fans[I].Working);
    }
    if(Running>FullRate)return false;
    const double Change=FMath::Abs(FMath::FindDeltaAngleDegrees(S.Angle,Scene->Drive.Fans[S.Mount].Angle));
    if(!Classic()&&!V.Wide&&(V.Still?Change>.0001:Change<1.5))return false;
    uint32 Map=2166136261u;
    const auto Mix=[&](double D){Map=(Map^uint32(FMath::RoundToInt(10.*D)))*16777619u;};
    for(const auto& R:FluxMap(F.GetWorld())){Mix(R.Kind);for(int J=0;J<3;++J){Mix(R.Center[J]);Mix(R.Half[J]);}}
    for(FVector P:FluxObjectiveSites(F.GetWorld())){Mix(P.X);Mix(P.Y);Mix(P.Z);}
    const auto& Chosen=Scene->Study.Slots[S.Mount];
    UE_LOG(LogTemp,Display,TEXT("Airworks frame=%s card=%d id=%d layout=%08x seed=%d camera=%s visible=%d sections=%d vertices=%d faces=%d active=%d lit=%d rotation=%.2f"),
        V.Name,V.Card,int(Chosen.Bank),Map,F.Dice.GetCurrentSeed(),*S.Camera.ToString(),Count,Frames+Motors,Vertices,Tris,Running,Lit,Change);
    return true;
}
}

void FluxAirworksTrial(AField& F,float Previous)
{
    using namespace Airworks::Study;
    static FRun S;
    if(Previous<=0||S.Owner.Get()!=&F){S=FRun{};S.Owner=&F;}
    if(S.Done)return;
    const auto Stop=[&](const TCHAR* Reason)
    {
        S.Done=true;
        if(Reason||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Airworks FAIL frame=%d reason=%s"),S.Index,Reason?Reason:TEXT("earlier failure"));
        }
        else UE_LOG(LogTemp,Display,TEXT("Airworks PASS frames=%d classic=%d"),S.Index,int(Airworks::Classic()));
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Story||!F.P||F.P->GetOuter()!=GetTransientPackage()||
       F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||F.Seed!=757||F.P->CampaignSeed!=757||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Stop(TEXT("disposable offscreen fixture required"));return;}
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    if(F.Clock>75.f){Stop(TEXT("timeout"));return;}
    if(F.Clock<.18f||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    F.Ready=true;F.SavePending=false;
    if(S.Index>=int32(UE_ARRAY_COUNT(Views))){Stop(nullptr);return;}
    const auto& V=Views[S.Index];
    if(!S.Waiting)
    {
        if(!Set(F,S,V)){Stop(TEXT("sector, lens or wall stock"));return;}
        S.Started=F.Clock;S.Waiting=true;return;
    }
    if(F.Clock-S.Started<.86f)return;
    if(!Verify(F,S,V)){Stop(TEXT("seating, motion or component"));return;}
    if(Shots)
    {
        const FString Name=FString(Airworks::Classic()?TEXT("ClassicAirworks"):TEXT("Airworks"))+V.Name;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    }
    ++S.Index;S.Waiting=false;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAirworksSeatTest,"Flux.Art.Airworks",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FAirworksSeatTest::RunTest(const FString&)
{
    using namespace Airworks;
    const FRoom R{{3,1,29,1,0,642.},0.,0.,0.,1,0};
    TArray<FStock> Stock;
    for(int S:{-1,1})for(int D:{-1,1})
        Stock.Add(FStock{1720.*S,1005.5*D,321.,24.,738.5,321.,true});
    FSchedule Plan;
    Plan.Fit(&R,1,Stock);
    int Inside[2]={},Street[2]={};
    for(int I=0;I<Plan.Count;++I)
    {
        const auto& A=Plan.Slots[I];
        const int End=A.X>0;
        if(A.Exterior)++Street[End];else ++Inside[End];
    }
    for(int End:{0,1})
    {
        TestEqual(TEXT("Both interior returns at this end gate"),Inside[End],2);
        TestEqual(TEXT("Single exterior unit per end gate"),Street[End],1);
    }
    if(!Plan.Count)return false;
    const auto& First=Plan.Slots[0];
    Stock.Add(Reserved(First));
    TestFalse(TEXT("Obstruction veto"),Supported(First,Stock));
    FGovernor G;
    G.Start(Plan);
    int Updates=0;
    const auto Eye=FView{0.,0.,166.,double(-First.NX),0.,0.};
    const auto Move=[&](int,double){++Updates;};
    for(int I=0;I<60;++I)G.Advance(Plan,Eye,1./60.,false,1.,Move,[](int,int,double){});
    TestEqual(TEXT("Quiet motors"),Updates,0);
    for(int I=0;I<60;++I)G.Advance(Plan,Eye,1./60.,true,1.,Move,[](int,int,double){});
    TestTrue(TEXT("Near and bounded"),Updates>0&&Updates<=60*FullRate);
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAirworksCoverageTest,"Flux.Art.AirworksCoverage",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FAirworksCoverageTest::RunTest(const FString&)
{
    using namespace Airworks;
    TSet<int32> Visited;
    int32 Inside=0,Outside=0,Banks=0,Active=0,Peak=0;
    for(int32 Wave=1;Wave<=Breakshore::Count;++Wave)
    {
        FSchedule Plan{};
        int32 District=INDEX_NONE;
        if(!Witness(Wave,District,Plan)||Visited.Contains(District)||District<0||District>=Breakshore::Count||
            Plan.Count<0||Plan.Count>Limit||Plan.Triangles>FaceBudget)return TestTrue(TEXT("Layout, RNG or budget"),false);
        Visited.Add(District);
        if(Plan.Count)++Active;
        Peak=FMath::Max(Peak,Plan.Triangles);
        int32 FacesInPlan=0;
        for(int32 I=0;I<Plan.Count;++I)
        {
            const auto& S=Plan.Slots[I];
            (S.Exterior?Outside:Inside)++;
            Banks|=1<<int(S.Bank);
            FacesInPlan+=Faces(S.Bank,S.Long);
            for(int32 J=0;J<I;++J)if(Test(S,Reserved(Plan.Slots[J]))!=ECheck::Away)
                return TestTrue(TEXT("Conflicting returns"),false);
        }
        if(FacesInPlan!=Plan.Triangles)return TestTrue(TEXT("Unknown casting count"),false);
    }
    AddInfo(FString::Printf(TEXT("Airworks %d/%d districts, %d interior, %d exterior, peak %d"),Active,Visited.Num(),Inside,Outside,Peak));
    return TestTrue(TEXT("All families represented, in and out of shelter"),
        Active>=Breakshore::Count*3/4&&Banks==7&&Inside>=Active&&Outside>=Active/2);
}
#endif
