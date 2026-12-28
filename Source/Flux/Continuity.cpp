#include "Continuity.h"
#include "ContinuityRules.h"
#include "JourneyRules.h"
#include "Progress.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "UObject/ObjectVersion.h"

namespace FluxProgress { const TCHAR* Slot(int64 Revision); }

namespace FluxCheck
{
    struct FLocal final : FFluxStorage
    {
        int32 Mode;
        explicit FLocal(int32 InMode):Mode(InMode){}
        int32 Journey()const override{return Mode;}
        const TCHAR* NameFor(int32 Index)const
        {
            if(Mode==FluxJourney::Expedition)return (Index&1)?TEXT("Flux_Expedition_A"):TEXT("Flux_Expedition_B");
            if(Mode==FluxJourney::Swarm)return (Index&1)?TEXT("Flux_Swarm_A"):TEXT("Flux_Swarm_B");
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
    };

    static FLocal Local[]={FLocal(FluxJourney::Campaign),FLocal(FluxJourney::Expedition),FLocal(FluxJourney::Swarm)};
    static_assert(UE_ARRAY_COUNT(Local)==FluxJourney::Count);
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
        if(Item->JourneyId!=Storage.Journey())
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
    Save->Normalize();
    Save->SessionLocked=Pick.Locked||!FluxJourney::Valid(Storage.Journey());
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
       Save.JourneyId!=Storage.Journey()) return false;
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

UFluxSave* UFluxSave::Load(int32 Journey)
{
    if(!FluxJourney::Valid(Journey))return nullptr;
    return FFluxContinuity::Load(FluxCheck::Local[Journey]);
}

bool UFluxSave::Store()
{
    return FluxJourney::Valid(JourneyId)&&FFluxContinuity::Store(*this,FluxCheck::Local[JourneyId]);
}
