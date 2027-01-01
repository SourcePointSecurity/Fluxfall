#include "Weatherline.h"
#include "WeatherlinePrivate.h"
#include "Breakshore.h"
#include "Field.h"
#include "AudioFX.h"
#include "Fathom.h"
#include "Whitecap.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "Math/RotationMatrix.h"
#include "Misc/CommandLine.h"
#include "ProceduralMeshComponent.h"

namespace Weatherline
{
inline V Point(const FVector& P){return {P.X,P.Y,P.Z};}
inline FVector Vector(V P){return FVector(P.X,P.Y,P.Z);}
struct FDeck
{
    UWorld& World;
    FCollisionQueryParams Params;
    int32& Used;
    static constexpr int32 Budget=19;
    FDeck(AField& F,int32& Calls):
        World(*F.GetWorld()),Params(SCENE_QUERY_STAT(WeatherlinePlant),false,&F),Used(Calls){}
    bool Ray(V P,double Above,double Below,FProbe& Hit)const
    {
        if(Used>=Budget)return false;
        ++Used;
        FHitResult H;
        if(!World.LineTraceSingleByChannel(H,Vector(P+Up*Above),Vector(P-Up*Below),
            ECC_Visibility,Params)||H.bStartPenetrating||H.ImpactNormal.Z<.72f)return false;
        auto* C=H.GetComponent();
        if(!C)return false;
        static const FName Wet(TEXT("TraceWet")),Snow(TEXT("TraceRime")),Rain(TEXT("TraceRain")),
            Kiln(TEXT("TraceCinder")),Deck(TEXT("TraceDry")),Metal(TEXT("TraceMetal"));
        if(C->ComponentHasTag(Wet))Hit.Bed=EBed::Wet;
        else if(C->ComponentHasTag(Snow))Hit.Bed=EBed::Snow;
        else if(C->ComponentHasTag(Rain))Hit.Bed=EBed::Wet;
        else if(C->ComponentHasTag(Kiln))Hit.Bed=EBed::Kiln;
        else if(C->ComponentHasTag(Deck))Hit.Bed=EBed::Dry;
        else return false; // pickup, hostile, moving bridge, screen or unknown blocker
        // The existing weather roof grid is read only at the central
        // heel. Intrinsically wet quays stay wet even inside sea caves.
        if(Above>5.&&(Hit.Bed==EBed::Snow||C->ComponentHasTag(Rain))&&
            FluxIceRoof(&World,H.ImpactPoint+FVector(0,0,30)))Hit.Bed=EBed::Dry;
        Hit.Metal=C->ComponentHasTag(Metal);
        Hit.At=Point(H.ImpactPoint);Hit.Normal=Point(H.ImpactNormal);
        return true;
    }
    bool Center(V P,FProbe& Hit)const{return Ray(P,14.,28.,Hit);}
    bool Edge(V P,FProbe& Hit)const{return Ray(P,3.,3.,Hit);}
    bool Empty(const FStamp& S,double W,double L,double Height)const
    {
        if(Used>=Budget)return false;
        ++Used;
        // Reject a low wall or narrow ledge even between corner witnesses.
        // The footprint sits just over the supporting plane, never in it.
        auto Orient=FRotationMatrix::MakeFromXZ(Vector(S.Along),Vector(S.N)).ToQuat();
        return !World.OverlapBlockingTestByChannel(Vector(S.Local(0,0,1.+Height*.5)),Orient,
            ECC_Visibility,FCollisionShape::MakeBox(FVector(L,W,Height*.5)),Params);
    }
};
}

