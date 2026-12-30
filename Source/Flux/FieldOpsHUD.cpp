#include "FieldOps.h"
#include "HudLayout.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

namespace FoundryHUD
{
static const FLinearColor Ink(.004f,.012f,.023f,.966f),Panel(.021f,.043f,.068f,.98f),
   Paper(.96f,.99f,1),Grey(.58f,.73f,.83f),Cyan(.11f,.9f,1),Gold(1,.59f,.105f),Red(1,.19f,.16f);
struct FScreen
{
    AFluxHUD* HUD;
    UCanvas* Canvas;
    float U,C,M;
    FScreen(AFluxHUD* H,UCanvas* S):HUD(H),Canvas(S)
    {
        U=FMath::Min(S->SizeX/1280.f,S->SizeY/720.f);
        C=S->SizeX*.5f/U;M=S->SizeY*.5f/U;
    }
    void Box(float X,float Y,float W,float H,FLinearColor Tint)const
    {
        HUD->DrawRect(Tint,X*U,Y*U,W*U,H*U);
    }
    void Label(FString T,float X,float Y,float Size,FLinearColor Tint,bool Mid=false)const
    {
        FluxText(Canvas,T,X*U,Y*U,Size*U,Tint,Mid);
    }
};
static FString Bearing(const AField& F,FVector Target)
{
    const auto D=Target-F.GetActorLocation();
    const double Relative=FMath::UnwindDegrees(D.Rotation().Yaw-F.GetControlRotation().Yaw);
    const TCHAR* Heading=FMath::Abs(Relative)>138.?TEXT("BEHIND"):Relative>28.?TEXT("RIGHT"):
        Relative< -28.?TEXT("LEFT"):TEXT("AHEAD");
    return FString::Printf(TEXT("%s  %dm"),Heading,int32(FMath::CeilToInt(D.Size2D()*.01)));
}
}

void FFieldOps::Chart(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
    using namespace FoundryHUD;
    using namespace Ironwork;
    if(!Regular(F)||F.TrailHunt.Details)return;
    const FScreen S(HUD,Canvas);
    const float C=S.C,M=S.M;
    const bool Busy=Heat.Busy();
    if(!Panel)
    {
        if(Busy&&F.Sluice.Ground(F))
        {
            const float Scale=548.f/(FluxWorldHalf*2.f),X=C+220+Center.Y*Scale,Y=M-Center.X*Scale;
            S.Box(X-10,Y-10,20,20,Ink);
            S.Label(TEXT("F"),X,Y-9,16,Gold,true);
        }
        S.Label(Busy?TEXT("Y / C    Active hold"):Paid(F)?TEXT("Y / C    Banked"):
            TEXT("Y / C    Foundry hold"),C-298,M+245,16,Gold);
        return;
    }
    S.Box(0,0,C*2,M*2,FLinearColor(.002f,.004f,.007f,.86f));
    S.Box(C-436,M-255,872,510,Ink);S.Box(C-436,M-255,872,4,Gold);
    const float L=C-396,T=M-226;
    S.Label(TEXT("FOUNDRY HOLD"),L,T,32,Paper);
    S.Label(FString::Printf(TEXT("SECTOR %03d     /     OPTIONAL"),F.P->Wave),C+167,T+9,16,Gold);
    if(!Busy&&(!Eligible(F)||!Ready))
    {
        FString Status;
        if(Paid(F))Status=FString::Printf(TEXT("Heat %d already banked here. One payout per district."),F.P->FoundryTier);
        else if(Heat.Phase==EPhase::Miss)Status=TEXT("This attempt ended. Try again on redeploy.");
        else if(F.Courier.Running())Status=TEXT("Finish the courier run first.");
        else if(!Eligible(F))Status=TEXT("Requires at least four opponents remaining before the boss.");
        else Status=TEXT("No safe floor for the press here.");
        S.Label(Status,L,T+131,20,Paper);
        S.Label(TEXT("The hold never extends the horde or delays a boss."),L,T+177,17,Grey);
        S.Label(TEXT("B / ESC    Back to map"),L,T+410,17,Cyan);
        return;
    }
    const auto Hint=Busy?FString::Printf(TEXT("HEAT %d    /    %.1fs    /    %s    /    %s"),Heat.Round,Heat.Time,
        Stoke?TEXT("STOKE"):TEXT("GUARD"),*Bearing(F,Center)):
        FString::Printf(TEXT("Choose a mode for all three heats.    Press   /   %s"),*Bearing(F,Center));
    S.Label(Hint,L,T+52,18,Cyan);
    S.Label(TEXT("Stay in the ring. Defeat nearby foes or hit a linked target to break its siphon."),L,T+93,17,Paper);
    S.Label(TEXT("Avoid the striped half when it turns red. Overheating or running out of time loses your stake."),L,T+117,16,Grey);
    S.Label(TEXT("After each heat, step into BLUE to bank or AMBER to risk the full payout."),L,T+148,17,Paper);
    S.Label(TEXT("Wait to bank. A thinning horde auto-banks. Starting a courier run forfeits this hold."),L,T+171,16,Grey);
    for(int I=0;I<3;++I)
    {
        const float X=L+I*268;
        S.Box(X,T+212,254,63,FoundryHUD::Panel);
        S.Label(FString::Printf(TEXT("HEAT %d   /   %d %s"),I+1,Required(I+1),I==2?TEXT("STOPS"):TEXT("STOP")),X+12,T+219,15,Gold);
        S.Label(FString::Printf(TEXT("%d alloy   %d gun XP%s"),Alloy(I+1,Stoke),Mastery(I+1),
            I==2?TEXT("  + gear"):TEXT("")),X+12,T+243,15,Paper);
    }
    for(int I=0;I<2;++I)
    {
        const bool Pick=bool(I)==(Busy?Confirm:Stoke);
        const auto Tint=I?(Busy?Red:Gold):Cyan;
        const float X=L+I*402;
        S.Box(X,T+297,388,85,FoundryHUD::Panel);
        if(Pick)S.Box(X,T+297,388,5,Tint);
        const TCHAR* Caption=Busy?(I?TEXT("ABANDON"):TEXT("RESUME")):(I?TEXT("STOKE"):TEXT("GUARD"));
        S.Label(FString(Pick?TEXT(">  "):TEXT("   "))+Caption,X+14,T+312,20,Pick?Tint:Grey);
        S.Label(Busy?(I?TEXT("Forfeit all unbanked charge."):TEXT("Return to the press.")):
            (I?TEXT("+45% reload rate    +20% charge and alloy"):TEXT("20% less incoming damage in the ring.")),
            X+16,T+341,15,Paper);
        if(!Busy&&I)S.Label(TEXT("Take 15% more damage inside."),X+16,T+360,14,Red);
    }
    S.Label(TEXT("D-PAD / ARROWS    Choose        A / SPACE    Confirm        B / ESC    Map"),L,T+411,17,Paper);
}

