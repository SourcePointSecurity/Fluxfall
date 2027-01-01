#pragma once
// Keep indexed PCM cues stable for replays of both older and current missions.
// Values are part of the packaged sound bank. Art/FarVoices.py produces them.
namespace FarSound
{
 enum ECue : int {
  Mark=2567,Post,Shelter,Rally,Lances,Guard,
  RadioOpen,Unavailable,LanceBurst,Detour,FirstJob,SecondJob,
  LiftDescend,Extract,CargoLost,OperatorDown,OperatorBack,AllyBack,
  RoutePage,TrackPrism,Intercept,LiftReady,
  AttachCover,LeaveCover,Vault,Deflect,Hidden,StormTell,StormHit,Awaken,Secured,SavedHarbor,OpenMap,
  Light=2736,Courier,Break,Rescue,Hold,Hunt,Race,Scan,
  Left,Right,Eye,Shoulder,Land,Collision,
  Chamber=2838,
  PalmWater=2996,PierWater,ChannelWater,Crest
 };
 constexpr int Wheel(int Index){return Index>=0&&Index<6?Mark+Index:Unavailable;}
 constexpr int Site(int Index){return Index>=0&&Index<8?Light+Index:OpenMap;}
 constexpr int Rattle(int Model,int Before,int Capacity,int Default)
 {
  // A hollow follower strike in the bottom fifth of an unsuppressed magazine.
  // Keep the usual report on a full mag and for existing receivers.
  return Model>=134&&Model<=167&&Capacity>=2&&Before>=1&&Before<=1+(Capacity-1)/5?
   Chamber+Model-134:Default;
 }
 static_assert(OpenMap==2599&&Collision==2749&&Chamber+33==2871&&Crest==2999);
}
