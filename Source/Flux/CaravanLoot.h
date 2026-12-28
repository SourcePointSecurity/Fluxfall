#pragma once
#include "CoreMinimal.h"
class AField;

namespace CaravanLoot
{
    const TCHAR* Preview(const AField& F,int32 Kind);
    // Kind 1 = Tollhorn, 2 = Waxwing, 3 = Caskguard. The hunt already
    // stamped this sector. Its normal commit persists both halves together.
    FString Claim(AField& F,int32 Kind);
}
