#include "Outlands.h"
#include "OutlandsPrivate.h"
#include "Field.h"

namespace Outland
{
const TCHAR* LineName(int32 Id)
{
    static const TCHAR* Names[]={
        TEXT("Rime Express"),TEXT("Windward Mail"),TEXT("Kite String"),TEXT("Eel Runner"),
        TEXT("Aurora Post"),TEXT("Glasswing"),TEXT("Copper Haul"),TEXT("Siren Mail"),
        TEXT("Rose Packet"),TEXT("Starbound")
    };
    static_assert(UE_ARRAY_COUNT(Names)==Lines::Count);
    return Lines::ValidLine(Id)?Names[Id]:TEXT("Lantern Lines");
}

bool CanDispatch(const AField& F,const FState& S)
{
    return !S.Dispatch.Active()&&!S.BossUp&&!S.Swarm.Active()&&!S.Roll.Active()&&!S.Loaded&&S.Hunted<0&&!S.Freight.Active()&&
        !S.Rival.Running&&!S.Vault.Active()&&!(S.Site==Home&&Stronghold(*F.P))&&
        Lines::CanCollect(S.Site,F.P->OutlandsLines,F.P->OutlandsTaken);
}

void QueueShipment(FState& S)
{
    S.Dispatch={};
    S.Dispatch.Phase=EDispatch::Collect;
    S.Marked=S.LastGoal=INDEX_NONE;
    S.Focus=S.Site;
    S.Hold=0.f;
    S.Front=INDEX_NONE;
    S.Squall=15.f;
    S.Notice=0.f;
}

void PauseShipment(FState& S)
{
    if(!S.Dispatch.Active())return;
    S.Dispatch={};
    S.Focus=S.Site;
    S.LastGoal=INDEX_NONE;
    S.GuardTime=FMath::Max(4.f,S.GuardTime);
    S.Breath=FMath::Max(4.f,S.Breath);
    S.Receipt=TEXT("Delivery paused   /   Collect again at the last stamped dock");
    S.Notice=4.f;
}

void LandShipment(const AField& F,FState& S,int32 From)
{
    if(!Lines::CanArrive(From,S.Site,S.EnteredFrom,F.P->OutlandsLines,F.P->OutlandsTaken))return;
    switch(Lines::Stage(S.Site))
    {
    case 1:S.Dispatch.Phase=EDispatch::Recover;break;
    case 2:S.Dispatch.Phase=EDispatch::Relay;break;
    case 3:S.Dispatch.Phase=EDispatch::Storm;break;
    case 4:S.Dispatch.Phase=EDispatch::Final;break;
    default:return;
    }
    S.Focus=S.Site;
}

FString LineAdvice(const AField& F,int32 Id)
{
    const auto& P=*F.P;
    const int32 Line=Lines::Route(Id),Root=Lines::Site(Line,0);
    const int32 Count=Lines::Recorded(Line,P.OutlandsLines);
    const auto* Name=LineName(Line);
    if(Count==Lines::Stops)return FString::Printf(TEXT("%s   /   Complete   /   +12%% arrival shield"),Name);
    const int32 From=Lines::Resume(Line,P.OutlandsLines,P.OutlandsTaken);
    if(From<0)return FString::Printf(TEXT("%s   /   Secure %s to start"),Name,AreaName(Root,P.OutlandsReach));
    const int32 End=Lines::Site(Line,Lines::Stops-1);
    return FString::Printf(TEXT("%s   /   %c%d to %c%d   /   %s at %s"),Name,
        TCHAR('A'+Root/Width),1+Root%Width,TCHAR('A'+End/Width),1+End%Width,Count?TEXT("Resume"):TEXT("Start"),AreaName(From,P.OutlandsReach));
}

FString DispatchTitle(const FState& S)
{
    return FString::Printf(TEXT("%s    %d / 5"),LineName(Lines::Route(S.Site)),Lines::Stage(S.Site)+1);
}

FString DispatchHint(const FState& S)
{
    const auto& Cargo=S.Dispatch;
    switch(Cargo.Phase)
    {
    case EDispatch::Collect:return TEXT("Stand by the dock mast to collect the case.");
    case EDispatch::Transit:
    {
        const int32 To=Lines::Advance(S.Site);
        return FString::Printf(TEXT("Use the %s to %s."),Ferry(S.Site,Toward(S.Site,To))?TEXT("ferry"):TEXT("gate"),AreaName(To,S.Reach));
    }
    case EDispatch::Recover:return Cargo.Started?TEXT("Pick up the loose signal core."):TEXT("Reach the dock to locate the lost core.");
    case EDispatch::Relay:return Cargo.Started?
        FString::Printf(TEXT("Hold within 8 m   /   %.1f s   /   Block shots to help"),FMath::Max(0.f,8.f-Cargo.Hold)):
        TEXT("Reach the dock to defend its relay.");
    case EDispatch::Storm:return Cargo.Started?TEXT("Aim at the blue light. Dodge ground strikes."):TEXT("Go to the dock to redirect the storm.");
    case EDispatch::Final:return Cargo.Started?TEXT("Bring down the quartermaster."):TEXT("Reach the dock and draw out the quartermaster.");
    case EDispatch::Return:return TEXT("Return the case to the dock mast.");
    default:return {};
    }
}

FString DispatchTag(const FState& S)
{
    if(!S.Dispatch.Started)return S.Dispatch.Phase==EDispatch::Collect?TEXT("Collect case"):TEXT("Line dock");
    switch(S.Dispatch.Phase)
    {
    case EDispatch::Recover:return TEXT("Signal core");
    case EDispatch::Relay:return TEXT("Relay");
    case EDispatch::Storm:return TEXT("Storm light");
    case EDispatch::Final:return TEXT("Quartermaster");
    default:return TEXT("Line dock");
    }
}

float DispatchFill(const FState& S)
{
    const auto& D=S.Dispatch;
    const float Total=D.Phase==EDispatch::Relay?8.f:D.Phase==EDispatch::Storm?2.4f:1.2f;
    return D.Carrying()?1.f:FMath::Clamp(D.Hold/Total,0.f,1.f);
}

FVector DispatchPoint(const FState& S)
{
    const auto& D=S.Dispatch;
    if(D.Started&&(D.Phase==EDispatch::Recover||D.Phase==EDispatch::Final||D.Phase==EDispatch::Storm))
        return D.Signal;
    return S.Marker[Depot].Pos;
}
}
