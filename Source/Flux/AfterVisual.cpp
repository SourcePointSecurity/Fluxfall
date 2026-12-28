#include "AfterCombat.h"
#include "AfterimageRig.h"
#include "Field.h"
#include "ShotSweep.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace EchoArt
{
static UProceduralMeshComponent* Make(AField& F,FAfterCombat& S)
{
    auto* M=NewObject<UProceduralMeshComponent>(&F);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetGenerateOverlapEvents(false);
    M->SetCanEverAffectNavigation(false);
    M->SetCastShadow(false);
    M->SetReceivesDecals(false);
    M->SetVisibility(false);
    S.Parts.Add(M);
    return M;
}
struct FMask
{
    FProcMeshSection Shell,Light;
};
// Cache only triangle data. A spawned duplicate needs a maximum of two
// submissions per joint regardless of the number of authored operator colors.
static void Spectral(UProceduralMeshComponent* M,int J,UMaterialInterface* Surface,UMaterialInterface* Glow)
{
    static FMask Library[Afterimage::JointCount];
    auto& Data=Library[J];
    if(Data.Shell.ProcVertexBuffer.IsEmpty()&&Data.Light.ProcVertexBuffer.IsEmpty())
    {
        Carillon::Load(M,Afterimage::Mesh(Crew::Echo,J));
        for(int I=0;I<M->GetNumSections();++I)
        {
            const auto* Mesh=M->GetProcMeshSection(I);
            auto* Mat=Cast<UMaterialInstanceDynamic>(M->GetMaterial(I));
            if(!Mesh||!Mat)continue;
            const FLinearColor C=Mat->K2_GetVectorParameterValue(TEXT("Color"));
            const bool Luminous=FMath::Max3(C.R,C.G,C.B)>1.35f;
            // M_Galleria reads vertex RGB as linear and A as emission.
            // Preserve the authored light/dark value separation on the suit.
            const float Value=FMath::Clamp(.26f*C.R+.62f*C.G+.12f*C.B,.0f,1.f);
            auto& Section=Luminous?Data.Light:Data.Shell;
            const int32 Offset=Section.ProcVertexBuffer.Num();
            for(auto V:Mesh->ProcVertexBuffer)
            {
                const float Edge=Value*Value;
                V.Color=FLinearColor(.009f+.236f*Edge,.037f+.51f*Value,
                    .079f+.705f*Value,.018f+.071f*Value).ToFColor(false);
                Section.ProcVertexBuffer.Add(V);
                Section.SectionLocalBox+=V.Position;
            }
            for(auto Index:Mesh->ProcIndexBuffer)Section.ProcIndexBuffer.Add(Index+Offset);
            M->SetMaterial(I,nullptr);
        }
        M->ClearAllMeshSections();
    }
    int K=0;
    if(!Data.Shell.ProcVertexBuffer.IsEmpty())
    {
        M->SetProcMeshSection(K,Data.Shell);
        M->SetMaterial(K++,Surface);
    }
    if(!Data.Light.ProcVertexBuffer.IsEmpty())
    {
        M->SetProcMeshSection(K,Data.Light);
        M->SetMaterial(K,Glow);
    }
    M->RegisterComponent();
}
// Alternating curved sections make the spin legible in silhouette. This is
// one unlit, noncolliding section attached to the original 14 cm blade.
// The two thin inner arcs preserve the outline even edge-on to the player.
static UMaterialInstanceDynamic* AddRim(UProceduralMeshComponent* M)
{
    auto* Template=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
    if(!M||!Template)return nullptr;
    auto* Tint=UMaterialInstanceDynamic::Create(Template,M);
    if(!Tint)return nullptr;
    TArray<FVector> Vertices;
    TArray<int32> Faces;
    for(int Arc=0;Arc<5;++Arc)
    {
        const bool Outer=Arc<3;
        const double Start=Outer?2.*UE_DOUBLE_PI*Arc/3.:(Arc-3)*UE_DOUBLE_PI;
        const int32 Offset=Vertices.Num();
        for(int Step=0;Step<=16;++Step)
        {
            const double T=Step/16.;
            const double Angle=Start+(Outer?1.57:2.04)*T;
            const double R=Outer?16.4+.74*T:12.7;
            const double Z=(Outer?1.4:-1.7)+FMath::Sin(Angle*3.+.4)*1.37;
            const double Width=Outer?.17+1.65*T:.22+.64*(1.-T);
            const FVector D(FMath::Cos(Angle),FMath::Sin(Angle),0.);
            Vertices.Add(D*R+FVector(0,0,Z));
            Vertices.Add(D*(R+Width)+FVector(0,0,Z+.44*Width));
            if(!Step)continue;
            const int K=Offset+2*(Step-1);
            Faces.Append({K,K+1,K+2, K+1,K+3,K+2,
                         K+2,K+1,K, K+2,K+3,K+1});
        }
    }
    const int32 Index=M->GetNumSections();
    M->CreateMeshSection(Index,Vertices,Faces,{},{},{},{},false);
    M->SetMaterial(Index,Tint);
    return Tint;
}
static UProceduralMeshComponent* Part(AField& F,FAfterCombat& S,const TCHAR* Mesh)
{
    auto* M=Make(F,S);
    if(auto* Mid=Carillon::Load(M,Mesh))Mid->SetVectorParameterValue(TEXT("Color"),FLinearColor(.22f,2.45f,1.4f));
    M->RegisterComponent();
    return M;
}
}