void FTraceCanvas::Stop()
{
    if(auto* C=Mesh.Get())C->DestroyComponent();
    Mesh.Reset();
}
void FTraceCanvas::Hide()
{
    if(Visible)if(auto* C=Mesh.Get())C->SetVisibility(false);
    Visible=false;
}
bool FTraceCanvas::Prepare(AField& F)
{
    if(Mesh.IsValid())return true;
    if(Failed)return false;
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Trace.M_Trace"),nullptr,LOAD_NoWarn);
    if(!Mat){Failed=true;return false;}
    auto* C=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
    C->SetAbsolute(true,true,true);
    C->SetMobility(EComponentMobility::Movable);
    C->SetCanEverAffectNavigation(false);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetGenerateOverlapEvents(false);
    C->SetCastShadow(false);
    C->SetReceivesDecals(false);
    C->SetComponentTickEnabled(false);
    C->SetMaterial(0,Mat);
    C->RegisterComponent();
    C->SetWorldTransform(FTransform::Identity);
    Mesh=C;
    return true;
}
void FTraceCanvas::Quad(const FFace& Card)
{
    using namespace Weatherline;
    const int32 K=4*Current++;
    auto* Corner=&Points[K];
    Corner[0]=Vector(Card.Mid-Card.U-Card.W);
    Corner[1]=Vector(Card.Mid+Card.U-Card.W);
    Corner[2]=Vector(Card.Mid+Card.U+Card.W);
    Corner[3]=Vector(Card.Mid-Card.U+Card.W);
    const auto Flow=FVector2D(double(Card.Kind),Card.Age);
    const auto Ink=FLinearColor(float(Card.Tint.R),float(Card.Tint.G),float(Card.Tint.B),
        float(Card.Alpha)).ToFColor(false);
    for(int J=0;J<4;++J){Life[K+J]=Flow;Color[K+J]=Ink;}
#if !UE_BUILD_SHIPPING
    ++Shape[int(Card.Kind)];
#endif
}
void FTraceCanvas::Draw(AField& F)
{
    using namespace Weatherline;
    if(!Stream.Active(F.Age)||Failed){Hide();return;}
    constexpr int32 Limit=Batch*4;
    if(Points.IsEmpty())
    {
        Points.SetNumUninitialized(Limit);Life.SetNumZeroed(Limit);Color.SetNumZeroed(Limit);
        UV.Reserve(Limit);Triangles.Reserve(6*Batch);
        for(int32 K=0;K<Limit;K+=4)
        {
            UV.Append({FVector2D(0.,0.),FVector2D(1.,0.),FVector2D(1.,1.),FVector2D(0.,1.)});
            Triangles.Append({K,K+1,K+2,K,K+2,K+3});
        }
    }
    FView Shot;
    Shot.Time=F.Age;Shot.Quiet=Quiet;
    Shot.Flash=Sat(F.OutputCab.Applied.Flash*.01);
    Shot.Eye=Point(F.Eye->GetComponentLocation());
    Shot.Right=Point(F.Eye->GetRightVector());
    Current=0;
    Stream.Paint(Shot,[&](const FFace& Card){Quad(Card);});
    if(!Current){Hide();return;}
    const bool First=!Mesh.IsValid();
    if(!Prepare(F))return;
    for(int32 K=4*Current;K<Limit;++K)
    {
        Points[K]=Points[0];
        Color[K].A=0;
    }
    auto* M=Mesh.Get();
    if(First)M->CreateMeshSection(0,Points,Triangles,{},UV,Life,{}, {},Color,{},false);
    else M->UpdateMeshSection(0,Points,{},UV,Life,{}, {},Color,{});
    if(!Visible){M->SetVisibility(true);Visible=true;}
#if !UE_BUILD_SHIPPING
    Maximum=FMath::Max(Maximum,Current);
#endif
}


void FTraceCanvas::Audio(AField& F,const FMark& S)
{
    using namespace Weatherline;
    if(S.Quiet||!F.OutputCab.Applied.Master||!F.OutputCab.Applied.Effects)return;
    const auto At=Vector(S.Base);
    const double Now=F.Age;
    const int ToneId=int(S.Bed)-1;
    if(S.Pet)
    {
        // Keep lighter footfalls below gun, hero and danger cues.
        if(Now-LastPet<.41||Now-LastStep<.085||Now-LastSlide<.34||
            (At-F.GetActorLocation()).SizeSquared()>620.*620.)return;
        LastPet=Now;
        const int Id=S.Pet==1?868:Weatherline::Tripod(S.Pet)?870:869;
        FluxWorldSound(F.GetWorld(),Id,At,S.Pet==1?.15f:.115f,920);
        return;
    }
    int Cue=-1;
    float Gain=.0f;
    if(S.Landing())
    {
        Cue=ToneId>=0?862+ToneId:872;
        Gain=ToneId>=0?.26f:.12f;
        LastStep=Now;
    }
    else if(S.Skid())
    {
        if(Now-LastSlide<.66)return;
        LastSlide=Now;
        if(ToneId>=0){Cue=865+ToneId;Gain=.19f;}
    }
    else if(Now-LastStep>=.177&&Now-LastSlide>.35)
    {
        LastStep=Now;
        Right=!Right;
        // A single voice per actual heel contact. The new takes alternate with
        // the existing wet, frost and kiln cues and cover dry ground too.
        if(ToneId>=0&&Right){Cue=856+ToneId*2+int(S.Side>0);Gain=.165f;}
        else{
            Cue=S.Bed==EBed::Snow?FluxAcoustic::Snow:S.Bed==EBed::Wet?FluxAcoustic::Water:
                S.Metal||S.Base.Z>25?FluxAcoustic::Deck:FluxAcoustic::Hard;
            Gain=F.Aim>.5f?.115f:S.Force>.75?.235f:.17f;
        }
    }
    if(Cue<0)return;
    FluxWorldSound(F.GetWorld(),Cue,At,Gain*float(.7+.3*S.Force),1150);
    if(!Quiet&&ToneId>=0&&S.Radius>0&&Now-LastAccent>1.6&&
        (S.Landing()||S.Skid())&&(ToneId!=2||(S.Metal&&F.OutputCab.Applied.Flash>25)))
    {
        LastAccent=Now;
        FluxWorldSound(F.GetWorld(),871+ToneId,At,.085f,810);
    }
}