void FFieldOps::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
    using namespace FoundryHUD;
    using namespace Ironwork;
    if(!HUD||!Canvas||F.Menu||F.Wait>0||F.Dead||F.Clear||!F.Ready||F.Practice||F.Proof.Active)return;
    const bool Intro=F.Age<6.5f&&F.P->Wave<=2&&Eligible(F);
    if(!Heat.Busy()&&Notice<=0&&!Intro)return;
    const FScreen S(HUD,Canvas);
    const auto Layout=CampaignHud::Measure(F);
    const bool Beside=Layout.SideHold;
    const float X=2*S.C-(Beside?392:328),Y=float(Layout.HoldTop);
    const float W=Beside?198.f:298.f,Bar=W-27.f;
    auto Line=[&](const FString& Text,float Left,float Top,float Size,FLinearColor InkColor)
    {
        const float Start=Beside&&Left-X>140.f?X+93.f:Left;
        const float Room=X+W-7-Start;
        const float Fit=Size*FMath::Min(1.f,Room/FMath::Max(1.f,FluxTextWidth(Text,Size)));
        S.Label(Text,Start,Top+(Size-Fit)*.5f,Fit,InkColor);
    };
    if(!Heat.Busy())
    {
        const auto Accent=Intro?Gold:Banks?Cyan:Red;
        S.Box(X,Y,W,51,Ink);
        Line(Intro?TEXT("OPTIONAL   /   FOUNDRY HOLD"):Banks?TEXT("FOUNDRY BANKED"):TEXT("HOLD ENDED"),X+13,Y+5,15,Accent);
        Line(Intro?FString(TEXT("RIGHT / M    Map    >    Y / C")):Banner,X+13,Y+27,14,Paper);
        return;
    }
    const bool Offer=Heat.Phase==EPhase::Offer;
    const bool Travel=Heat.Phase==EPhase::Travel;
    const bool Live=Heat.Vent(),Hot=Live&&((F.GetActorLocation()-Center)|Axis)*Heat.Side()>0.;
    const auto Accent=Hot||Heat.Temp>=80?Red:Offer||Pulse>0?Cyan:Gold;
    S.Box(X,Y,W,99,Ink);
    S.Box(X,Y,3,99,Accent);
    Line(FString::Printf(TEXT("%d/3   %s   %.1fs"),Heat.Round,Stoke?TEXT("STOKE"):TEXT("GUARD"),Heat.Time),X+13,Y+7,16,Accent);
    S.Box(X+13,Y+31,Bar,4,FoundryHUD::Panel);
    S.Box(X+13,Y+31,Bar*(Offer?1.f:Heat.Progress/Target(Heat.Round)),4,Cyan);
    if(Offer)
    {
        Line(FString::Printf(TEXT("BANK   %d"),Alloy(Heat.Stake,Stoke)),X+13,Y+40,15,Cyan);
        Line(FString::Printf(TEXT("RISK   %d"),Alloy(Heat.Stake+1,Stoke)),X+147,Y+40,15,Gold);
        const TCHAR* Action=!Heat.Released?TEXT("Step clear to arm both pads"):
            Heat.Selected<0?TEXT("Banking now"):Heat.Selected>0?TEXT("Risking all"):
            nullptr;
        if(Action)Line(Action,X+13,Y+64,15,Grey);
        else
        {
            Line(Bearing(F,Socket(-1)),X+13,Y+63,14,Paper);
            Line(Bearing(F,Socket(1)),X+147,Y+63,14,Paper);
        }
        S.Box(X+13,Y+88,Bar*Clamp(Heat.Hold/Dwell,1.f),4,Heat.Selected>0?Gold:Cyan);
    }
    else if(Travel)
    {
        Line(FString(TEXT("PRESS    /    "))+Bearing(F,Center),X+13,Y+40,16,Paper);
        Line(Beside?TEXT("Enter ring  /  Map + Y or C"):TEXT("Enter ring     /     Map + Y or C to exit"),X+13,Y+65,14,Grey);
    }
    else
    {
        Line(FString::Printf(TEXT("STOPS %d/%d   HEAT %d%%"),Heat.Proof,Required(Heat.Round),FMath::FloorToInt(Heat.Temp)),
            X+13,Y+40,15,Paper);
        FString Message;
        if(!Reached)Message=FString(TEXT("Re-enter   /   "))+Bearing(F,Center);
        else if(Hot)Message=TEXT("LEAVE RED STRIPES");
        else if(Tell>0)Message=FString::Printf(TEXT("Break %s link     %.1fs"),
            Job==EJob::Ram?TEXT("ram"):Job==EJob::Sapper?TEXT("sapper"):TEXT("flank"),Tell);
        else if(Pulse>0)Message=TEXT("Siphon severed    /    cooling");
        else if(Heat.Warn())Message=TEXT("Vent incoming    /    avoid stripes");
        else Message=Heat.Proof<Required(Heat.Round)?TEXT("Defeat a foe or break a link"):TEXT("Keep fighting inside the ring");
        Line(Message,X+13,Y+62,15,Hot?Red:Grey);
        S.Box(X+13,Y+87,Bar,4,FoundryHUD::Panel);
        S.Box(X+13,Y+87,Bar*Heat.Temp*.01f,4,Heat.Temp<60?Gold:Red);
    }
    auto Pin=[&](FVector Spot,FString Text,FLinearColor Color,float Wide)
    {
        const FVector D=Spot-F.GetPawnViewLocation();
        if(D.Size2D()<=159.||(D.GetSafeNormal()|F.GetControlRotation().Vector())<.31||
           F.GetWorld()->LineTraceTestByChannel(F.GetPawnViewLocation(),Spot,ECC_Visibility,
            FCollisionQueryParams(NAME_None,false,&F)))return;
        const auto At=HUD->Project(Spot);
        const float A=At.X/S.U,B=At.Y/S.U;
        if(At.Z<=0||A<74||A>2*S.C-74||B<136||B>2*S.M-144||
           (FMath::Abs(A-S.C)<85&&FMath::Abs(B-S.M)<64))return;
        S.Box(A-Wide,B-11,Wide*2,23,Ink);
        S.Label(Text,A,B-8,14,Color,true);
    };
    if(Offer)
    {
        Pin(Socket(-1)+FVector(0,0,147),TEXT("BANK"),Cyan,33);
        Pin(Socket(1)+FVector(0,0,147),TEXT("RISK ALL"),Gold,43);
    }
    if(!Reached)Pin(Center+FVector(0,0,192),TEXT("FOUNDRY"),Gold,48);
}
