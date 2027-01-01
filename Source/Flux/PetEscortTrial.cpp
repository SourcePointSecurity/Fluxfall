#include "Field.h"
#include "EscortPrivate.h"
#include "EscortTerrain.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPetFootprintTest,"Flux.Escort.Course",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FPetFootprintTest::RunTest(const FString&)
{
    using namespace Escort;
    struct FOpen
    {
        double Slope=0;
        bool Supported(FVector)const{return true;}
        bool Path(FVector,FVector)const{return true;}
        bool Fit(FVector,FVector B,FVector& Q)const{Q=B;Q.Z=Slope*Q.X;return true;}
        bool Pocket(FVector)const{return true;}
        bool Move(FVector A,FVector B,FVector& Q)const{return Fit(A,B,Q);}
        bool Obscures(FVector,double)const{return false;}
        bool Crowded(FVector)const{return false;}
        FVector Avoid(FVector,FVector)const{return FVector::ZeroVector;}
        double Toe(int,FVector P)const{return Slope*P.X;}
        void Refresh(){}
        void Probe(FVector,double,double,double){}
    };
    for(int Id=1;Id<=FieldPet::Count;++Id)
    for(int Hz:{20,30,60,120,240})
    {
        FOpen W;W.Slope=Id%2?.25:-.25;
        FCourse M;FSense X;X.Dt=1./Hz;X.Look=Face(0);
        for(int Step=0;Step<Hz*6;++Step)
        {
            X.Travel=Step<Hz*3?FVector(620,0,0):FVector::ZeroVector;
            X.Floor+=X.Travel*X.Dt;
            X.Floor.Z=X.Floor.X*W.Slope;
            X.Eye=X.Floor+Lift(160);
            M.Tick(W,X,Id);
            if(!M.Placed||FMath::Abs(M.Feet.Z-M.Feet.X*W.Slope)>.01||M.Speed>1511||
                M.Pose.Stride<0||M.Pose.Stride>1||M.Root.ContainsNaN())
            {
                AddError(TEXT("Footprint escaped sloped path"));return false;
            }
        }
        TestTrue(TEXT("Settle without warping"),M.Shown&&M.Pose.Settle>.93f&&M.Recoveries==0);
        X.Armed=true;
        X.Look=(M.Feet+Lift(EyeHeight(Id))-X.Eye).GetSafeNormal();
        TestFalse(TEXT("Never hide the reticle"),M.Tick(W,X,Id));
        X.Floor.X+=2400.;
        TestFalse(TEXT("Clear stale root on discontinuity"),M.Tick(W,X,Id));
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "Breakshore.h"
#include "PolarGallery.h"
#include "WeatherlinePrivate.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "UObject/Package.h"

bool FluxPartnerRoom(AField& F,FEscortRuntime& R);

namespace ShoreFootTest
{
// Shared with the standalone replay. A fixed 60 Hz crossing puts both
// travelers through the same entrance at a measured 4.5 metres per second.
constexpr int GroundIds[]={11,13,15,17,19};
constexpr int LastStep=66;
constexpr double BootX=373.,PetX=286.;
constexpr Weatherline::V CameraSite{535.,935.,98.},TargetSite{344.,703.,5.};
constexpr double When(int Frame){return 3.+double(Frame)/60.;}
inline double PathY(bool Pet,int Seat,int Frame)
{
    const double X=Pet?PetX:BootX;
    return Breakshore::Bank(Breakshore::Strand,X,Seat)-(Pet?272.:235.)+Frame*7.5;
}
inline FEscortPose Stride(int Id,int Frame)
{
    FEscortPose P;
    P.Id=Id;P.Tier=2;P.Bond=12;P.Dt=1.f/60.f;
    P.Time=float(When(Frame));P.Move=1.f;P.Speed=450.f;
    P.Stride=float(std::fmod(.535+double(Frame)*4.1/60.,1.));
    return P;
}

// Count the full-size sole cards on dry sand, ignoring spray and the small
// highlight over each mark. Salt-darkened cards stand a little higher to
// clear the decorative wet rim over the physical floor.
inline int InFrame(int Id,const Weatherline::FStream& Stream,const Weatherline::FView& View,
                   Weatherline::V Facing,Weatherline::V Vertical,int (&Seen)[2])
{
    namespace W=Weatherline;
    const auto PetKind=W::Tripod(Id)?W::EShape::Scuff:W::EShape::Paw;
    return Stream.Paint(View,[&](const W::FCard& Card){
        if(Card.Alpha<.04||(Card.Kind!=PetKind&&Card.Kind!=W::EShape::Sole))return;
        for(int J=0;J<Stream.Count;++J){
            const auto& Mark=Stream.Stamps[J];
            if(Mark.Shape!=Card.Kind||Mark.Salt<=0.||
               std::abs(Card.U.Len()-Mark.Width)>.01||std::abs(Card.W.Len()-Mark.Length)>.01)continue;
            const auto Delta=Card.Mid-Mark.Base;
            const double H=Delta.Dot(Mark.N);
            if(H<0.||H>4.||(Delta-Mark.N*H).Squared()>.01)continue;
            const auto Offset=Card.Mid-View.Eye;
            const double Along=Offset.Dot(Facing);
            if(Along>60.&&std::abs(Offset.Dot(View.Right))<Along*.69&&
               std::abs(Offset.Dot(Vertical))<Along*.36)++Seen[Card.Kind==PetKind?1:0];
            break;
        }
    });
}

// The regular escort trial exercises the companion's own route. Here the
// camera and both paths are staged so the footprints can be read separately.
// The rendered soles, player stride, collision probes, salt transfer and
// lifetime are all provided by the same code used in the live encounter.
static void Run(AField& F,float Previous)
{
    namespace W=Weatherline;
    namespace B=Breakshore;
    struct FVisit
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<AActor> Animal;
        TSharedPtr<ShoreRig::FRig> Rig;
        TUniquePtr<FTraceCanvas> Ink;
        int Index=0,Phase=0,Seat=-1,Photos=0,Pairs=0,Faded=0,Checks=0,Boots=0,Paws=0,Peak=0;
        int Wet[2]{},Carried[2]{};
        double LastSalt[2]{1.,1.};
        bool End=false;
    };
    static FVisit S;
    if(S.Owner.Get()!=&F||Previous<=0.f){S=FVisit{};S.Owner=&F;}
    if(S.End)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* Motor=F.GetCharacterMovement();
    auto* World=F.GetWorld();
    const auto* Flags=FCommandLine::Get();
    const bool Shots=FParse::Param(Flags,TEXT("FluxShots"));
    auto Release=[&](){
        if(S.Ink){S.Ink->Stop();S.Ink.Reset();}
        if(S.Rig){ShoreRig::Free(*S.Rig);S.Rig.Reset();}
        if(S.Animal.IsValid())S.Animal->Destroy();
        S.Animal.Reset();
    };
    auto Finish=[&](bool Good){
        S.End=true;
        Release();
        F.TrialFail|=!Good;
        UE_LOG(LogTemp,Display,TEXT("ShoreTracks complete %s walkers=%d pairs=%d faded=%d photos=%d writes=%d checks=%d boots=%d paws=%d peak=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Index,S.Pairs,S.Faded,S.Photos,
            F.P?int(F.P->SaveRevision()):-1,S.Checks,S.Boots,S.Paws,S.Peak);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool Good,const TCHAR* What){
        ++S.Checks;
        if(Good)return true;
        UE_LOG(LogTemp,Error,TEXT("ShoreTracks FAIL %s row=%d phase=%d wet=%d/%d carry=%d/%d clock=%.3f"),
            What,S.Index,S.Phase,S.Wet[0],S.Wet[1],S.Carried[0],S.Carried[1],F.Clock);
        Finish(false);
        return false;
    };
    if(!Check(PC&&Motor&&World&&F.Eye&&F.P&&F.Test&&F.TrialMode&&!F.Automation&&!F.Story&&!F.Practice&&
        !F.Proof.Active&&!F.SaveFail&&!F.TrialFail&&F.Clock<90.f&&F.P->GetOuter()==GetTransientPackage()&&
        !F.P->ReadOnly()&&!F.P->SaveRevision()&&FParse::Param(Flags,TEXT("NoGamepad"))&&
        FParse::Param(Flags,TEXT("RenderOffscreen"))&&!FParse::Param(Flags,TEXT("NoWeatherline")),
        TEXT("isolated profile and enabled footprints")))return;
    if(S.Phase||S.Index)F.Wait=.5f;
    if(F.Clock<.35f||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    if(S.Index==int(UE_ARRAY_COUNT(GroundIds))){
        Finish(S.Pairs==5&&S.Faded==5&&S.Photos==(Shots?5:0)&&S.Boots>=15&&S.Paws>=15&&
            S.Peak>=2&&S.Peak<=W::Batch);
        return;
    }
    const int Id=GroundIds[S.Index];
    const int District=B::ShoreCard(B::Strand,0);
    if(!S.Phase){
        F.Ready=true;F.Menu=F.Dead=F.Chart=F.Clear=false;
        auto& P=*F.P;
        P.JourneyId=0;P.Hero=0;P.PetSlot=0;P.Level=28;P.Equip(0);
        P.CampaignSeed=F.Seed=757;P.CacheWave=0;
        P.Wave=PolarGallery::Sector(F.Seed,District);
        if(!Check(P.Wave>0,TEXT("beach on campaign deck")))return;
        F.Wait=0.f;F.Sector();F.Wait=.5f;
        for(auto& Unit:F.Bots)if(IsValid(Unit.Actor))Unit.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
        F.HasBoss=F.BossPending=F.Opening.Active=false;
        F.Left=83;F.Spawn=999;F.Anomaly=0;F.HP=P.MaxHP();F.SinceHit=5;
        F.Evade=F.Hurt=F.Bind=F.ToastTime=F.Turbo=F.Slide=0;
        Motor->StopMovementImmediately();Motor->DisableMovement();
        ++S.Phase;
        return;
    }
    auto* Stage=B::Find(World);
    if(!Check(Stage&&Stage->Sites.District==District&&Stage->Ocean.IsValid(),TEXT("sunny strand")))return;
    if(S.Phase==1){
        const auto& Channels=Stage->Sites.Channels;
        S.Seat=Channels.IndexOfByPredicate([](const B::FChannel& Lane){
            return Lane.Origin.Equals(FVector(4000.,0.,0.),1.);
        });
        if(!Check(S.Seat>=0&&W::Legs(Id)==ShoreRig::Shape(Id).Legs,TEXT("entrance and rig")))return;
        FActorSpawnParameters Params;
        Params.Owner=&F;Params.ObjectFlags|=RF_Transient;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Actor=World->SpawnActor<AActor>(Params);
        if(!Check(IsValid(Actor),TEXT("transient companion")))return;
        S.Animal=Actor;Actor->SetActorEnableCollision(false);Actor->SetActorTickEnabled(false);
        auto* Root=NewObject<USceneComponent>(Actor);
        Root->SetCanEverAffectNavigation(false);
        Actor->SetRootComponent(Root);Root->RegisterComponent();
        S.Rig=ShoreRig::Assemble(*Actor,Id,2);
        S.Ink=MakeUnique<FTraceCanvas>();
        if(!Check(S.Rig.IsValid(),TEXT("both detail tiers")))return;
        for(int J=0;J<2;++J){S.Wet[J]=S.Carried[J]=0;S.LastSalt[J]=1.;}
        ++S.Phase;
        return;
    }
    if(!Check(S.Animal.IsValid()&&S.Rig&&S.Ink&&Stage->Sites.Channels.IsValidIndex(S.Seat),
              TEXT("live companion and channel")))return;
    const auto& Lane=Stage->Sites.Channels[S.Seat];
    auto& Surface=*S.Ink;
    const int Frame=S.Phase-2;
    if(Frame<=LastStep){
        const auto Heading=Lane.Side.Rotation();
        const double Height=F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+1.8;
        F.SetActorLocation(Lane.At(BootX,PathY(false,S.Seat,Frame),Height),false,nullptr,
                           ETeleportType::TeleportPhysics);
        PC->SetControlRotation(Heading);
        Motor->StopMovementImmediately();
        Motor->SetMovementMode(MOVE_Walking);
        F.Age=float(When(Frame));
        auto Pose=Stride(Id,Frame);
        S.Animal->SetActorLocationAndRotation(Lane.At(PetX,PathY(true,S.Seat,Frame)),Heading);
        GroundPet::FHeels Heels{};
        ShoreRig::Drive(*S.Rig,Pose,&Heels);
        if(!Check(Motor->IsMovingOnGround()&&Heels.Id==Id&&Heels.Mask&&
                  Heels.Mask<(1<<W::Legs(Id))&&Heels.Speed==Pose.Speed,TEXT("paired grounded gait")))return;
        const auto Before=Surface.Stream.Index;
        Surface.Play(F,Heels);
        const auto Added=Surface.Stream.Index-Before;
        if(!Check(!Surface.Failed&&Added<=2u&&Surface.Peak<=19&&Surface.WorstHeel<=8.,
                  TEXT("bounded footprint work")))return;
        for(int K=1;K<=int(Added);++K){
            const auto& Mark=Surface.Stream.Stamps[(Surface.Stream.Head+W::Capacity-K)%W::Capacity];
            const int Who=Mark.Pet?1:0;
            const auto Kind=Who?(W::Tripod(Id)?W::EShape::Scuff:W::EShape::Paw):W::EShape::Sole;
            const FVector Spot(Mark.Base.X,Mark.Base.Y,Mark.Base.Z);
            if(!Check(Mark.Pet==(Who?Id:0)&&Mark.Shape==Kind&&
                      Mark.Event==(Who?W::EContact::Pet:W::EContact::Walk)&&
                      Mark.Bed!=W::EBed::Snow&&Mark.Bed!=W::EBed::Kiln,TEXT("species and floor identity")))return;
            if(Stage->Soaked(Spot)){
                ++S.Wet[Who];
                if(!Check(Mark.Salt==0.&&!S.Carried[Who],TEXT("entry saturates the sole")))return;
            }else if(Mark.Salt>0.){
                if(!Check(S.Wet[Who]>0&&Mark.Salt<S.LastSalt[Who],TEXT("separate drying histories")))return;
                S.LastSalt[Who]=Mark.Salt;
                ++S.Carried[Who];
            }
        }
        ++S.Phase;
        return;
    }
    if(Frame<=LastStep+8){
        // Turn back toward the water while the most recent tracks are fresh.
        Motor->StopMovementImmediately();Motor->DisableMovement();
        if(F.Weapon)F.Weapon->SetVisibility(false,true);
        F.Eye->SetFieldOfView(74.f);
        F.SetActorLocation(Lane.At(CameraSite.X,CameraSite.Y,CameraSite.Z),false,nullptr,ETeleportType::TeleportPhysics);
        const auto LookAt=Lane.At(TargetSite.X,TargetSite.Y,TargetSite.Z);
        PC->SetControlRotation((LookAt-F.Eye->GetComponentLocation()).Rotation());
        F.Age=float(When(Frame));
        auto Rest=Stride(Id,LastStep);
        Rest.Time=F.Age;Rest.Move=0;Rest.Speed=0;Rest.Yaw=-31.f;
        ShoreRig::Drive(*S.Rig,Rest);
        Surface.Draw(F);
        if(!Check(S.Wet[0]>0&&S.Wet[1]>0&&S.Carried[0]>=2&&S.Carried[1]>=2&&
                  Surface.Boots.Owner==0&&Surface.Paws.Owner==Id&&Surface.Visible&&
                  Surface.Mesh.IsValid()&&Surface.Mesh->GetNumSections()==1&&Surface.Current>=4&&
                  Surface.Current<=W::Batch&&Surface.Mesh->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
                  !Surface.Mesh->CanEverAffectNavigation()&&!Surface.Mesh->CastShadow,
                  TEXT("two visible trails in one nonphysical section")))return;
        if(Frame==LastStep+5){
            W::FView View;
            const auto Eye=F.Eye->GetComponentLocation(),Right=F.Eye->GetRightVector();
            View.Eye={Eye.X,Eye.Y,Eye.Z};View.Right={Right.X,Right.Y,Right.Z};
            View.Time=F.Age;View.Quiet=Surface.Quiet;View.Flash=W::Sat(F.OutputCab.Applied.Flash*.01);
            int Seen[2]{};
            const auto Front=F.Eye->GetForwardVector(),Top=F.Eye->GetUpVector();
            const int Painted=InFrame(Id,Surface.Stream,View,{Front.X,Front.Y,Front.Z},{Top.X,Top.Y,Top.Z},Seen);
            if(!Check(Painted==Surface.Current&&Seen[0]>0&&Seen[1]>0,TEXT("boot and paw in frame")))return;
            const int Boots=Surface.Prints[0],Paws=Surface.Prints[Id];
            UE_LOG(LogTemp,Display,TEXT("ShoreTracks sample species=%d legs=%d boots=%d paws=%d wetBoots=%d wetPaws=%d carryBoots=%d carryPaws=%d seenBoots=%d seenPaws=%d cards=%d rays=%d heel=%.3f writes=%d"),
                Id,W::Legs(Id),Boots,Paws,S.Wet[0],S.Wet[1],S.Carried[0],S.Carried[1],Seen[0],Seen[1],
                Painted,Surface.Peak,Surface.WorstHeel,int(F.P->SaveRevision()));
            ++S.Pairs;
            S.Boots+=Boots;S.Paws+=Paws;S.Peak=FMath::Max(S.Peak,Surface.Maximum);
            if(Shots){
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                    FString::Printf(TEXT("ShoreTracks%02d.png"),Id),false,false);
                ++S.Photos;
            }
        }
        ++S.Phase;
        return;
    }
    F.Age+=7.f;
    Surface.Draw(F);
    if(!Check(!Surface.Stream.Active(F.Age)&&!Surface.Visible&&
              Surface.Mesh.IsValid()&&!Surface.Mesh->IsVisible(),TEXT("both trails expired")))return;
    ++S.Faded;
    Release();
    ++S.Index;
    S.Phase=0;
}
}

void FluxPetEscortTrial(AField& F,float Previous)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxShoreTracks"))){
        ShoreFootTest::Run(F,Previous);
        return;
    }
    struct FRun
    {
        TWeakObjectPtr<AField> Pawn;
        TWeakObjectPtr<AActor> Old;
        bool Finished=false,Images=false,Ramp=false;
        int32 Checks=0,Views=0,Low=0,Contacts=0,Climb=0,Apex=0,Drop=0,Walk=0;
        int32 Ticks=0,PeakQueries=0;
        double Us=0;
        float LastShot=-1,StopAt=-1;
    };
    static FRun S;
    if(S.Pawn.Get()!=&F||Previous<=0){S={};S.Pawn=&F;}
    if(S.Finished)return;
    const float Now=F.Clock,Dt=Now-Previous;
    const bool Shore=FParse::Param(FCommandLine::Get(),TEXT("FluxShoreEscort"));
    const int SweepSize=Shore?FieldPet::Silt-FieldPet::Nacre+1:5;
    const bool Partners=FParse::Param(FCommandLine::Get(),TEXT("FluxPartnerView"));
    auto* PC=Cast<APlayerController>(F.GetController());
    float Forward=0;
    bool Send=false;
    ON_SCOPE_EXIT
    {
        if(Send&&PC)
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                EKeys::Gamepad_LeftY,S.Finished?0.f:Forward,Dt,1,FPlatformTime::Cycles64()));
    };
    auto& R=F.PetEscort.State;
    auto Finish=[&](bool Passed,const TCHAR* Why)
    {
        S.Finished=true;F.TrialFail|=!Passed;
        if(F.TrialFail)
        {
            UE_LOG(LogTemp,Error,TEXT("PetEscort complete FAIL %s checks=%d t=%.3f pet=%d age=%.2f pos=%s root=%s idle=%.2f hits=%d vis=%d lane=%d"),
                Why,S.Checks,Now,F.Pets.Id,F.Age,*F.GetActorLocation().ToString(),
                R?*R->Motion.Root.ToString():TEXT("-"),R?R->Motion.Settle:0.,F.Pets.Contacts,
                R&&!R->Hidden,R?R->Motion.Route.Choice:-1);
        }
        else UE_LOG(LogTemp,Display,TEXT("PetEscort complete PASS checks=%d views=%d species=%d strikes=%d far=%d walk=%d slope=%d/%d/%d tickUs=%.2f peakQueries=%d saves=0 t=%.2f"),
            S.Checks,S.Views,SweepSize,S.Contacts,S.Low,S.Walk,S.Climb,S.Apex,S.Drop,S.Us/FMath::Max(1,S.Ticks),S.PeakQueries,Now);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool Valid,const TCHAR* Why){++S.Checks;if(!Valid)Finish(false,Why);return Valid;};
    const auto* Flags=FCommandLine::Get();
    const bool Tracks=!FParse::Param(Flags,TEXT("NoWeatherline"));
    if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&PC&&
        F.P&&F.Eye&&!F.Dead&&Now<25.f+6.6f*SweepSize&&!F.TrialFail&&!F.SaveFail&&F.P->GetOuter()==GetTransientPackage()&&
        !F.P->ReadOnly()&&!F.P->SaveRevision()&&FParse::Param(Flags,TEXT("FluxPetEscort"))&&
        FParse::Param(Flags,TEXT("NoGamepad"))&&FParse::Param(Flags,TEXT("RenderOffscreen")),
        TEXT("isolated trial or timeout")))return;
    Send=true;
    auto At=[&](float T){return Previous<T&&T<=Now;};
    auto View=[&](const TCHAR* Name)
    {
        if(!S.Images||Now-S.LastShot<.16f)return;
        const auto File=FString::Printf(TEXT("Escort%02d%s.png"),++S.Views,Name);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
        S.LastShot=Now;
    };
    auto Stats=[&]()
    {
        if(!R)return;
        S.Us+=R->TickUs;S.Ticks+=R->Samples;S.PeakQueries=FMath::Max(S.PeakQueries,R->PeakQueries);
    };
    auto& P=*F.P;
    auto Live=[&](int32 Id)
    {
        return R&&R->Live()&&R->Species==Id&&!R->Hidden&&R->Motion.Placed&&
            !R->Actor->GetActorEnableCollision()&&!R->Actor->IsActorTickEnabled()&&
            !R->Mouth.ContainsNaN()&&(R->Mouth-R->Motion.Root).Size()<200.&&
            !F.PetEscort.Source(F).IsNearlyZero();
    };
    auto Begin=[&](int32 Id,bool Ascent)
    {
        F.Ready=true;P.CampaignSeed=F.Seed=757;P.Equipped=0;P.Level=8;
        P.Wave=Ascent?30:1;P.PetSlot=Id;
        P.PetTrees.Init(0,FieldPet::Count);P.PetXP.Init(0,FieldPet::Count);
        P.PetXP[Id-1]=FieldPet::Threshold(Id%2?6:12)-6;
        if(Ascent)PolarGallery::Restore44(P);
        F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;
        F.Pets.Cooldown=F.Pets.Period=100;
        if(!Check(!R&&F.Pets.Id==Id&&F.Bots.Num()==1,TEXT("fresh sector, one target")))return false;
        auto& B=F.Bots[0];B.HP=B.Max=25000;B.Stun=100;B.Attack=99;
        B.Pos=B.Prev=F.Nav.OnFloor(FVector(2020,30,0));B.Turn=180;F.Anim(B,.016f,0);
        return true;
    };
    auto Settle=[&](FVector Place,FRotator Look)
    {
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(Look);
    };

    constexpr float Start=.30f,Length=6.60f;
    if(Now<Start)return;
    S.Images=FParse::Param(Flags,TEXT("FluxShots"));
    const int First=Shore?FieldPet::Nacre:Partners?FieldPet::Rime:FieldPet::Faro;
    for(int Id=First;Id<First+SweepSize;++Id)
    {
        const float From=Start+(Id-First)*Length;
        if(Now<From||Now>=From+Length)continue;
        if(At(From)){if(!Begin(Id,false))return;}
        if(At(From+.59f))
        {
            if(!Check(Live(Id)&&R->Motion.Pose.Call>0,TEXT("entry visible and emitting")))return;
            TInlineComponentArray<UPrimitiveComponent*> Pieces;
            R->Actor->GetComponents(Pieces);
            if(!Check(Pieces.Num()>=12,TEXT("articulated parts bound")))return;
            if(Shore){
                const auto& Shape=ShoreRig::Shape(Id);
                if(!Check(R->Shore.IsValid()&&!R->Air&&!R->Ground&&Pieces.Num()==Shape.Num&&
                    (Shape.Legs==0)==Escort::Sky(Id),TEXT("shore joints and locomotion")))return;
            }
            if(Partners&&!Check(bool(R->Air)==Escort::Sky(Id)&&bool(R->Ground)!=Escort::Sky(Id)&&
               (Id!=FieldPet::Rime||Pieces.Num()==24)&&(Id!=FieldPet::Brim||Pieces.Num()==26)&&
               (Id!=FieldPet::Mica||Pieces.Num()==26)&&(Id!=FieldPet::Fin||Pieces.Num()==17)&&
               (Id!=FieldPet::Lux||Pieces.Num()==18),TEXT("new companion joint count and locomotion")))return;
            for(auto* Piece:Pieces)
                if(!Check(Piece&&Piece->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
                    !Piece->CanEverAffectNavigation()&&!Piece->GetGenerateOverlapEvents(),
                    TEXT("nonphysical rig geometry")))return;
            // Line of sight is rechecked at the actual shot without adding
            // a component to the player. The test wall exists for one query.
            auto* Screen=F.GetWorld()->SpawnActor<AActor>();
            if(!Check(IsValid(Screen),TEXT("test occluder")))return;
            auto* Box=NewObject<UBoxComponent>(Screen);
            Screen->SetRootComponent(Box);Box->InitBoxExtent(FVector(19.));
            Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Box->SetCollisionResponseToAllChannels(ECR_Ignore);
            Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Box->SetCanEverAffectNavigation(false);Box->RegisterComponent();
            Screen->SetActorLocation((F.Eye->GetComponentLocation()+R->Mouth)*.5);
            const bool Fallback=F.PetEscort.Source(F).IsNearlyZero();
            if(Partners||Shore)
            {
                // A short obstacle at the paws, or an intervening shutter
                // at wing height, must block this pose without a physics body.
                const auto Offset=Escort::Face(R->Motion.Yaw)*36.;
                const auto Height=Escort::Sky(Id)?R->Motion.Offset:12.;
                Box->SetBoxExtent(FVector(6,6,8));
                Screen->SetActorLocation(R->Motion.Feet+Offset+Escort::Lift(Height));
                if(!Check(!FluxPartnerRoom(F,*R),TEXT("partner sweep rejects obstacle")))return;
            }
            Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Screen->Destroy();
            if(!Check(Fallback&&Live(Id),TEXT("wall fallback and removal")))return;
            if((Partners||Shore)&&!Check(FluxPartnerRoom(F,*R),TEXT("partner sweep clears after removal")))return;
        }
        if(At(From+1.30f))
        {
            if(!Check(Live(Id)&&R->Motion.Pose.Settle>.87f,TEXT("at rest")))return;
            View(TEXT("Rest"));
        }
        if(Now>=From+1.50f&&Now<From+2.92f)Forward=.82f;
        if(At(From+2.53f))
        {
            if(!Check(Live(Id)&&F.GetActorLocation().X>160&&R->Motion.Pose.Speed>115,TEXT("controller follow")))return;
            ++S.Walk;View(TEXT("Run"));
        }
        if(At(From+3.14f))F.Pets.Cooldown=.06f;
        if(At(From+3.45f)&&!Check(Live(Id)&&R->Motion.Pose.Wind>.1f,TEXT("aimed preparation")))return;
        if(At(From+3.71f))
        {
            if(!Check(Live(Id)&&R->Motion.Pose.Strike>0&&F.Pets.Assists==1&&F.Pets.Contacts==1&&
                !F.Bots.IsEmpty()&&F.Bots[0].HP<25000,TEXT("assist released")))return;
            ++S.Contacts;View(TEXT("Assist"));
        }
        if(At(From+4.05f))
        {
            if(!Check(Live(Id),TEXT("ready for tier upgrade")))return;
            if(Tracks)
            {
                const auto* Ink=F.Weatherline.Canvas.Get();
                if(!Check(Ink&&Id>0&&Id<=Weatherline::Species,TEXT("sector print history")))return;
                const int Legs=Weatherline::Legs(Id);
                const int Marks=Ink->Prints[Id];
                const int Other=Ink->Actions[int(Weatherline::EContact::Pet)]-Marks;
                UE_LOG(LogTemp,Display,TEXT("EscortPrints sample species=%d legs=%d marks=%d other=%d error=%.3f queries=%d"),
                    Id,Legs,Marks,Other,Ink->WorstHeel,Ink->Peak);
                if(!Check(!Ink->Failed&&Legs==Escort::Legs(Id)&&Other==0&&
                    (Legs?Marks>0:Marks==0)&&Ink->WorstHeel<=8.&&Ink->Peak<=19,
                    TEXT("registered heel contacts follow the equipped ground rig only")))return;
            }
            S.Old=R->Actor;Stats();F.Pets.Credit(F,false);
        }
        if(At(From+4.34f))
        {
            if(!Check(Live(Id)&&!S.Old.IsValid()&&R->Motion.Pose.Joy>.3f&&
                R->Tier==(Id%2?1:2),TEXT("promotion rebind and joy")))return;
            if(Id==First)View(TEXT("Promotion"));
        }
        // Reproducible displacement comparable with a travel skill. The walk
        // and the later full bridge crossing are driven by controller events.
        if(At(From+4.84f))
        {
            const auto Here=F.GetActorLocation();
            Settle(Here-FVector(FMath::Min(610.,Here.X+50.),0,0),FRotator::ZeroRotator);
        }
        if(At(From+4.94f))
        {
            if(!Check(R&&R->Motion.Pose.Low,TEXT("far detail threshold")))return;
            if(Tracks&&!Check(F.Weatherline.Canvas&&!F.Weatherline.Canvas->Step.Pet,
                TEXT("no distant heel contacts")))return;
            ++S.Low;if(Id==First+3)View(TEXT("Distance"));
        }
        if(At(From+5.75f))
        {
            if(!Check(Live(Id)&&!R->Motion.Pose.Low,TEXT("catch-up and high detail")))return;
            S.Old=R->Actor;Stats();
            P.PetSlot=0;F.Pets.Sync(F);
        }
        if(At(From+6.04f)&&!Check(!R&&!S.Old.IsValid()&&F.PetEscort.Source(F).IsNearlyZero(),TEXT("clean dismissal")))return;
        return;
    }
    if(!S.Ramp)
    {
        if(!Begin(First,true))return;
        if(!Check(!F.Nav.Spans.IsEmpty()&&!F.Nav.Layered(),TEXT("authored incline")))return;
        const auto& Span=F.Nav.Spans[0];
        Settle(Span.At(-Span.Outer()-205,0,99),FRotator(0,Span.Vertical?90:0,0));
        S.Ramp=true;return;
    }
    if(S.StopAt<0)
    {
        const auto& Span=F.Nav.Spans[0];
        const auto Walk=Span.Local(F.GetActorLocation());
        if(Walk.X<Span.Outer()+78.)Forward=.85f;
        else S.StopAt=Now;
        if(!R||!R->Motion.Placed||R->Hidden)return;
        const auto& D=R->Motion;
        const auto U=Span.Local(D.Feet);
        const auto Ground=F.Nav.OnFloor(D.Feet);
        if(!Check(FMath::Abs(D.Feet.Z-Ground.Z)<22&&D.Pose.Speed<1512&&
            FMath::Abs(D.Roll)<=8.01&&FMath::Abs(D.Pitch)<=8.01,TEXT("slope registration")))return;
        if(U.Z>120&&U.Z<264&&U.X<0&&D.Pitch>3)
        {
            if(!S.Climb)View(TEXT("Rise"));
            ++S.Climb;
        }
        if(U.Z>348&&FMath::Abs(U.X)<250)++S.Apex;
        if(U.Z>95&&U.Z<258&&U.X>0&&D.Pitch< -3)++S.Drop;
        return;
    }
    if(Now<S.StopAt+.35f)return;
    if(At(S.StopAt+.35f))
    {
        if(!Check(S.Climb>1&&S.Apex>1&&S.Drop>1&&S.Walk==SweepSize&&S.Contacts==SweepSize&&S.Low==SweepSize,TEXT("full traversal")))return;
        if(!Check(R&&R->Live(),TEXT("actor before hide")))return;
        Stats();S.Old=R->Actor;F.Menu=F.HeroPage=true;
    }
    if(At(S.StopAt+.55f))
    {
        if(!Check(R&&R->Hidden&&F.PetEscort.Source(F).IsNearlyZero(),TEXT("inspect mask")))return;
        F.Menu=F.HeroPage=false;F.ReturnHome();
        if(!Check(!R&&!S.Old.IsValid(),TEXT("return home cleanup")))return;
    }
    if(Now>S.StopAt+.96f)Finish(!S.Images||S.Views==3*SweepSize+3,TEXT("frame count"));
}
#endif
