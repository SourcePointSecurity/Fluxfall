#pragma once
#include "CoreMinimal.h"
#include "EdgeLaw.h"
#include "EdgeArts.h"
#include "UObject/StrongObjectPtr.h"
class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UTexture2D;
class UFluxSave;
class AActor;

namespace EdgeText
{
 const TCHAR* Name(int Id);
 const TCHAR* Family(int Index);
 const TCHAR* Tab(int Index);
 const TCHAR* Trait(int Family);
 const TCHAR* Grade(int Id);
 const TCHAR* SkillInfo(int Node);
 const TCHAR* Perk(int Id);
 const TCHAR* Skill(int Node);
 const TCHAR* Layout(int Id);
 FLinearColor Color(int Id);
}
struct FFluxEdgeFight
{
 FFluxEdgeArts Arts;
 bool Open=false,SkillPage=false,Armed=false,ReturnToArmory=false;
 int Family=0,Choice=0,Node=0,Confirm=0;
 FString Notice;
 TStrongObjectPtr<UTexture2D> Portrait;
 int PortraitId=-1;
 bool Heavy=false,Contacted=false,WallContact=false,Applying=false,Queued=false,Repeating=false,WaitRelease=false,Found=false;
 int Id=0,Combo=0,Serial=0,Hits=0,Downs=0,LastFind=-1,Chained=0,LiveSkill=0;
 float Playback=0,Length=0,ChainTime=0,DashTime=0,Flash=0,DropTime=0,ActionTime=0,Buffered=0;
 float Boost=0,BoostPower=0,LockTime=0,Thorns=0;
 int Source=0;
 TWeakObjectPtr<AActor> LastVictim;
 bool Active()const{return Length>0&&Playback<1.f;}
 void Reset(AField& F);
 void Step(AField& F,APlayerController& PC,float Dt,EdgeLaw::EKey Intent,bool Held);
 void Hit(AField& F);
 void Credit(AField& F,bool Major);
 void Note(AField& F,int Item);
 void Show(AField& F,APlayerController& PC,bool FromArmory);
 void Input(AField& F,APlayerController& PC,bool Accept,bool ArtsKey=false);
 void Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas);
 void Status(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const;
 void End(AField& F,APlayerController& PC);
 void Cue(AField& F);
 void Recover(AField& F,int Count,bool Crit);
 float Ranged(const AField& F) const;
 void Picture();
};
