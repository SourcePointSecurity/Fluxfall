#pragma once
// The room fixes this reference at entry. Rewards, gear and ongoing
// damage never change it. A level of zero preserves ordinary encounters.
namespace WatchPace
{
constexpr float Envelope(float Natural,float Low,float High)
{
 return Natural<Low?Low:Natural>High?High:Natural;
}
constexpr float Enemy(int Level,float Base,float Natural)
{
 if(Level<=0||Base<=0||Natural<=0)return Natural;
 const float AtLevel=Base*(1.f+.035f*(Level-1));
 return Envelope(Natural,.72f*AtLevel,1.02f*AtLevel);
}
constexpr float Incoming(int Level,float Natural)
{
 if(Level<=0||Natural<=0)return Natural;
 const float Body=100.f+4.f*(Level-1);
 return Envelope(Natural,.0054f*Body,.01032f*Body);
}
}
