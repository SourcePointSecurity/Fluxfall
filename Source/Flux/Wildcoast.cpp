#include "Wildcoast.h"
#include "Field.h"
#include "AudioFX.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"

namespace Wildcoast
{
void Forecast(int Kind,FLinearColor& Sun,FLinearColor& Bounce,float& Lux)
{
    static const FLinearColor Keys[]={{1,.54f,.31f},{.78f,.91f,1},{1,.92f,.67f},{1,.73f,.47f},{.74f,.83f,1},{1,.93f,.81f}};
    static const FLinearColor Rims[]={{.32f,.375f,.59f},{.22f,.54f,.68f},{.13f,.61f,.67f},{.56f,.41f,.37f},{.36f,.39f,.64f},{.38f,.58f,.66f}};
    constexpr float Levels[]={.93f,1.02f,1.12f,1.08f,.86f,1.04f};
    Sun=Keys[Kind];Bounce=Rims[Kind];Lux=Levels[Kind];
}

void TintDeck(int Kind,FLinearColor* Palette)
{
    // Same order as FluxArena::Paint. Bound to 16 entries in Arena.cpp.
    enum : int { Carbon,Steel,Deck,Hull,Enamel,Stripe,Panel,Bark,Leaf,Frond,Beacon,Lamp,Mist,Dust,Inlay,Lumen };
    constexpr uint32 RGB[Regions][10]={
        {0x282032,0x453948,0x615052,0x9b493a,0xe8c594,0xdd693b,0x4a3c4a,0x453337,0x8e4531,0xe8983f},
        {0x192938,0x2b4853,0x547286,0x578e95,0xdbeccc,0xf8af57,0x355567,0x796053,0x1b6857,0x89bf69},
        {0x123542,0x225463,0xddbb7a,0x2f9596,0xffe5b5,0xef6c50,0xb09255,0x74402b,0x175c48,0x62b16a},
        {0x3e2840,0x6e3d40,0xc89159,0xbe6737,0xfed59e,0x248e89,0xb07749,0x763f34,0x3a714e,0xb4b454},
        {0x0f182b,0x2e3b58,0x376352,0x254a82,0xf8e7be,0xea6242,0x213b46,0x153a31,0x28564b,0x4a8b67},
        {0x1e2c34,0x394343,0x768047,0x7e6648,0xeedba5,0xe69b43,0x665741,0x543b2c,0x375934,0x9da343}
    };
    for(int I=Carbon;I<=Frond;++I)
    {
        const uint32 V=RGB[Kind][I];
        Palette[I]=FLinearColor::FromSRGBColor(FColor((V>>16)&255,(V>>8)&255,V&255));
    }
    static const FLinearColor Neon[]={{3.1f,.29f,.041f},{.13f,1.55f,2.17f},{.14f,1.63f,1.51f},{.08f,1.43f,1.27f},{.12f,.92f,2.56f},{.7f,1.71f,.42f}};
    Palette[Beacon]=Neon[Kind];Palette[Lumen]=Neon[Kind]*.69f;
    Palette[Lamp]=Kind==Cinder?FLinearColor(2.95f,.76f,.048f):FLinearColor(2.11f,1.21f,.38f);
    Palette[Inlay]=Palette[Stripe]*.78f;
    Palette[Mist]=Palette[Enamel]*1.04f;Palette[Dust]=Palette[Frond]*1.12f;
}

FString FStage::Status()const
{
    const FString RegionLabel=ANSI_TO_TCHAR(Wildcoast::Names[SitesPlan.Kind()]);
    if(Run.Done()&&Run.Need(LastKills)==0)return RegionLabel+TEXT("  /  Exit ring to recharge");
    if(Run.Done())return FString::Printf(TEXT("%s   /   %d kills to recharge"),*RegionLabel,Run.Need(LastKills));
    return FString::Printf(TEXT("%s    /    Wells %d / 3    + shield at 3"),*RegionLabel,Run.Paid());
}

void FStage::Touch(AField& P,float Dt)
{
    if(!P.P||P.Dead||P.Clear||P.HP<=0||!P.Ready||P.Menu||P.Chart||P.Practice||P.Proof.Active||
        P.Automation||P.Wait>0||P.Trek.Choosing(P)||P.ConfirmQuit||!(Dt>0))return;
    Time+=FMath::Min(Dt,.1f);
    LastKills=P.P->Kills;
    Crossings.Visit(P,Dt);
    const int Node=SitesPlan.Cell(P.GetActorLocation());
    const EEvent Event=Run.Advance(Node,Time,LastKills,P.Evade>0);
    if(Event==None||Node<0||Event==Closed)return;
    auto& Mana=P.Magic.Mana;
    const float FullHP=P.P->MaxHP();
    const FVector At=SitesPlan.Wells[Node]+FVector(0,0,24);
    FString Title;
    int Cue=944;
    FLinearColor Color(.14f,.85f,1.f);
    switch(Event)
    {
    case Alarm:
        Title=TEXT("WELL CHARGING   /   Leave the ring or dodge the pulse");
        Cue=42;Color=FLinearColor(1,.54f,.05f);break;
    case Drain:
        Mana=FMath::Max(0.f,Mana-12.f);
        Title=TEXT("SURGE   /   Mana drained");Cue=34;Color=FLinearColor(1,.13f,.02f);break;
    case Avoid:
        Title=TEXT("SURGE EVADED");Cue=37;break;
    case Arrived:case Circuit:
    {
        Mana=FMath::Min(P.Magic.MaxMana,Mana+22.f);
        switch(SitesPlan.Kind())
        {
        case Cinder:P.Pulse=FMath::Max(0.f,P.Pulse-4.f);Title=TEXT("Nova -4s");break;
        case Water:P.Heal=FMath::Max(0.f,P.Heal-4.f);Title=TEXT("Heal -4s");break;
        case Island:P.HP=FMath::Min(FullHP,P.HP+.09f*FullHP);Title=TEXT("Health +9%");break;
        case Desert:P.DashCD=0;Title=TEXT("Dodge ready");break;
        case Stadium:P.HeroCD=FMath::Max(0.f,P.HeroCD-5.f);Title=TEXT("Hero -5s");break;
        case Hills:P.Pets.Cooldown=FMath::Max(0.f,P.Pets.Cooldown-5.f);Title=TEXT("Pet -5s");break;
        }
        if(Event==Circuit){
            P.Shield=FMath::Max(P.Shield,.29f*FullHP);Cue=945;
            Title+=TEXT("   /   Shield raised");
        }
        Title=FString::Printf(TEXT("WELL %d/3    +22 mana    %s"),Run.Paid(),*Title);
        break;
    }
    default:return;
    }
    if(P.ToastTime<=0)P.Message(Title,Cue);
    else FluxWorldSound(P.GetWorld(),Cue,At,.45f,2450.f);
    P.Flare(At,Color,Event==Circuit?530.f:316.f,.33f,1,1.46f,true);
}

void Visit(AField& P,float Dt)
{
    if(auto* Scene=Find(P.GetWorld()))Scene->Touch(P,Dt);
}
}

