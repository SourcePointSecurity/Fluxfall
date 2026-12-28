#include "Slipstream.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWindlassTest,"Flux.Movement.Windlass",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxWindlassTest::RunTest(const FString&)
{
    using namespace Slipstream;
    bool Consistent=true,Curves=true,Claims=true;
    for(uint32 Seed=0;Seed<256;++Seed)
    {
        FLayout A,B;
        auto Filter=[](V P,const FArc&){return P.X>=-6800.&&P.Y<6300.;};
        A.Build(Seed,Filter);B.Build(Seed,Filter);
        Consistent&=A.Count==MaxRings&&B.Count==A.Count&&A.Probes<=248&&A.Points[0].RunUp.Flat()<1.;
        for(int I=0;I<A.Count;++I)
        {
            Consistent&=(A.Points[I].Ring-B.Points[I].Ring).Length()<.001;
            for(int J=0;J<I;++J)Consistent&=(A.Points[I].Ring-A.Points[J].Ring).Flat()>=3220.;
        }
    }
    for(int Rate:{20,30,60,90,144,240})for(int X:{650,1248,1536,1902,2180})for(int H:{130,179,252,330})
    {
        FArc A;
        Curves&=A.Make({0,0,double(H)},{double(X),0,Height});
        double Lane=0,Seconds=0,Prev=0;
        for(double T=0;T<=1.;T+=1./(A.Duration*Rate))
        {
            const auto P=A.At(T,Lane);
            Curves&=P.Z>=119.&&P.Z<=459.&&P.X>=Prev&&std::abs(P.Y)<=230.;
            if(Blue(T))Seconds+=1./Rate;
            Lane=A.Steer(Lane,T<.5?-1.:1.,1./Rate);
            Prev=P.X;
        }
        Curves&=Seconds>.36&&A.At(1).X==X+Overrun&&std::abs(A.At(.5).Z-430.)<.001;
    }
    FJourney Trip;
    for(int I=1;I<=160;++I)
    {
        Trip.Jump();Trip.Tick(.2f,true);
        Claims&=!CanCast(Trip.Armed,Trip.Released,Trip.JumpAge,185.,127.);
        Trip.Tick(.1f,false);
        Claims&=CanCast(Trip.Armed,Trip.Released,Trip.JumpAge,185.,127.);
        Trip.Catch();
        Claims&=Trip.Ticket==I&&!Trip.Claim(I-1)&&Trip.Claim(I)&&!Trip.Claim(I)&&Trip.Cooldown==Recharge;
        Trip.Tick(4.f,false);
    }
    TestTrue(TEXT("Bounded deterministic placement and bearing separation"),Consistent);
    TestTrue(TEXT("Arc geometry, lateral limit and shot timing"),Curves);
    TestTrue(TEXT("Fresh tap, no held activation, single verified claim"),Claims);
    return Consistent&&Curves&&Claims;
}
#endif

