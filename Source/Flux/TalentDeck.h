#pragma once
#include "CoreMinimal.h"
#include "TalentRules.h"
#include "GunLegacyDesk.h"

class AField;
class AFluxHUD;
class UCanvas;
class APlayerController;
class UFluxSave;
struct FFluxSkills;
struct FTrainingMap;
struct FFluxSpellStats;
namespace UndertowPlate {struct FStats;}

namespace FluxTalent
{
 int Owner(const UFluxSave& P,int PageId,int Side=0);
 int Level(const UFluxSave& P,int PageId,int Id);
 int Read(const UFluxSave& P,int PageId,int Id);
 int Points(const UFluxSave& P,int PageId,int Id);
 int Free(const UFluxSave& P,int PageId,int Id);
 void Repair(UFluxSave& P);
 bool Apply(UFluxSave& P,const FPlan& Plan);
 void Passive(const UFluxSave& P,int WeaponId,FFluxSkills& S);
 void School(const UFluxSave& P,int Id,FFluxSpellStats& S);
 void Armor(const UFluxSave& P,UndertowPlate::FStats& S);
 void Activated(AField& F,int PageId,int Id);
 FString Name(int PageId,int Id);
 FString Subject(const UFluxSave& P,int PageId,int Id);
 FString Progress(const UFluxSave& P,int PageId,int Id);
 FString Title(int PageId,int Id,int Node);
 FString Description(int PageId,int Id,int Node);
 const TCHAR* Lane(int PageId,int Id,int Column);
 FLinearColor Color(int PageId);
}

struct FFluxTalentDesk
{
 bool Active=false,Editing=false,Neutral=false,Center=false,Discard=false,HasRoute=false;
 int Index=0,Target=0,Recipe=-1,Direction=0;
 float Repeat=0,Until=0;
 FString Notice;
 FluxTalent::FPlan Plan;
 FluxTalent::FRoute Route;
 friend struct FTrainingMap;
 TSharedPtr<FTrainingMap> Training;
 GunLegacy::FStick MapStick;
 bool MapPad=false;
 static bool Available(const AField& F);
 void Enter(AField& F,APlayerController& PC);
 void Input(AField& F,APlayerController& PC,bool Accept,bool Finish,float Dt);
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 void Badge(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
private:
 void BeginPage(AField& F,int Item);
 void Select(int N);
 void Say(AField& F,const FString& Text,bool Warn=false,int Cue=923);
 void Back(AField& F,APlayerController& PC,bool Resume);
 void Open(AField& F,APlayerController& PC);
 bool Commit(AField& F);
};
