#include "SkyTithe.h"
#include "Cistern.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Camera/CameraComponent.h"

void FSkyTithe::Map(AFluxHUD& H,const AField& F,UCanvas& C,float X,float Y,float Scale,float U)const
{
    if(!VisibleEvent()||!F.BossPending||F.Dead||F.Clear||!F.P||F.P->Wave!=Room)return;
    const FVector P=Run.Stage==SkyTithe::EStage::Fly?Goal():Run.Engaged()?Lane.B:At;
    if(FluxCistern(F.GetWorld())&&!F.Sluice.Selected(F,FVector(P.X,P.Y,0)))return;
    const float AX=float(X+P.Y*Scale)*U,AY=float(Y-P.X*Scale)*U;
    const FLinearColor Night(.005f,.012f,.025f,.98f),Ice(.27f,.95f,1.f);
    for(float Side:{-1.f,1.f}){
        H.DrawLine(AX,AY+5*U,AX+Side*12*U,AY-8*U,Night,7*U);
        H.DrawLine(AX,AY+5*U,AX+Side*12*U,AY-8*U,Ice,3*U);
    }
    H.DrawRect(Night,AX-33*U,AY+10*U,66*U,19*U);
    FluxText(&C,TEXT("TITHE"),AX,AY+11*U,13*U,Ice,true);
}

void FSkyTithe::Draw(AFluxHUD& H,const AField& F,UCanvas& C)const
{
    using namespace SkyTithe;
    if(!VisibleEvent()||!F.BossPending||!F.Eye||F.Menu||F.Chart||!F.Ready||F.Dead||F.Clear||F.HP<=0||
       !F.P||F.P->Wave!=Room||F.Wait>0||(F.ToastTime>0&&Run.Stage==EStage::Drift))return;
    const FLinearColor Night(.006f,.013f,.029f,.956f),Blue(.29f,.92f,1.f),White(.95f,.97f,1.f),Hot(1.f,.57f,.235f);
    const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f),X=C.SizeX*.5f,Y=C.SizeY*.5f;
    const bool Warn=Run.Stage==EStage::Tell;
    const bool Race=Run.Stage==EStage::Fly;
    const auto Player=F.GetActorLocation();
    const bool Inside=Warn&&FVector::Dist2D(Pulse,Player)<Radius;
    const double Range=FVector::Dist2D(At,Player);
    FString Text,Action;
    FLinearColor Accent=Blue;
    double Meter=-1.;
    const bool Idle=F.Aim<=.13f&&!F.Firing;
    const bool Info=Lens||(Range<690.&&Seen);
    auto Badge=[&](FVector Point,const TCHAR* Mark,FLinearColor Tone){
        const auto Q=H.Project(Point);
        if(Q.Z<=0||(Q.X<331*U&&Q.Y<289*U)||Q.X<90*U||Q.X>C.SizeX-90*U||Q.Y<117*U||Q.Y>C.SizeY-156*U||
           (FMath::Abs(Q.X-X)<60*U&&FMath::Abs(Q.Y-Y)<45*U)||
           (FMath::Abs(Q.X-X)<242*U&&FMath::Abs(Q.Y-Y-62*U)<31*U))return;
        const float A=float(Q.X),B=float(Q.Y);
        const float Half=FCString::Strlen(Mark)<3?13.f:29.f;
        H.DrawRect(Night,A-Half*U,B-11*U,2*Half*U,22*U);
        H.DrawRect(Tone,A-Half*U,B+9*U,2*Half*U,2*U);
        FluxText(&C,Mark,A,B-10*U,14*U,Tone,true);
    };
    if(Run.Stage==EStage::Drift&&Seen&&Idle){
        Badge(Core+FVector(0,0,99),TEXT("TITHE"),Blue);
        if(Info){Text=TEXT("SKY TITHE");Action=TEXT("Shoot the pearl within 29 m");}
    }else if(Run.Stage==EStage::Lower&&Info){Text=TEXT("CARGO CAUGHT");Action=TEXT("Release fire to pick a wing");}
    else if(Run.Stage==EStage::Bid){
        if(Idle){
            if(LiveLeft)Badge(Left+FVector(0,0,62),TEXT("RUN"),Blue);
            if(LiveRight)Badge(Right+FVector(0,0,62),TEXT("DUEL"),Hot);
        }
        if(Info||(BoxSeen&&Range<1150.)){
            Text=TEXT("Box or wait    /    12 Alloy");
            Action=Primed?TEXT("Shoot fork to race, guns to duel"):TEXT("Release fire for a wing shot");
            Meter=1.-Run.Since/Choose;
        }
    }else if(Race){
        const FVector P=Goal();
        const double Distance=FVector::Dist2D(P,Player);
        if(Idle){
            const double Yaw=FMath::FindDeltaAngleDegrees(F.GetControlRotation().Yaw,(P-Player).Rotation().Yaw);
            const TCHAR* Dir=FMath::Abs(Yaw)>118.?TEXT("Behind"):Yaw>23.?TEXT("Right"):Yaw< -23.?TEXT("Left"):TEXT("Ahead");
            Text=FString::Printf(TEXT("SKY RUN    %d/2    %s   %d m"),Run.Wins,Dir,int(FMath::CeilToInt(Distance*.01)));
            Action=TEXT("Cross the blue gate on foot");
            Meter=1.-Run.Since/Lap;
            Badge(P+FVector(0,0,179),Run.Wins?TEXT("2"):TEXT("1"),Blue);
        }
    }else if(Run.Stage==EStage::Coast&&Seen&&Idle){
        Text=TEXT("VENT DUEL");Action=TEXT("Shoot each wing as it glows");Accent=Hot;
    }else if(Warn){
        const bool Fork=Run.Vent()==EMark::Fork;
        Accent=Hot;
        if(Fork?LiveLeft:LiveRight)Badge(Vent()+FVector(0,0,58),TEXT("FIRE"),Hot);
        if(Inside||Info||Range<1300.){
            Text=Inside?TEXT("PULSE    /    MOVE OUT"):TEXT("PULSE    /    INTERRUPT");
            Action=TEXT("Shoot the glowing vent");
            Meter=1.-Run.Since/Charge;
        }
    }
    if(Text.IsEmpty())return;
    const float Top=(F.OutputCab.Applied.Compact?190.f:217.f)*U;
    H.DrawRect(Night,30*U,Top,266*U,55*U);
    H.DrawRect(Accent,30*U,Top,3*U,55*U);
    if(Meter>=0.)H.DrawRect(Accent,30*U,Top+52*U,266*U*float(Unit(Meter)),3*U);
    FluxText(&C,Text,44*U,Top+5*U,16*U,Accent);
    FluxText(&C,Action,44*U,Top+28*U,15*U,White);
}
