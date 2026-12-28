#include "ArcShow.h"
#include "ArcShowMotion.h"
#include "ArcCombat.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace FathomView
{
// Preserve legacy indices including every world mark, then pack four palm pairs.
static constexpr int32 First(int32 School){return School<4?School*4:16+2*(School-4);}
static constexpr int32 Owner(int32 Index){return Index<16?Index/4:4+(Index-16)/2;}
static_assert(First(7)+2==FArcShow::Capacity && Owner(23)==7);
static bool Enabled()
{
    static const bool On=!FParse::Param(FCommandLine::Get(),TEXT("NoArcShow"));
    return On;
}
static const TCHAR* File(int32 Index)
{
    static const TCHAR* const Keys[]={
        TEXT("fathom_volt_heart"),TEXT("fathom_volt_orbit"),TEXT("fathom_volt_crest"),TEXT("fathom_volt_wake"),
        TEXT("fathom_pyre_heart"),TEXT("fathom_pyre_orbit"),TEXT("fathom_pyre_crest"),TEXT("fathom_pyre_wake"),
        TEXT("fathom_rime_heart"),TEXT("fathom_rime_orbit"),TEXT("fathom_rime_crest"),TEXT("fathom_rime_wake"),
        TEXT("fathom_pack_heart"),TEXT("fathom_pack_orbit"),TEXT("fathom_pack_crest"),TEXT("fathom_pack_wake"),
        TEXT("crown_tide_heart"),TEXT("crown_tide_orbit"),TEXT("crown_moon_heart"),TEXT("crown_moon_orbit"),
        TEXT("garden_seed_heart"),TEXT("garden_seed_orbit"),TEXT("garden_sun_heart"),TEXT("garden_sun_orbit")};
    static_assert(UE_ARRAY_COUNT(Keys)==FArcShow::Capacity);
    return Keys[Index];
}
static FLinearColor Tint(int32 School)
{
    static const FLinearColor Signal[]={
        {.136f,.431f,1.f},{1.f,.165f,.019f},{.09f,.89f,1.f},{.107f,1.f,.49f},
        {.091f,.922f,.855f},{.521f,.402f,1.f},{.54f,1.f,.14f},{1.f,.56f,.12f}};
    static_assert(UE_ARRAY_COUNT(Signal)==FArcCombat::Schools);
    return Signal[School];
}
}

