#include "StageRecovery.h"
#include "Field.h"
#include "SignalPlan.h"
#include "BasinPlan.h"
#include "TheatrePlan.h"
#include "PassagePlan.h"
#include "WatchPlan.h"

namespace StageRecovery
{
bool Staged(const AField& F)
{
    return F.Lantern.Active()||F.Estuary.Active()||F.Opera.Active()||F.Passage.Active()||F.Redoubt.Active();
}

FPosts For(const AField& F,const FHostile& B)
{
    // Only guards that the mission owns can receive a post. A missing
    // room, retired ticket, untagged bot or anchored boss never falls
    // through into the ordinary district perimeter search.
    if(B.Boss()||B.CrownFight)return {};
    if(F.Redoubt.Active())
    {
        const auto* S=WatchPlan::Read(F.GetWorld());
        const int Lane=B.Breach.Door;
        if(S&&S->Id==F.Redoubt.Venue()&&Lane>=0&&Lane<4)
            return {S->Spawn+2*Lane,2,0,1+S->Id*4+Lane,&S->Flank[Lane]};
    }
    else if(B.VaultGuard<0)return {};
    else if(F.Lantern.Active())
    {
        const auto* S=SignalPlan::Read(F.GetWorld());
        const int Level=F.Lantern.Ticket.Stage;
        if(S&&Level>=0&&Level<3)return {S->Spawn+2*Level,2,B.VaultGuard%2,20+Level,nullptr,Level==2};
    }
    else if(F.Estuary.Active())
    {
        const auto* S=BasinPlan::Read(F.GetWorld());
        const int Area=F.Estuary.Area;
        if(S&&EstuaryBook::Ward(Area))return {S->Ward[Area].Spawn,4,B.VaultGuard%4,30+Area};
    }
    else if(F.Passage.Active())
    {
        const auto* S=PassagePlan::Read(F.GetWorld());
        const int Room=F.Passage.Ticket.Room;
        if(S&&S->Id==F.Passage.Venue()&&(Room==1||Room==2))
            return {Room==1?S->Spawn:S->FinalSpawn,6,B.VaultGuard%6,40+S->Id*2+Room};
    }
    else if(F.Opera.Active())
    {
        const auto* S=TheatrePlan::Read(F.GetWorld());
        const int House=F.Opera.House;
        if(S&&S->Variant==F.Opera.Venue()&&House>=0&&House<4)return {S->Spawn[House],6,B.VaultGuard%6,60+S->Variant*4+House};
    }
    return {};
}
}
