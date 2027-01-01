#include "Nightglass.h"
#include "StudioProjection.h"
#include "GameFramework/PlayerController.h"
#include "Field.h"
#include "AudioFX.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Nightglass
{
namespace Finish
{
static FLinearColor Dye(int Model,bool Hot,int Hand=0)
{
    switch(Model)
    {
        case Duet:return Hot?FLinearColor(1.3f,2.4f,2.2f):Hand?FLinearColor(.25f,1.46f,2.66f):FLinearColor(2.82f,.81f,.23f);
        case Hailstone:return Hot?FLinearColor(2.8f,1.85f,.31f):FLinearColor(.15f,2.99f,2.42f);
        case Shiver:return Hot?FLinearColor(.71f,2.61f,3.22f):FLinearColor(.19f,1.12f,2.9f);
        default:return Hot?FLinearColor(3.17f,1.82f,.48f):FLinearColor(2.48f,.19f,2.81f);
    }
}
static int Trail(int Model,bool Hot){return Model==Diadem?(Hot?5:3):Model==Hailstone&&Hot?5:1;}
static bool Clear(AField& F,FVector A,FVector B)
{
    const FVector D=B-A;
    return D.IsNearlyZero()||(!F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F))&&
           F.Squad.PanelHit(A,D.GetSafeNormal(),float(D.Size()))<0);
}
static FVector VisiblePoint(AField& F,const FNightglass::FRound& R)
{
    if(R.Embedded||R.Skipped||R.Travel>390.)return R.At;
    const FVector Offset=R.Tip*(1.-R.Travel/390.);
    const FVector P=R.At+Offset;
    return Clear(F,R.At,P)?P:R.At;
}
}
}

