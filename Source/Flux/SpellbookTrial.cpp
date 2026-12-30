#include "Field.h"
#include "SpellbookControls.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS || !UE_BUILD_SHIPPING
namespace BookChecks
{
static void Point(FluxTitle::FPointer& Pointer,SpellDesk::FRect Box,int W,int H,float X=.5f,float Y=.5f)
{
    const float Scale=FMath::Min(W/1280.f,H/720.f);
    const float Px=.5f*W+(Box.X+X*Box.W-640)*Scale;
    const float Py=.5f*H+(Box.Y+Y*Box.H-360)*Scale;
    Pointer.Locate(Px,Py,W,H,true,false,false,false);
#if !UE_BUILD_SHIPPING
    Pointer.Width=W;Pointer.Height=H;Pointer.Px=Px;Pointer.Py=Py;
#endif
}
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSpellDeskTest,"Flux.Arcanum.SpellDesk",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSpellDeskTest::RunTest(const FString&)
{
    // Mouse positioning uses the same centered grid as the four screens.
    using namespace SpellDesk;
    auto CheckPage=[&](const TArray<SpellDesk::FRect>& Items){
        for(int I=0;I<Items.Num();++I){
            const auto& Box=Items[I];
            if(Box.X<0||Box.Y<0||Box.X+Box.W>1280||Box.Y+Box.H>720)return false;
            for(int K=0;K<I;++K){
                const auto& Other=Items[K];
                if(Box.X<Other.X+Other.W&&Box.X+Box.W>Other.X&&
                   Box.Y<Other.Y+Other.H&&Box.Y+Box.H>Other.Y)return false;
            }
            for(FIntPoint Size:{FIntPoint(640,360),FIntPoint(960,540),FIntPoint(1280,1024),
                                FIntPoint(1920,1080),FIntPoint(3440,1440),FIntPoint(5120,1440)}){
                for(float Corner:{.05f,.5f,.95f}){
                    FluxTitle::FPointer Pointer;
                    BookChecks::Point(Pointer,Box,Size.X,Size.Y,Corner,1-Corner);
                    if(!Box.Hit(Pointer))return false;
                }
            }
        }
        return true;
    };
    TArray<SpellDesk::FRect> Home{Cycle,Skills,Forms,Catalyst,Foci,Bind(0),Bind(1),Learn,Refund,Reset,Armory};
    TArray<SpellDesk::FRect> FocusList{Sigils,Wear,Unequip,Back};
    TArray<SpellDesk::FRect> FormsList{Select,Remove,Back},InkList{Select,Remove,Back};
    for(int I=0;I<8;++I){Home.Add(School(I));FocusList.Add(Focus(I));InkList.Add(Rune(I));}
    for(int I=0;I<9;++I)Home.Add(Perk(I));
    for(int I=0;I<3;++I){FormsList.Add(Form(I));FormsList.Add(Gift(I));}
    for(int I=0;I<4;++I)InkList.Add(Sigil(I));
    TestTrue(TEXT("Book targets"),CheckPage(Home));
    TestTrue(TEXT("Focus targets"),CheckPage(FocusList));
    TestTrue(TEXT("Moonwell targets"),CheckPage(FormsList));
    TestTrue(TEXT("Sigil targets"),CheckPage(InkList));
    TestTrue(TEXT("Review targets"),CheckPage({Confirm,Cancel}));

    FFlick Stick;
    TestTrue(TEXT("No carried movement"),!Stick.Read(1.,0.));
    TestTrue(TEXT("One step until neutral"),!Stick.Read(.12,.11)&&Stick.Read(1.,.2)==1&&!Stick.Read(1.,0.));
    TestTrue(TEXT("Ignore vertical motion"),!Stick.Read(0.,0.)&&!Stick.Read(.81,.92)&&Stick.Read(-1.,.2)==-1);

    // Cross-check the warning against real top-down school validation at
    // every purchase depth and for each of the three exclusive capstones.
    auto* P=NewObject<UFluxSave>();
    for(int Id=0;Id<UFluxSave::SchoolCount;++Id){
        P->AwardSpellXP(Id,1540);
        for(int Column=0;Column<3;++Column)for(int Depth=1;Depth<=12;++Depth)
        for(int Node=0;Node<9;++Node){
            P->SpellReset(Id);
            const int Order[]={0,1,2,3,4,5,0,6+Column,1,2,3,4};
            for(int N=0;N<Depth;++N)if(!P->SpellLearn(Id,Order[N]))return false;
            const int Before=P->SpellPoints(Id),Code=Snapshot(*P,Id);
            const int Amount=Returned(Code,Node,false);
            FReview Note;
            if(Returned(Code,Node,true)!=Depth||Note.Ask(Id,Node,Code,false)!=(Amount>1))return false;
            const bool Changed=P->SpellRefund(Id,Node);
            if(Changed!=(Amount>0)||P->SpellPoints(Id)-Before!=Amount)return false;
            if(Note.Active()&&Note.Same(Id,Node,Snapshot(*P,Id)))return false;
        }
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxSpellDeskTrial(AField& F,float Previous)
{
    struct FCase
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UFluxSave> Original;
        TArray<uint8> Bytes;
        int Checks=0,Views=0,Before=0;
        bool Done=false;
    };
    static FCase Run;
    if(Run.Owner.Get()!=&F||Previous<=0){Run={};Run.Owner=&F;}
    if(Run.Done)return;
    const auto* Flags=FCommandLine::Get();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto Finish=[&](bool OK){
        F.TrialFail|=!OK;Run.Done=true;
        UE_LOG(LogTemp,Display,TEXT("SpellDesk complete %s checks=%d views=%d t=%.2f"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Run.Checks,Run.Views,F.Clock);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Automation||F.Showcase||F.TrialFail||!PC||!F.P||
       F.P->ReadOnly()||F.P->SaveRevision()||F.P->GetOuter()!=GetTransientPackage()||F.SaveFail||
       !FParse::Param(Flags,TEXT("FluxSpellDesk"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
       !FParse::Param(Flags,TEXT("RenderOffscreen"))||F.Clock>16){Finish(false);return;}
    auto& R=F.Proof;
    auto& Review=F.Rituals.Review;
    auto Check=[&](bool OK,const TCHAR* Text){
        ++Run.Checks;
        if(!OK){
            UE_LOG(LogTemp,Error,TEXT("SpellDesk FAIL %s t=%.2f menu=%d tree=%d node=%d school=%d review=%d forms=%d foci=%d sigils=%d"),
                Text,F.Clock,F.Menu,F.Tree,F.Node,F.School,Review.Amount,F.Bonds.Open,F.Rituals.Open,F.Insignia.Open);
            Finish(false);
        }
        return OK;
    };
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto At=[&](float T){return Previous<T&&F.Clock>=T;};
    auto Key=[&](FKey K,float T){
        if(At(T)||At(T+.066f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Click=[&](SpellDesk::FRect Box,float T,bool Wide=false){
        if(!At(T))return;
        BookChecks::Point(F.Pointer,Box,Wide?3440:640,Wide?1440:360,.42f,.67f);
        F.Pointer.Synthetic=true;F.Pointer.Inject=true;
    };
    auto Shot=[&](const TCHAR* Name){
        ++Run.Views;
        if(FParse::Param(Flags,TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("SpellDesk"))+Name+TEXT(".png")),false,false);
    };
    auto Bytes=[&](){TArray<uint8> Data;UGameplayStatics::SaveGameToMemory(F.P.Get(),Data);return Data;};
    if(At(.16f)){
        Run.Original=F.P.Get();Run.Bytes=Bytes();
        R.Enter(F,true);
        if(!Check(R.Active&&R.Console&&R.Loan&&F.P!=F.Story&&!Run.Bytes.IsEmpty(),TEXT("detached loan")))return;
    }
    Key(EKeys::G,.34f);
    Key(EKeys::Gamepad_FaceButton_Right,.52f);
    Key(EKeys::G,.77f);
    if(At(.95f)&&!Check(R.GardenActive()&&F.Tree&&F.Menu&&F.School==0&&F.Node==60,TEXT("open from practice")))return;
    const float Axis=F.Clock>=1.02f&&F.Clock<1.31f?-.91f:0.f;
    PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftX,Axis,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    if(At(1.28f)&&!Check(F.School==7,TEXT("one previous school on a held flick")))return;
    Key(EKeys::Gamepad_FaceButton_Top,1.45f);
    if(At(1.59f)&&!Check(F.School==0,TEXT("controller next school")))return;
    Click(SpellDesk::School(2),1.74f);
    Click(SpellDesk::Perk(4),1.89f,true);
    if(At(2.04f)){
        if(!Check(F.School==2&&F.Node==64&&F.P->SpellPoints(2)==0,TEXT("small school tab and ultrawide perk")))return;
        Shot(TEXT("Tree"));
    }
    Click(SpellDesk::Reset,2.20f);
    if(At(2.38f)){
        if(!Check(Review.Active()&&Review.Amount==12&&Review.Neutral&&F.P->SpellPoints(2)==0,TEXT("warning before mutation")))return;
        Shot(TEXT("Review"));
    }
    Key(EKeys::Gamepad_FaceButton_Right,2.54f);
    if(At(2.68f)&&!Check(!Review.Active()&&F.Tree&&F.Node==64&&!F.P->SpellPoints(2),TEXT("cancel stays in book")))return;
    Key(EKeys::Gamepad_LeftShoulder,2.86f);
    Click(SpellDesk::Confirm,3.12f,true);
    if(At(3.26f)&&!Check(!Review.Active()&&F.P->SpellPoints(2)==12&&F.P->SpellMK(2)==12,TEXT("reset keeps mastery")))return;
    for(int I=0;I<4;++I){
        Click(SpellDesk::Perk(I),3.42f+I*.26f,I%2==0);
        Click(SpellDesk::Learn,3.55f+I*.26f,I%2!=0);
    }
    Click(SpellDesk::Perk(0),4.50f);
    Click(SpellDesk::Refund,4.67f,true);
    if(At(4.82f)&&!Check(Review.Active()&&!Review.All&&Review.Amount==2&&F.P->SpellPoints(2)==8,
        TEXT("dependent points preview")))return;
    Click(SpellDesk::Cancel,4.97f);
    Key(EKeys::Gamepad_FaceButton_Left,5.14f);
    Key(EKeys::Gamepad_FaceButton_Bottom,5.37f);
    if(At(5.52f)&&!Check(!Review.Active()&&F.P->SpellPoints(2)==10&&!F.P->SpellRank(2,3),TEXT("controller bulk refund")))return;
    Click(SpellDesk::Perk(1),5.69f,true);
    Click(SpellDesk::Refund,5.86f);
    if(At(6.02f)){
        if(!Check(!Review.Active()&&F.P->SpellPoints(2)==11,TEXT("single point stays direct")))return;
        Run.Before=F.P->Catalyst(2);
    }
    Click(SpellDesk::Catalyst,6.17f);
    Click(SpellDesk::Bind(0),6.33f,true);
    if(At(6.48f)&&!Check(F.P->SpellSlot(0)==2&&F.P->Catalyst(2)!=Run.Before,TEXT("catalyst and left binding")))return;
    Click(SpellDesk::Bind(1),6.63f);
    if(At(6.77f)&&!Check(F.P->SpellSlot(0)==1&&F.P->SpellSlot(1)==2,TEXT("swap sides")))return;
    Click(SpellDesk::Foci,6.93f,true);
    Click(SpellDesk::Focus(1),7.10f);
    Click(SpellDesk::Wear,7.27f,true);
    if(At(7.42f)){
        if(!Check(F.Rituals.Open&&F.P->RitualSlot==1,TEXT("equip focus")))return;
        Shot(TEXT("Focus"));
    }
    Click(SpellDesk::Unequip,7.56f);
    Click(SpellDesk::Sigils,7.72f,true);
    Click(SpellDesk::Rune(3),7.88f);
    Click(SpellDesk::Sigil(1),8.04f,true);
    Click(SpellDesk::Select,8.20f);
    if(At(8.37f)){
        if(!Check(F.Insignia.Open&&F.Insignia.School==3&&F.Insignia.Row==1&&F.P->RitualSlot<0&&
            F.P->Catalyst(3)>=5,TEXT("sigil school, choice and equip")))return;
        Shot(TEXT("Sigil"));
    }
    Click(SpellDesk::Remove,8.53f,true);
    Click(SpellDesk::Back,8.70f);
    Click(SpellDesk::Back,8.87f,true);
    if(At(9.f)&&!Check(!F.Insignia.Open&&!F.Rituals.Open&&F.Node>=60&&F.P->Catalyst(3)<5,TEXT("two distinct back actions")))return;
    Click(SpellDesk::Forms,9.16f);
    Click(SpellDesk::Form(2),9.32f,true);
    Click(SpellDesk::Gift(2),9.48f);
    if(At(9.62f)){
        if(!Check(F.Bonds.Open&&F.Bonds.Row==2&&F.Bonds.Gift==2,TEXT("Moonwell selectors")))return;
        Shot(TEXT("Moonwell"));
    }
    Click(SpellDesk::Back,9.79f,true);
    Click(SpellDesk::Skills,9.95f);
    if(At(10.09f)&&!Check(!F.Bonds.Open&&F.Tree&&F.Node==0,TEXT("return to base skills")))return;
    Key(EKeys::G,10.26f);
    Click(SpellDesk::Armory,10.45f,true);
    if(At(10.61f)&&!Check(!F.Tree&&F.Menu&&R.Pending&&!R.Console,TEXT("return to armory")))return;
    Key(EKeys::Gamepad_FaceButton_Right,10.77f);
    if(At(11.04f)&&!Check(R.GardenActive()&&!R.Current.Started&&!R.Console&&!F.Menu&&!R.Pending&&
           F.P->SpellSlot(0)==1&&F.P->SpellSlot(1)==2&&!F.Firing,TEXT("unscored fresh line")))return;
    Key(EKeys::M,11.21f);
    Key(EKeys::BackSpace,11.47f);
    if(At(11.72f)){
        if(!Check(!F.Practice&&!R.Active&&!F.Story&&F.P.Get()==Run.Original.Get()&&Bytes()==Run.Bytes&&
            F.ProofKits.IsEmpty()&&!F.SavePending&&!Review.Active(),TEXT("no campaign writes")))return;
        Finish(Run.Views==5);
    }
}
#endif
