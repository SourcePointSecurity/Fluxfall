#include "Skyvault.h"
#include "Whitecap.h"
#include "PolarGallery.h"
#include "Field.h"
#include "StormWarden.h"
#include "Components/CapsuleComponent.h"
#include "ExhibitLight.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSkyvaultTest,"Flux.Arena.Skyvault",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSkyvaultTest::RunTest(const FString&)
{
    for(uint32 S=0;S<256u;++S)
    {
        const uint32 Base=S==0?757u:S*2654435761u;
        int Last=-1,Old=0;
        for(int Deck=0;Deck<8;++Deck)
        {
            bool Seen[Skyvault::Count]={};
            for(int Slot=1;Slot<=Skyvault::Count;++Slot)
            {
                const int Wave=Deck*Skyvault::Count+Slot;
                const int I=Skyvault::Card(Base+uint32(Wave)*7919u,Wave);
                if(I<0||I>=Skyvault::Count||Seen[I]||I==Last)
                    return TestTrue(TEXT("Every card once per 128 sectors"),false);
                if(I<Skyvault::First)
                {
                    ++Old;
                    if(Railhead::Card(Base+uint32(Old)*7919u,Old)!=I)
                        return TestTrue(TEXT("Previous order preserved"),false);
                }
                else if(Last>=Skyvault::First)
                    return TestTrue(TEXT("Separate elevated encounters"),false);
                Last=I;Seen[I]=true;
            }
        }
    }
    for(int Hz:{20,24,30,50,60,144,240})
    for(double G:{588.,980.})for(double H:{0.,360.})for(bool Fast:{false,true})
    {
        Skyvault::FLift L;
        L.Launch(H>0?2:1,0,Fast,G,H);
        const double Dt=1./Hz;
        double Up=L.Initial,Z=0,X=0,Length=H>0?1960.:4480.,Time=L.Span;
        for(int J=0;J<4*Hz;++J)
        {
            Z+=(Up-.5*G*Dt)*Dt;Up-=G*Dt;
            X+=L.Guide(Length-X,Time)*Dt;
            if(Up<0&&Z<=H+.1)break;
            Time=L.Remaining(Up,H-Z);
        }
        if(FMath::Abs(X-Length)>80.||FMath::Abs(L.LiftAt(L.Span)-H)>.0001)
            return TestTrue(TEXT("Flight end tolerance"),false);
    }
    TestTrue(TEXT("Two timing states"),Skyvault::Crest(.01)&&!Skyvault::Crest(.52)&&Skyvault::Crest(2.43));
    return !HasAnyErrors();
}
#endif

#if !UE_BUILD_SHIPPING
namespace SkyvaultTest
{
struct FRunner
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Prior;
    int Step=0,Id=0,Shots=0,Records=0;
    float Since=0,Paused=0;
    FVector Last{};
    double Travel=0,Top=0;
    bool Done=false,Mid=false,Sheltered=false;
};
static bool Audit(AField& F,Skyvault::FSpans& Zone)
{
    const auto& S=Zone.Plan;
    if(!S.Present()||S.Halls.Num()!=3||S.Doors.Num()!=6||S.Towers.Num()!=1||S.Story.Num()!=2||
       S.Facades.Num()!=4||S.Consoles.Num()!=4||Zone.Sections<30||Zone.Sections>260)return false;
    if(!Zone.SkyDetails.Valid(S.Region()))return false;
    for(int I=0;I<2;++I)
        if(!FluxExhibit::Covers(Zone.Showcase[I].Get(),S.Story[I].At,S.Story[I].Yaw))return false;
    for(auto& H:Zone.Hero)
        if(!H.IsValid()||H->GetNumSections()<1||!H->IsRegistered()||H->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)
            return false;
    for(auto& Lamp:Zone.Signals)if(!Lamp.IsValid())return false;
    const auto World=F.GetWorld();
    const FCollisionQueryParams Trace(NAME_None,false,&F);
    auto Solid=[&](FVector A,FVector B)
    {
        return World->LineTraceTestByChannel(A,B,ECC_Visibility,Trace);
    };
    for(const auto& Gate:S.Doors)
    {
        const auto Out=FRotator(0,Gate.Yaw,0).Vector();
        const auto Middle=Gate.At+FVector(0,0,121);
        if(Solid(Middle-Out*210.,Middle+Out*146.)||!Solid(Middle+FVector(0,0,227)-Out*96.,Middle+FVector(0,0,227)+Out*71.))return false;
    }
    int Flights=0;
    for(int I=0;I<4;++I)
    {
        const auto A=S.Pad(I),B=S.Pad(S.Goal(I));
        if(!F.Nav.Walkable(A)||FluxIceRoof(World,A)||FMath::Abs(A.Z-F.Nav.OnFloor(A).Z)>1.)return false;
        if(!Solid(A+FVector(0,0,25),A-FVector(0,0,27)))return false;
        for(bool Peak:{false,true})
        {
            Skyvault::FLift Arc;
            Arc.Launch(I,S.Goal(I),Peak,980.,B.Z-A.Z);
            const double Radius=F.GetCapsuleComponent()->GetScaledCapsuleRadius();
            const double Half=F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
            const auto Shape=FCollisionShape::MakeCapsule(float(Radius+6),float(Half));
            FVector P=A+FVector(0,0,Half+6.);
            for(int K=1;K<=24;++K)
            {
                const double Time=Arc.Span*K/24.;
                FVector Q=A+(B-A)*FMath::Min(1.,Time/(Arc.Span-.044));
                Q.Z=A.Z+Half+6.+Arc.LiftAt(Time);
                if(World->SweepTestByChannel(P,Q,FQuat::Identity,ECC_Visibility,Shape,Trace))return false;
                P=Q;
            }
            ++Flights;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Skyvault OK plan=%d name=%s halls=%d doors=%d powered=%d sections=%d"),
        S.Id+104,*F.District,S.Halls.Num(),S.Doors.Num(),Flights,Zone.Sections);
    return true;
}
}
#endif

void FluxSkyvaultTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    static SkyvaultTest::FRunner T;
    if(Previous<=0||T.Owner.Get()!=&F){T=SkyvaultTest::FRunner{};T.Owner=&F;}
    if(T.Done)return;
    const auto World=F.GetWorld();
    auto* P=F.P.Get();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* Move=F.GetCharacterMovement();
    auto* Sky=FluxSkyvault(World);
    const auto Here=F.GetActorLocation();
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Go=[&](int Step){T.Step=Step;T.Since=F.Clock;};
    auto Finish=[&](const TCHAR* Error)
    {
        T.Done=true;
        if(Error||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Skyvault complete FAIL reason=%s id=%d phase=%d t=%.3f here=%s"),
                Error?Error:TEXT("prior failure"),T.Id,T.Step,F.Clock,*F.GetActorLocation().ToString());
        }
        else UE_LOG(LogTemp,Display,TEXT("Skyvault complete PASS districts=24 doors=144 arcs=192 landings=2 travel=%.2fm peak=%.2fm shots=%d"),
            T.Travel*.01,T.Top*.01,T.Shots);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!PC||!P||!Move||!World||F.Practice||F.Proof.Active||F.Automation||
        !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Finish(TEXT("disposable offscreen only"));return;}
    if(F.Clock<.22f)return;
    if(F.Clock>145||F.Clock-T.Since>21||F.Dead){Finish(TEXT("timeout"));return;}
    F.Ready=true;F.SavePending=false;
    const double Age=F.Clock-T.Since;
    auto View=[&](FString Name)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("Skyvault shot %s"),*Name);
        ++T.Shots;
    };
    auto Button=[&](FKey K,bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Axis=[&](FKey K,float Value)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Value,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Prepare=[&](bool Show)
    {
        for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
        F.Bots.Reset();F.Left=20;F.Spawn=999;F.BossPending=false;F.Anomaly=0;
        F.ToastTime=0;F.LineOps.Present=false;F.Menu=F.Chart=false;
        F.Weapon->SetHiddenInGame(!Show,true);
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=Show;
    };
    if(T.Step<4&&FScreenshotRequest::IsScreenshotRequested())return;
    if(T.Step==0)
    {
        if(T.Id==24)
        {
            // Reset at actual insertion. All further movement uses real
            // stick, jump and dodge events until the cleanup deployment.
            P->Wave=PolarGallery::Sector(F.Seed,108);P->CacheWave=0;
            Move->SetMovementMode(MOVE_Walking);F.Sector();Prepare(true);
            T.Last=F.GetActorLocation();
            Go(4);return;
        }
        P->Wave=PolarGallery::Sector(F.Seed,T.Id+104);
        PolarGallery::Restore44(*P);
        P->LongreachWave=P->UndertowWave=P->WhitecapWave=P->RailheadWave=P->Wave;
        P->CacheMask=5;
        F.Sector();
        const FString Old=FluxDistrictName(F.LayoutSeed,false,false,false,false,false,false,false,P->Wave,true);
        if(FluxSkyvault(World)||P->CacheMask!=5||P->SkyvaultWave||F.District!=Old||
            (T.Prior.IsValid()&&T.Prior->IsRegistered())){Finish(TEXT("old deck continuity"));return;}
        P->CacheWave=0;F.Sector();
        Sky=FluxSkyvault(World);
        if(!Sky||Sky->Plan.Id!=T.Id||P->CacheMask||P->SkyvaultWave!=P->Wave)
        {Finish(TEXT("fresh card"));return;}
        const auto Name=F.District;
        P->CacheMask=5;F.Sector();
        Sky=FluxSkyvault(World);
        if(!Sky||Sky->Plan.Id!=T.Id||P->CacheMask!=5||F.District!=Name)
        {Finish(TEXT("new cache continuity"));return;}
        T.Prior=Sky->Hero[1];
        Prepare(false);
        Move->DisableMovement();
        auto& R=Sky->Plan;
        if(R.Towers.Num()!=1||R.Halls.Num()!=3||R.Story.Num()!=2)
        {Finish(TEXT("mount count"));return;}
        const auto& AxisWay=R.Axis;
        const auto& Story=R.Story[0];
        const auto& Tower=R.Towers[0];
        const FVector Out=FRotator(0,Story.Yaw,0).Vector();
        FVector Camera=AxisWay.At(-1390,386,1732),AimAt=AxisWay.At(641,331,179);
        switch(T.Id%6)
        {
        case 1:
            Camera=Story.At+Out*735.+FVector(0,0,84);
            AimAt=Story.At+FVector(0,0,155);break;
        case 2:
            Camera=AxisWay.At(-R.Reach,1470,468);AimAt=AxisWay.At(-436,-20,302);break;
        case 3:
            Camera=Tower.At+FRotator(0,Tower.Yaw+22.,0).Vector()*948.+FVector(0,0,363);
            AimAt=Tower.At+FVector(0,0,421);break;
        case 4:
            Camera=(R.Story[0].At+R.Story[1].At)*.5+Out*301.+FVector(0,0,-41);
            AimAt=Camera+FRotator(0,Story.Yaw-80.,0).Vector()*1678.+FVector(0,0,278);break;
        case 5:
            Camera=AxisWay.At(-550.,-1266.,114);AimAt=AxisWay.At(416,352,261);break;
        default:break;
        }
        F.SetActorLocation(Camera,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((AimAt-Camera-FVector(0,0,68)).Rotation());
        Go(1);return;
    }
    if(!Sky){Finish(TEXT("missing active field"));return;}
    if(T.Step==1)
    {
        if(Age<.28)return;
        if(!SkyvaultTest::Audit(F,*Sky)){Finish(TEXT("physical aperture, flight or render budget"));return;}
        View(FString::Printf(TEXT("Skyvault%d"),104+T.Id));Go(2);return;
    }
    if(T.Step==2){++T.Id;Go(0);return;}
    const auto& Plan=Sky->Plan;
    T.Travel+=FVector::Dist2D(Here,T.Last);T.Last=Here;
    T.Top=FMath::Max(T.Top,Here.Z);
    const auto Face=[&](FVector Look){PC->SetControlRotation((Look-F.Eye->GetComponentLocation()).Rotation());};
    FVector Motion=FVector::ZeroVector;
    auto Playback=[&]()
    {
        switch(T.Step)
        {
        case 4:
            if(Age<.37)return;
            if(Here.Size2D()>50.||Plan.Id!=4){Finish(TEXT("insertion"));return;}
            Button(EKeys::Gamepad_DPad_Right,true);Go(5);return;
        case 5:
            if(Age<.18)return;
            Button(EKeys::Gamepad_DPad_Right,false);
            if(!F.Chart||!F.Menu){Finish(TEXT("chart"));return;}
            T.Paused=Sky->Clock;View(TEXT("SkyFlightMap"));Go(6);return;
        case 6:
            if(Age<.22)return;
            if(Sky->Clock!=T.Paused){Finish(TEXT("chart time"));return;}
            Button(EKeys::Gamepad_FaceButton_Right,true);Go(7);return;
        case 7:
            if(Age<.17)return;
            Button(EKeys::Gamepad_FaceButton_Right,false);
            if(F.Menu){Finish(TEXT("return to scene"));return;}
            Go(8);return;
        case 8:case 9:
        {
            const auto Goal=T.Step==8?Plan.Axis.Start:Plan.Pad(2);
            const double Range=FVector::Dist2D(Goal,Here);
            if(FluxIceRoof(World,Here))T.Sheltered=true;
            if(Range<63.){Go(T.Step+1);return;}
            Motion=(Goal-Here).GetSafeNormal2D()*(Range>230.?.87:.33);
            PC->SetControlRotation(Motion.Rotation());return;
        }
        case 10:
            Face(Plan.Pad(0)+FVector(0,0,56));
            if(Age<.35)return;
            if(!T.Sheltered||Sky->PadIndex!=2||!Sky->Aligned||FluxIceRoof(World,Here)||Sky->Launches)
            {Finish(TEXT("covered street and voluntary entry"));return;}
            if(Skyvault::Phase(Sky->Clock)<.73||Skyvault::Phase(Sky->Clock)>1.67)return;
            View(TEXT("SkyTakeoff"));Button(EKeys::Gamepad_FaceButton_Bottom,true);Go(11);return;
        case 11:
            Face(Plan.Pad(0)+FVector(0,0,55));
            if(Age<.12)return;
            Button(EKeys::Gamepad_FaceButton_Bottom,false);
            if(!Sky->Flying()||Sky->Lift.Fast||Sky->Launches!=1)
            {Finish(TEXT("ordinary takeoff"));return;}
            Go(12);return;
        case 12:
            Face(Plan.Pad(0)+FVector(0,0,76));
            if(Sky->Flying())return;
            if(Sky->Landings!=1||Sky->Recent!=0||!F.Circuit.Done(F,Plan.Id,0))
            {Finish(TEXT("first landing"));return;}
            Go(13);return;
        case 13:
            Face(Plan.Pad(1)+FVector(0,0,88));
            if(Age<.34||!Sky->Aligned||Skyvault::Phase(Sky->Clock)>.21)return;
            if(Sky->PadIndex!=0){Finish(TEXT("first landing footprint"));return;}
            View(TEXT("SkyCrest"));Button(EKeys::SpaceBar,true);Go(14);return;
        case 14:
            if(Age<.12)return;
            Button(EKeys::SpaceBar,false);
            if(!Sky->Flying()||!Sky->Lift.Fast||Sky->Launches!=2)
            {Finish(TEXT("quick takeoff"));return;}
            Go(15);return;
        case 15:
            Face(Plan.Pad(1)+FVector(0,0,24));
            if(Sky->Flying())
            {
                Motion=Plan.Axis.At(0,.56,0)-Plan.Axis.Start;
                if(!T.Mid&&Sky->Lift.Elapsed>Sky->Lift.Span*.46)
                {View(TEXT("SkyGlide"));T.Mid=true;}
                return;
            }
            if(!T.Mid||Sky->Landings!=2||Sky->Recent!=1||!F.Circuit.Done(F,Plan.Id,1)||
                Sky->Perfects!=1||Sky->Chains!=1||T.Top<806.||T.Travel<8870.)
            {Finish(TEXT("second landing and route award"));return;}
            Go(16);return;
        case 16:
            Face(Plan.Pad(0)+FVector(0,0,92));
            if(Age<.24)return;
            View(TEXT("SkyArrival"));Button(EKeys::Gamepad_FaceButton_Bottom,true);Go(17);return;
        case 17:
            if(Age<.33)return;
            Button(EKeys::Gamepad_FaceButton_Bottom,false);
            if(!Sky->Flying()){Finish(TEXT("reverse leg"));return;}
            Button(EKeys::Gamepad_FaceButton_Right,true);Go(18);return;
        case 18:
            if(Age<.17)return;
            Button(EKeys::Gamepad_FaceButton_Right,false);
            if(Sky->Flying()||Sky->Cancels!=1||Sky->Landings!=2||T.Shots!=29)
            {Finish(TEXT("evade priority"));return;}
            T.Prior=Sky->Hero[0];
            P->Wave=PolarGallery::Sector(F.Seed,0);P->CacheWave=0;F.Sector();
            if(FluxSkyvault(World)||(T.Prior.IsValid()&&T.Prior->IsRegistered()))
            {Finish(TEXT("cleanup"));return;}
            Finish(nullptr);return;
        default:Finish(TEXT("playback state"));return;
        }
    };
    Playback();
    if(T.Done)return;
    const auto Stick=FRotator(0,PC->GetControlRotation().Yaw,0).UnrotateVector(Motion);
    auto Raw=[&](double V)
    {
        return FMath::Abs(V)<.002?0.f:FMath::Sign(float(V))*(F.Tune[3]+float(FMath::Abs(V))*(1.f-F.Tune[3]));
    };
    Axis(EKeys::Gamepad_LeftX,Raw(Stick.Y));Axis(EKeys::Gamepad_LeftY,Raw(Stick.X));
#endif
}
