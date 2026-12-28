#include "Skyvault.h"
#include "RailArt.h"
#include "Field.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "ExhibitLight.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Skyvault
{
namespace Loom
{
static const FLinearColor Gold(3.12f,1.34f,.202f), Jade(.18f,2.86f,1.91f);
template<class T> static T* Mesh(AActor* Owner)
{
    auto* Piece=NewObject<T>(Owner);
    Piece->SetupAttachment(Owner->GetRootComponent());
    Piece->SetMobility(EComponentMobility::Movable);
    Piece->SetGenerateOverlapEvents(false);
    Piece->SetCanEverAffectNavigation(false);
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece->SetCastShadow(false);
    return Piece;
}
}

void FSpans::Begin(AActor* Owner,FPlan&& Spec)
{
    Plan=MoveTemp(Spec);
    const int R=Plan.Region();
    const TCHAR* Families[]={TEXT("fair"),TEXT("bath"),TEXT("pear"),TEXT("ink")};
    const FColor Swatches[]={{255,222,110},{130,253,241},{220,255,125},{156,225,255}};
    const FLinearColor Color=FLinearColor::FromSRGBColor(Swatches[R])*2.34f;
    const FString Prefix=FString(TEXT("sky_"))+Families[R]+TEXT("_");
    auto Add=[&](FString S,const Longreach::FPort& Port,float Cull,int Cue=-1)
    {
        auto* T=Loom::Mesh<UProceduralMeshComponent>(Owner);
        T->SetRelativeLocationAndRotation(Port.At,FRotator(0,Port.Yaw,0));
        auto* Lamp=RailArt::Load(T,Prefix+S,Color,Cull,Cue>=0);
        if(Cue>=0)Signals[Cue]=Lamp;
        Sections+=T->GetNumSections();
        T->RegisterComponent();
        return T;
    };
    for(const auto& P:Plan.Doors)
    {
        Add(TEXT("portal"),P,10900.f);
        Add(TEXT("awning"),{P.At+FVector(0,0,420),P.Yaw},11000.f);
    }
    for(const auto& P:Plan.Facades)Add(TEXT("facade"),P,11200.f);
    // The two trade displays face opposite walls. Give each a soft shuttered
    // light so the face turned away from the midday sky stays readable.
    static const FLinearColor Wash[]={
        {1.f,.81f,.58f},{.64f,.9f,1.f},{1.f,.96f,.72f},{.79f,.82f,1.f}};
    for(int I=0;I<2;++I)
    {
        const auto& Port=Plan.Story[I];
        Add(FString::Printf(TEXT("story%d"),(Plan.Id+I*3)%6),Port,7610.f);
        Showcase[I]=FluxExhibit::Illuminate(Owner,Port.At,Port.Yaw,Wash[R],R==3?132.f:98.f);
    }
    for(int I=0;I<4;++I)Add(TEXT("console"),Plan.Consoles[I],11800.f,I);
    const auto Place=Plan.Towers[0];
    const Longreach::FPort Pivot{Place.At+FVector(0,0,470),Place.Yaw};
    Hero[0]=Add(TEXT("base_lo"),Place,21650.f);
    Hero[1]=Add(TEXT("rotor_lo"),Pivot,21650.f);
    Hero[2]=Add(TEXT("base"),Place,7730.f);
    Hero[3]=Add(TEXT("rotor"),Pivot,7730.f);
    Hero[2]->SetVisibility(false);Hero[3]->SetVisibility(false);
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
    if(Cube&&Glow)for(int I=0;I<2;++I)
    {
        auto* Strip=Loom::Mesh<UInstancedStaticMeshComponent>(Owner);
        Strip->SetStaticMesh(Cube);
        auto* Paint=UMaterialInstanceDynamic::Create(Glow,Owner);
        Paint->SetVectorParameterValue(TEXT("Color"),I?Loom::Jade:Loom::Gold);
        Strip->SetMaterial(0,Paint);
        Strip->SetCullDistances(6900,8900);
        Strip->RegisterComponent();
        Halo[I]=Strip;
    }
    SkyDetails.Mount(Owner,R,Place.At,Place.Yaw,FLinearColor::FromSRGBColor(Swatches[R]));
    Strokes.Reserve(95);
    Animate(FVector::ZeroVector);
    Loop.Begin(Owner,336+Plan.Region(),Plan.Axis.Start,.20f,12200.f);
}

void FSpans::Animate(FVector Eye)
{
    const auto& Place=Plan.Towers[0];
    const double Range=NearDetail?5390.:4770.;
    const bool Detail=FVector::DistSquared(Eye,Place.At)<Range*Range;
    const bool Changed=Detail!=NearDetail;
    if(Changed)
    {
        NearDetail=Detail;
        for(int I=0;I<4;++I)if(Hero[I].IsValid())Hero[I]->SetVisibility((I>=2)==Detail);
    }
    const bool Oscillate=Plan.Region()%2!=0;
    const double Angle=Oscillate?35.*FMath::Sin(Clock*.52)+Roll:Clock*17.+Roll;
    if(auto* Rotor=Hero[Detail?3:1].Get())Rotor->SetRelativeRotation(FRotator(0,Place.Yaw+Angle,0));
    SkyDetails.Sample(Plan.Region(),Eye,Place.At,Place.Yaw+Angle,Clock);
    const bool Peak=Crest(Clock);
    const int Index=Peak?1:0;
    const bool Beat=Tint!=Index;
    if(Beat)
    {
        Tint=Index;
        for(auto& Cue:Signals)if(Cue.IsValid())Cue->SetVectorParameterValue(TEXT("Color"),Peak?Loom::Jade:Loom::Gold);
    }
    if(Update>0&&!Beat)return;
    const bool Near=FVector::DistSquared(Eye,Plan.Axis.Start)<10700.*10700.;
    Update=Near?1.f/30.f:.15f;
    for(int I=0;I<2;++I)
    {
        auto* Strip=Halo[I].Get();
        if(!Strip)continue;
        if(Strip->IsVisible()!=Near)Strip->SetVisibility(Near);
        if(!Near)continue;
        Strokes.Reset();
        auto Add=[&](FVector At,double Yaw,double L,double W,double H,double Pitch=0.)
        {
            Strokes.Emplace(FRotator(Pitch,Plan.Axis.Yaw+Yaw,0),At,FVector(L,W,H)*.01);
        };
        // A shrinking amber dial joins the deck ring on the upbeat.
        // Tall paired markers and a solid ring also indicate it by shape.
        const double Rem=Peak?0.:(Cycle-Phase(Clock))/(Cycle-Grace);
        for(int K=0;K<4;++K)
        {
            const double X=Plan.Axis.Local(Plan.Pad(K)).X,Z=K<2?Height:0.;
            const double Radius=I?166.:167.+Rem*81.;
            for(int J=0;J<16;++J)
            {
                const double AngleRad=J*.3926990817+(I?-.83:1.)*Clock;
                const double Side=K%2==0?1.:-1.;
                const bool Lit=Peak||J%4==0;
                Add(Plan.Axis.At(X+Radius*FMath::Cos(AngleRad),Radius*FMath::Sin(AngleRad),Z+6.+I*2.),
                    AngleRad*57.2957795,I?(Lit?14.:4.):8.,I?(Lit?53.:14.):32.,2.);
                if(J%8==0)
                {
                    const double H=I?(Peak?149.:64.):29.;
                    Add(Plan.Axis.At(X+Side*(J?1.:-1.)*133.,(J?1.:-1.)*162.,Z+8.+H*.5),0,6,6,H);
                }
            }
        }
        const int A=Flying()?Lift.From:PadIndex;
        // A route preview floats just outside the actual flight envelope.
        // It never sweeps the reticle while the player fires in transit.
        for(int J=0;J<18;++J)
        {
            const int Pad=A>=0?A:I;
            const FVector Start=Plan.Pad(Pad),D=Plan.Pad(Plan.Goal(Pad))-Start;
            const double U=(J+Phase(Clock*2.)/Cycle)/18.;
            const double H=U*(1.-U)*4.*(Peak?388.:562.);
            const FVector P=Start+D*U+Plan.Axis.At(0,I?211.:-211.,H+18.)-Plan.Axis.Start;
            const bool Show=A>=0&&!Flying()&&Aligned;
            Add(P,0,Show?27.:.01,Show?7.:.01,Show?7.:.01);
        }
        if(!Strip->GetInstanceCount())Strip->AddInstances(Strokes,false,false,false);
        else Strip->BatchUpdateInstancesTransforms(0,Strokes,false,true,true);
    }
}

namespace Loom
{
// The real character remains swept by CharacterMovement. Reject a route
// before taking control if another runtime structure has occupied it.
static bool Clear(AField& F,const FLift& L,FVector Foot,FVector Target)
{
    const double Half=F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const auto Volume=FCollisionShape::MakeCapsule(F.GetCapsuleComponent()->GetScaledCapsuleRadius()+7.f,float(Half));
    const FCollisionQueryParams Query(NAME_None,false,&F);
    FVector Last=Foot+FVector(0,0,Half+5.);
    FVector D=Target-Foot;D.Z=0;
    for(int I=1;I<=24;++I)
    {
        const double Time=L.Span*I/24.;
        FVector Next=Foot+D*FMath::Min(1.,Time/(L.Span-.044))+FVector(0,0,L.LiftAt(Time)+Half+5.);
        if(F.GetWorld()->SweepTestByChannel(Last,Next,FQuat::Identity,ECC_Visibility,Volume,Query))return false;
        Last=Next;
    }
    return true;
}
static void Drive(AField& F,FVector Goal,double Left,FVector Wish,double Up,bool Launch)
{
    const auto P=F.GetActorLocation();
    const FVector V(
        FLift::Guide(Goal.X-P.X,Left)+FLift::Steering(Wish.X,Left),
        FLift::Guide(Goal.Y-P.Y,Left)+FLift::Steering(Wish.Y,Left),Up);
    if(Launch)F.LaunchCharacter(V,true,true);
    else F.GetCharacterMovement()->Velocity=V;
}
}

void FSpans::Step(AField& F,float Dt,bool Jump,bool Dodge,FVector Wish)
{
    if(!Plan.Present()||F.Menu||F.Dead||F.Clear||F.Wait>0||F.Proof.Active||!F.Ready||Dt<=0)return;
    Loop.Feed();
    UCharacterMovementComponent* Motion=F.GetCharacterMovement();
    const FVector Foot=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const FVector Look=F.GetControlRotation().Vector().GetSafeNormal2D();
    const bool Grounded=Motion->IsMovingOnGround();
    const bool Busy=Dodge||F.Bind>0||F.Evade>0||F.Mobility.Launch||F.Slip.IsTethered()||F.Slip.Riding()||
                    !Motion->PendingLaunchVelocity.IsNearlyZero();
    const bool Before=Crest(Clock);
    Clock+=Dt;
    Update-=Dt;Alert-=Dt;Link-=Dt;Lock-=Dt;
    if(Spark>0)
    {
        Roll+=Dt*(926.f*Spark);Spark=FMath::Max(0.f,Spark-Dt);
    }
    PadIndex=-1;Aligned=false;
    int Close=-1;
    double Best=911.*911.;
    for(int I=0;I<4;++I)
    {
        const FVector D=Foot-Plan.Pad(I);
        if(FMath::Abs(D.Z)>34.)continue;
        const auto Flat=D.SizeSquared2D();
        if(Flat<Best){Best=Flat;Close=I;}
        if(Flat<=Trigger*Trigger&&Grounded&&!Busy)PadIndex=I;
    }
    if(Close>=0&&!Flying()&&Close!=Nearby&&Alert<=0)
    {
        FluxWorldSound(F.GetWorld(),341,Plan.Consoles[Close].At+FVector(0,0,118),.39f,2100.f);
        Alert=4.f;
    }
    Nearby=Close;
    if(!Before&&Crest(Clock)&&Close>=0&&!Flying())
        FluxWorldSound(F.GetWorld(),340,Plan.Consoles[Close].At+FVector(0,0,118),.38f,1500.f);
    if(Flying())
    {
        // A launch is queued until CharacterMovement consumes it. A delayed
        // first movement tick does not count as an unsuccessful crossing.
        if(Lift.Elapsed==0.&&!Dodge&&!Motion->PendingLaunchVelocity.IsNearlyZero())
        {
            Animate(F.Eye->GetComponentLocation());return;
        }
        Lift.Elapsed+=Dt;
        const FVector Goal=Plan.Pad(Lift.Target);
        const double Delta=Goal.Z-Foot.Z;
        const auto V=Motion->Velocity;
        const double Remain=Lift.Remaining(V.Z,Delta);
        if(!Busy&&Grounded&&Lift.Elapsed>Lift.Span*.62&&FMath::Abs(Delta)<18.&&
           FVector::DistSquared2D(Goal,Foot)<255.*255.)
        {
            ++Landings;
            const bool Chain=Link>0&&Lift.From==Recent&&Lift.From<2;
            if(Chain)++Chains;
            FluxWorldSound(F.GetWorld(),Chain?345:344,Goal+FVector(0,0,52),.7f,3420.f);
            F.LineOps.Feedback(F,.36f,.09f,true);
            F.Flare(Goal+FVector(0,0,51),Chain?Loom::Gold:Loom::Jade,271,.21f,1,2.f);
            Motion->Velocity=V.GetClampedToMaxSize2D(98.);
            Link=6.25f;Recent=Lift.Target;Lock=.16f;
            Lift.Stop();
            F.Circuit.Land(F,Plan.Id,Recent);
        }
        else if(Busy||!Motion->IsFalling()||Lift.Elapsed>Lift.Span+.24||FMath::Abs(Lift.Elapsed+Remain-Lift.Span)>.29)
        {
            // A competing dash, pull or real collision returns the player
            // to ordinary movement. No warp or reward on an interrupted arc.
            Lift.Stop();Lock=.32f;Link=0;++Cancels;
        }
        else Loom::Drive(F,Goal,Remain,Wish,V.Z,false);
    }
    else if(PadIndex>=0)
    {
        const int To=Plan.Goal(PadIndex);
        const FVector Goal=Plan.Pad(To);
        Aligned=(Look|(Goal-Foot).GetSafeNormal2D())>=.60;
        if(Aligned&&Jump&&Lock<=0)
        {
            FLift Proposed;
            Proposed.Launch(PadIndex,To,Crest(Clock),-Motion->GetGravityZ(),Goal.Z-Foot.Z);
            if(Loom::Clear(F,Proposed,Foot,Goal))
            {
                Lift=Proposed;
                ++Launches;if(Lift.Fast)++Perfects;
                F.StopJumping();
                F.Slip.Suspend(F);
                Loom::Drive(F,Goal,Lift.Span,Wish,Lift.Initial,true);
                FluxWorldSound(F.GetWorld(),Lift.Fast?343:342,Foot+FVector(0,0,61),.74f,3820.f);
                F.LineOps.Feedback(F,Lift.Fast?.48f:.32f,.108f);
                F.Flare(Foot+FVector(0,0,45),Lift.Fast?Loom::Jade:Loom::Gold,212,.17f,1,2.f);
                Spark=.88f;Update=0;
            }
        }
    }
    Animate(F.Eye->GetComponentLocation());
}

void FSpans::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas,bool Chart)const
{
    if(!HUD||!Canvas||!F.Ready||F.Dead||F.Clear||F.Proof.Active||F.Wait>0)return;
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    if(U<=0)return;
    const float C=Canvas->SizeX/(2*U),M=Canvas->SizeY/(2*U);
    const FLinearColor Ink(.003f,.012f,.024f,.97f),Paper(.94f,.965f,1.f);
    const FLinearColor Amber(1,.635f,.193f),Mint(.211f,1,.782f);
    if(Chart)
    {
        if(F.Foundry.Panel||F.TrailHunt.Details||F.Soundings.Panel)return;
        const float K=548.f/(2*FluxWorldHalf);
        auto Point=[&](FVector P){return FVector2D((C+220+P.Y*K)*U,(M-P.X*K)*U);};
        for(int I:{0,1})
        {
            const auto P=Point(Plan.Pad(I)),Q=Point(Plan.Pad(I+2));
            const bool Done=F.Circuit.Done(F,Plan.Id,I);
            HUD->DrawLine(P.X,P.Y,Q.X,Q.Y,Ink,5.f*U);
            HUD->DrawLine(P.X,P.Y,Q.X,Q.Y,Amber,2.f*U);
            HUD->DrawRect(Ink,Q.X-5*U,Q.Y-5*U,10*U,10*U);
            HUD->DrawRect(Amber,Q.X-3*U,Q.Y-3*U,6*U,6*U);
            HUD->DrawRect(Ink,P.X-10*U,P.Y-10*U,20*U,20*U);
            FluxText(Canvas,I?TEXT("B"):TEXT("A"),P.X,P.Y-9*U,16*U,Done?Mint:Paper,true);
            if(Done)HUD->DrawRect(Mint,P.X-9*U,P.Y+8*U,18*U,2*U);
        }
        return;
    }
    if(F.Menu||F.Chart||Flying()||PadIndex<0||F.Slip.IsTethered()||F.Slip.Riding())return;
    const bool Fast=Crest(Clock);
    const float Fill=Fast?1.f:float((Phase(Clock)-Grace)/(Cycle-Grace));
    const auto* Letter=Plan.Goal(PadIndex)?TEXT("B"):TEXT("A");
    const auto* Action=F.LineOps.ControllerInput?TEXT("A"):TEXT("SPACE");
    const FString Text=Aligned?FString::Printf(TEXT("%s   LIFT TO %s    /    %s"),Action,Letter,Fast?TEXT("QUICK"):TEXT("GLIDE")):
        FString::Printf(TEXT("FACE %s    /    FOLLOW CHEVRONS"),Letter);
    const float Top=(M+76)*U;
    HUD->DrawRect(Ink,(C-119)*U,Top,238*U,23*U);
    HUD->DrawRect(Fast?Mint:Amber,(C-118)*U,Top+20*U,236*U*Fill,3*U);
    FluxText(Canvas,Text,C*U,Top+2*U,13*U,Fast&&Aligned?Mint:Paper,true);
}
}
