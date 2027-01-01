#pragma once
#include "VocationArts.h"

// The manual second press is independent of the six automatic focus events.
// Each entry is an ordered pair. Resolve them against the same host branch.
// A slot in this table never unlocks itself or consumes the parent's pins.
namespace FluxEncore
{
 enum class EStroke:int
 {
  Rail,Crown,Sickle,Loom,Knot,Wing,Hook,Pulse,Coil,
  Column,Orbit,Teeth,Torch,Gate,Fork,Shard,Drill,Rampart,
  Dusk,Wake,Fang,Slash,Rocket,Claw,Thread,Kite,Briar,
  Watch,Arch,Ghost,Glass,Feather,Web,Radar,Brace,Magnet,
  Ricochet,Dawn,Dervish,Leaf,Thorn,Bud,Peak,Lotus,River,
  Beat,Crystal,Duet,Sand,Cog,Mirror,Whistle,Talon,Pack,
  Parry,Bolt,Halo,Spark,Storm,Spire,Forge,Scale,Cinder,
  Prism,Fracture,Floe,Fuse,Shell,Collapse,
  CorsairLeft,CorsairCenter,CorsairRight,HydromancerLeft,HydromancerCenter,
  HydromancerRight,VolcanistLeft,VolcanistCenter,VolcanistRight,GalvanistLeft,
  GalvanistCenter,GalvanistRight,SaltwrightLeft,SaltwrightCenter,SaltwrightRight,
  FirebrandLeft,FirebrandCenter,FirebrandRight,ThundererLeft,ThundererCenter,
  ThundererRight,RainsingerLeft,RainsingerCenter,RainsingerRight,FurnacerLeft,
  FurnacerCenter,FurnacerRight,ArclighterLeft,ArclighterCenter,ArclighterRight,
  HarpoonerLeft,HarpoonerCenter,HarpoonerRight,KilnkeeperLeft,KilnkeeperCenter,
  KilnkeeperRight,SkybreakerLeft,SkybreakerCenter,SkybreakerRight,MistwalkerLeft,
  MistwalkerCenter,MistwalkerRight,GlassblowerLeft,GlassblowerCenter,GlassblowerRight,
  AuroristLeft,AuroristCenter,AuroristRight,UndertakerLeft,UndertakerCenter,
  UndertakerRight,CoalrunnerLeft,CoalrunnerCenter,CoalrunnerRight,ConduitLeft,
  ConduitCenter,ConduitRight,TidekeeperLeft,TidekeeperCenter,TidekeeperRight,
  AshspeakerLeft,AshspeakerCenter,AshspeakerRight,RailweaverLeft,RailweaverCenter,
  RailweaverRight,RimeguardLeft,RimeguardCenter,RimeguardRight,GreensingerLeft,
  GreensingerCenter,GreensingerRight,AstronomerLeft,AstronomerCenter,AstronomerRight,
  SharpshooterLeft,SharpshooterCenter,SharpshooterRight,GunsmithLeft,GunsmithCenter,
  GunsmithRight,MusketeerLeft,MusketeerCenter,MusketeerRight,OutriderLeft,
  OutriderCenter,OutriderRight,BombardierLeft,BombardierCenter,BombardierRight,
  ScattergunnerLeft,ScattergunnerCenter,ScattergunnerRight,RailgunnerLeft,RailgunnerCenter,
  RailgunnerRight,BowyerLeft,BowyerCenter,BowyerRight,SaboteurLeft,
  SaboteurCenter,SaboteurRight,DragoonLeft,DragoonCenter,DragoonRight,
  SwordmasterLeft,SwordmasterCenter,SwordmasterRight,ReaverLeft,ReaverCenter,
  ReaverRight,ShieldbearerLeft,ShieldbearerCenter,ShieldbearerRight,PitfighterLeft,
  PitfighterCenter,PitfighterRight,ExecutionerLeft,ExecutionerCenter,ExecutionerRight,
  WhipmasterLeft,WhipmasterCenter,WhipmasterRight,PikewardenLeft,PikewardenCenter,
  PikewardenRight,HammerhandLeft,HammerhandCenter,HammerhandRight,BladesingerLeft,
  BladesingerCenter,BladesingerRight,NightbladeLeft,NightbladeCenter,NightbladeRight,
  TacticianLeft,TacticianCenter,TacticianRight,ValkyrieLeft,ValkyrieCenter,
  ValkyrieRight,HarrierLeft,HarrierCenter,HarrierRight,WardenLeft,
  WardenCenter,WardenRight,FalconerLeft,FalconerCenter,FalconerRight,
  KennelmasterLeft,KennelmasterCenter,KennelmasterRight,ReefcallerLeft,ReefcallerCenter,
  ReefcallerRight,NestwardenLeft,NestwardenCenter,NestwardenRight,SwarmwrightLeft,
  SwarmwrightCenter,SwarmwrightRight,BeastbinderLeft,BeastbinderCenter,BeastbinderRight,
  SailmakerLeft,SailmakerCenter,SailmakerRight,StormwingLeft,StormwingCenter,
  StormwingRight,FiretailLeft,FiretailCenter,FiretailRight,VeilkeeperLeft,
  VeilkeeperCenter,VeilkeeperRight,SunweaverLeft,SunweaverCenter,SunweaverRight,
  TailwindLeft,TailwindCenter,TailwindRight,ApothecaryLeft,ApothecaryCenter,
  ApothecaryRight,ChaplainLeft,ChaplainCenter,ChaplainRight,AlchemistLeft,
  AlchemistCenter,AlchemistRight,OracleLeft,OracleCenter,OracleRight,
  RunesmithLeft,RunesmithCenter,RunesmithRight,DreamcallerLeft,DreamcallerCenter,
  DreamcallerRight,CartographerLeft,CartographerCenter,CartographerRight,MachinistLeft,
  MachinistCenter,MachinistRight,BombsmithLeft,BombsmithCenter,BombsmithRight,
  AutomatonLeft,AutomatonCenter,AutomatonRight,ClockmakerLeft,ClockmakerCenter,
  ClockmakerRight,ShipwrightLeft,ShipwrightCenter,ShipwrightRight,
#include "VocationSeasStrokes.inl"
  Count
 };
 struct FSkill
 {
  const char *Name="",*Guide="";
  FluxArts::FEvent First{},Second{};
  EStroke Stroke=EStroke::Count;
  int Step=-1;
  constexpr bool Valid()const{return Step>=0&&Step<FluxClasses::Steps&&Stroke>=EStroke::Rail&&Stroke<EStroke::Count&&First.Any()&&Second.Any();}
 };
 constexpr int Total=FluxArts::Count*FluxClasses::Steps;
 namespace Pairs
 {
  using A=FluxArts::EAction;
  using S=FluxArts::ESite;
  using M=EStroke;
  // Impact identifies a contact. Neither event is queued for a later
  // animation beat. Damage is a fraction, control uses seconds, range is
  // in metres, resources use whole units and timers are in seconds.
  constexpr FluxArts::FEvent Hit(S Where,A Action,float Amount){
   return {FluxArts::EBeat::Impact,Where,Action,Amount};
  }
  constexpr FSkill Cue(const char* Name,const char* Guide,FluxArts::FEvent First,FluxArts::FEvent Second){
   return {Name,Guide,First,Second,M::Count,-1};
  }
  struct FPage {FSkill Items[FluxClasses::Steps]{};};
  constexpr FPage Path(M Movement,FSkill One,FSkill Two,FSkill Three,FSkill Four,FSkill Five){
   FPage P{{One,Two,Three,Four,Five}};
   for(int I=0;I<FluxClasses::Steps;++I){P.Items[I].Stroke=Movement;P.Items[I].Step=I;}
   return P;
  }
  inline constexpr FPage Pages[]={
#include "VocationEchoes.inl"
#include "VocationSeasEchoes.inl"
  };
  inline constexpr FSkill Missing{};
  static_assert(int(M::Count)==FluxArts::Count&&sizeof(Pages)/sizeof(*Pages)==FluxArts::Count);
 }
 constexpr const FSkill& Skill(int Id,int Col,int Step){
  const int I=FluxArts::Icon(Id,Col);
  return I>=0&&Step>=0&&Step<FluxClasses::Steps?Pairs::Pages[I].Items[Step]:Pairs::Missing;
 }
}

