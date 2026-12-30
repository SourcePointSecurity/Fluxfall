#include "EdgeArtsTargets.h"
#include "ArmatureTravel.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

namespace EdgeArts
{
static bool Blocked(AField& F,const FVector& A,const FVector& B,float Width,const FCollisionQueryParams& Trace)
{
    // A thin blade can enter tighter gaps than a flail. Cover also applies
    // to the second leg of a chain and to hand-built squad panels.
    if(Width<=0.f)return F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,Trace);
    const auto Span=B-A;
    return F.Squad.PanelHit(A,Span.GetSafeNormal(),float(Span.Size()))>=0.f||
        F.GetWorld()->SweepTestByChannel(A,B,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(Width),Trace);
}
FQueue::FQueue(AField& F,const FStroke& Strike,const EdgeLaw::FStats& Stats,const FVector& Origin,const FVector& Dir,int Kind)
{
    Shape=FShape::Make(Strike,Stats);
    Width=Armature::SweepWidth(Kind<0?Strike.Family():Kind);
    Anchor=Origin;
    const FVector RightAxis=F.Eye->GetRightVector();
    FCollisionQueryParams Trace(NAME_None,false,&F);
    for(const auto& B:F.Bots)
    {
        if(!IsValid(B.Actor)||B.HP<=0)continue;
        const FVector Aim=FluxWeakspot::Center(B,108);
        const FVector Span=Aim-Origin;
        const double Dist=Span.Size();
        if(Dist<.01)continue;
        const double Size=FMath::Clamp(B.Scale*32.f,18.f,105.f);
        const double Dot=Span.Dot(Dir)/Dist,Across=Span.Dot(RightAxis)/Dist;
        const bool Lead=Shape.Lead(Dist,Dot,Across,Size);
        if(!Lead&&!Shape.Follow(Dist,Size))continue;
        Trace.ClearIgnoredSourceObjects();Trace.AddIgnoredActor(&F);Trace.AddIgnoredActor(B.Actor);
        if(Blocked(F,Origin,Aim,Width,Trace))continue;
        Entries.Add({B.Actor,Dist*.5+(1.-Dot)*350.,Dist,Aim,Across,Lead,false});
        HasFront|=Lead;
    }
}

bool FQueue::Next(AField& F,int Count,FCandidate& Result)
{
    if(!HasFront||Count>=Shape.Maximum||F.Dead||F.Clear||F.HP<=0||F.Wait>0)return false;
    const bool Jump=Count>0&&Shape.Jumps();
    // Check the nearest remaining link first. An occluder can veto a link
    // even when both endpoints are individually visible from the camera.
    for(;;)
    {
        FCandidate* Pick=nullptr;
        double Best=1.e12;
        for(auto& Entry:Entries)
        {
            if(Entry.Used||!Entry.Actor.IsValid())continue;
            if(!Count&&!Entry.Lead)continue;
            const double Score=Jump?FVector::DistSquared(Anchor,Entry.At):Entry.Score;
            if((Jump&&!Shape.InJump(Score))||Score>=Best)continue;
            Best=Score;Pick=&Entry;
        }
        if(!Pick)return false;
        if(Jump)
        {
            FCollisionQueryParams Trace(NAME_None,false,&F);
            Trace.AddIgnoredActor(Pick->Actor.Get());
            if(Last.IsValid())Trace.AddIgnoredActor(Last.Get());
            if(Blocked(F,Anchor,Pick->At,Width,Trace))
            {
                Pick->Used=true;
                continue;
            }
        }
        Pick->Used=true;Result=*Pick;
        return true;
    }
}

void FQueue::Confirm(const FCandidate& Target,int Count)
{
    if(!Count||Shape.Pattern==EPattern::Chain){Anchor=Target.At;Last=Target.Actor;}
}
}
