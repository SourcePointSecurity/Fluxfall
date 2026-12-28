#include "JourneyHub.h"
#include "Field.h"
#include "Hero.h"
#include "AudioFX.h"
#include "Type.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "ImageUtils.h"

const TCHAR* FJourneyHub::Title(int32 Mode)
{
    if(Mode==FluxJourney::Expedition)return TEXT("PvE Expedition");
    if(Mode==FluxJourney::Swarm)return TEXT("Endless Swarm");
    return TEXT("Campaign");
}

UFluxSave* FJourneyHub::Preview(AField& F,int32 Mode)
{
    if(!FluxJourney::Valid(Mode))return nullptr;
    if(F.P->JourneyId==Mode)return F.P.Get();
    if(!F.Test&&!F.Automation&&!GIsAutomationTesting&&!IsRunningCommandlet())
        return UFluxSave::Load(Mode);
    // Even selecting a different mode from a scripted title must never
    // open a local slot. The save backend tests have their own memory stores.
    auto* Fresh=NewObject<UFluxSave>();
    Fresh->JourneyId=Mode;
    Fresh->Normalize();
    return Fresh;
}
void FJourneyHub::Begin(AField& F)
{
    Screen.Begin(F.P->JourneyId);
    Notice.Reset();
    // Browsing should be cheap after this first read. Keep drafts alive on
    // the player, including progress from a session with unavailable storage.
    F.JourneyFiles.SetNum(FluxJourney::Count);
    for(int32 Id=0;Id<FluxJourney::Count;++Id)
        if(Id==F.P->JourneyId||!F.JourneyFiles[Id])
            F.JourneyFiles[Id]=Preview(F,Id);
    FluxSound(F.GetWorld(),13);
}
bool FJourneyHub::Choose(AField& F)
{
    auto Warn=[&](const TCHAR* Text)
    {
        Notice=Text;Screen.Notice=4;
        return false;
    };
    if(!F.JourneyFiles.IsValidIndex(Screen.Selected))return false;
    auto* Next=F.JourneyFiles[Screen.Selected].Get();
    if(!IsValid(Next)||Next->JourneyId!=Screen.Selected)return Warn(TEXT("Unable to open that save."));
    if(Next==F.P.Get())return true;
    if(F.SaveFail&&!F.P->ReadOnly())F.Store();
    if(!FluxJourney::CanChange(false,F.SaveFail,F.P->ReadOnly(),Next->ReadOnly()))
        return Warn(Next->ReadOnly()?TEXT("This profile is protected. Its files were left intact."):
            TEXT("Could not save this profile. Retry before switching modes."));
    const int32 Selected=F.Deck.Selected;
    const bool Fresh=!Next->CampaignSeed;
    F.Deck.Hide(F,true);
    F.P=Next;
    F.SaveFail=Next->ReadOnly();
    if(!Next->CampaignSeed)
    {
        Next->CampaignSeed=F.Test||F.Automation?757+Next->JourneyId:FMath::RandRange(1,MAX_int32-1);
        if(!F.Test&&!F.Automation)F.Store();
    }
    F.Seed=Next->CampaignSeed;
    F.SavePending=false;F.Quick.Reset();
    F.Ready=false;
    F.Cursor=F.Node=0;
    F.Sector();
    // Only Deploy can commit a change of operator. A brand new file
    // carries the previous preview across. A returning file remembers its own.
    F.Deck.Selected=(Fresh&&Crew::Valid(Selected))?
        Selected:Next->Hero;
    return true;
}
void FJourneyHub::Close(AField& F,APlayerController& PC)
{
    Screen.Open=false;
    F.PadFeel.Exit(F,PC);
    F.Quick.Fence(F,PC);
    if(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>=.15f||
       PC.IsInputKeyDown(EKeys::Gamepad_RightTrigger))F.PadFeel.BlockRight=true;
    FluxSoundAtGain(F.GetWorld(),401,.69f);
}
bool FJourneyHub::Input(AField& F,APlayerController& PC,bool Confirm,float Dt)
{
    if(F.Ready||F.Menu||F.Practice||F.Settings||F.ConfirmQuit||F.Proof.Active||F.Proof.Picker||F.Proof.TitleLatch||
       F.Proof.Console||F.Proof.Leaving||F.Deck.Fitting||F.Quick.Active||F.Dead||F.Clear||F.Wait>0)
    {
        Screen.Open=false;
        return false;
    }
    auto Key=[&](FKey K){return PC.WasInputKeyJustPressed(K);};
    if(!Screen.Open)
    {
        if(!Key(EKeys::Gamepad_DPad_Up)&&!Key(EKeys::M)&&!F.Pointer.Click(FluxTitle::EAction::Modes))return false;
        Begin(F);
        return true;
    }
    Screen.Step(Dt);
    if(F.Pointer.Hit(961,657,267,60)||Key(EKeys::Gamepad_FaceButton_Right)||Key(EKeys::Escape)||Key(EKeys::M))
    {
        Close(F,PC);
        return true;
    }
    for(int32 Id=0;Id<FluxJourney::Count;++Id){
        if(!F.Pointer.Hit(52+398*Id,153,380,426))continue;
        if(Id==Screen.Selected)Confirm=true;
        else{Screen.Selected=Id;Screen.Notice=0;FluxSound(F.GetWorld(),13);return true;}
    }
    Confirm|=F.Pointer.Hit(483,657,315,60);
    const bool Earlier=Key(EKeys::Gamepad_DPad_Left)||Key(EKeys::Gamepad_LeftShoulder)||
        Key(EKeys::Left)||Key(EKeys::Gamepad_DPad_Up)||Key(EKeys::Up);
    const bool Later=Key(EKeys::Gamepad_DPad_Right)||Key(EKeys::Gamepad_RightShoulder)||
        Key(EKeys::Right)||Key(EKeys::Gamepad_DPad_Down)||Key(EKeys::Down);
    if(Screen.Shift(Earlier,Later))FluxSound(F.GetWorld(),13);
    else if(Confirm&&Choose(F))Close(F,PC);
    return true;
}

