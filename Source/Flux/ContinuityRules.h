#pragma once
#include <cstdint>
#include <cstring>

namespace FluxCheck
{
    constexpr int Limit = 16 * 1024 * 1024;
    constexpr unsigned Format = 1;
    constexpr unsigned Seal = 0x43584C46u; // FLXC
    constexpr int Footer = 16;
    enum class EState { Empty, Good, Torn, Protected };
    struct FEntry { EState State=EState::Empty; long long Revision=0; };
    struct FChoice { int Slot=-1; bool Locked=false, Backup=false; };

    inline FChoice Choose(const FEntry* Slots)
    {
        FChoice Out;
        for(int I=0; I<2; ++I)
        {
            const auto& V=Slots[I];
            if(V.State==EState::Protected) Out.Locked=true;
            if(V.State!=EState::Good) continue;
            if(V.Revision<=0 || (V.Revision&1)!=I) { Out.Locked=true; continue; }
            if(Out.Slot<0 || Slots[Out.Slot].Revision<V.Revision) Out.Slot=I;
        }
        if(Out.Slot<0) Out.Locked=Slots[0].State!=EState::Empty || Slots[1].State!=EState::Empty;
        else
        {
            if(Slots[Out.Slot].Revision==INT64_MAX) Out.Locked=true;
            Out.Backup=Slots[1-Out.Slot].State==EState::Torn ||
                (Slots[1-Out.Slot].State==EState::Empty && Slots[Out.Slot].Revision>1);
        }
        return Out;
    }

    inline unsigned Word(const unsigned char* At)
    {
        unsigned Value;
        std::memcpy(&Value,At,4);
        return Value;
    }

    // Legacy GVAS data uses the UObject tagged-property stream without the
    // later Flux footer. When a newer write stops in the middle of an array,
    // that missing footer alone must not send a partial array to Serialize.
    // Check only the known binary form. The engine remains the final reader.
    inline bool TaggedObjectEnd(const unsigned char* Data,int N)
    {
        if(!Data||N<13)return false;
        const auto EndAt=[Data](int End){
            if(End>=9 && Word(Data+End-9)==5u && !std::memcmp(Data+End-5,"None",5))return true;
            constexpr unsigned char WideName[]={'N',0,'o',0,'n',0,'e',0,0,0};
            return End>=14 && Word(Data+End-14)==static_cast<unsigned>(-5) &&
                !std::memcmp(Data+End-10,WideName,10);
        };
        // Nested item structs also end in NAME_None. A UObject additionally
        // serializes the binary GUID presence flag, even with no GUID.
        return (Word(Data+N-4)==0 && EndAt(N-4)) ||
               (N>=29 && Word(Data+N-20)==1 && EndAt(N-20) &&
                (Word(Data+N-16)|Word(Data+N-12)|Word(Data+N-8)|Word(Data+N-4))!=0);
    }

    // Check spans before asking Unreal to parse variable-sized version and class fields.
    // All shipped profiles use UE5 GVAS v3, optimized custom versions and an ASCII class.
    struct FLayout
    {
        EState State=EState::Torn;
        int Header=0, Payload=0;
        bool Sealed=false;
    };
    template<class CrcFn>
    FLayout Inspect(const unsigned char* Data,int N,const char* ClassPath,
                    unsigned UE4Version,unsigned UE5Version,CrcFn Crc)
    {
        const FLayout Protect{EState::Protected};
        if(N>Limit) return Protect;
        if(N<4) return {};
        if(Word(Data)!=0x53415647u) return Protect;
        if(N<30) return {};
        if(Word(Data+4)!=3 || Word(Data+8)>UE4Version || Word(Data+12)>UE5Version) return Protect;
        const bool Sealed=Word(Data+N-4)==Seal;
        if(Sealed)
        {
            N-=Footer;
            if(Word(Data+N+8)!=Format) return Protect;
            if(N<30 || Word(Data+N)!=unsigned(N) || Word(Data+N+4)!=Crc(Data,N)) return {};
        }
        const auto Branch=static_cast<int32_t>(Word(Data+26));
        if(Branch>4096 || Branch< -4096) return {};
        int Pos=30+(Branch<0 ? -2*Branch : Branch);
        if(Pos+8>N) return {};
        if(Word(Data+Pos)!=3) return Protect;
        const unsigned Count=Word(Data+Pos+4);
        if(Count>8192) return {};
        Pos+=8+20*int(Count);
        if(Pos+4>N) return {};
        const unsigned NameBytes=Word(Data+Pos);
        Pos+=4;
        if(NameBytes>unsigned(N-Pos)) return {};
        if(NameBytes!=std::strlen(ClassPath)+1 || std::memcmp(Data+Pos,ClassPath,NameBytes)) return Protect;
        Pos+=int(NameBytes);
        if(N-Pos<16) return {};
        if(!Sealed && Word(Data+12)==UE5Version && !TaggedObjectEnd(Data+Pos,N-Pos))return {};
        return {EState::Good,Pos,N,Sealed};
    }

    enum class ECommit { Done, Retry, Lock };

    // Each slot is either absent or has a byte-for-byte snapshot. Never rotate on a
    // failed write, even when the platform claims success after a short disk write.
    template<class Bytes,class Reader,class Writer>
    ECommit Commit(int Target,const Bytes& NewData,Bytes* Known,bool* Present,Reader Read,Writer Write)
    {
        for(int I=0; I<2; ++I)
        {
            Bytes Probe;
            bool Exists=false;
            if(!Read(I,Probe,Exists) || Exists!=Present[I] || Probe!=Known[I]) return ECommit::Lock;
        }
        const bool Written=Write(Target,NewData);
        Bytes Actual;
        bool Exists=false;
        if(!Read(Target,Actual,Exists)) return ECommit::Lock;
        const bool Exact=Exists && Actual==NewData;
        // The caller may retry a torn prefix or unchanged target. An unrelated
        // payload could be from another instance, so never retry over that.
        const bool Prefix=Actual.Num()<=NewData.Num() &&
            (!Actual.Num() || !std::memcmp(Actual.GetData(),NewData.GetData(),Actual.Num()));
        if(!Prefix && Actual!=Known[Target]) return ECommit::Lock;
        Known[Target]=MoveTemp(Actual);
        Present[Target]=Exists;
        return Written && Exact ? ECommit::Done : ECommit::Retry;
    }
}
