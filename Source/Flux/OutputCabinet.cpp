#include "OutputCabinet.h"
#include "AdaptiveLens.h"

int32 FluxRenderEstimate();
#include "Field.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Type.h"

namespace OutputDesk
{
    static bool Isolated(const AField& F)
    {
        return F.Test || F.Automation || GIsAutomationTesting || IsRunningCommandlet() || GIsEditor ||
            FApp::IsUnattended() || FParse::Param(FCommandLine::Get(),TEXT("NullRHI")) ||
            FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
    }
    static void Config(FOutputSettings& S,bool Write,const FString& File=GGameUserSettingsIni)
    {
        if(!GConfig || File.IsEmpty())return;
        constexpr const TCHAR* Group=TEXT("Flux.Output");
        static const TCHAR* const Names[]={TEXT("Master"),TEXT("Effects"),TEXT("Flash"),
                                          TEXT("Edges"),TEXT("Lighting"),TEXT("FrameCap"),TEXT("VSync"),TEXT("RenderScale")};
        static_assert(UE_ARRAY_COUNT(Names)==Count);
        for(int I=0;I<Count;++I)
        {
            if(Write)GConfig->SetInt(Group,Names[I],Get(S,I),File);
            else
            {
                // Strict decimal tokens. A partial parse could mute everything.
                FString Raw;
                if(GConfig->GetString(Group,Names[I],Raw,File))
                    for(int J=0;J<Steps(I);++J)
                        if(Raw==FString::FromInt(At(I,J))){S.*Keys[I]=At(I,J);break;}
            }
        }
        Sanitize(S);
        if(Write)
        {
            GConfig->SetInt(Group,TEXT("CompactHUD"),S.Compact,File);
            GConfig->SetInt(Group,TEXT("SightFocus"),S.SightFocus,File);
            GConfig->SetInt(Group,TEXT("NorthUp"),S.NorthUp,File);
            GConfig->SetInt(Group,TEXT("BoldMap"),S.BoldMap,File);
            GConfig->Flush(false,File);
        }
        else
        {
            FString Choice;
            S.SightFocus=GConfig->GetString(Group,TEXT("SightFocus"),Choice,File)&&Choice==TEXT("0")?0:1;
            S.Compact=GConfig->GetString(Group,TEXT("CompactHUD"),Choice,File)&&Choice==TEXT("1")?1:0;
            S.NorthUp=GConfig->GetString(Group,TEXT("NorthUp"),Choice,File)&&Choice==TEXT("1")?1:0;
            S.BoldMap=GConfig->GetString(Group,TEXT("BoldMap"),Choice,File)&&Choice==TEXT("1")?1:0;
        }
    }

#if !UE_BUILD_SHIPPING
    // Only the disposable ExitReplay profile can exercise disk persistence.
    // Read the legacy layout first, then load the new values from a cold cache.
    bool TryOutputFile(AField& F,const FString& File,bool AfterReload)
    {
        if(!F.Test||!F.TrialMode||F.Automation||!GConfig||File.IsEmpty()||File==GGameUserSettingsIni||
           !FParse::Param(FCommandLine::Get(),TEXT("FluxExitReplay"))||
           !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||
           !FPaths::IsUnderDirectory(File,FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir())))return false;
        FOutputSettings Stored;
        if(!AfterReload)
        {
            Stored.NorthUp=Stored.BoldMap=1;
            Config(Stored,false,File);
            if(Stored.NorthUp!=0||Stored.BoldMap!=0)return false;
            GConfig->SetString(TEXT("Flux.Output"),TEXT("NorthUp"),TEXT("1bad"),File);
            GConfig->SetString(TEXT("Flux.Output"),TEXT("BoldMap"),TEXT("1"),File);
            Config(Stored,false,File);
            if(Stored.NorthUp!=0||Stored.BoldMap!=1)return false;
            GConfig->SetString(TEXT("Flux.Output"),TEXT("NorthUp"),TEXT("1"),File);
            GConfig->SetString(TEXT("Flux.Output"),TEXT("BoldMap"),TEXT("1bad"),File);
            Config(Stored,false,File);
            if(Stored.NorthUp!=1||Stored.BoldMap!=0)return false;
            // Both cached tokens must be invalid before the real save so that
            // a missing write for either setting fails the cold reload.
            GConfig->SetString(TEXT("Flux.Output"),TEXT("NorthUp"),TEXT("1bad"),File);
            Stored.BoldMap=1;
            Stored.SightFocus=0;
            Stored.Compact=1;
            Stored.Flash=50;Stored.Scale=-90;
            Config(Stored,true,File);
            return true;
        }
        Config(Stored,false,File);
        return Stored.NorthUp==1&&Stored.BoldMap==1&&Stored.SightFocus==0&&Stored.Compact==1&&Stored.Flash==50&&Stored.Scale==-90;
    }
