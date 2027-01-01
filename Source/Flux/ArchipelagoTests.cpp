#include "Field.h"
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING && defined(FLUX_ARCHIPELAGO_CATALOG)
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"
#include "Continuity.h"
#include "Finish.h"
#include "GearRehearsal.h"
#include "Gunplay.h"
#include "Honors.h"
#include "Loadout.h"
#include "LootUI.h"
#include "OpticMount.h"
#include "PrismHardware.h"
#include "QuickRules.h"
#include "SummitRules.h"
#include "VocationMastery.h"

namespace ArchipelagoTests
{
struct FInMemory final:FFluxStorage
{
    TArray<uint8> Banks[2];
    int Mode=0;
    int32 Journey()const override{return Mode;}
    int32 ProfileIndex()const override{return 8;}
    EFluxRead Read(int32 Index,TArray<uint8>& Bytes)override
    {
        Bytes=Banks[Index];return Bytes.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
    }
    bool Write(int32 Index,const TArray<uint8>& Bytes)override{Banks[Index]=Bytes;return true;}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxArchipelagoCatalog,"Flux.Arsenal.Archipelago.Catalog",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxArchipelagoCatalog::RunTest(const FString&)
{
    namespace A=Archipelago;
    auto* P=NewObject<UFluxSave>();
    if(!TestTrue(TEXT("Full append-only inventory"),P->GunCount()==Arsenal::End&&Highwater::End==A::First&&
        Highwater::ModelCount==168&&A::ModelCount==67&&LootGroupCount()==173&&A::First==512&&A::End==560))return false;
    auto* Kit=FProofRoom::MakeLoan();
    if(!TestTrue(TEXT("Practice loan registered the full firearm catalog"),Kit&&Kit->Bench.Loan&&
        Kit->ProfileSlot==INDEX_NONE&&Kit->Owned.Num()==Arsenal::End))return false;
    TSet<FString> Effects,Names,Signatures;
    for(int Id=0;Id<A::End;++Id){
        const auto& G=P->Gun(Id);
        Names.Add(FString(G.Name).ToLower());
        Signatures.Add(FString(P->SignatureName(Id)).ToLower());
        if(!A::Gun(Id))continue;
        const int M=G.Model;
        Effects.Add(FString(P->WeaponBehavior(Id)));
        if(!TestTrue(TEXT("Catalog, socket, service, hand and sight tables"),
            A::ModelFor(Id)==M&&Highwater::SharedRig(M)&&Highwater::Model(Id)==M&&
            Highwater::Socket(M)==A::Socket(M)&&FFluxHandRig::Supports(M)&&Gunplay::Detachable(M)&&
            FAfterstormRig::Identify(FString(Enamel::Model(M))+TEXT("_frame"))==M&&
            PrismHardware::Resolve(M)==A::Socket(M)+5&&PrismHardware::Find(PrismHardware::Resolve(M))&&
            FOpticMount::Group(M)==FOpticMount::Group(A::Socket(M))&&
            M<FluxMastery::Models&&SummitRules::Family(M)>=0&&QuickRules::Role(M)>=0&&
            GearRehearsal::Valid(M)&&!GearRehearsal::Edge(M)&&
            FAfterstormRig::IsEmitter(M,FAfterstormRig::Tint(M))))return false;
        if(!TestTrue(TEXT("Distinct trims, art, signature, loot and practice"),
            G.Unlock>=2&&G.Unlock<=1200&&(A::Variant(Id)==0||P->Gun(Id-1).Unlock<G.Unlock)&&
            Kit->Equip(Id)&&Kit->GunLevel(Id)==3&&Kit->Rarity(Id)==2&&Kit->CanTemper(Id)&&
            Kit->ArtBudget(Id)>0&&Kit->SignatureTier(Id)>0&&Kit->DPSFor(Id)>0&&Kit->SpreadFor(Id)>0&&
            Kit->IntervalFor(Id)>0&&Kit->ReloadFor(Id)>0&&Kit->MagazineFor(Id)>=6))return false;
        for(int Mode=0;Mode<FluxJourney::Count;++Mode){
            P->JourneyId=Mode;P->Level=G.Unlock-1;
            if(!TestFalse(TEXT("No early drops"),P->CanFind(Id)))return false;
            ++P->Level;
            if(!TestTrue(TEXT("All modes open at the authored tier"),P->CanFind(Id)))return false;
        }
        for(int S=0;S<BenchRules::Sockets;++S)for(int J=1;J<=BenchRules::Items;++J){
            const int64 Code=BenchRules::Set(0,S,J);
            if(!Kit->Bench.Fit(*Kit,Id,Code)||Kit->Bench.Part(Id,S)!=J||
               !Kit->Bench.Record(*Kit,Id,2,Code)||Kit->Bench.Pattern(Id,2)!=Code)
                return TestTrue(TEXT("Every functional, reticle, tint and charm choice works on every trim"),false);
        }
    }
    return TestTrue(TEXT("Unique names, signatures and family effects"),
        Names.Num()==A::End&&Signatures.Num()==A::End&&Effects.Num()==A::End-A::First);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxArchipelagoDrops,"Flux.Arsenal.Archipelago.Drops",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxArchipelagoDrops::RunTest(const FString&)
{
    namespace A=Archipelago;
    const auto* Serial=FindFProperty<FIntProperty>(UFluxSave::StaticClass(),TEXT("LootSerial"));
    if(!TestTrue(TEXT("Serial is a saved integer"),Serial!=nullptr))return false;
    for(int Mode=0;Mode<FluxJourney::Count;++Mode){
        for(int Family=0;Family<A::Models;++Family){
            auto* P=NewObject<UFluxSave>();
            P->JourneyId=Mode;P->Level=1200;
            const int Wanted=A::First+A::Variants*Family;
            P->Owned.Reset();
            for(int I=0;I<Arsenal::End;++I)if(A::Family(I)!=Family)P->Owned.Add(I);
            const int Before=P->Owned.Num();
            int Next=INDEX_NONE;
            // Preserve a naturally rolled duplicate and test only true new draws.
            for(int Seed=1;Seed<=32&&P->Owned.Num()==Before;++Seed){
                P->CampaignSeed=Seed*461;
                Serial->SetPropertyValue_InContainer(P,7);
                Next=P->RollLoot(false);
            }
            if(!TestTrue(TEXT("Eighth stock discovery introduces the missing family"),
                Next==Wanted&&P->Owned.Num()==Before+1&&P->Owned.Contains(Next)))return false;
            P->Owned.Remove(Wanted);
            Next=INDEX_NONE;
            for(int N=0;N<32&&P->Owned.Num()==Before;++N)Next=P->RollLoot(true);
            if(!TestTrue(TEXT("Unclaimed elite can introduce final missing family"),
                Next==Wanted&&P->Owned.Num()==Before+1))return false;
            for(int N=0;N<72&&P->Owned.Num()<Arsenal::End;++N)P->RollLoot(true);
            if(!TestTrue(TEXT("All eight trims remain available with no repeat rows"),
                P->Owned.Num()==Arsenal::End&&Heirloom::Inspect(*P).CanWear(12)))return false;
            for(int I=Wanted;I<Wanted+A::Variants;++I)if(!P->Owned.Contains(I))
                return TestTrue(TEXT("No missing variants"),false);
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxArchipelagoPersistence,"Flux.Arsenal.Archipelago.Migration",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxArchipelagoPersistence::RunTest(const FString&)
{
    namespace A=Archipelago;
    const auto* Ranks=FindFProperty<FArrayProperty>(UFluxSave::StaticClass(),TEXT("WeaponRanks"));
    if(!TestTrue(TEXT("Saved weapon arts"),Ranks&&Ranks->Inner->IsA<FByteProperty>()))return false;
    auto OldShape=[Ranks](UFluxSave* P){
        P->GunXP.SetNum(A::First);P->Rolls.SetNum(A::First);P->Skins.SetNum(A::First);
        P->HuntFitted.SetNum(A::First);P->WeaponTraining.SetNum(A::First);
        P->PrismKits.SetNum(A::First);
        P->Bench.Assembled.SetNum(A::First);P->Bench.Drawings.SetNum(A::First*BenchRules::Plans);
        Ranks->ContainerPtrToValuePtr<TArray<uint8>>(P)->SetNum(A::First*15);
    };
    for(int Mode=0;Mode<3;++Mode){
        ArchipelagoTests::FInMemory Pair;Pair.Mode=Mode;
        auto* P=FFluxContinuity::Load(Pair);
        P->CampaignSeed=7013;P->Level=1200;
        for(int Id=2;Id<A::First;++Id)P->Owned.Add(Id);
        constexpr int Last=511;
        P->GunXP[Last]=28000;P->Rolls[Last].Favorite=true;P->Rolls[Last].TemperHits=360;
        P->StyleBits|=3;P->Skins[Last]=1;P->PrismMask=255;
        constexpr int Rail=Prism::Pair(Prism::Drift,Prism::Loom);
        P->PrismKits[Last].A=Prism::Pair(Prism::Blink,Prism::Pendulum);
        P->PrismKits[Last].B=Rail;
        P->Bench.Collection.Init(BenchRules::Tiers,BenchRules::Inventory);
        const int64 OldCode=BenchRules::Set(BenchRules::Set(0,BenchRules::Muzzle,1),BenchRules::Reticle,2);
        const int64 NewCode=BenchRules::Set(OldCode,BenchRules::TriggerGroup,2);
        if(!TestTrue(TEXT("Highwater configuration supported before migration"),
           P->Equip(Last)&&P->Learn(45)&&P->PrismFit(Last,Rail)&&
           P->Bench.Fit(*P,Last,NewCode)&&P->Bench.Record(*P,Last,0,OldCode)&&
           P->Bench.Record(*P,Last,2,NewCode)&&P->QuickAssign(5,Last)))return false;
        P->QuickEnabled=true;P->WornHonor=12;P->FocusGun=Last;
        P->Presets[2]=FLoadoutRules::Capture(*P,4);
        const auto Expected=P->Presets[2];
        if(!TestTrue(TEXT("A real build with a tagged extension code"),
            FLoadoutRules::Valid(Expected)&&Expected.BenchCode==NewCode&&Expected.Gun==Last&&Expected.PrismCode==Rail&&
            Expected.Ranks[FLoadoutRules::Art]==1))return false;
        OldShape(P);
        P->Owned.Add(A::First);P->Owned.Add(A::End-1); // invalid for the old shape
        if(!TestTrue(TEXT("Serialize exact 512-slot checkpoint"),FFluxContinuity::Store(*P,Pair)))return false;
        auto* Q=FFluxContinuity::Load(Pair);
        if(!TestTrue(TEXT("Do not grant new items during migration"),Q&&!Q->ReadOnly()&&Q->JourneyId==Mode&&Q->ProfileSlot==8&&
            Q->Owned.Num()==A::First&&!Q->Owned.Contains(A::First)&&!Q->Owned.Contains(A::End-1)&&
            Q->GunXP.Num()==Arsenal::End&&Q->Rolls.Num()==Arsenal::End&&Q->Skins.Num()==Arsenal::End&&
            Q->WeaponTraining.Num()==Arsenal::End&&Q->PrismKits.Num()==Arsenal::End&&Q->PrismKit(A::First)==0&&
            Q->Bench.Assembled.Num()==Arsenal::End&&Q->Bench.Drawings.Num()==Arsenal::End*BenchRules::Plans&&
            Ranks->ContainerPtrToValuePtr<TArray<uint8>>(Q)->Num()==Arsenal::End*15&&
            Q->GunXP[A::First]==0&&!Q->Bench.Get(A::End-1)))return false;
        if(!TestTrue(TEXT("Keep old skin, XP, favorite, quickbar, both codes, label and preset choices"),
            Q->Equipped==Last&&Q->QuickId(5)==Last&&Q->FocusGun==Last&&Q->Skins[Last]==1&&
            Q->GunXP[Last]==28000&&Q->Roll(Last).Favorite&&Q->Roll(Last).TemperHits==360&&
            Q->ArtRank(Last,0)==1&&Q->PrismKit(Last)==Rail&&Q->PrismKits[Last].A==Prism::Pair(Prism::Blink,Prism::Pendulum)&&
            Q->PrismKits[Last].B==Rail&&Q->Presets[2].PrismCode==Rail&&
            Q->Bench.Pattern(Last,0)==OldCode&&Q->Bench.Pattern(Last,2)==NewCode&&Q->Bench.Get(Last)==NewCode&&
            Q->Presets[2].Label==Expected.Label&&Q->Presets[2].BenchCode==NewCode&&
            Q->Presets[2].Ranks==Expected.Ranks&&Q->Presets[2].Outfit==Expected.Outfit&&
            FLoadoutRules::Same(Q->Presets[2],Expected)))return false;
        if(!TestTrue(TEXT("Retain both earned completion seals"),
            (Q->OriginalAwards&192)==192&&Q->WornHonor==12&&Heirloom::Inspect(*Q).CanWear(9)))return false;
        Q->Owned.Add(A::End-1);Q->GunXP[A::End-1]=28000;
        if(!TestTrue(TEXT("Fourth build can equip the last new gun"),
            Q->Equip(A::End-1)&&Q->Bench.Fit(*Q,A::End-1,NewCode)&&Q->QuickAssign(4,A::End-1)))return false;
        Q->Presets[3]=FLoadoutRules::Capture(*Q,5);
        const auto NewBuild=Q->Presets[3];
        if(!TestTrue(TEXT("Seal expanded checkpoint"),FFluxContinuity::Store(*Q,Pair)))return false;
        auto* R=FFluxContinuity::Load(Pair);
        if(!TestTrue(TEXT("Mixed builds remain independent after repeated load"),
            R&&R->Equipped==A::End-1&&R->QuickId(4)==A::End-1&&R->QuickId(5)==Last&&
            R->WornHonor==12&&R->Bench.Get(A::End-1)==NewCode&&
            FLoadoutRules::Same(R->Presets[2],Expected)&&FLoadoutRules::Same(R->Presets[3],NewBuild)))return false;
        ArchipelagoTests::FInMemory Other;Other.Mode=Mode;
        auto* Sparse=FFluxContinuity::Load(Other);
        Sparse->CampaignSeed=334;Sparse->OriginalAwards=192;Sparse->WornHonor=12;
        Sparse->Owned={0,1,511,511,559};OldShape(Sparse);
        if(!TestTrue(TEXT("Enter sparse checkpoint"),FFluxContinuity::Store(*Sparse,Other)))return false;
        const auto* Clean=FFluxContinuity::Load(Other);
        if(!TestTrue(TEXT("No false completion credit from repeats or stale selection"),Clean&&Clean->Owned.Num()==3&&
            !(Clean->OriginalAwards&192)&&!Clean->WornHonor&&!Heirloom::Inspect(*Clean).CanWear(12)))return false;
    }
    return true;
}
#endif
