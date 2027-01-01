#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "FluxWeakspot.h"
#include "Components/BoxComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Animated, isolated input trial. Contact, attribution, cooldown, UI and
// reload behavior all run on the normal player tick. Never touch a slot.
void FluxEdgeArtsTrial(AField& F,APlayerController& PC,float Previous)
{
    enum EAction:int { Catch,Counter,Opener,Follow,Heavy,Blocked,Release,Rest };
    struct FRun
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<AActor> Wall;
        FVector Secondary=FVector::ZeroVector;
        FKey Button=EKeys::X;
        EAction Action=Catch;
        int Checks=0,Shots=0,Form=0,Forms=0,Ordinary=0,Clicks=0,Layouts=0,Ammo=0,Levels=0;
        int Hits=0,Serial=0,Paid=0,Credits=0,Drive=0,Marks=0,Training=0,Kills=0;
        float Since=0.f,Next=0.f;
        bool Pressed=false,Running=false,Seen=false,Captured=false,Guarded=false,Done=false;
    };
    static FRun Run;
    if(Run.Owner.Get()!=&F||Previous<=0.f){Run=FRun{};Run.Owner=&F;}
    if(Run.Done)return;
    const float T=F.Clock;
    const TCHAR* Args=FCommandLine::Get();
    auto& E=F.Blades;
    auto& A=E.Arts;
    auto& Flow=A.Flow;
    auto Stop=[&](bool OK)
    {
        Run.Done=true;
        F.TrialFail|=!OK;
        if(Run.Wall.IsValid())Run.Wall->Destroy();
        UE_LOG(LogTemp,Display,TEXT("EdgeArts complete %s forms=%d guard=%d counters=%d finishes=%d paid=%d normal=%d layouts=%d clicks=%d checks=%d shots=%d"),
            OK?TEXT("PASS"):TEXT("FAIL"),Run.Forms,A.Caught,A.Counters,A.Finishes,A.Paid,Run.Ordinary,
            Run.Layouts,Run.Clicks,Run.Checks,Run.Shots);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool OK,const TCHAR* Why)
    {
        ++Run.Checks;
        if(!OK)
        {
            UE_LOG(LogTemp,Error,TEXT("EdgeArts FAIL %s t=%.3f form=%d phase=%d serial=%d hits=%d paid=%d drive=%d rest=%.2f use=%d open=%d page=%d row=%d side=%d item=%d"),
                Why,T,Run.Form,int(Run.Action),E.Serial,E.Hits,A.Paid,Flow.Drive(E.Id),Flow.Rest(E.Id),
                int(Flow.Swing.Use),int(E.Open),int(A.Page),A.Row,A.Side,E.Id);
            Stop(false);
        }
        return OK;
    };
    const float Deadline=18.f+EdgeArts::Forms*7.f;
    if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&!F.TrialFail&&
        F.P&&F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&!F.SaveFail&&
        !F.Dead&&T<Deadline&&FParse::Param(Args,TEXT("FluxEdgeArts"))&&FParse::Param(Args,TEXT("NoGamepad"))&&
        FParse::Param(Args,TEXT("RenderOffscreen")),TEXT("isolated transient player")))return;
    auto& P=*F.P;
    auto& B=P.Edges;
    auto At=[&](float Time){return Previous<Time&&T>=Time;};
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Key=[&](FKey K,bool Down)
    {
        PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Tap=[&](FKey K,float When){if(At(When)||At(When+.071f))Key(K,At(When));};
    auto Click=[&](float When,float X,float Y)
    {
        if(!At(When))return;
        auto& M=F.Pointer;
        M.Synthetic=M.Inject=true;M.Width=2560;M.Height=1080;
        const float Zoom=FMath::Min(M.Width/1280.f,M.Height/720.f);
        M.Px=M.Width*.5f+(X-640)*Zoom;M.Py=M.Height*.5f+(Y-360)*Zoom;
        ++Run.Clicks;
    };
    auto Shot=[&](const FString& Label)
    {
        if(!FParse::Param(Args,TEXT("FluxShots")))return;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            (FString(TEXT("EdgeArts"))+Label+TEXT(".png")),false,false);
        ++Run.Shots;
    };
    const FKey Accept=EKeys::Gamepad_FaceButton_Bottom,Back=EKeys::Gamepad_FaceButton_Right;
    if(At(.15f))
    {
        F.Ready=true;
        P.CampaignSeed=F.Seed=757;
        P.Level=5;P.Wave=1;P.Hero=0;P.Spec=0;P.PetSlot=0;P.Alloy=89;P.QuickEnabled=false;
        F.Sector();
        // Sector admits only its lead contact. Reserve the chain target
        // before freezing the arrival timer for the scripted rehearsal.
        if(F.Bots.Num()==1)F.AddBot(0);
        F.Spawn=999;F.Anomaly=0;F.ToastTime=F.Aim=F.Swap=0;
        PC.SetControlRotation(FRotator::ZeroRotator);
        if(!Check(F.Bots.Num()>=2&&B.Total()==EdgeLaw::Families&&B.Worn()==0&&B.Repeat&&!E.Open&&!B.Marks(0)&&
            B.Techniques.Num()==EdgeLaw::Families&&B.ArtChoice(0)==0,TEXT("starter techniques and two opponents")))return;
        for(auto& Bot:F.Bots){Bot.Stun=999;Bot.Attack=999;Bot.HP=Bot.Max=500000;}
        Run.Secondary=F.Bots[1].Pos;
        auto& V=F.Bots[0];
        V.Pos=V.Prev=F.Nav.OnFloor(F.GetActorLocation()+FVector(183,0,0));
        V.Turn=180;F.Anim(V,.016f,0);
        Run.Ammo=F.Ammo;Run.Training=P.GunXP[P.Equipped];Run.Kills=P.Kills;
    }
    Tap(EKeys::B,.35f);
    Tap(EKeys::Gamepad_RightTrigger,.61f);
    if(At(.81f))
    {
        if(!Check(E.Open&&F.Menu&&A.Page&&!E.SkillPage&&A.Badges.IsValid()&&
            A.Badges->GetSizeX()==1024&&A.Badges->GetSizeY()==3840,TEXT("RT opens full technique atlas")))return;
        Shot(TEXT("Starter"));
    }
    Tap(EKeys::Gamepad_DPad_Right,1.f);
    Tap(Accept,1.21f);
    Tap(EKeys::Gamepad_DPad_Down,1.43f);
    Tap(EKeys::Right,1.65f);
    Tap(EKeys::Enter,1.85f);
    if(At(2.03f))
    {
        if(!Check(B.ArtChoice(0)==1&&A.Row==EdgeArts::Guard&&A.Side==1&&E.Notice.Contains(TEXT("Earn"))&&
            !B.Marks(0)&&!B.Skill(0)&&P.Alloy==89,TEXT("locked tier cannot spend or grant progress")))return;
        Shot(TEXT("Locked"));
    }
    if(At(2.24f))
    {
        for(int Family=0;Family<EdgeLaw::Families;++Family)
        {
            for(int Row=1;Row<EdgeArts::Rows;++Row)
            {
                const int XP=EdgeArts::Root(Row);
                if(!Check(!B.SetArt(Family,1<<Row)&&B.Gain(Family*EdgeLaw::Variants,XP-B.Marks(Family))&&
                    B.SetArt(Family,1<<Row)&&B.SetArt(Family,0),TEXT("cross real mastery gates with family XP")))return;
                ++Run.Levels;
            }
        }
    }
    Click(2.42f,470,509);
    if(At(2.58f)&&!Check(A.Row==EdgeArts::Apex&&A.Side==1&&!B.ArtChoice(0),TEXT("preview only until applied")))return;
    Click(2.68f,1081,657);
    if(At(2.86f))
    {
        if(!Check(B.ArtChoice(0)==64&&!B.ArtChoice(1)&&P.Alloy==89,TEXT("ultrawide pointer confirmation")))return;
        Shot(TEXT("Mastery"));
    }
    Tap(EKeys::Gamepad_LeftThumbstick,2.93f);
    if(At(3.06f)&&!Check(A.Diagram&&B.Repeat,TEXT("diagram never toggles combo repeat")))return;
    Tap(EKeys::R,3.10f);
    if(At(3.21f)&&!Check(B.ArtChoice(0)==192,TEXT("disable keeps both branch and experience")))return;
    Tap(EKeys::Gamepad_FaceButton_Left,3.28f);
    Tap(EKeys::Gamepad_RightShoulder,3.48f);
    if(At(3.65f))
    {
        if(!Check(E.Family==1&&E.Choice==12&&B.Worn()==0&&B.ArtChoice(0)==64&&A.Diagram,TEXT("browse does not equip")))return;
        Shot(TEXT("Diagram"));
    }
    Tap(EKeys::Q,3.76f);
    Tap(EKeys::Gamepad_FaceButton_Top,3.98f);
    if(At(4.12f)&&!Check(!A.Page&&E.SkillPage&&E.Family==0,TEXT("classic skills accessible")))return;
    Tap(EKeys::F,4.21f);
    if(At(4.38f)&&!Check(A.Page&&E.Open&&E.SkillPage&&!A.Diagram,TEXT("keyboard returns to techniques")))return;
    Tap(Back,4.45f);
    Tap(EKeys::Escape,4.68f);
    Click(4.93f,745,51);
    Click(5.08f,1109,565);
    if(At(5.18f)&&!Check(A.Page&&E.Open&&!E.SkillPage&&A.Diagram,TEXT("clickable techniques entry and diagram")))return;
    Tap(Back,5.21f);
    Tap(Back,5.45f);
    if(At(5.65f))
    {
        if(!Check(!E.Open&&!A.Page&&!A.Badges.IsValid()&&!F.Menu&&Run.Clicks==4&&Run.Levels==EdgeLaw::Families*(EdgeArts::Rows-1)&&
            F.Ammo==Run.Ammo&&F.Pets.Id==0,TEXT("clean return with no shot, pet or texture retained")))return;
        if(!Check(B.SetArt(0,0),TEXT("equip starter")))return;
        // Both live practice routes must refuse charged strikes, blocks and
        // confirmed-hit credit without executing a practice world tick.
        for(int I=0;I<2;++I)
        {
            TGuardValue<bool> Fence(I?F.Proof.Active:F.Practice,true);
            Flow={};Flow.Family[0].Drive=3;
            if(!Check(!A.Start(F,0,true)&&!Flow.Swing.Live()&&A.Intercept(F,9.f,false)==9.f,
                TEXT("practice cannot trigger a spender or a parry")))return;
            Flow.Start(0,0,B.Marks(0),true);
            EdgeArts::FResult Artificial;
            Artificial.Record(true,true,121.,-.11);
            A.Pay(F,E,Artificial);
            if(!Check(!A.Paid&&!A.Credits&&!A.Finishes&&Flow.Drive(0)==3&&!Flow.Swing.Paid,
                TEXT("practice rejects a stale pending payout")))return;
        }
        Flow={};
        Run.Next=5.88f;
    }
    if(T<5.85f)return;
    if(!Check(!F.Menu&&!F.Practice&&!F.Proof.Active&&F.Ammo==Run.Ammo&&P.GunXP[P.Equipped]==Run.Training&&
        P.Alloy>=89&&!F.Bots.IsEmpty(),TEXT("no stray gun XP, shot, menu action or spend")))return;
    for(auto& Bot:F.Bots){Bot.Attack=999;Bot.Stun=999;}
    if(Run.Pressed&&T-Run.Since>.068f){Key(Run.Button,false);Run.Pressed=false;}
    if(!Run.Running)
    {
        if(T<Run.Next)return;
        const int Kind=Run.Form/2;
        if(!Check(!E.Active()&&!Run.Pressed&&F.Bots.Num()>=2,TEXT("previous swing released")))return;
        if(Run.Action==Opener)
        {
            const int Route=(Run.Form%2)|(Run.Form==EdgeArts::Forms-1?1<<EdgeArts::Finish:0);
            if(!Check(B.Equip(Kind*EdgeLaw::Variants)&&B.SetArt(Kind,Route),TEXT("fit selected weapon and route")))return;
            // Each form gets a fresh meter. No direct Drive or cooldown grants.
            Flow={};E.ChainTime=0.f;
            B.Layout=Run.Form%3;
            Run.Layouts|=1<<B.Layout;
        }
        auto& V=F.Bots[0];
        auto& V2=F.Bots[1];
        const bool Group=Run.Action==Release&&Run.Form==4;
        V2.Pos=V2.Prev=Group?F.Nav.OnFloor(F.GetActorLocation()+FVector(165,194,0)):Run.Secondary;
        F.Anim(V2,.016f,0);
        const int Distance=Run.Form==12?133:183;
        V.Pos=V.Prev=F.Nav.OnFloor(F.GetActorLocation()+FVector(Distance,0,0));
        V.HP=V.Max=500000;V.Armor=0;
        if(Run.Action==Release&&Run.Form==12)F.DashCD=6.f;
        if(Run.Action==Release&&Run.Form==EdgeArts::Forms-1){V.HP=1;F.HP=.5f*P.MaxHP();}
        F.Anim(V,.016f,0);
        PC.SetControlRotation((FluxWeakspot::Center(V,108)-F.Eye->GetComponentLocation()).Rotation());
        if(Run.Action==Blocked)
        {
            auto* Wall=F.GetWorld()->SpawnActor<AActor>();
            if(!Check(IsValid(Wall),TEXT("spawn cover")))return;
            Run.Wall=Wall;
            auto* Box=NewObject<UBoxComponent>(Wall);
            Wall->SetRootComponent(Box);Box->SetBoxExtent(FVector(9,215,380));
            Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Box->SetCollisionResponseToAllChannels(ECR_Ignore);
            Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Box->SetGenerateOverlapEvents(false);Box->RegisterComponent();
            Wall->SetActorLocation(F.Eye->GetComponentLocation()+FVector(95,0,0));
        }
        Run.Button=B.Layout==0?EKeys::Gamepad_RightThumbstick:B.Layout==1?EKeys::Gamepad_DPad_Left:EKeys::Gamepad_RightShoulder;
        if(Run.Action==Follow)Run.Button=EKeys::X;
        if(Run.Action==Heavy)Run.Button=EKeys::MiddleMouseButton;
        Run.Serial=E.Serial;Run.Paid=A.Paid;Run.Credits=A.Credits;Run.Hits=E.Hits;
        Run.Drive=Flow.Drive(B.Worn());Run.Marks=B.Marks(Kind);
        Run.Seen=Run.Captured=false;Run.Running=Run.Pressed=true;
        Run.Since=T;
        Key(Run.Button,true);
        return;
    }
    if(!Check(T-Run.Since<2.f,TEXT("input reached an animation in time")))return;
    if(E.Active())
    {
        const bool Art=Run.Action==Counter||Run.Action==Blocked||Run.Action==Release;
        if(!Check(E.Serial==Run.Serial+1&&E.Id==B.Worn()&&Flow.Swing.Live()==Art&&
            Flow.Swing.Counter()==(Run.Action==Counter)&&(!Art||(Flow.Swing.Mode()==Run.Form&&E.Heavy)),
            TEXT("selected move plays once with its own animation")))return;
        Run.Seen|=F.BladeView.Visible();
        if(Run.Action==Catch&&!Run.Guarded)
        {
            F.Shield=0;F.SinceHit=1.f;F.Evade=.35f;
            F.TakeHit(1.f);
            if(!Check(!A.Caught&&Flow.GuardTime>0.f,TEXT("evaded damage does not fund a counter")))return;
            F.Evade=0.f;
            F.TakeHit(1.f);
            if(!Check(A.Caught==1&&Flow.CounterTime>0.f&&Flow.GuardLock>5.f&&Flow.Drive(E.Id)==1,
                TEXT("accepted damage opens one counter")))return;
            Run.Guarded=true;
        }
        if(!Run.Captured&&Art&&Run.Action!=Blocked&&E.Playback>=.62f&&Run.Seen)
        {
            Shot(Run.Action==Counter?FString(TEXT("Counter")):FString::Printf(TEXT("Form%02d"),Run.Form));
            Run.Captured=true;
        }
        return;
    }
    if(!Run.Seen)return;
    if(!Check(!Run.Pressed&&E.Serial==Run.Serial+1&&E.Contacted&&
        !E.Applying&&!F.BladeView.Visible(),TEXT("one complete animation, weapon restored")))return;
    if(Run.Action==Blocked)
    {
        if(!Check(E.Hits==Run.Hits&&Flow.Drive(E.Id)==EdgeArts::Full&&A.Paid==Run.Paid&&!Flow.Swing.Paid&&
            B.Marks(0)==Run.Marks&&Flow.Rest(0)==0.f&&A.Cue(F).Contains(TEXT("DRIVE KEPT")),
            TEXT("cover consumes no charge, mastery or timer and explains the miss")))return;
        if(Run.Wall.IsValid())Run.Wall->Destroy();
        Run.Action=Release;
    }
    else if(Run.Action==Release||Run.Action==Counter)
    {
        if(!Check(E.Hits>Run.Hits&&Run.Captured&&A.Paid==Run.Paid+1&&Run.Credits==A.Credits&&Flow.Swing.Paid&&
            Flow.Drive(E.Id)==Run.Drive-Flow.Swing.Price()&&Flow.Rest(E.Id)>0.f,
            TEXT("one confirmed contact cost even on multi-hit techniques")))return;
        if(Run.Action==Counter)
        {
            if(!Check(A.Counters==1&&A.Caught==1&&Flow.CounterTime==0.f&&Flow.GuardLock>0.f,
                TEXT("riposte resolves once and retains lockout")))return;
            Run.Action=Opener;
        }
        else
        {
            ++Run.Forms;
            if(Run.Form==4&&!Check(E.Hits-Run.Hits>=2&&E.Hits-Run.Hits<=Flow.Swing.Cap(),
                TEXT("lightning reaches the second target once")))return;
            if(Run.Form==12&&!Check(F.DashCD<=0.f,TEXT("near piston readies dodge")))return;
            if(Run.Form==13&&!Check(F.Turbo>1.3f,TEXT("fan grants haste")))return;
            if(Run.Form==14&&!Check(E.Source==84&&E.BoostPower>=.25f&&E.Boost>4.f,TEXT("prime replaces a weaker heavy")))return;
            if(Run.Form==EdgeArts::Forms-1)
            {
                if(!Check(Run.Forms==EdgeArts::Forms&&A.Paid==EdgeArts::Forms+1&&A.Counters==1&&A.Finishes==1&&E.Downs==1&&
                    P.Kills==Run.Kills+1&&F.HP>.57f*P.MaxHP()&&Run.Layouts==7&&Run.Ordinary==EdgeArts::Forms*3+2&&
                    Run.Guarded&&A.Credits==Run.Ordinary,TEXT("finish heals, single kill credit and all layouts")))return;
                Stop(true);
                return;
            }
            if(Run.Form==0)Run.Action=Rest;
            else{++Run.Form;Run.Action=Opener;}
        }
    }
    else
    {
        ++Run.Ordinary;
        if(!Check(A.Paid==Run.Paid&&A.Credits==Run.Credits+1&&E.Hits>Run.Hits&&
            B.Marks(Run.Form/2)>Run.Marks,TEXT("landed ordinary swing earns real XP")))return;
        if(Run.Action==Catch)Run.Action=Counter;
        else if(Run.Action==Opener)Run.Action=Follow;
        else if(Run.Action==Follow)Run.Action=Heavy;
        else if(Run.Action==Heavy)
        {
            if(!Check(E.Heavy&&Flow.Drive(E.Id)==EdgeArts::Full,TEXT("three real hits ready a technique")))return;
            Run.Action=Run.Form==0?Blocked:Release;
        }
        else
        {
            if(!Check(Flow.Rest(E.Id)>0.f&&Flow.Drive(E.Id)==1,TEXT("normal attacks refill during cooldown")))return;
            ++Run.Form;Run.Action=Opener;
        }
    }
    Run.Running=false;
    Run.Next=T+.098f;
}
#endif