FNightglass::FBody FNightglass::Spawn(AField& F,int Model)
{
    using namespace Nightglass;
    for(int I=Pool.Num()-1;I>=0;--I)
    {
        if(Pool[I].Model!=Model)continue;
        FBody Body=Pool[I];
        Pool.RemoveAtSwap(I,1,EAllowShrinking::No);
        if(Body.Shape.IsValid())return Body;
    }
    FBody Body;
    auto* Part=NewObject<UProceduralMeshComponent>(&F);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCastShadow(false);
    Part->SetGenerateOverlapEvents(false);
    Part->SetVisibility(false);
    Body.Model=Model;
    Body.Shape=Part;
    const TCHAR* Name=Model==Hailstone?TEXT("hailstone_round"):Model==Shiver?TEXT("shiver_round"):TEXT("diadem_round");
    Body.Signal=Carillon::Load(Part,Name);
    Part->RegisterComponent();
    return Body;
}
void FNightglass::Reclaim(FRound& R)
{
    if(auto* Part=R.Body.Shape.Get())
    {
        // Keep a small working set across concentrated volleys. Dispose
        // excess geometry and materials immediately on a quiet frame.
        int Count=0;
        for(const FBody& B:Pool)if(B.Model==R.Model)++Count;
        if(Count<6){Part->SetVisibility(false);Pool.Add(R.Body);}
        else Part->DestroyComponent();
    }
    R.Body=FBody{};
}
void FNightglass::Paint(AField& F,FRound& R)
{
    using namespace Nightglass;
    auto* Part=R.Body.Shape.Get();
    if(!Part)return;
    const FVector P=Finish::VisiblePoint(F,R),N=R.Velocity.GetSafeNormal();
    const bool Gem=R.Model==Diadem;
    const float Phase=R.Embedded?1.f-float(R.Fuse)/Nightglass::Embed:0.f;
    const bool Hot=R.Empowered||R.Embedded;
    const int Hue=Finish::Trail(R.Model,Hot);
    const double PrismaticWave=FMath::Sin(R.Time*31.);
    auto Q=N.Rotation().Quaternion();
    if(R.Model==Hailstone)Q=Q*FQuat(FVector::RightVector,R.Travel/21.);
    else Q=Q*FQuat(FVector::ForwardVector,R.Time*(Gem?13.:6.));
    // The loaded marble is 6.36 cm in radius, swelling as it clears the bore.
    // Only its posed model scales. Collision keeps a conservative 12 cm shell.
    const double Gain=R.Model==Hailstone?.53+.47*Bound(R.Travel/116.,0.,1.):
        Gem?(Hot?1.31:1.)+.047*PrismaticWave:R.Embedded?1.-.09*Phase:1.;
    Part->SetWorldTransform(FTransform(Q,P,FVector(Gain)));
    if(!Part->IsVisible())Part->SetVisibility(true);
    const int State=R.Embedded?2+int(Phase*10):Hot?1:0;
    if(R.Body.Signal.IsValid()&&R.Body.Hue!=State)
    {
        const float Boost=R.Embedded?1.f+.81f*Phase*Phase:1.f;
        R.Body.Signal->SetVectorParameterValue(TEXT("Color"),Finish::Dye(R.Model,Hot)*Boost);
        R.Body.Hue=State;
    }
    if(R.Paint<1./60.-.00001)return;
    R.Paint=0;
    if(!R.Embedded&&F.Sparks.Num()<251)
    {
        if(R.Travel>610.||Finish::Clear(F,R.Previous,P))
            F.TraceLight(R.Previous,P,Hue,Hot?2.2f:1.35f,Hot?.087f:.062f);
        if(Gem&&Hot)
        {
            for(int S:{-1,1})
            {
                const FVector Wing=Q.GetAxisY()*(15.*S);
                F.TraceLight(P+Wing,P+Wing*1.7-N*51.,3,1.6f,.051f);
            }
        }
        if(R.Model==Hailstone&&R.Skipped)
            F.Particle(P,-N*116.+Q.GetAxisZ()*91.,FVector(5,2,2),.17f,false);
    }
    else if(R.Embedded&&Phase>.71&&F.Sparks.Num()<249)
    {
        const FVector E=Q.GetAxisZ().RotateAngleAxis(360.*Phase*3.,N);
        F.TraceLight(P-N*19.,P-N*16.+E*(6.+16.*Phase),1,1.3f,.052f);
    }
    R.Previous=P;
}
void FNightglass::MuzzleFX(AField& F,int M,FVector Tip,int Hand,int Count,bool Charged)
{
    using namespace Nightglass;
    const float Force=M==Duet?.44f:M==Hailstone?1.18f:M==Shiver?.28f+.14f*Count:Charged?.81f:.39f;
    const FLinearColor Color=Finish::Dye(M,Charged,Hand);
    const FVector N=F.GetControlRotation().Vector(),Right=F.Eye->GetRightVector(),Up=F.Eye->GetUpVector();
    const float Side=Hand?-1.f:1.f;
    F.Kick=FMath::Min(1.f,Force);
    F.Rebound=Force;F.BankSpeed+=Side*(M==Duet?16.f:Force*21.f);
    F.LineOps.Recoil(F,Force*.61f,M==Hailstone?.135f:Charged?.094f:.055f,M==Hailstone);
    F.BenchFX.Report(F,M==Duet?118+Hand:M==Hailstone?121:M==Shiver?125:Charged?128:127);
    // A fully retracted muzzle can sit inside the camera at a tight corner.
    if(FVector::DistSquared(F.Eye->GetComponentLocation(),Tip)<16.*16.)return;
    F.FlashLight->SetWorldLocation(Tip);F.FlashLight->SetLightColor(Color);
    F.Energy=.048f*Force;
    F.FlashLight->SetIntensity(F.Energy*28200*FluxOutput::Lamp(F.OutputCab.Applied.Flash));
    F.Flare(Tip,Color,7+Force*14,.056f,M==Shiver?1:2,1.48f);
    const int Points=M==Hailstone?8:M==Diadem?5:3;
    for(int J=0;J<Points&&F.Sparks.Num()<263;++J)
    {
        const FVector Ray=Right.RotateAngleAxis(J*360./Points+Art.FRand()*7.,N);
        if(M==Diadem||M==Shiver)
            F.TraceLight(Tip+Ray*4,Tip+Ray*10+N*(Charged?27.:15.),Finish::Trail(M,Charged),.93f,.071f);
        else
            F.Particle(Tip+Ray*3.,N*(240.+Force*138.)+Ray*(76.+Force*130.),FVector(14,1.4,1.4),.066f,Hand||M==Hailstone);
    }
    if(M==Duet&&F.Sparks.Num()<263)
    {
        const FVector Port=Tip-N*17.+Right*(3*Side);
        auto* Casing=F.Sprite(5,Port,FVector(3.7,1.25,1.25));
        Casing->SetWorldRotation((N+Right*(Art.FRand()*Side)).Rotation());
        const FVector Velocity=F.GetVelocity()*.56+Right*(Side*Art.FRandRange(146,225))+Up*121.-N*16.;
        F.Sparks.Add({Casing,Velocity,.59f,790});
        if(F.RivetFX.Replaces(M))Casing->SetVisibility(false);
    }
}
void FNightglass::HitFX(AField& F,FVector At,int Model,bool Special)
{
    using namespace Nightglass;
    const FLinearColor Color=Finish::Dye(Model,Special);
    if(Model==Hailstone)
    {
        F.Flare(At,Color,164,.26f,1,2.08f);
        F.Flare(At,Color,85,.12f,2,1.9f);
        for(int K=0;K<12&&F.Sparks.Num()<250;++K)
        {
            const FVector D=FVector::ForwardVector.RotateAngleAxis(K*30.,FVector::UpVector);
            const FVector V=D*Art.FRandRange(310.f,540.f)+FVector::UpVector*Art.FRandRange(90.f,330.f);
            F.Particle(At+D*13.,V,FVector(23,4,3),.37f,K%3!=1);
        }
        return;
    }
    F.Flare(At,Color,Special?55:29,Special?.142f:.083f,Special?1:0,1.47f);
    if(Model==Shiver&&Special)
    {
        for(int J=0;J<4&&F.Sparks.Num()<252;++J)
            F.Particle(At,Art.VRand()*256.+FVector(0,0,48),FVector(13,2,2),.14f,true);
    }
}
void FNightglass::Lattice(AField& F,FVector From,FVector To,int Index)
{
    const FVector N=To-From;
    if(N.IsNearlyZero()){HitFX(F,To,Nightglass::Diadem,true);return;}
    FVector U,V;
    N.GetSafeNormal().FindBestAxisVectors(U,V);
    FVector Last=From;
    for(int J=1;J<=7;++J)
    {
        const double T=J/7.;
        const double Angle=450.*T+90.*Index;
        const double Lift=FMath::Min(31.,N.Size()*.15)*FMath::Sin(T*PI);
        const FVector Offset=U.RotateAngleAxis(Angle,N.GetSafeNormal())*Lift;
        const FVector P=Nightglass::Finish::Clear(F,Last,From+N*T+Offset)?From+N*T+Offset:From+N*T;
        F.TraceLight(Last,P,J%3==0?5:3,3.5f-Index*.75f,.165f);
        Last=P;
    }
    F.TraceLight(From,To,1,1.54f,.117f);
    HitFX(F,To,Nightglass::Diadem,true);
}

