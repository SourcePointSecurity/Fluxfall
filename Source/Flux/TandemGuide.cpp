#include "TandemParty.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace Tandem
{
FString FParty::Brief(const AField& F)const
{
    using Task=TandemRun::ETask;
    switch(Run.Task()){
    case Task::Transit:return TEXT("Allies moving");
    case Task::Done:return TEXT("Finish the fight");
    case Task::Strike:return TEXT("Attack the boss");
    case Task::Chime:return TEXT("Hold LT or RMB");
    default:break;
    }
    const int D=FMath::RoundToInt(.01*FVector::Dist2D(F.GetActorLocation(),Goal()));
    return FString::Printf(TEXT("%s %d   /   %d m"),Run.Task()==Task::Take?TEXT("Core"):TEXT("Station"),Run.Target()+1,D);
}
FString FParty::Hint()const
{
    return FString::Printf(TEXT("%d/3 links    %d gold"),Run.Links,Run.Gold);
}
FString FParty::Promise()const
{
    return Grade()==11?FString(TEXT("Win for Aurora")):FString(TEXT("Win for Aurum or better"));
}
FString FParty::Outcome()const
{
    return FString::Printf(TEXT("%d gold   /   %d team wins   /   %s"),Run.Gold,Prior+1,
        Run.Gold==3&&Run.Risk==2?TEXT("Perfected trophy"):TEXT("Wear the crest for your trophy"));
}
void FParty::Hud(AFluxHUD& H,const AField& F,UCanvas& C)const
{
    if(F.Clear||F.Dead||F.Menu||!Active())return;
    using Task=TandemRun::ETask;
    const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
    const float W=C.SizeX/U,D=C.SizeY/U,X=W*.5f,Y=D*.5f;
    auto Rect=[&](float L,float T,float Width,float Height,FLinearColor Ink){
        H.DrawRect(Ink,L*U,T*U,Width*U,Height*U);
    };
    auto Label=[&](const FString& S,float L,float T,float Size,FLinearColor Ink,bool Center=false){
        FluxText(&C,S,L*U,T*U,Size*U,Ink,Center);
    };
    const FLinearColor Ink(.003f,.011f,.022f,.91f),White(.96f,.987f,1),
        Gold(1,.63f,.2f),Blue(.23f,.79f,1),Coral(1,.34f,.15f),Mint(.22f,1,.77f),Dark(.075f,.137f,.185f);
    const auto Job=Run.Task();
    const bool Strike=Job==Task::Strike||Job==Task::Done;
    const bool Following=Job==Task::Watch||Job==Task::Follow;
    const bool AtSite=FVector::Dist2D(F.GetActorLocation(),Goal())<240.;
    const bool Timing=Job!=Task::Transit&&!Strike;
    const bool Bonus=Run.Remaining()>0;
    const float Top=F.OutputCab.Applied.Compact?98.f:125.f;
    const TCHAR* FocusName=Run.Lead()?TEXT("Cradle"):TEXT("Finch");
    const TCHAR* Verb=Strike?Run.Bonus>0?TEXT("+25% boss damage"):Job==Task::Strike?TEXT("Break the guard"):TEXT("Defeat the hostiles"):
        Job==Task::Transit?TEXT("Follow your allies"):Job==Task::Take?TEXT("Collect the cable"):
        Job==Task::Deliver?TEXT("Dock the power core"):Following?Run.Lead()?TEXT("Look at Cradle"):TEXT("Look at Finch"):
        TEXT("Hold LT or RMB");
    const auto Tint=Strike?Mint:Job==Task::Take?Blue:Following&&AtSite?(Run.Lead()?Blue:Coral):Gold;
    Rect(30,Top,266,79,Ink);Rect(30,Top,4,79,Tint);
    Label(Verb,48,Top+6,18,White);
    if(Strike){
        Label(Run.Bonus>0?FString::Printf(TEXT("%.1fs    /    Burst window"),Run.Bonus):
              FString::Printf(TEXT("%d of 3 links"),Run.Links),48,Top+32,16,Mint);
    }else{
        Label(!Timing?TEXT("Allies taking position"):!Bonus?TEXT("No time limit"):
            FString::Printf(TEXT("Gold   %.1fs"),Run.Remaining()),48,Top+32,16,Bonus?Gold:Mint);
        if(Timing&&Run.Blocked)Label(TEXT("LINK FIRST"),231,Top+34,13,Gold,true);
    }
    for(int I=0;I<3;++I){
        Rect(48+I*76.f,Top+61,70,5,Dark);
        if(I<Run.Links)Rect(48+I*76.f,Top+61,70,5,Mint);
        else if(I==Run.Links)Rect(48+I*76.f,Top+61,70*TandemRun::Unit(3*Run.Fraction()-I),5,Tint);
    }
    if(Strike||!Timing)return;
    if(AtSite&&Run.Z==0){
        const float Chime=Top+83;
        Rect(30,Chime,266,35,Ink);
        const bool Note=Run.Ring()&&Job==Task::Chime;
        Label(Note?TEXT("Hold aim now"):Sight?TEXT("Keep holding aim"):TEXT("Hold LT / RMB"),163,Chime+3,16,Note?Mint:White,true);
        Rect(45,Chime+26,236,5,Dark);Rect(45+236*.62f,Chime+26,236*.34f,5,Mint);
        Rect(44+236*Run.Pulse(),Chime+23,3,11,White);
    }
    if(F.Aim>.72f&&!Following)return;
    const bool TrackAlly=AtSite&&Following;
    const FVector At=TrackAlly?Positions[Run.Lead()]:Goal()+FVector(0,0,227);
    if(AtSite&&!TrackAlly)return;
    const auto Pixel=H.Project(At);
    const float SX=float(Pixel.X/U),SY=float(Pixel.Y/U);
    const bool In=Pixel.Z>0&&SX>=95&&SX<=W-95&&SY>=(SX<380?Top+166:215.f)&&SY<=D-180;
    const bool Right=FVector::DotProduct(At-F.GetActorLocation(),FRotator(0,F.GetControlRotation().Yaw+90.,0).Vector())>0.;
    const float L=In?SX:Right?W-106.f:106.f;
    const float T=In?((FMath::Abs(SX-X)<124&&FMath::Abs(SY-Y)<82)?Y-91:SY-30):Y-30;
    const auto Mark=TrackAlly?FString(FocusName):FString::Printf(TEXT("%s %d"),Job==Task::Take?TEXT("Cable"):TEXT("Station"),Run.Target()+1);
    const FString Caption=FString::Printf(TEXT("%s%s%s"),!In&&!Right?TEXT("<   "):TEXT(""),*Mark,!In&&Right?TEXT("   >"):TEXT(""));
    Rect(L-78,T-11,156,25,Ink);
    Rect(L-15,T+13,30,3,Tint);
    Label(Caption,L,T-9,16,Tint,true);
}
}
