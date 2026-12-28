#include "SkylineStage.h"
#include "SkylineFleet.h"
#include "AudioFX.h"
#include "Field.h"
#include "RailArt.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace SkylineStage
{
static_assert(UE_ARRAY_COUNT(SkylineFleet::List)==4);
static_assert(UE_ARRAY_COUNT(SkylineFleet::List[0])==SkylineCourse::Count);

bool Classic()
{
    static const bool Disabled=FParse::Param(FCommandLine::Get(),TEXT("ClassicSkyline"))||
        FParse::Param(FCommandLine::Get(),TEXT("BasicRailArt"))||
        FParse::Param(FCommandLine::Get(),TEXT("ClassicHorizon"));
    return Disabled;
}

void FDisplay::Rollback()
{
    for(auto& Weak:Pieces)
    {
        if(auto* P=Weak.Get())P->DestroyComponent();
        Weak.Reset();
    }
    Climate=INDEX_NONE;
}

void FDisplay::Apply()
{
    const auto Pose=SkylineCourse::Pose(Climate,District,Mood,Shifted,Clock);
    for(int32 I=0;I<SkylineCourse::Count;++I)
    {
        if(auto* Part=Pieces[I].Get())
        {
            const auto& J=Pose.Joint[I];
            Part->SetRelativeLocationAndRotation(FVector(J.P.X,J.P.Y,J.P.Z),FRotator(J.Pitch,J.Yaw,J.Roll));
        }
    }
}

void FDisplay::Install(AActor* Owner,int32 Zone,int32 Plan,int32 Weather,bool Split)
{
    if(Present()||Zone<0||Zone>=4||Classic()||!IsValid(Owner)||!Owner->GetRootComponent())return;
    const auto& Manifest=SkylineFleet::List[Zone];
    for(const auto& Row:Manifest)
        if(!FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("Models")/(FString(Row.Name)+TEXT(".tri"))))
        {
            UE_LOG(LogTemp,Warning,TEXT("Keeping original skyline. Missing %s"),Row.Name);
            return;
        }
    const FLinearColor Lamps[]={{1.f,.715f,.284f},{1.f,.472f,.117f},{.34f,.896f,1.f},{.28f,.951f,.845f}};
    for(int32 I=0;I<SkylineCourse::Count;++I)
    {
        auto* C=NewObject<UProceduralMeshComponent>(Owner);
        Pieces[I]=C;
        C->SetupAttachment(Owner->GetRootComponent());
        C->SetMobility(EComponentMobility::Movable);
        C->SetReceivesDecals(false);
        C->SetVisibleInRayTracing(false);
        C->SetAffectDistanceFieldLighting(false);
        C->ComponentTags.Add(FName(TEXT("ParallaxFleet")));
        // One painted vertex section includes the static lamps. No dynamic
        // material, extra lights, navigation proxy, collision or shadow map.
        RailArt::Load(C,Manifest[I].Name,Lamps[Zone],0.f,false);
        const auto* Data=C->GetNumSections()==1?C->GetProcMeshSection(0):nullptr;
        if(!Data||!C->GetMaterial(0)||Data->bEnableCollision||
           Data->ProcIndexBuffer.Num()!=3*Manifest[I].Triangles)
        {
            UE_LOG(LogTemp,Warning,TEXT("Keeping original skyline. Incomplete %s"),Manifest[I].Name);
            Rollback();
            return;
        }
        C->SetRelativeScale3D(FVector(SkylineCourse::Scale));
    }
    Climate=Zone;District=Plan;Mood=Weather;Shifted=Split;Clock=Last=0.;
    Passage={};
    Apply();
    for(auto& Weak:Pieces)
    {
        auto* C=Weak.Get();
        if(!C){Rollback();return;}
        C->RegisterComponent();
        if(!C->IsRegistered()){Rollback();return;}
    }
}

void FDisplay::Advance(double Time)
{
    if(!Present()||Time<=Last)return;
    const double Elapsed=Time-Last;
    Last=Time;
    auto* Hull=Pieces[0].Get();
    if(!Hull)return;
    UWorld* World=Hull->GetWorld();
    const auto* PC=World?World->GetFirstPlayerController():nullptr;
    const auto* Player=PC?Cast<AField>(PC->GetPawn()):nullptr;
    // Stop at the last physical pose for reduced motion. No catch-up when
    // switched back. No flash effects, camera movement or input changes.
    if(Player&&Player->Tune[6]<=.5f)return;
    const double Previous=Clock;
    Clock+=Elapsed;
    Apply();
    if(!Passage.Cross(Previous,Clock,District,Mood)||!Player||!Player->P)return;
    const auto& F=*Player;
    if(!F.Ready||F.Menu||F.Dead||F.Wait>0||F.ToastTime>0||F.HasBoss||F.Clear||F.Age<2||
       F.Proof.Active||F.Practice||F.Story||F.Automation||F.Firing||F.Cast>0||F.SinceHit<2||
       F.Skiff.Owner.IsValid()||F.Skiff.VisibleEvent())return;
    if(F.P->JourneyId==1&&(F.Trek.Pending||SkyTithe::Visit(F.P->CampaignSeed,F.P->Wave)==F.P->Wave))return;
    if(auto* Flight=Pieces[SkylineCourse::Convoy].Get())
    {
        const float Gain[]={.119f,.085f,.102f,.106f};
        FluxWorldSound(World,744+Climate,Flight->GetComponentLocation(),Gain[Climate],43700.f);
    }
}
}
