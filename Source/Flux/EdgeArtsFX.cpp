#include "EdgeArts.h"
#include "EdgeArtsMotion.h"
#include "Field.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Scalability.h"

FTransform FFluxEdgeArts::Pose(const FTransform& Base,int Id,double Phase,double Motion)const
{
    if(!Flow.Swing.Live()||Flow.Swing.Item!=Id||Motion<=0.)return Base;
    const auto V=EdgeArts::Gesture(Flow.Swing.Mode(),Flow.Swing.Counter(),Phase,FFluxBladeView::Contact(true),Motion);
    const FQuat Angle=FRotator(V.Pitch,V.Yaw,V.Roll).Quaternion()*Base.GetRotation();
    return FTransform(Angle,Base.GetTranslation()+FVector(V.X,V.Y,V.Z),Base.GetScale3D());
}

void FFluxEdgeArts::Impact(AField& F,const FVector& At,const FVector& Prior,bool Wounded,int Index)const
{
    if(!Flow.Swing.Live()||!F.Eye||F.Proof.Active||F.Practice)return;
    const int Kind=Flow.Swing.Family(),Move=Flow.Swing.Mode();
    if(!Index)
    {
        FluxWorldSound(F.GetWorld(),EdgeLaw::Sound(Kind,true)+1,At,.51f,2320.f);
        F.LineOps.Feedback(F,Flow.Swing.Counter()?.29f:.37f,.063f,Kind==EdgeLaw::Hammer);
    }
    // A counter should still be legible with motion and flashes turned off.
    // Its text receipt and unique audio survive these visual guards.
    if(F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<100||F.Aim>.55f)return;
    const FVector Eye=F.Eye->GetComponentLocation(),Forward=F.Eye->GetForwardVector();
    const double Front=(At-Eye).Dot(Forward);
    if(Front<82.)return;
    const int Color=(Kind+Move%2)%5;
    if(Index)
    {
        if(Flow.Swing.Move().Pattern==EdgeArts::EPattern::Chain&&(Prior-Eye).Dot(Forward)>82.)
        {
            const FVector Bend=(Prior+At)*.5+FVector(0.,0.,23.);
            F.TraceLight(Prior,Bend,Color,2.1f,.13f);
            F.TraceLight(Bend,At,Color,1.7f,.15f);
        }
        return;
    }
    const bool Full=Scalability::GetQualityLevels().EffectsQuality>=2;
    const int Segments=Full?10:6;
    const FVector Axis=F.Eye->GetRightVector(),Up=F.Eye->GetUpVector();
    const double Scale=FMath::Clamp((Front-52.)/121.,.18,1.);
    auto Trace=[&](int I)
    {
        const auto P=EdgeArts::Mark(Move,double(I)/Segments);
        const double Side=Flow.Swing.Counter()?-P.Side:P.Side;
        return At+(Axis*Side+Up*P.Up+Forward*P.Depth)*Scale;
    };
    FVector Last=Trace(0);
    for(int I=1;I<=Segments;++I)
    {
        const FVector Next=Trace(I);
        F.TraceLight(Last,Next,Color,Wounded?2.55f:1.79f,.105f+I*.008f);
        Last=Next;
    }
    if(Wounded&&Full)
    {
        const FVector Size=(Axis*32.+Up*38.)*Scale;
        F.TraceLight(At-Size,At+Size,3,2.1f,.24f);
    }
}
