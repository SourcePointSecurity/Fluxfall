#include "Slipstream.h"
#include "HudLayout.h"
#include "Field.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FSlipstream::Visuals(AField& F)
{
    const FVector Eye=F.Eye->GetComponentLocation();
    const double Now=F.Age;
    auto Point=[&](int Index)
    {
        const auto P=Layout.Points[Index].Ring;
        return FVector(P.X,P.Y,P.Z+5.*FMath::Sin(2.*Now+Index));
    };
    for(int I=0;I<Layout.Count;++I)
    {
        auto& State=Beacon[I];
        auto* Ring=State.Ring.Get();
        if(!Ring)continue;
        const FVector P=Point(I),Near=Eye-P;
        const bool Show=Near.SizeSquared()<FMath::Square(5200.);
        if(Show!=Ring->IsVisible())Ring->SetVisibility(Show);
        if(!Show)continue;
        FRotator Face=Near.Rotation();
        Face.Roll=FMath::Fmod(31.*Now+I*72.+(Hook==I?Phase*216.:0.),360.);
        Ring->SetWorldLocationAndRotation(P,Face);
        const int Glow=Hook==I?3:Target==I&&Available?2:Target==I&&Open&&Journey.Cooldown<=0?1:0;
        if(Glow!=State.Tone)
        {
            const FLinearColor Colors[]={{.06f,.58f,.83f},{.03f,1.53f,2.6f},{.27f,3.8f,1.95f},{.3f,3.6f,6.2f}};
            if(State.Lamp.IsValid())State.Lamp->SetVectorParameterValue(TEXT("Color"),Colors[Glow]);
            State.Tone=Glow;
        }
    }
    int Used=0;
    auto Link=[&](FVector A,FVector B,double Width,int Paint)
    {
        if(Used>=22)return;
        const FVector Center=(A+B)*.5,Delta=B-A;
        const double Length=Delta.Size();
        if(Length<.1)return;
        if(Used>=Thread.Num())Thread.AddDefaulted();
        auto& Handle=Thread[Used++];
        if(!Handle.IsValid())Handle=F.Sprite(Paint,Center,FVector(1));
        auto* Mesh=Handle.Get();
        if(Mesh->GetMaterial(0)!=F.Paints[Paint].Get())Mesh->SetMaterial(0,F.Paints[Paint].Get());
        Mesh->SetWorldTransform(FTransform(Delta.Rotation(),Center,FVector(Length,Width,Width)*.01));
    };
    if(IsTethered())
    {
        // Emerging from the lower left keeps muzzle flash and sights clear.
        const FRotator View=F.GetControlRotation();
        const FVector Grip=Eye+View.RotateVector(FVector(51,-31,-34));
        const FVector Knot=Point(Hook);
        const FVector Across=FVector::CrossProduct(FVector::UpVector,Knot-Grip).GetSafeNormal();
        auto Cable=[&](double T)
        {
            const double Arch=4.*T*(1.-T);
            const double Whip=FMath::Sin(10.*T-15.*Now)*4.+Lane*.055;
            return FMath::Lerp(Grip,Knot,T)+Across*(Arch*Whip)-FVector(0,0,Arch*(7.+29.*(1.-Phase)));
        };
        for(int I=0;I<11;++I)
        {
            const double T=I/11.;
            Link(Cable(T),Cable((I+1)/11.),1.3+T*1.32,Bonus?1:6);
        }
        for(int I=0;I<3;++I)
        {
            const double U=FMath::Fmod(Phase*1.71+I/3.,1.)*.94;
            Link(Cable(U),Cable(U+.029),3.+U*1.66,Bonus?4:1);
        }
        if(Phase>=Wake)
        {
            const double J=Phase*43.;
            const FVector AcrossKnot=FVector(Arc.Side.X,Arc.Side.Y,0.);
            const FVector Pulse=Knot+AcrossKnot*(FMath::Sin(J)*64.)+FVector(0,0,51.*FMath::Cos(J));
            F.Particle(Pulse,(Grip-Knot).GetSafeNormal()*295.,FVector(35,3,3),.28f,true);
            Wake=float(Phase+.045);
        }
    }
    else if(Target>=0&&Open&&Journey.Cooldown<=0&&F.Aim<.5f)
    {
        // World-space dashes depth-test against the same cover as the cable.
        auto At=[&](double T)
        {
            const auto P=Arc.At(T);return FVector(P.X,P.Y,P.Z);
        };
        for(int I=0;I<10;++I)
        {
            const double U=.24+.069*I+.02*FMath::Sin(4.7*Now);
            Link(At(U),At(U+.014),2.25,Available?4:1);
        }
        const FVector End=FVector(Preview.X,Preview.Y,7.);
        const FVector Forward(Arc.Along.X,Arc.Along.Y,0),Right(Arc.Side.X,Arc.Side.Y,0);
        for(int I:{-1,1})for(int J=0;J<2;++J)
        {
            const auto Arrow=End+Forward*(J*36.);
            Link(Arrow,Arrow-Forward*32.+Right*(I*36.),4.3,Available?4:1);
        }
    }
    while(Thread.Num()>Used)
    {
        auto Part=Thread.Pop(EAllowShrinking::No);
        if(Part.IsValid())F.Recycle(Part.Get());
    }
}

