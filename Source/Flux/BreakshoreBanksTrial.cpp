#include "BreakshoreBanks.h"
#if !UE_BUILD_SHIPPING
#include "Breakshore.h"
#include "BreakshoreBankRules.h"
#include "Field.h"
#include "PolarGallery.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace Breakshore::Banks
{
// The same course, player transforms, clock advances, splash and opponent
// are used in the stock and decorated passes. Neither pass ever saves.
void Trial(AField& Field,float Previous)
{
    struct FStudy
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UProceduralMeshComponent> Prior;
        int Course=0,Frame=0,Checks=0,Photos=0,Contacts=0,Recovered=0,Meshes=0,Channels=0,Retired=0;
        int Peak=0,Steps=0,Still=0,Far=0;
        bool Done=false;
        double Gap=1000.,Height=0.,SplashBend=0.,FootBend=0.;
    };
    static FStudy Run;
    if(Previous<=0||Run.Owner.Get()!=&Field){Run={};Run.Owner=&Field;}
    if(Run.Done)return;
    auto* PC=Cast<APlayerController>(Field.GetController());
    auto* Motor=Field.GetCharacterMovement();
    auto* World=Field.GetWorld();
    const auto* Args=FCommandLine::Get();
    const bool Classic=FParse::Param(Args,TEXT("ClassicBanks"));
    const bool Shots=FParse::Param(Args,TEXT("FluxShots"));
    auto Finish=[&](bool OK){
        Run.Done=true;Field.TrialFail|=!OK;
        UE_LOG(LogTemp,Display,TEXT("BanksTrial complete %s classic=%d coasts=%d habitats=3 contacts=%d recovered=%d meshes=%d photos=%d writes=%d channels=%d peak=%d steps=%d quiet=%d far=%d retired=%d tests=%d elapsed=%.3f"),
            Field.TrialFail?TEXT("FAIL"):TEXT("PASS"),int(Classic),Run.Course,Run.Contacts,Run.Recovered,Run.Meshes,Run.Photos,
            Field.P?int(Field.P->SaveRevision()):-1,Run.Channels,Run.Peak,Run.Steps,Run.Still,Run.Far,Run.Retired,Run.Checks,Field.Clock);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool Good,const TCHAR* Goal){
        ++Run.Checks;
        if(Good)return true;
        UE_LOG(LogTemp,Error,TEXT("BanksTrial FAIL %s classic=%d coast=%d frame=%d clock=%.3f"),Goal,int(Classic),Run.Course,Run.Frame,Field.Clock);
        Finish(false);return false;
    };
    if(!Check(PC&&Motor&&World&&Field.P&&Field.Eye&&Field.TrialMode&&Field.Test&&!Field.Automation&&!Field.Practice&&
        !Field.Story&&!Field.Proof.Active&&!Field.TrialFail&&!Field.SaveFail&&Field.P->GetOuter()==GetTransientPackage()&&
        !Field.P->SaveRevision()&&Field.Clock<120.f&&FParse::Param(Args,TEXT("NoGamepad"))&&
        FParse::Param(Args,TEXT("RenderOffscreen")),TEXT("isolated disposable profile")))return;
    if(Run.Course||Run.Frame)Field.Wait=.5f;
    if(Field.Clock<.35f||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    const int Limit=Classic?3:30;
    if(Run.Course==Limit){
        const int N=Classic?0:30;
        Finish(Run.Contacts==N&&Run.Recovered==N&&Run.Meshes==N&&Run.Steps==N&&Run.Still==N&&Run.Far==N&&
            Run.Retired==(Classic?0:29)&&Run.Channels==(Classic?69:662)&&Run.Photos==(Shots?9:0));
        return;
    }
    const int Form=Run.Course%3+1;
    const int Index=Run.Course/3;
    const int District=ShoreCard(Form,Index);
    auto& P=*Field.P;
    if(!Run.Frame){
        Field.Menu=Field.Chart=Field.Dead=Field.Clear=false;
        Field.Ready=true;
        P.JourneyId=0;P.Hero=P.PetSlot=0;P.Level=34;P.Equip(0);
        P.CampaignSeed=Field.Seed=757;
        P.Wave=PolarGallery::Sector(Field.Seed,District);P.CacheWave=0;
        if(!Check(P.Wave>0,TEXT("regular coastal district available")))return;
        Field.Wait=0.f;
        Field.Sector();
        Field.Wait=.5f;
        for(auto& B:Field.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        Field.Bots.Reset();Field.Squad.Reset();Field.Orders.Reset(Field);Field.Packs.Reset();
        Field.Opening.Active=Field.HasBoss=Field.BossPending=false;
        Field.Left=90;Field.Spawn=999;Field.Anomaly=0;
        Field.HP=P.MaxHP();Field.SinceHit=6;Field.Evade=Field.Hurt=Field.ToastTime=Field.Turbo=Field.Bind=0;
        Field.Tune[6]=1.f;
        Motor->StopMovementImmediately();Motor->DisableMovement();
    }
    auto* Stage=Breakshore::Find(World);
    if(!Check(Stage&&Stage->Sites.District==District&&Stage->Ocean.IsValid()&&
        bool(Growth(*Stage))!=Classic,TEXT("correct habitat and opt-out")))return;
    const auto& Lanes=Stage->Sites.Channels;
    const int Seat=Lanes.IndexOfByPredicate([](const FChannel& C){return C.Origin.Equals(FVector(4000.,0.,0.),1.);});
    if(!Check(Seat>=0&&Lanes.Num()>=5,TEXT("regular entrance channel")))return;
    const auto& Lane=Lanes[Seat];
    FProbe View;
    auto Sample=[&](bool Full){
        return Classic?!Growth(*Stage):Inspect(*Stage,Seat,View,Full);
    };
    if(!Check(Sample(!Run.Frame),TEXT("one section, valid indices and anchored roots")))return;
    const int N=Density(Form,View.Sparse);
    const auto Layout=Place(District,Seat,1,(N-1)/2,View.Sparse);
    const auto Root=Lane.At(Layout.X,Layout.Y,Layout.Ground);
    auto SeatPlayer=[&](double Along,double Across){
        Field.SetActorLocation(Lane.At(Layout.X+Along,Layout.Y+Across,98.),false,nullptr,ETeleportType::TeleportPhysics);
    };
    auto Aim=[&](FVector Target){
        PC->SetControlRotation((Target-Field.Eye->GetComponentLocation()).Rotation());
    };
    auto Photo=[&](const TCHAR* Name){
        if(Index||!Shots)return;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Banks%d%s.png"),Form,Name),false,false);
        ++Run.Photos;
    };
    if(!Run.Frame){
        if(!Classic){
            if(!Check(!Run.Prior.IsValid()||!Run.Prior->IsRegistered(),TEXT("previous coast released")))return;
            if(Run.Course)++Run.Retired;
            if(!Check(Root.Equals(View.Root,.01)&&View.Patches==Lanes.Num()*N*2&&View.Uploads==0&&
                    View.Vertices==View.Patches*VerticesPerPatch&&View.Footsteps==0&&View.Sprays==0,
                    TEXT("deterministic distribution and clean impulses")))return;
            Run.Prior=View.Mesh;Run.Peak=FMath::Max(Run.Peak,View.Vertices);
            ++Run.Meshes;
        }
        Run.Gap=Classic?0.:View.Gap;Run.Height=View.Height;
        Run.Channels+=Lanes.Num();Run.SplashBend=Run.FootBend=0.;
        SeatPlayer(-139.,-96.);
        Aim(Root+Lane.Side*28.+FVector(0.,0.,15.));
        Stage->EnterSea(Field,true);
        Stage->Advance(.083f);
    }
    const int Frame=++Run.Frame;
    if(Frame==8){
        if(!Check(Sample(false)&&(Classic||(View.NearCount>0&&View.NearCount<View.Patches&&View.Uploads>0)),TEXT("near wind and static distance")))return;
        if(!Check(Classic||(View.Fan>1.17&&View.Fan<1.22&&
                    (Form==Offshore?View.Heads<.001:View.Heads>1.93&&View.Heads<1.98)),
                    TEXT("staggered leaf drift and seed heads or fixed limpets")))return;
        Photo(TEXT("Close"));
    }
    if(Frame==9){
        const auto Wet=Lane.At(Layout.X,Bank(Form,Layout.X,Seat)-10.,0.);
        const int Draw=Field.Dice.GetCurrentSeed();
        if(!Check(Stage->Ripple(Wet,FVector::UpVector,23.f),TEXT("splash reached the bank")))return;
        Stage->Advance(.119f);
        if(!Check(Sample(true)&&Field.Dice.GetCurrentSeed()==Draw,TEXT("unaltered stream and dry footprint under spray")))return;
        if(!Classic){
            if(!Check(View.Sprays>0&&View.Force>3.&&View.Offset>.15,TEXT("damped splash impulse")))return;
            ++Run.Contacts;Run.SplashBend=View.Force;
            Run.Gap=FMath::Min(Run.Gap,View.Gap);
        }
    }
    if(Frame==10)Photo(TEXT("Bend"));
    if(Frame==11){
        Stage->Advance(.86f);
        if(!Check(Sample(false)&&(Classic||View.Force<.001),TEXT("spray settled")))return;
        if(!Classic)++Run.Recovered;
        SeatPlayer(-52.,11.);Stage->EnterSea(Field,true);
        SeatPlayer(5.,11.);
        Motor->Velocity=Lane.Forward*1480.;
        const int Draw=Field.Dice.GetCurrentSeed();
        Stage->EnterSea(Field,true);
        Motor->StopMovementImmediately();
        Stage->Advance(.121f);
        if(!Check(Sample(true)&&Field.Dice.GetCurrentSeed()==Draw,TEXT("unaltered stream and dry footprint under footsteps")))return;
        if(!Classic){
            if(!Check(View.Footsteps>0&&View.Force>9.&&View.Offset>3.,TEXT("swept dash bends leaves")))return;
            ++Run.Steps;Run.FootBend=View.Force;
            Run.Gap=FMath::Min(Run.Gap,View.Gap);
        }
        Stage->Advance(.83f);
        Field.Tune[6]=0.f;
        Stage->EnterSea(Field,true);Stage->Advance(.09f);
        if(!Check(Sample(true)&&(Classic||(View.Quiet&&View.NearCount==0&&View.Offset<.001&&View.Force<.001)),
                  TEXT("reduced motion restores every vertex")))return;
        const int Prior=View.Uploads;
        Stage->Advance(.19f);
        if(!Check(Sample(false)&&View.Uploads==Prior,TEXT("no repeated still uploads")))return;
        if(!Classic)++Run.Still;
        Field.Tune[6]=1.f;
        Field.SetActorLocation(Lane.At(-4000.,0.,98.),false,nullptr,ETeleportType::TeleportPhysics);
        Stage->EnterSea(Field,false);Stage->Advance(.096f);
        if(!Check(Sample(true)&&View.Offset<.001,TEXT("distant growth remains at rest")))return;
        if(!Classic)++Run.Far;
        UE_LOG(LogTemp,Display,TEXT("BanksTrial sample district=%d habitat=%d seats=%d patches=%d sparse=%d vertices=%d faces=%d gap=%.2f height=%.2f spray=%.2f stride=%.2f uploads=%d updates=%d us=%.2f writes=%d"),
            District,Form,Lanes.Num(),View.Patches,int(View.Sparse),View.Vertices,View.Faces,Run.Gap,Run.Height,
            Run.SplashBend,Run.FootBend,View.Uploads,View.Updated,View.Cost,int(P.SaveRevision()));
        if(!Index){
            SeatPlayer(-455.,-150.);
            Field.AddBot(1);
            if(!Check(Field.Bots.Num()==1&&IsValid(Field.Bots[0].Actor),TEXT("single stock combat silhouette")))return;
            auto& B=Field.Bots[0];
            B.Stun=0;B.Wind=B.Dash=B.Lift=0;B.Attack=900;B.Variant=0;
            B.Pos=B.Prev=Lane.At(Layout.X+437.,Layout.Y-158.,0.);
            B.Actor->SetActorLocationAndRotation(B.At(85.f),FRotator(0.,Lane.Forward.Rotation().Yaw+180.,0.));
            Aim(B.At(79.f)+Lane.Side*24.);
            Stage->EnterSea(Field,true);
        }
    }
    if(!Index&&Frame==20){
        if(!Check(Field.Bots.Num()==1,TEXT("combatant retained until capture")))return;
        const auto& B=Field.Bots[0];
        if(!Check(IsValid(B.Actor)&&!B.Actor->IsHidden()&&B.HP>0&&Field.HP==P.MaxHP(),TEXT("visible combatant and no damage")))return;
        Photo(TEXT("Combat"));
    }
    if(Frame>=(Index?12:21)){++Run.Course;Run.Frame=0;}
}
}
#endif