void FAfterCombat::Assemble(AField& F)
{
    using namespace EchoArt;
    if(Kit.Hero==Crew::Echo)
    {
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"));
        auto* Beacon=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
        auto* Lit=Beacon?UMaterialInstanceDynamic::Create(Beacon,&F):nullptr;
        if(Lit) Lit->SetVectorParameterValue(TEXT("Color"),FLinearColor(.1f,2.3f,1.8f));
        Glow=Lit;
        for(int I=0;I<Afterimage::JointCount;++I)
        {
            auto* M=Make(F,*this);
            if(Base&&Lit)Spectral(M,I,Base,Lit);
            else {Carillon::Load(M,Afterimage::Mesh(Crew::Echo,I));M->RegisterComponent();}
        }
        Dial=Part(F,*this,TEXT("echo_dial"));
    }
    else
    {
        Saw=Part(F,*this,TEXT("ferris_saw"));
        Glow=AddRim(Saw.Get());
        Dial=Part(F,*this,TEXT("ferris_orb"));
    }
}

void FAfterCombat::Show(AField& F,const FFrame& Frame,float Dt)
{
    using namespace Afterimage;
    FTransform Pace[JointCount],Gesture[JointCount],Idle[JointCount];
    const float Speed=FMath::Clamp(Frame.Speed/405.f,0.f,1.f);
    const float Scale=EchoRules::Memory/Kit.Duration;
    float Travel=FMath::FindDeltaAngleDegrees(Heading,Frame.FootYaw);
    const bool Reverse=FMath::Abs(Travel)>113.f;
    if(Reverse)Travel+=Travel>0?-180.f:180.f;
    Twist=FMath::FInterpTo(Twist,FMath::Clamp(Travel,-71.f,71.f)*Speed,Dt,16.f);
    const float Step=Dt*Scale*FMath::Clamp(Frame.Speed/447.f,0.f,1.8f);
    Stride=FMath::Fmod(Stride+.68f+(Reverse?-Step:Step),.68f);
    Tempo=FMath::FInterpTo(Tempo,Speed,Dt,12.f);
    float Offset=2.f;
    for(const auto& Event:Events)if(FMath::Abs(Time-Event.When)<FMath::Abs(Offset))Offset=Time-Event.When;
    const float Raise=1.f-FMath::SmoothStep(.055f,.235f,FMath::Abs(Offset));
    Pose(Crew::Echo,EMove::Run,Stride,Pace);
    Pose(Crew::Echo,EMove::Cast,.48f+FMath::Clamp(Offset,-.45f,.46f),Gesture);
    Pose(Crew::Echo,EMove::Cast,.025f,Idle);
    const FQuat Yaw=FRotator(0,Heading,0).Quaternion();
    const FTransform Root(Yaw,At),Legs(FRotator(0,Heading+Twist,0).Quaternion(),At);
    const FVector Eye=F.Eye->GetComponentLocation();
    const bool Visible=FVector::DistSquared(At+FVector(0,0,106),Eye)>132.*132.;
    for(int J=0;J<JointCount;++J)
    {
        FTransform Local,Walk;
        Walk.Blend(Idle[J],Pace[J],Tempo);
        Local.Blend(Walk,Gesture[J],J>=Waist?0.f:Raise);
        const auto World=Local*(J>=Waist?Legs:Root);
        if(J==Device)Emitter=World.GetLocation()+Yaw.GetAxisX()*11.;
        if(auto* M=Parts[J].Get())
        {
            M->SetWorldTransform(World);
            M->SetVisibility(Visible);
        }
    }
    if(auto* M=Dial.Get())
    {
        const FVector P=At+FVector(0,0,222.+FMath::Sin(Time*8.)*5.);
        auto R=(Eye-P).Rotation();
        R.Roll=-Time*93.;
        M->SetWorldLocationAndRotation(P,R);
        M->SetVisibility(Visible);
    }
    if(auto* M=Glow.Get())
        M->SetVectorParameterValue(TEXT("Color"),FLinearColor(.025f,1.08f,1.35f)*(.76f+.23f*FMath::Sin(Time*14.f)+Raise*.71f));
    if(Visible&&F.Sparks.Num()<233&&FMath::FloorToInt((Time-Dt)*18)!=FMath::FloorToInt(Time*18))
    {
        const FVector U=FVector::UpVector;
        const FVector Axis=FVector(37,0,0).RotateAngleAxis(Time*279.,U);
        const FVector Start=At+Axis+U*(16.+FMath::Fmod(Time*171.,143.));
        F.Particle(Start,U*83.,FVector(11,2,2),.174f,true);
        if(Tempo>.3f)F.TraceLight(At+U*6.+Axis*.32,At+U*12.+Axis*.32-Yaw.GetAxisX()*41.,1,1.72f,.16f);
    }
}

