#include "Field.h"
#include "RangeHouseDesk.h"
#include "ProofroomArena.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/Package.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSpellGardenTest,"Flux.Proofroom.SpellGarden",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxSpellGardenTest::RunTest(const FString&)
{
    using namespace SpellGarden;
    FStand S;
    S.Queue(-1,22,0);
    TestTrue(TEXT("Malformed choices recover"),S.Draft.Valid());
    int Cases=0;
    for(int I=0;I<SpellRecast::Schools;++I)for(int J=0;J<SpellRecast::Schools;++J)
    for(int Id=1;Id<=FieldPet::Count;++Id)for(int L=0;L<Layouts;++L){
        if(I==J)continue;
        const FChoice Base{I,J,Id,L};
        for(int Row=0;Row<Rows;++Row)for(int D:{-1,1}){
            FChoice Choice=Base;
            Choice.Pick(Row,D);
            if(!Choice.Valid()){AddError(TEXT("Invalid adjacent setting"));return false;}
            Choice.Pick(Row,-D);
            if(Choice.Left!=I||Choice.Right!=J||Choice.Pet!=Id||Choice.Layout!=L){
                AddError(TEXT("Settings cannot be reversed"));return false;
            }
        }
        ++Cases;
    }
    TestEqual(TEXT("Every ordered pair, pet and layout"),Cases,
      SpellRecast::Schools*(SpellRecast::Schools-1)*FieldPet::Count*Layouts);
    for(int L=0;L<Layouts;++L)for(int Frame=0;Frame<3600;++Frame)
    for(int A=0;A<Targets;++A){
        const auto P=Place(L,A,Frame/60.);
        if(P.X<300||P.X>1400||FMath::Abs(P.Y)>560||(A==0&&P.Y!=0)){
            AddError(TEXT("Target outside safe aiming area"));return false;
        }
        for(int B=0;B<A;++B){
            const auto Q=Place(L,B,Frame/60.);
            if(FMath::Square(P.X-Q.X)+FMath::Square(P.Y-Q.Y)<130.*130.){
                AddError(TEXT("Overlapping target rigs"));return false;
            }
        }
    }
    TestEqual(TEXT("Preset respects pet tree order"),FieldPet::Canon(Tree(),FieldPet::MaxBond),Tree());
    for(int T=0;T<FieldPet::Trees;++T)
        TestTrue(TEXT("Every art gift active"),FieldPet::Arts::Improved(Tree(),T));
    UFluxSave* P=NewObject<UFluxSave>();
    for(int I=0;I<UFluxSave::SchoolCount;++I)P->AwardSpellXP(I,1540);
    P->SpellLearn(3,1);
    Prepare(*P);
    for(int I=0;I<SpellRecast::Schools;++I){
        TestEqual(TEXT("Full 12 points except custom school"),P->SpellPoints(I),I==3?11:0);
        TestEqual(TEXT("Preset never changes custom capstone"),P->SpellRank(I,6),I==3?0:1);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxSpellGardenTrial(AField& F,float Before)
{
    struct FCase
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UFluxSave> Story,Loan,Kits[2];
        TArray<uint8> Original,Parked,Scores[2];
        FProofSetup Setup;
        double DPS[2]{},Clock=0.;
        int Tests=0,Shots=0;
        bool Done=false;
    };
    static FCase Run;
    if(Run.Owner.Get()!=&F||Before<=0.f){Run={};Run.Owner=&F;}
    if(Run.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    const auto* Args=FCommandLine::Get();
    auto& R=F.Proof;
    auto& M=F.Magic;
    auto End=[&](bool OK){
        Run.Done=true;
        F.TrialFail|=!OK;
        UE_LOG(LogTemp,Display,TEXT("GardenTrial complete %s checks=%d shots=%d t=%.2f"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Run.Tests,Run.Shots,F.Clock);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!F.P||!PC||F.Automation||F.Showcase||F.SaveFail||F.Dead||F.TrialFail||
       !FParse::Param(Args,TEXT("FluxGardenTrial"))||!FParse::Param(Args,TEXT("NoGamepad"))||
       !FParse::Param(Args,TEXT("RenderOffscreen"))||F.P->GetOuter()!=GetTransientPackage()||
       F.P->ReadOnly()||F.P->SaveRevision()||F.Clock>18){End(false);return;}
    auto Check=[&](bool OK,const TCHAR* Why){
        ++Run.Tests;
        if(!OK){
            UE_LOG(LogTemp,Error,TEXT("GardenTrial FAIL %s t=%.2f loan=%d room=%d desk=%d menu=%d slot=%d targets=%d pet=%d contacts=%d links=%d arts=%d spells=%d/%d recasts=%d/%d song=%d"),
                Why,F.Clock,R.Loan,R.GardenActive(),R.Console,F.Menu,R.Slot,F.Bots.Num(),F.Pets.Id,F.Pets.Contacts,F.Pets.Answers,F.Pets.Art.Releases,
                M.Casts[0],M.Casts[1],M.Recasts[0].Releases,M.Recasts[1].Releases,M.Canticle.Releases);
            End(false);
        }
        return OK;
    };
    auto At=[&](float T){return Before<T&&F.Clock>=T;};
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Key=[&](FKey K,float T){
        if(At(T)||At(T+.065f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Click=[&](FluxTitle::FRect Rect,float T){
        if(!At(T))return;
        F.Pointer.Synthetic=true;
        F.Pointer.Px=Rect.Center();F.Pointer.Py=Rect.Y+.5f*Rect.H;F.Pointer.Inject=true;
    };
    auto Shot=[&](const TCHAR* Name){
        ++Run.Shots;
        if(FParse::Param(Args,TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("GardenTrial"))+Name+TEXT(".png")),false,false);
    };
    auto Bytes=[](UFluxSave* P){TArray<uint8> Data;if(P)UGameplayStatics::SaveGameToMemory(P,Data);return Data;};
    auto Parked=[&](){
        if(R.Slot!=1||!F.ProofKits.IsValidIndex(1)||!Run.Loan.IsValid()||Bytes(Run.Loan.Get())!=Run.Parked||
           F.Story.Get()!=Run.Story.Get()||Bytes(F.Story.Get())!=Run.Original)return false;
        for(int I=0;I<2;++I)
            if(!R.Runs[I].Score.Done||R.Runs[I].Score.Rate()!=Run.DPS[I]||F.ProofKits[I].Get()!=Run.Kits[I].Get()||
               Bytes(F.ProofKits[I].Get())!=Run.Scores[I])return false;
        return true;
    };
    auto Clean=[&](){
        return R.GardenActive()&&F.P!=F.Story&&F.Practice&&F.ProofKits.Num()==3&&
            F.ProofKits[2].Get()==Run.Loan.Get()&&F.P!=F.ProofKits[2]&&!F.ProofPending&&
            !R.Current.Started&&!R.Current.Done&&!R.Current.Damage&&!F.SavePending&&F.Bots.Num()==SpellGarden::Targets;
    };
    // Use the real title shortcut on an anonymous profile. Populate both
    // comparison slots by casting, advancing only the passive scoring tail.
    if(At(.14f)){
        if(!Check(!F.Ready&&!F.Practice&&!F.Story&&!R.Active,TEXT("anonymous title")))return;
        F.GateEnabled=true;F.GatePage=0;
        Run.Story=F.P.Get();Run.Original=Bytes(F.P.Get());
    }
    Key(EKeys::Gamepad_FaceButton_Left,.35f);
    if(At(.55f)&&!Check(R.Active&&R.Console&&R.Loan&&R.FromHome&&
        F.Story.Get()==Run.Story.Get()&&!Run.Original.IsEmpty(),TEXT("loan route")))return;
    Click(RangeDesk::Lane(0),.62f);
    Click(RangeDesk::Distance(0),.77f);
    Key(EKeys::Gamepad_FaceButton_Bottom,.95f);
    Key(EKeys::One,1.21f);
    Key(EKeys::M,1.75f);
    Key(EKeys::Gamepad_FaceButton_Left,2.02f);
    Key(EKeys::Gamepad_FaceButton_Right,2.31f);
    Key(EKeys::One,2.56f);
    Key(EKeys::Gamepad_DPad_Right,3.12f);
    for(int I=0;I<2;++I)if(At(1.51f+1.35f*I)){
        if(!Check(R.Slot==I&&!R.Console&&R.Current.Live()&&F.ProofPending&&R.Current.Damage>0&&
            !M.Recasts[0].Offer.Open()&&!M.Canticle.Clock.Open()&&!F.Pets.Id,TEXT("ordinary loan measured independently")))return;
        R.Current.Step(float(R.Current.Limit));
    }
    if(At(3.35f)){
        if(!Check(R.Console&&R.Runs[0].Score.Done&&R.Runs[1].Score.Done&&
            F.ProofKits.Num()==2&&F.ProofKits[0]&&F.ProofKits[1],TEXT("A and B recorded")))return;
        Run.Loan=F.P.Get();Run.Parked=Bytes(F.P.Get());Run.Setup=R.Setup;
        for(int I=0;I<2;++I){
            Run.Kits[I]=F.ProofKits[I].Get();Run.DPS[I]=R.Runs[I].Score.Rate();Run.Scores[I]=Bytes(Run.Kits[I].Get());
        }
        Shot(TEXT("Entrance"));
    }
    Key(EKeys::Gamepad_RightThumbstick,3.58f);
    if(At(3.83f)){
        if(!Check(Clean()&&Parked()&&R.Console&&F.Menu&&R.Garden.Draft.Valid()&&
            R.Garden.Draft.Pet==FieldPet::Nori&&F.P->ProfileSlot==INDEX_NONE,TEXT("detached stand")))return;
        for(int I=0;I<UFluxSave::SchoolCount;++I)
            if(!Check(F.P->SpellMK(I)==12&&!F.P->SpellPoints(I),TEXT("complete spell preset")))return;
        for(int I=1;I<=FieldPet::Count;++I)
            if(!Check(FieldPet::XP(*F.P,I)==FieldPet::MaxXP&&FieldPet::Code(*F.P,I)==SpellGarden::Tree(),
                      TEXT("complete bond preset")))return;
        Shot(TEXT("Desk"));
    }
    Key(EKeys::Gamepad_DPad_Right,3.99f);
    if(At(4.13f)&&!Check(R.Garden.Draft.Left==1&&R.Garden.Draft.Right==0&&F.P->SpellSlot(0)==0,
        TEXT("colliding selection swaps draft only")))return;
    Key(EKeys::Gamepad_FaceButton_Left,4.21f);
    Click(RangeDesk::Plot(2,0),4.39f);
    if(At(4.51f)&&!Check(R.Garden.Cursor==2&&R.Garden.Draft.Left==0&&R.Garden.Draft.Pet==FieldPet::Gasket,
        TEXT("pointer pet flip and X swap")))return;
    Key(EKeys::Gamepad_FaceButton_Top,4.64f);
    Key(EKeys::Gamepad_FaceButton_Bottom,4.90f);
    if(At(5.11f)&&!Check(Clean()&&!F.Menu&&!R.Console&&F.Pets.Playing(F)&&F.Pets.Id==FieldPet::Nori&&
        F.Pets.Art.Meter.Points==FieldPet::Arts::Capacity-1&&F.HP<F.P->MaxHP(),TEXT("new line with heal room")))return;
    const float Aim=F.Clock>=5.15f&&F.Clock<7.01f?1.f:0.f;
    PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftTriggerAxis,Aim,F.Clock-Before,1,FPlatformTime::Cycles64()));
    Key(EKeys::Gamepad_LeftShoulder,5.35f);
    Key(EKeys::Gamepad_DPad_Down,5.65f);
    if(At(5.85f)&&!Check(M.Casts[0]==1&&M.Recasts[0].Offer.Ready()&&M.Canticle.Clock.Ready&&F.HeroCD>0,
        TEXT("power bridges left spell")))return;
    Key(EKeys::Gamepad_RightShoulder,5.98f);
    Key(EKeys::Gamepad_LeftShoulder,6.21f);
    if(At(6.41f)){
        if(!Check(M.Casts[1]==1&&M.Canticle.Releases==1&&M.Recasts[0].Releases==1&&Clean(),
            TEXT("canticle and recast coexist")))return;
        Shot(TEXT("Chain"));
    }
    Key(EKeys::Gamepad_RightShoulder,6.61f);
    if(At(7.51f)){
        if(!Check(Clean()&&Parked()&&M.Recasts[1].Releases==1&&F.Pets.Contacts>0&&F.Pets.Answers>0&&
            F.Pets.Art.Releases==1&&F.HP>.72f*F.P->MaxHP(),TEXT("linked assist and healing art")))return;
        Shot(TEXT("Bond"));
    }
    Key(EKeys::K,7.88f);Key(EKeys::P,8.08f);
    if(At(8.32f)&&!Check(F.Menu&&F.PetDesk.Active,TEXT("pet skills accessible")))return;
    Key(EKeys::Tab,8.52f);
    Key(EKeys::G,8.78f);
    if(At(9.02f)&&!Check(F.Menu&&F.Tree&&F.Node>=60&&!R.Console,TEXT("spellbook remains available")))return;
    Key(EKeys::G,9.21f);
    Key(EKeys::M,9.52f);
    if(At(9.73f)){
        if(!Check(Clean()&&R.Console&&F.Menu,TEXT("return to stand")))return;
        Run.Clock=R.LaneClock;
    }
    Click(RangeDesk::Plot(2,1),9.89f);
    Key(EKeys::Gamepad_DPad_Right,10.06f);
    Key(EKeys::Gamepad_DPad_Down,10.23f);
    Key(EKeys::Gamepad_DPad_Left,10.40f);
    if(At(10.53f)){
        if(!Check(R.LaneClock==Run.Clock&&R.Garden.Draft.Pet==FieldPet::Tock&&R.Garden.Draft.Layout==2&&
            F.Pets.Id==FieldPet::Nori,TEXT("paused moving draft")))return;
        Shot(TEXT("Swap"));
    }
    Click(RangeDesk::Begin,10.70f);
    Key(EKeys::One,11.05f);
    if(At(11.53f)){
        if(!Check(Clean()&&F.Pets.Id==FieldPet::Tock&&F.Bots[0].Pos.X==980.&&
            !F.Bots[1].Pos.Equals(F.Bots[1].Prev)&&M.Casts[0]==1,TEXT("new companion on moving line")))return;
        Shot(TEXT("Flanks"));
    }
    Key(EKeys::M,11.76f);
    Key(EKeys::G,12.02f);
    if(At(12.29f)&&!Check(Parked()&&R.Setup.Same(Run.Setup)&&R.Console&&!R.GardenActive()&&
        F.ProofKits.Num()==2&&F.P.Get()==Run.Loan.Get()&&!F.Pets.Id&&!M.Recasts[0].Offer.Open()&&
        !M.Canticle.Clock.Open()&&!F.ProofPending,TEXT("loan identities and records restored")))return;
    Click(RangeDesk::Garden,12.51f);
    if(At(12.78f)&&!Check(Clean()&&R.Console,TEXT("pointer enter")))return;
    Key(EKeys::Gamepad_Special_Left,13.02f);
    if(At(13.25f)){
        if(!Check(F.GateEnabled&&!F.Ready&&!R.Active&&!R.Console&&!F.Story&&!F.Practice&&F.ProofKits.IsEmpty()&&
            F.P.Get()==Run.Story.Get()&&Bytes(F.P.Get())==Run.Original&&!ProofroomOwner(F.GetWorld()),
            TEXT("direct exit restores title and exact original")))return;
        End(Run.Shots==6);
    }
}
#endif