void FArcShow::Hide(int32 Index)
{
    auto& Slot=Parts[Index];
    if(Slot.Active)
    {
        Slot.Active=false;
        if(auto* M=Slot.Mesh.Get())M->SetVisibility(false);
    }
}
void FArcShow::Place(AField& Field,int32 Index,const FTransform& Pose,float Brightness)
{
    auto& Slot=Parts[Index];
    if(Slot.Failed||Suspended)return;
    auto* M=Slot.Mesh.Get();
    const bool Local=Index>=16||(Index%4)<2;
    if(!M)
    {
        M=NewObject<UProceduralMeshComponent>(&Field);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCanEverAffectNavigation(false);
        M->SetGenerateOverlapEvents(false);
        M->SetCastShadow(false);
        M->SetVisibility(false);
        if(Local)M->SetupAttachment(Field.Eye);
        Slot.Glow.Reset();
        if(Index>=16)Slot.Glow=Carillon::Load(M,FathomView::File(Index));
        else FluxLoadMesh(M,FString(FathomView::File(Index)));
        if(M->GetNumSections()<=0)
        {
            UE_LOG(LogTemp,Warning,TEXT("Fathom missing mesh %s"),FathomView::File(Index));
            M->DestroyComponent();
            Slot.Failed=true;
            return;
        }
        for(int32 I=0;!Slot.Glow.IsValid()&&I<M->GetNumSections();++I)
        {
            auto* Mat=::Cast<UMaterialInstanceDynamic>(M->GetMaterial(I));
            if(!Mat)continue;
            const auto C=Mat->K2_GetVectorParameterValue(TEXT("Color"));
            if(FMath::Max3(C.R,C.G,C.B)>2)
            {
                Slot.Glow=Mat;
                break;
            }
        }
        Slot.Power=INDEX_NONE;
        M->RegisterComponent();
        Slot.Mesh=M;
        Slot.Active=false;
        ++Created;
    }
    if(Local)M->SetRelativeTransform(Pose);
    else M->SetWorldTransform(Pose);
    const int32 Level=FMath::RoundToInt(8*Brightness*FluxOutput::Signal(Field.OutputCab.Applied.Flash));
    if(Slot.Power!=Level)
    {
        Slot.Power=Level;
        if(auto* Signal=Slot.Glow.Get())
            Signal->SetVectorParameterValue(TEXT("Color"),FathomView::Tint(FathomView::Owner(Index))*(Level*.125f));
    }
    if(!Slot.Active){M->SetVisibility(true);Slot.Active=true;}
}
void FArcShow::Begin(int32 School,bool Focused)
{
    if(!FathomView::Enabled()||School<0||School>=FArcCombat::Schools)return;
    if(Palm!=INDEX_NONE&&Palm!=School){Hide(FathomView::First(Palm));Hide(FathomView::First(Palm)+1);}
    Palm=School;
    Elapsed=0;
    Charged=Focused;
}
void FArcShow::Cue(int32 Channel,int32 Mode,FVector Point,FVector Normal,float Duration,float Strength,bool Focus)
{
    if(!FathomView::Enabled()||Duration<=0||Normal.ContainsNaN()||Point.ContainsNaN())return;
    auto& Mark=Marks[Channel];
    const bool Sticky=Mode==FathomMotion::Snare||Mode==FathomMotion::Storm;
    if(Mark.Mode!=Mode||!Sticky||Mark.Remaining<=0||Duration>Mark.Remaining+.14f)
        Mark.Age=0;
    Mark.Mode=Mode;
    Mark.Point=Point;
    Mark.Normal=Normal.IsNearlyZero()?FVector::UpVector:Normal.GetSafeNormal();
    Mark.Remaining=Duration;
    Mark.Focus=Focus;
    Mark.Strength=Strength;
    Mark.Fresh=true;
}
void FArcShow::Contact(int32 School,FVector Point,FVector Normal,bool Focused)
{
    if(School!=0&&School!=1)return;
    const auto Mode=School==0?FathomMotion::Flash:FathomMotion::Burst;
    for(int32 K=0;K<2;++K)
        Cue(School*2+K,Mode,Point,Normal,FathomMotion::Duration(Mode),1.f,Focused);
}
void FArcShow::Storm(FVector Point,float Radius,float Remaining,bool Focused)
{
    for(int32 K=4;K<6;++K)
        Cue(K,FathomMotion::Storm,Point,FVector::UpVector,Remaining,FMath::Clamp(Radius/780.f,.62f,1.33f),Focused);
}
void FArcShow::Snare(FVector Point,FVector Normal,float Remaining)
{
    Cue(3,FathomMotion::Snare,Point,Normal,Remaining,1,true);
}
void FArcShow::Summon(FVector Point,bool Focused)
{
    Cue(6,FathomMotion::Summon,Point,FVector::UpVector,FathomMotion::Duration(FathomMotion::Summon),1,Focused);
}
void FArcShow::Claw(FVector Point,FVector Normal,bool Focused)
{
    if(Marks[7].Remaining>0&&Marks[7].Age<.075f)return;
    Cue(7,FathomMotion::Claw,Point,Normal,FathomMotion::Duration(FathomMotion::Claw),1,Focused);
}
void FArcShow::Tick(AField& Field,float Dt)
{
    if(!FathomView::Enabled()||Suspended||Dt<=0||!Field.Eye)return;
    const float Fov=Field.Eye->FieldOfView;
    if(Palm!=INDEX_NONE)
    {
        Elapsed+=Dt;
        if(Field.Cast<=0||Field.Swap>0||Field.Reload>0||Elapsed>=.38f)
        {
            Hide(FathomView::First(Palm));Hide(FathomView::First(Palm)+1);
            Palm=INDEX_NONE;
        }
        else for(int32 K=0;K<2;++K)
        {
            const int32 Index=FathomView::First(Palm)+K;
            const auto P=FathomMotion::Palm(Palm,K!=0,Elapsed,Fov,Charged);
            if(P.Size<=0||!Field.Weapon||!Field.Weapon->IsVisible()){Hide(Index);continue;}
            Place(Field,Index,FTransform(FRotator(P.Pitch,P.Yaw,P.Roll),
                FVector(P.X,P.Y,P.Z),FVector(P.Size)),P.Light);
        }
    }

    const FVector Camera=Field.Eye->GetComponentLocation();
    const FVector Ahead=Field.Eye->GetForwardVector();
    const double PixelLimit=.21*FMath::Tan(FMath::DegreesToRadians(.5*double(Fov)));
    for(int32 Channel=0;Channel<8;++Channel)
    {
        auto& Mark=Marks[Channel];
        if(Mark.Mode==INDEX_NONE)continue;
        const auto Mode=static_cast<FathomMotion::EEvent>(Mark.Mode);
        const bool Sticky=Mode==FathomMotion::Snare||Mode==FathomMotion::Storm;
        const int32 Index=(Channel/2)*4+2+(Channel&1);
        Mark.Age+=Dt;
        if(!Sticky)Mark.Remaining-=Dt;
        if(Mark.Remaining<=0||(Sticky&&!Mark.Fresh))
        {
            Hide(Index);
            Mark=FStamp{};
            continue;
        }
        Mark.Fresh=false;
        const FVector Offset=Mark.Point-Camera;
        const double Forward=FVector::DotProduct(Offset,Ahead);
        const double D2=Offset.SizeSquared();
        // Extra world geometry is decorative. Never put it in the camera
        // near plane or obscure a close threat with a full-sized impact.
        if(D2<145.*145.||D2>6800.*6800.||Forward<-96.)
        {
            Hide(Index);
            continue;
        }
        const auto P=FathomMotion::World(Mode,(Channel&1)!=0,Mark.Age,Mark.Remaining,Mark.Strength,Mark.Focus);
        if(P.Size<=0){Hide(Index);continue;}
        const double Limit=FMath::Min(1.,PixelLimit*FMath::Sqrt(D2)/(100.*FMath::Max(P.Size,P.Height)));
        const FQuat Axis=FRotationMatrix::MakeFromZ(Mark.Normal).ToQuat();
        const FQuat Turn=Axis*FRotator(P.Pitch,P.Yaw,P.Roll).Quaternion();
        Place(Field,Index,FTransform(Turn,Mark.Point+Mark.Normal*(P.Z*Limit),
            FVector(P.Size*Limit,P.Size*Limit,P.Height*Limit)),P.Light);
    }
}
void FArcShow::Suspend(bool Pause)
{
    if(Suspended==Pause)return;
    Suspended=Pause;
    if(Pause)for(int32 I=0;I<Capacity;++I)Hide(I);
}
void FArcShow::Reset()
{
    for(auto& Slot:Parts)if(auto* M=Slot.Mesh.Get())M->DestroyComponent();
    *this=FArcShow{};
}
int32 FArcShow::Allocated() const
{
    int32 Count=0;for(const auto& Slot:Parts)Count+=Slot.Mesh.IsValid()?1:0;return Count;
}
int32 FArcShow::Visible() const
{
    int32 Count=0;for(const auto& Slot:Parts)Count+=Slot.Active?1:0;return Count;
}
bool FArcShow::Showing(int32 School,int32 Layer) const
{
    return School>=0&&School<FArcCombat::Schools&&Layer>=0&&Layer<(School<4?4:2)&&Parts[FathomView::First(School)+Layer].Active;
}
