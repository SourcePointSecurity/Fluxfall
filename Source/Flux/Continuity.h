#pragma once
#include "CoreMinimal.h"

class UFluxSave;
enum class EFluxRead : uint8 { Missing, Unreadable, Present };

// Production and synthetic backends never share a name, directory or handle.
struct FFluxStorage
{
    virtual ~FFluxStorage() = default;
    virtual int32 Journey()const {return 0;}
    virtual EFluxRead Read(int32 Index, TArray<uint8>& Bytes) = 0;
    virtual bool Write(int32 Index, const TArray<uint8>& Bytes) = 0;
};

struct FFluxContinuity
{
    static UFluxSave* Load(FFluxStorage& Storage);
    static bool Store(UFluxSave& Save, FFluxStorage& Storage);
};
