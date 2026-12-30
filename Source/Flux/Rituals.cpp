#include "Rituals.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace
{
    int32 CrownQuarry(int32 Enemy)
    {
        if(Enemy>=27&&Enemy<=29)return Enemy-27;
        return Enemy==16?4:Enemy==8?5:Enemy==9?6:Enemy==17?7:INDEX_NONE;
    }
}

const TCHAR* UFluxSave::RitualName(int32 School)
{
    static constexpr const TCHAR* Names[]={TEXT("Prism Fork"),TEXT("Ember Snare"),TEXT("Squall"),TEXT("Pack Bell"),TEXT("Conch Seal"),TEXT("Halo Pearl"),TEXT("Mossmantle"),TEXT("Daybreak")};
    static_assert(UE_ARRAY_COUNT(Names)==SchoolCount);
    return School>=0&&School<SchoolCount?Names[School]:TEXT("None");
}

int32 UFluxSave::RitualProgress(int32 School) const
{
    if(School==3)
    {
        int32 Total=0;
        for(int32 I=0;I<3;++I)Total+=int32(RitualOwned(I));
        return Total;
    }
    return School>=0&&School<SchoolCount&&School!=3&&Spellbooks.IsValidIndex(School)?
        FMath::Clamp(Spellbooks[School].HuntSteps,0,4):0;
}

bool UFluxSave::RitualOwned(int32 School) const
{
    return RitualProgress(School)==(School==3?3:4);
}

bool UFluxSave::RitualClaimed(int32 School) const
{
    return School>=0&&School<SchoolCount&&School!=3&&Spellbooks.IsValidIndex(School)&&Wave>0&&Spellbooks[School].HuntWave==Wave;
}

void UFluxSave::NormalizeRituals()
{
    for(int32 I=0;I<Spellbooks.Num();++I)
    {
        auto& B=Spellbooks[I];
        B.HuntSteps=I!=3?FMath::Clamp(B.HuntSteps,0,4):0;
        if(I==3||B.HuntWave<0||B.HuntWave>Wave)B.HuntWave=0;
    }
    if(RitualTarget<0||RitualTarget==3||RitualTarget>=SchoolCount||RitualOwned(RitualTarget))RitualTarget=INDEX_NONE;
    if(!RitualOwned(RitualSlot))RitualSlot=INDEX_NONE;
    if(RitualBonusWave<0||RitualBonusWave>Wave)RitualBonusWave=0;
}

bool UFluxSave::RitualAction(int32 School,bool Clear,bool Practice)
{
    if(Practice||School<0||School>=SchoolCount)return false;
    const bool OwnedFocus=RitualOwned(School);
    if(!OwnedFocus&&School==3)return false;
    int32& Selection=OwnedFocus?RitualSlot:RitualTarget;
    if(Clear ? Selection!=School : Selection==School)return false;
    Selection=Clear?INDEX_NONE:School;
    return true;
}

// Natural credit and targeting are separate. Both stamps survive retry. A boss-first
// fallback cannot block a later natural kill, or pay a second marked bonus on a swap.
int32 UFluxSave::RitualCredit(int32 EnemyType,bool FirstBoss,bool Practice)
{
    if(Practice||Wave<1||Spellbooks.Num()!=SchoolCount)return INDEX_NONE;
    const int32 Match=CrownQuarry(EnemyType);
    const bool Natural=Match>=0;
    const int32 K=Natural?Match:RitualTarget;
    if(K<0||K==3||K>=SchoolCount||RitualOwned(K)||RitualClaimed(K))return INDEX_NONE;
    const bool Bonus=K==RitualTarget&&RitualBonusWave!=Wave;
    if(!Natural&&(!FirstBoss||!Bonus||EliteRewardWave!=Wave))return INDEX_NONE;
    auto& B=Spellbooks[K];
    if(Natural)B.HuntWave=Wave;
    // Never spend a targeting bonus that did not add progress.
    const bool Spend=Bonus&&(!Natural||B.HuntSteps<3);
    if(Spend)RitualBonusWave=Wave;
    B.HuntSteps=FMath::Clamp(B.HuntSteps+int32(Natural)+int32(Spend),0,4);
    if(B.HuntSteps==4&&RitualTarget==K)RitualTarget=INDEX_NONE;
    return K;
}

