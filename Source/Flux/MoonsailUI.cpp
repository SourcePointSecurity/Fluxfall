#include "Aviary.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Camera/CameraComponent.h"
namespace FluxContact { bool Path(AField*,FVector,FVector); }

namespace Moonsail
{
namespace Display
{
static FString Hint(const AField& F,const FHostile& B,const FDance& Clock)
{
    const FRigState& M=B.Moon;
    if(M.Phase<0)return TEXT("Hit the marked joint to cancel its attack");
    if(M.Stagger>0)return TEXT("Exposed   /   All hits +45%");
    if(M.Target>=0)
    {
        if(M.Action==Toll)
            return Clock.Marks>0?TEXT("Hit the chest once more   /   Jump the ring"):
                TEXT("Two shots to the chest   /   Jump the ring");
        if(M.Action==Rain)return TEXT("Shoot the marked wing   /   Move off the line");
        return TEXT("Shoot the marked wing   /   Strafe past the fan");
    }
    if(!F.Zones.IsEmpty())return F.Zones[0].Wave?TEXT("Jump when the ring reaches you"):
        TEXT("Leave the marked row");
    if(FVector::DistSquared2D(B.Pos,F.GetActorLocation())>SafeRange*SafeRange)
        return TEXT("Long range   /   Watch the wing volleys");
    if(!F.Bolts.IsEmpty())return TEXT("Step through the gap or take cover");
    return TEXT("Break the marked joint as Moonsail winds up");
}
}
}
void FAviary::Draw(AFluxHUD& Hud,AField& F,UCanvas& Canvas)const
{
    using namespace Moonsail;
    const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    if(U<=0||!Active())return;
    const float C=Canvas.SizeX/(2.f*U);
    const FLinearColor Ink(.005f,.011f,.027f,.94f),Line(.11f,.17f,.24f),Pearl(.93f,.98f,1),
        Ice(.21f,.92f,.96f),Honey(1,.68f,.23f),Ruby(1,.32f,.29f);
    auto Box=[&](float X,float Y,float W,float H,FLinearColor Color)
    {
        Hud.DrawRect(Color,X*U,Y*U,W*U,H*U);
    };
    auto Label=[&](const FString& S,float X,float Y,float Pt,FLinearColor Color,bool Center=false)
    {
        FluxText(&Canvas,S,X*U,Y*U,Pt*U,Color,Center);
    };
    const float Age=Won?Completion:Beat.Seconds;
    const bool Fast=Age<=BonusLimit, Skilled=Beat.Breaks>=BreakGoal;
    const bool Compact=F.OutputCab.Applied.Compact!=0;
    const float H=Compact?63.f:84.f;
    Box(30,28,266,H,Ink);
    Box(30,28,4,H,Skilled?Ice:Honey);
    if(!Compact)Label(TEXT("MOON COURT"),48,35,18,Pearl);
    Label(FString::Printf(TEXT("%d:%02d     /     %d breaks"),int(Age)/60,int(Age)%60,Beat.Breaks),48,Compact?35:60,17,Skilled?Ice:Pearl);
    Label(Skilled?TEXT("Bonus secured on victory"):Fast?TEXT("Bonus   /   25s or 4 breaks"):TEXT("Bonus   /   4 breaks"),48,Compact?62:85,15,Honey);
    if(Won||F.Bots.Num()!=1)
    {
        if(Won)
        {
            Box(C-190,32,380,64,Ink);
            Label(Bonus(Completion,Beat.Breaks)?TEXT("MOONSAIL   /   BONUS"):TEXT("MOONSAIL   /   VICTORY"),C,39,20,Ice,true);
            Label(TEXT("Returning to the warden"),C,67,15,Pearl,true);
        }
        return;
    }
    const auto& B=F.Bots[0];const auto& M=B.Moon;
    const auto Accent=M.Stagger>0?Ice:Honey;
    Box(C-241,30,482,98,Ink);
    Label(FString::Printf(TEXT("MOONSAIL      /      %d of 3"),FMath::Max(0,M.Phase)+1),C,39,20,Pearl,true);
    Box(C-220,70,440,6,Line);
    Box(C-220,70,440*Clamp01(B.HP/B.Max),6,Ruby);
    for(float Mark:{.35f,.70f})Box(C-221+440*Mark,68,2,10,Ink);
    Box(C-220,85,440,4,Line);
    if(M.Stagger>0||M.Target>=0)
        Box(C-220,85,440*(M.Stagger>0?M.Stagger:M.Raise),4,Accent);
    const bool Inside=Solar>0&&F.Zones.ContainsByPredicate([&](const FZone& Z){
        return Z.Element==Sunforge::EMark::Fire&&FVector::DistSquared2D(F.GetActorLocation(),Z.Pos)<
            FMath::Square(Z.Radius+10.f);
    });
    Label(Solar>0?(Inside?TEXT("Solar strike   /   Get out of the circle"):TEXT("Solar strike   /   Clear of the blast")):
        Display::Hint(F,B,Beat),C,97,16,Inside?Honey:Accent,true);
    if(Inside){
        Box(C-104,140,208,28,Ink);
        Label(FString::Printf(TEXT("MOVE     /     %.1f s"),FMath::Max(.1f,Solar-.38f*(M.Phase==2))),C,143,16,Honey,true);
    }
    if(M.Target<0||!F.Eye||M.Stagger>0)return;
    const auto Pin=Sample(B,M.Target);
    const auto Camera=F.Eye->GetComponentLocation();
    const FVector Q=Hud.Project(Pin.Center);
    if(Q.Z<=0||!FluxContact::Path(&F,Camera,Pin.Center))return;
    const float X=Q.X/U,Y=Q.Y/U;
    if(Y<154||Y>Canvas.SizeY/U-194||X<42||X>2*C-42)return;
    const auto At=Hud.Project(Pin.Center+F.Eye->GetRightVector()*Pin.Radius);
    const float Radius=FMath::Clamp(float(FMath::Abs(At.X-Q.X)/U)+3.f,11.f,59.f);
    const float Width=FMath::Clamp(Radius*.40f,4.f,9.f);
    const auto Tint=M.Target==0?Honey:Ice;
    // These corners remain legible at distance without painting over the lens.
    for(float I:{-1.f,1.f})for(float J:{-1.f,1.f}){
        const float A=X+I*Radius,D=Y+J*Radius;
        for(int Pass=0;Pass<2;++Pass){
            const auto Col=Pass?Tint:Ink;
            const float Weight=(Pass?2.f:4.f)*U;
            Hud.DrawLine(A*U,D*U,(A-I*Width)*U,D*U,Col,Weight);
            Hud.DrawLine(A*U,D*U,A*U,(D-J*Width)*U,Col,Weight);
        }
    }
}
