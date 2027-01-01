#include "Continuity.h"
#include "ContinuityRules.h"
#include "JourneyRules.h"
#include "Progress.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"
#include "Misc/Guid.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "UObject/ObjectVersion.h"

namespace FluxProgress { const TCHAR* Slot(int64 Revision); }

namespace FluxCheck
{
    struct FLocal final : FFluxStorage
    {
        int32 Mode=0,Profile=0;
        int32 Journey()const override{return Mode;}
        int32 ProfileIndex()const override{return Profile;}
        FString NameFor(int32 Index)const
        {
            if(Profile!=0)
            {
                const TCHAR* Prefix=Mode==FluxJourney::Expedition?TEXT("Flux_Expedition"):
                    Mode==FluxJourney::Swarm?TEXT("Flux_Swarm"):
                    Mode==FluxJourney::Lifeline?TEXT("Flux_Lifeline"):
                    Mode==FluxJourney::Outlands?TEXT("Flux_Outlands"):TEXT("Flux");
                return FString::Printf(TEXT("%s_%02d_%s"),Prefix,Profile+1,(Index&1)?TEXT("A"):TEXT("B"));
            }
            if(Mode==FluxJourney::Expedition)return (Index&1)?TEXT("Flux_Expedition_A"):TEXT("Flux_Expedition_B");
            if(Mode==FluxJourney::Swarm)return (Index&1)?TEXT("Flux_Swarm_A"):TEXT("Flux_Swarm_B");
            if(Mode==FluxJourney::Lifeline)return (Index&1)?TEXT("Flux_Lifeline_A"):TEXT("Flux_Lifeline_B");
            if(Mode==FluxJourney::Outlands)return (Index&1)?TEXT("Flux_Outlands_A"):TEXT("Flux_Outlands_B");
            return FluxProgress::Slot(Index);
        }
        EFluxRead Read(int32 Index,TArray<uint8>& Bytes) override
        {
            const FString Name=NameFor(Index);
            if(!UGameplayStatics::DoesSaveGameExist(Name,0)) return EFluxRead::Missing;
            return UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) ? EFluxRead::Present : EFluxRead::Unreadable;
        }
        bool Write(int32 Index,const TArray<uint8>& Bytes) override
        {
            return UGameplayStatics::SaveDataToSlot(Bytes,NameFor(Index),0);
        }
        bool Archive(int32 Index,const FString& Prefix,const TArray<uint8>& Bytes)override
        {
            const FString Name=Prefix+NameFor(Index);
            TArray<uint8> Check;
            return !UGameplayStatics::DoesSaveGameExist(Name,0)&&
                UGameplayStatics::SaveDataToSlot(Bytes,Name,0)&&
                UGameplayStatics::LoadDataFromSlot(Check,Name,0)&&Check==Bytes;
        }
        bool RemoveCheckpoint(int32 Index)override
        {
            return UGameplayStatics::DeleteGameInSlot(NameFor(Index),0);
        }
    };

    // SessionOwner holds a backend address for the lifetime of the save.
    // Never move a bank when a second profile is opened.
    struct FLocalBanks
    {
        FLocal File[FluxJourney::Count][FluxJourney::ProfilesPerMode];
        FLocalBanks()
        {
            for(int32 Mode=0;Mode<FluxJourney::Count;++Mode)
                for(int32 Slot=0;Slot<FluxJourney::ProfilesPerMode;++Slot)
                {
                    File[Mode][Slot].Mode=Mode;
                    File[Mode][Slot].Profile=Slot;
                }
        }
    };
    static FLocalBanks Local;
    static FLayout Layout(const TArray<uint8>& Bytes)
    {
        const FString Path=UFluxSave::StaticClass()->GetPathName();
        return Inspect(Bytes.GetData(),Bytes.Num(),TCHAR_TO_UTF8(*Path),
                       GPackageFileUEVersion.FileVersionUE4,GPackageFileUEVersion.FileVersionUE5,
                       [](const uint8* Ptr,int Len){return FCrc::MemCrc32(Ptr,Len);});
    }

    struct FTypedReader final : FObjectAndNameAsStringProxyArchive
    {
        explicit FTypedReader(FArchive& In) : FObjectAndNameAsStringProxyArchive(In,false)
        {
            ArMaxSerializeSize=Limit;
        }
    };
}

