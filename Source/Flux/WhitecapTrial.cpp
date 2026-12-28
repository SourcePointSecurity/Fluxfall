#include "Whitecap.h"
#include "TempestRoutes.h"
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
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWinterTest,"Flux.Arena.Whitecap",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxWinterTest::RunTest(const FString& Parameters)
{
    using namespace Whitecap;
    // Check the actual dealer on 256 campaigns. Each 80 sectors contains
    // all plans. Each 20-sector block contains four arctic maps.
    for(uint32 Seed=0;Seed<256;++Seed)
    {
        const uint32 Campaign=Seed?Seed*2654435761u:757u;
        int Previous=-1,Exposure=0;
        for(int Deck=0;Deck<8;++Deck)
        {
            bool Seen[80]={};
            for(int I=1;I<=80;++I)
            {
                const int Wave=Deck*80+I;
                const int Pick=Card(Campaign+uint32(Wave)*7919u,Wave);
                Exposure=Pick<64?Exposure+1:0;
                if(Pick<0||Pick>=80||Seen[Pick]||Pick==Previous||Exposure>8)
                    return TestTrue(TEXT("District deck exhaustion"),false);
                Seen[Pick]=true;Previous=Pick;
            }
        }
    }
    for(int Rate:{20,30,60,90,144})
    {
        FRun Run;
        FSignal Input;
        const float Dt=1.f/Rate;
        Input.Speed=717;Input.Along=1;Input.Turn=1;
        Input.Lane=0;
        Run.Step(Dt,Input);
        if(Run.Active())return TestTrue(TEXT("Walk skips slide"),false);
        Input.Sprint=true;Run.Step(Dt,Input);
        if(!Run.Active())return TestTrue(TEXT("Sprint begins slide"),false);
        Input.Aim=true;Run.Step(Dt,Input);
        if(!Run.Braking||Run.Active())return TestTrue(TEXT("Aim brakes"),false);
        Input.Lane=-1;Input.Sprint=false;Input.Aim=false;
        for(int I=0;I<18*Rate;++I)Run.Step(Dt,Input);
        if(Run.Warnings!=1||Run.Fronts!=1||Run.EnemyRate(false,false)>.80f||
           Run.EnemyRate(false,true)!=1||Run.PlayerRate()>.92f)
            return TestTrue(TEXT("Telegraph and peak cold"),false);
        Input.Indoor=true;Input.Beacon=1;
        for(int I=0;I<Rate;++I)Run.Step(Dt,Input);
        if(Run.Heats!=1||Run.Warm<=5.f||!Run.Safe)return TestTrue(TEXT("Beacon stores heat"),false);
        Input.Indoor=false;Input.Beacon=-1;
        Run.Step(Dt,Input);
        if(Run.PlayerRate()!=1||!Run.Safe||Run.Inside)return TestTrue(TEXT("Carry outdoors"),false);
        for(int I=0;I<6*Rate;++I)Run.Step(Dt,Input);
        if(Run.Safe||Run.Warm>0)return TestTrue(TEXT("Carry finite"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace PolarTrial
{
struct FPlot
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Prior;
    FFluxNav Nav;
    FVector Last=FVector::ZeroVector;
    int32 Step=0,Id=0,Views=0,Marked=0,Warned=0,Total=0;
    double Since=0,Distance=0,SteerOut=0,SteerBack=0,Peak=0,From=0,Stop=0,ColdAt=0;
    float Grip=0,Decel=0,Normal=0;
    bool Done=false,Held=false,Fast=false,Slide=false,Coast=false,Skid=false,Exposure=false,Heated=false;
};
static bool Audit(AField& F,Whitecap::FWeather& Weather,int32 Id)
{
    auto& Gear=Weather.Gear;
    auto& Spec=Gear.Plan;
    if(!Gear.Polar||!Gear.Online||Spec.Id!=Id||Spec.Lanes.Num()!=2||Spec.Consoles.Num()!=2||
       Spec.Doors.Num()!=4||F.Nav.Spans.Num()!=3||Gear.Shapes!=12||Gear.Triangles<25000||
       Gear.Triangles>35000||Gear.Sections>80||Gear.Signal[0]==Gear.Signal[1])return false;
    for(int I=0;I<3;++I)
        if(!Gear.Base[I].IsValid()||!Gear.Rotor[I].IsValid()||
           !Gear.Base[I]->GetNumSections()||!Gear.Rotor[I]->GetNumSections())return false;
    auto* World=F.GetWorld();
    const auto* Cap=F.GetCapsuleComponent();
    const auto Body=FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius()+2.f,Cap->GetScaledCapsuleHalfHeight());
    const FCollisionQueryParams Q(NAME_None,false,&F);
    auto Clear=[&](FVector A,FVector B){return !World->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,Body,Q);};
    const FVector Up(0,0,101);
    for(int I=0;I<2;++I)
    {
        if(!Gear.Gust[I].IsValid()||!Gear.Signal[I].IsValid()||Gear.Gust[I]->GetInstanceCount()!=60)return false;
        const auto& L=Spec.Lanes[I];
        for(double Y:{-245.,0.,245.})
        {
            if(!Clear(L.At(0,Y)+Up,L.At(Whitecap::Length,Y)+Up))return false;
            for(int K=0;K<=25;++K)
                if(FluxIceRoof(World,L.At(K*201.,Y)+Up)||!F.Nav.Walkable(L.At(K*201.,Y)))return false;
        }
        const auto& Plug=Spec.Consoles[I];
        const auto Front=FRotator(0,Plug.Yaw,0).Vector();
        const auto Safe=Plug.At+Front*201.;
        if(!FluxIceRoof(World,Safe+Up)||!F.Nav.Walkable(Safe)||Clear(Safe+Up,Plug.At+Up))return false;
    }
    for(const auto& Port:Spec.Doors)
    {
        const auto Normal=FRotator(0,Port.Yaw,0).Vector();
        const auto Cross=FVector::CrossProduct(FVector::UpVector,Normal);
        for(double Offset:{-142.,0.,142.})
        {
            const auto Center=Port.At+Cross*Offset+Up;
            if(!Clear(Center-Normal*219.,Center+Normal*152.))return false;
        }
        if(!FluxIceRoof(World,Port.At-Normal*160.+Up)||FluxIceRoof(World,Port.At+Normal*165.+Up))return false;
    }
    const auto Entry=Spec.Doors[0].At+Up,Exit=Spec.Doors[1].At+Up;
    if(!Clear(Entry,Exit)||!FluxIceRoof(World,(Entry+Exit)*.5))return false;
    const auto Routes=FluxObjectiveSites(World);
    if(Routes.Num()!=5)return false;
    // Campaign offers must retain their second branch regardless of which
    // beacon was completed. A reachable pad can still be too close to spawn.
    for(int Home=0;Home<Routes.Num();++Home)
    {
        const auto Path=TempestRoutes::Pick(Routes,F.LayoutSeed,Home);
        if(!Path.Valid()||Path.Alternate==INDEX_NONE||Path.Via==Path.Alternate||
           Path.Seconds<20.f||Path.Seconds>105.f)return false;
    }
    const auto Stops=FluxSurveySites(World);
    if(Stops.Num()!=3)return false;
    for(const auto& P:Stops)
        if(!Clear(P+Up-FVector(24,0,0),P+Up+FVector(24,0,0)))return false;
    UE_LOG(LogTemp,Display,TEXT("Whitecap OK district=%d wave=%d name=%s tris=%d sections=%d doors=4 ice=2 shelters=2"),
           Id+64,F.P->Wave,*F.District,Gear.Triangles,Gear.Sections);
    return true;
}
}
#endif

void FluxWhitecapTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    using namespace Whitecap;
    static PolarTrial::FPlot T;
    if(Previous<=0||T.Owner.Get()!=&F){T=PolarTrial::FPlot{};T.Owner=&F;}
    if(T.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* World=F.GetWorld();
    auto* Move=F.GetCharacterMovement();
    auto* Ice=FluxWinter(World);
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
            UE_LOG(LogTemp,Error,TEXT("Whitecap complete FAIL reason=%s id=%d step=%d t=%.2f at=%s speed=%.2f peak=%.2f travel=%.2f"),
                Error?Error:TEXT("prior failure"),T.Id+64,T.Step,F.Clock,*Here.ToString(),Speed,T.Peak,T.Distance);
        }
        else UE_LOG(LogTemp,Display,TEXT("Whitecap complete PASS districts=16 ice=32 doors=64 beacons=32 shots=%d walked=%.2fm peak=%.2f steer=%.2f back=%.2f brake=%.2f"),
            T.Views,T.Distance*.01,T.Peak,T.SteerOut,T.SteerBack,T.Stop);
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
        ++T.Views;
        UE_LOG(LogTemp,Display,TEXT("Whitecap shot %s"),*Name);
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
        if(T.Id==16)
        {
            // End the isolated camera tour. The acceptance run below
            // starts at a new deployment and never writes a pawn transform.
            Move->SetMovementMode(MOVE_Walking);
            P->Wave=PolarGallery::Sector(F.Seed,64);
            P->CacheWave=0;F.Sector();Prepare();Visible(true);
            T.Last=F.GetActorLocation();T.Nav=F.Nav;
            T.Grip=Move->GroundFriction;T.Decel=Move->BrakingDecelerationWalking;
            Go(4);return;
        }
        P->Wave=PolarGallery::Sector(F.Seed,64+T.Id);
        PolarGallery::Restore44(*P);
        P->LongreachWave=P->UndertowWave=P->Wave;P->CacheMask=5;
        F.Sector();
        if(FluxWinter(World)||P->CacheMask!=5||P->WhitecapWave||
           F.District!=FluxDistrictName(F.LayoutSeed,false,false,false,false,false,false,true)||
           (T.Prior.IsValid()&&T.Prior->IsRegistered()))
        {Finish(TEXT("64-plan cache or assembly cleanup"));return;}
        P->CacheWave=0;F.Sector();
        if(!FluxWinter(World)||P->CacheMask||P->WhitecapWave!=P->Wave)
        {Finish(TEXT("fresh card"));return;}
        const auto Name=F.District;
        P->CacheMask=5;F.Sector();
        auto* Built=FluxWinter(World);
        if(!Built||Built->Gear.Plan.Id!=T.Id||P->CacheMask!=5||F.District!=Name)
        {Finish(TEXT("redeploy shifted card"));return;}
        Prepare();Visible(false);
        auto& Plan=Built->Gear.Plan;
        if(Plan.Lanes.Num()!=2||Plan.Doors.Num()!=4){Finish(TEXT("missing station"));return;}
        T.Prior=Built->Gear.Base[2];
        const auto& IceLane=Plan.Lanes[0];
        const auto Center=(Plan.Doors[0].At+Plan.Doors[1].At)*.5;
        const auto D=FRotator(0,Plan.Doors[1].Yaw,0).Vector();
        FVector Eye=IceLane.At(1000,0,98.),Target=Plan.Near[0].At+FVector(0,0,335.);
        switch(T.Id%4)
        {
        case 1:
            Eye=Plan.Doors[0].At+D*45.+FVector(0,0,98);
            Target=Center+FVector(0,0,271);
            break;
        case 2:
            Eye=Center+D*217.+FVector(0,0,98);
            Target=Plan.Story[0].At+FVector(0,0,167);
            break;
        case 3:
            Eye=IceLane.At(120,0,98.);
            Target=IceLane.At(3550,0,212.);
            break;
        default:break;
        }
        Move->DisableMovement();
        F.SetActorLocation(Eye,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Target-Eye-FVector(0,0,68)).Rotation());
        Go(1);return;
    }
    if(!Ice||!Ice->On()){Finish(TEXT("no active winter station"));return;}
    if(T.Step==1)
    {
        if(Age<.33)return;
        if(!PolarTrial::Audit(F,*Ice,T.Id)){Finish(TEXT("geometry, collision or mesh budget"));return;}
        View(FString::Printf(TEXT("Whitecap%02d"),64+T.Id));Go(2);return;
    }
    if(T.Step==2){++T.Id;Go(0);return;}
    auto& Run=Ice->Run;const auto& Plan=Ice->Gear.Plan;
    const auto& Lane=Plan.Lanes[0];
    const auto Local=Lane.Local(Here);
    // Door 2 is the central door on the north wall. Its lamp is 1.
    // Check proximity rather than rehearsing a walk to the far wall.
    const auto& Plug=Plan.Consoles[1];
    const FVector Foot=Plug.At+FRotator(0,Plug.Yaw,0).Vector()*219.;
    const auto Door=Plan.Doors[2];
    const auto Out=FRotator(0,Door.Yaw,0).Vector();
    const auto In=Door.At-Out*988.;
    const auto Exit=Door.At+Out*182.;
    if(FVector::Dist2D(Foot,Door.At)>420.){Finish(TEXT("warm lamp side and exit pair"));return;}
    T.Distance+=FVector::Dist2D(T.Last,Here);T.Last=Here;
    T.Peak=FMath::Max(T.Peak,Speed);
    FVector Motion=FVector::ZeroVector;
    float Aim=0;
    auto Face=[&](FVector Point)
    {PC->SetControlRotation((Point-F.Eye->GetComponentLocation()).Rotation());};
    auto Drive=[&](FVector Point,double Radius)
    {
        const double Gap=FVector::Dist2D(Here,Point);
        if(Gap<Radius)return true;
        T.Nav.Update(Point);
        auto Dir=T.Nav.Direction(Here);
        if(Dir.IsNearlyZero()||Gap<170.)Dir=(Point-Here).GetSafeNormal2D();
        PC->SetControlRotation(Dir.Rotation());
        Motion=Dir*(Gap<182.?.36:Gap<354.?.62:.98);
        return false;
    };
    auto Key=[&](FKey Value,bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Value,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Play=[&]()
    {
        switch(T.Step)
        {
        case 4:
            Face(Lane.At(2034,0,113));
            if(Age<.31)return;
            T.Normal=Move->MaxWalkSpeed;
            if(T.Normal<=0||FVector::Dist2D(Here,FVector::ZeroVector)>52.){Finish(TEXT("unmodified insertion"));return;}
            Key(EKeys::Gamepad_DPad_Right,true);Go(5);return;
        case 5:
            if(Age<.16)return;
            Key(EKeys::Gamepad_DPad_Right,false);
            if(!F.Menu||!F.Chart){Finish(TEXT("chart input"));return;}
            T.ColdAt=Run.Seconds;
            View(TEXT("WhitecapMap"));Go(6);return;
        case 6:
            if(Age<.29)return;
            if(Run.Seconds!=T.ColdAt){Finish(TEXT("front clock during pause"));return;}
            Key(EKeys::Gamepad_FaceButton_Right,true);Go(7);return;
        case 7:
            if(Age<.15)return;
            Key(EKeys::Gamepad_FaceButton_Right,false);
            if(F.Menu||F.Chart){Finish(TEXT("close chart"));return;}
            Go(8);return;
        case 8:
        {
            PC->SetControlRotation(Lane.Axis.Rotation());
            Motion=Lane.Axis;
            if(Local.X>150.)Sprint(true);
            if(Local.X<-50.&&Run.Active()){Finish(TEXT("automatic slide"));return;}
            if(Run.Active()&&Speed>1250.&&Local.X>1290.&&!T.Fast)
            {
                T.Fast=true;View(TEXT("WhitecapDash"));
            }
            if(Local.X<Length+12.)return;
            Sprint(false);Motion=FVector::ZeroVector;
            if(!T.Fast||Run.Slides!=1||FMath::Abs(Local.Y)>218.)
            {Finish(TEXT("sprint through first crossing"));return;}
            Go(9);return;
        }
        case 9:
            PC->SetControlRotation((-Lane.Axis).Rotation());
            if(Age<.45||Speed>80.)return;
            if(Run.Active()||Move->GroundFriction!=T.Grip||Move->BrakingDecelerationWalking!=T.Decel)
            {Finish(TEXT("traction restored on exit"));return;}
            Sprint(true);Go(10);return;
        case 10:
        {
            PC->SetControlRotation((-Lane.Axis).Rotation());
            const auto Across=FVector::CrossProduct(FVector::UpVector,Lane.Axis);
            Motion=-Lane.Axis;
            if(Run.Active()&&Local.X<4500.)
            {
                if(!T.Slide&&Local.Y<62.)Motion=(Motion+Across*.56).GetSafeNormal2D();
                else
                {
                    T.Slide=true;T.SteerOut=FMath::Max(T.SteerOut,Local.Y);
                    if((F.GetVelocity()|Across)>-88.&&Local.Y>16.)Motion=(Motion-Across*1.24).GetSafeNormal2D();
                    else if(Local.Y>10.)Motion=(Motion-Across*.19).GetSafeNormal2D();
                    else Motion=(Motion+Across*.36).GetSafeNormal2D();
                    T.SteerBack=FMath::Max(T.SteerBack,T.SteerOut-Local.Y);
                }
            }
            if(Local.X>2340.)return;
            if(!Run.Active()||Run.Slides!=2||!T.Slide||T.SteerBack<21.||Speed<1100.)
            {Finish(TEXT("reverse run and countersteer"));return;}
            T.From=Local.X;Sprint(false);
            Aim=1;Motion=FVector::ZeroVector;Go(11);return;
        }
        case 11:
            Aim=1;
            if(Age>.19&&!T.Skid){View(TEXT("WhitecapBrake"));T.Skid=true;}
            if(Age<.35||Speed>60.)return;
            T.Stop=T.From-Local.X;
            if(Run.Brakes<1||Run.Active()||T.Stop<0.||T.Stop>510.)
            {Finish(TEXT("aim brake stopping distance"));return;}
            Go(12);return;
        case 12:
            Face(Plan.Near[0].At+FVector(0,0,402));
            if(!T.Warned&&Run.Sky==ESky::Warning)
            {View(TEXT("WhitecapWarning"));++T.Warned;}
            if(Run.Power<.98f)return;
            if(Run.Safe||!T.Warned||Move->MaxWalkSpeed>T.Normal*.93f||Move->MaxWalkSpeed<T.Normal*.88f)
            {Finish(TEXT("exposed player speed"));return;}
            {
                FHostile B;
                B.Type=1;B.Scale=1;B.Pos=Here-FVector(0,0,98);
                const float Slow=Ice->EnemyRate(World,B);
                B.Type=5;const float Boss=Ice->EnemyRate(World,B);
                B.Type=1;B.Pos=In;
                if(Slow>.8f||Boss!=1||Ice->EnemyRate(World,B)!=1)
                {Finish(TEXT("shared front, roof and boss immunity"));return;}
            }
            View(TEXT("WhitecapFront"));Go(13);return;
        case 13:
            if(Age<.37)return;
            if(Drive(In,87.)&&Speed<65.)
            {
                if(!Run.Inside||!Run.Safe){Finish(TEXT("long hall shelter"));return;}
                T.Marked=Run.Heats;
                Go(14);
            }
            return;
        case 14:
            Face(Plug.At+FVector(0,0,98));
            if(Run.Warm>.001f||Run.Sky!=ESky::Warning||Run.Countdown()>3.45f)return;
            View(TEXT("WhitecapShelter"));Go(15);return;
        case 15:
            if(!Drive(Foot,89.))return;
            Face(Plug.At+FVector(0,0,126));
            if(Run.Warm<5.f)return;
            if(!Run.Inside||Run.Heats<=T.Marked){Finish(TEXT("warm lamp contact"));return;}
            View(TEXT("WhitecapCharge"));Go(16);return;
        case 16:
            Face(Door.At+Out*320.+FVector(0,0,142.));
            if(Run.Power>.95f&&Run.Warm>5.f)Go(17);
            return;
        case 17:
            if(!Drive(Exit,54.)||Speed>90.)return;
            if(!Run.Safe||Run.Inside||Run.Warm<=2.f||Run.Power<.95f||Move->MaxWalkSpeed<T.Normal*.98f)
            {
                UE_LOG(LogTemp,Error,TEXT("Whitecap exit safe=%d inside=%d heat=%.3f power=%.3f speed=%.2f base=%.2f"),int32(Run.Safe),int32(Run.Inside),Run.Warm,Run.Power,Move->MaxWalkSpeed,T.Normal);
                Finish(TEXT("warmth across physical doorway"));return;
            }
            View(TEXT("WhitecapCarry"));Go(18);return;
        case 18:
            if(Run.Warm>0)return;
            if(Run.Safe||Run.Heats==0||Run.Fronts<2||T.Distance<15000.||T.Views!=24)
            {Finish(TEXT("weather, travel and gallery coverage"));return;}
            T.Prior=Ice->Gear.Rotor[0];
            P->Wave=PolarGallery::Sector(F.Seed,16);P->CacheWave=0;
            F.Sector();
            if(FluxWinter(World)||(T.Prior.IsValid()&&T.Prior->IsRegistered())||
               Move->GroundFriction!=T.Grip||Move->BrakingDecelerationWalking!=T.Decel)
            {Finish(TEXT("cached station or movement on redeploy"));return;}
            Finish(nullptr);return;
        default:Finish(TEXT("invalid route state"));return;
        }
    };
    Play();
    if(T.Done)return;
    const auto Stick=FRotator(0,PC->GetControlRotation().Yaw,0).UnrotateVector(Motion);
    Axis(EKeys::Gamepad_LeftX,Raw(Stick.Y));Axis(EKeys::Gamepad_LeftY,Raw(Stick.X));
    Axis(EKeys::Gamepad_LeftTriggerAxis,Aim);
#endif
}
