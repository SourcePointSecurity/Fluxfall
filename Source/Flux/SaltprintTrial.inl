// Included only by Weatherline.cpp in Editor and Development builds.
// Rehearse a crossing using the real collision grid and contact renderer.
// Do not generate sound or spend the campaign's random stream on a test.
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "PolarGallery.h"
#include "UnrealClient.h"

void FluxSaltprintTrial(AField& Field,float Previous)
{
    namespace B=Breakshore;
    namespace W=Weatherline;
    struct FVisit
    {
        TWeakObjectPtr<AField> Actor;
        TUniquePtr<FTraceCanvas> Surface;
        int32 Trip=0,Steps=0,Photos=0,Checks=0,Phase=0,Maximum=0,Peak=0;
        bool End=false;
    };
    static FVisit Trip;
    if(Trip.Actor.Get()!=&Field||Previous<=0.f){Trip=FVisit{};Trip.Actor=&Field;}
    if(Trip.End)return;
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Finish=[&](bool Success)
    {
        Trip.End=true;
        Field.TrialFail|=!Success;
        if(Trip.Surface){Trip.Surface->Stop();Trip.Surface.Reset();}
        UE_LOG(LogTemp,Display,TEXT("Saltprint complete %s trips=%d prints=%d photos=%d writes=%d checks=%d maxQuads=%d maxRays=%d"),
            Field.TrialFail?TEXT("FAIL"):TEXT("PASS"),Trip.Trip,Trip.Steps,Trip.Photos,Field.P?int(Field.P->SaveRevision()):-1,
            Trip.Checks,Trip.Maximum,Trip.Peak);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool Value,const TCHAR* Why)
    {
        ++Trip.Checks;
        if(!Value)
        {
            UE_LOG(LogTemp,Error,TEXT("Saltprint FAIL %s trip=%d frame=%d"),Why,Trip.Trip,Trip.Phase);
            Finish(false);
        }
        return Value;
    };
    auto* PC=Cast<APlayerController>(Field.GetController());
    auto* World=Field.GetWorld();
    auto* Motor=Field.GetCharacterMovement();
    if(!Check(PC&&Motor&&Field.Eye&&World&&Field.P&&Field.Test&&Field.TrialMode&&!Field.Automation&&
        !Field.Story&&!Field.Practice&&!Field.Proof.Active&&!Field.SaveFail&&!Field.TrialFail&&
        !Field.P->SaveRevision()&&Field.P->GetOuter()==GetTransientPackage()&&Field.Clock<95.f&&
        FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")),
        TEXT("isolated saltprint profile")))return;
    if(Trip.Trip||Trip.Phase)Field.Wait=.5f;
    if(Field.Clock<.35f||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    if(Trip.Trip==30)
    {
        Finish(Trip.Steps==120&&Trip.Photos==(Shots?3:0)&&Trip.Maximum>0&&Trip.Maximum<=W::Batch&&
            Trip.Peak>0&&Trip.Peak<=W::FDeck::Budget);
        return;
    }
    const int32 Coast=Trip.Trip%3+1;
    const int32 Card=B::ShoreCard(Coast,Trip.Trip/3);
    // Give the first view time to stream the lagoon, sand and trace materials.
    // Only the three photographed crossings need this hold.
    const bool Photograph=Shots&&Trip.Trip<3;
    const int32 PhotoAt=Trip.Trip==0?72:42;
    if(Trip.Phase==0)
    {
        Field.Ready=true;
        Field.Dead=Field.Clear=Field.Chart=Field.Menu=false;
        auto& Save=*Field.P;
        Save.JourneyId=0;Save.Hero=0;Save.PetSlot=0;Save.Level=28;Save.Equip(0);
        Save.CampaignSeed=Field.Seed=757;
        Save.Wave=PolarGallery::Sector(Field.Seed,Card);Save.CacheWave=0;
        if(!Check(Save.Wave>0,TEXT("shore district in the campaign deck")))return;
        Field.Wait=0;Field.Sector();Field.Wait=.5f;
        // Sector resets the simulation epoch. Give the five recorded heel
        // times (850 ms of lead-in) nonnegative stamps even on a paused trial.
        Field.Age=2.f;
        for(auto& Unit:Field.Bots)if(IsValid(Unit.Actor))Unit.Actor->Destroy();
        Field.Bots.Reset();Field.Squad.Reset();Field.Orders.Reset(Field);Field.Packs.Reset();
        Field.HasBoss=Field.BossPending=Field.Opening.Active=false;
        Field.Left=87;Field.Spawn=999;Field.HP=Save.MaxHP();Field.SinceHit=5;
        Field.ToastTime=Field.Hurt=Field.Bind=Field.Evade=0;
        Motor->StopMovementImmediately();Motor->DisableMovement();
        Trip.Surface=MakeUnique<FTraceCanvas>();
        ++Trip.Phase;return;
    }
    auto* Stage=B::Find(World);
    if(!Check(Stage&&Stage->Ocean&&Stage->Sites.District==Card&&Trip.Surface,TEXT("shoreline built")))return;
    auto& Surface=*Trip.Surface;
    if(Trip.Phase==1)
    {
        const auto& Channels=Stage->Sites.Channels;
        const int32 Seat=Channels.IndexOfByPredicate([](const B::FChannel& Lane){return Lane.Origin.Equals(FVector(4000.,0.,0.),1.);});
        if(!Check(Seat>=0,TEXT("entrance shallows placed")))return;
        const auto& Lane=Channels[Seat];
        bool Found=false;
        // Find a clear crossing on the entry channel. Reject any contact whose
        // footprint hits a prop or doesn't have support under all four corners.
        for(int32 Try=0;Try<46&&!Found;++Try)
        {
            const double Sign=Try%2?-1.:1.;
            const double X=double((Try/2*7+13)%23-11)*67.;
            const double Width=B::Bank(Coast,X,Seat);
            const auto Outward=Lane.Side*Sign;
            W::FStamp Line[5]{};
            bool Flat=true;
            for(int32 J=0;J<5;++J)
            {
                const int32 Leg=J%2?-1:1;
                const auto Heel=Lane.At(X+Leg*9.,Sign*(Width-37.+J*71.),2.);
                W::FRequest Request{W::Point(Heel),W::Point(Outward),W::EContact::Walk,0,Leg,.85};
                int32 Rays=0;
                W::FDeck Scene(Field,Rays);
                const bool Contact=W::Contact(Request,Field.Age-.17*(5-J),Line[J],Scene);
                Trip.Peak=FMath::Max(Trip.Peak,Rays);
                if(!Contact||Stage->Soaked(W::Vector(Line[J].Base))!=(J==0)||
                   Line[J].Bed==W::EBed::Snow||Line[J].Bed==W::EBed::Kiln){Flat=false;break;}
            }
            if(!Flat)continue;
            Found=true;
            if(!Check(!Stage->Soaked(W::Vector(Line[0].Base)+FVector(0,0,28)),TEXT("bridge above the water")))return;
            double Strength=1.01;
            for(int32 J=0;J<5;++J)
            {
                auto& S=Line[J];
                const auto Original=S;
                W::Transfer(Surface,Field,S);
                if(!J)
                {
                    if(!Check(!S.Salt&&Surface.Boots.Wetness==1.,TEXT("wet heel stores water")))return;
                    continue;
                }
                if(!(S.Salt>0.&&S.Salt<Strength&&S.Life>Original.Life))
                    UE_LOG(LogTemp,Display,TEXT("Saltprint at=%.3f heel=%d salt=%.4f prior=%.4f life=%.3f bed=%d"),
                        S.At,J,S.Salt,Strength,S.Life,int(S.Bed));
                if(!Check(S.Salt>0.&&S.Salt<Strength&&S.Life>Original.Life&&S.Radius==Original.Radius&&
                    S.Bed==Original.Bed&&S.Shape==Original.Shape&&S.Width==Original.Width&&S.Length==Original.Length,
                    TEXT("monotone, bounded drying on confirmed soles")))return;
                Strength=S.Salt;
                Surface.Stream.Push(S);
                ++Trip.Steps;
            }
            auto Test=Line[4];
            Test.At+=5.;
            W::Transfer(Surface,Field,Test);
            if(!Check(!Test.Salt&&Surface.Boots.Wetness==0.&&!Surface.Paws.Wetness,TEXT("idle evaporation and separate paw state")))return;
            const auto Position=Lane.At(X+44.,Sign*(Width+332.),98.);
            Field.SetActorLocation(Position,false,nullptr,ETeleportType::TeleportPhysics);
            // Offset the prints from the crosshair and lift the nearest
            // tread clear of the lower HUD on either side of the channel.
            const auto LookAt=Photograph?Lane.At(X+20.,Sign*(Width+177.),0.):
                Lane.At(X,Sign*(Width+137.),0.);
            PC->SetControlRotation((LookAt-Field.Eye->GetComponentLocation()).Rotation());
        }
        if(!Check(Found,TEXT("physical shoreline exit for four strides")))return;
    }
    if(Photograph)
    {
        Field.Age=2.f; // Preserve the four original contact ages while the camera settles.
        Field.Eye->SetFieldOfView(94.f);
        if(Field.Weapon)Field.Weapon->SetVisibility(false,true);
    }
    Surface.Draw(Field);
    if(!Check(Surface.Maximum>0&&Surface.Current>=4&&Surface.Current<=W::Batch&&
        Surface.Mesh.IsValid()&&Surface.Mesh->GetNumSections()==1&&
        Surface.Mesh->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
        !Surface.Mesh->CanEverAffectNavigation()&&!Surface.Mesh->CastShadow,TEXT("single shared contact surface")))return;
    Trip.Maximum=FMath::Max(Trip.Maximum,Surface.Maximum);
    if(Photograph&&Trip.Phase==PhotoAt)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Saltprint%d.png"),Coast),false,false);
        ++Trip.Photos;
    }
    if(++Trip.Phase>(Photograph?PhotoAt+3:7))
    {
        Surface.Stop();Trip.Surface.Reset();Trip.Phase=0;
        ++Trip.Trip;
    }
}