// Hand-plotted half profiles, in branch order. A pair of moving ribs
// draws each profile. Control points are in ninths of the effect radius.
// The animation and its budgets are portable so coverage tests can sample
// the exact geometry used by the game without an Unreal scene.
namespace FluxEncore::Ink
{
 constexpr int Segments=6;
 struct FMark { int X,Y; };
 inline constexpr FMark Profiles[][Segments+1]={
  {{1,8},{1,4},{2,-5},{3,-9},{4,-5},{5,1},{5,8}}, // Rail
  {{0,8},{3,3},{7,9},{6,-2},{4,-6},{3,-2},{0,-7}}, // Crown
  {{0,2},{1,7},{6,4},{9,0},{5,-2},{2,-6},{0,-9}}, // Sickle
  {{0,9},{4,4},{6,2},{5,-3},{2,-5},{1,-1},{5,-7}}, // Loom
  {{0,6},{5,1},{3,-4},{0,-3},{3,0},{5,-4},{0,-9}}, // Knot
  {{0,-7},{3,-2},{8,1},{9,5},{4,5},{2,1},{0,8}}, // Wing
  {{0,6},{3,4},{5,2},{4,3},{0,-4},{5,-7},{8,-6}}, // Hook
  {{0,4},{3,1},{4,4},{6,-4},{7,-1},{9,-1},{8,2}}, // Pulse
  {{0,7},{4,4},{7,0},{6,-6},{2,-8},{2,-1},{5,2}}, // Coil
  {{0,-8},{2,-3},{4,5},{4,8},{8,4},{6,0},{6,-6}}, // Column
  {{0,3},{4,5},{7,4},{8,-1},{5,-5},{2,-6},{0,-2}}, // Orbit
  {{0,-6},{3,2},{2,5},{5,0},{6,9},{8,2},{8,-7}}, // Teeth
  {{0,-9},{5,-7},{6,0},{4,7},{4,1},{1,8},{0,2}}, // Torch
  {{0,-5},{2,1},{4,9},{8,8},{7,3},{7,-8},{4,-1}}, // Gate
  {{0,8},{3,4},{7,3},{4,1},{7,-4},{4,-2},{3,-9}}, // Fork
  {{0,-7},{2,-1},{1,1},{2,8},{5,4},{4,3},{8,2}}, // Shard
  {{0,8},{5,4},{4,0},{7,3},{6,-2},{2,-5},{0,-8}}, // Drill
  {{0,-9},{6,-4},{8,4},{5,5},{2,4},{1,8},{0,1}}, // Rampart
  {{0,5},{4,4},{6,0},{5,-5},{2,-6},{7,3},{9,8}}, // Dusk
  {{0,-6},{2,-3},{1,8},{4,4},{4,0},{7,3},{9,-4}}, // Wake
  {{0,-8},{2,1},{5,6},{7,5},{8,-3},{5,-2},{0,-4}}, // Fang
  {{0,4},{3,8},{8,7},{6,3},{3,-4},{0,-8},{8,-2}}, // Slash
  {{0,9},{4,3},{4,1},{1,0},{6,-4},{2,-3},{4,-9}}, // Rocket
  {{0,5},{2,9},{4,1},{6,6},{6,-6},{8,-2},{9,-7}}, // Claw
  {{0,8},{5,4},{3,0},{2,-5},{3,-8},{6,-5},{5,1}}, // Thread
  {{0,-8},{2,3},{7,5},{6,8},{4,1},{5,3},{7,-6}}, // Kite
  {{0,-6},{2,0},{4,2},{3,0},{7,9},{7,4},{9,4}}, // Briar
  {{0,7},{2,8},{5,6},{8,-3},{5,-2},{3,-6},{0,1}}, // Watch
  {{0,-7},{3,-3},{5,-8},{8,4},{6,7},{3,7},{0,3}}, // Arch
  {{0,8},{3,4},{7,1},{6,-4},{5,-1},{3,-8},{2,-4}}, // Ghost
  {{0,7},{8,4},{3,-1},{8,-3},{5,-4},{2,-1},{0,-8}}, // Glass
  {{0,-4},{2,8},{3,9},{3,3},{6,6},{5,0},{8,-4}}, // Feather
  {{0,7},{8,1},{0,-5},{3,-7},{6,2},{3,1},{2,-6}}, // Web
  {{0,9},{4,3},{7,3},{4,3},{3,0},{7,-4},{2,-6}}, // Radar
  {{0,5},{7,8},{7,3},{3,3},{4,-1},{8,-3},{6,-8}}, // Brace
  {{0,1},{2,3},{2,8},{6,3},{5,-4},{2,-7},{0,-8}}, // Magnet
  {{0,1},{7,5},{6,6},{9,2},{2,0},{3,-6},{0,-8}}, // Ricochet
  {{0,-5},{2,4},{4,8},{5,2},{8,5},{7,0},{8,-1}}, // Dawn
  {{0,8},{5,4},{7,3},{2,0},{8,-2},{3,-4},{0,-9}}, // Dervish
  {{0,-9},{1,-1},{4,8},{8,5},{8,-1},{5,-5},{1,0}}, // Leaf
  {{0,-8},{3,-2},{6,-4},{4,2},{8,7},{5,0},{3,9}}, // Thorn
  {{0,-7},{3,1},{6,6},{5,8},{3,1},{1,3},{0,8}}, // Bud
  {{0,-6},{2,1},{4,2},{3,8},{8,0},{5,1},{1,-6}}, // Peak
  {{0,-6},{1,9},{5,3},{4,2},{9,0},{6,-6},{0,2}}, // Lotus
  {{0,7},{5,2},{6,1},{2,0},{7,-6},{4,-6},{0,-3}}, // River
  {{0,1},{3,4},{3,-4},{4,9},{6,-5},{8,0},{9,1}}, // Beat
  {{0,9},{7,3},{5,4},{2,-4},{7,-8},{6,0},{5,-2}}, // Crystal
  {{0,-4},{1,3},{7,6},{8,1},{5,-2},{2,-4},{1,1}}, // Duet
  {{0,8},{7,7},{6,4},{2,-1},{5,-6},{8,-8},{0,-8}}, // Sand
  {{0,7},{2,8},{3,0},{6,3},{9,-1},{5,-2},{5,-7}}, // Cog
  {{0,4},{3,8},{8,4},{5,3},{7,-5},{3,-6},{0,-5}}, // Mirror
  {{0,-7},{4,-7},{2,1},{5,8},{8,2},{5,1},{4,-3}}, // Whistle
  {{0,7},{2,2},{6,5},{5,-1},{8,-5},{3,-2},{0,-9}}, // Talon
  {{0,-6},{1,1},{2,7},{5,1},{7,2},{8,-4},{4,-5}}, // Pack
  {{0,-7},{2,4},{7,8},{4,6},{4,-4},{8,-7},{6,-8}}, // Parry
  {{0,6},{7,4},{5,3},{4,-7},{2,-5},{3,1},{8,2}}, // Bolt
  {{0,9},{2,3},{6,5},{8,-4},{4,-6},{0,2},{5,-1}}, // Halo
  {{0,9},{5,7},{3,3},{8,2},{4,0},{6,-4},{0,-9}}, // Spark
  {{0,1},{2,6},{7,2},{9,1},{5,-4},{2,-3},{0,-8}}, // Storm
  {{0,9},{3,3},{1,7},{5,-4},{7,4},{6,1},{9,-8}}, // Spire
  {{0,-8},{5,-6},{7,1},{5,3},{7,8},{3,8},{0,1}}, // Forge
  {{0,9},{4,4},{4,2},{8,0},{3,-4},{2,-7},{1,-1}}, // Scale
  {{0,-8},{3,-6},{7,1},{5,-2},{4,8},{2,1},{0,9}}, // Cinder
  {{0,6},{6,9},{7,4},{1,0},{9,-4},{5,-7},{0,-6}}, // Prism
  {{0,9},{3,7},{3,1},{8,3},{7,-4},{4,0},{0,-9}}, // Fracture
  {{0,6},{8,5},{7,2},{4,2},{4,-4},{7,-2},{8,-8}}, // Floe
  {{0,-6},{7,6},{8,5},{6,0},{1,1},{4,-8},{6,-3}}, // Fuse
  {{0,8},{3,6},{2,8},{4,0},{8,-2},{5,-4},{1,-9}}, // Shell
  {{0,8},{7,5},{6,1},{2,0},{5,-4},{2,-7},{0,-4}}, // Collapse
  {{1,6},{4,3},{9,-1},{2,0},{8,-7},{9,-3},{7,2}}, // CorsairLeft
  {{0,2},{5,6},{6,3},{5,1},{9,-3},{1,-3},{2,-9}}, // CorsairCenter
  {{1,-6},{2,-2},{9,-7},{5,2},{9,6},{4,2},{0,7}}, // CorsairRight
  {{2,2},{5,8},{6,3},{8,-1},{1,1},{0,-4},{5,-5}}, // HydromancerLeft
  {{0,-8},{7,-7},{9,-3},{9,1},{4,5},{1,6},{0,9}}, // HydromancerCenter
  {{0,-2},{1,-4},{6,-2},{9,3},{5,6},{4,4},{1,0}}, // HydromancerRight
  {{2,-8},{2,-3},{0,2},{5,6},{6,1},{5,7},{0,6}}, // VolcanistLeft
  {{0,6},{4,6},{6,-6},{8,-4},{7,4},{0,5},{4,9}}, // VolcanistCenter
  {{2,-4},{3,-9},{7,-5},{5,1},{5,6},{5,9},{0,7}}, // VolcanistRight
  {{0,-9},{6,-4},{7,0},{0,3},{5,5},{7,4},{4,-1}}, // GalvanistLeft
  {{2,9},{5,6},{6,2},{4,4},{3,-7},{6,-6},{7,0}}, // GalvanistCenter
  {{2,-6},{6,-9},{8,-3},{8,2},{4,3},{2,7},{1,9}}, // GalvanistRight
  {{2,9},{4,6},{1,1},{8,-5},{6,-9},{3,-3},{0,-9}}, // SaltwrightLeft
  {{1,-9},{2,-3},{6,-7},{6,2},{9,7},{3,2},{3,9}}, // SaltwrightCenter
  {{0,9},{5,8},{9,2},{9,-5},{6,-9},{2,-6},{1,0}}, // SaltwrightRight
  {{2,8},{2,3},{8,-9},{9,-1},{6,2},{0,5},{3,9}}, // FirebrandLeft
  {{0,6},{5,6},{6,0},{3,5},{7,-3},{2,-2},{0,-6}}, // FirebrandCenter
  {{3,8},{7,5},{6,-3},{5,-8},{0,-6},{3,0},{1,3}}, // FirebrandRight
  {{0,9},{1,6},{9,-8},{9,-3},{6,3},{0,4},{2,9}}, // ThundererLeft
  {{3,-9},{4,-3},{0,-1},{6,5},{9,4},{5,7},{0,9}}, // ThundererCenter
  {{0,5},{2,8},{9,4},{3,4},{9,-4},{3,-1},{0,-6}}, // ThundererRight
  {{0,-4},{4,-9},{7,-6},{9,1},{6,6},{4,7},{0,7}}, // RainsingerLeft
  {{2,-8},{5,-3},{7,0},{3,5},{1,1},{5,-6},{9,8}}, // RainsingerCenter
  {{0,9},{7,9},{8,3},{6,-6},{2,-5},{3,-8},{1,-1}}, // RainsingerRight
  {{0,6},{5,7},{3,3},{0,-4},{3,-7},{5,-4},{5,5}}, // FurnacerLeft
  {{0,9},{6,7},{6,1},{0,0},{4,-9},{6,-7},{6,-2}}, // FurnacerCenter
  {{0,1},{2,-2},{7,-1},{7,5},{3,9},{4,6},{5,2}}, // FurnacerRight
  {{0,-9},{3,-2},{5,-7},{4,1},{7,8},{1,3},{0,6}}, // ArclighterLeft
  {{0,6},{1,9},{9,1},{3,5},{7,-7},{5,-2},{0,-6}}, // ArclighterCenter
  {{0,8},{7,7},{5,2},{8,-5},{4,-8},{0,-5},{5,-3}}, // ArclighterRight
  {{1,-7},{4,-8},{3,0},{0,1},{5,8},{9,5},{7,1}}, // HarpoonerLeft
  {{0,8},{4,8},{9,2},{9,-7},{6,-1},{3,-4},{1,-8}}, // HarpoonerCenter
  {{1,8},{4,4},{8,-3},{3,-9},{0,-6},{5,-4},{2,3}}, // HarpoonerRight
  {{0,-6},{7,-9},{8,-2},{5,3},{4,6},{4,9},{0,7}}, // KilnkeeperLeft
  {{0,4},{4,7},{9,2},{6,-1},{4,4},{0,-3},{5,-9}}, // KilnkeeperCenter
  {{2,-7},{0,-3},{5,-5},{3,-1},{9,4},{5,4},{1,7}}, // KilnkeeperRight
  {{0,-6},{2,-2},{6,-5},{4,0},{2,2},{3,6},{1,7}}, // SkybreakerLeft
  {{0,1},{4,-5},{6,0},{9,5},{7,9},{0,4},{3,4}}, // SkybreakerCenter
  {{0,4},{2,8},{7,4},{3,1},{9,-5},{2,-4},{1,-6}}, // SkybreakerRight
  {{0,6},{4,2},{7,-1},{2,-7},{0,-5},{4,-2},{3,3}}, // MistwalkerLeft
  {{0,6},{3,9},{6,0},{6,4},{9,-6},{1,-4},{3,-6}}, // MistwalkerCenter
  {{0,8},{3,9},{8,3},{9,-3},{5,0},{5,-6},{0,-7}}, // MistwalkerRight
  {{0,9},{3,7},{4,0},{7,-3},{9,-7},{4,-5},{2,-8}}, // GlassblowerLeft
  {{0,2},{2,-4},{6,-4},{7,4},{6,9},{3,6},{3,2}}, // GlassblowerCenter
  {{3,-6},{1,1},{6,-5},{2,2},{7,7},{4,4},{0,9}}, // GlassblowerRight
  {{0,9},{1,4},{3,2},{1,-5},{3,-9},{7,-4},{5,9}}, // AuroristLeft
  {{3,-9},{7,-6},{7,-2},{4,4},{0,1},{3,-4},{7,4}}, // AuroristCenter
  {{0,6},{7,7},{7,2},{8,-4},{4,-7},{0,-6},{2,-1}}, // AuroristRight
  {{0,-3},{4,-1},{6,-8},{7,-1},{1,3},{4,4},{0,7}}, // UndertakerLeft
  {{0,5},{4,8},{7,3},{8,-5},{3,-1},{3,-4},{1,-7}}, // UndertakerCenter
  {{0,0},{2,5},{7,2},{5,-2},{1,4},{0,-3},{7,-5}}, // UndertakerRight
  {{2,2},{1,6},{7,0},{3,2},{8,-7},{1,-3},{0,-9}}, // CoalrunnerLeft
  {{0,9},{5,8},{1,2},{0,-6},{5,-9},{4,-5},{5,5}}, // CoalrunnerCenter
  {{0,9},{5,7},{8,1},{5,-2},{5,-7},{2,-5},{4,-1}}, // CoalrunnerRight
  {{0,-9},{7,-7},{4,-4},{0,4},{3,8},{7,6},{5,0}}, // ConduitLeft
  {{0,7},{4,1},{6,0},{3,-1},{5,-9},{9,-3},{7,1}}, // ConduitCenter
  {{0,-9},{3,-2},{7,-7},{3,2},{8,7},{1,3},{0,9}}, // ConduitRight
  {{0,0},{6,8},{8,3},{7,0},{1,4},{1,-4},{5,-7}}, // TidekeeperLeft
  {{3,7},{5,4},{6,-1},{5,-6},{0,-2},{5,-3},{3,1}}, // TidekeeperCenter
  {{1,8},{8,7},{9,4},{6,-6},{2,-5},{2,-9},{3,-1}}, // TidekeeperRight
  {{2,-3},{5,-2},{6,-9},{5,2},{4,0},{1,5},{0,9}}, // AshspeakerLeft
  {{0,-8},{4,-6},{0,-1},{4,3},{8,2},{7,7},{3,7}}, // AshspeakerCenter
  {{0,-8},{8,-4},{9,-2},{5,2},{2,5},{5,-5},{8,4}}, // AshspeakerRight
  {{1,9},{4,7},{2,4},{0,-4},{2,-9},{3,-7},{5,8}}, // RailweaverLeft
  {{3,7},{5,9},{7,1},{8,-4},{5,-5},{0,-9},{5,0}}, // RailweaverCenter
  {{1,9},{2,5},{5,3},{5,-2},{7,-8},{9,-5},{5,-1}}, // RailweaverRight
  {{0,-7},{6,-8},{8,-2},{6,0},{7,5},{5,6},{2,9}}, // RimeguardLeft
  {{0,9},{3,9},{9,4},{6,-5},{4,2},{4,-6},{0,-5}}, // RimeguardCenter
  {{3,-8},{2,0},{6,-3},{3,3},{9,8},{3,4},{0,9}}, // RimeguardRight
  {{0,-6},{3,-9},{6,-2},{8,1},{5,4},{2,6},{0,9}}, // GreensingerLeft
  {{0,-7},{7,-4},{5,-2},{0,4},{5,5},{9,4},{7,1}}, // GreensingerCenter
  {{0,-9},{1,-2},{5,-7},{3,2},{7,4},{3,6},{1,9}}, // GreensingerRight
  {{3,-7},{6,-2},{9,-1},{5,3},{0,3},{1,-5},{9,8}}, // AstronomerLeft
  {{1,7},{4,4},{5,-1},{4,-5},{0,-4},{6,0},{3,2}}, // AstronomerCenter
  {{0,-9},{1,-6},{1,-1},{3,2},{6,2},{7,7},{0,7}}, // AstronomerRight
  {{0,6},{4,5},{1,3},{0,-6},{4,-9},{3,-6},{6,5}}, // SharpshooterLeft
  {{2,8},{3,5},{7,2},{1,-2},{6,-5},{8,-4},{3,1}}, // SharpshooterCenter
  {{0,-5},{2,-3},{9,-8},{4,0},{1,3},{2,7},{0,8}}, // SharpshooterRight
  {{0,9},{3,6},{5,3},{2,1},{2,-7},{3,-9},{8,-1}}, // GunsmithLeft
  {{1,7},{3,5},{0,1},{2,-4},{3,-9},{6,-5},{7,8}}, // GunsmithCenter
  {{0,4},{3,5},{8,2},{6,5},{7,-6},{3,-2},{0,-8}}, // GunsmithRight
  {{2,9},{3,4},{0,4},{3,-6},{3,-9},{6,-6},{6,5}}, // MusketeerLeft
  {{0,7},{2,5},{6,-8},{9,-3},{7,2},{1,5},{5,9}}, // MusketeerCenter
  {{1,-7},{5,-2},{9,-6},{6,-1},{3,1},{3,6},{0,6}}, // MusketeerRight
  {{3,-9},{7,-2},{9,0},{6,1},{2,3},{4,-3},{8,7}}, // OutriderLeft
  {{3,6},{7,5},{9,-3},{2,-7},{1,-5},{4,-4},{4,1}}, // OutriderCenter
  {{0,6},{3,5},{9,3},{5,0},{4,-7},{9,-3},{4,1}}, // OutriderRight
  {{1,-9},{2,-6},{1,-1},{3,2},{8,1},{4,7},{0,8}}, // BombardierLeft
  {{0,9},{6,7},{5,4},{1,3},{2,-8},{6,-6},{5,2}}, // BombardierCenter
  {{0,-9},{2,-4},{7,-3},{4,3},{9,7},{3,5},{0,9}}, // BombardierRight
  {{0,6},{2,5},{2,2},{4,-6},{3,-9},{7,-8},{5,9}}, // ScattergunnerLeft
  {{0,6},{1,1},{7,3},{4,-1},{7,-5},{9,-3},{6,-1}}, // ScattergunnerCenter
  {{0,8},{5,5},{3,2},{5,-6},{9,-8},{2,-5},{2,-9}}, // ScattergunnerRight
  {{3,9},{8,9},{8,3},{6,-5},{2,-7},{1,-9},{2,-2}}, // RailgunnerLeft
  {{3,-6},{3,0},{7,-6},{4,2},{8,4},{5,2},{0,7}}, // RailgunnerCenter
  {{1,0},{5,7},{9,5},{5,-1},{1,2},{0,-6},{5,-7}}, // RailgunnerRight
  {{2,9},{2,5},{3,3},{1,-6},{4,-8},{4,-4},{7,5}}, // BowyerLeft
  {{0,-6},{4,-8},{3,-3},{0,2},{5,7},{9,4},{5,0}}, // BowyerCenter
  {{0,-4},{3,-2},{8,-5},{5,-1},{5,2},{0,4},{2,7}}, // BowyerRight
  {{2,-9},{1,0},{7,-5},{5,3},{7,6},{3,2},{1,8}}, // SaboteurLeft
  {{0,5},{2,9},{8,4},{7,-3},{6,0},{2,-4},{0,-9}}, // SaboteurCenter
  {{2,5},{7,2},{7,-5},{4,-5},{1,-6},{3,-3},{1,4}}, // SaboteurRight
  {{1,5},{4,7},{7,3},{3,5},{7,-5},{4,-4},{3,-9}}, // DragoonLeft
  {{0,5},{3,5},{6,-7},{8,-4},{6,4},{0,4},{5,9}}, // DragoonCenter
  {{1,6},{5,3},{7,-5},{3,-9},{1,-5},{3,-2},{0,2}}, // DragoonRight
  {{1,8},{4,6},{5,-6},{8,-5},{5,2},{2,4},{5,6}}, // SwordmasterLeft
  {{0,9},{1,3},{4,0},{6,-4},{9,-9},{6,-6},{0,-8}}, // SwordmasterCenter
  {{3,-9},{6,-3},{9,-2},{6,5},{2,5},{1,-4},{7,8}}, // SwordmasterRight
  {{0,9},{5,4},{6,-8},{8,-3},{3,4},{0,4},{3,7}}, // ReaverLeft
  {{0,2},{5,9},{9,1},{3,3},{6,-3},{3,-2},{3,-9}}, // ReaverCenter
  {{0,-7},{3,1},{8,-7},{6,2},{7,7},{5,4},{3,9}}, // ReaverRight
  {{0,-6},{7,-9},{9,-4},{9,1},{4,4},{2,8},{0,9}}, // ShieldbearerLeft
  {{0,2},{1,9},{9,2},{3,4},{8,-4},{1,-2},{3,-5}}, // ShieldbearerCenter
  {{0,9},{2,3},{3,-1},{6,-6},{9,-8},{4,-5},{2,-8}}, // ShieldbearerRight
  {{0,7},{4,6},{7,-6},{8,-3},{7,3},{1,3},{2,9}}, // PitfighterLeft
  {{0,5},{3,5},{5,0},{3,3},{8,-4},{5,-2},{0,-8}}, // PitfighterCenter
  {{3,9},{6,8},{6,2},{5,-2},{5,-7},{1,-6},{4,-2}}, // PitfighterRight
  {{0,8},{3,4},{9,-7},{9,-3},{7,0},{3,6},{4,8}}, // ExecutionerLeft
  {{0,-7},{4,-4},{7,-4},{0,4},{5,8},{8,4},{8,-1}}, // ExecutionerCenter
  {{2,-8},{3,-6},{0,1},{6,3},{8,1},{6,8},{1,8}}, // ExecutionerRight
  {{0,7},{5,5},{7,-7},{9,-2},{7,2},{2,5},{3,9}}, // WhipmasterLeft
  {{3,-5},{7,-6},{6,0},{0,1},{4,5},{9,7},{6,2}}, // WhipmasterCenter
  {{2,8},{6,2},{9,-2},{5,-5},{2,-4},{6,-3},{4,3}}, // WhipmasterRight
  {{2,8},{6,6},{8,3},{8,-3},{6,-9},{0,-7},{1,0}}, // PikewardenLeft
  {{0,8},{2,6},{3,1},{6,-4},{6,-8},{2,-5},{0,-9}}, // PikewardenCenter
  {{0,5},{5,7},{7,1},{6,-5},{2,3},{3,-5},{2,-8}}, // PikewardenRight
  {{2,-9},{1,-3},{3,3},{6,6},{6,1},{4,7},{3,9}}, // HammerhandLeft
  {{3,-8},{4,0},{6,-5},{3,2},{7,4},{3,6},{3,9}}, // HammerhandCenter
  {{0,9},{5,7},{3,-1},{7,-4},{6,-7},{6,-4},{1,-9}}, // HammerhandRight
  {{1,-6},{5,-3},{7,-2},{7,2},{0,1},{5,-6},{9,6}}, // BladesingerLeft
  {{1,7},{2,4},{7,-9},{9,-4},{4,2},{3,4},{1,9}}, // BladesingerCenter
  {{1,2},{4,-2},{7,-3},{9,5},{5,5},{2,6},{4,1}}, // BladesingerRight
  {{2,9},{1,5},{3,2},{4,-8},{2,-7},{7,-7},{5,7}}, // NightbladeLeft
  {{0,6},{5,7},{9,5},{7,-7},{5,-1},{3,-3},{0,-8}}, // NightbladeCenter
  {{0,-7},{4,-3},{9,-8},{6,0},{4,2},{3,8},{1,6}}, // NightbladeRight
  {{0,9},{6,8},{6,3},{1,1},{1,-9},{3,-7},{5,1}}, // TacticianLeft
  {{0,-8},{3,-9},{6,-4},{5,2},{7,7},{5,5},{1,9}}, // TacticianCenter
  {{1,6},{8,8},{9,5},{7,-4},{6,-8},{1,-7},{3,-3}}, // TacticianRight
  {{1,7},{3,6},{1,3},{0,-5},{1,-8},{6,-8},{8,5}}, // ValkyrieLeft
  {{0,-7},{6,-8},{6,-2},{8,1},{6,6},{5,8},{1,7}}, // ValkyrieCenter
  {{1,6},{3,8},{8,4},{4,5},{9,-7},{3,-2},{0,-9}}, // ValkyrieRight
  {{2,9},{3,6},{3,3},{0,-5},{4,-8},{3,-6},{6,9}}, // HarrierLeft
  {{0,5},{4,6},{8,1},{5,4},{9,-3},{3,-2},{3,-8}}, // HarrierCenter
  {{0,-9},{6,-8},{6,0},{0,3},{1,7},{6,5},{8,3}}, // HarrierRight
  {{0,9},{4,4},{6,5},{1,3},{2,-9},{5,-9},{6,0}}, // WardenLeft
  {{2,-4},{7,-6},{9,-3},{6,0},{7,5},{4,9},{1,9}}, // WardenCenter
  {{0,8},{2,6},{0,0},{5,-5},{9,-8},{2,-6},{0,-9}}, // WardenRight
  {{2,-4},{5,-1},{8,-8},{4,-2},{3,2},{0,5},{0,9}}, // FalconerLeft
  {{2,-5},{3,-7},{4,-3},{2,4},{5,7},{8,6},{6,0}}, // FalconerCenter
  {{3,8},{4,1},{9,-5},{2,-5},{0,-2},{6,-4},{0,3}}, // FalconerRight
  {{2,-5},{3,-2},{9,-6},{4,-1},{1,2},{2,4},{0,8}}, // KennelmasterLeft
  {{0,8},{3,9},{7,1},{8,-7},{3,1},{5,-3},{0,-7}}, // KennelmasterCenter
  {{1,4},{4,5},{8,1},{4,2},{9,-3},{5,-2},{3,-5}}, // KennelmasterRight
  {{0,-6},{5,-4},{7,-5},{7,2},{1,0},{4,6},{0,6}}, // ReefcallerLeft
  {{0,0},{4,6},{9,3},{4,-1},{2,1},{3,-6},{7,-7}}, // ReefcallerCenter
  {{0,-8},{5,-9},{9,-4},{9,0},{7,4},{2,9},{1,7}}, // ReefcallerRight
  {{2,-5},{5,-2},{6,-8},{8,-2},{4,1},{2,8},{0,9}}, // NestwardenLeft
  {{1,-4},{3,-7},{7,-5},{9,1},{4,4},{2,7},{0,9}}, // NestwardenCenter
  {{1,9},{3,5},{5,1},{1,0},{1,-6},{3,-8},{8,-2}}, // NestwardenRight
  {{0,9},{6,6},{6,3},{4,4},{3,-8},{2,-6},{9,0}}, // SwarmwrightLeft
  {{1,-7},{2,-3},{7,-7},{5,0},{2,3},{2,7},{0,6}}, // SwarmwrightCenter
  {{2,0},{2,-3},{8,-3},{7,6},{6,8},{2,7},{5,1}}, // SwarmwrightRight
  {{0,-9},{6,-5},{4,-1},{1,0},{3,8},{8,7},{5,3}}, // BeastbinderLeft
  {{0,-5},{3,-3},{8,-8},{7,-2},{3,1},{4,6},{0,9}}, // BeastbinderCenter
  {{3,4},{8,3},{5,-3},{4,-8},{3,-4},{7,-1},{0,4}}, // BeastbinderRight
  {{1,5},{1,8},{7,0},{3,4},{9,-7},{4,-2},{2,-7}}, // SailmakerLeft
  {{1,-6},{5,-8},{3,-3},{2,1},{4,7},{5,5},{8,0}}, // SailmakerCenter
  {{0,-1},{3,-2},{5,-4},{9,6},{3,8},{2,3},{5,1}}, // SailmakerRight
  {{3,-9},{8,-5},{7,0},{4,4},{0,2},{2,-5},{6,6}}, // StormwingLeft
  {{2,6},{5,8},{9,3},{7,-2},{5,-8},{2,-6},{3,-2}}, // StormwingCenter
  {{0,6},{4,1},{7,-5},{2,-8},{2,-3},{5,0},{3,3}}, // StormwingRight
  {{2,-7},{6,-1},{8,-6},{7,-2},{2,2},{2,8},{0,6}}, // FiretailLeft
  {{1,-5},{5,-7},{9,-6},{9,0},{4,7},{2,5},{2,9}}, // FiretailCenter
  {{4,6},{7,3},{5,-5},{2,-8},{0,-5},{4,-4},{4,3}}, // FiretailRight
  {{0,7},{7,4},{5,-5},{2,-9},{2,-3},{5,-2},{4,2}}, // VeilkeeperLeft
  {{2,-9},{5,-4},{9,0},{3,2},{1,5},{5,-6},{7,8}}, // VeilkeeperCenter
  {{2,3},{4,4},{8,4},{7,0},{3,2},{0,-6},{3,-6}}, // VeilkeeperRight
  {{2,-5},{6,-9},{9,-2},{7,2},{4,3},{4,6},{0,9}}, // SunweaverLeft
  {{2,9},{7,6},{9,4},{6,-6},{3,-7},{2,-5},{3,-1}}, // SunweaverCenter
  {{0,0},{4,-3},{5,-1},{9,3},{6,5},{3,6},{4,1}}, // SunweaverRight
  {{0,4},{2,6},{6,1},{3,5},{7,-4},{5,-1},{0,-8}}, // TailwindLeft
  {{3,-9},{8,-6},{8,1},{4,1},{1,1},{1,-2},{5,8}}, // TailwindCenter
  {{1,6},{2,9},{9,4},{9,-3},{4,1},{3,-2},{0,-6}}, // TailwindRight
  {{2,4},{6,5},{8,6},{4,-3},{0,3},{0,-4},{3,-8}}, // ApothecaryLeft
  {{0,-7},{3,-7},{7,-5},{5,1},{7,3},{5,5},{1,8}}, // ApothecaryCenter
  {{0,-8},{4,-3},{9,-3},{5,1},{9,5},{5,4},{0,9}}, // ApothecaryRight
  {{2,-6},{6,-6},{9,-4},{9,-1},{3,7},{4,9},{2,7}}, // ChaplainLeft
  {{3,6},{7,9},{9,5},{8,-6},{5,-5},{0,-6},{1,-2}}, // ChaplainCenter
  {{1,3},{6,8},{9,6},{8,-2},{2,0},{0,-2},{6,-7}}, // ChaplainRight
  {{2,2},{6,7},{8,6},{5,-2},{3,2},{1,-6},{7,-7}}, // AlchemistLeft
  {{2,9},{3,5},{9,1},{2,-4},{6,-5},{8,-3},{4,-1}}, // AlchemistCenter
  {{0,-6},{2,-4},{5,-4},{5,1},{9,6},{2,3},{0,7}}, // AlchemistRight
  {{0,8},{5,6},{7,2},{7,-4},{4,-5},{3,-9},{3,0}}, // OracleLeft
  {{4,7},{6,5},{6,-5},{1,-8},{0,-3},{4,-1},{0,3}}, // OracleCenter
  {{3,-9},{2,-5},{0,2},{2,4},{8,1},{7,9},{1,6}}, // OracleRight
  {{2,5},{5,3},{9,-8},{9,-5},{5,4},{0,5},{5,7}}, // RunesmithLeft
  {{2,-8},{3,-2},{7,-5},{2,0},{8,5},{1,2},{1,9}}, // RunesmithCenter
  {{0,-4},{6,-9},{9,-2},{9,2},{3,7},{4,9},{0,7}}, // RunesmithRight
  {{1,4},{4,5},{9,2},{4,0},{1,1},{0,-6},{5,-8}}, // DreamcallerLeft
  {{0,2},{0,-2},{7,-3},{9,6},{3,9},{2,5},{1,3}}, // DreamcallerCenter
  {{0,9},{3,7},{6,1},{7,-3},{2,1},{3,-3},{0,-9}}, // DreamcallerRight
  {{2,8},{5,2},{8,-2},{4,-6},{0,-4},{7,-3},{0,0}}, // CartographerLeft
  {{0,7},{6,9},{7,4},{8,-2},{4,-7},{0,-5},{4,-2}}, // CartographerCenter
  {{2,-8},{6,-7},{6,-4},{0,0},{1,8},{9,3},{4,-1}}, // CartographerRight
  {{1,9},{7,6},{6,4},{0,3},{0,-9},{4,-9},{7,-1}}, // MachinistLeft
  {{1,-7},{3,-3},{9,-7},{7,1},{5,4},{3,6},{0,6}}, // MachinistCenter
  {{0,2},{0,-1},{8,-4},{8,3},{7,9},{4,6},{2,1}}, // MachinistRight
  {{0,-9},{2,0},{9,-7},{7,-1},{9,7},{5,3},{2,7}}, // BombsmithLeft
  {{1,7},{5,4},{3,3},{7,-6},{7,-9},{2,-5},{0,-6}}, // BombsmithCenter
  {{1,-9},{2,-1},{6,-5},{4,-1},{8,5},{2,6},{2,9}}, // BombsmithRight
  {{1,7},{4,8},{7,2},{2,4},{3,-8},{6,-9},{7,1}}, // AutomatonLeft
  {{3,-9},{5,-5},{9,0},{6,2},{3,5},{1,-2},{6,4}}, // AutomatonCenter
  {{1,6},{4,4},{9,-9},{8,-5},{4,2},{1,5},{3,9}}, // AutomatonRight
  {{2,8},{6,5},{7,-3},{5,-8},{2,-6},{5,-2},{3,2}}, // ClockmakerLeft
  {{3,-7},{5,-5},{7,-1},{5,5},{0,2},{3,-3},{8,4}}, // ClockmakerCenter
  {{2,6},{3,8},{7,4},{9,-6},{3,-1},{2,-5},{0,-6}}, // ClockmakerRight
  {{0,8},{5,7},{3,5},{1,4},{2,-9},{5,-6},{5,-2}}, // ShipwrightLeft
  {{2,-6},{5,-4},{9,-9},{4,-1},{2,2},{0,6},{2,8}}, // ShipwrightCenter
  {{0,-8},{3,-1},{6,-3},{4,1},{9,7},{4,3},{0,7}}, // ShipwrightRight
#include "VocationSeasProfiles.inl"
 };
 static_assert(sizeof(Profiles)/sizeof(*Profiles)==int(EStroke::Count));
 struct FVertex { double X=0,Y=0,Z=0; };
 struct FLine
 {
  FVertex Begin,End,Travel;
  float Life=0,Width=0,Spin=0;
 };
 constexpr FVertex Vertex(const FSkill& Skill,int Side,int Index)
 {
  if(!Skill.Valid()||Index<0||Index>Segments||(Side!=1&&Side!=-1))return {};
  const auto Mark=Profiles[int(Skill.Stroke)][Index];
  const double X=Side*Mark.X/9.,Y=Mark.Y/9.;
  const double T=Index/double(Segments),A=T*2.-1.;
  // The five motions trace a rising pair, cross at the eye, fold inwards,
  // sweep in an S and finally open into a deep, tilted fan.
  switch(Skill.Step)
  {
   case 0:return {X*.86,Y*.82,.14*A};
   case 1:return {X*.77-Y*.26,Y*.88+X*.18,Side*.24*A};
   case 2:return {X*(.57+.36*T),Y*.84+Side*.11,.46*(1.-A*A)-.24};
   case 3:return {X*.91+.31*A*(1.-A*A),Y*.78-X*.26,-.36*X};
   case 4:return {X*.89+Y*.22,Y*.89-X*.24,A*.44};
   default:return {};
  }
 }
 constexpr FLine Segment(const FSkill& Skill,int Side,int Index)
 {
  FLine Line{};
  if(!Skill.Valid()||Index<0||Index>=Segments||(Side!=1&&Side!=-1))return Line;
  Line.Begin=Vertex(Skill,Side,Index);
  Line.End=Vertex(Skill,Side,Index+1);
  const double X=(Line.Begin.X+Line.End.X)*.5,Y=(Line.Begin.Y+Line.End.Y)*.5;
  const double Lead=(Index+.5)/Segments;
  // Travel is a displacement over the stroke lifetime. Caster boons
  // rise. A launched shot travels away. Pull and return collapse inward.
  const auto Kind=Side>0?Skill.Second.Action:Skill.First.Action;
  const bool Inward=Kind==FluxArts::EAction::Pull||Kind==FluxArts::EAction::Return;
  const bool Gain=Kind>=FluxArts::EAction::Heal;
  const double Push=Inward?-.46:Gain?.09:.25;
  const double Up=Gain?.53:.13;
  switch(Skill.Step)
  {
   case 0:Line.Travel={Push*X,Y*Push+Up,.13*Lead};break;
   case 1:Line.Travel={-.31*Side+Push*X,Up+.24*Y,.19};break;
   case 2:Line.Travel={-X*.37,Up+.18*Y,-.12*Lead};break;
   case 3:Line.Travel={.34*Y+Push*X,Up-.34*X,.2*Side};break;
   case 4:Line.Travel={.26*Side+Push*X,Up+.34*Y,.29*Lead};break;
   default:return {};
  }
  Line.Life=float(.157+.115*Lead+.018*Skill.Step);
  Line.Width=float(.045+.028*Lead+.004*Skill.Step);
  Line.Spin=float(Side*(Skill.Step==3?59.:Skill.Step==4?32.:0.));
  return Line;
 }
}
