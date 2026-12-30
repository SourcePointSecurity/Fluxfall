#pragma once
#include "CoreMinimal.h"
#include "PetPairsUI.h"
#include "LessonPreview.h"

class UCanvas;
class UFluxSave;
class UTexture2D;
class AField;
class AFluxHUD;
class APlayerController;

struct FPetDesk
{
 enum class EPrompt : uint8 { None,Refund,ClearTree };
 bool Active=false,Neutral=false,Centered=false;
 FluxLesson::FWatch Lesson;
 bool Pairs=false,PairReady=false;
 int32 Pair=0,PairCode=0;
 int32 Pet=1,Index=0,Preview=0,AtCode=0,AtBond=0;
 EPrompt Prompt=EPrompt::None;
 float Until=0;
 FString Message;
 void Open(AField& F,APlayerController& PC);
 void Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
 static UTexture2D* Picture(int32 Id);
 static bool Enabled(const AField& F);
private:
 TWeakObjectPtr<UFluxSave> Reader;
 int32 Journey=-1,SaveSlot=-1,Seed=0;
 TWeakObjectPtr<UFluxSave> PairOwner;
 PetPairsUI::FSnapshot PairStart;
 void PairInput(AField& F,APlayerController& PC);
 void PairExit(AField& F,APlayerController& PC);
 void PairView(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
 void SetTree(AField& F,int32 Set,int32 Bond,const TCHAR* Success,int32 Cue);
 void Close(AField& F,APlayerController& PC,bool Combat);
 void Say(AField& F,const FString& What,int32 Cue=820);
};
