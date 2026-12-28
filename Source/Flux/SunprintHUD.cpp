#include "Sunprint.h"
#include "Field.h"
#include "Type.h"
#include "Hero.h"
#include "Engine/Canvas.h"

void FPilotRites::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const
{
    if((!Running&&Result<=0)||F.Menu||!F.Ready||F.Wait>0||F.Dead||F.Clear||!F.P||F.P->Hero!=Kit.Hero)return;
    const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    if(U<=0)return;
    const float Y=Canvas.SizeY/U-243.f;
    const bool Ray=Kit.Hero==Crew::Suri;
    const FLinearColor Ink(.004f,.010f,.023f,.96f),Paper(.87f,.95f,1),Gold(1.f,.73f,.31f);
    const auto Tint=Crew::Color(Kit.Hero);
    auto Say=[&](const FString& Line,float X,float Row,float Size,FLinearColor Color){
        FluxText(&Canvas,Line,X*U,(Y+Row)*U,Size*U,Color,false);
    };
    HUD.DrawRect(Ink,30*U,Y*U,310*U,47*U);
    HUD.DrawRect(Tint,30*U,Y*U,3*U,47*U);
    Say(Ray?TEXT("SUNPRINT"):TEXT("RAMJET"),43,3,15,Tint);
    if(!Running)
    {
        Say(FString::Printf(TEXT("%d hits"),Gauge.Hits),228,3,15,Paper);
        if(Ray)Say(FString::Printf(TEXT("Rays  %d      Bright  %d"),Gauge.Launched,Gauge.Spent),43,23,14,Paper);
        else if(Kit.Mode==2)Say(FString::Printf(TEXT("Waves  %d      Shield  +%.0f"),Gauge.Launched,Granted),43,23,14,Paper);
        else Say(FString::Printf(TEXT("Waves  %d      Spells  %d"),Gauge.Launched,Gauge.Spells),43,23,14,Paper);
        return;
    }
    const double Recovery=1.-SunprintLaw::Limit((Gauge.Next-Gauge.Elapsed)/Kit.Interval,1.);
    const double Fill=Ray?Recovery:SunprintLaw::Limit(Gauge.Pressure,1.);
    const bool Charged=Ray?Gauge.Bright>0:Fill>=1.;
    const float Remaining=FMath::Max(0.f,Kit.Duration-float(Gauge.Elapsed));
    const bool Ready=Gauge.Ready(Kit);
    const FString Status=Ray?(Charged?FString::Printf(TEXT("Bright  x%d"),Gauge.Bright):
        FString(Ready?TEXT("Ready"):TEXT("Focusing"))):Gauge.Pressure>=2.?FString(TEXT("Ready  x2")):
        Ready?FString(TEXT("Ready")):Charged?FString(TEXT("Spinning")):FString::Printf(TEXT("%d%%"),FMath::FloorToInt(float(100.*Fill)));
    Say(Status,151,3,15,Charged?Gold:Paper);
    Say(FString::Printf(TEXT("%.1fs"),Remaining),269,3,15,Paper);
    FString Guide;
    if(Ray)
    {
        if(!Charged)Guide=FString::Printf(TEXT("Shoot within %.0fm. Cast for bright rays."),Kit.Range*.01f);
        else if(Kit.Mode==1)Guide=FString::Printf(TEXT("Shoot within %.0fm for +40%% damage."),Kit.Range*.01f);
        else Guide=FString::Printf(TEXT("Shoot within %.0fm. Up to %d targets."),Kit.Range*.01f,Gauge.Targets(Kit));
    }
    else if(Charged)Guide=FString::Printf(TEXT("Face a pack within %gm. Hit up to %d."),Kit.Range*.01f,Kit.Targets);
    else Guide=FString::Printf(TEXT("Move %.1fm or cast a spell."),FMath::Max(.1,(1.-Fill)*Kit.Dash*.01));
    Say(Guide,43,21,14,Paper);
    HUD.DrawRect(FLinearColor(.12f,.19f,.29f),43*U,(Y+41)*U,281*U,2*U);
    if(Fill>0)HUD.DrawRect(Charged?Gold:Tint,43*U,(Y+41)*U,281*float(Fill)*U,2*U);
}
