#pragma once
#include "CoreMinimal.h"
#include "IronfoldCatalog.h"

namespace Ironfold {
inline FString Model(int Kind,int Slot,int Paint,bool Far)
{
 if(!Valid(Kind,Paint)||Slot<0||Slot>=Slots)return FString();
 const auto& Item=Piece(Kind,Slot);
 FString Name(ANSI_TO_TCHAR(Item.Stem));
 if(Item.Enamel)Name+=FString::FromInt(Paint);
 if(Far)Name+=TEXT("_lo");
 return Name;
}
inline bool Supported(const FString& Name)
{
 // Exact, case-sensitive matching. Every filename is an authored part.
 static const TSet<FString> Models=[](){
  TSet<FString> List;
  for(int Kind=4;Kind<=5;++Kind)for(int Slot=0;Slot<Slots;++Slot)
   for(int Paint=0;Paint<(Piece(Kind,Slot).Enamel?Paints:1);++Paint){
    List.Add(Model(Kind,Slot,Paint,false));
    List.Add(Model(Kind,Slot,Paint,true));
   }
  return List;
 }();
 return Models.Contains(Name);
}
} // namespace Ironfold
