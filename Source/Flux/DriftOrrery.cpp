#include "DriftOrrery.h"
#include "Field.h"
#include "ArcCombat.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace DriftOrrery
{
namespace Detail
{
const FVector Center(46,0,57);
static float Smooth(float X)
{
    const float V=FMath::Clamp(X,0.f,1.f);
    return V*V*(3.f-2.f*V);
}
static FVector BodySpace(const FHostile& B,const FVector& Offset)
{
    return B.At(85)+FRotator(0,B.Turn,0).RotateVector(Offset*B.Scale);
}
static UProceduralMeshComponent* Mount(FHostile& B,const TCHAR* Key,int32 Light=-1,
                                        UProceduralMeshComponent* Copy=nullptr)
{
    auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
    M->SetupAttachment(B.Actor->GetRootComponent());
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetGenerateOverlapEvents(false);
    M->SetCanEverAffectNavigation(false);
    M->SetCastShadow(false);
    if(Copy)
    {
        for(int32 I=0;I<Copy->GetNumSections();++I)
        {
            if(auto* S=Copy->GetProcMeshSection(I))
            {
                M->SetProcMeshSection(I,*S);
                M->SetMaterial(I,Copy->GetMaterial(I));
            }
        }
    }
    else FluxLoadMesh(M,FString(TEXT("orrery_"))+Key);
    M->RegisterComponent();
    if(!M->GetNumSections())UE_LOG(LogTemp,Warning,TEXT("Missing Orrery model %s"),Key);
    if(Light>=0)
    {
        // Each selected mesh has one signal swatch. Shape sets it to four
        // times linear color. The other colors are bounded by one.
        for(int32 J=0;J<M->GetNumSections();++J)
        {
            auto* Mat=Cast<UMaterialInstanceDynamic>(M->GetMaterial(J));
            if(!Mat)continue;
            const FLinearColor C=Mat->K2_GetVectorParameterValue(TEXT("Color"));
            if(FMath::Max3(C.R,C.G,C.B)>2.f){B.Orrery.Lamps[Light]=Mat;break;}
        }
    }
    return M;
}
static void Bright(FRig& R,int32 Slot,float Intensity,bool Warm=false)
{
    const int32 Step=FMath::Clamp(FMath::RoundToInt(Intensity*8),0,88);
    const int32 Code=Step+(Warm?128:0);
    if(Code==R.Last[Slot])return;
    R.Last[Slot]=Code;
    if(auto* M=R.Lamps[Slot].Get())
    {
        const FLinearColor Tint=Slot==0?FLinearColor(1,.054f,.005f):
            Warm?FLinearColor(1,.34f,.052f):FLinearColor(.095f,.831f,1);
        M->SetVectorParameterValue(TEXT("Color"),Tint*(Step*.125f));
    }
}
static void Move(USceneComponent* Part,FVector Location,double Pitch=0,double Yaw=0,double Roll=0)
{
    Part->SetRelativeLocationAndRotation(Location,FRotator(Pitch,Yaw,Roll));
}

static void Leg(FHostile& B,int32 I,float S,float C,float Amount,float Down)
{
    // Two rigid links of 37 and 38 cm solve for a horizontal sole. Stance
    // targets remain at z=14 even while the pressure hull bobs or kneels.
    const float Side=I?1.f:-1.f;
    const float Lift=FMath::Max(0.f,Side*C);
    const FVector Hip(-26,Side*32,-4-Down);
    const FVector Ankle(-25+17*Side*S*Amount,Side*32,-71+12*Lift*Lift*Amount);
    const FVector Delta=Ankle-Hip;
    const double D=FMath::Clamp(Delta.Size(),1.01,74.99);
    const double A=FMath::Atan2(Delta.X,-Delta.Z)+FMath::Acos(FMath::Clamp((D*D+1369.-1444.)/(74.*D),-1.,1.));
    const FVector Knee=Hip+FVector(37*FMath::Sin(A),0,-37*FMath::Cos(A));
    const double Shin=FMath::Atan2(Ankle.X-Knee.X,Knee.Z-Ankle.Z);
    Move(B.Limb[I],Hip,FMath::RadiansToDegrees(A));
    Move(B.Limb[I+2],Knee,FMath::RadiansToDegrees(Shin));
    Move(B.Orrery.Foot[I],Ankle);
}
}

FVector Eye(const FHostile& B)
{
    if(B.Type==Type&&B.Core&&IsValid(B.Actor))
        return B.Core->GetComponentTransform().TransformPosition(FVector(32,0,0));
    return Detail::BodySpace(B,FVector(78,0,57));
}
FVector Muzzle(const FHostile& B,int32 Side)
{
    auto* Barrel=B.Orrery.Lance[Side<0?0:1];
    if(Barrel&&IsValid(B.Actor))
        return Barrel->GetComponentTransform().TransformPosition(FVector(111.5,0,0));
    return Detail::BodySpace(B,FVector(96.5,Side<0?-104:104,24));
}
FVector Satellite(const FHostile& B,int32 Index)
{
    const double A=FMath::DegreesToRadians(90.+120.*FMath::Clamp(Index,0,2));
    const FVector P(17.6,74*FMath::Cos(A),74*FMath::Sin(A));
    auto* Orbit=B.Orrery.Dial[2];
    if(Orbit&&IsValid(B.Actor))return Orbit->GetComponentTransform().TransformPosition(P);
    return Detail::BodySpace(B,Detail::Center+P);
}
Wildhunt::FBodySample Sample(const FHostile& B,int32 Slot)
{
    if(Slot==3)return {Eye(B),25*B.Scale,true};
    if(Slot==1||Slot==2)return {Detail::BodySpace(B,FVector(5,Slot==1?-83:83,24)),40*B.Scale,false};
    return {Detail::BodySpace(B,FVector(-10,0,-9)),60*B.Scale,false};
}

bool Bind(FHostile& B)
{
    if(B.Type!=Type||!IsValid(B.Actor)||!B.Actor->GetRootComponent())return false;
    FRig& R=B.Orrery;
    if(R.Hull)return true;
    using Detail::Mount;
    auto* Hull=Mount(B,TEXT("hull"));
    Hull->SetCastShadow(true);
    R.Hull=Hull;
    B.Core=Mount(B,TEXT("eye"),0);
    auto* Thigh=Mount(B,TEXT("thigh"));
    auto* Shin=Mount(B,TEXT("shin"));
    auto* Boot=Mount(B,TEXT("boot"));
    B.Limb[0]=Thigh;
    B.Limb[1]=Mount(B,TEXT("thigh"),-1,Thigh);
    B.Limb[2]=Shin;
    B.Limb[3]=Mount(B,TEXT("shin"),-1,Shin);
    R.Foot[0]=Boot;
    R.Foot[1]=Mount(B,TEXT("boot"),-1,Boot);
    R.Lance[0]=Mount(B,TEXT("lance"),1);
    R.Lance[1]=Mount(B,TEXT("lance"),2);
    R.Sail[0]=Mount(B,TEXT("port"));
    R.Sail[1]=Mount(B,TEXT("starboard"));
    R.Dial[0]=Mount(B,TEXT("iris"));
    R.Dial[1]=Mount(B,TEXT("horizon"),3);
    R.Dial[2]=Mount(B,TEXT("orbit"),4);
    R.Gait=B.Phase;
    Pose(B,0,0,0,B.Pos+FVector(-600,0,125));
    return true;
}

bool Pose(FHostile& B,float Dt,float Speed,float Age,const FVector& Target)
{
    if(B.Type!=Type)return false;
    FRig& R=B.Orrery;
    if(!R.Hull||!IsValid(B.Actor))return true;
    using namespace Detail;
    B.Lift=0;
    const bool Charging=B.Wind>0&&B.Stun<=0;
    if(Charging||B.Strike<=0)R.WindMode=B.Pattern%3;
    const float SpeedRatio=FMath::Clamp(Speed/(166.f*FMath::Max(.1f,B.Scale)),0.f,1.f);
    B.Stride=FMath::FInterpTo(B.Stride,SpeedRatio,Dt,11.f);
    const bool Open=B.Stun>0||B.Exposure>0;
    R.Brake=FMath::FInterpConstantTo(R.Brake,Open?1.f:0.f,Dt,Open?4.7f:2.8f);
    const float Brake=Smooth(R.Brake);
    const float Elapsed=.34f-FMath::Clamp(B.Strike,0.f,.34f);
    const float Kick=Smooth(Elapsed/.06f)*(1-Smooth((Elapsed-.06f)/.23f));
    const float C=Charging?Smooth(1-B.Wind/FMath::Max(.001f,B.WindMax)):
        Smooth(B.Strike/.34f)*(1-Brake);
    const float Hurt=Smooth(B.Flash/.13f);
    const FVector Point=Charging?B.Lock:Target;
    const FVector ToPlayer=Point-B.Pos;
    if(ToPlayer.SizeSquared2D()>1)
        B.Turn=FMath::FixedTurn(B.Turn,float(ToPlayer.Rotation().Yaw),Dt*(Charging?255.f:172.f));
    const FRotator Heading(0,B.Turn,0);
    B.Actor->SetActorLocationAndRotation(B.At(85),Heading);

    // The eye is a separate gimbal. A small spring-like lag keeps its motion
    // independent of the hull and preserves the real pupil as the hit anchor.
    const FRotator Sight=Heading.UnrotateVector(Point-BodySpace(B,Center)).Rotation();
    const float Inertia=1-FMath::Exp(-Dt*(Charging?13.f:7.f));
    const float Drift=Charging?0.f:1.9f*FMath::Sin(Age*2.6f);
    R.Pitch=FMath::Lerp(R.Pitch,FMath::Clamp(float(Sight.Pitch)+Drift,-18.f,13.f),Inertia);
    R.Yaw=FMath::Lerp(R.Yaw,FMath::Clamp(float(Sight.Yaw)-Drift,-16.f,16.f),Inertia);
    R.Gait=FMath::Fmod(R.Gait+Dt*Speed*.074f/FMath::Max(.1f,B.Scale),2.f*PI);
    float S,A;
    FMath::SinCos(&S,&A,R.Gait);
    const float Cycle=B.Stride*(1-C)*(1-Brake);
    const float Down=3.2f*Cycle*S*A+4.6f*Brake+2*Kick;
    Move(R.Hull,FVector(-3*Kick,0,-Down),-3*Brake+2*Kick,2*Cycle*S,1.6f*Cycle*A);
    Move(B.Core,Center+FVector(-3*Kick,0,0),R.Pitch+5*Kick-7*Brake,R.Yaw,-4*Hurt);
    for(int32 I=0;I<2;++I)
    {
        Leg(B,I,S,A,Cycle,Down);
        const float Side=I?1.f:-1.f;
        const float Ready=R.WindMode==2?0.f:C;
        const float Unfurl=C*(R.WindMode==2?1.f:.47f);
        const float Pitch=-22+22*Ready+FMath::Clamp(R.Pitch,-18.f,4.f)*Ready+9*Kick-9*Brake;
        Move(R.Lance[I],FVector(-15-9*Kick,Side*104,24-Down),Pitch,Side*(3-6*Ready));
        Move(R.Sail[I],FVector(-49,Side*51,58-Down),-7-8*Brake,0,Side*(-7+21*Unfurl+25*Brake+6*Kick));
        Bright(R,I+1,2.4f+Ready*6+2.5f*Kick,Ready>.68f&&R.WindMode==1);
    }
    // The phase wraps only after 100 turns. Each ratio then also lands on
    // an integer turn, avoiding discontinuities in the slower precession.
    const float RPM=(B.Enraged?72.f:44.f)+C*(R.WindMode==2?196.f:117.f);
    R.Rotation=FMath::Fmod(R.Rotation+Dt*RPM*(1-Brake),36000.f);
    const float Q=FMath::DegreesToRadians(R.Rotation);
    const float Gimbal=(1-Brake)*(1-.66f*C);
    Move(R.Dial[0],Center,24*FMath::Sin(Q)*Gimbal,11*FMath::Cos(Q)*Gimbal,-1.91*R.Rotation);
    Move(R.Dial[1],Center,-15*FMath::Cos(Q*.73f)*Gimbal,16*FMath::Sin(Q*.73f)*Gimbal,1.22*R.Rotation+45);
    Move(R.Dial[2],Center,9*FMath::Sin(Q*.82f)*Gimbal,-11*FMath::Cos(Q*.82f)*Gimbal,-.72*R.Rotation);
    Bright(R,0,2.8f+1.5f*C+Brake*4.f+Hurt);
    Bright(R,3,2.4f+C*(R.WindMode==1?5.f:1.5f),R.WindMode==1&&C>.78f);
    Bright(R,4,2.3f+C*(R.WindMode==2?6.f:1.4f),R.WindMode==2&&C>.68f);
    return true;
}

void Release(FHostile& B)
{
    if(B.Type!=Type)return;
    // Leave the actor's geometry in place for the existing wreck animation.
    for(int32 I=0;I<5;++I)Detail::Bright(B.Orrery,I,.45f);
    B.Orrery=FRig{};
    B.Core=nullptr;
    for(auto& Limb:B.Limb)Limb=nullptr;
}
}

