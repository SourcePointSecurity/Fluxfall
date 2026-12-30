#include "TideplateStudio.h"
#include "Field.h"
#include "Finish.h"
#if defined(FLUX_TIDEPLATE)
#include "AudioFX.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

namespace Tideplate
{
namespace Shelf
{
using FluxTitle::FRect;
static const FLinearColor Ink(.005f,.013f,.021f,.96f),Card(.018f,.04f,.061f),Hot(.03f,.112f,.136f),
    Paper(.93f,.97f,1.f),Grey(.55f,.72f,.82f),Mint(.24f,.94f,.81f),Gold(1.f,.625f,.24f);
static const TCHAR* Notes[]={
    TEXT("Antler branches on jade."),TEXT("Copper claws on black steel."),
    TEXT("Blue fins on storm glass."),TEXT("Gilded compass on plum.")
};
static const TCHAR* Targets[]={
    TEXT("Glass Hart"),TEXT("Cinder Crab"),TEXT("Monsoon Dragon"),TEXT("All three guardians")
};
struct FPage
{
    AFluxHUD& HUD;
    UCanvas& Canvas;
    const FluxTitle::FPointer& Pointer;
    const float U,X0,Y0;
    FPage(AFluxHUD& H,UCanvas& C,const FluxTitle::FPointer& P):
        HUD(H),Canvas(C),Pointer(P),U(FMath::Min(C.SizeX/1280.f,C.SizeY/720.f)),
        X0((C.SizeX-U*1280.f)*.5f),Y0((C.SizeY-U*720.f)*.5f){}
    void Box(float X,float Y,float W,float H,FLinearColor Color)const
    {
        HUD.DrawRect(Color,X0+X*U,Y0+Y*U,W*U,H*U);
    }
    void Text(const FString& S,float X,float Y,float Size,FLinearColor Color,bool Center=false)const
    {
        FluxText(&Canvas,S,X0+X*U,Y0+Y*U,Size*U,Color,Center);
    }
    void Button(const FRect& Area,const TCHAR* S,FLinearColor Tone)const
    {
        const bool Hover=Area.Has(Pointer.X,Pointer.Y);
        Box(Area.X,Area.Y,Area.W,Area.H,Hover?Hot:Card);
        Box(Area.X,Area.Y,3.f,Area.H,Tone);
        Text(S,Area.Center(),Area.Y+Area.H*.5f-9.f,16.f,Tone,true);
    }
    void Symbol(float X,float Y,int Id,float Scale,FLinearColor Tint)const
    {
        const float S=Scale*U;
        auto Line=[&](float A,float B,float C,float D,float W=1.8f){
            HUD.DrawLine(X0+U*X+A*S,Y0+U*Y+B*S,X0+U*X+C*S,Y0+U*Y+D*S,Tint,W*S);
        };
        for(int Sign:{-1,1}){
            const float T=float(Sign);
            switch(Offset(Id)){
            case 0:
                Line(0,16,6*T,5);Line(6*T,5,4*T,-3);Line(4*T,-3,14*T,-9);
                Line(14*T,-9,15*T,-15);Line(8*T,-6,7*T,-13);
                Line(6*T,5,13*T,1);Line(13*T,1,10*T,6);Line(10*T,6,5*T,8);break;
            case 1:
                Line(2*T,-12,10*T,-8);Line(10*T,-8,15*T,0);Line(15*T,0,9*T,10);
                Line(9*T,10,6*T,0);Line(6*T,0,12*T,4);Line(0,15,5*T,12);
                Line(0,-4,3*T,-1);Line(3*T,-1,0,3);break;
            case 2:
                for(int I=0;I<3;++I){
                    const float J=I*5.f;
                    Line(4*T,-6+J,(15-J*.45f)*T,-13+J);
                    Line((15-J*.45f)*T,-13+J,(16-J*.45f)*T,-9+J);
                    Line((16-J*.45f)*T,-9+J,5*T,-4+J);
                }
                Line(0,15,8*T,8);Line(0,10,0,-14);break;
            default:
                Line(0,16*T,4*T,4*T);Line(4*T,4*T,16*T,0);
                Line(0,16*T,-4*T,4*T);Line(-4*T,4*T,-16*T,0);
                Line(8*T,8,12*T,12);Line(8*T,-8,12*T,-12);break;
            }
        }
    }
};
}

// A card always previews first. The only committing mouse target on this page
// is Apply. Thus paging or dragging across a locked skin cannot equip it.
bool Handle(AField& F,APlayerController& PC,int Gun)
{
    const auto& Mouse=F.Pointer;
    auto Hit=[&](const FluxTitle::FRect& R){return Mouse.Pressed&&R.Has(Mouse.X,Mouse.Y);};
    const bool Swap=Hit(StudioShift)||PC.WasInputKeyJustPressed(EKeys::V)||
        (!F.Rejoin.BlockPad&&PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftThumbstick));
    auto Select=[&](int Pick){
        if(F.StyleView==Pick)return;
        F.StyleView=Pick;F.DisplayStyle(Gun);
        FluxSoundAtGain(F.GetWorld(),13,.42f);
    };
    if(Swap){Select(Switch(F.StyleView,Enamel::Index(F.P,Gun)));return true;}
    if(!Printed(F.StyleView))return false;
    for(int I=0;I<Count;++I)if(Hit(Tile(I))){Select(First+I);return true;}
    return !Hit(Apply)&&(Mouse.Pressed||PC.WasInputKeyJustPressed(EKeys::LeftMouseButton));
}

