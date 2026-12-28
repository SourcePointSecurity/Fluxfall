#include "Spillway.h"
#include "FieldPrizes.h"
#include "Field.h"

void SpillwayLoot::Claim(AField& F,int32 Clean,FVector At)
{
 if(!FieldPrizes::Room(F)||!F.Spillway.Owner.IsValid()||At.ContainsNaN()||
    F.P->JourneyId!=1||!Sliprace::Offered(F.P->CampaignSeed,F.P->Wave)||
    F.Spillway.Run.Stage!=Sliprace::EStage::Done||F.Spillway.Run.Count()!=Clean)return;
 FieldPrizes::FAward Prize;
 if(!FieldPrizes::Grant(*F.P,true,Clean,Prize))return;
 FieldPrizes::Announce(F,Prize,At,Clean==3?TEXT("SLIPRACE    /    PERFECT    3 OF 3"):TEXT("SLIPRACE    /    2 OF 3"));
 F.Store();
}
