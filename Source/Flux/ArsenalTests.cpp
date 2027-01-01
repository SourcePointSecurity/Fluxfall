#include "Field.h"
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"
#include "ArsenalArc.h"
#include "ArsenalDraw.h"
#include "ArsenalFeelAudit.h"
#include "Continuity.h"
#include "JourneyRules.h"
#include "Finish.h"
#include "GearRehearsal.h"
#include "Gunplay.h"
#include "GunLegacyRules.h"
#include "Honors.h"
#include "Loadout.h"
#include "LootUI.h"
#include "OpticMount.h"
#include "PrismHardware.h"
#include "QuickRules.h"
#include "SummitRules.h"
#include "VocationMastery.h"

namespace FluxArmory
{
    int32 Group(int32 Model);
    bool Matches(const UFluxSave* P,int32 Id,int32 Filter);
}
namespace AtelierTests
{
struct FMemory final : FFluxStorage
{
    TArray<uint8> Data[2];
    int Mode=0;
    int32 ProfileIndex()const override{return 7;}
    int32 Journey()const override{return Mode;}
    EFluxRead Read(int32 Bank,TArray<uint8>& Bytes)override
    {
        Bytes=Data[Bank];
        return Bytes.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
    }
    bool Write(int32 Bank,const TArray<uint8>& Bytes)override
    {
        Data[Bank]=Bytes;
        return true;
    }
};
static constexpr auto Flags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxArsenalFeedback,"Flux.Arsenal.Atelier.ControllerFeedback",AtelierTests::Flags)
bool FFluxArsenalFeedback::RunTest(const FString&)
{
    ArsenalFeel::FAudit Audit;
    for(int Id=0;Id<UFluxSave::GunCount();++Id)
    {
        const auto& G=UFluxSave::Gun(Id);
        if(!Audit.Gun(G.Interval,G.Pellets))return TestTrue(ANSI_TO_TCHAR(Audit.Why),false);
    }
    if(!Audit.Verify())return TestTrue(ANSI_TO_TCHAR(Audit.Why),false);
    return TestTrue(TEXT("Every firearm and melee style, reconnect and overlap input"),
                    Audit.Guns==40*UFluxSave::GunCount()&&Audit.Blades==16*EdgeLaw::Count&&Audit.Inputs==8704);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxArsenalDraw,"Flux.Arsenal.Atelier.Draw",AtelierTests::Flags)
bool FFluxArsenalDraw::RunTest(const FString&)
{
    if(!TestTrue(TEXT("Worker topology, component order, single claim and cancellation"),ArsenalDraw::AuditPacket()))return false;
    auto* Save=NewObject<UFluxSave>();
    const int Last=Arsenal::End-1;
    Save->Rolls.SetNum(Arsenal::End);
    Save->Owned={Last,0,Arsenal::Tide,1,Arsenal::First};
    for(int Mask=0;Mask<32;++Mask)
    {
        TArray<int32> Pins;
        for(int I=0;I<Save->Owned.Num();++I)
        {
            const int Id=Save->Owned[I];
            Save->Rolls[Id].Favorite=((Mask>>I)&1)!=0;
            if(Save->Rolls[Id].Favorite)Pins.Add(Id);
        }
        if(Pins.Num()<2)Pins=Save->Owned;
        for(int Current:Save->Owned)for(int Step=-7;Step<=7;++Step)
        {
            Save->Equipped=Current;
            const int At=Pins.IndexOfByKey(Current);
            const int Want=Pins[At<0?0:(At+Step+Pins.Num()*8)%Pins.Num()];
            const int Next=Save->CycleId(Step);
            if(Next!=Want||Save->Equipped!=Current)return TestTrue(TEXT("Prediction does not equip or reorder pins"),false);
            Save->Cycle(Step);
            if(Save->Equipped!=Want)return TestTrue(TEXT("Cycle agrees with prediction"),false);
        }
    }
    Save->Owned.Reset();
    return TestTrue(TEXT("Empty collection leaves current item equipped"),Save->CycleId(1)==Save->Equipped);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAtelierCatalog,"Flux.Arsenal.Atelier.Catalog",AtelierTests::Flags)