// Offscreen only. Real player input, movement, collision, shot and reward
// paths. Test-only fixture staging occurs between runs through Sector().
void FluxSlipTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    if(!F.Test||!F.TrialMode)return;
    struct FProbe
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UBoxComponent> Wall;
        TWeakObjectPtr<UProceduralMeshComponent> Old;
        int Frames=0,Ammo=0,Mask=0,Wave=0,Parts=0;
        double Top=0,Side=0;
        float Mana=0;
        bool Done=false,Over=false,Signal=false;
    };
    static FProbe P;
    if(Previous<=0||P.Owner.Get()!=&F){P=FProbe{};P.Owner=&F;}
    if(P.Done)return;
    auto& T=F.Slip;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    auto* Move=F.GetCharacterMovement();
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto At=[&](float Mark){return Previous<Mark&&F.Clock>=Mark;};
    auto During=[&](float A,float B){return F.Clock>=A&&F.Clock<B;};
    auto Button=[&](float Mark,FKey Key,float Span=.068f)
    {
        if(At(Mark)||At(Mark+Span))
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(Mark)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Axis=[&](FKey Key,float Value)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool Good,const TCHAR* Text)
    {
        if(Good){UE_LOG(LogTemp,Display,TEXT("Windlass OK %s"),Text);}
        else
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Windlass FAILED %s at=%.3f casts=%d hook=%d target=%d phase=%.3f blocks=%d cuts=%d pos=%s menu=%d"),
               Text,F.Clock,T.Casts,T.Hook,T.Target,T.Phase,T.Blocks,T.Cuts,*F.GetActorLocation().ToString(),int32(F.Menu));
        }
    };
    auto Shot=[&](int Index,const TCHAR* Name)
    {
        if(P.Frames!=Index)return;
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        ++P.Frames;
    };
    auto Finish=[&]()
    {
        if(P.Wall.IsValid())P.Wall->DestroyComponent();
        UE_LOG(LogTemp,Display,TEXT("Windlass complete %s shots=%d apex=%.1f steering=%.1f sections=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),P.Frames,P.Top,P.Side,P.Parts);
        P.Done=true;
        FPlatformMisc::RequestExit(false);
    };
    auto Screen=[&](FVector Center,FVector Extent,ECollisionChannel Channel)
    {
        auto* Wall=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings());
        Wall->SetBoxExtent(Extent);
        Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
        Wall->SetCollisionResponseToChannel(Channel,ECR_Block);
        Wall->SetWorldLocation(Center);
        Wall->RegisterComponent();
        P.Wall=Wall;
    };
    auto Aim=[&](FVector To,double Offset=0.)
    {
        FRotator View=(To-F.Eye->GetComponentLocation()).Rotation();
        View.Yaw+=Offset;PC->SetControlRotation(View);
    };
    auto Setup=[&](bool Next=false)
    {
        P.Old=T.Beacon[0].Ring;
        if(Next)F.P->Advance();
        F.Ready=true;F.Sector();
        F.Spawn=999;F.Left=1;F.BossPending=false;
        Check(!P.Old.IsValid()&&T.Casts==0&&T.Thread.IsEmpty()&&!T.IsTethered()&&T.Journey.Ticket==0,
              TEXT("redeploy drops ring handles, thread, momentum and shot tickets"));
        Check(T.Layout.Count==5&&T.Layout.Points[0].RunUp.Flat()<1.,TEXT("five rings and a starter line in generated district"));
        if(F.Bots.Num()!=1){Check(false,TEXT("one isolated training enemy"));return;}
        auto& Enemy=F.Bots[0];
        Enemy.Stun=99;Enemy.Max=Enemy.HP=4000;
        Enemy.Prev=Enemy.Pos={2180,0,0};
        F.Anim(Enemy,1.f/60.f,0);
        F.P->Owned.AddUnique(0);F.P->Equip(0);F.Equip();F.Swap=F.Kick=0;
        P.Ammo=F.Ammo;P.Mask=F.P->CacheMask;
        F.Magic.Mana=30;
    };
    if(F.Clock>20||F.Dead||F.Practice||F.Proof.Active||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        Check(false,TEXT("requires offscreen test campaign within time budget"));Finish();return;
    }
    if(At(.08f))
    {
        Check(!F.Ready&&F.PadFeel.Config.SlipAssist&&T.Layout.Count==5,TEXT("fresh synthetic deployment and default pad cone"));
        bool Models=true;
        for(int I=0;I<T.Layout.Count;++I)
        {
            auto* R=T.Beacon[I].Ring.Get();
            Models&=R&&T.Beacon[I].Lamp.IsValid()&&R->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
            if(R)P.Parts+=R->GetNumSections();
        }
        Check(Models&&P.Parts==30,TEXT("five six-section, non-blocking windlasses with emissive binding"));
        P.Wave=F.P->Wave;
    }
    for(float Start:{.14f,2.88f})
    {
        Button(Start,EKeys::Gamepad_Special_Left);
        Button(Start+.21f,EKeys::Gamepad_RightShoulder);
        Button(Start+.43f,EKeys::Gamepad_FaceButton_Top);
        Button(Start+.83f,EKeys::Gamepad_FaceButton_Right);
    }
    if(At(.78f))
    {
        Check(F.Settings&&F.PadFeel.Page&&!F.PadFeel.Config.SlipAssist,TEXT("turn off ring assistance separately in Controller lab"));
        Shot(0,TEXT("WindlassAssist"));
    }
    Button(1.14f,EKeys::Gamepad_FaceButton_Bottom);
    if(At(1.34f))
    {
        Check(F.Ready&&!F.Menu&&!F.PadFeel.Config.SlipAssist,TEXT("title deploy does not spend the movement tap"));
        Setup();
    }
    auto Ring=[&]()
    {
        const auto V=T.Layout.Points[0].Ring;
        return FVector(V.X,V.Y,V.Z);
    };
    if(During(1.34f,2.75f))Aim(Ring(),11.);
    Button(1.59f,EKeys::Gamepad_FaceButton_Bottom,.59f);
    if(At(1.98f))
        Check(Move->IsFalling()&&F.GetActorLocation().Z>155&&T.Casts==0&&T.Target==INDEX_NONE&&!T.Journey.Released,
              TEXT("held A performs one ordinary jump, manual cone ignores 11 degrees"));
    if(At(2.79f))Check(Move->IsMovingOnGround()&&T.Casts==0,TEXT("ordinary jump lands without persistent changes"));
    Button(3.19f,EKeys::Gamepad_DPad_Right);
    if(At(3.55f))Check(F.Settings&&F.PadFeel.Config.Radial()&&F.PadFeel.Config.SlipAssist,TEXT("radial response and ring guidance enabled independently"));
    if(During(3.82f,5.92f))Aim(Ring(),11.);
    if(At(4.04f))
    {
        Check(T.Open&&T.Target==0&&T.Guided&&T.Thread.Num()==14,TEXT("assisted angle draws a clear route without camera snap"));
        Shot(1,TEXT("WindlassPlaza"));
        Screen({690,0,493},{55,610,72},ECC_Pawn);
    }
    Button(4.15f,EKeys::Gamepad_FaceButton_Bottom);
    Button(4.45f,EKeys::Gamepad_FaceButton_Bottom);
    if(At(4.61f))
    {
        Check(T.Casts==0&&T.Blocks==1&&T.Journey.Cooldown==0&&Move->IsFalling(),TEXT("roof clips swept capsule and refuses without spending cooldown"));
        Shot(2,TEXT("WindlassBlocked"));
        if(P.Wall.IsValid())P.Wall->DestroyComponent();
    }
    if(At(5.27f))
    {
        Check(Move->IsMovingOnGround(),TEXT("no stuck falling mode after refused arc"));
        // A real cache sits directly below the apex. Prevent remote collection
        // on legacy flat maps whose normal pickup test is two dimensional.
        bool Placed=false;
        for(auto& Box:F.Supplies)if(Box.Type==4)
        {
            Box.Pos=FVector((Ring().X+Slipstream::Overrun)*.5,0,0);
            Box.Actor->SetActorLocation(Box.Pos);
            Placed=true;break;
        }
        Check(Placed,TEXT("physical ground cache staged"));
        F.Magic.Mana=P.Mana=23;
    }
    Button(5.45f,EKeys::Gamepad_FaceButton_Bottom);
    if(At(5.66f))
    {
        Check(T.Available&&T.Target==0&&T.Casts==0&&T.Journey.Released,TEXT("fresh airborne press is eligible"));
        Shot(3,TEXT("WindlassLock"));
    }
    Button(5.79f,EKeys::Gamepad_FaceButton_Bottom);
    float Horizontal=0,Fire=0;
    if(During(5.82f,7.64f))
    {
        if(T.IsTethered())
        {
            P.Top=FMath::Max(P.Top,F.GetActorLocation().Z);
            P.Side=FMath::Max(P.Side,FMath::Abs(F.GetActorLocation().Y));
            if(T.Phase<.26)
            {
                Horizontal=.84f;
                Aim(Ring());
                if(T.Phase>.13)Shot(4,TEXT("WindlassTow"));
            }
            else if(F.Bots.Num())
            {
                Aim(F.Bots[0].At(107));
                if(T.Bonus&&T.Phase>.31)Shot(5,TEXT("WindlassApex"));
                if(T.Phase>.44&&T.Phase<.68)Fire=1;
                if(T.Phase>.38&&T.Phase<.61&&T.Shot()==1)P.Signal=true;
                if(T.Rewards==1&&T.Phase>.61)Shot(6,TEXT("WindlassClaim"));
                if(FVector::Dist2D(F.GetActorLocation(),FVector((Ring().X+Slipstream::Overrun)*.5,0,0))<145.)P.Over=true;
            }
        }
        if(At(6.04f))Check(T.Casts==1&&T.IsTethered()&&Move->IsFalling()&&T.Thread.Num()==14&&F.Eye->FieldOfView>94,
                          TEXT("real velocity, rope strips, airborne camera response"));
    }
    if(At(7.65f))
    {
        Check(T.Casts==1&&T.Exited==1&&T.Cuts==0&&T.Drops==0&&Move->IsMovingOnGround()&&F.GetActorLocation().X>1400,
              TEXT("momentum carries the pawn through release onto a real floor"));
        Check(P.Side>23&&P.Top>=380&&P.Top<=485&&P.Over&&P.Mask==F.P->CacheMask,
              TEXT("steering and height registered without collecting cache through the floor"));
        Check(P.Signal&&T.Rewards==1&&F.Ammo<P.Ammo&&T.LastGain>11.9f&&F.Magic.Mana>P.Mana+28.f&&F.Bots.Num()==1&&F.Bots[0].HP<4000,
              TEXT("controller gun contact in the blue window returns mana exactly once"));
        Check(!T.Shot()&&T.Journey.Cooldown>0&&!T.Traveling()&&F.Evade<=0,TEXT("ordinary grounded vulnerability after a brief flight"));
        Setup(true);
    }
    if(During(7.65f,9.96f))Aim(Ring());
    Button(8.02f,EKeys::Gamepad_FaceButton_Bottom);
    Button(8.29f,EKeys::Gamepad_FaceButton_Bottom);
    if(At(8.65f))
    {
        Check(F.P->Wave==P.Wave+1&&T.IsTethered()&&T.Rewards==0,TEXT("second district supports a fresh line"));
        Shot(7,TEXT("WindlassDistrict"));
    }
    Button(8.73f,EKeys::Gamepad_FaceButton_Bottom);
    if(At(8.88f))
    {
        Check(!T.IsTethered()&&T.Drops==1&&Move->IsFalling()&&F.GetVelocity().Z<0&&F.GetActorLocation().X<1050,
              TEXT("third A releases early and brakes"));
        Shot(8,TEXT("WindlassDrop"));
    }
    if(At(9.98f))
    {
        Check(Move->IsMovingOnGround()&&!T.Traveling()&&T.Thread.IsEmpty()&&F.GetActorLocation().X<1360,
              TEXT("manual drop lands short"));
        Setup();
    }
    if(During(9.98f,12.44f))Aim(Ring());
    Button(10.28f,EKeys::Gamepad_FaceButton_Bottom);
    Button(10.57f,EKeys::Gamepad_FaceButton_Bottom);
    Button(10.92f,EKeys::Gamepad_FaceButton_Right);
    if(At(11.06f))
    {
        Check(T.Casts==1&&!T.IsTethered()&&T.Drops==0&&F.Evade>0&&F.DashCD>2.f&&F.GetVelocity().Size2D()>1800.,
              TEXT("dash is never swallowed by steering or the drop brake"));
        Shot(9,TEXT("WindlassDodge"));
    }
    if(At(12.45f))Setup();
    if(During(12.45f,14.95f))Aim(Ring());
    Button(12.78f,EKeys::Gamepad_FaceButton_Bottom);
    Button(13.05f,EKeys::Gamepad_FaceButton_Bottom);
    if(At(13.40f))
    {
        Check(T.IsTethered(),TEXT("live tether before dynamic occluder"));
        Screen((Ring()+F.Eye->GetComponentLocation())*.5,FVector(60,520,300),ECC_Visibility);
    }
    if(At(13.57f))
    {
        Check(T.Cuts==1&&!T.IsTethered()&&!T.Bonus&&T.Thread.IsEmpty(),TEXT("new visibility blocker cuts the live rope"));
        if(P.Wall.IsValid())P.Wall->DestroyComponent();
    }
    if(At(14.96f))Setup();
    if(During(14.96f,15.99f))Aim(Ring());
    Button(15.29f,EKeys::Gamepad_FaceButton_Bottom);
    Button(15.57f,EKeys::Gamepad_FaceButton_Bottom);
    if(At(15.91f))Check(T.IsTethered(),TEXT("last line active before menu"));
    Button(16.03f,EKeys::Gamepad_Special_Right);
    if(At(16.27f))
    {
        Check(F.Menu&&!T.IsTethered()&&T.Thread.IsEmpty()&&T.Casts==1,TEXT("menu clears suspended movement and render strips"));
        Check(P.Frames==10,TEXT("ten visual checkpoints"));
        Finish();return;
    }
    Axis(EKeys::Gamepad_LeftX,Horizontal);
    Axis(EKeys::Gamepad_RightTriggerAxis,Fire);
    F.SavePending=false;
    if(F.TrialFail)Finish();
#endif
}
