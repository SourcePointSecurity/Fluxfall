#include "Attire.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Progress.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBreakshoreArmorBook,"Flux.Breakshore.ArmorBook",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBreakshoreArmorBook::RunTest(const FString&)
{
    namespace A=FluxAttire;
    bool Seen[A::Count]{};
    for(int Family=0;Family<A::Cuts;++Family)for(int Part=0;Part<16;++Part){
        const int Id=A::Member(Family,Part);
        if(!A::Valid(Id)||Seen[Id]||A::Set(Id)!=Family||!A::Fits(Part,Id)||A::OtherBand(Id)!=(Part==15))
            return TestTrue(TEXT("Every body piece and both rings occur exactly once"),false);
        Seen[Id]=true;
        // Literal releases 1 and 2 encodings keep this independent of the new lookup tables.
        const int Worn=Id<128?Id+1:Id<256?129+(Id<240?Id%8:Id-240):145+(Id<312?Id%4:Id-312);
        const int Word=(1+Id%128)|(8<<8)|(15<<12)|((Id/128)<<18);
        if(A::Wear(Id)!=Worn||A::ReadWear(Part,Worn)!=Id||A::Pack(Id,8,15)!=Word||
           A::Unpack(Word)!=Id||A::DyeOf(Word)!=8||A::Tree(Word)!=15||!A::Shape(Part,Word)||
           A::Shape(Part,Word|(1<<20)))
            return TestTrue(TEXT("Byte and preset preserve item, finish and ranks"),false);
    }
    for(int Slot=0;Slot<A::Places;++Slot){
        const int Step=A::PerPage(Slot);
        int Pos=0;
        for(int Pass=0;Pass<3;++Pass){
            if(Pos!=Pass*Step||A::PageSize(Slot,Pos)!=(Pass==2?Step/2:Step))
                return TestTrue(TEXT("Third page exposes only owned socket designs"),false);
            Pos=A::NextPage(Slot,Pos);
        }
        if(Pos!=0||A::NextPage(Slot,-1)!=-1||A::NextPage(Slot,A::Options(Slot))!=-1)
            return TestTrue(TEXT("Page turn wraps and rejects invalid selections"),false);
    }
    for(unsigned Draw=0;Draw<2048u;++Draw){
        const int Step=A::Stride(Draw<<21);
        int Pos=0;
        for(int Visit=1;Visit<=A::Count;++Visit){
            Pos=(Pos+Step)%A::Count;
            if((Pos==0)!=(Visit==A::Count))return TestTrue(TEXT("Boss search traverses the full 320-item bag"),false);
        }
    }
    FFluxAttire Bag;
    Bag.Range();
    for(int Kill=1;Kill<=A::Count;++Kill){
        const int Missing=A::Count-Kill;
        Bag.Stock[Missing]=0;
        const auto Drop=Bag.Award(731,Kill,60,true);
        if(!Drop.First||Drop.Id!=Missing||Drop.Tier<4||Bag.Count()!=A::Count)
            return TestTrue(TEXT("Boss can still find the last missing design"),false);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBreakshoreArmorSave,"Flux.Breakshore.ArmorSave",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBreakshoreArmorSave::RunTest(const FString&)
{
    namespace A=FluxAttire;
    for(const int Extent:{128,256,320}){
        auto* Profile=NewObject<UFluxSave>();
        Profile->CampaignSeed=408;Profile->Level=60;Profile->Kills=109;
        Profile->RepairArmor();
        auto& Gear=Profile->Attire;
        Gear.Range();
        Gear.Mantle=2;Gear.MantleMove=3;
        const int Family=Extent==128?7:Extent==256?15:19;
        for(int Slot=0;Slot<A::Places;++Slot){
            const int Id=Slot<A::Body?A::Item(Slot,Family):
                (Extent==320&&Slot==14?119:Extent==320&&Slot==15?255:Extent-A::Places+Slot);
            if(!Gear.Set(Slot,Id,Slot%9,15))return TestTrue(TEXT("Populate a full suit"),false);
        }
        const auto Preset=FLoadoutRules::Capture(*Profile,0);
        if(!FLoadoutRules::Valid(Preset)||Preset.Outfit.Num()!=24||A::Unpack(Preset.Outfit[23])!=Extent-1)
            return TestTrue(TEXT("Preset includes the last ring"),false);
        auto Invalid=Preset;
        Invalid.Outfit[14]=Preset.Outfit[23];
        if(FLoadoutRules::Valid(Invalid))return TestTrue(TEXT("Reject repeated ring including index 39"),false);
        // Recreate the original serialized array lengths before the memory-only save.
        Gear.Stock.SetNum(Extent);Gear.Dye.SetNum(Extent);Gear.Skills.SetNum(Extent);Gear.Earned.SetNum(Extent);
        TArray<uint8> Bytes;
        if(!UGameplayStatics::SaveGameToMemory(Profile,Bytes))return false;
        auto* Reopened=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        if(!Reopened)return false;
        Reopened->RepairArmor();
        auto& Restored=Reopened->Attire;
        if(!Restored.Ready()||Restored.Count()!=Extent||Restored.Worn!=Gear.Worn||Restored.Paid!=Gear.Paid||
           Restored.Mantle!=Gear.Mantle||Restored.MantleMove!=Gear.MantleMove||Restored.Current.Worn!=24)
            return TestTrue(TEXT("Repair preserves equipment, mantle and reward cursor"),false);
        for(int Id=0;Id<A::Count;++Id){
            if(Restored.Tier(Id)!=Gear.Tier(Id)||Restored.Paint(Id)!=Gear.Paint(Id)||
               Restored.Code(Id)!=Gear.Code(Id)||Restored.Experience(Id)!=Gear.Experience(Id))
                return TestTrue(TEXT("Prior ownership is exact and new rows start empty"),false);
        }
        FString Reason;
        if(!Restored.Set(23,-1,0,0)||!FLoadoutRules::Commit(*Reopened,Preset,Reason)||
           !FLoadoutRules::Same(Preset,FLoadoutRules::Capture(*Reopened,0))||Restored.At(23)!=Extent-1)
            return TestTrue(TEXT("Restoring a saved outfit recovers the same ring, dye and tree"),false);
    }
    return true;
}
#endif
