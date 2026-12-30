#include "ConvoyGiants.h"
#include "WakeEngines.h"
#include "Field.h"

// All five appointments settle on the same one-shot sector receipt. Training
// is measured after clamping so a maxed item never reports imaginary XP.
namespace ConvoyGiants
{
FSettlement Settle(UFluxSave& P,FVisit& V,bool Cleared,bool Rewardable)
{
    FSettlement Result;
    if(LastWatch(V.Kind)&&Watch(uint32(P.CampaignSeed),V.Mode,V.Sector)!=V.Kind)return Result;
    if(!V.Claim(P.Wave,P.JourneyId,Cleared,Rewardable))return Result;
    const bool Marshal=V.Kind==EKind::Marshal;
    if(V.Kind==EKind::Ferry||V.Kind==EKind::Heron||(Marshal&&V.Lane==Driftbound::Collection)){
        auto& Spares=P.Bench.Spares;
        V.Metal=FMath::Clamp(BenchRules::MaxParts-Spares,0,V.Grant());
        Spares+=V.Metal;
    }else{
        const int Before=P.Alloy;
        P.GrantAlloy(V.Grant());V.Metal=P.Alloy-Before;
    }
    if(V.Kind==EKind::Chainwright){
        const int Item=P.Edges.Worn(),Family=EdgeLaw::Family(Item);
        const int Old=P.Edges.Marks(Family);
        Result.BladePoint=P.Edges.Gain(Item,V.Study());
        V.XP=P.Edges.Marks(Family)-Old;
    }else if(V.Kind==EKind::Heron&&FieldPet::Valid(P.PetSlot)){
        FieldPet::Repair(P);
        auto& Bond=P.PetXP[P.PetSlot-1];
        const int Old=Bond;
        Bond=FieldPet::Award(Bond,V.Study());
        V.XP=Bond-Old;
        if(FieldPet::Level(Bond)>FieldPet::Level(Old))Result.PetLevel=FieldPet::Level(Bond);
    }else if(V.Kind==EKind::Ferry||(Marshal&&V.Lane==Driftbound::Temper)){
        const int Id=Marshal?V.SignedGun:P.Equipped;
        if(P.GunXP.IsValidIndex(Id)&&P.Owned.Contains(Id)){
            TGuardValue<int32> Subject(P.Equipped,Id);
            const int Before=P.GunXP[Id];
            P.AwardMastery(V.Study());V.XP=P.GunXP[Id]-Before;
        }
    }else{
        V.SpellStudy=true;
        const int First=P.SpellSlot(0),Second=P.SpellSlot(1);
        auto Teach=[&](int Id){
            auto Total=[&](){
                const int64 MK=P.SpellMK(Id);
                return MK>0?10*(MK-1)*(MK+2)+P.SpellProgress(Id):int64(0);
            };
            const int64 Old=Total();
            P.AwardSpellXP(Id,V.Study());return int(Total()-Old);
        };
        V.XP=Teach(First);
        if(Second!=First)V.OtherXP=Teach(Second);
    }
    return Result;
}
}
FString WakeEngines::Receipt(const ConvoyGiants::FVisit& V)
{
    const auto* Plus=V.Improved()?TEXT("  + BONUS"):TEXT("");
    if(V.Kind==ConvoyGiants::EKind::Chainwright)
        return FString::Printf(TEXT("CHAINWRIGHT%s   /   +%d Alloy   +%d melee XP"),Plus,V.Metal,V.XP);
    if(V.SpellStudy)
        return FString::Printf(TEXT("HERON%s   /   +%d springs   +%d total spell XP"),Plus,V.Metal,V.XP+V.OtherXP);
    return FString::Printf(TEXT("HERON%s   /   +%d springs   +%d pet bond"),Plus,V.Metal,V.XP);
}


