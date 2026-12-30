#pragma once
#include "AfterstormBook.h"
#include "ArchipelagoBook.h"
#include "ArsenalBook.h"
#define FLUX_ARCHIPELAGO_CATALOG 1

// Independent catalog IDs. The mounts, grip and service parts use four established
// sockets so an attachment unlocked on an earlier save fits these assemblies.
namespace Highwater
{
constexpr int First=AfterstormBook::End, Models=4, Variants=8, End=First+Models*Variants;
constexpr int Gannet=57, Killick=58, Snowline=59, Thresher=60, ModelCount=Arsenal::ModelCount;
constexpr bool Gun(int Id){return Id>=First&&Id<End;}
constexpr int Family(int Id){return Gun(Id)?(Id-First)/Variants:-1;}
constexpr int Tune(int Id){return Gun(Id)?(Id-First)%4:-1;}
constexpr int ModelFor(int Id){return Gun(Id)?Gannet+Family(Id):-1;}
constexpr bool Handles(int M){return M>=Gannet&&M<=Thresher;}
constexpr int Socket(int M){return Handles(M)?M-Gannet+AfterstormBook::Mainspring:Arsenal::Handles(M)?Arsenal::Socket(M):Archipelago::Socket(M);}
constexpr bool SharedRig(int M){return AfterstormBook::Handles(Socket(M));}
constexpr int Model(int Id){return Arsenal::Gun(Id)?Arsenal::ModelFor(Id):Gun(Id)?ModelFor(Id):Archipelago::Gun(Id)?Archipelago::ModelFor(Id):AfterstormBook::ModelFor(Id);}
constexpr int Audio(int M,int Part){return 928+4*(M-Gannet)+Part;}
constexpr float Zoom(int M){return M==Gannet?24.f:M==Killick?30.f:M==Snowline?48.f:22.f;}
constexpr bool Reserve(int Serial){return Serial>0&&(Serial%15==5||Serial%15==10);}
static_assert(End==Archipelago::First&&First==480&&Archipelago::Fulmar==Thresher+1);
#if defined(TEXT)
inline const TCHAR* Effect(int Id)
{
 static const TCHAR* const Text[]={
  TEXT("Build 4 hits for a fork. Longer arc reach."),
  TEXT("Build 3 hits to fork lightning."),
  TEXT("Build 4 hits. Stronger lightning forks."),
  TEXT("Build 4 hits. Aimed crits add 3 charge."),
  TEXT("Hit one foe twice. Deep anchor burst."),
  TEXT("Mark for 4 s. Hit again to detonate."),
  TEXT("Hit one foe twice for wider blast."),
  TEXT("Marked targets take extra on a crit."),
  TEXT("Aim 0.60 s to freeze a line. Long chill."),
  TEXT("Aim 0.40 s to freeze a line."),
  TEXT("Aim 0.60 s. Piercing hits lose less."),
  TEXT("Aim 0.60 s. Stronger frozen lance."),
  TEXT("Land 5 pellets to prime a tight salvo."),
  TEXT("Land 4 pellets to prime the salvo."),
  TEXT("Land 5 pellets. Stronger tight salvo."),
  TEXT("Land 5 pellets. Hold the salvo for 5 s.")
 };
 return Gun(Id)?Text[4*Family(Id)+Tune(Id)]:TEXT("");
}
#endif
}