#endif

    static FString Value(int I,int V)
    {
        if(I>=Edges && !V)return TEXT("Default");
        if(I==Edges)return V==1?TEXT("FXAA"):V==2?TEXT("TAA"):TEXT("TSR");
        if(I==Lighting)return V==1?TEXT("Fast"):V==2?TEXT("Detail"):TEXT("Shafts");
        if(I==Limit)return V<0?FString(TEXT("Uncapped")):FString::Printf(TEXT("%d FPS"),V);
        if(I==Sync)return V==1?TEXT("Off"):TEXT("On");
        if(I==Scale&&FluxLens::Automatic(V))return FString::Printf(TEXT("Auto %d"),-V);
        if(I==Flash && !V)return TEXT("Minimal");
        if(I<=Effects && !V)return TEXT("Muted");
        return FString::Printf(TEXT("%d%%"),V);
    }
}

void FOutputCabinet::Init(AField& F)
{
#if WITH_EDITOR && !UE_BUILD_SHIPPING
    if(F.Test&&F.TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxAperture"))&&
       FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        Applied={};
        FParse::Value(FCommandLine::Get(),TEXT("FluxEdges="),Applied.Edges);
        FParse::Value(FCommandLine::Get(),TEXT("FluxGrade="),Applied.Lighting);
        int32 Hz=0;
        if(FParse::Value(FCommandLine::Get(),TEXT("FluxAutoScale="),Hz)&&Hz>0&&FluxLens::Automatic(-Hz))Applied.Scale=-Hz;
        OutputDesk::Sanitize(Applied);
        FluxApplyOutput(F,Applied);
        return;
    }
#endif
    if(OutputDesk::Isolated(F) || F.Proof.Active || F.Proof.Leaving)return;
    Applied={};
    // A first run opts in. A saved native scale (0) or manual percentage wins.
    Applied.Scale=-60;
    OutputDesk::Config(Applied,false);
    FluxApplyOutput(F,Applied);
}

void FOutputCabinet::Restore(AField& F)
{
    Active=false;ReceiptUntil=PreviewUntil=0;
    const bool UpdateBackend=OutputDesk::BackendDifferent(Applied,BeforeRange);
    Draft=Applied=BeforeRange;
    if(UpdateBackend&&!OutputDesk::Isolated(F))FluxApplyOutput(F,Applied);
}