bool FFluxAtelierCatalog::RunTest(const FString&)
{
    namespace A=Arsenal;
    auto* Kit=FProofRoom::MakeLoan();
    auto* Gate=NewObject<UFluxSave>();
    if(!TestTrue(TEXT("Inventory, proof loan, filters and reel addresses"),
       Kit&&Kit->ProfileSlot==INDEX_NONE&&Kit->Bench.Loan&&Kit->Owned.Num()==A::End&&Kit->GunCount()==A::End&&
       LootGroupCount()==A::Groups&&GearRehearsal::Models==A::ModelCount&&FluxMastery::Models==A::ModelCount&&
       Heirloom::Models==A::ModelCount&&VaultTrail::Recent==A::Groups))return false;
    TSet<FString> Names,Marks,Notes;
    for(int Id=0;Id<A::End;++Id){
        const auto& G=Kit->Gun(Id);
        Names.Add(FString(G.Name).ToLower());
        Marks.Add(FString(Kit->SignatureName(Id)).ToLower());
        if(!A::Gun(Id))continue;
        const auto& D=A::Rule(Id);
        const int M=G.Model,Row=A::Family(Id),Slot=A::Tune(Id),Socket=Highwater::Socket(M);
        const int Filter=A::Filter+Row;
        Notes.Add(FString(Kit->WeaponBehavior(Id)));
        const int Optic=PrismHardware::Resolve(M);
        if(!TestTrue(TEXT("Receiver, service path, mounts, hand grip and projection"),
           A::ModelFor(Id)==M&&Highwater::Model(Id)==M&&Socket==D.Port&&Highwater::SharedRig(M)&&
           FFluxHandRig::Supports(M)&&Gunplay::Detachable(M)&&ReceiverMotion::Valid(M)&&
           FAfterstormRig::Identify(FString(Enamel::Model(M))+TEXT("_frame"))==M&&
           FAfterstormRig::IsEmitter(M,FAfterstormRig::Tint(M))&&PrismHardware::Find(Optic)&&Optic==Socket+5&&
           FOpticMount::Group(M)==FOpticMount::Group(Socket)&&AuroraBook::Preview(Id,M)==M&&
           GearRehearsal::Valid(M)&&!GearRehearsal::Edge(M)))return false;
        if(!TestTrue(TEXT("Family, house, affinity, quickbar, mastery and signature"),
           A::FirstIn(Row)+Slot==Id&&G.Unlock>=1&&G.Unlock<=1200&&(!Slot||Kit->Gun(Id-1).Unlock<G.Unlock)&&
           Kit->ArtFamily(Id)==D.Art&&int(GunLegacy::Style(M))==D.Legacy&&int(FluxMastery::Line[M])==D.Arm&&
           SummitRules::Family(M)>=0&&QuickRules::Role(M)==A::Quick(M)&&
           FluxArmory::Group(M)==Filter&&FluxArmory::Matches(Kit,Id,Filter)&&
           FluxArmory::Matches(Kit,Id,A::HouseFilter+D.House)&&!FluxArmory::Matches(Kit,Id,A::HouseFilter+(D.House+1)%A::Houses)&&
           Kit->Equip(Id)&&Kit->GunLevel(Id)==3&&Kit->CanTemper(Id)&&Kit->ArtBudget(Id)>0&&
           Kit->SignatureTier(Id)>0&&Kit->DPSFor(Id)>0&&Kit->MagazineFor(Id)>=4&&Kit->ReloadFor(Id)>0&&
           Kit->Learn(45)&&Kit->ArtRank(Id,0)==1))return false;
        for(int Journey=0;Journey<4;++Journey){
            Gate->JourneyId=Journey;Gate->Level=G.Unlock-1;
            if(!TestFalse(TEXT("Closed before the tier"),Gate->CanFind(Id)))return false;
            ++Gate->Level;
            if(!TestTrue(TEXT("Opens at the tier"),Gate->CanFind(Id)))return false;
        }
        for(int K=0;K<BenchRules::Sockets;++K)for(int J=1;J<=BenchRules::Items;++J){
            const int64 Code=BenchRules::Set(0,K,J);
            if(!Kit->Bench.Fit(*Kit,Id,Code)||Kit->Bench.Part(Id,K)!=J||
               !Kit->Bench.Record(*Kit,Id,2,Code)||Kit->Bench.Pattern(Id,2)!=Code)
                return TestTrue(TEXT("Every fitting and saved blueprint legal across all trims"),false);
        }
    }
    return TestTrue(TEXT("Unique inventory, signature, behavior and trained rows"),
        Names.Num()==A::End&&Marks.Num()==A::End&&Notes.Num()==A::End-A::First&&
        Kit->ArtRank(A::First,0)==1&&Kit->ArtRank(A::End-1,0)==1&&Kit->ArtRank(A::First-1,0)==0);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAtelierDrops,"Flux.Arsenal.Atelier.Drops",AtelierTests::Flags)
