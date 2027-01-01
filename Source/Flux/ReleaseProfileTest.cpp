#if WITH_DEV_AUTOMATION_TESTS
#include "Continuity.h"
#include "Progress.h"
#include "JourneyRules.h"
#include "AuroraBook.h"
#include "CrewRules.h"
#include "PetBond.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UnrealType.h"

namespace FluxReleaseTest
{
    // Memory only. A restart has to deserialize the same byte stream a
    // regular journey would use, without access to its storage backend.
    struct FBank final : FFluxStorage
    {
        int32 Mode=0, Profile=0, Writes=0;
        TArray<uint8> Slots[2];
        bool Interrupt=false;
        virtual int32 Journey() const override { return Mode; }
        virtual int32 ProfileIndex() const override { return Profile; }
        virtual EFluxRead Read(int32 Index,TArray<uint8>& Out) override
        {
            Out=Slots[Index];
            return Out.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
        }
        virtual bool Write(int32 Index,const TArray<uint8>& In) override
        {
            ++Writes;
            Slots[Index]=In;
            if(Interrupt)Slots[Index].SetNum(In.Num()/2);
            return true;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAllJourneysRestart,"Flux.Release.FiveJourneys",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxAllJourneysRestart::RunTest(const FString&)
{
    using namespace FluxJourney;
    using Store=FFluxContinuity;
    FluxReleaseTest::FBank Banks[Count];
    const int32 Guns[Count]={AuroraBook::First,AuroraBook::Sunspoke,AuroraBook::End-1,100,104};
    const int32 Heroes[Count]={1,Crew::Juno,Crew::Cairn,5,7};
    const int32 Starters[Count]={FieldPet::Nori,FieldPet::Cirrus,FieldPet::Tock,FieldPet::Gasket,FieldPet::Faro};
    const int32 Roots[Count]={FieldPet::Rows,2*FieldPet::Rows,0,FieldPet::Rows,0};
    TArray<int32> Bonds[Count],Training[Count];
    for(int32 I=0; I<Count; ++I)
    {
        auto& Bank=Banks[I];
        Bank.Mode=I;
        auto* P=Store::Load(Bank);
        if(!TestTrue(TEXT("Clean journey initialized"),P && P->JourneyId==I && !P->ReadOnly() &&
            !P->Recovered() && P->GunXP.IsValidIndex(Guns[I]) && P->Rolls.IsValidIndex(Guns[I])))return false;
        // Enroll before assigning the campaign seed, as on first deployment.
        const int32 Pet=Starters[I];
        if(!TestTrue(I==Swarm?TEXT("Fresh Swarm slot enrolls Tock"):TEXT("Fresh slot enrolls its journey's starter"),
            P->PetSlot==FieldPet::Alone && FieldPet::Enroll(*P) && P->PetSlot==Pet))return false;
        P->CampaignSeed=80001+I;
        P->Wave=I==Expedition?5:31+I;
        P->Level=1100;
        P->Hero=Heroes[I];
        P->HeroRanks[P->Hero*Crew::Nodes]=1;
        // Earn bond two through normal credits and learn a root and its child.
        // Each bank has different XP, including the resting pets' share.
        for(int32 Kill=0; Kill<6+I; ++Kill)FieldPet::Credit(*P,false);
        const int32 Bond=FieldPet::Level(FieldPet::XP(*P,Pet));
        if(!TestTrue(TEXT("Starter earns a second training point"),Bond==2 && P->PetTrees.IsValidIndex(Pet-1)))return false;
        const int32 Root=Roots[I];
        P->PetTrees[Pet-1]=FieldPet::Upgrade(FieldPet::Upgrade(0,Bond,Root),Bond,Root+1);
        if(!TestTrue(TEXT("Starter learns both skills"),FieldPet::Rank(FieldPet::Code(*P,Pet),Root)==1 &&
            FieldPet::Rank(FieldPet::Code(*P,Pet),Root+1)==1))return false;
        Bonds[I]=P->PetXP;
        Training[I]=P->PetTrees;
        if(I==Expedition)
        {
            if(!TestEqual(TEXT("First dungeon gun"),P->DungeonPay(0,1,false),Guns[I]))return false;
        }
        else
        {
            TestEqual(TEXT("Expedition claim cannot cross modes"),P->DungeonPay(0,1,true),INDEX_NONE);
            P->Owned.AddUnique(Guns[I]);
        }
        if(I==Swarm)P->SwarmBest=P->SwarmPaidWave=P->Wave-1;
        if(I==Lifeline){P->LifelineFreight=62;P->LifelineLosses=3;}
        if(I==Outlands)
        {
            P->OutlandsSite=49;P->OutlandsCycle=3;
            P->OutlandsTaken=(1LL<<49)|1;
            // Two partial deliveries. The unconnected suffix, invalid bit and
            // an entirely different route with no safe origin must be dropped.
            P->OutlandsLines=(3LL<<48)|7LL|(1LL<<4)|(1LL<<58)|(1LL<<10);
            P->OutlandsRivals=(1LL<<49)|(1LL<<42); // Site 42 is known but not restored.
            P->OutlandsSeen=(1LL<<42)|P->OutlandsTaken;
            P->OutlandsSalvage=1LL<<47;
            P->OutlandsJobs.Init(1,50); P->OutlandsJobs[49]=7;
            P->OutlandsReach=1;P->OutlandsOtherSite=4;P->OutlandsOtherCycle=5;
            P->OutlandsOtherTaken=(1LL<<12)|1;P->OutlandsOtherSeen=1LL<<29;
            P->OutlandsOtherLines=1;P->OutlandsOtherRivals=(1LL<<12)|4;
            P->OutlandsOtherSalvage=(1LL<<19)|1;P->OutlandsOtherJobs.Init(0,50);
            P->OutlandsOtherJobs[12]=7;P->OutlandsOtherJobs[4]=3;
            P->DockPath=2;P->DockXP={20,650,4130};
        }
        P->Equipped=Guns[I];
        P->GunXP[Guns[I]]=15000+I;
        P->Rolls[Guns[I]].Favorite=true;
        if(!TestTrue(TEXT("Write first revision"),Store::Store(*P,Bank) && P->SaveRevision()==1))return false;
        Bank.Interrupt=true;
        P->XP=17;
        P->LifelineFreight=0;P->LifelineLosses=0;
        P->OutlandsLines=P->OutlandsRivals=P->OutlandsTaken=P->OutlandsSeen=P->OutlandsSalvage=0;
        P->OutlandsJobs.Reset();
        P->OutlandsOtherJobs.Reset();P->DockPath=0;P->DockXP.Reset();
        P->OutlandsReach=P->OutlandsOtherSite=P->OutlandsOtherCycle=0;
        P->OutlandsOtherTaken=P->OutlandsOtherSeen=P->OutlandsOtherRivals=P->OutlandsOtherSalvage=P->OutlandsOtherLines=0;
        P->PetSlot=FieldPet::Alone;
        P->PetTrees[Pet-1]=0;
        TestFalse(TEXT("Incomplete second revision refused"),Store::Store(*P,Bank));
        Bank.Interrupt=false;
    }
    for(int32 I=Count-1; I>=0; --I)
    {
        auto& Bank=Banks[I];
        auto* R=Store::Load(Bank);
        int32 Other=(I+1)%Count;
        if(!TestTrue(TEXT("Restart restores only the correct journey"),R && R->Recovered() &&
            !R->ReadOnly() && R->SaveRevision()==1 && R->JourneyId==I && R->CampaignSeed==80001+I &&
            R->XP!=17 && R->Equipped==Guns[I] && !R->Owned.Contains(Guns[Other]) &&
            R->GunXP[Guns[I]]==15000+I && R->Roll(Guns[I]).Favorite &&
            R->Hero==Heroes[I] && R->HeroRanks[R->Hero*Crew::Nodes]==1 && R->SwarmBest==(I==Swarm?32:0)))return false;
        if(!TestTrue(TEXT("Interrupted dismissal and refund preserve the trained starter on recovery"),
            R->PetSlot==Starters[I] && R->PetXP==Bonds[I] && R->PetTrees==Training[I] && !FieldPet::Enroll(*R)))return false;
        if(!TestTrue(TEXT("Cargo, losses and both shores survive an interrupted write in the correct journey"),
            R->LifelineFreight==(I==Lifeline?62:0) && R->LifelineLosses==(I==Lifeline?3:0) &&
            R->OutlandsTaken==(I==Outlands?((1LL<<49)|1):0) &&
            R->OutlandsRivals==(I==Outlands?1LL<<49:0) &&
            R->OutlandsLines==(I==Outlands?((3LL<<48)|7LL):0) &&
            R->OutlandsSeen==(I==Outlands?((1LL<<42)|R->OutlandsTaken):0) &&
            R->OutlandsSalvage==(I==Outlands?(1LL<<47):0) &&
            R->OutlandsSite==(I==Outlands?49:12) && R->OutlandsCycle==(I==Outlands?3:0) &&
            (I==Outlands?(R->OutlandsJobs.Num()==50 && R->OutlandsJobs[49]==7):R->OutlandsJobs.IsEmpty())))return false;
        if(!TestTrue(TEXT("Interruption preserves both atlases and independent Dockcraft experience"),
            I==Outlands?(R->OutlandsReach==1&&R->OutlandsOtherSite==4&&R->OutlandsOtherCycle==5&&
                R->OutlandsOtherTaken==((1LL<<12)|1)&&R->OutlandsOtherSeen==((1LL<<29)|R->OutlandsOtherTaken)&&
                R->OutlandsOtherLines==1&&R->OutlandsOtherRivals==(1LL<<12)&&R->OutlandsOtherSalvage==((1LL<<19)|1)&&
                R->OutlandsOtherJobs.Num()==50&&R->OutlandsOtherJobs[12]==7&&R->OutlandsOtherJobs[4]==3&&
                R->DockPath==2&&R->DockXP==TArray<int32>({20,650,4130})):
                (R->OutlandsReach==0&&R->OutlandsOtherSite==12&&!R->OutlandsOtherTaken&&R->DockXP.IsEmpty())))return false;
        TestFalse(TEXT("Restore cannot write to another journey"),Store::Store(*R,Banks[Other]));
        if(I==Expedition)
        {
            TestEqual(TEXT("Recovered receipt cannot pay twice"),R->DungeonPay(0,1,true),INDEX_NONE);
            TestEqual(TEXT("Repeat victory advances the same weapon"),R->DungeonPay(0,2,true),Guns[I]);
        }
        R->XP=24+I;
        if(!TestTrue(TEXT("Repair resumed profile"),Store::Store(*R,Bank) && Bank.Writes==3))return false;
        auto* Final=Store::Load(Bank);
        if(!TestTrue(TEXT("Reopen both revisions without recovery"),Final && !Final->ReadOnly() &&
            !Final->Recovered() && Final->SaveRevision()==2 && Final->XP==24+I && Final->Equipped==Guns[I] &&
            Final->Roll(Guns[I]).Favorite && (I!=Expedition || Final->DungeonStage(0)==2)))return false;
        if(!TestTrue(TEXT("Clean restart keeps the operator and trained pet in the same journey"),
            Final->Hero==Heroes[I] && Final->PetSlot==Starters[I] && Final->PetXP==Bonds[I] &&
            Final->PetTrees==Training[I] && !FieldPet::Enroll(*Final)))return false;
        FluxReleaseTest::FBank Wrong;
        Wrong.Mode=Other;
        Wrong.Slots[0]=Bank.Slots[0];
        auto* Blocked=Store::Load(Wrong);
        if(!TestTrue(TEXT("Even a copied file from another journey remains untouched"),
            Blocked && Blocked->ReadOnly() && !Store::Store(*Blocked,Wrong) && !Wrong.Writes))return false;
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxLoadoutPreservation,"Flux.Release.LoadoutPreservation",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxLoadoutPreservation::RunTest(const FString&)
{
    using namespace FluxJourney;
    using Store=FFluxContinuity;
    using FluxReleaseTest::FBank;
    FString Fixture;
    const bool Sample=FParse::Value(FCommandLine::Get(),TEXT("FluxProfileSample="),Fixture);
    if(Sample){
        FGuid Id;
        if(!FGuid::ParseExact(Fixture,EGuidFormats::Digits,Id)||!FParse::Param(FCommandLine::Get(),TEXT("FluxAutomation"))){
            AddError(TEXT("Expected an isolated study identifier"));return false;
        }
        Fixture=FPaths::ProjectDir()/TEXT("Saved/ProfileChecks")/Id.ToString(EGuidFormats::Digits);
    }
    const bool Highwater=Sample&&FParse::Param(FCommandLine::Get(),TEXT("FluxHighwaterCheck"));
    int32 Cases=0,Files=0,Properties=0,RecoveredFiles=0,FullArmories=0,SeenSchools=0,SeenPets=0;
    for(int32 Mode=0;Mode<Count;++Mode)for(int32 Profile=0;Profile<ProfilesPerMode;++Profile){
        FBank Bank;
        Bank.Mode=Mode;Bank.Profile=Profile;
        if(Sample){
            // Read only opt-in, disposable snapshots. The entire save/retry
            // cycle below goes through FBank and cannot write to a file.
            bool Present=false;
            for(int32 K=0;K<2;++K){
                const auto Src=Fixture/FString::Printf(TEXT("Copy-%d-%d-%d.bin"),Mode,Profile,K);
                if(!FPaths::FileExists(Src))continue;
                if(!TestTrue(TEXT("Bounded sample"),IFileManager::Get().FileSize(*Src)<=8*1024*1024&&
                    FFileHelper::LoadFileToArray(Bank.Slots[K],*Src)&&Bank.Slots[K].Num()>0))return false;
                ++Files;Present=true;
            }
            if(!Present)continue;
        }else{
            const int32 I=Mode*ProfilesPerMode+Profile;
            auto* P=Store::Load(Bank);
            if(!TestTrue(TEXT("Fresh memory bank"),P&&!P->ReadOnly()&&P->Owned.Num()>=2))return false;
            P->Level=120+I;P->CampaignSeed=28001+I;P->Kills=108+I;P->Hero=I%Crew::Count;
            P->HeroRanks[P->Hero*Crew::Nodes]=1;
            P->Equipped=P->Owned[I%2];P->GunXP[P->Equipped]=850+I;P->Rolls[P->Equipped].Favorite=true;
            FieldPet::Enroll(*P);
            for(int K=0;K<8;++K)FieldPet::Credit(*P,false);
            const int32 Role=I%FluxClasses::Count;
            P->Vocation.Gain(Role,300+I);
            if(!TestTrue(TEXT("Starting skill and first revision"),P->Vocation.Set(P->Spec,P->Level,Role,1)&&
                         Store::Store(*P,Bank)))return false;
            P->XP=I+1;
            if(!TestTrue(TEXT("Second revision"),Store::Store(*P,Bank)))return false;
            Files+=2;
        }
        UFluxSave* Before=Store::Load(Bank);
        if(!TestTrue(TEXT("Open a writable save in its own slot"),Before&&!Before->ReadOnly()&&
            Before->SaveRevision()>0&&Before->JourneyId==Mode&&Before->ProfileSlot==Profile))return false;
        const auto Version=Before->SaveRevision();
        // A character on revision 1 has no older checkpoint. If the same
        // character has made a second save, a missing companion is recovery.
        const bool Single=Bank.Slots[0].IsEmpty()||Bank.Slots[1].IsEmpty();
        if(!TestTrue(TEXT("Only a missing checkpoint after the first save prompts recovery"),
                Before->Recovered()==(Sample&&Single&&Version>1)))return false;
        RecoveredFiles+=int32(Before->Recovered());
        auto* Raw=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bank.Slots[Version&1]));
        if(!TestTrue(TEXT("Keep the character and its progress during upgrade"),Raw&&Raw->SaveRevision()==Version&&
            Raw->CampaignSeed==Before->CampaignSeed&&Raw->Hero==Before->Hero&&Raw->Level==Before->Level&&
            Raw->XP==Before->XP&&Raw->Kills==Before->Kills&&Raw->Wave==Before->Wave&&
            Raw->BossKills==Before->BossKills&&Raw->SwarmBest==Before->SwarmBest&&
            Raw->Equipped==Before->Equipped&&Raw->PetSlot==Before->PetSlot))return false;
        if(Highwater){
            const int32 I=Mode*ProfilesPerMode+Profile;
            const int32 Id=95-I,School=I%8,Pet=1+I%10;
            if(!TestTrue(TEXT("Select newest available Highwater checkpoint"),
                 Version==(Bank.Slots[0].IsEmpty()?1:2)&&Mode<3&&Before->CampaignSeed==28001+I&&
                 Before->Hero==47-I&&Before->Equipped==1119-I&&Before->PetSlot==Pet))return false;
            const auto SamePrefix=[](const auto& Old,const auto& New){
                if(Old.Num()>New.Num())return false;
                for(int32 N=0;N<Old.Num();++N)if(Old[N]!=New[N])return false;
                return true;
            };
            if(!TestTrue(TEXT("Preserve trained class, operator, spell XP and partner bonds"),
                Before->Calling()==Id&&Before->CallingBuild()==Raw->CallingBuild()&&Before->CallingBuild()!=0&&
                Raw->Vocation.XP(Id)>0&&Raw->SpellCareerXP(School)>0&&
                SamePrefix(Raw->Vocation.Training,Before->Vocation.Training)&&
                SamePrefix(Raw->Vocation.Experience,Before->Vocation.Experience)&&
                SamePrefix(Raw->Vocation.Focus,Before->Vocation.Focus)&&
                SamePrefix(Raw->HeroRanks,Before->HeroRanks)&&SamePrefix(Raw->PetTrees,Before->PetTrees)&&
                SamePrefix(Raw->PetMedals,Before->PetMedals)))return false;
            for(int32 S=0;S<UFluxSave::SchoolCount;++S){
                if(!TestTrue(TEXT("Keep each school XP"),Raw->SpellCareerXP(S)==Before->SpellCareerXP(S)))return false;
            }
            if(!TestTrue(TEXT("Preserve equipped blade and owned melee gear"),
                Before->Edges.Equipped==287-I&&Raw->Edges.Stock.Num()==288&&
                SamePrefix(Raw->Edges.Stock,Before->Edges.Stock)&&SamePrefix(Raw->Edges.XP,Before->Edges.XP)&&
                SamePrefix(Raw->Edges.Tune,Before->Edges.Tune)))return false;
            if(!TestTrue(TEXT("Keep armor, dyes, worn slots, XP and armor skill choices"),
                Raw->Attire.Stock.Num()==256&&Raw->Attire.Worn==Before->Attire.Worn&&
                SamePrefix(Raw->Attire.Stock,Before->Attire.Stock)&&SamePrefix(Raw->Attire.Dye,Before->Attire.Dye)&&
                SamePrefix(Raw->Attire.Earned,Before->Attire.Earned)&&SamePrefix(Raw->Attire.Skills,Before->Attire.Skills)))return false;
            if(Profile==9){
                if(!TestTrue(TEXT("All Highwater firearms carried forward"),Raw->Owned.Num()==1120&&
                    Before->Owned.Num()>=1120))return false;
                ++FullArmories;
            }
            SeenSchools|=1<<School;SeenPets|=1<<(Pet-1);
        }
        for(int32 Id:Raw->Owned){
            if(!TestTrue(TEXT("Keep owned gun and its XP"),Before->Owned.Contains(Id)&&Before->GunXP.IsValidIndex(Id)&&
                (!Raw->GunXP.IsValidIndex(Id)||Before->GunXP[Id]==Raw->GunXP[Id])&&
                (!Raw->Rolls.IsValidIndex(Id)||!Raw->Rolls[Id].Favorite||Before->Rolls[Id].Favorite)))return false;
        }
        for(int32 I=0;I<Raw->PetXP.Num();++I){
            if(!TestTrue(TEXT("Keep partner XP"),Before->PetXP.IsValidIndex(I)&&Before->PetXP[I]==Raw->PetXP[I]))return false;
        }
        if(!TestTrue(TEXT("Advance one revision in RAM"),Store::Store(*Before,Bank)&&Before->SaveRevision()==Version+1))return false;
        auto* Restart=Store::Load(Bank);
        if(!TestTrue(TEXT("Read the new revision"),Restart&&!Restart->ReadOnly()&&!Restart->Recovered()&&
                    Restart->SaveRevision()==Version+1))return false;
        for(TFieldIterator<FProperty> It(UFluxSave::StaticClass());It;++It){
            if(!It->HasAnyPropertyFlags(CPF_SaveGame))continue;
            ++Properties;
            if(!It->Identical_InContainer(Before,Restart)){
                AddError(FString::Printf(TEXT("Restart changed saved property %s"),*It->GetName()));return false;
            }
        }
        FBank Other;Other.Mode=Mode;Other.Profile=(Profile+1)%ProfilesPerMode;
        for(int32 K=0;K<2;++K)Other.Slots[K]=Bank.Slots[K];
        auto* Wrong=Store::Load(Other);
        if(!TestTrue(TEXT("Refuse a different slot"),Wrong&&Wrong->ReadOnly()&&!Store::Store(*Wrong,Other)&&!Other.Writes))return false;
        Bank.Interrupt=true;
        if(!TestFalse(TEXT("Reject a partial write after upgrade"),Store::Store(*Restart,Bank)))return false;
        auto* Backup=Store::Load(Bank);
        if(!TestTrue(TEXT("Recover the upgraded revision"),Backup&&Backup->Recovered()&&!Backup->ReadOnly()&&
            Backup->SaveRevision()==Version+1&&Backup->Hero==Restart->Hero&&Backup->Owned==Restart->Owned&&
            Backup->GunXP==Restart->GunXP&&Backup->CallingBuild()==Restart->CallingBuild()&&Backup->Wave==Restart->Wave))return false;
        ++Cases;
    }
    if(!TestTrue(TEXT("Complete checkpoints"),Cases>0&&(Sample||Cases==Count*ProfilesPerMode)&&Properties>100*Cases))return false;
    if(Highwater){
        if(!TestTrue(TEXT("Every Highwater slot and build"),
            Cases==30&&FullArmories==3&&SeenSchools==255&&SeenPets==1023))return false;
        UE_LOG(LogTemp,Display,TEXT("HighwaterCarry PASS profiles=%d completeArmories=%d schools=8 pets=10 recoveries=%d"),
               Cases,FullArmories,RecoveredFiles);
    }
    UE_LOG(LogTemp,Display,TEXT("LoadoutPreservation PASS sample=%d profiles=%d checkpoints=%d properties=%d"),
           Sample?1:0,Cases,Files,Properties);
    return true;
}
#endif
