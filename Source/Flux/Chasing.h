#pragma once
#include "CoreMinimal.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

// Route at first mesh bind. Keep the original names for all material, emitter
// and hand-rig rules. Missing or incomplete kits return their factory files.
namespace FluxChasing
{
inline constexpr int32 First=5,Last=21;
inline constexpr const TCHAR* Names[]={
 TEXT("sniper"),TEXT("ak"),TEXT("revolver"),TEXT("scatter"),TEXT("coil"),
 TEXT("rotary"),TEXT("vector"),TEXT("pulse"),TEXT("lance"),TEXT("hammer"),
 TEXT("fang"),TEXT("cannon"),TEXT("prism"),TEXT("vortex"),TEXT("breaker"),
 TEXT("needle"),TEXT("cyclone")
};
static_assert(UE_ARRAY_COUNT(Names)==Last-First+1);
constexpr bool Legacy(int32 Model){return Model>=First&&Model<=Last;}
constexpr bool Jacket(int32 Model){return (Model>=5&&Model<=9)||Model==12;}
inline bool Enabled()
{
 static const bool Use=!FParse::Param(FCommandLine::Get(),TEXT("ClassicChasing"));
 return Use;
}
inline const FString& File(const FString& Factory)
{
 if(!Enabled()||(!Factory.EndsWith(TEXT("_frame"),ESearchCase::CaseSensitive)&&
    !Factory.EndsWith(TEXT("_mag"),ESearchCase::CaseSensitive)&&
    !Factory.EndsWith(TEXT("_preview"),ESearchCase::CaseSensitive)&&
    !Factory.EndsWith(TEXT("_action"),ESearchCase::CaseSensitive)))return Factory;
 // Cache a table of stable names once. Only complete mesh sets qualify. The
 // six models with detachable jackets keep their original jacket/dial and
 // receive a separate preview including the mechanisms in the rest pose.
 static const TMap<FString,FString> Redirect=[](){
  TMap<FString,FString> Out;
  const auto Folder=FPaths::ProjectContentDir()/TEXT("Models");
  if(!FParse::Param(FCommandLine::Get(),TEXT("ClassicGunplay"))&&
     IFileManager::Get().FileSize(*(Folder/TEXT("chased_courier_preview.tri")))>100000)
   Out.Add(TEXT("courier_preview"),TEXT("chased_courier_preview"));
  for(int32 Index=First;Index<=Last;++Index){
   const FString Key=Names[Index-First];
   TArray<FString,TInlineAllocator<4>> Files={Key+TEXT("_frame"),Key+TEXT("_mag"),Key+TEXT("_preview")};
   if(Jacket(Index))Files.Add(Key+TEXT("_machined_preview"));
   if(Index>=13)Files.Add(Key+TEXT("_action"));
   bool Complete=true;
   for(const FString& Part:Files){
    const int64 Count=IFileManager::Get().FileSize(*(Folder/(TEXT("chased_")+Part+TEXT(".tri"))));
    if(Count<9000||Count>8ll*1024*1024){Complete=false;break;}
   }
   if(Complete)for(const FString& Part:Files)Out.Add(Part,TEXT("chased_")+Part);
  }
  return Out;
 }();
 if(const FString* Chosen=Redirect.Find(Factory))return *Chosen;
 return Factory;
}
}
