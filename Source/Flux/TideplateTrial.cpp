#include "Finish.h"
#if defined(FLUX_TIDEPLATE) && !UE_BUILD_SHIPPING
#include "Field.h"
#include "ArmoryPointer.h"
#include "TideplateStudio.h"
#include "SilverLayer.h"
#include "HighwaterBook.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

void FluxRetireStudioIron(UProceduralMeshComponent& Mesh,int32 Model);

// Isolated controller replay. The capture path uses real menus and switches
// into a real range loan before firing. Optional catalog survey exercises the
// carried mesh and the full display mesh across all 168 receiver models.
void FluxTideplate(AField& F,float Previous)
{
    namespace T=Tideplate;
    struct FVisit {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UFluxSave> Parked;
        TArray<uint8> Snapshot;
        FKey Press;
        int32 Checks=0,Views=0,Step=0,Models=0,LastModel=-1,Ammo=0,Parts=0,XP=0;
        int64 Draft=0;
        float Last=0;
        bool Done=false;
    };
    static FVisit R;
    if(Previous<=0||R.Owner.Get()!=&F){R=FVisit{};R.Owner=&F;}
    if(R.Done||F.Clock<.33f)return;
    const auto* Args=FCommandLine::Get();
    const bool Shots=FParse::Param(Args,TEXT("FluxShots"));
    const bool Survey=FParse::Param(Args,TEXT("FluxTideSurvey"));
    const bool Shaded=FluxSilver::Enabled()&&!FParse::Param(Args,TEXT("ClassicTideplate"))&&!FParse::Param(Args,TEXT("NoSurfaceFinish"));
    auto Stop=[&](const TCHAR* Why){
        R.Done=true;
        if(Why){
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Tideplate FAIL %s step=%d family=%d style=%d bench=%d shaded=%d checks=%d views=%d"),
                Why,R.Step,R.LastModel,F.StyleView,F.BenchDesk.Showroom.Pick,int(Shaded),R.Checks,R.Views);
        }else{
            UE_LOG(LogTemp,Display,TEXT("Tideplate complete PASS shaded=%d models=%d checks=%d views=%d"),
                int(Shaded),R.Models,R.Checks,R.Views);
        }
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool Good,const TCHAR* Why){
        if(!Good)Stop(Why);else ++R.Checks;
        return Good;
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!F.Test||!F.TrialMode||F.Automation||F.TrialFail||F.SaveFail||!PC||!F.P||
       F.P->ReadOnly()||F.P->SaveRevision()||F.P->GetOuter()!=GetTransientPackage()||
       F.Clock>(Survey?55.f:26.f)||!FParse::Param(Args,TEXT("NoGamepad"))||
       !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("FluxTideplate"))){
        Stop(TEXT("isolated trial or time limit"));return;
    }
    const auto Pad=FInputDeviceId::CreateFromInternalId(0);
    auto Tap=[&](FKey K,bool Down){
        PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    if(R.Press.IsValid()&&F.Clock-R.Last>.073f){Tap(R.Press,false);R.Press=FKey();}
    if(F.Clock-R.Last<(R.Step==32?.064f:.31f)||FScreenshotRequest::IsScreenshotRequested())return;
    auto Next=[&](FKey K=FKey()){
        ++R.Step;R.Last=F.Clock;R.Press=K;
        if(K.IsValid())Tap(K,true);
    };
    auto Click=[&](FluxTitle::FRect Area){
        F.Pointer.Synthetic=F.Pointer.Inject=true;
        F.Pointer.Width=2560;F.Pointer.Height=1080;
        F.Pointer.Px=1280+(Area.Center()-640)*1.5f;
        F.Pointer.Py=(Area.Y+.5f*Area.H)*1.5f;
        Next();
    };
    auto View=[&](const TCHAR* Name){
        ++R.Views;
        if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Tideplate%s%02d%s.png"),Shaded?TEXT(""):TEXT("Flat"),R.Views,Name),false,false);
    };
    auto Bytes=[](UFluxSave* Player){
        TArray<uint8> Archive;
        if(Player)UGameplayStatics::SaveGameToMemory(Player,Archive);
        return Archive;
    };
    auto& P=*F.P;
    auto& D=F.BenchDesk;
    auto& Room=D.Showroom;
    auto Preview=[&](int32 Id){
        return F.DisplayGun->IsVisible()&&T::Inspect(F.DisplayGun.Get(),Id,Shaded,1);
    };
    auto Worn=[&](int32 Id,int32 Motion=1){
        return Enamel::Index(&P,P.Equipped)==Id&&T::Inspect(F.Weapon.Get(),Id,Shaded,Motion);
    };
    auto Light=[&](float Timestamp,float Scale){
        if(!Shaded)return true;
        const int32 Plate=F.Weapon->GetNumSections()-1;
        auto* M=Plate<0?nullptr:Cast<UMaterialInstanceDynamic>(F.Weapon->GetMaterial(Plate));
        if(!M)return false;
        const auto Value=M->K2_GetVectorParameterValue(TEXT("TideDrive"));
        return FMath::IsNearlyEqual(Value.G,Timestamp,.01f)&&FMath::IsNearlyEqual(Value.B,Scale);
    };
    const FKey Confirm=EKeys::Gamepad_FaceButton_Bottom,Back=EKeys::Gamepad_FaceButton_Right;
    const FKey X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
    const FKey TabKey=EKeys::Gamepad_LeftThumbstick,Right=EKeys::Gamepad_DPad_Right;
    F.Spawn=900;F.Left=1;F.ToastTime=0;
    switch(R.Step){
    case 0:
        if(!Check(!F.Practice&&!F.Story&&!F.Proof.Active,TEXT("clean operator")))return;
        F.Ready=F.Menu=true;F.GateEnabled=F.Tree=F.Chart=F.HeroPage=false;
        F.StyleView=F.ForgeRow=-1;F.Cursor=0;F.InspectYaw=-6.f;
        F.Tune[6]=1;F.OutputCab.Applied.Flash=100;F.Deck.Hide(F,true);
        P.JourneyId=0;P.Wave=5;P.CampaignSeed=F.Seed=74109;P.Level=22;
        P.Owned={0,512};P.Equipped=0;P.BossKills=0;
        P.Skins.Init(0,P.GunCount());P.Bench.Repair(P);
        F.Equip();
        R.Ammo=F.Ammo=FMath::Max(1,F.Ammo-3);R.Parts=P.Bench.Spares;R.XP=P.GunXP[0];
        Next(EKeys::Gamepad_LeftTrigger);break;
    case 1:
        if(!Check(F.StyleView==0&&F.DisplayGun->IsVisible()&&Enamel::Styles(&P)==16,TEXT("open legacy campaign palette")))return;
        R.Snapshot=Bytes(&P);
        Next(TabKey);break;
    case 2:
        if(!Check(F.StyleView==20&&Preview(20)&&!Enamel::Owned(&P,20),TEXT("L3 opens a locked physical preview")))return;
        View(TEXT("Locked"));Next(Confirm);break;
    case 3:
        if(!Check(!R.Snapshot.IsEmpty()&&Bytes(&P)==R.Snapshot&&!P.Skins[0],TEXT("locked accept preserved the operator")))return;
        P.BossKills=1;Next(Confirm);break;
    case 4:
        if(!Check(Worn(20)&&Preview(20)&&F.Ammo==R.Ammo&&!P.Skins[512],TEXT("first victory receiver and preview")))return;
        View(TEXT("Crownstone"));Next(EKeys::V);break;
    case 5:
        if(!Check(F.StyleView==0&&Worn(20),TEXT("V returns to the original library")))return;
        Next(TabKey);break;
    case 6:
        if(!Check(F.StyleView==20&&Preview(20),TEXT("equipped Tideplate selected")))return;
        Next(X);break;
    case 7:
        if(!Check(F.GearStudio.Active&&F.GearStudio.Paint==20&&Preview(20),TEXT("3D showroom keeps the new finish")))return;
        View(TEXT("Inspect"));Next(Back);break;
    case 8:{
        if(!Check(!F.GearStudio.Active&&F.StyleView==20&&Preview(20),TEXT("back returns to the same swatch")))return;
        // Same pixel as the shelf's Next page and the title's Invert. Only
        // the finish swatch can receive a click through this modal.
        R.Snapshot=Bytes(&P);
        Click({396,666,8,8});
        auto Probe=F.Pointer;
        Probe.Update(F,*PC);
        if(!Check(Probe.Pressed&&T::Tile(1).Has(Probe.X,Probe.Y)&&
            FluxShelf::Hit(Probe,FluxShelf::EKey::PageNext)&&!FluxShelf::Active(F)&&
            FluxTitle::Bounds(FluxTitle::EAction::Invert).Has(Probe.X,Probe.Y)&&
            Probe.Clicked==FluxTitle::EAction::None&&Probe.Hover==FluxTitle::EAction::None,
            TEXT("finish click excludes shelf and title actions")))return;
        break;
    }
    case 9:
        if(!Check(F.Menu&&!F.GearStudio.Active&&F.Cursor==0&&F.StyleView==21&&Preview(21)&&Worn(20)&&
            Bytes(&P)==R.Snapshot,TEXT("ultrawide pointer previews without applying")))return;
        View(TEXT("Kiln"));Next(Right);break;
    case 10:
        if(!Check(F.StyleView==22&&Preview(22)&&Worn(20),TEXT("controller advances one swatch")))return;
        View(TEXT("Tempest"));Next(EKeys::Down);break;
    case 11:
        if(!Check(F.StyleView==23&&Preview(23)&&!Enamel::Owned(&P,23)&&Worn(20),TEXT("keyboard reaches North Rose")))return;
        P.BossKills=16;Next(EKeys::Enter);break;
    case 12:{
        if(!Check(Worn(23)&&Preview(23)&&F.Ammo==R.Ammo,TEXT("maximum finish and no free ammunition")))return;
        auto* Clone=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes(&P)));
        if(!Check(Clone!=nullptr,TEXT("load painted profile from memory")))return;
        if(!Check(Enamel::Index(Clone,0)==23&&!Clone->Skins[512],TEXT("exclusive to the chosen weapon")))return;
        View(TEXT("NorthRose"));Next(Back);break;
    }
    case 13:
        if(!Check(F.StyleView<0&&F.Menu&&!F.DisplayGun->IsVisible()&&Worn(23),TEXT("return to armory")))return;
        D.Enter(F,*PC,0,true);
        if(!Check(D.Active&&Room.Stage.Active&&!Room.Palette&&!D.Draft,TEXT("enter Gunsmith")))return;
        R.Snapshot=Bytes(&P);
        Next(Right);break;
    case 14:
        if(!Check(D.Item==1&&D.Proposal!=D.Draft,TEXT("different optic proposal")))return;
        Next(Confirm);break;
    case 15:
        R.Draft=BenchRules::Set(0,BenchRules::Optic,1);
        if(!Check(R.Draft&&D.Draft==R.Draft&&Room.Stage.Showing==R.Draft&&!P.Bench.Get(0),
            TEXT("install a scope into the pending design only")))return;
        Next(EKeys::U);break;
    case 16:
        if(!Check(Room.Palette&&Room.Pick==23&&Room.Coat==23&&Preview(23),TEXT("equipped page opens directly")))return;
        View(TEXT("Gunsmith"));Next(TabKey);break;
    case 17:
        if(!Check(!D.Plans&&Room.Palette&&Room.Pick==0&&Worn(23),TEXT("L3 stays inside Skins")))return;
        Click(T::BenchShift);break;
    case 18:
        if(!Check(!D.Ideas&&Room.Pick==23&&Preview(23),TEXT("click toggles the page")))return;
        Next(EKeys::Gamepad_LeftShoulder);break;
    case 19:
        if(!Check(Room.Pick==22&&Room.Coat==22&&Preview(22)&&Worn(23),TEXT("owned cycling without commit")))return;
        Next(Y);break;
    case 20:
        if(!Check(Room.Compare&&Room.Coat==23&&Preview(23)&&!Room.Stage.Showing&&D.Draft==R.Draft,
            TEXT("compare fitted optic and current skin")))return;
        Next(Y);break;
    case 21:
        if(!Check(!Room.Compare&&Preview(22)&&Bytes(&P)==R.Snapshot,TEXT("comparison left the saved build intact")))return;
        Next(X);break;
    case 22:
        if(!Check(Room.Close&&Room.Zoom>.85f&&Room.Stage.Showing==R.Draft,TEXT("zoom while previewing a draft optic")))return;
        View(TEXT("Zoom"));Next(EKeys::Gamepad_RightThumbstick);break;
    case 23:
        if(!Check(!Room.Close&&Room.Zoom<.06f&&D.Draft==R.Draft,TEXT("recenter after inspecting the plates")))return;
        Next(Confirm);break;
    case 24:
        if(!Check(Room.Pick==22&&Preview(22)&&Worn(22)&&D.Draft==R.Draft&&!P.Bench.Get(0)&&
            P.Bench.Spares==R.Parts&&R.Ammo==F.Ammo&&P.GunXP[0]==R.XP,TEXT("apply without paying for the pending scope")))return;
        Next(Back);break;
    case 25:
        if(!Check(D.Active&&!Room.Palette&&Room.Coat==22&&D.Draft==R.Draft,TEXT("back to attachment draft")))return;
        Next(Back);break;
    case 26:
        if(!Check(D.Prompt==FBenchDesk::EPrompt::Discard,TEXT("unsaved scope prompts for discard")))return;
        Next(Confirm);break;
    case 27:
        if(!Check(!D.Active&&F.Menu&&!F.DisplayGun->IsVisible()&&F.Weapon->IsVisible()&&Worn(22)&&
            !P.Bench.Get(0)&&P.Bench.Spares==R.Parts&&P.GunXP[0]==R.XP&&R.Ammo==F.Ammo,
            TEXT("only the finish survives discarding the design")))return;
        R.Snapshot=Bytes(&P);R.Parked=F.P.Get();
        F.Proof.Enter(F,true);F.Menu=F.Tree=F.Proof.Console=false;
        F.Proof.Setup.Lane=2;F.Proof.Setup.Distance=1;F.Proof.Restart(F);
        Next();break;
    case 28:
        if(!Check(F.Proof.Active&&F.Proof.Loan&&F.Practice&&F.P!=F.Story&&P.Bench.Loan&&
            P.Owned.Num()==P.GunCount()&&Enamel::Owned(&P,23),TEXT("loan grants the complete paint library")))return;
        P.Equipped=0;P.Skins[0]=21;
        F.Equip();F.FillMag();F.Swap=F.Fire=F.Kick=0;R.Ammo=F.Ammo;
        Next();break;
    case 29:
        if(!Check(Worn(21)&&Light(-1000.f,1.f)&&(FOpticMount::Classic()||F.Sights.Ready()),TEXT("unlit loan receiver and optic")))return;
        F.Shoot();
        if(!Check(F.Ammo==R.Ammo-1&&Light(float(F.GetWorld()->GetTimeSeconds()),1.f),TEXT("real shot stamps the reactive inlay")))return;
        View(TEXT("Fire"));F.Tune[6]=0;Next();break;
    case 30:
        if(!Check(Worn(21,0)&&Light(-1000.f,0.f),TEXT("motion setting stops receiver shimmer")))return;
        F.Tune[6]=1;F.OutputCab.Applied.Flash=25;Next();break;
    case 31:
        if(!Check(Worn(21,0)&&Light(-1000.f,0.f),TEXT("low flash keeps a static finish")))return;
        F.OutputCab.Applied.Flash=50;Next();break;
    case 32:{
        if(!R.Models&&!Check(Worn(21)&&Light(-1000.f,.5f),TEXT("half strength restored")))return;
        // A short pass always tests a current, a legacy and a collector
        // model. The longer survey adds every model and all collector cuts.
        constexpr int32 Extras[]={415,431,447};
        constexpr int32 Sample[]={0,512,447};
        const int32 Total=Survey?Highwater::ModelCount+3:3;
        if(R.Models==Total){Next();break;}
        int32 Gun=INDEX_NONE;
        if(!Survey)Gun=Sample[R.Models];
        else if(R.Models>=Highwater::ModelCount)Gun=Extras[R.Models-Highwater::ModelCount];
        else for(int32 Id=0;Id<P.GunCount();++Id)if(P.Gun(Id).Model==R.Models){Gun=Id;break;}
        if(!Check(Gun>=0&&P.Owned.Contains(Gun),TEXT("catalog family")))return;
        P.Equipped=Gun;
        const int32 Style=20+R.Models%4;
        P.Skins[Gun]=Style;R.LastModel=P.Gun().Model;
        F.Equip();F.FillMag();F.Kick=F.Swap=0;
        if(!Check(Worn(Style)&&(FOpticMount::Classic()||F.Sights.Ready()),TEXT("complete seal and calibrated live optic")))return;
        F.VectorView.Preview(F,R.LastModel,Style,Gun);
        if(!Check(T::Inspect(F.DisplayGun.Get(),Style,Shaded,1),TEXT("complete full preview")))return;
        auto Visible=[&](){
            int32 Indices=0;
            for(int32 J=0;J<F.DisplayGun->GetNumSections();++J){
                const auto* Q=F.DisplayGun->GetProcMeshSection(J);
                if(Q&&Q->bSectionVisible)Indices+=Q->ProcIndexBuffer.Num();
            }
            return Indices;
        };
        const auto Before=Visible();
        FluxRetireStudioIron(*F.DisplayGun,R.LastModel);
        const auto Cut=Visible();
        FluxRetireStudioIron(*F.DisplayGun,R.LastModel);
        if(!Check(Cut>0&&Cut<=Before&&Visible()==Cut&&T::Inspect(F.DisplayGun.Get(),Style,Shaded,1)&&
            (R.LastModel!=0||Cut<Before),TEXT("exactly one safe sight replacement, seals unchanged")))return;
        ++R.Models;R.Last=F.Clock;
        break;
    }
    case 33:
        F.Proof.Leave(F);
        if(!Check(!F.Proof.Active&&F.P.Get()==R.Parked.Get()&&Bytes(F.P.Get())==R.Snapshot&&
            F.P->Skins[0]==22&&R.Views==9,TEXT("leaving the range restores the untouched character")))return;
        Stop(nullptr);break;
    default:Stop(TEXT("unexpected phase"));break;
    }
}
#endif
