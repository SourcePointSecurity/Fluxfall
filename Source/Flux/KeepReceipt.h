#pragma once
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

// One summary for a normal Expedition keep. Special activities retain their
// own payment, checkpoint and exit views. This display never settles a reward.
namespace FluxKeepReport
{
template<class TWriter>
inline void Common(AField& F,TWriter Add)
{
 const FLinearColor Sky(.13f,.94f,.88f),Gold(1,.61f,.16f),Paper(.92f,.98f,1.f),
  Ash(.49f,.67f,.76f),Lilac(.76f,.58f,1.f);
 Add(TEXT("CONTRACT"),F.Trek.Receipt,Gold);
 if(F.BossPact.Paid&&F.BossPact.Prize.Press.Stamps>0)
  Add(TEXT("PRIZEWIND"),FString::Printf(TEXT("%d/2 stamps   /   Warden drop at least %s"),
   F.BossPact.Prize.Press.Stamps,UFluxSave::GradeText(F.BossPact.Grade)),Gold);
 if(F.BossPact.Paid){
  Add(TEXT("BOSS LOOT"),F.BossPact.DropLine,Lilac);
  Add(TEXT("DUEL"),F.BossPact.Report,F.BossPact.Score.Clean()?Sky:Paper);
 }
 Add(TEXT("WARDEN CREST"),F.Trek.CrestReceipt,Gold);
 Add(TEXT("RESERVE"),F.Trek.ReserveReceipt,Lilac);
 if(F.FinalBounty>0)Add(TEXT("BOUNTY"),FString::Printf(TEXT("Tier %d    /    +%d sparks"),F.ChallengeTier,F.FinalBounty),Gold);
 Add(TEXT("COMPANION"),F.Pets.MedalText(F),Gold);
 Add(TEXT("ARMOR"),F.Ward.Receipt,Sky);
 Add(TEXT("ATELIER"),F.Inlay.Reward,Sky);
 if(F.Age<F.Vault.ReceiptUntil&&!F.Vault.Receipt.IsEmpty()){
  Add(TEXT("BOSS RELICS"),F.Vault.Receipt,Gold);
  if(!F.Vault.Destination.IsEmpty())Add(TEXT("RELIC DESK"),F.Vault.Destination,Ash);
 }
 if(F.TomeTime>0)Add(TEXT("TOME    LT + UP / G"),F.TomeMessage,Lilac);
 if(F.Rituals.Until>F.Age)Add(F.Rituals.Title,F.Rituals.Detail,Lilac);
 if(F.BossReportTime>0)Add(TEXT("WARDEN"),F.BossReport,Sky);
 if(!F.SaveFail&&F.ToastTime>0){
  Add(TEXT("EQUIPMENT"),F.Toast,Paper);
  Add(TEXT("ROLL"),F.Cabinet.DropLine,Paper);
 }
 Add(TEXT("RESEARCH"),F.Dossier.Receipt,Gold);
 Add(TEXT("CALIBRATION"),F.Soundings.Receipt,Ash);
 Add(TEXT("WAKE"),F.Trek.Wake.Prize,Lilac);
}

inline bool Draw(AFluxHUD& Hud,AField& F,UCanvas& Target)
{
 if(!F.Clear||F.Dead||F.Wait<=0||!F.HasBoss||F.Practice||F.Proof.Active||
    !F.Trek.Mode(F)||F.Trek.Receipt.IsEmpty()||F.Vigil.Active||
    F.Redoubt.Active()||F.Passage.Active()||F.Opera.Active()||F.Estuary.Active()||
    F.Lantern.Active()||F.Dungeon.Active()||F.Summit.Active())return false;
 auto& P=*F.P;
 const FLinearColor Sky(.13f,.94f,.88f),Gold(1,.61f,.16f),Paper(.92f,.98f,1.f),
  Ash(.49f,.67f,.76f),Alert(1.f,.33f,.23f);
 struct FEntry {FString Kind,Value;FLinearColor Mark;};
 TArray<FEntry,TInlineAllocator<16>> List;
 auto Add=[&](FString Kind,FString Value,FLinearColor Mark){
  if(Value.IsEmpty())return;
  for(const FEntry& Previous:List)if(Previous.Value==Value)return;
  List.Add(FEntry{MoveTemp(Kind),MoveTemp(Value),Mark});
 };
 if(F.SaveFail)Add(TEXT("SAVE WARNING"),P.ReadOnly()?TEXT("Read only. Progress will be lost on exit."):TEXT("Save failed. Check free space before leaving."),Alert);
 Common(F,Add);

 const float Scale=FMath::Min(Target.SizeX/1280.f,Target.SizeY/720.f);
 const float W=Target.SizeX/Scale,H=Target.SizeY/Scale;
 const float RowSize=FMath::Min(44.f,442.f/List.Num());
 const float Width=924.f,Height=202.f+RowSize*List.Num(),L=(W-Width)*.5f,T=(H-Height)*.5f;
 auto Rect=[&](float X,float Y,float A,float B,FLinearColor Ink){
  Hud.DrawRect(Ink,(L+X)*Scale,(T+Y)*Scale,A*Scale,B*Scale);
 };
 static TWeakObjectPtr<UFont> Face;
 if(!Face.IsValid())Face=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/RobotoDistanceField.RobotoDistanceField"));
 UFont* Font=Face.IsValid()?Face.Get():GEngine->GetLargeFont();
 auto Word=[&](const FString& Text,float X,float Y,float Size,float Limit,FLinearColor Color){
  float Factor=Size/FMath::Max(1.f,Font->GetMaxCharHeight());
  int32 WidthInPixels=0,HeightInPixels=0;
  UCanvas::ClippedStrLen(Font,Factor,Factor,WidthInPixels,HeightInPixels,FStringView(Text));
  const float Actual=Size*FMath::Min(1.f,Limit/FMath::Max(1.f,float(WidthInPixels)));
  FluxText(&Target,Text,(L+X)*Scale,(T+Y+(Size-Actual)*.5f)*Scale,Actual*Scale,Color);
 };
 Hud.DrawRect(FLinearColor(.002f,.008f,.017f,.48f),0,0,Target.SizeX,Target.SizeY);
 Rect(0,0,Width,Height,FLinearColor(.004f,.013f,.027f,.975f));
 Rect(0,0,Width,4,Sky);Rect(0,0,118,4,Gold);
 Rect(0,4,Width,100,FLinearColor(.013f,.042f,.067f));
 // A folded pair of chevrons shares the field guide's cyan and amber.
 for(int32 K=0;K<2;++K){
  const float Y=T+34+K*17;
  const auto Ink=K==0?Sky:Gold;
  Hud.DrawLine((L+33)*Scale,(Y+14)*Scale,(L+55)*Scale,Y*Scale,Ink,5*Scale);
  Hud.DrawLine((L+55)*Scale,Y*Scale,(L+77)*Scale,(Y+14)*Scale,Ink,5*Scale);
 }
 Word(TEXT("EXPEDITION     /     AFTER ACTION"),104,18,15,430,Sky);
 Word(F.Trek.Plan.Start==10?TEXT("CHAPTER CLEAR"):TEXT("KEEP SECURED"),101,39,40,477,Paper);
 Word(FString::Printf(TEXT("LV %d     /     %s"),P.Level,P.SpecName()),622,21,20,267,Paper);
 Rect(622,53,268,5,FLinearColor(.042f,.12f,.16f));
 Rect(622,53,268*FMath::Clamp(float(P.XP)/FMath::Max(1,P.NextXP()),0.f,1.f),5,Gold);
 Word(FString::Printf(TEXT("%d / %d XP     /     %d ALLOY"),P.XP,P.NextXP(),P.Alloy),622,67,15,268,Ash);
 const float Body=FMath::Min(19.f,RowSize*.58f);
 for(int32 N=0;N<List.Num();++N){
  const auto& E=List[N];const float Y=117+N*RowSize;
  if(N%2==0)Rect(22,Y,Width-44,RowSize-2,FLinearColor(.012f,.029f,.052f));
  Rect(33,Y+8,3,RowSize-16,E.Mark);
  Word(E.Kind,49,Y+(RowSize-15)*.5f-1,15,164,E.Mark);
  Word(E.Value,227,Y+(RowSize-Body)*.5f-1,Body,656,N==0?E.Mark:Paper);
 }
 const float Tail=Height-72;
 Rect(0,Tail,Width,72,FLinearColor(.009f,.034f,.049f));
 const bool Loom=F.Trek.Room>=4&&F.Trek.Room<=16&&F.Trek.Room==4*SpellLoom::Keeps(P);
 Word(Loom?FString::Printf(TEXT("SPELL LOOM    /    %d OF 9 PIECES"),SpellLoom::Count(SpellLoom::Keeps(P))):FString(TEXT("NEXT    /    CONTRACT BOARD")),34,Tail+12,17,530,Sky);
 Word(Loom?TEXT("Menu / M    >    LT / L    >    Loadouts    >    R3 / G"):TEXT("Open the Route Atlas with Menu or M at the next junction."),34,Tail+39,16,536,Paper);
 Word(TEXT("MENU / TAB    >    ARMORY    >    X / R"),622,Tail+13,14,269,Gold);
 Word(TEXT("Inspect boss relics"),622,Tail+38,16,269,Paper);
 return true;
}
}