bool FFluxAtelierDrops::RunTest(const FString&)
{
    namespace A=Arsenal;
    auto* Serial=FindFProperty<FIntProperty>(UFluxSave::StaticClass(),TEXT("LootSerial"));
    if(!TestNotNull(TEXT("Serial remains integral"),Serial))return false;
    auto* P=NewObject<UFluxSave>();P->Level=1200;
    for(int Row=0;Row<A::Models;++Row){
        P->JourneyId=Row%4;
        const int First=A::FirstIn(Row);
        P->Owned.Reset();
        for(int Id=0;Id<A::End;++Id)if(A::Family(Id)!=Row)P->Owned.Add(Id);
        const int Base=P->Owned.Num();
        for(int Elite=0;Elite<2;++Elite){
            for(int Roll=1;Roll<=36&&P->Owned.Num()==Base;++Roll){
                Serial->SetPropertyValue_InContainer(P,0);
                P->CampaignSeed=Roll*877+Row*7+1;
                P->RollLoot(Elite!=0);
            }
            if(!TestTrue(TEXT("Last missing family introduced at first eligible stock draw"),
               P->Owned.Num()==Base+1&&P->Owned.Contains(First)))return false;
            P->Owned.RemoveSingle(First);
        }
        for(int N=0;N<64&&P->Owned.Num()<A::End;++N)P->RollLoot(true);
        if(!TestTrue(TEXT("All eight or nine variants are discoverable"),P->Owned.Num()==A::End))return false;
        for(int N=0;N<A::Variants(Row);++N)if(!P->Owned.Contains(First+N))return false;
    }
    return TestTrue(TEXT("Both modern honors unlock at full collection"),
        Heirloom::Inspect(*P).CanWear(9)&&Heirloom::Inspect(*P).CanWear(12));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAtelierPersistence,"Flux.Arsenal.Atelier.Migration",AtelierTests::Flags)