namespace JourneyArt
{
    static UTexture2D* Cover()
    {
        static TStrongObjectPtr<UTexture2D> Atlas;
        static bool Tried=false;
        if(!Tried)
        {
            Tried=true;
            const FString Path=FPaths::ProjectContentDir()/TEXT("Portraits/Journeys.png");
            if(FPaths::FileExists(Path))Atlas.Reset(FImageUtils::ImportFileAsTexture2D(Path));
        }
        return Atlas.Get();
    }
}

void FJourneyHub::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const
{
    if(!Screen.Open)return;
    const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    const float L=(Canvas.SizeX-1280*U)*.5f,T=(Canvas.SizeY-720*U)*.5f;
    auto Rect=[&](float X,float Y,float W,float H,FLinearColor Color)
    {
        HUD.DrawRect(Color,L+X*U,T+Y*U,W*U,H*U);
    };
    auto Type=[&](const FString& S,float X,float Y,float Size,FLinearColor Color,bool Center=false)
    {
        FluxText(&Canvas,S,L+X*U,T+Y*U,Size*U,Color,Center);
    };
    auto Line=[&](float X,float Y,float EndX,float EndY,FLinearColor C,float Weight)
    {
        HUD.DrawLine(L+X*U,T+Y*U,L+EndX*U,T+EndY*U,C,FMath::Max(1.f,U*Weight));
    };
    const FLinearColor Back(.004f,.009f,.017f),Panel(.012f,.025f,.042f),Raised(.020f,.044f,.071f),
        White(.95f,.98f,1.f),Soft(.48f,.64f,.79f),Grid(.068f,.122f,.175f),Danger(1.f,.34f,.16f);
    const FLinearColor Tints[]={FLinearColor(.19f,.96f,.80f),FLinearColor(.64f,.49f,1.f),FLinearColor(1.f,.45f,.13f)};
    const FLinearColor Active=Tints[Screen.Selected];
    const bool Blink=F.Tune[6]>.5f;
    const float Elapsed=FMath::Min(Screen.Age/.24f,1.f);
    const float Intro=Blink?7.f*(1-Elapsed)*(1-Elapsed):0;
    HUD.DrawRect(Back,0,0,Canvas.SizeX,Canvas.SizeY);
    Rect(0,0,1280,5,Active);
    for(int J=0;J<3;++J)
        Line(54-4*J,39+11*J,88-11*J,39+11*J,J==2?Tints[2]:Tints[0],6);
    Type(TEXT("FLUXFALL    /    DEPLOYMENT"),104,38,21,Soft);
    Type(TEXT("Choose a mode"),48,70,44,White);
    Type(TEXT("Each mode keeps its own gear and progress."),691,89,20,Soft);
    const TCHAR* First[]={TEXT("Follow the signal through the city."),TEXT("Hunt a weapon. Raid a dungeon."),TEXT("Survive three surges per zone.")};
    const TCHAR* Second[]={TEXT("Clear a boss in every sector."),TEXT("Bring down the strongholds."),TEXT("Resupply and take on the boss.")};
    const TCHAR* Detail[]={TEXT("Explore"),TEXT("Target loot"),TEXT("Endurance")};
    UTexture2D* Art=JourneyArt::Cover();
    for(int32 Id=0;Id<FluxJourney::Count;++Id)
    {
        const bool Picked=Screen.Selected==Id;
        const bool Current=F.P->JourneyId==Id;
        const float X=52+398*Id,Y=(Picked?144:155)+Intro,W=380;
        const auto Hue=Tints[Id];
        const UFluxSave* Save=F.JourneyFiles.IsValidIndex(Id)?F.JourneyFiles[Id].Get():nullptr;
        const bool New=Save&&!Save->CampaignSeed;
        Rect(X-2,Y-2,W+4,437,Picked?Hue:F.Pointer.Over(X,153,W,426)?Soft:Grid);
        Rect(X,Y,W,433,Picked?Raised:Panel);
        if(Art)
        {
            const FLinearColor Tint=Picked?FLinearColor::White:FLinearColor(.60f,.66f,.75f);
            // A four-pixel inset on each sheet keeps neighbouring levels out
            // of the hardware filter at 720p and fractional interface scales.
            HUD.DrawTexture(Art,L+X*U,T+Y*U,W*U,187*U,0,(512*Id+4)/1536.f,1,504/1536.f,Tint);
        }
        else
        {
            Rect(X,Y,W,187,Hue*.11f);
            Type(FString::Printf(TEXT("0%d"),Id+1),X+190,Y+49,83,Hue,true);
        }
        Rect(X,Y+187,W,Picked?5:2,Hue);
        if(Current)
        {
            Rect(X+13,Y+12,99,27,Back);
            Type(TEXT("CURRENT"),X+62,Y+16,16,Hue,true);
        }
        Type(FString::Printf(TEXT("0%d    /    %s"),Id+1,*FString(Detail[Id]).ToUpper()),X+20,Y+206,16,Hue);
        Type(Title(Id),X+18,Y+230,31,White);
        Type(First[Id],X+20,Y+277,18,White);
        Type(Second[Id],X+20,Y+303,18,Soft);
        Rect(X+20,Y+342,W-40,1,Grid);
        if(!Save||Save->ReadOnly())
        {
            Type(TEXT("Protected save"),X+20,Y+356,21,Danger);
            Type(TEXT("Existing files will be preserved."),X+20,Y+388,17,Soft);
        }
        else if(New)
        {
            Type(TEXT("New journey"),X+20,Y+356,21,Hue);
            Type(TEXT("Pick your operator next."),X+20,Y+388,17,Soft);
        }
        else
        {
            Type(FString::Printf(TEXT("%s     /     LV  %d"),Crew::Name(Save->Hero),Save->Level),X+20,Y+356,21,White);
            Type(FString::Printf(TEXT("Sector %d    /    %d weapons"),Save->Wave,Save->Owned.Num()),X+20,Y+388,17,Save->Recovered()?Danger:Soft);
        }
    }
    const bool Alert=Screen.Notice>0;
    Type(Alert?Notice:FString(TEXT("Choose an operator on the next screen. You keep your loadout when you fall.")),
        640,608,18,Alert?Danger:Soft,true);
    Rect(-L/U,654,1280+2*L/U,66+T/U,Panel);
    Rect(-L/U,654,1280+2*L/U,1,Grid);
    if(F.Pointer.Over(483,657,315,60))Rect(483,657,315,60,Grid);
    if(F.Pointer.Over(961,657,267,60))Rect(961,657,267,60,Grid);
    Type(TEXT("D-PAD  /  ARROWS     Choose"),52,677,19,White);
    Type(TEXT("A  /  SPACE     Select"),640,677,20,Active,true);
    Type(TEXT("B  /  ESC     Back"),1020,677,19,White);
}