bool FRitualMenu::Input(AField& F,APlayerController& PC,bool Accept)
{
    auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
    if(Review.Active()){
        const bool Back=Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||
            Press(EKeys::Gamepad_Special_Right,EKeys::Tab)||Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||
            PC.WasInputKeyJustPressed(EKeys::G)||SpellDesk::Cancel.Hit(F.Pointer);
        if(Back||F.P->ReadOnly()||!Review.Same(F.School,F.Node-60,SpellDesk::Snapshot(*F.P,F.School))){
            Review={};Flick={};return true;
        }
        if(!Review.Neutral){
            Review.Neutral=!PC.IsInputKeyDown(EKeys::LeftMouseButton)&&!PC.IsInputKeyDown(EKeys::Enter)&&
                !PC.IsInputKeyDown(EKeys::SpaceBar)&&!PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom)&&
                !PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Left)&&!PC.IsInputKeyDown(EKeys::R)&&
                !PC.IsInputKeyDown(EKeys::Gamepad_LeftShoulder)&&!PC.IsInputKeyDown(EKeys::Z);
            return true;
        }
        if(Accept||SpellDesk::Confirm.Hit(F.Pointer)){
            const bool Changed=Review.All?F.P->SpellReset(Review.SchoolId):F.P->SpellRefund(Review.SchoolId,Review.Node);
            Review={};Flick={};
            if(Changed){F.Store();FluxSound(F.GetWorld(),17);}
        }
        return true;
    }
    if(Open&&F.Insignia.Input(F,PC,Accept))return true;
    const bool Toggle=Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||
        (!Open&&SpellDesk::Foci.Hit(F.Pointer))||(Open&&SpellDesk::Back.Hit(F.Pointer));
    if(!Open)
    {
        if(!Toggle)return false;
        Open=true;Row=FMath::Clamp(F.School,0,UFluxSave::SchoolCount-1);return true;
    }
    if(Toggle||Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Press(EKeys::Gamepad_Special_Right,EKeys::Tab)||
       PC.WasInputKeyJustPressed(EKeys::G)||PC.WasInputKeyJustPressed(EKeys::I))
    {
        Open=false;return true;
    }
    for(int I=0;I<UFluxSave::SchoolCount;++I)if(SpellDesk::Focus(I).Hit(F.Pointer)){Row=I;return true;}
    const int32 Delta=int32(Press(EKeys::Gamepad_DPad_Down,EKeys::Down))-int32(Press(EKeys::Gamepad_DPad_Up,EKeys::Up));
    if(Delta){Row=(Row+UFluxSave::SchoolCount+Delta)%UFluxSave::SchoolCount;return true;}
    const bool Clear=Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)||SpellDesk::Unequip.Hit(F.Pointer);
    Accept|=SpellDesk::Wear.Hit(F.Pointer);
    if((Accept!=Clear)&&!F.P->ReadOnly()&&F.P->RitualAction(Row,Clear,F.Practice&&(!F.Proof.Active||!F.P->RitualOwned(Row))))
    {
        F.WearFocus();F.Store();
        FluxSound(F.GetWorld(),F.P->RitualOwned(Row)&&!Clear?49:17);
    }
    return true;
}

void FRitualMenu::Credit(AField& F,int32 EnemyType,bool FirstBoss,FVector Where)
{
    if(!FirstBoss&&CrownQuarry(EnemyType)<0)return;
    auto* P=F.P.Get();
    const int32 K=P->RitualCredit(EnemyType,FirstBoss,F.Practice);
    if(K==INDEX_NONE)return;
    F.SavePending=true;
    if(P->RitualOwned(K))
    {
        Until=F.Age+5.f;
        Title=TEXT("LEGENDARY FOCUS    /    SPELLBOOK");
        Detail=P->RitualName(K);
        if(K<3&&P->RitualOwned(3))Detail+=TEXT("   +   Pack Bell");
        F.Magic.Drop(F,Where+FVector(0,0,74),K,3);
        FluxSound(F.GetWorld(),16);
    }
    else if(Until<=F.Age)
    {
        Until=F.Age+2.7f;
        Title=TEXT("FOCUS HUNT    /    SPELLBOOK");
        Detail=FString::Printf(TEXT("%s    %d / 4"),P->RitualName(K),P->RitualProgress(K));
    }
}
