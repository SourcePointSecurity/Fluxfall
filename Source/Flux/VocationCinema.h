#pragma once
#include "VocationRules.h"
#include <cstddef>
#include <string_view>

// The viewer drives one short, seekable 3D rehearsal. Only catalog data and
// a frame number go in. There is no access to the game world, audio or save.
namespace CallingCinema
{
 namespace C=FluxClasses;
 inline constexpr int Width=1280,Height=720,Frames=84,Hz=18,Cue=44;
 inline constexpr int TileWidth=640,TileHeight=360;
 inline constexpr std::size_t TileBytes=TileWidth*TileHeight*4;
 inline constexpr std::size_t Bytes=Width*Height*4;
 enum class ETrack {Missing,Power,Path,Form,Skill,Echo};
 struct FTake
 {
  ETrack Track=ETrack::Missing;
  int Id=-1,Col=-1,Variant=-1;
  constexpr bool Valid()const{
   if(!C::Extended(Id))return false;
   if(Track==ETrack::Power)return Col<0&&Variant<0;
   if(Col<0||Col>=C::Cols)return false;
   switch(Track){
    case ETrack::Path:return Variant==0;
    case ETrack::Form:return Variant==1||Variant==2;
    case ETrack::Skill:return Variant>=0&&Variant<C::Rows;
    case ETrack::Echo:return Variant>=0&&Variant<C::Steps;
    default:return false;
   }
  }
 };
 constexpr FTake Find(std::string_view Key){
  if(Key.size()<6||Key.size()>9)return {};
  struct FGroup {std::string_view Tag;ETrack Track;int Digits,Stride;};
  constexpr FGroup Groups[]={
   {"power",ETrack::Power,2,1},{"path",ETrack::Path,2,C::Cols},
   {"form",ETrack::Form,3,2*C::Cols},{"skill",ETrack::Skill,3,C::Nodes},
   {"echo",ETrack::Echo,3,C::Steps*C::Cols}
  };
  for(const auto& Group:Groups){
   if(Key.substr(0,Group.Tag.size())!=Group.Tag)continue;
   const auto Tail=Key.substr(Group.Tag.size());
   if(int(Tail.size())<Group.Digits||(int(Tail.size())>Group.Digits&&Tail[0]=='0'))return {};
   int Index=0;
   for(const char Value:Tail){
    if(Value<'0'||Value>'9')return {};
    Index=Index*10+Value-'0';
   }
   const int Id=Index/Group.Stride,N=Index%Group.Stride;
   if(!C::Extended(Id))return {};
   if(Group.Track==ETrack::Power)return {Group.Track,Id,-1,-1};
   if(Group.Track==ETrack::Form)return {Group.Track,Id,N/2,N%2+1};
   return {Group.Track,Id,N%C::Cols,N/C::Cols};
  }
  return {};
 }
 static_assert(Find("power23").Valid()&&!Find("power22").Valid());
 static_assert(Find("path287").Id==95&&Find("skill1727").Variant==5&&Find("echo1439").Variant==4);
 bool Render(FTake Take,int Frame,void* BGRA,std::size_t Count);
}
