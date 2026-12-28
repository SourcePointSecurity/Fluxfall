#include "DungeonTrail.h"
#include "DungeonRecord.h"
#include "Progress.h"
#include "SummitRules.h"
#include "AuroraBook.h"

static_assert(AuroraRoute::Count==AuroraBook::Vaults);

int FDungeonTrail::Wins(const UFluxSave& P,int Zone)
{
 return AuroraRoute::Valid(Zone)&&P.DungeonReceipts.IsValidIndex(Zone)?
  FMath::Max(0,P.DungeonReceipts[Zone]):0;
}

const FDungeonRecord* FDungeonTrail::Checkpoint(const UFluxSave& P,int Zone)
{
 if(P.JourneyId!=1||!AuroraRoute::Valid(Zone)||!P.DungeonStops.IsValidIndex(Zone))return nullptr;
 const auto& Record=P.DungeonStops[Zone];
 return AuroraRoute::ValidRun(Record,Wins(P,Zone))?&Record:nullptr;
}

void FDungeonTrail::Repair(UFluxSave& P)
{
 if(P.JourneyId!=1)return;
 P.RepairDungeons();
 P.DungeonStops.SetNum(AuroraRoute::Count);
 for(int Z=0;Z<AuroraRoute::Count;++Z)AuroraRoute::Repair(P.DungeonStops[Z],Wins(P,Z));
}

bool FDungeonTrail::Available(const UFluxSave& P,int Zone)
{
 return P.JourneyId==1&&AuroraRoute::Available(P.Wave,Zone,Wins(P,Zone-1));
}

bool FDungeonTrail::Book(UFluxSave& P,int Zone,int Risk,FVisit& Out)
{
 if(!SummitRules::Junction(P)||P.PeakAt||!Available(P,Zone)||P.CampaignSeed<=0)return false;
 Repair(P);
 auto& State=P.DungeonStops[Zone];
 if(State.Run?State.Grade!=Risk:!AuroraRoute::Open(State,Wins(P,Zone),Risk))return false;
 Out={Zone,State.Chamber,State.Run,P.CampaignSeed,State.Grade};
 return true;
}

bool FDungeonTrail::Reroute(UFluxSave& P,int Zone)
{
 if(!SummitRules::Junction(P)||P.PeakAt||!Checkpoint(P,Zone))return false;
 auto& State=P.DungeonStops[Zone];
 if(!State.Grade)return false;
 // A stranded solo player can step down in place. Previously collected
 // caches stay claimed. The upgrade requires all three after stepping down.
 State.Grade=0;
 return true;
}

int FDungeonTrail::Claim(UFluxSave& P,const FVisit& Ticket)
{
 if(!SummitRules::Junction(P)||P.PeakAt||Ticket.Room!=2||!Checkpoint(P,Ticket.Zone))return INDEX_NONE;
 auto& State=P.DungeonStops[Ticket.Zone];
 if(!Ticket.Match(State,Wins(P,Ticket.Zone),P.CampaignSeed)||!AuroraRoute::Ready(State))return INDEX_NONE;
 const int Prize=P.DungeonPay(Ticket.Zone,Ticket.Run,Ticket.Excellent(State));
 if(Prize<0)return INDEX_NONE;
 State.Stamps|=AuroraRoute::ClaimMarks(Ticket.Risk,State.Cabinets,State.Falls,State.Keys);
 AuroraRoute::Reset(State);
 return Prize;
}
