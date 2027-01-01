#include "JourneyHub.h"
#include "DeploymentBrief.h"
#include "Continuity.h"
#include "PetBond.h"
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
    if(Mode==FluxJourney::Lifeline)return TEXT("Lifeline");
    if(Mode==FluxJourney::Outlands)return TEXT("Outlands");
    return TEXT("Campaign");
}

UFluxSave* FJourneyHub::Preview(AField& F,int32 Mode)
{
    if(F.P->JourneyId==Mode&&FluxJourney::ValidProfile(F.P->ProfileSlot))return F.P.Get();
    return F.PreviewSlot(Mode,0);
}

UFluxSave* AField::PreviewSlot(int32 Mode,int32 Slot)
{
    if(!FluxJourney::Valid(Mode)||!FluxJourney::ValidProfile(Slot)||Practice||Proof.Active)return nullptr;
    const int32 Index=Mode*FluxJourney::ProfilesPerMode+Slot;
    if(SlotFiles.Num()<=Index)SlotFiles.SetNum(FluxJourney::Count*FluxJourney::ProfilesPerMode);
    auto& Entry=SlotFiles[Index];
    if(P&&P->JourneyId==Mode&&P->ProfileSlot==Slot)Entry=P;
    if(!Entry)
    {
        // Browsing is read-only. Simulated title input never opens player storage.
        if(!Test&&!Automation&&!GIsAutomationTesting&&!IsRunningCommandlet())
            Entry=UFluxSave::Load(Mode,Slot);
        else
        {
            Entry=NewObject<UFluxSave>();
            Entry->JourneyId=Mode;
            Entry->ProfileSlot=Slot;
            Entry->Normalize();
        }
    }
    return Entry.Get();
}

bool AField::SelectSlot(int32 Mode,int32 Slot)
{
    Journey.Notice.Reset();
    if(!P||Ready||Practice||Proof.Active)return false;
    auto* Target=PreviewSlot(Mode,Slot);
    if(!Target||Target->JourneyId!=Mode||Target->ProfileSlot!=Slot)
    {
        Journey.Notice=TEXT("Unable to open that profile.");
        return false;
    }
    if(Target->ReadOnly())
    {
        Journey.Notice=TEXT("Protected checkpoint. Select another profile.");
        return false;
    }
    if(Target!=P.Get()&&SavePending&&!P->ReadOnly())Store();
    JourneyFiles.SetNum(FluxJourney::Count);
    JourneyFiles[Mode]=Target;
    Journey.Screen.Selected=Mode;
    if(!Journey.Choose(*this))return false;
    Journey.Screen.Open=false;
    GateMode=Mode;
    GateSlot=Slot;
    return true;
}
bool AField::DeleteSlot(int32 Mode,int32 Slot)
{
    Journey.Notice.Reset();
    if(!P||Ready||Practice||Proof.Active||!GateEnabled||GatePage!=1||
       GateMode!=Mode||GateSlot!=Slot)return false;
    UFluxSave* Target=PreviewSlot(Mode,Slot);
    if(!Target||Target->JourneyId!=Mode||Target->ProfileSlot!=Slot||Target->ReadOnly()||
       (!Target->CampaignSeed&&!Target->SaveRevision()))
    {
        Journey.Notice=TEXT("Only occupied, writable slots can be deleted.");
        return false;
    }
    if(!Test&&!Automation&&!GIsAutomationTesting&&!IsRunningCommandlet()&&
        !FFluxContinuity::EraseLocal(*Target))
    {
        Journey.Notice=TEXT("Delete failed. Check storage and restart before retrying.");
        return false;
    }
    if(JourneyFiles.IsValidIndex(Mode)&&JourneyFiles[Mode].Get()==Target)JourneyFiles[Mode]=nullptr;
    SlotFiles[Mode*FluxJourney::ProfilesPerMode+Slot]=nullptr;
    if(P.Get()==Target)
    {
        // Returning to the title or quitting must never autosave a deleted operator.
        P=NewObject<UFluxSave>();
        P->JourneyId=Mode;
        P->ProfileSlot=INDEX_NONE;
        P->Normalize();
        SavePending=false;
        SaveFail=false;
        Quick.Reset();
        Deck.Selected=P->Hero;
    }
    return true;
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
    FluxSound(F.GetWorld(),FluxAcoustic::Navigation);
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
    if(F.SaveFail&&!F.P->ReadOnly())F.Store();
    if(Next==F.P.Get())return true;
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
        // Empty previews stay empty until explicitly selected. Once a seed or
        // checkpoint exists, both equipped partners and solo play are honored.
        FieldPet::Enroll(*Next);
        Next->CampaignSeed=F.Test||F.Automation?757+Next->JourneyId:FMath::RandRange(1,MAX_int32-1);
#if !UE_BUILD_SHIPPING
        // Optional opening-roster sweep. Only the random seed changes. Each
        // case must still enter an empty slot, choose its crew and deploy.
        if(F.Test&&F.TrialMode&&!F.Automation&&FParse::Param(FCommandLine::Get(),TEXT("FluxHarborRun"))){
            int32 Sample=0;
            if(FParse::Value(FCommandLine::Get(),TEXT("FluxHarborWorld="),Sample)&&Sample>0&&Sample<MAX_int32)
                Next->CampaignSeed=Sample;
        }
#endif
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
        if(!F.Pointer.Hit(JourneyArt::X(Id),153,JourneyArt::Width,426))continue;
        if(Id==Screen.Selected)Confirm=true;
        else{Screen.Selected=Id;Screen.Notice=0;FluxSound(F.GetWorld(),FluxAcoustic::Navigation);return true;}
    }
    Confirm|=F.Pointer.Hit(483,657,315,60);
    const bool Earlier=Key(EKeys::Gamepad_DPad_Left)||Key(EKeys::Gamepad_LeftShoulder)||
        Key(EKeys::Left)||Key(EKeys::Gamepad_DPad_Up)||Key(EKeys::Up);
    const bool Later=Key(EKeys::Gamepad_DPad_Right)||Key(EKeys::Gamepad_RightShoulder)||
        Key(EKeys::Right)||Key(EKeys::Gamepad_DPad_Down)||Key(EKeys::Down);
    if(Screen.Shift(Earlier,Later))FluxSound(F.GetWorld(),FluxAcoustic::Navigation);
    else if(Confirm&&Choose(F))Close(F,PC);
    return true;
}