void FAfterCombat::Paint(AField& F,FVector Previous,float Dt)
{
    const FVector Eye=F.Eye->GetComponentLocation();
    const double Range=FVector::Dist(At,Eye);
    const bool Returning=State==EState::Return;
    const double Size=FMath::Clamp(Range/191.,.52,1.)*(1.+.18*FMath::SmoothStep(500.,1550.,Range));
    if(auto* Ring=Glow.Get())
        Ring->SetVectorParameterValue(TEXT("Color"),Returning?FLinearColor(.06f,3.2f,1.75f):FLinearColor(4.1f,1.16f,.045f));
    Spin=FMath::Fmod(Spin+Dt*(Returning?-1460.f:1170.f),360.f);
    if(auto* M=Saw.Get())
    {
        const FRotator Blade(38.+11.*FMath::Cos(Time*12.),(At-Eye).Rotation().Yaw,23.*FMath::Sin(Time*9.));
        M->SetWorldScale3D(FVector(Size));
        M->SetWorldLocationAndRotation(At,Blade.Quaternion()*FRotator(0,Spin,0).Quaternion());
        M->SetVisibility(Range>47.);
    }
    if(auto* M=Dial.Get())
    {
        M->SetWorldScale3D(FVector(Size*.71));
        M->SetWorldLocationAndRotation(At,FRotator(Spin*.44,-Spin*.31,0));
        M->SetVisibility(Range>47.);
    }
    if(FVector::DistSquared(Previous,At)>36.&&Nightglass::Projectile::Reach(F,Previous,At))
    {
        // Near the hand, keep the wake narrow enough to see the blade.
        // The further trace fades behind it in two separate ribbons.
        const float Bend=float(FMath::SmoothStep(105.,660.,FMath::Min(Range,FVector::Dist(Previous,Eye))));
        F.TraceLight(Previous,At,Returning?4:0,.39f+3.73f*Bend,.076f+.044f*Bend);
        const FVector N=FVector(9.*Size,0,0).RotateAngleAxis(Spin*.32,FVector::UpVector);
        F.TraceLight(Previous-N,At+N,1,.23f+1.43f*Bend,.084f);
        if(Range>310.)F.TraceLight(Previous+N*1.5,At-N,Returning?1:0,.64f+.83f*Bend,.103f);
    }
    if(State==EState::Turn&&F.Sparks.Num()<256)
    {
        const FVector Arm=FVector(22,0,0).RotateAngleAxis(Spin,FVector::UpVector);
        F.TraceLight(At+Arm,At+Arm*1.92,0,1.29f,.082f);
    }
}
FString FAfterCombat::Status()const
{
    if(State==EState::Replay)
        return FString::Printf(TEXT("BACKTRACE   %d / %d   %.1fs"),Hits,Events.Num(),FMath::Max(0.f,Kit.Duration-Time));
    if(State==EState::Return)return Rewinding?TEXT("SAW   /   RETRACING"):TEXT("SAW   /   KEEP RETURN CLEAR");
    if(Active())return FString::Printf(TEXT("LODESTONE   %d / %d"),Hits,Kit.Targets);
    return {};
}
void FAfterCombat::Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const
{
    if(F.Menu||F.Dead||F.Clear)return;
    const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    const FVector Eye=F.Eye->GetComponentLocation();
    if(!Active())
    {
        if(!Guide.IsValid()||F.Aim<.51f||F.HeroCD>0||F.P->Hero!=Crew::Ferris)return;
        const FVector Q=HUD.Project(Aim);
        if(Q.X<24*U||Q.X>Canvas.SizeX-24*U||Q.Y<102*U||Q.Y>Canvas.SizeY-125*U)return;
        const FLinearColor Jade(.37f,1,.79f,.87f);
        for(float Side:{-1.f,1.f})
        {
            const float X=float(Q.X)+Side*20*U;
            HUD.DrawLine(X,Q.Y-5*U,X,Q.Y+5*U,Jade,1.6f*U);
            HUD.DrawLine(X,Q.Y+5*U,X-Side*5*U,Q.Y+10*U,Jade,1.6f*U);
        }
        return;
    }
    const bool Copy=State==EState::Replay;
    const auto P=Copy?At+FVector(0,0,220):At;
    if(((P-Eye)|F.Eye->GetForwardVector())<=0||FVector::DistSquared(P,Eye)<175.*175.)return;
    const FVector Q=HUD.Project(P);
    if(Q.X<30*U||Q.X>Canvas.SizeX-30*U||Q.Y<92*U||Q.Y>Canvas.SizeY-120*U)return;
    // Keep the ally/return marker off the reticle. It indicates our own
    // summon only and never exposes occluded enemy coordinates.
    if(FMath::Abs(Q.X-Canvas.SizeX*.5)<27*U&&FMath::Abs(Q.Y-Canvas.SizeY*.5)<27*U)return;
    const FLinearColor Color=Copy?FLinearColor(.24f,1,.92f):State==EState::Return?FLinearColor(.58f,1,.76f):FLinearColor(1,.64f,.31f);
    for(float Sign:{-1.f,1.f})
    {
        const float Start=Copy?-19.f:0.f;
        HUD.DrawLine(Q.X,Q.Y+(Start+6)*U,Q.X+Sign*8*U,Q.Y+Start*U,Color,2*U);
    }
}