void FSlipstream::Draw(AHUD* HUD,const AField& F,UCanvas* Canvas)const
{
    if(!Layout.Count||F.Wait>0||F.Menu||!F.Ready||F.Dead||F.Clear)return;
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float X=Canvas->SizeX*.5f,Y=Canvas->SizeY*.5f;
    const FLinearColor Dark(.003f,.013f,.024f,.89f),Pale(.94f,.97f,1),Sky(.13f,.77f,1),Mint(.29f,1,.66f),Sand(1,.74f,.29f);
    if(Wind.Present&&WindDisplay(HUD,F,Canvas))return;
    const bool Active=IsTethered();
    const bool Won=Feedback>0;
    const bool Chosen=Target>=0&&F.Aim<.5f;
    if(!Active&&!Won&&!Chosen&&Refusal<=0)
    {
        // A single optional hint lives beside the actual first ring. Never
        // point through walls, over an aimed weapon or through combat tells.
        if(Casts||F.Age<.45f||F.Age>7.f||F.Firing||F.Aim>.15f||F.Hurt>0||F.HasBoss||
           F.P->Wave>2||F.GetActorLocation().Size2D()>310.||!Beacon[0].Ring.IsValid())return;
        for(const auto& B:F.Bots)if(B.Wind>0)return;
        const FVector P=Beacon[0].Ring->GetComponentLocation();
        const FVector Viewer=F.Eye->GetComponentLocation();
        if(FVector::DotProduct((P-Viewer).GetSafeNormal(),F.GetControlRotation().Vector())<.89||
           F.GetWorld()->LineTraceTestByChannel(Viewer,P,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))return;
        const FVector Projected=HUD->Project(P);
        if(Projected.X<X-240.*U||Projected.X>X+222.*U||Projected.Y<86.*U||Projected.Y>Y-38.*U)return;
        const float H=Projected.Y-12*U;
        float L=Projected.X+52*U;
        const auto HudBounds=CampaignHud::Measure(F);
        if(F.SaveFail||F.ToastTime>0||F.PadLink.Status.Warn(F.Clock))return;
        if(H<(HudBounds.Bottom+4.f)*U&&L+238*U>Canvas->SizeX-396*U){
            L=Projected.X-290*U;
            if(L<300*U)return;
        }
        HUD->DrawRect(Dark,L,H,238*U,25*U);
        HUD->DrawRect(Sky,L,H,3*U,25*U);
        FluxText(Canvas,TEXT("A / SPACE TWICE   /   AIM AT RING"),L+12*U,H+4*U,13*U,Pale,false);
        return;
    }
    const bool Pad=(Active||Journey.Armed)?UsingPad:F.LineOps.ControllerInput;
    FString Hint;
    if(Won)
    {
        Hint=LastGain>=.5f?FString::Printf(TEXT("SKY HIT   /   +%d MANA"),FMath::RoundToInt(LastGain)):TEXT("SKY HIT   /   MANA FULL");
    }
    else if(Active)Hint=Bonus?TEXT("BLUE ARC   /   HIT FOR MANA"):
        Phase>Slipstream::BlueUntil?TEXT("COAST   /   RELEASING"):Pad?TEXT("STEER  LS     /     A  DROP"):TEXT("STEER  A D     /     SPACE  DROP");
    else if(Refusal>0||!Open)Hint=TEXT("LINE BLOCKED   /   STEP CLEAR");
    else if(Journey.Cooldown>0)Hint=FString::Printf(TEXT("TETHER   /   %.1fs"),Journey.Cooldown);
    else if(Available)Hint=Pad?TEXT("A   /   CATCH RING"):TEXT("SPACE   /   CATCH RING");
    else Hint=Pad?TEXT("A   JUMP    /    A AGAIN TO TETHER"):TEXT("SPACE   /   TAP TWICE TO TETHER");
    const float W=282*U,Top=Y-116*U;
    const auto Color=Won||Available?Mint:Refusal>0||(!Open&&!Active)?Sand:Sky;
    HUD->DrawRect(Dark,X-W*.5f,Top,W,27*U);
    FluxText(Canvas,Hint,X,Top+4*U,15*U,Color,true);
    if(Active)
    {
        HUD->DrawRect(Dark,X-W*.5f,Top+27*U,W,5*U);
        HUD->DrawRect(Sky,X+W*float(Slipstream::BlueFrom-.5),Top+27*U,W*float(Slipstream::BlueUntil-Slipstream::BlueFrom),3*U);
        HUD->DrawRect(Pale,X+W*float(Phase-.5)-2*U,Top+25*U,4*U,7*U);
    }
}