UFluxSave* FFluxContinuity::Load(FFluxStorage& Storage)
{
    using namespace FluxCheck;
    FEntry Entries[2];
    TArray<uint8> Snapshot[2];
    UFluxSave* Objects[2]={};
    for(int Index=0;Index<2;++Index)
    {
        auto& Entry=Entries[Index];
        const auto Result=Storage.Read(Index,Snapshot[Index]);
        if(Result==EFluxRead::Missing) continue;
        if(Result==EFluxRead::Unreadable) { Entry.State=EState::Protected; continue; }
        const auto Info=Layout(Snapshot[Index]);
        Entry.State=Info.State;
        if(Info.State!=EState::Good) continue;
        Entry.State=EState::Torn;
        TArray<uint8> Body;
        Body.Append(Snapshot[Index].GetData(),Info.Payload);
        // Decode only our expected class. LoadGameFromMemory alone returns a
        // partially populated object even when the archive reported an error.
        auto Stream=UGameplayStatics::StripSaveGameHeader(Body);
        if(Stream.IsError() || Stream.Tell()!=Info.Header) { Entry.State=EState::Protected; continue; }
        UFluxSave* Item=NewObject<UFluxSave>();
        FTypedReader Reader(Stream);
        Item->Serialize(Reader);
        if(Item->CheckpointFormat<0 || Item->CheckpointFormat>int32(Format))
        {
            Entry.State=EState::Protected;
            continue;
        }
        if(Reader.IsError() || Stream.IsError() || Stream.Tell()!=Info.Payload ||
           Item->CheckpointFormat!=(Info.Sealed ? int32(Format) : 0)) continue;
        if(Item->JourneyId!=Storage.Journey()||Item->ProfileSlot!=Storage.ProfileIndex())
        {
            // A valid slot copied from another mode must never be replaced
            // by an autosave, including the case of a foreign fresh profile.
            Entry.State=EState::Protected;
            continue;
        }
        Entry={EState::Good,Item->Revision};
        Objects[Index]=Item;
    }
    FChoice Pick=Choose(Entries);
    // Separately copied slots can be valid saves from unrelated campaigns.
    // A zero seed is normal on a pre-seed campaign's first migration.
    if(Objects[0] && Objects[1] && Objects[0]->CampaignSeed && Objects[1]->CampaignSeed &&
       Objects[0]->CampaignSeed!=Objects[1]->CampaignSeed) Pick.Locked=true;
    auto* Save=Pick.Slot>=0 ? Objects[Pick.Slot] : NewObject<UFluxSave>();
    Save->JourneyId=Storage.Journey();
    Save->ProfileSlot=Storage.ProfileIndex();
    Save->Normalize();
    Save->SessionLocked=Pick.Locked||!FluxJourney::Valid(Storage.Journey())||
        !FluxJourney::ValidProfile(Storage.ProfileIndex());
    Save->UsingBackup=Pick.Backup;
    Save->SessionOwner=&Storage;
    for(int I=0;I<2;++I)
    {
        Save->OnDisk[I]=MoveTemp(Snapshot[I]);
        Save->SlotExists[I]=Entries[I].State!=EState::Empty;
    }
    return Save;
}

