#include "Railhead.h"
#include "Whitecap.h"
#include "RailChecks.h"
#include "PolarGallery.h"
#include "Field.h"
#include "StormWarden.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ExhibitLight.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRailheadTest,"Flux.Arena.Railhead",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRailheadTest::RunTest(const FString& Parameters)
{
    if(!TestEqual(TEXT("Sweep edge cases, immunity, activation, cooldown"),Railhead::Validate(),0))return false;
    for(uint32 Seed=0;Seed<256;++Seed)
    {
        const uint32 Base=Seed?Seed*2654435761u:757u;
        int Prev=-1,Earlier=0,Drought=0;
        for(int Deck=0;Deck<8;++Deck)
        {
            bool Seen[Railhead::Count]={};
            for(int I=1;I<=Railhead::Count;++I)
            {
                const int Wave=Deck*Railhead::Count+I;
                const int Id=Railhead::Card(Base+uint32(Wave)*7919u,Wave);
                if(Id<0||Id>=Railhead::Count||Seen[Id]||Prev==Id)
                    return TestTrue(TEXT("Unique districts in 104"),false);
                if(Id<Railhead::First)
                {
                    ++Earlier;
                    if(Whitecap::Card(Base+uint32(Earlier)*7919u,Earlier)!=Id||++Drought>7)
                        return TestTrue(TEXT("Whitecap order or interval"),false);
                }
                else
                {
                    if(Prev>=Railhead::First)return TestTrue(TEXT("Back to back passes"),false);
                    Drought=0;
                }
                Prev=Id;Seen[Id]=true;
            }
        }
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace RailTest
{
struct FRunner
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Prior;
    FVector Last=FVector::ZeroVector;
    int Step=0,Id=0,Shots=0,Switches=0;
    double Since=0,Travel=0,Normal=0;
    bool Held=false,Done=false,Checked=false;
};
static bool Audit(AField& F,const Railhead::FLine& Line)
{
    const auto& R=Line.Plan;
    if(!R.Present()||R.Doors.Num()!=4||R.Halls.Num()!=2||R.Stations.Num()!=2||
       R.Markers.Num()!=2||R.Story.Num()!=1||F.Nav.Spans.Num()!=4||Line.Sections<17||Line.Sections>180)return false;
    if(!FluxExhibit::Covers(Line.Showcase.Get(),R.Story[0].At,R.Story[0].Yaw))return false;
    for(int I=0;I<3;++I)for(auto Mesh:{Line.Cars[I],Line.Towers[I]})
        if(!Mesh.IsValid()||!Mesh->IsRegistered()||!Mesh->GetNumSections()||
           Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)return false;
    for(const auto& Sig:Line.Signals)if(!Sig.IsValid())return false;
    for(int I=0;I<2;++I)if(!Line.Strip[I].IsValid()||
        Line.Strip[I]->GetInstanceCount()!=(I?74:78))return false;
    auto* World=F.GetWorld();
    const auto* Cap=F.GetCapsuleComponent();
    const auto Body=FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius()+2.f,Cap->GetScaledCapsuleHalfHeight());
    const FCollisionQueryParams Q(NAME_None,false,&F);
    auto Clear=[&](FVector A,FVector B){return !World->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,Body,Q);};
    const FVector Up(0,0,102);
    for(double Y:{-445.,-210.,0.,210.,445.})
        if(!Clear(R.Track.At(-2560.,Y)+Up,R.Track.At(2560.,Y)+Up))return false;
    for(int I:{0,1})
    {
        if(!F.Nav.Walkable(R.Pad(I))||Clear(R.Pad(I)+Up,R.Stations[I].At+Up))return false;
        const auto& H=R.Halls[I];
        const auto D=FRotator(0,H.Yaw,0).Vector(),Side=FVector::CrossProduct(FVector::UpVector,D);
        const bool Big=FVector::Dist2D(R.Story[0].At,H.At)<2100.;
        const double Length=Big?3900.:2880.,Width=Big?1900.:899.;
        const auto Center=H.At+Up;
        if(!FluxIceRoof(World,Center)||!Clear(Center-D*Length,Center+D*Length))return false;
        for(int S:{-1,1})
        {
            const FVector Bay=Center+D*S*(Big?2160.:1550.);
            if(!Clear(Bay-Side*Width,Bay+Side*Width))return false;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Railhead OK district=%d wave=%d name=%s sections=%d doors=12 lanes=1 stations=2"),
           80+R.Id,F.P->Wave,*F.District,Line.Sections);
    return true;
}
}
#endif
void FluxRailheadTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    using namespace Railhead;
    static RailTest::FRunner T;
    if(Previous<=0||T.Owner.Get()!=&F){T=RailTest::FRunner{};T.Owner=&F;}
    if(T.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* World=F.GetWorld();
    auto* Move=F.GetCharacterMovement();
    auto* Line=FluxRailhead(World);
    auto* P=F.P.Get();
    const auto Here=F.GetActorLocation();
    const double Speed=F.GetVelocity().Size2D();
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Sprint=[&](bool On)
    {
        if(T.Held==On||!PC)return;
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftThumbstick,
            On?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        T.Held=On;
    };
    auto Finish=[&](const TCHAR* Error)
    {
        T.Done=true;Sprint(false);
        if(Error||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Railhead complete FAIL reason=%s id=%d step=%d t=%.2f at=%s speed=%.2f travel=%.2f"),
                Error?Error:TEXT("prior failure"),T.Id+80,T.Step,F.Clock,*Here.ToString(),Speed,T.Travel);
        }
        else UE_LOG(LogTemp,Display,TEXT("Railhead complete PASS districts=24 doors=288 stops=48 shots=%d walked=%.2fm switched=%d"),T.Shots,T.Travel*.01,T.Switches);
        FPlatformMisc::RequestExit(false);
    };
    if(!PC||!P||!Move||!World||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Finish(TEXT("offscreen disposable profile required"));return;}
    if(F.Clock<.22f)return;
    if(F.Clock>166||F.Clock-T.Since>34||F.Dead){Finish(TEXT("trial timeout"));return;}
    F.Ready=true;F.SavePending=false;
    auto Go=[&](int Step){T.Step=Step;T.Since=F.Clock;};
    auto View=[&](FString Name)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        ++T.Shots;
        UE_LOG(LogTemp,Display,TEXT("Railhead shot %s"),*Name);
    };
    auto Visible=[&](bool Show)
    {
        F.Weapon->SetHiddenInGame(!Show,true);
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=Show;
    };
    auto Raw=[&](double V)
    {
        if(FMath::Abs(V)<.002)return 0.f;
        return FMath::Sign(float(V))*(F.Tune[3]+float(FMath::Abs(V))*(1.f-F.Tune[3]));
    };
    auto Axis=[&](FKey Key,float Value)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Prepare=[&]()
    {
        for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
        F.Bots.Reset();F.Left=20;F.Spawn=999;F.BossPending=false;F.Anomaly=0;
        F.ToastTime=0;F.LineOps.Present=false;F.Menu=F.Chart=false;
    };
    const double Age=F.Clock-T.Since;

    if(T.Step<4&&FScreenshotRequest::IsScreenshotRequested())return;
    if(T.Step==0)
    {
        if(T.Id==24)
        {
            // Physical traversal starts at a fresh insertion. No relocation
            // of the player or changes to the line's clock below this point.
            Move->SetMovementMode(MOVE_Walking);
            P->Wave=PolarGallery::Sector(F.Seed,81);
            P->CacheWave=0;F.Sector();Prepare();Visible(true);
            T.Last=F.GetActorLocation();
            Go(4);return;
        }
        P->Wave=PolarGallery::Sector(F.Seed,80+T.Id);
        PolarGallery::Restore44(*P);
        P->LongreachWave=P->UndertowWave=P->WhitecapWave=P->Wave;
        P->CacheMask=5;
        F.Sector();
        const auto OldName=FluxDistrictName(F.LayoutSeed,false,false,false,false,false,false,false,-P->Wave);
        if(FluxRailhead(World)||P->CacheMask!=5||P->RailheadWave||F.District!=OldName||
           (T.Prior.IsValid()&&T.Prior->IsRegistered()))
        {Finish(TEXT("Whitecap migration"));return;}
        P->CacheWave=0;F.Sector();
        if(!FluxRailhead(World)||P->CacheMask||P->RailheadWave!=P->Wave)
        {Finish(TEXT("fresh card"));return;}
        const auto Name=F.District;
        P->CacheMask=5;F.Sector();
        Line=FluxRailhead(World);
        if(!Line||Line->Plan.Id!=T.Id||P->CacheMask!=5||F.District!=Name)
        {Finish(TEXT("cache or redeploy"));return;}
        T.Prior=Line->Cars[1];
        Prepare();Visible(false);
        auto& R=Line->Plan;
        if(R.Halls.Num()!=2||R.Story.Num()!=1||R.Markers.Num()!=2){Finish(TEXT("kit mounts"));return;}
        Move->DisableMovement();
        // Frame an approaching courier only for the stills. No game reward,
        // damage or input measurements rely on a skipped phase.
        const int Scene=T.Id%6;
        const auto& Track=R.Track;
        const auto Port=R.Story[0];
        const auto D=FRotator(0,Port.Yaw,0).Vector();
        FVector Camera=Track.At(-2440,1910,1990),AimAt=Track.At(-30,0,1320);
        Line->Run.Time=9.22;
        switch(Scene)
        {
        case 1:Camera=Port.At+D*676.+FVector(0,0,117);AimAt=Port.At+FVector(0,0,155);break;
        case 2:Camera=Track.At(1270,-131.,103);AimAt=Track.At(1430,712,163);break;
        case 3:
        {
            const auto Marker=R.Markers[FVector::DistSquared2D(R.Markers[0].At,FVector::ZeroVector)<
                FVector::DistSquared2D(R.Markers[1].At,FVector::ZeroVector)?0:1];
            Camera=Marker.At+FRotator(0,Marker.Yaw-17,0).Vector()*911.+FVector(0,0,371);
            AimAt=Marker.At+FVector(0,0,401);
            break;
        }
        case 4:
        {
            const auto Door=R.Doors[0];
            Camera=Door.At+FRotator(0,Door.Yaw,0).Vector()*186.+FVector(0,0,108);
            AimAt=Door.At-FRotator(0,Door.Yaw,0).Vector()*1112.+FVector(0,0,334);
            break;
        }
        case 5:Camera=Track.At(1030,77,112);AimAt=Track.At(-351,0,1167);break;
        default:break;
        }
        F.SetActorLocation(Camera,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((AimAt-Camera-FVector(0,0,68)).Rotation());
        Go(1);return;
    }
    if(!Line){Finish(TEXT("stage missing"));return;}
    if(T.Step==1)
    {
        if(Age<.24)return;
        if(!RailTest::Audit(F,*Line)){Finish(TEXT("collision, mesh, or deployment budget"));return;}
        View(FString::Printf(TEXT("Railhead%02d"),80+T.Id));Go(2);return;
    }
    if(T.Step==2){++T.Id;Go(0);return;}
    auto& Run=Line->Run;const auto& Plan=Line->Plan;
    const auto& Lane=Plan.Track;
    T.Travel+=FVector::Dist2D(T.Last,Here);T.Last=Here;
    FVector Motion=FVector::ZeroVector;
    auto Face=[&](FVector Point){PC->SetControlRotation((Point-F.Eye->GetComponentLocation()).Rotation());};
    auto Key=[&](FKey Value,bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Value,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Play=[&]()
    {
        switch(T.Step)
        {
        case 4:
            if(Age<.32)return;
            T.Normal=Move->MaxWalkSpeed;
            if(T.Normal<=0||Here.Size2D()>50.||Plan.Id!=1||Run.Time>=2.)
            {Finish(TEXT("deployment state"));return;}
            Key(EKeys::Gamepad_DPad_Right,true);Go(5);return;
        case 5:
            if(Age<.18)return;
            Key(EKeys::Gamepad_DPad_Right,false);
            if(!F.Menu||!F.Chart){Finish(TEXT("chart open"));return;}
            T.Normal=Run.Time;
            View(TEXT("RailSwitchMap"));Go(6);return;
        case 6:
            if(Age<.27)return;
            if(Run.Time!=T.Normal){Finish(TEXT("sweep advanced under chart"));return;}
            Key(EKeys::Gamepad_FaceButton_Right,true);Go(7);return;
        case 7:
            if(Age<.19)return;
            Key(EKeys::Gamepad_FaceButton_Right,false);
            if(F.Menu||F.Chart){Finish(TEXT("chart close"));return;}
            T.Normal=Move->MaxWalkSpeed;
            Go(8);return;
        case 8:
        {
            const double Range=FVector::Dist2D(Here,Lane.Start);
            if(Range<65.){Go(9);return;}
            if(Run.Time>7.7){Finish(TEXT("missed crossing"));return;}
            Motion=(Lane.Start-Here).GetSafeNormal2D()*(Range>236.?.95:.40);
            PC->SetControlRotation(Motion.Rotation());
            return;
        }
        case 9:
            Face(Lane.At(-1430,-235,81));
            if(!Run.Warning()||Run.Time<6.5)return;
            View(TEXT("RailWarning"));Go(10);return;
        case 10:
            Face(Lane.At(-1051,0,393));
            if(Run.Slow<=0)return;
            if(Run.Tags!=1||Run.Switched||Move->MaxWalkSpeed>T.Normal*.88)
            {Finish(TEXT("amber drag"));return;}
            View(TEXT("RailContact"));Go(11);return;
        case 11:
            Face(Lane.At(1430,235,148));
            if(Run.Sign>0||!Run.Warning())return;
            if(Run.Tags!=1||Run.Slow>0||Move->MaxWalkSpeed<T.Normal*.96)
            {Finish(TEXT("speed not restored"));return;}
            Sprint(true);Go(12);return;
        case 12:
            if(Run.Captured)
            {
                Sprint(false);
                if(Run.Locked!=1||Run.Switched!=1||!Run.Green()||Speed<350.)
                {Finish(TEXT("sprint switch"));return;}
                T.Switches++;View(TEXT("RailReturn"));Go(13);return;
            }
            if(!Run.Warning()){Finish(TEXT("controller missed switch"));return;}
            Motion=(Plan.Pad(1)-Here).GetSafeNormal2D();
            PC->SetControlRotation(Motion.Rotation());
            return;
        case 13:
            Face(Lane.At(-895,0,169));
            if(Run.Time<7.81)return;
            // Place a real ordinary bot in the lane, another behind the
            // shoulder, a flying unit, and a boss. Hold their windups only.
            for(int Type:{0,1,3,5})F.AddBot(Type);
            if(F.Bots.Num()!=4){Finish(TEXT("bot population"));return;}
            Go(14);return;
        case 14:
        {
            const FVector Probes[]={Lane.At(-495,0),Lane.At(-2060,1140),Lane.At(-1170,0),Lane.At(-1710,-135)};
            if(F.Bots.Num()!=4){Finish(TEXT("test actor missing"));return;}
            for(int K=0;K<4;++K)
            {
                auto& B=F.Bots[K];B.Attack=9;
                B.Pos=Probes[K];B.Actor->SetActorLocation(B.At(85));
                if(K>0&&B.Stun>0){Finish(TEXT("stagger bypass"));return;}
            }
            Face(Lane.At(-1007,0,144));
            if(Run.Time>10.1&&!T.Checked)
            {
                if(Line->Stuns!=1||F.Bots[0].Stun<=0)
                {Finish(TEXT("exposed contact"));return;}
                View(TEXT("RailStagger"));T.Checked=true;
            }
            if(Run.Time<11.3)return;
            if(Line->Stuns!=1||Run.Tags!=1||Run.Captured==false||Run.Green()||T.Shots!=29||T.Travel<3000.)
            {Finish(TEXT("at most one contact, no stacked drag"));return;}
            T.Prior=Line->Cars[0];
            P->Wave=PolarGallery::Sector(F.Seed,0);P->CacheWave=0;F.Sector();
            if(FluxRailhead(World)||(T.Prior.IsValid()&&T.Prior->IsRegistered()))
            {Finish(TEXT("deployment cleanup"));return;}
            Finish(nullptr);return;
        }
        default:Finish(TEXT("invalid playback state"));return;
        }
    };
    Play();
    if(T.Done)return;
    const auto Stick=FRotator(0,PC->GetControlRotation().Yaw,0).UnrotateVector(Motion);
    Axis(EKeys::Gamepad_LeftX,Raw(Stick.Y));Axis(EKeys::Gamepad_LeftY,Raw(Stick.X));
#endif
}
