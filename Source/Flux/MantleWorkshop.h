#pragma once
#include "CoreMinimal.h"
#include "MantleBook.h"
#include "FieldSuit.h"

class AField;
class AFluxHUD;
class UCanvas;
struct FArmorShop;

namespace VictoryMantles
{
struct FPageInput
{
    int32 Page=0,X=0,Y=0;
    bool Shortcut=false,Look=false,Bind=false,Sample=false,Original=false,Both=false;
};

// The browser cursor is independent of both the live selectors and the
// ordinary armor draft. Leaving preview can never buy or wear a piece.
struct FCollection
{
    bool Active=false,Sample=true;
    int32 Choice=0,Focus=0;
    bool Route(FArmorShop& Shop,AField& Field,const FPageInput& Keys);
    void Close(FArmorShop& Shop);
    void Adapt(FFieldSuit::FKit& Figure)const;
    void Draw(const FArmorShop& Shop,AFluxHUD& HUD,const AField& Field,UCanvas& Canvas)const;
    int32 Location()const;
private:
    void Equip(FArmorShop& Shop,AField& Field,bool Look,bool Bind);
};

struct FRelay
{
    FLink Link;
    FHistory Entry;
    bool Tracking=false;
    int32 Last=0,Payouts=0,LastKill=INDEX_NONE;
    float NoticeUntil=0;
    FString Notice;
    void Begin(FHistory Start){Entry=Start;Tracking=true;}
    FString Earned(FHistory Current,bool Compact=false)const;
    void Cancel(){Link.Cancel();Notice.Reset();NoticeUntil=0;}
    void Trigger(AField& Field,int32 Event);
    void Draw(AFluxHUD& HUD,const AField& Field,UCanvas& Canvas,bool Occupied)const;
};
}