bool FFluxContinuity::Store(UFluxSave& Save,FFluxStorage& Storage)
{
    using namespace FluxCheck;
    if(Save.SessionLocked || Save.SessionOwner!=&Storage || !FluxJourney::Valid(Save.JourneyId) ||
       Save.JourneyId!=Storage.Journey()||!FluxJourney::ValidProfile(Save.ProfileSlot)||
       Save.ProfileSlot!=Storage.ProfileIndex()) return false;
    if(Save.Revision<0 || Save.Revision==MAX_int64) { Save.SessionLocked=true; return false; }
    const int64 Next=Save.Revision+1;
    TArray<uint8> Encoded;
    {
        TGuardValue<int64> TryRevision(Save.Revision,Next);
        TGuardValue<int32> TryFormat(Save.CheckpointFormat,int32(Format));
        if(!UGameplayStatics::SaveGameToMemory(&Save,Encoded) || Encoded.Num()>Limit-Footer) return false;
    }
    const uint32 Tail[]={uint32(Encoded.Num()),FCrc::MemCrc32(Encoded.GetData(),Encoded.Num()),Format,Seal};
    Encoded.Append(reinterpret_cast<const uint8*>(Tail),sizeof(Tail));
    if(Layout(Encoded).State!=EState::Good) { Save.SessionLocked=true; return false; }
    const auto Result=Commit(int(Next&1),Encoded,Save.OnDisk,Save.SlotExists,
        [&Storage](int Index,TArray<uint8>& Bytes,bool& Exists)
        {
            const auto State=Storage.Read(Index,Bytes);
            Exists=State==EFluxRead::Present;
            return State!=EFluxRead::Unreadable;
        },
        [&Storage](int Index,const TArray<uint8>& Bytes){return Storage.Write(Index,Bytes);});
    if(Result==ECommit::Lock) Save.SessionLocked=true;
    if(Result!=ECommit::Done) return false;
    Save.Revision=Next;
    Save.CheckpointFormat=int32(Format);
    return true;
}

bool FFluxContinuity::EraseLocal(UFluxSave& Save)
{
    return FluxJourney::Valid(Save.JourneyId)&&FluxJourney::ValidProfile(Save.ProfileSlot)&&
        Erase(Save,FluxCheck::Local.File[Save.JourneyId][Save.ProfileSlot]);
}

bool FFluxContinuity::Erase(UFluxSave& Save,FFluxStorage& Storage)
{
    if(Save.SessionLocked||Save.SessionOwner!=&Storage||!FluxJourney::Valid(Save.JourneyId)||
       Save.JourneyId!=Storage.Journey()||!FluxJourney::ValidProfile(Save.ProfileSlot)||
       Save.ProfileSlot!=Storage.ProfileIndex())return false;
    auto Matches=[&](int I)
    {
        TArray<uint8> Actual;
        const auto Expected=Save.SlotExists[I]?EFluxRead::Present:EFluxRead::Missing;
        return Storage.Read(I,Actual)==Expected&&Actual==Save.OnDisk[I];
    };
    if(!Matches(0)||!Matches(1))return false;
    // Archive and verify both halves before touching either live checkpoint.
    const FString Prefix=FString(TEXT("Deleted_"))+FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT("_");
    for(int I=0;I<2;++I)
        if(Save.SlotExists[I]&&!Storage.Archive(I,Prefix,Save.OnDisk[I]))return false;

    // Keep the latest checkpoint until last. On partial failure restore only
    // missing files, never a replacement written by another session.
    bool Removed[2]={};
    bool Complete=true;
    for(int Pass=0;Pass<2;++Pass)
    {
        const int I=int(Save.Revision&1)^(1-Pass);
        if(!Matches(I)){Complete=false;break;}
        if(!Save.SlotExists[I])continue;
        const bool Ok=Storage.RemoveCheckpoint(I);
        TArray<uint8> Actual;
        Removed[I]=Storage.Read(I,Actual)==EFluxRead::Missing;
        if(!Ok||!Removed[I]){Complete=false;break;}
    }
    for(int I=0;Complete&&I<2;++I)
    {
        TArray<uint8> Actual;
        Complete=Storage.Read(I,Actual)==EFluxRead::Missing;
    }
    if(!Complete)
    {
        for(int I=0;I<2;++I)
        {
            TArray<uint8> Actual;
            if(Removed[I]&&Storage.Read(I,Actual)==EFluxRead::Missing)
                Storage.Write(I,Save.OnDisk[I]);
        }
        if(!Matches(0)||!Matches(1))Save.SessionLocked=true;
        return false;
    }
    Save.SessionLocked=true;
    Save.SessionOwner=nullptr;
    return true;
}