bool FFluxAtelierPersistence::RunTest(const FString&)
{
    namespace A=Arsenal;
    const auto* Ranks=FindFProperty<FArrayProperty>(UFluxSave::StaticClass(),TEXT("WeaponRanks"));
    if(!TestTrue(TEXT("Byte art slots"),Ranks&&Ranks->Inner->IsA<FByteProperty>()))return false;
    auto Prior=[Ranks](UFluxSave& P,int Size){
        P.Rolls.SetNum(Size);P.GunXP.SetNum(Size);P.Skins.SetNum(Size);
        P.HuntFitted.SetNum(Size);P.WeaponTraining.SetNum(Size);P.PrismKits.SetNum(Size);
        P.Bench.Assembled.SetNum(Size);P.Bench.Drawings.SetNum(Size*BenchRules::Plans);
        Ranks->ContainerPtrToValuePtr<TArray<uint8>>(&P)->SetNum(Size*15);
    };
    constexpr int New=A::End-1;
    constexpr int Boundaries[]={A::First,A::Tide};
    for(int Size:Boundaries)for(int Mode=0;Mode<FluxJourney::Count;++Mode){
        const int Old=Size-1,Mask=Size==A::First?768:3072;
        AtelierTests::FMemory Store;
        Store.Mode=Mode;
        auto* P=FFluxContinuity::Load(Store);
        if(!TestNotNull(TEXT("Fresh in-memory profile"),P))return false;
        P->Level=1200;P->CampaignSeed=8017;
        for(int Id=2;Id<Size;++Id)P->Owned.Add(Id);
        P->PrismMask=255;P->Rolls[Old].Favorite=true;P->GunXP[Old]=28000;
        P->StyleBits|=3;P->Skins[Old]=1;P->FocusGun=Old;P->WornHonor=12;P->QuickEnabled=true;
        P->Bench.Collection.Init(BenchRules::Tiers,BenchRules::Inventory);
        const auto Code=BenchRules::Set(BenchRules::Set(0,BenchRules::Muzzle,1),BenchRules::ThrowLever,3);
        const int Rail=Prism::Pair(Prism::Drift,Prism::Loom);
        if(!TestTrue(TEXT("Equip, train, fit and pin previous final weapon"),
            P->Equip(Old)&&P->Learn(45)&&P->PrismFit(Old,Rail)&&P->Bench.Fit(*P,Old,Code)&&
            P->Bench.Record(*P,Old,2,Code)&&P->QuickAssign(5,Old)))return false;
        P->Presets[2]=FLoadoutRules::Capture(*P,4);
        const auto Original=P->Presets[2];
        Prior(*P,Size);
        P->Owned.Add(Size);P->Owned.Add(New);
        if(!FFluxContinuity::Store(*P,Store))return false;
        auto* Q=FFluxContinuity::Load(Store);
        const auto Check=[this,Size,Mode](const TCHAR* What,bool Good){
            return TestTrue(*FString::Printf(TEXT("Migration guns=%d mode=%d %s"),Size,Mode,What),Good);
        };
        if(!Check(TEXT("Loaded writable bank"),Q&&!Q->ReadOnly()&&Q->JourneyId==Mode))return false;
        bool Complete=true;
        Complete&=Check(TEXT("No unsaved entries"),Q->Owned.Num()==Size&&!Q->Owned.Contains(Size)&&!Q->Owned.Contains(New));
        Complete&=Check(TEXT("Inventory arrays"),Q->GunXP.Num()==A::End&&Q->Rolls.Num()==A::End&&Q->Skins.Num()==A::End);
        Complete&=Check(TEXT("Training and prism"),Q->WeaponTraining.Num()==A::End&&Q->PrismKits.Num()==A::End);
        Complete&=Check(TEXT("Bench and plans"),Q->Bench.Assembled.Num()==A::End&&Q->Bench.Drawings.Num()==A::End*BenchRules::Plans);
        Complete&=Check(TEXT("No inherited upgrades"),!Q->PrismKit(New)&&Q->GunXP.IsValidIndex(New)&&Q->GunXP[New]==0&&!Q->Bench.Get(New)&&!Q->ArtRank(New,0));
        Complete&=Check(TEXT("Weapon skill tree length"),Ranks->ContainerPtrToValuePtr<TArray<uint8>>(Q)->Num()==A::End*15);
        Complete&=Check(TEXT("Retain all earned model and collection seals"),(Q->OriginalAwards&Mask)==Mask);
        Complete&=Check(TEXT("Retain worn seal"),Q->WornHonor==12&&Heirloom::Inspect(*Q).CanWear(9));
        if(!Complete){
            AddInfo(FString::Printf(TEXT("Owned=%d training=%d prism=%d XP=%d awards=%d expected=%d worn=%d"),
                Q->Owned.Num(),Q->WeaponTraining.Num(),Q->PrismKits.Num(),Q->GunXP.Num(),Q->OriginalAwards,Mask,Q->WornHonor));
            return false;
        }
        if(!TestTrue(TEXT("Old art, XP, favorite, optic, drawing and outfit remain exact"),
            Q->Equipped==Old&&Q->FocusGun==Old&&Q->QuickId(5)==Old&&Q->Roll(Old).Favorite&&Q->GunXP[Old]==28000&&
            Q->ArtRank(Old,0)==1&&Q->Skins[Old]==1&&Q->PrismKit(Old)==Rail&&Q->Bench.Pattern(Old,2)==Code&&
            FLoadoutRules::Same(Q->Presets[2],Original)))return false;
        Q->Owned.Add(New);Q->GunXP[New]=28000;
        if(!TestTrue(TEXT("ID above 1023 fits every field"),
            Q->Equip(New)&&Q->Learn(46)&&Q->QuickAssign(4,New)&&Q->Bench.Fit(*Q,New,Code)&&Q->PrismFit(New,Rail)))return false;
        Q->Presets[3]=FLoadoutRules::Capture(*Q,5);
        const auto Modern=Q->Presets[3];
        if(!FFluxContinuity::Store(*Q,Store))return false;
        const auto* R=FFluxContinuity::Load(Store);
        if(!TestTrue(TEXT("Both old and high-ID builds survive repeated migration independently"),
            R&&R->Equipped==New&&R->QuickId(5)==Old&&R->QuickId(4)==New&&R->PrismKit(New)==Rail&&
            R->ArtRank(New,1)==1&&R->ArtRank(Old,0)==1&&R->Bench.Get(New)==Code&&R->WornHonor==12&&
            FLoadoutRules::Same(R->Presets[2],Original)&&FLoadoutRules::Same(R->Presets[3],Modern)))return false;
        AtelierTests::FMemory Other;
        Other.Mode=Mode;
        auto* Sparse=FFluxContinuity::Load(Other);
        Sparse->Owned={0,1,Old,Old,New};Sparse->CampaignSeed=7001;
        Sparse->OriginalAwards=Mask;Sparse->WornHonor=12;
        Prior(*Sparse,Size);
        if(!FFluxContinuity::Store(*Sparse,Other))return false;
        const auto* Low=FFluxContinuity::Load(Other);
        if(!TestTrue(TEXT("Duplicate rows cannot fabricate a legacy completion seal"),
           Low&&Low->Owned.Num()==3&&!Low->WornHonor&&!(Low->OriginalAwards&Mask)))return false;
    }
    return true;
}
#endif
