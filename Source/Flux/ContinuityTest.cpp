#include "Continuity.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "ContinuityRules.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Progress.h"

namespace FluxCheck
{
    struct FSim final : FFluxStorage
    {
        TArray<uint8> Data[2];
        int Writes=0,Denied=-1,Last=-1;
        bool Short=false,Fail=false;
        EFluxRead Read(int32 Index,TArray<uint8>& Bytes) override
        {
            if(Index==Denied) return EFluxRead::Unreadable;
            Bytes=Data[Index];
            return Bytes.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
        }
        bool Write(int32 Index,const TArray<uint8>& Bytes) override
        {
            ++Writes;
            Last=Index;
            Data[Index]=Bytes;
            if(Short) Data[Index].SetNum(Bytes.Num()/2);
            return !Fail;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxContinuityTest,"Flux.Launch.Continuity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FFluxContinuityTest::RunTest(const FString&)
{
    using Save=FFluxContinuity;
    using FluxCheck::FSim;
    FSim Media;
    auto* P=Save::Load(Media);
    TestTrue(TEXT("Fresh with two empty slots"),!P->ReadOnly() && !P->Recovered() && !P->SaveRevision() && P->Owned.Num()==2);
    P->CampaignSeed=757;
    P->Wave=23;
    P->Level=91;
    P->Owned.Add(79);
    P->GunXP.SetNum(80);
    P->GunXP[79]=1980;
    P->Equipped=79;
    P->TrailWave=23;
    P->TrailTier=2;
    // UE creates the legacy body and header, without our integrity trailer.
    P->Revision=11;
    if(!TestTrue(TEXT("Serialize v0"),UGameplayStatics::SaveGameToMemory(P,Media.Data[1]))) return false;
    const auto Legacy=Media.Data[1];
    // These are current-engine writes. A legacy UE version keeps its
    // original reader, and a complete old record must still migrate.
    const uint8 Basic[]={5,0,0,0,'N','o','n','e',0};
    uint8 GuidForm[29]={5,0,0,0,'N','o','n','e',0,1,0,0,0,8};
    const uint8 Wide[]={251,255,255,255,'N',0,'o',0,'n',0,'e',0,0,0,0,0,0,0};
    TestFalse(TEXT("A nested item boundary is not the end of a profile"),FluxCheck::TaggedObjectEnd(Basic,9));
    TestTrue(TEXT("Tagged data with and without a GUID"),
        FluxCheck::TaggedObjectEnd(GuidForm,29) && FluxCheck::TaggedObjectEnd(Wide,18));
    for(int I=0; I<9; ++I)TestFalse(TEXT("Partial name is never a complete record"),FluxCheck::TaggedObjectEnd(Basic,I));
    GuidForm[13]=0;
    TestFalse(TEXT("Empty GUID rejected"),FluxCheck::TaggedObjectEnd(GuidForm,29));
    GuidForm[9]=2;
    TestFalse(TEXT("Unknown tail is incomplete"),FluxCheck::TaggedObjectEnd(GuidForm,29));
    TestTrue(TEXT("The legacy UE save writer still produces a readable body"),FluxCheck::TaggedObjectEnd(Legacy.GetData(),Legacy.Num()));
    // Emulate a pre-field body. UE ignores an unknown named tag of the same length.
    constexpr char FormatName[]="CheckpointFormat";
    for(int32 I=0;I+int32(sizeof(FormatName))<=Media.Data[1].Num();++I)
    {
        if(FMemory::Memcmp(Media.Data[1].GetData()+I,FormatName,sizeof(FormatName))==0)
        {
            Media.Data[1][I]='Z';
            break;
        }
    }
    auto* Old=Save::Load(Media);
    if(!TestTrue(TEXT("Compatible GVAS with short legacy arrays"),
       !Old->ReadOnly() && Old->SaveRevision()==11 && Old->Wave==23 && Old->Level==91 &&
       Old->Equipped==79 && Old->GunXP.Num()==Old->GunCount() && Old->GunXP[79]==1980 &&
       Old->TrailWave==23 && Old->TrailTier==2)) return false;
    const auto Untouched=Media.Data[1];
    Old->XP=37;
    if(!TestTrue(TEXT("Upgrade into B"),Save::Store(*Old,Media) && Media.Last==0 &&
        Media.Data[1]==Untouched && Old->SaveRevision()==12)) return false;
    const auto Latest=Media.Data[0];
    auto* Stock=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Latest));
    TestTrue(TEXT("Standard UE can still read GVAS payload"),Stock && Stock->XP==37 && Stock->Revision==12);
    auto* Live=Save::Load(Media);
    TestTrue(TEXT("Choose newest verified"),Live->SaveRevision()==12 && Live->XP==37 && !Live->Recovered());
    FSim Other;
    TestFalse(TEXT("Foreign backend rejected"),Save::Store(*Live,Other));
    TestFalse(TEXT("Unattached object rejected"),Save::Store(*NewObject<UFluxSave>(),Media));
    TestFalse(TEXT("Practice clone cannot checkpoint"),Save::Store(*DuplicateObject<UFluxSave>(Live,GetTransientPackage()),Media));
    for(int Side=0;Side<2;++Side)
    {
        const auto Prior=Media.Data[Side];
        const int64 Before=Live->SaveRevision();
        Media.Short=true;
        Media.Fail=Side==0;
        TestFalse(TEXT("Short write or lying disk"),Save::Store(*Live,Media));
        TestTrue(TEXT("No rotation, previous intact"),Media.Last==1-Side && Live->SaveRevision()==Before && Media.Data[Side]==Prior);
        auto* Restart=Save::Load(Media);
        TestTrue(TEXT("Damaged slot skipped on restart"),Restart->Recovered() && !Restart->ReadOnly() && Restart->SaveRevision()==Before);
        Media.Short=Media.Fail=false;
        TestTrue(TEXT("Retry same target"),Save::Store(*Live,Media) && Media.Data[Side]==Prior && Live->SaveRevision()==Before+1);
    }
    for(int Case=0;Case<9;++Case)
    {
        FSim Broken;
        Broken.Data[1]=Legacy;
        Broken.Data[0]=Latest;
        auto& B=Broken.Data[0];
        if(Case==0) B[B.Num()/2]^=1;
        if(Case==1) B.SetNum(B.Num()-FluxCheck::Footer);
        if(Case==2) B.SetNum(B.Num()-1);
        if(Case==3) B[4]=4; // newer GVAS
        if(Case==4) B[B.Num()-8]=2; // newer seal
        if(Case==5) Broken.Denied=0;
        if(Case==6)
        {
            auto* Future=NewObject<UFluxSave>();
            Future->Revision=12;
            Future->CheckpointFormat=2;
            B.Reset();
            UGameplayStatics::SaveGameToMemory(Future,B);
        }
        if(Case==7) B=Legacy; // wrong parity duplicated in the other slot
        if(Case==8) {B.SetNum(6); Broken.Data[1].SetNum(12);}
        auto* R=Save::Load(Broken);
        TestTrue(TEXT("No bad promotion"),R->Revision==(Case==8?0:11));
        if(Case<3)
            TestTrue(TEXT("Detect damage and heal only B"),R->Recovered() && Save::Store(*R,Broken) && Broken.Last==0 && Broken.Data[1]==Legacy);
        else
            TestTrue(TEXT("Protect both on ambiguity"),R->ReadOnly() && !Save::Store(*R,Broken) && !Broken.Writes);
    }
    FSim Mixed;
    auto* Second=NewObject<UFluxSave>();
    Second->Revision=12;
    Second->CampaignSeed=758;
    Mixed.Data[1]=Legacy;
    UGameplayStatics::SaveGameToMemory(Second,Mixed.Data[0]);
    auto* Conflict=Save::Load(Mixed);
    TestTrue(TEXT("Separate campaigns stay intact"),Conflict->ReadOnly() && !Save::Store(*Conflict,Mixed) && !Mixed.Writes);
    auto* Stale=Save::Load(Media);
    auto* Winner=Save::Load(Media);
    TestTrue(TEXT("Current instance commits"),Save::Store(*Winner,Media));
    const int BeforeWrites=Media.Writes;
    TestTrue(TEXT("Stale session freezes"),!Save::Store(*Stale,Media) && Stale->ReadOnly() && BeforeWrites==Media.Writes);
    return true;
}
#endif
