#include "Field.h"
#if !UE_BUILD_SHIPPING && defined(FLUX_VICTORY_MANTLES)
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Controller, pointer, fitting and live combat evidence in a transient world.
// No profile can enter this path without the ordinary offscreen test gates.
void FluxMantleTrial(AField& F,float Before)
{
    namespace V=VictoryMantles;
    namespace A=FluxAttire;
    struct FRun
    {
        TWeakObjectPtr<AField> Owner;
        bool Closed=false,Reloaded=false;
        int Checks=0,Looks=0,Actions=0,Views=0;
        float Health=0;
        FQuat Dial=FQuat::Identity;
        TArray<int32> Original,Full;
    };
    static FRun Run;
    if(Run.Owner.Get()!=&F||Before<=0.f){Run=FRun{};Run.Owner=&F;}
    if(Run.Closed)return;
    const auto* Args=FCommandLine::Get();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto& Shop=F.Ward.Shop;
    auto& Page=Shop.Mantles;
    auto& Figure=Shop.Figure;
    auto& FX=F.Ward.Kit;
    const float Time=F.Clock;
    auto Exit=[&](bool Ok){
        Run.Closed=true;F.TrialFail|=!Ok;
        UE_LOG(LogTemp,Display,TEXT("VictoryMantles complete %s sets=%d actions=%d views=%d checks=%d"),
            Ok?TEXT("PASS"):TEXT("FAIL"),Run.Looks,Run.Actions,Run.Views,Run.Checks);
        FPlatformMisc::RequestExit(false);
    };
    auto Expect=[&](bool Good,const TCHAR* Why){
        ++Run.Checks;
        if(!Good){
            UE_LOG(LogTemp,Error,TEXT("VictoryMantles FAIL %s t=%.3f menu=%d shop=%d page=%d index=%d zoom=%d sample=%d compare=%d slot=%d dial=%d pulses=%d notice=%s"),
                Why,Time,F.Menu,Shop.Active,Page.Active,Page.Choice,Shop.Zoom,Page.Sample,Shop.Compare,Shop.Slot,
                FX.Relay.Link.Pending,FX.Relay.Payouts,*Shop.Notice);
            Exit(false);
        }
        return Good;
    };
    if(!Expect(F.Test&&F.TrialMode&&!F.Automation&&PC&&F.P&&!F.Dead&&!F.TrialFail&&!F.Practice&&!F.Story&&
        Time<24.f&&!F.SaveFail&&!F.P->SaveRevision()&&F.P->GetOuter()==GetTransientPackage()&&
        FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Param(Args,TEXT("NoGamepad")),TEXT("disposable world")))return;
    auto& P=*F.P;
    auto& Gear=P.Attire;
    auto At=[&](float T){return Before<T&&Time>=T;};
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Tap=[&](float T,FKey Key){
        if(At(T)||At(T+.083f))
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Click=[&](float T,int32 X,int32 Y){
        if(!At(T))return;
        auto& Marker=F.Pointer;
        Marker.Synthetic=Marker.Inject=true;
        Marker.Width=1280;Marker.Height=720;Marker.Px=X;Marker.Py=Y;
    };
    auto Shot=[&](const TCHAR* Label){
        ++Run.Views;
        if(!FParse::Param(Args,TEXT("FluxShots")))return;
        const auto File=FString::Printf(TEXT("Mantle%s.png"),Label);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
    };
    const auto X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
    const auto Ok=EKeys::Gamepad_FaceButton_Bottom,Back=EKeys::Gamepad_FaceButton_Right;
    const auto Down=EKeys::Gamepad_DPad_Down,Right=EKeys::Gamepad_DPad_Right;
    const auto LB=EKeys::Gamepad_LeftShoulder,RB=EKeys::Gamepad_RightShoulder;
    const auto L3=EKeys::Gamepad_LeftThumbstick,R3=EKeys::Gamepad_RightThumbstick;
    if(At(.18f)){
        F.Ready=true;P.CampaignSeed=F.Seed=757;P.Wave=1;P.Level=60;P.Hero=3;P.Equipped=0;
        P.Alloy=880;P.PetSlot=0;P.BossKills=0;P.Isles={};P.Kills=0;
        Gear=FFluxAttire{};Gear.Repair(0);
        F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.HP=P.MaxHP();F.Tune[6]=1.f;
        for(auto& Unit:F.Bots)Unit.Stun=88.f;
        Gear.Export(Run.Original);
    }
    Tap(.42f,EKeys::Gamepad_DPad_Left);Tap(.65f,L3);Tap(.98f,EKeys::Gamepad_RightTrigger);
    if(At(1.22f)&&!Expect(F.Menu&&F.HeroPage&&Shop.Active&&!Page.Active&&Figure.Active()&&
        Figure.Inspect(0,0)&&!Gear.Current.Worn&&Gear.Count()==18,TEXT("ordinary entry and starter equipment")))return;
    Tap(1.31f,LB);
    if(At(1.55f)){
        if(!Expect(Page.Active&&Page.Sample&&Page.Choice==1&&Figure.InspectMantle(1,4)&&
            !Gear.Mantle&&!Gear.MantleMove&&!V::Ledger(P).Count(),TEXT("locked full-suit model with four hinged ornaments")))return;
        for(int32 I=0;I<A::Places;++I)
            if(!Expect(Figure.Inspect(I,I<A::Body?0:INDEX_NONE),TEXT("14 sample pieces, no loan rings")))return;
        Run.Dial=Figure.DialPose();Shot(TEXT("Locked"));
    }
    Tap(1.66f,Ok);
    if(At(1.83f)&&!Expect(!Gear.Mantle&&!Gear.MantleMove&&P.Alloy==880&&Shop.Notice.Contains(TEXT("Locked")),
        TEXT("locked equipment rejected without payment")))return;
    Tap(1.91f,L3);
    if(At(2.1f)&&!Expect(!Page.Sample&&Figure.Inspect(0,-1)&&Figure.InspectMantle(1,0),TEXT("no ornaments without a socket")))return;
    Tap(2.19f,L3);Tap(2.39f,EKeys::U);
    if(At(2.59f)&&!Expect(Shop.Compare&&Figure.Inspect(0,-1)&&Figure.InspectMantle(0,0),TEXT("live comparison hides sample")))return;
    Tap(2.66f,EKeys::U);
    if(At(2.89f)){
        TArray<int32> Actual;Gear.Export(Actual);
        if(!Expect(!Shop.Compare&&Figure.InspectMantle(1,4)&&!Run.Dial.Equals(Figure.DialPose(),.005)&&
            Actual==Run.Original&&Gear.Count()==18,TEXT("animated dial and unchanged legacy slots")))return;
        P.BossKills=1;
    }
    Tap(3.02f,X);
    if(At(3.22f)&&!Expect(Gear.Mantle==1&&!Gear.MantleMove&&!Gear.Current.Worn,TEXT("look only, no borrowed ownership")))return;
    Tap(3.31f,Down);
    if(At(3.56f)){
        if(!Expect(Page.Choice==2&&Figure.InspectMantle(2,4)&&!V::Ledger(P).Earned(2),TEXT("Hartguard locked preview")))return;
        Shot(TEXT("Hartguard"));P.BossKills=3;
    }
    Tap(3.68f,Y);
    if(At(3.86f)&&!Expect(Gear.Mantle==1&&Gear.MantleMove==2&&!V::WornPower(Gear).Rank(),TEXT("separate move, waiting for armor")))return;
    Click(3.97f,130,357);
    if(At(4.18f)){
        if(!Expect(Page.Choice==3&&Figure.InspectMantle(3,4),TEXT("mouse selects Tideclaw")))return;
        Shot(TEXT("Tideclaw"));P.BossKills=18;
    }
    Tap(4.29f,Ok);
    if(At(4.49f)&&!Expect(Gear.Mantle==3&&Gear.MantleMove==3,TEXT("apply both")))return;
    Tap(4.58f,Down);
    if(At(4.84f)){
        if(!Expect(Page.Choice==4&&Figure.InspectMantle(4,4),TEXT("Rainkite fitting")))return;
        Shot(TEXT("Rainkite"));
    }
    Tap(4.96f,R3);Tap(5.21f,Right);
    if(At(5.41f)&&!Expect(Shop.Zoom&&Page.Location()==5&&Page.Choice==4,TEXT("right in detail view steps to cuirass")))return;
    Click(5.53f,391,543);
    if(At(5.91f)){
        if(!Expect(Shop.Zoom&&Page.Location()==0&&Figure.Inspect(0,0),TEXT("pointer returns to crown")))return;
        Shot(TEXT("Crest"));
    }
    Tap(6.04f,R3);Tap(6.27f,Down);
    if(At(6.6f)){
        if(!Expect(!Shop.Zoom&&Page.Choice==5&&Figure.InspectMantle(5,4),TEXT("Starwarden full body")))return;
        Shot(TEXT("Starwarden"));
    }
    Tap(6.72f,EKeys::Delete);Tap(6.94f,X);
    if(At(7.15f)&&!Expect(!Page.Choice&&!Gear.Mantle&&Gear.MantleMove==3&&
        Figure.InspectMantle(0,0),TEXT("clear one selector and release trim")))return;
    Tap(7.25f,RB);Tap(7.47f,EKeys::G);Tap(7.68f,EKeys::V);
    if(At(7.89f)&&!Expect(!Page.Active&&Shop.Pending(P)&&Gear.Paint(0)==0&&Shop.Dye==1,
        TEXT("the shortcut preserves unapplied dye")))return;
    Tap(8.03f,Ok);Tap(8.27f,EKeys::V);Tap(8.52f,L3);
    if(At(8.79f)){
        if(!Expect(Page.Active&&!Page.Sample&&Page.Choice==1&&Gear.At(0)==0&&Gear.Paint(0)==1&&
            Gear.Current.Worn==1&&Figure.InspectMantle(1,1),TEXT("one worn helmet, one animated socket")))return;
        Shot(TEXT("Single"));
    }
    Tap(8.88f,LB);
    if(At(9.1f)&&!Expect(!Page.Active&&Shop.Slot==14,TEXT("left to original rings page")))return;
    Tap(9.23f,RB);
    if(At(9.45f)){
        if(!Expect(Page.Active&&Gear.Count()==18&&P.Alloy==880&&Gear.Current.Worn==1,TEXT("right to mantles, no forge spend")))return;
        Gear.Range();
        for(int32 I=0;I<A::Places;++I){
            const int32 Id=I<A::Body?A::Item(I,I%A::Cuts):A::FirstRing+I-14;
            if(!Expect(Gear.Set(I,Id,I%A::Dyes,15),TEXT("transient fully dyed mannequin fixture")))return;
        }
        Gear.Export(Run.Full);Shop.Select(F,14);Page.Sample=false;Shop.Auto=false;
    }
    for(int32 Id=1;Id<=V::Styles;++Id)if(At(9.63f+.31f*(Id-1))){
        P.Hero=(Id*9+2)%Crew::Count;Page.Choice=Id;Shop.Yaw=Id==5?146.f:-22.f;
        Shop.View(F);
        if(!Expect(Figure.InspectMantle(Id,4),TEXT("all live mounts")))return;
        for(int32 I=0;I<A::Places;++I)
            if(!Expect(Figure.Inspect(I,A::CutOf(Gear.At(I))),TEXT("full physical fit with rings and retained cuts")))return;
        ++Run.Looks;
    }
    if(At(11.08f)){
        TArray<int32> Actual;Gear.Export(Actual);
        if(!Expect(Actual==Run.Full&&Run.Looks==5&&Gear.Count()==A::Count&&Gear.Current.Worn==24,TEXT("all IDs and saved rank codes intact")))return;
        Shot(TEXT("Rear"));F.Tune[6]=0;
    }
    if(At(11.31f))Run.Dial=Figure.DialPose();
    if(At(11.55f)&&!Expect(Run.Dial.Equals(Figure.DialPose(),.0001),TEXT("reduced motion freezes the ornaments")))return;
    Tap(11.65f,Back);Tap(11.91f,Back);
    if(At(12.13f)&&!Expect(!Page.Active&&!Shop.Active&&!Figure.Active()&&F.Ward.Active&&!F.Weapon->bHiddenInGame&&
        Figure.InspectMantle(0,0),TEXT("leave releases all mounted meshes")))return;
    Tap(12.24f,Back);Tap(12.48f,Back);Tap(12.71f,Back);

    auto Configure=[&](int32 Id,int32 Rank){
        FX.Clear();
        Gear.Worn.Init(0,A::Places);Gear.Update();
        for(int32 I=0;I<(Rank==2?6:3);++I)if(!Gear.Set(I,A::Item(I,I),0,0))return false;
        Gear.Mantle=5;Gear.MantleMove=Id;
        F.HP=P.MaxHP()*.39f;F.Shield=0;F.Magic.Mana=0;F.HeroCD=8;
        F.Swap=F.Reload=F.DashCD=F.Fire=F.Aim=0;
        F.Ammo=1;F.Mags.Add(P.Equipped,F.Ammo);
        return V::WornPower(Gear).Rank()==Rank&&P.Magazine()>2;
    };
    if(At(13.08f)){
        if(!Expect(!F.Menu&&!Shop.Active&&F.Ready&&!F.Dead&&!F.Clear,TEXT("return to active combat")))return;
        P.Hero=0;P.Equipped=0;F.Equip();F.Tune[6]=1.f;
        if(!Expect(Configure(1,2),TEXT("mixed armor combat fixture")))return;
        Run.Health=F.HP;
    }
    // The first combo uses actual controller dash and reload inputs. Let
    // the field own the reload clock and consume the trigger on completion.
    Tap(13.34f,Back);
    if(At(13.61f)){
        if(!Expect(FX.Relay.Link.Pending==1&&F.DashCD>0&&!FX.Relay.Payouts,TEXT("physical dash opener")))return;
        Shot(TEXT("Ignition"));
    }
    Tap(13.86f,X);
    if(Time>13.86f&&F.Reload>0)Run.Reloaded=true;
    if(At(17.03f)){
        if(!Expect(Run.Reloaded&&F.Ammo==P.Magazine()&&FX.Relay.Payouts==1&&FX.Relay.Link.ReadyAt>F.Age&&
            F.HP>=Run.Health+P.MaxHP()*.049f,TEXT("live reload, health recovery and cooldown")))return;
        auto Emit=[&](V::EAction Act){
            if(Act==V::EAction::Defeat){++P.Kills;FX.Credit(F,false);}
            else FX.Trigger(F,FAttireCombat::ETrigger(int(Act)));
        };
        for(int32 Id=1;Id<=V::Styles;++Id)for(int32 Rank=1;Rank<=2;++Rank){
            if(!Expect(Configure(Id,Rank),TEXT("real body-piece activation")))return;
            const auto& Card=V::Spec(Id);
            const float Initial=F.HP;
            Emit(Card.To);
            if(!Expect(!FX.Relay.Payouts&&!FX.Relay.Link.Pending,TEXT("finisher alone has no effect")))return;
            Emit(Card.From);
            if(!Expect(FX.Relay.Link.Live(Id,F.Age)&&!FX.Relay.Payouts,TEXT("only the selected move arms")))return;
            Emit(Card.To);
            const bool Granted[]={F.HP>Initial,F.Shield>0,F.Magic.Mana>0,
                F.Ammo>1&&F.Mags.FindRef(P.Equipped)==F.Ammo,F.HeroCD<8.f};
            if(!Expect(FX.Relay.Payouts==1&&FX.Relay.Last==Id&&Granted[Id-1]&&
                FX.Relay.Link.ReadyAt>F.Age&&!FX.Procs,TEXT("real health, shield, mana, magazine or operator cooldown")))return;
            Gear.MantleMove=Id%V::Styles+1;
            FX.Relay.Cancel();
            const auto& Other=V::Spec(Gear.MantleMove);
            Emit(Other.From);Emit(Other.To);
            if(!Expect(FX.Relay.Payouts==1&&!FX.Relay.Link.Pending,TEXT("same field, no bypass through rebinding")))return;
            ++Run.Actions;
        }
        if(!Expect(Run.Views==9&&Run.Looks==V::Styles&&Run.Actions==10&&!P.SaveRevision()&&!F.SaveFail,
            TEXT("five fittings, both power ranks and no saved progression")))return;
        Exit(true);
    }
}
#endif