UFluxSave* UFluxSave::Load(int32 Journey,int32 Profile)
{
    if(!FluxJourney::Valid(Journey)||!FluxJourney::ValidProfile(Profile))return nullptr;
    return FFluxContinuity::Load(FluxCheck::Local.File[Journey][Profile]);
}

bool UFluxSave::Store()
{
    return FluxJourney::Valid(JourneyId)&&FluxJourney::ValidProfile(ProfileSlot)&&
        FFluxContinuity::Store(*this,FluxCheck::Local.File[JourneyId][ProfileSlot]);
}

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxFiftySlots,"Flux.Journey.FiftySlots",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxFiftySlots::RunTest(const FString&)
{
    using namespace FluxJourney;
    struct FMemoryPair final : FFluxStorage
    {
        int32 Mode=0,Profile=0,Writes=0;
        TArray<uint8> Data[2],Archived[2];
        int32 FailRemove=-1,FailArchive=-1;
        int32 Journey()const override{return Mode;}
        int32 ProfileIndex()const override{return Profile;}
        EFluxRead Read(int32 Index,TArray<uint8>& Out)override
        {
            Out=Data[Index];
            return Out.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
        }
        bool Write(int32 Index,const TArray<uint8>& In)override
        {
            ++Writes;Data[Index]=In;return true;
        }
        bool Archive(int32 Index,const FString&,const TArray<uint8>& In)override
        {
            if(Index==FailArchive)return false;
            Archived[Index]=In;
            return true;
        }
        bool RemoveCheckpoint(int32 Index)override
        {
            if(Index==FailRemove)return false;
            Data[Index].Reset();
            return true;
        }
    };
    static_assert(ProfilesPerMode==10&&Count==5);
    static_assert(!ValidProfile(-1)&&ValidProfile(0)&&ValidProfile(9)&&!ValidProfile(10));
    const TCHAR* Original[Count][2]={
        {TEXT("Flux_B"),TEXT("Flux_A")},
        {TEXT("Flux_Expedition_B"),TEXT("Flux_Expedition_A")},
        {TEXT("Flux_Swarm_B"),TEXT("Flux_Swarm_A")},
        {TEXT("Flux_Lifeline_B"),TEXT("Flux_Lifeline_A")},
        {TEXT("Flux_Outlands_B"),TEXT("Flux_Outlands_A")}};
    TSet<FString> Paths;
    FMemoryPair Pairs[Count*ProfilesPerMode];
    for(int32 I=0;I<Count*ProfilesPerMode;++I)
    {
        auto& Pair=Pairs[I];
        Pair.Mode=I/ProfilesPerMode;
        Pair.Profile=I%ProfilesPerMode;
        const auto& LocalFile=FluxCheck::Local.File[Pair.Mode][Pair.Profile];
        for(int32 Copy=0;Copy<2;++Copy)
        {
            const FString Key=LocalFile.NameFor(Copy);
            if(!Pair.Profile&&Key!=Original[Pair.Mode][Copy])return TestTrue(TEXT("Original filenames"),false);
            Paths.Add(Key.ToLower());
        }
        auto* A=FFluxContinuity::Load(Pair);
        if(A->ReadOnly()||A->SaveRevision()||Pair.Writes||A->ProfileSlot!=Pair.Profile)
            return TestTrue(TEXT("Empty profile preview"),false);
        A->CampaignSeed=6021+I;A->Hero=Pair.Profile;A->Alloy=200+I;
        if(!FFluxContinuity::Store(*A,Pair))return TestTrue(TEXT("Create distinct checkpoints"),false);
        A->Alloy+=50;
        if(!FFluxContinuity::Store(*A,Pair))return TestTrue(TEXT("Rotate each profile"),false);
    }
    TestEqual(TEXT("Independent Windows file names"),Paths.Num(),2*Count*ProfilesPerMode);
    for(int32 I=Count*ProfilesPerMode-1;I>=0;--I)
    {
        auto& Pair=Pairs[I];
        auto* A=FFluxContinuity::Load(Pair);
        if(A->ReadOnly()||A->CampaignSeed!=6021+I||A->ProfileSlot!=Pair.Profile||
            A->JourneyId!=Pair.Mode||A->Alloy!=250+I||A->Hero!=Pair.Profile||A->SaveRevision()!=2)
            return TestTrue(TEXT("Restore each operator and inventory"),false);
        FMemoryPair Foreign=Pair;
        Foreign.Profile=(Pair.Profile+1)%ProfilesPerMode;
        auto* B=FFluxContinuity::Load(Foreign);
        if(!B->ReadOnly()||FFluxContinuity::Store(*B,Foreign)||Foreign.Writes!=2)
            return TestTrue(TEXT("Reject an imported profile in the wrong slot"),false);
        A->ProfileSlot=Foreign.Profile;
        if(FFluxContinuity::Store(*A,Pair)||FFluxContinuity::Store(*A,Foreign))
            return TestTrue(TEXT("Do not redirect a bound save"),false);
        Pair.Data[0].SetNum(17);
        auto* Previous=FFluxContinuity::Load(Pair);
        if(!Previous->Recovered()||Previous->Alloy!=200+I||!FFluxContinuity::Store(*Previous,Pair)||
            FFluxContinuity::Load(Pair)->SaveRevision()!=2)
            return TestTrue(TEXT("Repair only the damaged profile"),false);
        const auto Before=Pair;
        Pair.FailArchive=1;
        if(FFluxContinuity::Erase(*Previous,Pair)||Pair.Data[0]!=Before.Data[0]||Pair.Data[1]!=Before.Data[1])
            return TestTrue(TEXT("Archive failure preserves both checkpoints"),false);
        Pair.FailArchive=-1;
        Pair.FailRemove=0;
        if(FFluxContinuity::Erase(*Previous,Pair)||Pair.Data[0]!=Before.Data[0]||Pair.Data[1]!=Before.Data[1])
            return TestTrue(TEXT("Partial delete rolls back"),false);
        Pair.FailRemove=-1;
        Pair.Data[1].Add(1);
        if(FFluxContinuity::Erase(*Previous,Pair)||Pair.Data[1].Num()!=Before.Data[1].Num()+1)
            return TestTrue(TEXT("Stale preview cannot erase a changed profile"),false);
        Pair.Data[1]=Before.Data[1];
        if(!FFluxContinuity::Erase(*Previous,Pair)||!Pair.Data[0].IsEmpty()||!Pair.Data[1].IsEmpty()||
           Pair.Archived[0]!=Before.Data[0]||Pair.Archived[1]!=Before.Data[1]||
           FFluxContinuity::Store(*Previous,Pair))
            return TestTrue(TEXT("Archive both copies and invalidate stale autosave"),false);
        auto* Fresh=FFluxContinuity::Load(Pair);
        if(Fresh->CampaignSeed||Fresh->SaveRevision()||!FFluxContinuity::Store(*Fresh,Pair)||
           !FFluxContinuity::Erase(*Fresh,Pair)||!Pair.Data[1].IsEmpty())
            return TestTrue(TEXT("Reuse slot and erase a single checkpoint"),false);
    }
    return true;
}
#endif