#if WITH_DEV_AUTOMATION_TESTS
#include "Continuity.h"
#include "Misc/AutomationTest.h"
namespace ConvoyGiants::ContractTest
{
struct FMemory final:FFluxStorage
{
    TArray<uint8> Buffer[2];
    int Mode=1;
    int32 Journey()const override{return Mode;}
    EFluxRead Read(int32 I,TArray<uint8>& Bytes)override
    {
        if(I<0||I>1)return EFluxRead::Unreadable;
        Bytes=Buffer[I];
        return Bytes.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
    }
    bool Write(int32 I,const TArray<uint8>& Bytes)override
    {
        if(I<0||I>1)return false;
        Buffer[I]=Bytes;return !Bytes.IsEmpty();
    }
};
int64 Spell(const UFluxSave& P,int Slot)
{
    const int Id=P.SpellSlot(Slot);
    const int64 Rank=P.SpellMK(Id);
    return Rank>0?10*(Rank-1)*(Rank+2)+P.SpellProgress(Id):0;
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWatchLedger,"Flux.Arena.WakeLedger",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxWatchLedger::RunTest(const FString&)
{
    using namespace ConvoyGiants;
    int Reopens=0;
    for(int Route=1;Route<=2;++Route)for(unsigned Seed:{756u,757u}){
        for(int BothCounters:{0,1})for(int Slot=0;Slot<=FieldPet::Count;++Slot){
            ContractTest::FMemory Data;Data.Mode=Route;
            auto* P=FFluxContinuity::Load(Data);
            if(!P||P->ReadOnly())return TestTrue(TEXT("Memory profile"),false);
            P->Wave=18;P->CampaignSeed=Seed;P->Level=78;P->PetSlot=Slot;
            FieldPet::Repair(*P);P->Edges.Repair();
            const int Family=Slot%EdgeLaw::Families;
            if(!P->Edges.Equip(Family*EdgeLaw::Variants))return TestTrue(TEXT("Starting blade"),false);
            if(Route==1&&!Driftbound::Book(*P,Driftbound::Temper,P->Equipped))
                return TestTrue(TEXT("Signing Expedition"),false);
            if(Slot)P->PetXP[Slot-1]=FieldPet::Threshold(2)-2;
            const auto Kind=Watch(Seed,Route,18);
            const bool Crane=Kind==EKind::Chainwright;
            const int OldMetal=Crane?P->Alloy:P->Bench.Spares;
            const auto BeforePet=P->PetXP;
            const int OldBlade=P->Edges.Marks(Family);
            const auto BeforeSpell=ContractTest::Spell(*P,0);
            FVisit V;
            V.Kind=Kind;V.Mode=Route;V.Sector=18;V.Mask=BothCounters?3:1;
            auto Metal=[&](){return Crane?P->Alloy:P->Bench.Spares;};
            Settle(*P,V,true,true);
            V.Down=true;Settle(*P,V,false,true);
            auto Trial=V;
            Settle(*P,Trial,true,false);Settle(*P,Trial,true,true);
            if(!Trial.Settled||V.Settled||Metal()!=OldMetal||P->PetXP!=BeforePet||
               P->Edges.Marks(Family)!=OldBlade||ContractTest::Spell(*P,0)!=BeforeSpell)
                return TestTrue(TEXT("No payment on a partial fight or replay"),false);
            auto Wrong=V;
            Wrong.Kind=Crane?EKind::Heron:EKind::Chainwright;
            Settle(*P,Wrong,true,true);
            if(Wrong.Settled||Metal()!=OldMetal)return TestTrue(TEXT("Seed check"),false);
            const auto Gift=Settle(*P,V,true,true);
            Settle(*P,V,true,true);
            if(!V.Settled||V.Metal!=V.Grant()||Metal()!=OldMetal+V.Metal||V.XP!=V.Study()||
               Receipt(V).IsEmpty())return TestTrue(TEXT("Award once"),false);
            const auto Blade=P->Edges.Marks(Family);
            const auto Pet=P->PetXP;
            const auto Spell=ContractTest::Spell(*P,0);
            if(Crane){
                if(!Gift.BladePoint||Blade!=OldBlade+V.XP||Pet!=BeforePet||Spell!=BeforeSpell)
                    return TestTrue(TEXT("Crane trains only the worn blade"),false);
            }else if(Slot){
                if(Gift.PetLevel!=2||Blade!=OldBlade||Spell!=BeforeSpell)
                    return TestTrue(TEXT("Pet level feedback"),false);
                for(int I=0;I<Pet.Num();++I)if(Pet[I]!=BeforePet[I]+(I==Slot-1?V.XP:0))
                    return TestTrue(TEXT("Pet identity"),false);
            }else if(!V.SpellStudy||Pet!=BeforePet||Blade!=OldBlade||Spell!=BeforeSpell+V.XP){
                return TestTrue(TEXT("Alone studies the equipped spells"),false);
            }
            const int Paid=Metal();
            if(!FFluxContinuity::Store(*P,Data))return TestTrue(TEXT("Memory store"),false);
            P=FFluxContinuity::Load(Data);
            if(!P||P->ReadOnly()||Metal()!=Paid||P->PetXP!=Pet||P->Edges.Marks(Family)!=Blade||
               ContractTest::Spell(*P,0)!=Spell)return TestTrue(TEXT("Memory restore"),false);
            ++Reopens;
        }
    }
    return TestEqual(TEXT("All paid states restored"),Reopens,8*(FieldPet::Count+1));
}
#endif