void FOutputCabinet::Input(AField& F,APlayerController& PC,bool Accept)
{
    auto Tap=[&](FKey A,FKey B){return PC.WasInputKeyJustPressed(A)||PC.WasInputKeyJustPressed(B);};
    auto Held=[&](FKey A,FKey B){return PC.IsInputKeyDown(A)||PC.IsInputKeyDown(B);};
    OutputDesk::FKeys K;
    K.Cancel=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Tap(EKeys::Gamepad_Special_Left,EKeys::O)
        ||Tap(EKeys::Gamepad_Special_Right,EKeys::Tab);
    K.Layout=Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q);
    K.Sight=Tap(EKeys::Gamepad_RightShoulder,EKeys::E);
    K.NorthUp=Tap(EKeys::Gamepad_RightThumbstick,EKeys::N);
    K.BoldMap=Tap(EKeys::Gamepad_LeftThumbstick,EKeys::H);
    K.Up=Tap(EKeys::Gamepad_DPad_Up,EKeys::Up);
    K.Down=Tap(EKeys::Gamepad_DPad_Down,EKeys::Down);
    K.Left=Tap(EKeys::Gamepad_DPad_Left,EKeys::Left);
    K.Right=Tap(EKeys::Gamepad_DPad_Right,EKeys::Right);
    K.HoldLeft=Held(EKeys::Gamepad_DPad_Left,EKeys::Left);
    K.HoldRight=Held(EKeys::Gamepad_DPad_Right,EKeys::Right);
    K.Sample=Tap(EKeys::Gamepad_FaceButton_Left,EKeys::R);
    K.Defaults=Tap(EKeys::Gamepad_FaceButton_Top,EKeys::D);
    K.Accept=Accept||PC.WasInputKeyJustPressed(EKeys::Enter);
    auto Click=[&](float X,float Y,float W,float H){return F.Pointer.Hit(X+104,Y+57,W,H);};
    K.Cancel|=Click(246,542,223,57);
    K.Accept|=Click(20,542,220,57);
    K.Sample|=Click(487,542,218,57);
    K.Defaults|=Click(738,542,318,57);
    K.Layout|=Click(350,26,418,64);
    K.Sight|=Click(24,502,592,32);
    K.BoldMap|=Click(650,457,390,40);
    K.NorthUp|=Click(650,502,390,32);
    for(int32 I=0;I<OutputDesk::Count;++I){
        const float Top=127.f+I*45.f+(I>=3?24.f:0.f);
        if(!Click(32,Top,592,40))continue;
        Row=I;
        if(F.Pointer.X>=374){K.Left=F.Pointer.X<642;K.Right=!K.Left;}
    }
    const bool Dirty=Changed();
    const bool UpdateBackend=OutputDesk::BackendDifferent(Draft,Applied);
    const auto Result=Step(K,F.Clock);
    if(Result==OutputDesk::EAction::None)return;
    const bool Live=!OutputDesk::Isolated(F);
    if(Result==OutputDesk::EAction::Preview)
    {
        PreviewUntil=F.Clock+.85f;
        if(Live)FluxPreviewSound(F,Draft);
        return;
    }
    Returned=Result==OutputDesk::EAction::Cancel;
    ReceiptUntil=Dirty?F.Clock+2.5f:0;
    PreviewUntil=0;
    // Returning to the parent panel never doubles as a control edit or weapon input.
    F.Lighthouse.SettingsFence=true;
    if(!Returned && Live)
    {
        if(UpdateBackend)FluxApplyOutput(F,Applied);
        if(!F.Proof.Active && !F.Proof.Leaving)OutputDesk::Config(Applied,true);
    }
}