namespace JourneyArt
{
    static_assert(FluxJourney::Count==5&&X(4)+Width==1228);
    static const FLinearColor Tints[]={
        FLinearColor(.19f,.96f,.80f),FLinearColor(.64f,.49f,1.f),FLinearColor(1.f,.45f,.13f),
        FLinearColor(1.f,.30f,.46f),FLinearColor(.78f,.92f,.30f)
    };
    struct FLineup { const TCHAR* Tag; const TCHAR* First; const TCHAR* Second; const TCHAR* Third; float Focal; };
    static constexpr FLineup Copy[]={
        {TEXT("STORY"),TEXT("Follow the signal."),TEXT("Clear a sector and"),TEXT("face its Warden."),.30f},
        {TEXT("TARGET LOOT"),TEXT("Choose your reward."),TEXT("Raid dungeons and"),TEXT("break strongholds."),.69f},
        {TEXT("ENDURANCE"),TEXT("Hold the line for"),TEXT("three surges. Gear up"),TEXT("between waves."),.44f},
        {TEXT("EXTRACTION"),TEXT("Lead three AI allies."),TEXT("Risk extra cargo or"),TEXT("head for the lift."),.47f},
        {TEXT("OPEN WORLD"),TEXT("Fight from cover."),TEXT("Reclaim a chain of"),TEXT("coastal districts."),.31f}
    };
    static_assert(UE_ARRAY_COUNT(Tints)==FluxJourney::Count&&UE_ARRAY_COUNT(Copy)==FluxJourney::Count);
    static UTexture2D* Cover(bool Frontier)
    {
        static TStrongObjectPtr<UTexture2D> Atlas[2];
        static bool Tried[2]={};
        const int32 Index=Frontier?1:0;
        if(!Tried[Index])
        {
            Tried[Index]=true;
            const FString Path=FPaths::ProjectContentDir()/(Frontier?TEXT("Portraits/Frontier.png"):TEXT("Portraits/Journeys.png"));
            if(FPaths::FileExists(Path))Atlas[Index].Reset(FImageUtils::ImportFileAsTexture2D(Path));
        }
        return Atlas[Index].Get();
    }
    // All five journeys share the same framing on the title screen and the in-game switcher.
    static void Panel(AFluxHUD& HUD,UCanvas& Canvas,int32 Id,float Left,float Top,float Scale,
                      float Y,bool Selected,bool Hover,bool InGame,const UFluxSave* Profile,bool Same)
    {
        const float LeftEdge=X(Id);
        const auto& Info=Copy[Id];
        const auto Hue=Tints[Id];
        const FLinearColor Ink(.004f,.009f,.017f),Base(.012f,.025f,.042f),Raised(.020f,.044f,.071f),
            White(.95f,.98f,1.f),Soft(.53f,.69f,.84f),Grid(.068f,.122f,.175f),Danger(1.f,.34f,.16f);
        const float Height=InGame?433:419;
        auto Box=[&](float U,float V,float W,float H,FLinearColor Tint){
            HUD.DrawRect(Tint,Left+(LeftEdge+U)*Scale,Top+(Y+V)*Scale,W*Scale,H*Scale);
        };
        auto Text=[&](const FString& Value,float V,float Size,FLinearColor Tint){
            const float Measured=FluxTextWidth(Value,Size);
            if(Measured>Width-28)Size*=float(Width-28)/Measured;
            FluxText(&Canvas,Value,Left+(LeftEdge+14)*Scale,Top+(Y+V)*Scale,Size*Scale,Tint);
        };
        Box(-2,-2,Width+4,Height+4,Selected?Hue:Hover?Soft:Grid);
        Box(0,0,Width,Height,Selected||Hover?Raised:Base);
        const bool Frontier=Id>=FluxJourney::Lifeline;
        const float ArtH=InGame?151.f:185.f;
        if(UTexture2D* Image=Cover(Frontier))
        {
            const float Rows=Frontier?2.f:3.f;
            const float V=((Frontier?Id-3:Id)+.009f)/Rows;
            const float UW=.491f*Width/ArtH;
            const float U=FMath::Clamp(Info.Focal-.5f*UW,.002f, .998f-UW);
            HUD.DrawTexture(Image,Left+LeftEdge*Scale,Top+Y*Scale,Width*Scale,ArtH*Scale,
                U,V,UW,.982f/Rows,Selected||Hover?FLinearColor::White:FLinearColor(.66f,.72f,.81f));
        }
        else Box(0,0,Width,ArtH,Hue*.13f);
        Box(0,ArtH,Width,Selected?5:2,Hue);
        if(Same||Frontier)
        {
            Box(10,10,Same?88:55,23,Ink);
            Text(Same?TEXT("CURRENT"):TEXT("NEW"),12,15,Hue);
        }
        Text(FString::Printf(TEXT("%02d   /   %s"),Id+1,Info.Tag),ArtH+18,16,Hue);
        Text(FJourneyHub::Title(Id),ArtH+44,26,White);
        Text(Info.First,ArtH+88,18,White);
        Text(Info.Second,ArtH+112,18,Soft);
        Text(Info.Third,ArtH+136,18,Soft);
        Box(14,ArtH+175,Width-28,1,Grid);
        if(!InGame)
        {
            Text(TEXT("10 SAVE SLOTS"),ArtH+193,16,Hue);
            if(Selected||Hover)FluxText(&Canvas,TEXT(">"),Left+(LeftEdge+Width-27)*Scale,Top+(Y+ArtH+189)*Scale,21*Scale,White);
        }
        else if(!Profile||Profile->ReadOnly())
        {
            Text(TEXT("Protected save"),ArtH+194,19,Danger);
            Text(TEXT("Progress preserved"),ArtH+223,16,Soft);
        }
        else if(!Profile->CampaignSeed)
        {
            Text(TEXT("New journey"),ArtH+194,19,Hue);
            Text(TEXT("Choose an operator"),ArtH+223,16,Soft);
        }
        else
        {
            Text(FString::Printf(TEXT("%s   /   LV %d"),Crew::Name(Profile->Hero),Profile->Level),ArtH+194,19,White);
            const auto Position=DeploymentBrief::Location(*Profile);
            Text(Profile->JourneyId==FluxJourney::Outlands?Position:
                FString::Printf(TEXT("%s   /   %d guns"),*Position,Profile->Owned.Num()),ArtH+223,16,Profile->Recovered()?Danger:Soft);
        }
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
    const FLinearColor Back(.004f,.009f,.017f),Panel(.012f,.025f,.042f),
        White(.95f,.98f,1.f),Soft(.48f,.64f,.79f),Grid(.068f,.122f,.175f),Danger(1.f,.34f,.16f);
    const auto& Tints=JourneyArt::Tints;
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
    for(int32 Id=0;Id<FluxJourney::Count;++Id)
    {
        const bool Selected=Screen.Selected==Id;
        const UFluxSave* Save=F.JourneyFiles.IsValidIndex(Id)?F.JourneyFiles[Id].Get():nullptr;
        JourneyArt::Panel(HUD,Canvas,Id,L,T,U,(Selected?144:155)+Intro,Selected,
            F.Pointer.Over(JourneyArt::X(Id),153,JourneyArt::Width,426),true,Save,F.P->JourneyId==Id);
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

namespace LaunchGate
{
    constexpr FluxTitle::FRect Range{839,587,389,49};
    constexpr FluxTitle::FRect TryBuild{442,587,385,49};
    static FluxTitle::FRect Card(int32 Page,int32 Id)
    {
        if(Page)return {52.f+598*(Id%2),158.f+87*(Id/2),578,76};
        return {JourneyArt::X(Id),158,JourneyArt::Width,419};
    }
}
void AField::GateInput(APlayerController& PC)
{
    using Action=FluxTitle::EAction;
    auto Press=[&](FKey Key){return PC.WasInputKeyJustPressed(Key);};
    auto TickSound=[&](){FluxSound(GetWorld(),FluxAcoustic::Navigation);};
    const bool RemoveKey=Press(EKeys::Gamepad_FaceButton_Left)||Press(EKeys::Delete);
    if(Journey.DeletePrompt){
        const bool CancelDelete=Press(EKeys::Escape)||Press(EKeys::Gamepad_FaceButton_Right)||
            Press(EKeys::Enter)||Press(EKeys::SpaceBar)||Press(EKeys::Gamepad_FaceButton_Bottom)||Pointer.Hit(319,402,312,56);
        const bool ConfirmDelete=GateClock>=Journey.DeleteReady&&(RemoveKey||Pointer.Hit(649,402,312,56));
        if(CancelDelete||ConfirmDelete){
            Journey.DeletePrompt=false;
            Journey.StickReady=false;
            Journey.Notice.Reset();
            if(!CancelDelete&&GatePage==1&&DeleteSlot(GateMode,GateSlot))
                Journey.Notice=FString::Printf(TEXT("Slot %02d cleared."),GateSlot+1);
            Quick.Fence(*this,PC);TickSound();
        }
        return;
    }
    if(Press(EKeys::Escape)||Press(EKeys::Gamepad_FaceButton_Right)||Pointer.Click(Action::Exit)){
        if(GatePage)GatePage=0;
        else ConfirmQuit=true;
        Journey.StickReady=false;
        Journey.Notice.Reset();
        Quick.Fence(*this,PC);
        TickSound();return;
    }
    if(Press(EKeys::Gamepad_Special_Left)||Press(EKeys::O)||Pointer.Click(Action::Settings)){
        PadFeel.Page=PadFeel.ConfirmReset=PadFeel.Sprinting=false;
        Settings=Menu=true;
        Journey.StickReady=false;
        Quick.Fence(*this,PC);return;
    }
    if(Press(EKeys::Gamepad_RightThumbstick)||Press(EKeys::I)||Pointer.Click(Action::Invert)){
        Tune[4]=Tune[4]<0.f?1.f:-1.f;Options(true);TickSound();return;
    }
    if(!GatePage&&(Press(EKeys::Gamepad_LeftThumbstick)||Press(EKeys::L)||Pointer.Hit(52,587,382,49))){
        Lighthouse.Start(*this,PC);TickSound();return;
    }
    const auto Rng=LaunchGate::Range;
    const auto Mine=LaunchGate::TryBuild;
    const bool CopyKey=Press(EKeys::Gamepad_FaceButton_Top)||Press(EKeys::R)||
        (!GatePage&&Pointer.Hit(Mine.X,Mine.Y,Mine.W,Mine.H))||
        (GatePage==1&&Pointer.Hit(Rng.X,Rng.Y,Rng.W,Rng.H));
    auto FindOperator=[&](){
        int32 Preferred=P->JourneyId==GateMode?FMath::Max(0,P->ProfileSlot):0;
        GateSlot=Preferred;
        for(int J=0;J<FluxJourney::ProfilesPerMode;++J){
            int32 Candidate=(Preferred+J)%FluxJourney::ProfilesPerMode;
            auto* File=PreviewSlot(GateMode,Candidate);
            if(File&&File->CampaignSeed&&!File->ReadOnly()){GateSlot=Candidate;break;}
        }
        Journey.Notice.Reset();Journey.StickReady=false;Journey.GateDirection=0;
        Quick.Fence(*this,PC);TickSound();
    };
    if(!GatePage&&CopyKey){
        GatePage=2;FindOperator();return;
    }
    if(GatePage==2){
        const int32 StepMode=int32(Press(EKeys::Gamepad_RightShoulder)||Press(EKeys::E)||Pointer.Hit(1001,587,227,49))-
            int32(Press(EKeys::Gamepad_LeftShoulder)||Press(EKeys::Q)||Pointer.Hit(52,587,227,49));
        if(StepMode){
            GateMode=(GateMode+StepMode+FluxJourney::Count)%FluxJourney::Count;
            FindOperator();return;
        }
    }
    if(!GatePage&&(Press(EKeys::Gamepad_FaceButton_Left)||Press(EKeys::T)||Pointer.Hit(Rng.X,Rng.Y,Rng.W,Rng.H))){
        Journey.StickReady=false;
        Journey.Notice.Reset();
        Deck.Hide(*this,true);
        Quick.Fence(*this,PC);
        Proof.Enter(*this,true);
        TickSound();return;
    }
    const int32 Count=GatePage?FluxJourney::ProfilesPerMode:FluxJourney::Count;
    int32& Pick=GatePage?GateSlot:GateMode;
    const int32 RowStride=GatePage?2:1;
    const float X=float(PadFeel.MoveRaw.X),Y=float(PadFeel.MoveRaw.Y);
    const float Strength=FMath::Max(FMath::Abs(X),FMath::Abs(Y));
    int32 Step=0;
    if(Strength<.36f){
        Journey.StickReady=true;
        Journey.GateDirection=0;
    }else if(Journey.StickReady&&Strength>.64f){
        const int32 Direction=FMath::Abs(X)>FMath::Abs(Y)?(X<0?-1:1):(Y>0?-RowStride:RowStride);
        const bool Repeat=Direction==Journey.GateDirection;
        if(!Repeat||GateClock>=Journey.GateRepeat){
            Step=Direction;
            Journey.GateDirection=Direction;
            Journey.GateRepeat=GateClock+(Repeat?.19f:.46f);
        }
    }
    if(Press(EKeys::Left)||Press(EKeys::Gamepad_DPad_Left))Step=-1;
    if(Press(EKeys::Right)||Press(EKeys::Gamepad_DPad_Right))Step=1;
    if(Press(EKeys::Up)||Press(EKeys::Gamepad_DPad_Up))Step=-RowStride;
    if(Press(EKeys::Down)||Press(EKeys::Gamepad_DPad_Down))Step=RowStride;
    if(Step){
        Pick=(Pick+Count+Step)%Count;
        Journey.Notice.Reset();TickSound();
    }
    bool Chosen=Press(EKeys::Gamepad_FaceButton_Bottom)||Press(EKeys::Enter)||Press(EKeys::SpaceBar)||Pointer.Hit(548,659,490,48);
    bool RequestDelete=GatePage==1&&RemoveKey&&!CopyKey;
    for(int32 Id=0;Id<Count;++Id){
        const auto R=LaunchGate::Card(GatePage,Id);
        if(GatePage==1&&!CopyKey&&Pointer.Hit(R.X+467,R.Y+15,98,46)){
            const auto* Target=PreviewSlot(GateMode,Id);
            if(Target&&Target->CampaignSeed&&!Target->ReadOnly()){
                Pick=Id;RequestDelete=true;break;
            }
        }
        if(Pointer.Hit(R.X,R.Y,R.W,R.H)){Pick=Id;Chosen=true;break;}
    }
    if(RequestDelete){
        const auto* Target=PreviewSlot(GateMode,GateSlot);
        if(!Target||Target->ReadOnly())Journey.Notice=TEXT("Protected checkpoints cannot be deleted.");
        else if(!Target->CampaignSeed)Journey.Notice=TEXT("This slot is already empty.");
        else{
            Journey.Notice.Reset();
            Journey.DeletePrompt=true;
            Journey.DeleteReady=GateClock+.36f;
            Quick.Fence(*this,PC);
        }
        TickSound();return;
    }
    if(GatePage&&((GatePage==2&&Chosen)||CopyKey)){
        auto* Slot=PreviewSlot(GateMode,GateSlot);
        if(!Slot||Slot->ReadOnly())Journey.Notice=TEXT("This checkpoint is protected.");
        else if(!Slot->CampaignSeed)Journey.Notice=TEXT("Empty slot. Choose an operator or use X on the title for loan gear.");
        else{
            Journey.Notice.Reset();Journey.StickReady=false;Deck.Hide(*this,true);
            Quick.Fence(*this,PC);
            Proof.Enter(*this,false,false,Slot);
        }
        TickSound();return;
    }
    if(!Chosen)return;
    Journey.StickReady=false;
    Journey.Notice.Reset();
    if(!GatePage){
        GatePage=1;
        GateSlot=P->JourneyId==GateMode?FMath::Max(0,P->ProfileSlot):0;
        Quick.Fence(*this,PC);TickSound();return;
    }
    if(SelectSlot(GateMode,GateSlot)){
        GateEnabled=false;
        Journey.Close(*this,PC);
    }
}

void FJourneyHub::DrawGate(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const
{
    const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    const float L=(Canvas.SizeX-1280*U)*.5f,T=(Canvas.SizeY-720*U)*.5f;
    auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){
        HUD.DrawRect(Color,L+X*U,T+Y*U,W*U,H*U);
    };
    auto Label=[&](const FString& S,float X,float Y,float Size,FLinearColor Color,bool Center=false){
        FluxText(&Canvas,S,L+X*U,T+Y*U,Size*U,Color,Center);
    };
    auto Stroke=[&](float X,float Y,float X2,float Y2,FLinearColor Color,float Weight){
        HUD.DrawLine(L+X*U,T+Y*U,L+X2*U,T+Y2*U,Color,FMath::Max(1.f,U*Weight));
    };
    const FLinearColor Ink(.004f,.009f,.017f),Panel(.012f,.025f,.042f),Raised(.020f,.044f,.071f),
        White(.95f,.98f,1.f),Soft(.48f,.64f,.79f),Grid(.068f,.122f,.175f),Danger(1.f,.34f,.16f);
    const auto& Tints=JourneyArt::Tints;
    const FLinearColor Active=Tints[F.GateMode];
    const bool Slots=F.GatePage!=0,MyRange=F.GatePage==2;
    const float Intro=F.Tune[6]>.5f?FMath::Clamp(F.GateClock/.62f,0.f,1.f):1.f;
    HUD.DrawRect(Ink,0,0,Canvas.SizeX,Canvas.SizeY);
    Box(0,0,1280*Intro,5,Active);
    for(int J=0;J<3;J++){
        const float Y=57+21*J;
        const auto Tint=J==2?Tints[2]:Tints[0];
        Stroke(61-6*J,Y,124-22*J,Y,Tint,11);
        Stroke(59-6*J,Y-3,54-6*J,Y+13,Tint,11);
    }
    Label(TEXT("FLUXFALL"),145,27,81,White);
    Label(TEXT("1.3.0    /    FAR SHORE"),573,68,16,Soft,true);
    Label(TEXT("01    MODE"),705,48,17,Slots?Soft:Active);
    Label(TEXT("02    SAVE SLOT"),855,48,17,Slots?Active:Soft);
    Label(MyRange?TEXT("03    RANGE"):TEXT("03    OPERATOR"),1060,48,17,Soft);
    Box(705,78,513,2,Grid);
    Box(Slots?855:705,78,Slots?145:100,3,Active);
    Label(Slots?FString(Title(F.GateMode)).ToUpper()+(MyRange?TEXT("    /    PRACTICE"):TEXT("    /    CHOOSE A SLOT")):FString(TEXT("CHOOSE A MODE")),705,94,23,White);
    for(int32 Id=0;Id<(Slots?FluxJourney::ProfilesPerMode:FluxJourney::Count);++Id){
        const auto R=LaunchGate::Card(F.GatePage,Id);
        const float X=R.X,Y=R.Y,W=R.W,H=R.H;
        const bool Picked=Id==(Slots?F.GateSlot:F.GateMode);
        const bool Hover=F.Pointer.Over(X,Y,W,H);
        if(!Slots){
            JourneyArt::Panel(HUD,Canvas,Id,L,T,U,Y,Picked,Hover,false,nullptr,false);
            continue;
        }
        const auto Hue=Active;
        Box(X-2,Y-2,W+4,H+4,Picked?Hue:Hover?Soft:Grid);
        Box(X,Y,W,H,Picked||Hover?Raised:Panel);
        {
            const auto* Save=F.PreviewSlot(F.GateMode,Id);
            const bool Protected=!Save||Save->ReadOnly();
            const bool Used=Save&&Save->CampaignSeed;
            Box(X,Y,65,H,Picked?Hue:Grid);
            Label(FString::Printf(TEXT("%02d"),Id+1),X+32,Y+20,27,Picked?Ink:White,true);
            auto Detail=[&](const FString& Value,float DY,float Size,FLinearColor Tint,float Width){
                const float Measured=FluxTextWidth(Value,Size);
                Label(Value,X+86,Y+DY,Measured>Width?Size*(Width/Measured):Size,Tint);
            };
            const bool Backup=Used&&!Protected&&!MyRange&&Save->Recovered();
            Detail(Used?FString::Printf(TEXT("%s    /    %s"),Crew::Name(Save->Hero),*Save->CallingName()):
                FString(Protected?TEXT("Unavailable"):MyRange?TEXT("Empty slot"):TEXT("New operator")),9,22,White,Backup?262:363);
            Detail(Protected?TEXT("Protected checkpoint"):Used?DeploymentBrief::Slot(*Save):
                FString(MyRange?TEXT("Deploy an operator here first"):TEXT("Start a new build")),42,17,Protected?Danger:Soft,363);
            if(MyRange){
                Label(Protected?TEXT("LOCKED"):Used?TEXT("TRY  >"):TEXT("--"),X+516,Y+26,17,Protected?Danger:Used?Hue:Soft,true);
            }else if(Used&&!Protected){
                const bool OverDelete=F.Pointer.Over(X+467,Y+15,98,46);
                Box(X+467,Y+15,98,46,OverDelete?Danger:Ink);
                Label(TEXT("X  Delete"),X+516,Y+27,16,OverDelete?Ink:Danger,true);
                if(Backup)Label(TEXT("BACKUP"),X+390,Y+13,15,Tints[2],true);
            }else Label(Protected?TEXT("LOCKED"):TEXT("NEW"),X+514,Y+26,17,Protected?Danger:Hue,true);
        }
    }
    if(MyRange){
        for(int I=0;I<2;++I){
            const float X=I?1001.f:52.f;
            Box(X,587,227,49,F.Pointer.Over(X,587,227,49)?Grid:Raised);
            Label(I?TEXT("RB / E    Next mode"):TEXT("LB / Q    Prior mode"),X+113,600,17,White,true);
        }
        Label(Notice.IsEmpty()?FString(TEXT("Practice with a copy. Your operator and gear stay saved.")):Notice,640,603,17,Soft,true);
    }else if(Slots){
        Label(Notice.IsEmpty()?FString(TEXT("Each slot has its own operator, gear and progress.")):Notice,52,602,18,Notice.IsEmpty()?Soft:White);
        const auto Rng=LaunchGate::Range;
        const bool Over=F.Pointer.Over(Rng.X,Rng.Y,Rng.W,Rng.H);
        Box(Rng.X,Rng.Y,Rng.W,Rng.H,Over?Tints[0]:Raised);
        Label(TEXT("Y / R   Try this slot at the range"),Rng.Center(),600,18,Over?Ink:White,true);
    }else{
        Label(TEXT("Stick, D-pad or arrows to move"),965,99,16,Soft);
        const bool Read=F.Pointer.Over(52,587,382,49);
        Box(52,587,382,49,Read?Tints[0]:Raised);
        Box(52,587,4,49,Tints[0]);
        Label(TEXT("L3 / L    Field Guide"),243,589,19,Read?Ink:White,true);
        Label(TEXT("Controls    /    Class powers    /    Enemies"),243,612,15,Read?Ink:Tints[0],true);
        const auto Mine=LaunchGate::TryBuild;
        const bool Over=F.Pointer.Over(Mine.X,Mine.Y,Mine.W,Mine.H);
        Box(Mine.X,Mine.Y,Mine.W,Mine.H,Over?Tints[1]:Raised);
        Box(Mine.X,Mine.Y,4,Mine.H,Tints[1]);
        Label(TEXT("Y / R    Train my operator"),Mine.Center(),589,19,Over?Ink:White,true);
        Label(TEXT("Practice with a saved build"),Mine.Center(),614,14,Over?Ink:Tints[1],true);
        const auto Rng=LaunchGate::Range;
        const bool Hover=F.Pointer.Over(Rng.X,Rng.Y,Rng.W,Rng.H);
        Box(Rng.X,Rng.Y,Rng.W,Rng.H,Hover?Tints[0]:Raised);
        Box(Rng.X,Rng.Y,4,Rng.H,Tints[0]);
        Label(TEXT("X / T    Practice Range"),Rng.Center(),589,19,Hover?Ink:White,true);
        Label(TEXT("All weapons    /    No save slot needed"),Rng.Center(),614,14,Hover?Ink:Tints[0],true);
    }
    Box(0,646,1280,1,Grid);
    auto Button=[&](float X,float W,const FString& Caption,FLinearColor Color,bool Primary=false){
        const bool Bright=Primary||F.Pointer.Over(X,659,W,48);
        Box(X,659,W,48,Bright?Color:Raised);
        Box(X,659,3,48,Color);
        Label(Caption,X+W*.5f,672,18,Bright?Ink:White,true);
    };
    Button(52,208,TEXT("VIEW / O    Settings"),Active);
    Button(272,264,F.Tune[4]<0?TEXT("R3 / I    Invert Y    ON"):TEXT("R3 / I    Invert Y    OFF"),Active);
    Button(548,490,MyRange?TEXT("A / ENTER    Practice with copy"):Slots?TEXT("A / ENTER    Choose operator"):TEXT("A / ENTER    Choose save slot"),Active,true);
    Button(1050,196,Slots?TEXT("B / ESC    Back"):TEXT("B / ESC    Exit"),Slots?Active:Danger);
    if(DeletePrompt){
        HUD.DrawRect(FLinearColor(0,0,0,.8f),0,0,Canvas.SizeX,Canvas.SizeY);
        Box(280,215,720,282,Panel);
        Box(280,215,720,4,Danger);
        Label(FString::Printf(TEXT("Delete %s slot %02d?"),Title(F.GateMode),F.GateSlot+1),640,245,32,White,true);
        const auto* Target=F.PreviewSlot(F.GateMode,F.GateSlot);
        if(Target){
            const FString Build=FString::Printf(TEXT("%s     /     Level %d     /     %s"),Crew::Name(Target->Hero),Target->Level,*DeploymentBrief::Location(*Target));
            const float Length=FluxTextWidth(Build,22);
            Label(Build,640,308,Length>628?22.f*(628/Length):22.f,Active,true);
        }
        Label(TEXT("All gear, skills and progress in this slot will be removed."),640,350,20,Soft,true);
        Box(319,402,312,56,Active);
        Label(TEXT("A / ENTER     Keep slot"),475,418,19,Ink,true);
        const bool Armed=F.GateClock>=DeleteReady;
        const bool Hot=Armed&&F.Pointer.Over(649,402,312,56);
        Box(649,402,312,56,Hot?Danger:Ink);
        Label(TEXT("X / DEL     Delete slot"),805,418,19,Hot?Ink:Armed?Danger:Soft,true);
    }
}

#if !UE_BUILD_SHIPPING
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
void FluxLaunchGateTrial(AField& F,APlayerController& PC,float Before)
{
    if(!F.Test||!F.TrialMode||!F.P||F.Automation||F.Practice||F.Proof.Active||
        !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||
        !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("LaunchGate FAIL requires an isolated test profile"));
        FPlatformMisc::RequestExit(false);return;
    }
    auto At=[&](float T){return Before<T&&F.Clock>=T;};
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Tap=[&](FKey Key,float T){
        if(At(T)||At(T+.08f))
            PC.InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool Valid,const TCHAR* StepName){
        if(!Valid){
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("LaunchGate FAIL %s mode=%d slot=%d page=%d open=%d ready=%d"),StepName,F.GateMode,F.GateSlot,F.GatePage,F.GateEnabled,F.Ready);
        }
    };
    if((At(.78f)||At(1.94f)||At(3.35f))&&FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
        FScreenshotRequest::RequestScreenshot(false);
    if(At(.6f))Check(F.GateEnabled&&!F.GatePage&&!F.Ready,TEXT("startup"));
    Tap(EKeys::Gamepad_DPad_Right,1.f);
    Tap(EKeys::Gamepad_FaceButton_Bottom,1.3f);
    Tap(EKeys::Gamepad_DPad_Down,1.6f);
    if(At(2.f))Check(F.GateEnabled&&F.GatePage==1&&F.GateMode==1&&F.GateSlot==2,TEXT("slot navigation"));
    Tap(EKeys::Gamepad_FaceButton_Bottom,2.2f);
    if(At(3.f))Check(!F.GateEnabled&&!F.Ready&&F.P->JourneyId==1&&F.P->ProfileSlot==2,TEXT("operator"));
    Tap(EKeys::Gamepad_FaceButton_Right,3.55f);
    if(At(3.82f))Check(F.GateEnabled&&F.GatePage==1&&F.GateSlot==2,TEXT("back to slots"));
    Tap(EKeys::Gamepad_FaceButton_Left,3.95f);
    if(At(4.5f)){
        Check(F.Journey.DeletePrompt,TEXT("confirmation"));
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(false);
    }
    Tap(EKeys::Gamepad_FaceButton_Bottom,4.7f);
    if(At(4.95f))Check(!F.Journey.DeletePrompt&&F.P->CampaignSeed!=0,TEXT("cancel deletion"));
    Tap(EKeys::Gamepad_FaceButton_Left,5.1f);
    Tap(EKeys::Gamepad_FaceButton_Left,5.7f);
    if(At(6.f)){
        const auto* Cleared=F.PreviewSlot(1,2);
        Check(!F.Journey.DeletePrompt&&Cleared&&!Cleared->CampaignSeed,TEXT("slot cleared"));
    }
    Tap(EKeys::Gamepad_FaceButton_Right,6.15f);
    if(At(6.4f))Check(F.GateEnabled&&F.GatePage==0,TEXT("back to title"));
    if(At(6.6f)||At(6.9f)){
        F.Pointer.Synthetic=true;
        F.Pointer.Px=At(6.6f)?JourneyArt::X(FluxJourney::Swarm)+.5f*JourneyArt::Width:1000.f;
        F.Pointer.Py=At(6.6f)?300:540;
        F.Pointer.Inject=true;
    }
    if(At(7.4f)){
        Check(!F.GateEnabled&&!F.Ready&&F.P->JourneyId==2&&F.P->ProfileSlot==9,TEXT("click swarm slot 10"));
        // The trial backend deliberately cannot persist. Simulate a failed
        // write, verify the retry notice and block changing the active save.
        Check(!F.SaveFail&&!F.P->SaveRevision(),TEXT("disposable profile"));
        F.SaveFail=true;
    }
    Tap(EKeys::Gamepad_FaceButton_Right,7.6f);
    if(At(7.95f)){
        Check(F.GateEnabled&&F.GatePage==1&&F.GateSlot==9&&F.SaveFail&&
            F.Journey.Notice.Contains(TEXT("unsaved")),TEXT("retry stays visible at slots"));
        const auto* Current=F.P.Get();
        const auto* Blank=F.PreviewSlot(FluxJourney::Lifeline,9);
        Check(Blank&&!Blank->CampaignSeed&&!F.SelectSlot(FluxJourney::Lifeline,9)&&
            F.P.Get()==Current&&!Blank->CampaignSeed&&F.Journey.Notice.Contains(TEXT("Retry")),
            TEXT("an unsaved profile cannot be replaced"));
        F.SaveFail=false;
    }
    Tap(EKeys::Gamepad_FaceButton_Bottom,8.2f);
    if(At(8.62f)){
        Check(!F.GateEnabled&&F.P->JourneyId==FluxJourney::Swarm&&F.P->ProfileSlot==9&&
            !F.Ready&&!F.P->SaveRevision(),TEXT("same operator resumes without writing"));
    }
    // Reach the regular player-facing operator desks via the gate. The
    // quick mode picker used for journal tests has a different Back action.
    auto Visit=[&](float Start,int32 Mode,const TCHAR* Label){
        Tap(EKeys::Gamepad_DPad_Up,Start);
        Tap(EKeys::Gamepad_DPad_Right,Start+.31f);
        Tap(EKeys::Gamepad_FaceButton_Bottom,Start+.62f);
        if(At(Start+.84f))Check(F.GateEnabled&&F.GatePage==1&&F.GateMode==Mode&&
            F.GateSlot==0&&F.P->JourneyId==Mode-1,TEXT("new journey previews an independent slot"));
        Tap(EKeys::Gamepad_FaceButton_Bottom,Start+.98f);
        if(At(Start+1.64f)){
            Check(!F.Ready&&!F.GateEnabled&&F.GateClock>0&&F.Deck.Visible&&F.P->ProfileSlot==0&&
                F.P->JourneyId==Mode&&!F.P->SaveRevision()&&!F.SaveFail,TEXT("deployment briefing from slots"));
            if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                    (FString(TEXT("Launch"))+Label+TEXT(".png")),false,false);
        }
    };
    Visit(8.92f,FluxJourney::Lifeline,TEXT("Lifeline"));
    Visit(10.86f,FluxJourney::Outlands,TEXT("Outlands"));
    Tap(EKeys::Gamepad_FaceButton_Right,12.86f);
    if(At(13.25f)){
        const UFluxSave* Rescue=F.PreviewSlot(FluxJourney::Lifeline,0);
        Check(F.GateEnabled&&F.GatePage==1&&F.GateMode==FluxJourney::Outlands&&F.GateSlot==0&&
            !F.ConfirmQuit&&Rescue&&Rescue!=F.P.Get()&&Rescue->CampaignSeed&&!Rescue->SaveRevision()&&
            !F.P->SaveRevision(),TEXT("Back restores Outlands slots and preserves the Lifeline operator"));
        UE_LOG(LogTemp,Display,TEXT("LaunchGate complete %s retry=1 writes=0 briefings=2"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"));
        FPlatformMisc::RequestExit(false);
    }
}
#endif
