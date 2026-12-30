#include "Field.h"
#include "ProofroomArena.h"
#include "RangeHouseDesk.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRangeHouse,"Flux.Proofroom.Challenges",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRangeHouse::RunTest(const FString& Parameters)
{
    for(int L=RangeHouse::Reflex;L<RangeHouse::Lanes;++L){
        for(int Hz:{20,30,60,144,240}){
            RangeHouse::FTrack All,Empty;
            for(int Frame=0;Frame<int(RangeHouse::Duration)*Hz;++Frame){
                const double T=double(Frame)/Hz;
                Empty.Settle(L,T);
                for(int I=0;I<RangeHouse::Count(L);++I){
                    if(RangeHouse::Exposed(L,I,T)<0)continue;
                    if(L==RangeHouse::Headshot&&All.Score(L,I,T,false)>=0)return false;
                    All.Score(L,I,T,true);
                    if(All.Score(L,I,T,true)>=0)return false;
                    for(int Dist=0;Dist<3;++Dist){
                        const FProofSetup S{L,Dist};
                        const auto P=S.Location(I,T);
                        if(P.X<200.||P.X>3450.||FMath::Abs(P.Y)>450.||P.Z!=0.)return false;
                    }
                }
            }
            Empty.Settle(L,RangeHouse::Duration);
            TestTrue(TEXT("Every window scored once"),All.Perfect(L)&&All.Best==RangeHouse::Total(L)&&All.Missed==0);
            TestTrue(TEXT("All unanswered windows expire"),!Empty.Points&&Empty.Missed==RangeHouse::Total(L));
        }
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxRangeHouseTrial(AField& F,float Before)
{
    if(!F.Test||!F.TrialMode)return;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto At=[&](float T){return Before<T&&F.Clock>=T;};
    auto Key=[&](FKey K,float T){
        if(At(T)||At(T+.065f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Click=[&](float T,float X,float Y){
        if(!At(T))return;
        F.Pointer.Synthetic=true;F.Pointer.Px=X;F.Pointer.Py=Y;F.Pointer.Inject=true;
    };
    auto Shot=[&](const TCHAR* Name){
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
    };
    auto Check=[&](bool Ok,const TCHAR* Why){
        if(!Ok){
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("RangeHouse FAIL %s at %.3f lane=%d points=%d"),Why,F.Clock,F.Proof.Setup.Lane,F.Proof.Marks.Points);
        }
    };
    auto Bytes=[](UFluxSave* P){TArray<uint8> Data;if(P)UGameplayStatics::SaveGameToMemory(P,Data);return Data;};
    static TArray<uint8> Saved;
    static TWeakObjectPtr<UFluxSave> Parked;
    static double Frozen=0;
    auto& R=F.Proof;
    auto Home=[&](){
        return F.GateEnabled&&!F.GatePage&&!R.Active&&!F.Ready&&!F.Practice&&!F.Story&&F.ProofKits.IsEmpty()&&
            !F.ProofPending&&F.P.Get()==Parked.Get()&&Bytes(F.P.Get())==Saved&&!ProofroomOwner(F.GetWorld());
    };
    if(At(.15f)){
        Parked=F.P.Get();Saved=Bytes(F.P.Get());
        Check(!Saved.IsEmpty()&&Home(),TEXT("fresh title"));
    }
    if(At(.8f))Shot(TEXT("RangeHouseHome"));
    Key(EKeys::Gamepad_FaceButton_Left,1.f);
    if(At(1.25f)){
        Check(R.Active&&R.Console&&R.Loan&&R.FromHome&&F.Practice&&F.Story.Get()==Parked.Get()&&
            F.P!=F.Story&&F.P->ProfileSlot==INDEX_NONE&&F.P->Owned.Num()==UFluxSave::GunCount(),TEXT("anonymous range"));
        if(R.Active){
            const int Initial=R.Preview;
            TSet<int32> Seen;
            for(int M=0;M<Highwater::ModelCount;++M){
                const int Start=R.Preview;
                for(int I=0;I<F.P->Owned.Num();++I){
                    Seen.Add(R.Preview);R.BrowseWeapon(*F.P,0,1);
                    if(R.Preview==Start)break;
                }
                R.BrowseWeapon(*F.P,1,0);
            }
            R.Preview=Initial;
            Check(Seen.Num()==F.P->Owned.Num(),TEXT("every weapon reachable via desk"));
            FString Why;Check(VerifyProofroom(F.GetWorld(),Why),TEXT("live range collision"));
        }
        Shot(TEXT("RangeHouseDesk"));
    }
    Key(EKeys::Gamepad_RightShoulder,1.42f);
    Key(EKeys::Gamepad_DPad_Down,1.59f);
    Key(EKeys::Gamepad_DPad_Right,1.76f);
    if(At(1.88f))Check(R.Console&&R.Next.Lane==RangeHouse::Headshot&&R.Next.Meters()==28&&F.P->Gun(R.Preview).Model==1,TEXT("model lane distance"));
    Key(EKeys::Gamepad_LeftShoulder,1.94f);
    Key(EKeys::Gamepad_DPad_Up,2.11f);
    Key(EKeys::Gamepad_DPad_Left,2.28f);
    const bool Held=(F.Clock>=2.35f&&F.Clock<2.74f)||(F.Clock>=2.94f&&F.Clock<3.20f);
    PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightTriggerAxis,Held?1.f:0.f,F.Clock-Before,1,FPlatformTime::Cycles64()));
    Key(EKeys::Gamepad_FaceButton_Bottom,2.50f);
    if(At(2.67f))Check(R.Active&&!R.Console&&!R.Current.Started&&!R.Current.Shots&&R.Setup.Lane==RangeHouse::Reflex&&!R.Setup.Wing,TEXT("held trigger guarded, chosen drill unchanged"));
    if(At(3.27f)){
        Check(R.Current.Started&&R.Current.Shots&&R.Current.Hits&&R.Marks.Points==1&&F.Bots.Num()==5,TEXT("real shot tags one exposure"));
        Shot(TEXT("RangeHouseReflex"));
    }
    Key(EKeys::Gamepad_DPad_Right,3.39f);
    if(At(3.53f)){Check(R.Console,TEXT("desk pause"));Frozen=R.Current.Elapsed;}
    if(At(3.79f))Check(R.Current.Elapsed==Frozen,TEXT("pause holds scoring clock"));
    Key(EKeys::Gamepad_FaceButton_Right,3.84f);
    if(At(4.02f))Check(!R.Console&&R.Current.Elapsed>Frozen,TEXT("resume"));
    for(int Lane=RangeHouse::Reflex;Lane<RangeHouse::Lanes;++Lane){
        const float Start=4.25f+.68f*(Lane-RangeHouse::Reflex);
        if(At(Start)&&R.Active){
            R.Setup={Lane,1};R.Restart(F);R.Start(F);
            Check(R.Current.Live()&&R.Current.Limit==20.&&F.Bots.Num()==R.Setup.Count(),TEXT("active 20 s challenge"));
            R.Current.Elapsed=Lane==RangeHouse::Horde?17.25:Lane==RangeHouse::Pursuit?2.54:.3;
            R.Position(F,.016f);
            int Visible=0;
            for(const auto& B:F.Bots)if(B.Actor&&!B.Actor->IsHidden()&&B.Pos.Z> -100.)++Visible;
            Check(Visible==(Lane==RangeHouse::Horde?6:Lane==RangeHouse::Pursuit?3:1),TEXT("correct visible targets"));
            const TCHAR* Names[]={TEXT("RangeHousePop"),TEXT("RangeHouseHead"),TEXT("RangeHouseTrack"),TEXT("RangeHouseRush"),TEXT("RangeHouseClose")};
            Shot(Names[Lane-RangeHouse::Reflex]);
        }
        if(At(Start+.34f)&&R.Active){
            R.Restart(F);R.Start(F);
            for(int I=0;I<RangeHouse::Total(Lane);++I){
                const auto W=RangeHouse::Window(Lane,I);
                R.Current.Elapsed=W.Open+.15;R.Position(F,.016f);
                if(!F.Bots.IsValidIndex(W.Target)){Check(false,TEXT("valid target"));break;}
                if(Lane==RangeHouse::Headshot){
                    F.Damage(W.Target,13,false);
                    Check(R.Marks.Points==I,TEXT("body cannot satisfy headshot"));
                }
                F.Damage(W.Target,13,true);F.Damage(W.Target,14,true);
                Check(R.Marks.Points==I+1,TEXT("once per window"));
            }
            R.Current.Elapsed=R.Current.Limit;R.Tick(F,.01f);
            Check(R.Current.Done&&R.Marks.Perfect(Lane)&&R.Runs[R.Slot].Marks.Perfect(Lane)&&
                F.P->Kills==0&&F.P->GunXP[0]==180&&Bytes(F.Story.Get())==Saved,TEXT("score only, no progression"));
        }
    }
    Key(EKeys::M,7.71f);
    if(At(7.84f)){Check(R.Console&&R.Runs[0].Score.Done,TEXT("score visible"));Shot(TEXT("RangeHouseResults"));}
    Key(EKeys::Gamepad_FaceButton_Top,7.96f);
    if(At(8.10f))Check(!R.Console&&R.Setup.Lane==RangeHouse::Close&&R.Marks.Points==0&&R.Current.Limit==20.,TEXT("replay restarts close targets"));
    Key(EKeys::M,8.24f);Key(EKeys::Gamepad_Special_Left,8.42f);
    if(At(8.68f))Check(Home(),TEXT("pad exit restores title without edits"));
    Click(8.85f,1055,605);
    Click(9.10f,180,462);
    Click(9.30f,949,156);
    Click(9.50f,390,156);
    if(At(9.66f))Check(R.Console&&R.Next.Lane==RangeHouse::Horde&&R.Next.Meters()==6&&F.P->Gun(R.Preview).Model!=0,TEXT("pointer launch activity distance model"));
    Click(9.78f,145,594);
    if(At(9.97f))Check(R.Active&&!R.Console&&F.Bots.Num()==6,TEXT("pointer starts horde"));
    Key(EKeys::M,10.10f);Click(10.32f,1120,58);
    if(At(10.62f))Check(Home(),TEXT("pointer exits without edits"));
    Key(EKeys::T,10.82f);
    if(At(11.1f))Check(R.FromHome&&R.Active&&R.Console&&R.Loan,TEXT("keyboard direct launch"));
    Key(EKeys::BackSpace,11.30f);
    if(At(11.68f)){
        Check(Home(),TEXT("keyboard exits without edits"));
        Parked.Reset();Saved.Reset();
        UE_LOG(LogTemp,Display,TEXT("RangeHouse complete %s"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"));
        FPlatformMisc::RequestExit(false);
    }
}
#endif
