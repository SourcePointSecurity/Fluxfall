#include "Spillway.h"
#include "Field.h"
#include "Cistern.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Camera/CameraComponent.h"

namespace Sliprace
{
static const FLinearColor Ink(.004f,.014f,.028f,.96f);
static const FLinearColor Foam(.25f,1.f,.87f);
static const FLinearColor Gold(1.f,.73f,.19f);
static const FLinearColor Shell(.96f,.99f,1.f);
static const FLinearColor Pink(1.f,.47f,.73f);
}

bool FSpillway::Panel()const
{
    return !Paused&&Owner.IsValid()&&(OnGrate||Visible||Show>0||Active());
}
void FSpillway::Map(AFluxHUD& H,const AField& F,UCanvas&,float X,float Y,float Scale,float U)const
{
    if(!Owner.IsValid()||Paused||!F.BossPending||F.Dead||F.Clear||!F.P||Room!=F.P->Wave||
       Run.Stage==Sliprace::EStage::Done)return;
    if(FluxCistern(F.GetWorld())&&!F.Sluice.Selected(F,Track.Grate))return;
    const auto P=Track.Grate;
    const float A=float(X+P.Y*Scale)*U,B=float(Y-P.X*Scale)*U;
    const float DX=float(Track.Along.Y)*U,DY=-float(Track.Along.X)*U;
    auto Stroke=[&](float W,FLinearColor Color)
    {
        for(int J=0;J<8;++J)
        {
            const float T=J*.78539816f,E=T+.78539816f;
            H.DrawLine(A+8*U*FMath::Cos(T),B+8*U*FMath::Sin(T),
                A+8*U*FMath::Cos(E),B+8*U*FMath::Sin(E),Color,W*U);
        }
        for(float S:{1.f,-1.f})H.DrawLine(A-5*DX-4*DY*S,B-5*DY+4*DX*S,A+4*DX,B+4*DY,Color,W*U);
    };
    Stroke(5,Sliprace::Ink);Stroke(2,Sliprace::Foam);
}

void FSpillway::Draw(AFluxHUD& H,const AField& F,UCanvas& C)const
{
    using namespace Sliprace;
    if(!Panel()||!F.P||!F.Ready||Room!=F.P->Wave||F.Menu||F.Chart||!F.BossPending||
       F.Dead||F.Clear||F.HP<=0||F.Wait>0||!F.Eye||F.Pursuers.Warning()||F.Pursuers.Active())return;
    const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f),X=C.SizeX*.5f,Y=C.SizeY*.5f;
    const double Distance=FVector::Dist2D(Track.Grate,F.GetActorLocation());
    const bool Free=F.Aim<.2f&&!F.Firing&&F.ToastTime<=0;
    const auto View=F.Eye->GetForwardVector();
    auto Focus=[&](FVector At,const TCHAR* Label)
    {
        const auto P=H.Project(At);
        if(P.Z<=0||P.X<95*U||P.X>C.SizeX-95*U||P.Y<106*U||P.Y>C.SizeY-175*U||
           (P.X<359*U&&P.Y<294*U)||(P.X>C.SizeX-370*U&&P.Y<240*U)||
           (FMath::Abs(P.X-X)<105*U&&FMath::Abs(P.Y-Y)<100*U))return;
        H.DrawRect(Ink,float(P.X)-45*U,float(P.Y)-12*U,90*U,24*U);
        FluxText(&C,Label,float(P.X),float(P.Y)-10*U,14*U,Foam,true);
    };
    FString Title,Action;
    FLinearColor Dye=Foam;
    float Meter=-1;
    if(Active())
    {
        const bool Ahead=(View|Track.Along)>.48;
        const bool Wall=Run.Beat==1;
        Dye=Wall?Gold:Run.Beat==2?Pink:Foam;
        Title=FString::Printf(TEXT("SLIPRACE    %d / 3    /    %d CLEAN"),Run.Beat+1,Run.Count());
        if(Run.Judged)
        {
            const bool Hit=(Run.Bits&(1<<Run.Beat))!=0;
            Action=Hit?TEXT("Clean crossing"):TEXT("Missed   /   Stay in the race");
            Dye=Hit?Foam:Pink;
        }
        else
        {
            const double X0=(F.GetActorLocation()-Track.Grate)|Track.Along;
            const double Until=(Run.Front()-X0)*Pace(Run.Beat)/(Run.Length-103.);
            Meter=float(Unit(1.-Until/(Lead+Pace(Run.Beat))));
            if(Run.Outside>0)Action=TEXT("Return to the race");
            else if(!Ahead)Action=TEXT("Face the wheel");
            else if(Wall)Action=Run.Right?TEXT("Step through the RIGHT gap"):TEXT("Step through the LEFT gap");
            else if(Until<=.7)Action=Run.Beat==0?TEXT("JUMP NOW"):TEXT("JUMP or EVADE through");
            else Action=Run.Beat==0?TEXT("Low crest   /   Ready a jump"):TEXT("Fast crest   /   Jump or evade");
        }
    }
    else if(Run.Stage==EStage::Rest)
    {
        if(OnGrate)
        {
            if(!Looking&&Free)Focus(Wheel(F)+FVector(0,0,145),TEXT("WHEEL"));
            Title=Run.Beat?TEXT("SLIPRACE   /   RESUME"):TEXT("SLIPRACE   /   2 OF 3 TO WIN");
            Action=TEXT("Hold aim on the wheel");
            Meter=float(Run.Charge());
        }
        else if(Free&&Visible)
        {
            Focus(Track.Grate+FVector(0,0,67),TEXT("SLIPRACE"));
            if(Distance<865)
            {
                Title=TEXT("SLIPRACE   /   OPTIONAL");
                Action=TEXT("Stand on the lit grate to play");
            }
        }
    }
    else if(Show>0&&Run.Stage==EStage::Cool)
    {
        Title=TEXT("SLIPRACE   /   RESET");
        Action=TEXT("Aim from the grate to retry");
        Dye=Gold;
    }
    if(Title.IsEmpty())return;
    const float Top=(F.OutputCab.Applied.Compact?190.f:217.f)*U;
    H.DrawRect(Ink,30*U,Top,266*U,55*U);
    H.DrawRect(Dye,30*U,Top,3*U,55*U);
    FluxText(&C,Title,42*U,Top+5*U,15*U,Dye);
    FluxText(&C,Action,42*U,Top+27*U,15*U,Shell);
    if(Meter>0)H.DrawRect(Dye,30*U,Top+52*U,266*U*Meter,3*U);
}
