#include "CombatParts.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/Archive.h"

namespace CombatParts
{
namespace
{
// Art/CombatParts.py locks this version to the exact sorted names of the
// five mesh families. The archive supplies bytes only, never a file path.
constexpr int32 KeyBytes=48,PartCount=312,HeaderBytes=16;
constexpr int32 Spans=HeaderBytes+PartCount*KeyBytes,Payload=Spans+PartCount*8;
constexpr int32 MaxGroup=12*1024*1024,MaxPart=1024*1024;
constexpr uint32 NamesCRC=0x5741ab45u;

uint32 Little32(const uint8* P)
{
    return uint32(P[0])|(uint32(P[1])<<8)|(uint32(P[2])<<16)|(uint32(P[3])<<24);
}

bool ValidGroup(const uint8* Data,int32 Size)
{
    if(Size<=Payload||Size>MaxGroup||FMemory::Memcmp(Data,"FFGCOM01",8)!=0||
       Little32(Data+8)!=PartCount)return false;
    if(FCrc::MemCrc32(Data+HeaderBytes,PartCount*KeyBytes)!=NamesCRC||
       FCrc::MemCrc32(Data+HeaderBytes,Size-HeaderBytes)!=Little32(Data+12))return false;
    // Check every range before exposing any. No overlapping rows, gaps,
    // wrapping additions, out-of-order keys or trailing bytes.
    uint32 Next=Payload;
    for(int32 I=0;I<PartCount;++I)
    {
        const uint8* Key=Data+HeaderBytes+KeyBytes*I;
        if(!Key[0]||Key[KeyBytes-1]||(I&&FMemory::Memcmp(Key-KeyBytes,Key,KeyBytes)>=0))return false;
        const uint8* Row=Data+Spans+8*I;
        const uint32 Length=Little32(Row+4);
        if(Little32(Row)!=Next||!Length||Length>MaxPart||Length>uint32(Size)-Next)return false;
        Next+=Length;
    }
    return Next==uint32(Size);
}

bool BoundedRead(const FString& Path,int32 Limit,TArray<uint8>& Out)
{
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path,FILEREAD_Silent));
    if(!Reader)return false;
    const int64 Size=Reader->TotalSize();
    if(Size<=0||Size>Limit)return false;
    Out.SetNumUninitialized(int32(Size));
    Reader->Serialize(Out.GetData(),Size);
    return Reader->Close()&&!Reader->IsError();
}

struct FGroup
{
    TArray<uint8> Data;
    FGroup()
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("LooseCombatParts")))
        {
            UE_LOG(LogTemp,Display,TEXT("CombatParts: loose meshes requested"));
            return;
        }
        const FString Path=FPaths::ProjectContentDir()/TEXT("Models/CombatParts.ffg");
        if(!BoundedRead(Path,MaxGroup,Data)||!ValidGroup(Data.GetData(),Data.Num()))
        {
            Data.Empty();
            UE_LOG(LogTemp,Warning,TEXT("CombatParts: missing or invalid group, using loose meshes"));
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("CombatParts: %d meshes, %d bytes, verified CRC32 %08x"),
            PartCount,Data.Num(),Little32(Data.GetData()+12));
    }

    bool Copy(const FString& Name,TArray<uint8>& Out)const
    {
        if(Data.IsEmpty()||Name.Len()>=KeyBytes)return false;
        uint8 Key[KeyBytes]{};
        for(int32 I=0;I<Name.Len();++I)Key[I]=uint8(Name[I]);
        const uint8* Start=Data.GetData();
        int32 Lo=0,Hi=PartCount;
        while(Lo<Hi)
        {
            const int32 Mid=(Lo+Hi)/2;
            const int32 Order=FMemory::Memcmp(Key,Start+HeaderBytes+KeyBytes*Mid,KeyBytes);
            if(Order<0)Hi=Mid;
            else if(Order>0)Lo=Mid+1;
            else
            {
                const uint8* Row=Start+Spans+Mid*8;
                Out.Append(Start+Little32(Row),int32(Little32(Row+4)));
                return true;
            }
        }
        return false;
    }
};
}

bool Read(const FString& Name,TArray<uint8>& Bytes)
{
    check(IsInGameThread());
    Bytes.Reset();
    if(Name.IsEmpty()||Name.Len()>128)return false;
    for(int32 I=0;I<Name.Len();++I)
    {
        const TCHAR C=Name[I];
        if(!((C>='a'&&C<='z')||(C>='A'&&C<='Z')||(C>='0'&&C<='9')||C=='_'))return false;
    }
    // Initialize at the first RailArt request (normally district construction).
    // No references to game objects, no per-sector retry on damaged media.
    static const FGroup Group;
    if(Group.Copy(Name,Bytes))return true;
    return BoundedRead(FPaths::ProjectContentDir()/TEXT("Models")/(Name+TEXT(".tri")),MaxPart,Bytes);
}
}