void FOutputCabinet::Draw(AFluxHUD& HUD,const AField& F,UCanvas* Canvas) const
{
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float X=Canvas->SizeX*.5f-536*U,Y=Canvas->SizeY*.5f-303*U;
    const FLinearColor Dark(.005f,.016f,.029f),Panel(.013f,.035f,.057f),Cell(.025f,.062f,.086f);
    const FLinearColor Ink(.002f,.012f,.023f),Ice(.13f,.94f,.83f),Gold(1,.6f,.19f),White(.94f,.98f,1),Soft(.54f,.72f,.79f);
    auto Box=[&](float L,float T,float W,float H,FLinearColor C){HUD.DrawRect(C,X+L*U,Y+T*U,W*U,H*U);};
    auto Label=[&](const FString& Msg,float L,float T,float Size,FLinearColor C,bool Center=false){
        FluxText(Canvas,Msg,X+L*U,Y+T*U,Size*U,C,Center);
    };
    HUD.DrawRect(FLinearColor(.001f,.006f,.012f,.86f),0,0,float(Canvas->SizeX),float(Canvas->SizeY));
    Box(0,0,1072,606,Dark);Box(0,0,1072,4,Ice);
    Label(TEXT("CONTROL ROOM     /     SYSTEM"),32,24,16,Ice);
    Label(TEXT("Audio & display"),30,51,36,White);
    const bool Dirty=Changed();
    Box(350,26,418,64,Panel);
    const bool ChangedHud=Draft.Compact!=Applied.Compact;
    Box(350,26,4,64,ChangedHud?Gold:Ice);
    Label(TEXT("LB / Q    Combat HUD"),369,34,19,White);
    Label(Draft.Compact?TEXT("COMPACT"):TEXT("FULL"),681,35,18,ChangedHud?Gold:Ice,true);
    Label(Draft.Compact?TEXT("Fewer shortcuts and idle stats"):TEXT("All shortcuts and XP details"),369,63,16,Soft);
    Box(794,34,246,44,Panel);
    const bool IsPreview=OutputDesk::Isolated(F);
    Label(F.Proof.Active?TEXT("RANGE ONLY"):IsPreview?TEXT("PREVIEW ONLY"):Dirty?TEXT("CHANGES PENDING"):TEXT("CURRENT SETTINGS"),917,46,17,Dirty?Gold:Soft,true);

    static const TCHAR* const Names[]={TEXT("Master volume"),TEXT("Sound effects"),TEXT("Flash intensity"),
        TEXT("Anti-aliasing"),TEXT("Lighting"),TEXT("Frame limit"),TEXT("Vertical sync"),TEXT("3D render scale")};
    static_assert(UE_ARRAY_COUNT(Names)==OutputDesk::Count);
    Label(TEXT("AUDIO  &  COMFORT"),32,104,16,Soft);
    Label(TEXT("D-pad / arrows    Select and adjust"),302,104,16,Ice);
    Label(TEXT("DISPLAY"),32,262,16,Soft);
    for(int I=0;I<OutputDesk::Count;++I)
    {
        const bool Focus=I==Row;
        const float Top=127.f+I*45.f+(I>=3?24.f:0.f);
        const int V=OutputDesk::Get(Draft,I),J=OutputDesk::Index(I,V),N=OutputDesk::Steps(I);
        Box(32,Top,592,40,Focus?Ice:Panel);
        const auto TextColor=Focus?Ink:White;
        if(V!=OutputDesk::Get(Applied,I))Box(32,Top,6,40,Gold);
        Label(Names[I],51,Top+8,20,TextColor);
        const int Marks=I<=OutputDesk::Effects?N-1:N;
        const float Pitch=178.f/Marks;
        for(int S=0;S<Marks;++S)
            Box(270+S*Pitch,Top+16,Pitch-2,9,(Marks==N?S==J:S<J)?(Focus?Ink:Ice):(Focus?FLinearColor(.085f,.52f,.48f):Cell));
        if(Focus&&J>0)Label(TEXT("<"),470,Top+8,20,Ink);
        if(Focus&&J+1<N)Label(TEXT(">"),594,Top+8,20,Ink);
        Label(OutputDesk::Value(I,V),538,Top+8,19,TextColor,true);
    }

    static const TCHAR* const Copy[][3]={
        {TEXT("Sets overall game volume."),TEXT("Lower it for a quieter mix."),TEXT("Zero mutes the game.")},
        {TEXT("Adjust weapons and cues"),TEXT("against ambient sound."),TEXT("Keep warnings audible.")},
        {TEXT("Softens bright combat cues."),TEXT("Minimal keeps danger signs"),TEXT("and avoids full intensity.")},
        {TEXT("FXAA costs less. TAA smooths"),TEXT("motion. TSR can restore fine"),TEXT("detail at lower render scales.")},
        {TEXT("Fast trims light and shadows."),TEXT("Detail adds reflections."),TEXT("Shafts adds light in the mist.")},
        {TEXT("Lower caps can smooth pacing."),TEXT("Uncapped can increase heat."),TEXT("Sync may limit actual FPS.")},
        {TEXT("On can reduce tearing."),TEXT("Off can reduce input delay."),TEXT("Your driver can override it.")},
        {TEXT("Lower for a lighter GPU load."),TEXT("Go past 100% for Auto."),TEXT("Menus stay at full resolution.")}
    };
    static_assert(UE_ARRAY_COUNT(Copy)==OutputDesk::Count);
    Box(650,110,390,342,Panel);
    Label(Names[Row],676,134,26,White);
    Box(676,183,337,1,Cell);
    Label(TEXT("ACTIVE"),676,204,15,Soft);
    Label(TEXT("PREVIEW"),863,204,15,Gold);
    Label(OutputDesk::Value(Row,OutputDesk::Get(Applied,Row)),676,231,22,White);
    Label(TEXT(">"),826,231,22,Soft);
    Label(OutputDesk::Value(Row,OutputDesk::Get(Draft,Row)),863,231,22,Gold);
    const bool Auto=FluxLens::Automatic(Draft.Scale);
    if(Row==OutputDesk::Scale&&Auto)
    {
        const int Target=FluxLens::Target(Draft.Scale,Draft.Cap);
        Label(FString::Printf(TEXT("Aim for %d FPS in combat."),Target),676,293,19,White);
        Label(!Draft.Edges||Draft.Edges==3?TEXT("TSR rebuilds fine detail."):TEXT("Try TSR for sharper edges."),676,322,19,White);
        Label(TEXT("Menus stay at full resolution."),676,351,19,White);
    }
    else for(int J=0;J<3;++J)Label(Copy[Row][J],676,293.f+J*29.f,19,White);
    Box(676,403,337,1,Cell);
    if(F.Clock<PreviewUntil)
        Label(IsPreview?TEXT("Sound test unavailable"):Draft.Master&&Draft.Effects?TEXT("Sound test"):TEXT("Muted at these levels"),676,426,19,Gold);
    else if(Row==OutputDesk::Lighting)
        Label(Draft.Lighting==3?TEXT("Highest cost. Needs high shadows."):TEXT("Default uses the district lighting."),676,426,17,Soft);
    else if(Row==OutputDesk::Edges)
        Label(Draft.Edges==3?TEXT("TSR uses more GPU time."):Auto?TEXT("Auto defaults to TSR."):TEXT("Game default is TAA."),676,426,18,Soft);
    else if(Row==OutputDesk::Scale&&Auto)
    {
        const int LiveScale=FluxLens::Automatic(Applied.Scale)?FluxRenderEstimate():0;
        Label(LiveScale?FString::Printf(TEXT("Current 3D scale    ~%d%%"),LiveScale):
            FString(TEXT("Auto adapts on supported GPUs.")),676,426,17,Soft);
    }
    else if(Row>=OutputDesk::Limit)
        Label(TEXT("Default uses game settings."),676,426,18,Soft);
    else if(Row==OutputDesk::Flash)
        Label(TEXT("Full adds extra sparks. Shake is separate."),676,426,17,Soft);
    else
        Label(FString::Printf(TEXT("Effects volume in mix    %d%%"),(Draft.Master*Draft.Effects+50)/100),676,426,18,Soft);
    Label(Draft.SightFocus?TEXT("RB / E    Fade shortcuts while aiming       ON"):TEXT("RB / E    Fade shortcuts while aiming       OFF"),
          34,512,16,Draft.SightFocus!=Applied.SightFocus?Gold:Ice);
    const auto BoldColor=Draft.BoldMap!=Applied.BoldMap?Gold:Ice;
    const auto MapColor=Draft.NorthUp!=Applied.NorthUp?Gold:Ice;
    Box(650,457,390,40,Panel);Box(650,457,4,40,BoldColor);
    Label(TEXT("L3 / H    Bold map"),676,467,17,White);
    Label(Draft.BoldMap?TEXT("ON"):TEXT("OFF"),951,467,17,BoldColor,true);
    Box(650,502,390,32,Panel);Box(650,502,4,32,MapColor);
    Label(TEXT("R3 / N    Minimap"),676,508,17,White);
    Label(Draft.NorthUp?TEXT("NORTH UP"):TEXT("ROTATING"),951,508,17,MapColor,true);
    Box(32,537,1008,1,Cell);
    Label(TEXT("A / Enter    Apply"),34,562,18,Ice);
    Label(TEXT("B / Esc    Discard"),273,562,18,White);
    Label(TEXT("X / R    Test sound"),518,562,18,White);
    Label(TEXT("Y / D    Preview defaults"),772,562,18,White);
}