bool Studio(AFluxHUD& HUD,AField& F,UCanvas& Canvas,int Gun,int Pick)
{
    using namespace Shelf;
    const FPage Page(HUD,Canvas,F.Pointer);
    if(!Printed(Pick)){
        Page.Button(StudioShift,TEXT("L3 / V    Tideplates"),Gold);
        return false;
    }
    const auto& P=*F.P;
    const int Worn=Enamel::Index(&P,Gun);
    const auto& Style=Enamel::Coats[Pick];
    const auto Tone=Enamel::RGB(Style.Detail);
    const bool Open=Enamel::Owned(&P,Pick);
    const float SX=Page.X0/Page.U,SY=Page.Y0/Page.U;
    Page.Box(-SX,-SY,1280+2*SX,120+SY,Ink);
    Page.Box(-SX,117,1280+2*SX,3,Tone);
    Page.Box(-SX,528,1280+2*SX,192+SY,Ink);
    Page.Box(-SX,527,1280+2*SX,2,Tone);
    Page.Text(TEXT("TIDEPLATES"),54,20,31,Paper);
    const FString Weapon=P.Gun(Gun).Name;
    Page.Text(Weapon,55,67,Weapon.Len()>28?16:19,Mint);
    Page.Symbol(452,59,Pick,1.52f,Tone);
    Page.Text(Style.Name,502,23,30,Paper);
    Page.Text(Notes[Offset(Pick)],503,68,17,Grey);
    Page.Text(TEXT("D-pad / Arrows / Wheel    Browse"),928,15,16,Paper);
    Page.Text(TEXT("RS / A D / Mouse    Rotate"),928,47,16,Paper);
    Page.Text(TEXT("B / Tab / RMB    Armory"),928,79,16,Grey);
    Page.Box(49,135,214,33,Ink);
    Page.Text(TEXT("X / Z    3D showroom"),65,142,16,Mint);
    Page.Button(StudioShift,TEXT("L3 / V    Standard skins"),Gold);
    Page.Text(Open?P.Bench.Loan?TEXT("RANGE LOAN"):TEXT("OWNED"):TEXT("LOCKED PREVIEW"),56,541,15,Open?Mint:Gold);
    const auto Desc=Open?FString(TEXT("Raised seals on both sides. The inlay brightens with each shot.")):Requirement(P,Pick);
    Page.Text(Desc,55,563,17,Paper);
    Page.Button(Apply,!Open?TEXT("Locked"):Worn==Pick?TEXT("Equipped"):TEXT("A / Enter    Apply skin"),!Open?Grey:Mint);
    for(int I=0;I<Count;++I){
        const int Id=First+I;
        const auto Area=Tile(I);
        const auto& Swatch=Enamel::Coats[Id];
        const auto Accent=Enamel::RGB(Swatch.Detail);
        const bool Have=Enamel::Owned(&P,Id);
        const bool Here=Id==Pick;
        Page.Box(Area.X,Area.Y,Area.W,Area.H,Here||Area.Has(F.Pointer.X,F.Pointer.Y)?Hot:Card);
        Page.Box(Area.X,Area.Y,Area.W,Here?4:2,Here?Paper:Accent);
        Page.Box(Area.X+12,Area.Y+17,49,49,Enamel::RGB(Swatch.Body));
        Page.Symbol(Area.X+36,Area.Y+41,Id,1.03f,Accent);
        Page.Text(Swatch.Name,Area.X+74,Area.Y+15,19,Here?Paper:Grey);
        Page.Text(Worn==Id?TEXT("EQUIPPED"):Have?TEXT("OWNED"):TEXT("LOCKED"),Area.X+75,Area.Y+46,14,Have?Mint:Gold);
    }
    return true;
}

void Plaque(AFluxHUD& HUD,AField& F,UCanvas& Canvas,int Pick)
{
    using namespace Shelf;
    if(!Printed(Pick)||!F.P)return;
    const FPage Page(HUD,Canvas,F.Pointer);
    const auto& Swatch=Enamel::Coats[Pick];
    const int I=Offset(Pick);
    const auto Tone=Enamel::RGB(Swatch.Detail);
    const auto& P=*F.P;
    Page.Box(48,251,263,309,Ink);
    Page.Symbol(88,295,Pick,1.45f,Tone);
    Page.Text(TEXT("TIDEPLATE"),127,269,14,Tone);
    Page.Text(Swatch.Name,127,291,19,Paper);
    Page.Text(Notes[I],61,338,15,Grey);
    Page.Box(61,372,235,1,Card);
    Page.Text(TEXT("EARN ON THIS OPERATOR"),61,388,14,Tone);
    const int Need=Spec(Pick).Wins;
    Page.Text(FString::Printf(TEXT("Warden wins     %d / %d"),FMath::Clamp(P.BossKills,0,Need),Need),61,413,16,Paper);
    Page.Text(TEXT("OR  /  EXPEDITION"),61,452,14,Tone);
    Page.Text(Targets[I],61,478,16,Paper);
    Page.Text(P.Bench.Loan?TEXT("Range loan only."):TEXT("Cosmetic. No stat change."),61,523,15,Grey);
}
}
#endif