namespace Weatherline
{
static void Transfer(FTraceCanvas& Surface,AField& F,FStamp& S)
{
    if(const auto* Coast=Breakshore::Find(F.GetWorld());Coast&&Coast->Ocean)
    {
        auto& Sole=S.Pet?Surface.Paws:Surface.Boots;
        Sole.Contact(S,Coast->Soaked(Vector(S.Base)));
    }
}
}

void FTraceCanvas::Play(AField& F,const GroundPet::FHeels& Pet)
{
    using namespace Weatherline;
    if(Age==F.Age)return;
    if(Age>F.Age)
    {
        Step.Sleep();Stream={};Boots={};Paws={};
        LastStep=LastPet=LastSlide=LastAccent=-1;
    }
    Age=F.Age;
#if !UE_BUILD_SHIPPING
    const auto Started=FPlatformTime::Seconds();
#endif
    Quiet=Limited||F.Tune[6]<.5f;
    Queries=0;
    FDeck Scene(F,Queries);
    auto Plant=[&](const FRequest& R)
    {
        if(R.Pet&&Queries>FDeck::Budget-6)return;
        FStamp S;
        if(!Contact(R,F.Age,S,Scene))
        {
#if !UE_BUILD_SHIPPING
            ++Reject;
#endif
            return;
        }
        Transfer(*this,F,S);
        Stream.Push(S);
        Audio(F,S);
#if !UE_BUILD_SHIPPING
        ++Stamps;++Beds[int(S.Bed)];++Actions[int(S.Event)];
        if(ensureMsgf(S.Pet>=0&&S.Pet<int(UE_ARRAY_COUNT(Prints)),TEXT("Invalid footprint owner %d"),S.Pet))
            ++Prints[S.Pet];
        if(S.N.Z<.992)
        {
            ++Climb;
            if(!S.Pet){UpHill+=S.Along.Z>.10;DownHill+=S.Along.Z< -.10;}
        }
        if(S.Landing()&&!S.Quiet)Touchdown=Vector(S.Base);
        if(S.Skid()&&Actions[int(EContact::Skate)]<=2)Trail=Vector(S.Base);
        HighestTilt=FMath::Max(HighestTilt,1.-S.N.Z);
        const double Error=std::abs(R.Foot.Z-S.Base.Z);
        if(S.Pet){WorstHeel=FMath::Max(WorstHeel,Error);Heel=Vector(S.Base);}
        else PlayerGap=FMath::Max(PlayerGap,Error);
        if(Quiet)++Reduced;
#endif
    };
    const FVector Feet=F.GetActorLocation()-FVector::UpVector*F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const auto* Move=F.GetCharacterMovement();
    Step.Advance({Point(Feet),Heading(F.GetControlRotation().Yaw),F.Age,F.GetVelocity().Z,
        Move->IsMovingOnGround(),F.Slide>0},Plant);
    if(Pet.Id!=Paws.Owner)Paws={};
    Step.Paws(Pet,F.Age,Plant);
    Draw(F);
#if !UE_BUILD_SHIPPING
    Samples+=Queries;
    Peak=FMath::Max(Peak,Queries);
    ++Frames;
    WorkUS+=(FPlatformTime::Seconds()-Started)*1.e6;
#endif
}
void FWeatherline::Reset()
{
    Heels={};
    if(Canvas){Canvas->Stop();Canvas.Reset();}
}
void FWeatherline::Tick(AField& F)
{
    static const bool Disabled=FParse::Param(FCommandLine::Get(),TEXT("NoWeatherline"));
    if(Disabled||!F.Ready||!F.P||!F.GetWorld()||!F.Eye||F.Dead||F.Clear||F.HP<=0||F.Story||
       F.Practice||F.Proof.Active)
    {
        if(Canvas)Reset();
        Heels.Id=Heels.Mask=0;
        return;
    }
    if(F.Menu||F.PetDesk.Active||F.Deck.Visible||F.Showcase||F.HeroPage||F.Wait>0||F.AirGate.Open)
    {
        if(Canvas){Canvas->Hide();Canvas->Step.Sleep();Canvas->Boots={};Canvas->Paws={};}
        Heels.Id=Heels.Mask=0;
        return;
    }
    if(!Canvas)
    {
        Canvas=MakeShared<FTraceCanvas>();
        Canvas->Limited=FluxAir::Mode()!=2;
    }
    Canvas->Play(F,Heels);
    Heels.Id=Heels.Mask=0;
}

#if !UE_BUILD_SHIPPING
#include "SaltprintTrial.inl"
#endif