void FNightglass::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
    using namespace Nightglass;
    const int Model=F.P->Gun().Model;
    if(!Handles(Model)||F.Menu||F.Swap>0||F.Reload>0||F.Wait>0||F.Dead||F.Clear)return;
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float X=Canvas->SizeX*.5f,Y=Canvas->SizeY*.5f;
    const FLinearColor Dark(.006f,.014f,.038f,.88f),Gold(1,.65f,.21f),Ice(.32f,.91f,1),Dim(.28f,.37f,.46f),Lilac(.82f,.55f,1.f);
    auto Box=[&](float A,float B,float W,float H,FLinearColor Ink)
    {
        HUD->DrawRect(Ink,X+A*U,Y+B*U,W*U,H*U);
    };
    auto Line=[&](float A,float B,float C,float D,FLinearColor Ink,float Width)
    {
        HUD->DrawLine(X+A*U,Y+B*U,X+C*U,Y+D*U,Ink,Width*U);
    };
    auto Text=[&](const TCHAR* Label,FLinearColor Ink)
    {
        FluxText(Canvas,Label,X,Y+59*U,13*U,Ink,true);
    };

    if(Model==Duet)
    {
        const int Hand=F.GlassView.LeftFree(F)?0:NextHand();
        for(int I=0;I<2;++I)
        {
            const float Sign=I?-1.f:1.f;
            const float T=Sign*(28.f+5.f*Springs[I]);
            const FLinearColor Ink=Hand==I?(I?Ice:Gold):Dim;
            Line(T,13,T+Sign*6,20,Dark,4.5f);
            Line(T,13,T+Sign*6,20,Ink,2.2f);
        }
        if(Linked())
        {
            Box(-33,47,66,7,Dark);
            const float Span=62.f*Pair.Remaining/LinkTime;
            const FLinearColor Cue=Pair.Side==Hand?Dim:Hand?Ice:Gold;
            Box(-Span*.5f,49,Span,3,Cue);
            // Match the remaining hand to a moving target when the player
            // looks away. Neither UI nor projectile effects reveal cloaks.
            for(const auto& B:F.Bots)
            {
                if(B.Actor!=Mark.Get()||B.Cloaked||B.HP<=0)continue;
                const FVector Origin=F.Eye->GetComponentLocation();
                const FVector Point=Wildhunt::Aim(B);
                if(((Point-Origin)|F.GetControlRotation().Vector())<250.||!Finish::Clear(F,Origin,Point))break;
                const FVector Projected=HUD->Project(Point);
                const float A=float(Projected.X-X)/U,C=float(Projected.Y-Y)/U;
                if(A*A+C*C<42*42||FMath::Abs(A)>325||FMath::Abs(C)>182)break;
                const float Sign=Hand?-1.f:1.f;
                const float Side=A+Sign*(14.f+Span*.15f);
                for(int D:{-1,1})
                {
                    Line(Side,C,Side+Sign*5,C+D*5,Dark,4);
                    Line(Side,C,Side+Sign*5,C+D*5,Cue,1.8f);
                }
                break;
            }
        }
        else if(Glint>0)Text(TEXT("PAIRED"),Ice);
    }
    else if(Model==Hailstone)
    {
        if(F.Aim>.45f)
        {
            const FVector Eye=F.Eye->GetComponentLocation();
            const FVector Axis=F.GetControlRotation().Vector();
            for(const auto& Dot:Path)
            {
                if(((Dot.P-Eye)|Axis)<120)continue;
                const FVector Pos=HUD->Project(Dot.P);
                const float A=float(Pos.X-X)/U,B=float(Pos.Y-Y)/U;
                if(A*A+B*B<13*13||FMath::Abs(A)>362||FMath::Abs(B)>205)continue;
                if(Dot.Kind==1)
                {
                    Line(A-6,B-5,A,B+2,Dark,4);Line(A,B+2,A+6,B-5,Dark,4);
                    Line(A-6,B-5,A,B+2,Gold,2);Line(A,B+2,A+6,B-5,Gold,2);
                }
                else if(Dot.Kind==3)
                {
                    Box(A-5,B-1,10,2,Dim);Box(A-1,B-5,2,10,Dim);
                }
                else
                {
                    Box(A-2.25f,B-2.25f,4.5f,4.5f,Dark);
                    Box(A-1.25f,B-1.25f,2.5f,2.5f,Dot.Kind==2?Gold:Ice);
                }
            }
        }
        if(Glint>0)Text(TEXT("SKIP HIT"),Gold);
    }
    else if(Model==Shiver)
    {
        const int Loaded=Blades();
        if(Charging()||Glint>0)
        {
            Box(-39,44,78,12,Dark);
            const double Lens=FMath::Clamp(double(F.Eye->FieldOfView),36.,140.);
            const double Slope=StudioProjection::Slope(F.Eye.Get(),Cast<APlayerController>(F.GetController()),Lens);
            for(int I=0;I<3;++I)
            {
                const float A=-36.f+I*25.f;
                const bool LiveSlot=Loaded>I;
                const FLinearColor Color=Loaded==3?Gold:Ice;
                if(I>=F.Ammo)Box(A+4,49,14,2,Dim);
                else
                {
                    Box(A,47,22,6,Dim);
                    const float T=I==0?1.f:FMath::Clamp(Charge()*2.f-I+1.f,0.f,1.f);
                    if(T>0&&Charging())Box(A,47,T*22,6,LiveSlot?Color:Lilac);
                }
                if(LiveSlot)
                {
                    const float Shift=float(FMath::Tan(FMath::DegreesToRadians(Spread(I,Loaded,F.Aim))));
                    const float Off=FMath::Clamp(float(Shift/Slope),-90.f,90.f);
                    Line(Off,22,Off+Shift*60,28,Dark,4);
                    Line(Off,22,Off+Shift*60,28,Color,1.65f);
                }
            }
            if(Loaded>0&&Loaded==FMath::Min(3,F.Ammo))Text(TEXT("RELEASE"),Loaded==3?Gold:Ice);
            else if(!Charging())Text(TEXT("FULL FAN"),Ice);
        }
    }
    else
    {
        const bool Ready=Crowned();
        for(int I=-1;I<=1;++I)
        {
            const float A=I*13.f,B=I?50.f:46.f;
            const FLinearColor Ink=Ready?Gold:Streak()>I+1?Lilac:Dim;
            Line(A-4,B+4,A,B-3,Dark,4.3f);Line(A,B-3,A+4,B+4,Dark,4.3f);
            Line(A-4,B+4,A,B-3,Ink,2);Line(A,B-3,A+4,B+4,Ink,2);
        }
        if(Ready){Box(-16,55,32,2,Gold);Text(TEXT("CROWNED"),Gold);}
        else if(Glint>0)Text(TEXT("CROWN HIT"),Lilac);
    }
}
