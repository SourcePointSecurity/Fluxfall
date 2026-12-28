#pragma once
#include "TempestRules.h"
#include <cmath>

// Seconds use AField::Age. Own one per active Expedition keep, never per profile.
namespace WardenEncore
{
 enum class EStage { Inactive, Waiting, Ready, Charged };
 enum class EAction { None, Spell, ManualNova };

 struct FWindow
 {
  static constexpr float Rest=7.f;
  static constexpr float Share(int Seals){return .08f+.01f*Seals;}
  float Due=-1.f;
  bool Loaded=false,SpentOnce=false;

  EStage Read(float Now)const{
   if(Due<0||!std::isfinite(Now)||Now<0)return EStage::Inactive;
   if(Loaded)return EStage::Charged;
   return Now>=Due?EStage::Ready:EStage::Waiting;
  }
  // A repeated break alone must behave exactly as before.
  void Opened(float Now,bool Live){
   if(Live&&Due<0&&std::isfinite(Now)&&Now>=0)Due=Now+Rest;
  }
  bool Commit(float Now,EAction Action,bool Live,bool Succeeded,bool OpenedByThisCast=false){
   if(!Live||!Succeeded||OpenedByThisCast||(Action!=EAction::Spell&&Action!=EAction::ManualNova)||
      Read(Now)!=EStage::Ready)return false;
   Loaded=true;
   return true;
  }
  // One contribution to a real hit. A threshold with no space preserves the charge.
  float Spend(float Now,bool Live,float OpenUntil,int Seals,int Tier,
              float HP,float Maximum,float Floor,float Ordinary){
   if(!Live||Read(Now)!=EStage::Charged||!(OpenUntil>Now)||!std::isfinite(OpenUntil)||
      !Tempest::ValidTier(Tier)||Seals<0||Seals>3||!std::isfinite(Maximum)||!std::isfinite(Ordinary)||
      !(Maximum>=HP&&HP>Floor&&Floor>=0&&Ordinary>0))return 0;
   const float Space=HP-Floor-Ordinary;
   if(Space<=0)return 0;
   // Tempest increases the total fight length, never the bonus damage.
   const float Bonus=Share(Seals)*(Maximum/Tempest::Rules(Tier).WardenHP);
   if(!(Bonus>0))return 0;
   Due=Now+Rest;Loaded=false;SpentOnce=true;
   return Space<Bonus?Space:Bonus;
  }
 };
}
