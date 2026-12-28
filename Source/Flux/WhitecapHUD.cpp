#include "Whitecap.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace Whitecap
{
namespace Key
{
static const FLinearColor Warm(1.f,.62f,.13f),Trail(.23f,.88f,1.f),Indoor(.34f,1.f,.69f),
    Dark(.005f,.018f,.035f,.954f),Paper(.95f,.982f,1.f);
}
void FWeather::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
    if(!HUD||!Canvas||F.Wait>0||F.Menu||!F.Ready||F.Dead||F.Clear||F.Proof.Active)return;
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    if(U<=0)return;
    const float X=Canvas->SizeX/U-328.f,Y=Canvas->SizeY/U*.5f-56.f;
    const bool Storm=Run.Sky==ESky::Front;
    const bool Alert=Run.Sky==ESky::Warning;
    const bool Ready=Run.Warm>0;
    const auto Tone=Ready||Run.Inside?Key::Indoor:Alert?Key::Warm:Key::Trail;
    const bool Near=Lane>=0||FVector::Dist2D(F.GetActorLocation(),Gear.Plan.Lanes[0].Start)<1390.;
    if(!Near&&!Storm&&!Alert&&!Ready&&!Run.Inside&&Run.Seconds>7.)return;
    const TCHAR* Note=Storm?TEXT("COLD FRONT"):Alert?TEXT("FRONT IN"):TEXT("NEXT WARNING");
    FString Detail;
    if(Brake>0)Detail=TEXT("Braking    /    traction restored");
    else if(Run.Active())Detail=TEXT("GLIDE    /    countersteer or aim to brake");
    else if(Run.Pad>=0&&Run.Charge<ChargeTime)Detail=TEXT("Stand by the lamp to store heat");
    else if(Ready)Detail=FString::Printf(TEXT("Stored heat    /    %.1fs"),Run.Warm);
    else if(Run.Inside)Detail=TEXT("Sheltered    /    lamps store heat");
    else if(Storm)Detail=TEXT("Exposed    /    slower on foot");
    else if(Alert)Detail=TEXT("Head indoors or reach a heat lamp");
    else Detail=TEXT("Sprint along blue ice to glide");
    HUD->DrawRect(Key::Dark,X*U,Y*U,298*U,57*U);
    HUD->DrawRect(Tone,X*U,Y*U,3*U,57*U);
    auto Text=[&](FString S,float DX,float DY,float Size,FLinearColor Color)
    {FluxText(Canvas,S,(X+DX)*U,(Y+DY)*U,Size*U,Color);};
    Text(FString::Printf(TEXT("%s    %.1fs"),Note,Run.Countdown()),13,6,15,Tone);
    if(Run.Active())Text(FString::Printf(TEXT("%.0f km/h"),F.GetVelocity().Size2D()*.036),210,6,15,Key::Paper);
    else if(Ready||Run.Inside)Text(Ready?TEXT("WARM"):TEXT("COVER"),222,6,14,Tone);
    Text(Detail,13,28,Detail.Len()>34?13.5f:15.f,Key::Paper);
    const float Meter=Run.Pad>=0?Run.Charge/ChargeTime:Ready?Run.Warm/WarmTime:
        Run.Countdown()/(Storm?Blow:Alert?Forecast:Period-Blow-Forecast);
    HUD->DrawRect(Tone,(X+13)*U,(Y+50)*U,270*FMath::Clamp(Meter,0.f,1.f)*U,3*U);
}
void FWeather::Chart(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
    if(!HUD||!Canvas||!F.Chart||F.Foundry.Panel||F.TrailHunt.Details||F.Proof.Active)return;
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    if(U<=0)return;
    const float C=Canvas->SizeX/(2*U),M=Canvas->SizeY/(2*U),K=548.f/(2*FluxWorldHalf);
    auto Label=[&](const TCHAR* T,float Y,FLinearColor Color)
    {FluxText(Canvas,T,(C-304)*U,(M+Y)*U,15*U,Color);};
    Label(TEXT("BLUE ICE    /    sprint to glide"),-17,Key::Trail);
    Label(TEXT("Countersteer. Aim to brake."),5,Key::Paper);
    Label(TEXT("H    /    hold near a heat lamp"),28,Key::Warm);
    Label(TEXT("Carry warmth outside for 5s."),51,Key::Paper);
    Label(TEXT("Front slows you 9% and"),74,Key::Paper);
    Label(TEXT("ground troops 21% outdoors."),96,Key::Paper);
    for(const auto& Crossing:Gear.Plan.Lanes)
    {
        for(int S:{-1,1})
        {
            const auto A=Crossing.At(0,S*121.),B=Crossing.At(Length,S*121.);
            HUD->DrawLine((C+220+K*A.Y)*U,(M-K*A.X)*U,(C+220+K*B.Y)*U,(M-K*B.X)*U,Key::Trail,2*U);
        }
    }
    for(const auto& Lamp:Gear.Plan.Consoles)
    {
        const float X=(C+220+Lamp.At.Y*K)*U,Y=(M-Lamp.At.X*K)*U;
        HUD->DrawRect(Key::Dark,X-9*U,Y-9*U,18*U,18*U);
        FluxText(Canvas,TEXT("H"),X,Y-8*U,15*U,Key::Warm,true);
    }
}
}
