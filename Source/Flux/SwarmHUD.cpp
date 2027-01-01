#include "Field.h"
#include "Swarm.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace SwarmHud
{
static const TCHAR* Pattern(int32 Index)
{
    constexpr const TCHAR* Names[]={TEXT("RUSH"),TEXT("CROSSFIRE"),TEXT("SIEGE"),TEXT("HIGH WING"),TEXT("BACKLINE")};
    static_assert(UE_ARRAY_COUNT(Names)==Endless::Kinds);
    return Names[Endless::Limit(Index,Endless::Kinds-1)];
}
}

FString FSwarmRun::Status(const AField& F)const
{
    if(F.Clear)return FString::Printf(TEXT("CLEARED    /    +%d ALLOY"),Gift);
    if(F.Dead)return TEXT("RETRY   /   KIT RETAINED");
    if(Clock.Rest)
    {
        if(Choice==1)return TEXT("FIELD DRESSING   /   TAKEN");
        if(Choice==2)return TEXT("QUICK CHARGE   /   TAKEN");
        return FString::Printf(TEXT("RESUPPLY   /   %.1f s"),Clock.Left);
    }
    if(Linked)return FString::Printf(TEXT("GUARD LINK   /   %.1f s"),GuardTime);
    if(Pending&&Chief)return F.HasBoss?TEXT("WARDEN APPROACHING"):TEXT("BOSS APPROACHING");
    if(F.Opening.Siege.Enabled)
    {
        const int Round=3*Clock.Surge+1+FMath::Min(2,Clock.Issued/(FluxSiege::Front(District)/3));
        return FString::Printf(TEXT("SWARM %d/9   /   %d LEFT"),Round,F.Left+F.Bots.Num()+int32(F.BossPending));
    }
    return FString::Printf(TEXT("SWARM %d/3   /   %d LEFT"),Clock.Surge+1,
        F.Left+F.Bots.Num()+int32(F.BossPending));
}

void FSwarmRun::Draw(AFluxHUD& Hud,AField& F,UCanvas* Canvas)const
{
    if(!Canvas||!Active(F))return;
    const float Unit=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float Center=Canvas->SizeX*.5f;
    const FLinearColor Aqua(.18f,.98f,.87f),Gold(1,.58f,.17f),White(.91f,.96f,1),Grey(.66f,.77f,.82f);
    auto Label=[&](const FString& Text,float X,float Y,float Points,FLinearColor Tint,bool Middle=false)
    {
        FluxText(Canvas,Text,X*Unit,Y*Unit,Points*Unit,Tint,Middle);
    };
    const bool Tiny=F.OutputCab.Applied.Compact!=0;
    Label(Status(F),48,65,14,Clock.Rest?Aqua:Gold);
    if(!Tiny)
    {
        FString Detail;
        if(Linked)Detail=TEXT("Stun or cut the link");
        else if(Clock.Rest)Detail=Choice?TEXT("Next surge inbound"):TEXT("Walk to a supply");
        else if(Clock.Finale)Detail=F.HasBoss?TEXT("WARDEN  /  ESCORT"):TEXT("BOSS  /  ESCORT");
        else if(Flight.Pending())Detail=FString::Printf(TEXT("%s  /  %d INBOUND"),SwarmHud::Pattern(Kind),Flight.Left());
        else Detail=FString::Printf(TEXT("%s  /  %d ON FIELD"),SwarmHud::Pattern(Kind),F.Bots.Num());
        if(F.Dead||F.Clear)Detail=FString::Printf(TEXT("BEST CLEAR   %d"),F.P->SwarmBest);
        Label(Detail,48,88,14,Grey);
    }
    if(F.ChallengeTier>0)Label(FString::Printf(TEXT("T%d"),F.ChallengeTier),260,Tiny?65:88,14,Aqua);
    if(!Resting(F)||!Placed||Choice||F.Clear||F.Dead||F.Menu||F.Wait>0||F.SaveFail)return;
    // No interaction button or modal pause. Confine this key to the short
    // empty-arena interval, beneath the existing kill / loot ribbon.
    const float X=Center/Unit;
    auto Box=[&](float Left,float Y,float W,float H,FLinearColor Ink)
    {Hud.DrawRect(Ink,Left*Unit,Y*Unit,W*Unit,H*Unit);};
    Box(X-204,157,408,67,FLinearColor(.004f,.011f,.019f,.94f));
    Box(X-204,157,204,3,Aqua);Box(X,157,204,3,Gold);
    Label(TEXT("Walk to one supply or continue"),X,162,14,White,true);
    Label(TEXT("+   FIELD DRESSING"),X-102,182,15,Aqua,true);
    Label(TEXT("Health + shield"),X-102,202,13,Grey,true);
    Label(TEXT("QUICK CHARGE"),X+102,182,15,Gold,true);
    Label(TEXT("Mag + mana + cooldowns"),X+102,202,13,Grey,true);
    Box(X-204,223,408*Clock.Left/6.5f,2,White);
}
