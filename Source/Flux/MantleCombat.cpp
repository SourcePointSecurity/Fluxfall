#include "MantleWorkshop.h"
#include "Attire.h"
#if defined(FLUX_VICTORY_MANTLES)
#include "ArmorShop.h"
#include "Field.h"
#include "AudioFX.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace VictoryMantles
{
static_assert(int(EAction::Evade)==int(FAttireCombat::Dash)&&
    int(EAction::Load)==int(FAttireCombat::FinishReload)&&
    int(EAction::Invoke)==int(FAttireCombat::Spell)&&
    int(EAction::Defeat)==int(FAttireCombat::Kill));

FString FRelay::Earned(FHistory Current,bool Compact)const
{
    const int Mask=Tracking?NewlyEarned(Entry,Current):0;
    if(!Mask)return {};
    FString Names;
    for(int I=1;I<=Styles;++I)if(Mask&(1<<(I-1))){
        if(!Names.IsEmpty())Names+=TEXT(" + ");
        Names+=ANSI_TO_TCHAR(Spec(I).Name);
    }
    return Compact?TEXT("NEW MANTLE   /   ")+Names:Names+TEXT("   /   Armor Shop > Mantles");
}

void FRelay::Trigger(AField& Field,int32 Event)
{
    if(!Field.P||Field.HP<=0.f||Field.Dead||Field.Clear||!Field.Ready||Field.Menu||Field.Proof.Pending)return;
    const auto& Player=*Field.P;
    const auto& Gear=Player.Attire;
    if(Event<int(EAction::Evade)||Event>int(EAction::Defeat))return;
    if(Event==int(EAction::Defeat)){
        // Only the existing credited kill path emits this action. A duplicated
        // callback for the same takedown cannot prime or consume another link.
        if(Player.Kills<=0||Player.Kills<=LastKill)return;
        LastKill=Player.Kills;
    }
    if(!Gear.MantleMove){if(Link.Pending)Cancel();return;}
    const int32 Id=Ledger(Player).Allowed(Gear.MantleMove);
    const int32 Rank=WornPower(Gear).Rank();
    if(!Id||!Rank){Cancel();return;}
    const auto LinkStatus=Link.Step(Id,EAction(Event),Rank,Field.Age);
    if(LinkStatus==EResult::Idle)return;
    if(LinkStatus==EResult::Ready){
        Last=Id;
        Notice.Reset();NoticeUntil=0;
        FluxSoundAtGain(Field.GetWorld(),Cue(Id,1),.43f);
        return;
    }
    if(!Benefit(Field,Id,Rank)){
        // The sequence is consumed but a full pool has no cooldown penalty.
        Notice=TEXT("No change   /   Ready again");
        NoticeUntil=Field.Age+.92f;
        return;
    }
    Link.Paid(Field.Age);
    ++Payouts;Last=Id;
    const auto& Card=Spec(Id);
    Notice=FString(ANSI_TO_TCHAR(Rank==2?Card.Stronger:Card.Reward));
    NoticeUntil=Field.Age+1.5f;
    FluxSoundAtGain(Field.GetWorld(),Cue(Id,2),.62f);
    if(Field.OutputCab.Applied.Flash>25){
        const auto Light=Tone(Card.Light);
        Field.Flare(Field.GetActorLocation()-FVector(0,0,66),Light,29,.28f,2,2.38f,true);
    }
}

void FRelay::Draw(AFluxHUD& HUD,const AField& Field,UCanvas& Canvas,bool Occupied)const
{
    if(!Field.P||Field.Menu||Field.OutputCab.Applied.Compact||Field.Aim>.46f||
        Field.SpellNoteTime>0||Field.BenchFX.Visible>0||Field.Blades.DropTime>0)return;
    const auto& Player=*Field.P;
    if(Field.BossReportTime>0.f){
        // The Swarm route has no sector sheet. Use its otherwise vacant armor
        // notice slot and leave the Warden's own center report undisturbed.
        if(Field.Practice||!Tracking||Player.BossKills<=Entry.Wardens)return;
        const auto Reward=Earned(Ledger(Player),true);
        if(Reward.IsEmpty())return;
        const float Scale=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
        const float Top=Canvas.SizeY-Scale*(Field.PowerTime>0||Field.Mobility.Launch?296.f:266.f);
        const FLinearColor Gold(1.f,.71f,.32f);
        HUD.DrawRect(FLinearColor(.006f,.017f,.029f,.87f),30*Scale,Top,318*Scale,31*Scale);
        HUD.DrawRect(Gold,30*Scale,Top,3*Scale,31*Scale);
        FluxText(&Canvas,Reward,39*Scale,Top+5*Scale,15*Scale,Gold);
        return;
    }
    if(!Last)return;
    if(Ledger(Player).Allowed(Player.Attire.MantleMove)!=Last)return;
    const bool Primed=Link.Live(Last,Field.Age);
    if((!Primed&&(Field.Age>=NoticeUntil||Notice.IsEmpty()))||!WornPower(Player.Attire).Rank())return;
    const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    const float X=30*U;
    const float Y=Canvas.SizeY-U*((Field.PowerTime>0||Field.Mobility.Launch?296.f:266.f)+(Occupied?35.f:0.f));
    const auto& Card=Spec(Last);
    const auto Hue=FMath::Lerp(Tone(Card.Light),FLinearColor::White,.26f);
    const float Remaining=FMath::Max(0.f,Link.FinishAt-Field.Age);
    const FString Caption=Primed?
        FString::Printf(TEXT("%s   /   %s   %.1f s"),ANSI_TO_TCHAR(Card.Technique),ANSI_TO_TCHAR(Card.Cue),Remaining):Notice;
    HUD.DrawRect(FLinearColor(.006f,.017f,.029f,.87f),X,Y,318*U,31*U);
    HUD.DrawRect(Hue,X,Y,3*U,31*U);
    if(Primed)HUD.DrawRect(Hue,X,Y+29*U,318*U*FMath::Clamp(Remaining/Window,0.f,1.f),2*U);
    FluxText(&Canvas,Caption,X+9*U,Y+5*U,(Caption.Len()>32?14.f:15.f)*U,Hue);
}
}
#endif
