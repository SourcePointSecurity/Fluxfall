#pragma once
#include "Bench.h"

namespace BenchGuide
{
 enum ERole:int {Patrol,Lookout,Siege,Crew,Knife,Conduit,Warden,Lifeline,Roles};
 const TCHAR* Role(int Index);
 const TCHAR* Focus(int Index);
 const TCHAR* Advice(int Index);
 int64 Suggest(const UFluxSave& P,int Gun,int Role,int64 Draft);
}

