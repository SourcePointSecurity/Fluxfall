#include "Kiln.h"
#include "Field.h"
#include "AudioFX.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

void FKiln::Reset(AField& F)
{
    for(auto& C:Charges)Reclaim(F,C);
    *this=FKiln{};
}

void FKiln::Cancel()
{
    Stop();
    Focus.Reset();Links=0;
    Signal=Debounce=0;
}

bool FKiln::Request(AField& F,bool Down,float Dt)
{
    const int32 M=F.P->Gun().Model;
    if(F.Menu||F.Reload>0||F.Swap>0||!F.Ammo||F.Wait>0||F.HP<=0)
    {
        Cancel();
        return false;
    }
    const bool Locked=Spin>=.98f;
    const bool Tight=Choke>=.96f;
    const bool FireNow=Advance(M,Down,F.Aim,F.Fire,Dt);
    const bool Ready=Beat>0&&Released&&!Down&&!Chimed;
    if(Ready||(!Locked&&Spin>=.98f)||(!Tight&&Choke>=.96f))
    {
        Chimed=true;
        if(Debounce<=0)
        {
            FluxSound(F.GetWorld(),79);
            F.LineOps.Feedback(F,.16f,.043f);
            Debounce=.22f;
        }
    }
    return FireNow&&(M!=KilnFire::Pitch||Charges.Num()<24);
}

FVector FKiln::Muzzle(AField& F)const
{
    constexpr double Forward[]={29.,72.,59.,65.,53.};
    const int32 Slot=F.P->Gun().Model-KilnFire::Cadence;
    const FVector Aim=F.Eye->GetComponentLocation();
    const FVector Tip=F.Outlands.FlashSocket(F,F.Weapon->GetComponentTransform().TransformPosition(FVector(Forward[Slot],0,2.5)));
    FHitResult Hit;
    // Don't show a second muzzle flash through the far side of close cover.
    if(F.GetWorld()->LineTraceSingleByChannel(Hit,Aim,Tip,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))
        return Aim+(Tip-Aim).GetSafeNormal()*FMath::Max(0.,double(Hit.Distance)-7.);
    return Tip;
}

float FKiln::Begin(AField& F,float Interval)
{
    const int32 M=F.P->Gun().Model;
    const int32 Slot=M-KilnFire::Cadence;
    const float Delay=Fire(M,Interval);
    if(M==KilnFire::Trident&&Stage==1){Focus.Reset();Links=0;}
    ++Fired[Slot];
    const bool Heavy=M==KilnFire::Cleaver||M==KilnFire::Pitch||(M==KilnFire::Cadence&&Technique);
    const float Force=M==KilnFire::Bellows?.54f-.17f*Spin:M==KilnFire::Trident?.29f+.045f*Stage:
        M==KilnFire::Cleaver?1.27f:M==KilnFire::Pitch?.94f:Technique?1.22f:.83f;
    F.LineOps.Recoil(F,Force*.59f,Heavy?.109f:M==KilnFire::Trident?.037f:.056f,Heavy,Delay);
    F.BenchFX.Report(F,72+Slot);
    F.Kick=FMath::Min(1.f,Force);
    F.Rebound=Force;
    F.BankSpeed+=Force*(M==KilnFire::Bellows&&Fired[Slot]%2? -16.f:24.f);

    static const FLinearColor Palette[]={{2.85f,.9f,.15f},{2.5f,1.28f,.35f},{2.9f,.53f,.17f},
        {.19f,1.52f,2.57f},{.35f,2.16f,.95f}};
    const FLinearColor Ink=M==KilnFire::Cadence&&Technique?FLinearColor(.51f,2.37f,2.8f):Palette[Slot];
    TipAt=Muzzle(F);
    const FVector Origin=TipAt;
    const FVector Aim=F.GetControlRotation().Vector();
    const FVector Side=F.Eye->GetRightVector(),Up=F.Eye->GetUpVector();
    F.FlashLight->SetLightColor(Ink);
    F.FlashLight->SetWorldLocation(Origin);
    F.Energy=.059f*Force;
    F.FlashLight->SetIntensity(F.Energy*25200*FluxOutput::Lamp(F.OutputCab.Applied.Flash));
    const int32 Barrels=M==KilnFire::Cleaver?2:1;
    for(int32 I=0;I<Barrels;++I)
    {
        const FVector Exit=Origin+(Barrels>1?Side*(I?2.72:-2.72):FVector::ZeroVector);
        F.Flare(Exit,Ink,9+Force*9,.064f,2,1.45f);
        const int32 N=Barrels>1?5:M==KilnFire::Trident?3:4;
        for(int32 J=0;J<N;++J)
        {
            const FVector Petal=Side.RotateAngleAxis((J+FX.FRand()*.32)*360./N,Aim);
            F.Particle(Exit+Petal*2,Aim*(426*Force)+Petal*(96+Force*102),FVector(6+8*Force,1.2,1.2),
                .051f,Slot>=3||(Slot==0&&Technique));
        }
    }
    if(M!=KilnFire::Pitch&&F.Sparks.Num()<266)
    {
        const FVector Port=F.Eye->GetComponentLocation()+Aim*47+Side*(F.Aim>.4f?6:18)-Up*8;
        const int32 Shells=Barrels==2||M==KilnFire::Bellows?2:1;
        for(int I=0;I<Shells;++I)
        {
            // A dark belt link separates from the spent brass.
            const bool Link=I==1&&M==KilnFire::Bellows;
            auto* Shell=F.Sprite(Link?6:5,Port,Link?FVector(1.6,2.1,1.):FVector(4.9,1.53,1.53));
            Shell->SetWorldRotation((Aim+Side*FX.FRand()).Rotation());
            const FVector V=F.GetVelocity()*.66+Side*FX.FRandRange(175,247)+Up*(Link?32:112+I*52)-Aim*38;
            F.Sparks.Add({Shell,V,.73f,770});
            if(F.RivetFX.Replaces(M))Shell->SetVisibility(false);
        }
    }
    return Delay;
}

