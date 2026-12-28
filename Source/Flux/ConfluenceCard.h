#pragma once
#include "ConfluenceRules.h"
class AField;
class AFluxHUD;
class UCanvas;

struct FConfluenceCard
{
 void Deposit(AField& F,const Confluence::FProof& Ticket);
 void Strip(AFluxHUD& Hud,const AField& F,UCanvas& C) const;
 void Draw(AFluxHUD& Hud,const AField& F,UCanvas& C) const;
 bool Summary(AFluxHUD& Hud,const AField& F,UCanvas& C) const;
 int Kind=-1;
 float Issued=0;
 bool Bonus=false;
};
