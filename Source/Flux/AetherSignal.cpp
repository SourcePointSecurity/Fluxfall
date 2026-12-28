#include "Field.h"
#include "VanguardVisual.h"

// Color and silhouette depend on rank. The existing telegraph is independent
// of the flash setting, the manually leased pool and decorative effects.
void AetherSignal(AField& F,FHostile& B,int32 Event)
{
 using AetherFX::ECue;
 const int32 Index=B.Patrol.Rank-1;
 if(Index<0||Index>2)return;
 if(Event==6){F.Motes.Emit(F,ECue::Shatter,B.At(164));return;}
 if(Event!=1&&Event!=3)return;
 static constexpr ECue Warning[]={ECue::Fence,ECue::Press,ECue::Bank};
 static constexpr ECue Release[]={ECue::Parry,ECue::Anvil,ECue::Shear};
 const FVector First=VanguardVisual::Tip(B,0);
 const FVector Other=VanguardVisual::Tip(B,1);
 const FVector Axis=(First-B.At(121)).GetSafeNormal();
 if(Event==1)F.Motes.Emit(F,Warning[Index],First,Axis);
 else if(Index==1)F.Motes.Emit(F,Release[Index],B.At(14));
 else F.Motes.Emit(F,Release[Index],Other,(Other-B.At(122)).GetSafeNormal());
}