FVector FKiln::Pellet(AField& F,int32 I,float Degrees)const
{
    float X=0,Y=0;
    Fan(I,F.P->Gun().Pellets,X,Y);
    const double Spread=FMath::Tan(FMath::DegreesToRadians(double(Degrees)));
    const auto Q=F.GetControlRotation().Quaternion();
    return (Q.GetAxisX()+Q.GetAxisY()*(X*Spread)+Q.GetAxisZ()*(Y*Spread)).GetSafeNormal();
}

void FKiln::Trace(AField& F,FVector Tip,FVector End,int32 I)
{
    const int32 M=F.P->Gun().Model;
    if(M==KilnFire::Cleaver)
    {
        if(I>=2&&I<F.P->Gun().Pellets-2)return;
        const FVector Mouth=Tip+F.Eye->GetRightVector()*(I%2?2.72:-2.72);
        F.TraceLight(Mouth,End,I%2?5:0,1.18f,.062f);
    }
    else if(M==KilnFire::Cadence)
    {
        F.TraceLight(Tip,End,Technique?1:0,Technique?2.35f:1.3f,Technique?.108f:.072f);
        if(Technique)F.Flare(End,FLinearColor(.23f,1.63f,2.13f),44,.121f,1,1.91f);
    }
    else if(M==KilnFire::Trident)
        F.TraceLight(Tip,End,Stage==3?4:1,.8f+Stage*.27f,.07f);
    else F.TraceLight(Tip,End,0,1.22f,.048f);
}

void FKiln::Contact(AField& F,AActor* Target,bool First)
{
    if(!First)return;
    const int32 M=F.P->Gun().Model;
    const int32 Slot=M-KilnFire::Cadence;
    ++Hits[Slot];
    if(M==KilnFire::Trident)
    {
        if(Stage==1){Focus=Target;Links=1;}
        else if(Links==Stage-1&&Focus.Get()==Target)++Links;
        else Links=0;
        Technique=Stage==3&&Links==3;
        if(Technique)F.LineOps.Feedback(F,.41f,.063f,true);
    }
    if(Technique)
    {
        ++Tricks[Slot];
        Signal=.22f;
    }
}

void FKiln::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
    const int32 M=F.P->Gun().Model;
    if(!KilnFire::Handles(M)||F.Swap>0||F.Menu)return;
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float X=Canvas->SizeX*.5f,Y=Canvas->SizeY*.5f;
    const FLinearColor Dark(.008f,.018f,.033f,.85f),Gold(1.f,.62f,.14f),Ice(.18f,.9f,1.f),Dim(.34f,.40f,.47f);
    auto Block=[&](float A,float B,float W,float H,FLinearColor Ink){
        HUD->DrawRect(Ink,X+A*U,Y+B*U,W*U,H*U);
    };
    if(M==KilnFire::Cadence&&Period>0&&Since<=Period+Late())
    {
        const float Width=124.f;
        const float Start=Width*(Period-Early())/(Period+Late());
        Block(-64,47,128,10,Dark);
        Block(-62+Start,49,Width-Start,6,Beat>0&&Released&&!WasDown?Ice:Gold);
        Block(-63+Since*Width/(Period+Late()),46,3,12,FLinearColor::White);
        if(Beat>0&&Released&&!WasDown)FluxText(Canvas,TEXT("TAP"),X,Y+60*U,14*U,Ice,true);
    }
    else if(M==KilnFire::Bellows&&Spin>.015f)
    {
        Block(-49,47,98,9,Dark);
        for(int I=0;I<10;++I)Block(-47+I*9.5f,49,8,5,Spin>=.98f?Ice:Spin>=.1f*(I+1)?Gold:Dim);
    }
    else if(M==KilnFire::Cleaver&&F.Reload<=0)
    {
        for(int D:{-1,1})
        {
            const float At=D*(14.f+29.f*(1.f-Choke));
            Block(At-1,-6,2,12,Choke>=.96f?Ice:Gold);
            for(int S:{-1,1})Block(D>0?At-5:At,S*6-1,5,2,Choke>=.96f?Ice:Gold);
        }
    }
    else if(M==KilnFire::Trident&&(Remaining||F.Fire>0||Signal>0))
    {
        Block(-26,47,52,9,Dark);
        for(int I=0;I<3;++I)Block(-24+I*17,49,14,5,I<Links?Ice:I<Stage?Gold:Dim);
    }
    else if(M==KilnFire::Pitch&&InFlight())
    {
        float Time=KilnFire::Fuse;
        for(const auto& C:Charges)Time=FMath::Min(Time,C.Remaining);
        Block(-43,47,86,8,Dark);
        Block(-41,49,82*FMath::Clamp(Time/KilnFire::Fuse,0.f,1.f),4,Time<.23f?Gold:Ice);
        FluxText(Canvas,FString::Printf(TEXT("%d   /   LIVE"),Charges.Num()),X,Y+57*U,14*U,Ice,true);
    }
    if(Signal>0)for(int D:{-1,1})Block(D*34-4,38,8,2,Ice);
}
