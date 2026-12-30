#include "Spellhand.h"
#include "Field.h"
#include "Carillon.h"
#include "Hero.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Spellhand
{
bool Classic()
{
    static const bool Skip=FParse::Param(FCommandLine::Get(),TEXT("ClassicSpellhand"))||
        FParse::Param(FCommandLine::Get(),TEXT("NoArcShow"))||
        FParse::Param(FCommandLine::Get(),TEXT("ClassicGloves"))||
        FParse::Param(FCommandLine::Get(),TEXT("ClassicArgent"));
    return Skip;
}
static FLinearColor Tint(int32 Call,int32 HeroId)
{
    // Keep the metal recognizable by class even if two calls share their hue.
    const FLinearColor Colors[]={
        {.136f,.431f,1.f},{1.f,.165f,.019f},{.09f,.89f,1.f},{.107f,1.f,.49f},
        {.091f,.922f,.855f},{.521f,.402f,1.f},{.54f,1.f,.14f},{1.f,.56f,.12f},
        {.23f,1.f,.63f},{1.f,.41f,.065f}};
    static_assert(UE_ARRAY_COUNT(Colors)==Operator);
    return Call>=0&&Call<Operator?Colors[Call]:Crew::Color(HeroId);
}
#if !UE_BUILD_SHIPPING
const UProceduralMeshComponent* FDisplay::Part(int32 I)const
{
    return I>=0&&I<Pieces?Mesh[I].Get():nullptr;
}
#endif
void FDisplay::Hide()const
{
    if(StyleKey==INDEX_NONE)return;
    for(const auto& Weak:Mesh)if(auto* C=Weak.Get())if(C->IsVisible())C->SetVisibility(false);
}
void FDisplay::Reset()
{
    Channel=INDEX_NONE;
    Hide();
}
bool FDisplay::Prepare(AField& F,int32 Style)
{
    if(StyleKey==Style)return Ready;
    Hide();
    Ready=false;
    StyleKey=Style;
    PowerKey=ShadeKey=INDEX_NONE;
    static const TCHAR* const Parts[3][Pieces]={
        {TEXT("spellhand_brake_heart"),TEXT("spellhand_brake_left"),TEXT("spellhand_brake_right"),TEXT("spellhand_line")},
        {TEXT("spellhand_bud_heart"),TEXT("spellhand_bud_left"),TEXT("spellhand_bud_right"),TEXT("spellhand_line")},
        {TEXT("spellhand_quill_heart"),TEXT("spellhand_quill_left"),TEXT("spellhand_quill_right"),TEXT("spellhand_line")}};
    for(int32 K=0;K<Pieces;++K)
    {
        auto* C=Mesh[K].Get();
        if(!C)
        {
            C=NewObject<UProceduralMeshComponent>(&F);
            C->SetupAttachment(F.Weapon.Get());
            C->SetMobility(EComponentMobility::Movable);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetCanEverAffectNavigation(false);
            C->SetGenerateOverlapEvents(false);
            C->SetCastShadow(false);
            C->SetVisibleInRayTracing(false);
            C->SetReceivesDecals(false);
            C->SetVisibility(false);
            if(!FParse::Param(FCommandLine::Get(),TEXT("ClassicDepth")))
                C->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
            C->RegisterComponent();
            Mesh[K]=C;
        }
        if(K!=Thread||!Light[K].IsValid())
        {
            C->ClearAllMeshSections();
            C->EmptyOverrideMaterials();
            Light[K]=Carillon::Load(C,Parts[Style][K]);
#if !UE_BUILD_SHIPPING
            ++Built;
#endif
        }
        if(!C->IsRegistered()||C->GetNumSections()!=(K==Thread?1:3)||!Light[K].IsValid())return false;
    }
    Ready=true;
    return true;
}
void FDisplay::Pose(AField& F,int32 Shape,int32 Style,bool Paired,float Remaining,
                    FVector& Wrist,FQuat& Rotation,UProceduralMeshComponent* Digit)
{
    if(!Digit||!Valid(Style,Channel,Shape)||Classic()||!F.P||(F.P->JourneyId!=1&&!F.Proof.PowersActive())||
       !F.Ready||F.Menu||F.Wait>0||F.Dead||F.Clear||((F.Practice||F.Proof.Active)&&!F.Proof.PowersActive())||
       F.StyleView>=0||F.Reload>0||F.Swap>0||!F.Weapon||!F.Eye||!F.Weapon->IsVisible()||
       !Digit->IsVisible()||F.Cast<=0.f)
    {Hide();return;}
    const auto Plan=Sample(Style,Channel,Shape,Remaining,F.Eye->FieldOfView,Paired,F.Tune[6]<=.5f);
    if(Plan.Size<=0.f||!Prepare(F,Style)){Hide();return;}
    for(int32 K=0;K<Pieces;++K)if(!Mesh[K].IsValid()||!Light[K].IsValid()){Hide();return;}

    const FTransform Gun=F.Weapon->GetRelativeTransform();
    const FQuat Shift=FRotator(Plan.Bend,Plan.Sweep,Plan.Twist).Quaternion();
    const FQuat PalmRot=(Shift*Gun.GetRotation()*Rotation).GetNormalized();
    const FVector PalmAt=Gun.TransformPosition(Wrist)+FVector(Plan.Draw,Plan.Across,Plan.Rise);
    const FTransform Hand(PalmRot,PalmAt);
    const FVector Pips[]={{7.2,2.76,2.},{5.26,4.45,1.4},{8.16,.53,1.07}};
    auto FingerPose=Digit->GetRelativeTransform();
    FRotator Curl=FingerPose.Rotator();
    Curl.Yaw+=Plan.Index;
    FingerPose.SetRotation(Curl.Quaternion());
    const FVector Contact=Hand.TransformPosition(FingerPose.TransformPosition(Pips[Shape]));
    const FTransform Body(FRotator(Plan.Pitch,Plan.Yaw,Plan.Roll),FVector(Plan.X,Plan.Y,Plan.Z),FVector(Plan.Size));
    const FVector Socket=Body.TransformPosition(FVector(.11,0,-.32));
    // Common calls return the paired thread to the index. A school spell
    // instead feeds the lower rim of its already present Fathom artefact.
    const auto Aura=FathomMotion::Palm(Channel,true,.4f-Remaining,F.Eye->FieldOfView,false);
    const bool Bridge=Channel<Mend&&Aura.Size>0.f&&F.Magic.ArcShow.PalmSchool()==Channel;
    const FVector End=Bridge?FVector(Aura.X,Aura.Y,Aura.Z-4.65f*Aura.Size):Contact;
    const FVector Span=End-Socket;
    // The camera aperture, not the surface of the lens, is the hard stop.
    // Abort the whole embellishment instead of showing an unconnected part.
    if(Span.SizeSquared()<4.||Contact.X<21.||Contact.Y>-.107*Contact.X||Contact.ContainsNaN())
    {Hide();return;}
    FTransform Camera[Pieces];
    Camera[Hub]=Body;
    for(int32 K=Port;K<=Starboard;++K)
    {
        const double Side=K==Port?-1.:1.;
        const auto Swivel=FRotator(Plan.Tip,0.,Side*Plan.Flare).Quaternion();
        Camera[K]=FTransform(Swivel,FVector(0,Side*1.01,-.33))*Body;
    }
    Camera[Thread]=FTransform(Span.Rotation(),Socket,FVector(Span.Size(),Plan.Size,Plan.Size));
    Wrist=Gun.InverseTransformPosition(PalmAt);
    Rotation=Gun.GetRotation().Inverse()*PalmRot;
    Digit->SetRelativeRotation(Curl);
    const int32 Shade=Channel==Operator?Calls+F.P->Hero:Channel;
    const int32 Power=FMath::RoundToInt(Plan.Power*FluxOutput::Signal(F.OutputCab.Applied.Flash)*10.f);
    const bool NewColor=ShadeKey!=Shade||PowerKey!=Power;
    const FLinearColor Dye=Tint(Channel,F.P->Hero)*(.1f*Power);
    for(int32 K=0;K<Pieces;++K)
    {
        auto* C=Mesh[K].Get();
        C->SetRelativeTransform(Camera[K].GetRelativeTransform(Gun));
        if(NewColor)Light[K]->SetVectorParameterValue(TEXT("Color"),Dye);
        if(!C->IsVisible())C->SetVisibility(true);
    }
    ShadeKey=Shade;PowerKey=Power;
}
}
