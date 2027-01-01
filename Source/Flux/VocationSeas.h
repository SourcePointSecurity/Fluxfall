#pragma once
// Independent per-branch chain. A held button never advances a stage on its
// own. The normal art clock owns expiry and the original cooldown.
namespace FluxSeas
{
 constexpr int First=96,Count=24,FirstPath=First*3,Paths=Count*3;
 constexpr bool Active(int Role){return Role>=First&&Role<First+Count;}
 constexpr bool Path(int Icon){return Icon>=FirstPath&&Icon<FirstPath+Paths;}
 enum class EStep:int {Cross,Volley,Orbit,Shield,Pillar,Wake,Spray,Tow,Mend,Lance,Crush,Chain,Count};
 using D=EStep;
 struct FChain {
  const char* Second;
  D Action;
  const char* Third;
  D End;
  constexpr const char* Title(int Index)const{return Index==0?Second:Index==1?Third:"";}
  constexpr D Move(int Index)const{return Index==0?Action:Index==1?End:D::Count;}
 };
 inline constexpr FChain Combos[]={
#include "VocationSeasCombos.inl"
 };
 inline constexpr FChain None{"",D::Count,"",D::Count};
 static_assert(sizeof(Combos)/sizeof(*Combos)==Paths);
 constexpr const FChain& Read(int Icon){return Path(Icon)?Combos[Icon-FirstPath]:None;}
 constexpr int Sound(int Icon,int Index){
  return Path(Icon)&&(Index==0||Index==1)?3096+2*(Icon-FirstPath)+Index:-1;
 }
 constexpr const char* Effect(D Move){
  switch(Move){
   case D::Cross:return "Cut across the target twice";
   case D::Volley:return "Fire a three-way spread";
   case D::Orbit:return "Spin a ring around yourself";
   case D::Shield:return "Block bolts and repel a rush";
   case D::Pillar:return "Launch a focused pillar";
   case D::Wake:return "Fire back down your trail";
   case D::Spray:return "Soak a cone of targets";
   case D::Tow:return "Reel in a distant foe";
   case D::Mend:return "Heal and release a pulse";
   case D::Lance:return "Pierce a long line";
   case D::Crush:return "Collapse a marked area";
   case D::Chain:return "Jump to three targets";
   default:return "";
  }
 }
 constexpr bool Catalogue(){
  for(int I=0;I<Paths;++I){
   const auto& C=Combos[I];
   if(!C.Second[0]||!C.Third[0]||!Effect(C.Action)[0]||!Effect(C.End)[0]||C.Action==C.End)return false;
  }
  return true;
 }
 static_assert(Catalogue()&&Sound(288,0)==3096&&Sound(359,1)==3239);

 // Sample the same normalized time as the 3D rehearsal, including when
 // stepping backward or seeking from a paused reduced-motion preview.
 inline constexpr float ReplyAt=.465f,FinishAt=.70f,ShowFor=.235f;
 constexpr int Rehearsal(float Time){return Time<ReplyAt?0:Time<FinishAt?1:2;}
 constexpr int PreviewStep(int Icon,int Frame,int Frames){
  return Path(Icon)&&Frames>1&&Frame>=0&&Frame<Frames?
   Rehearsal(float(Frame)/float(Frames-1)):-1;
 }
 inline constexpr float Recovery=.28f;
 // Tenths round up so a still-open window cannot read 0.0 seconds.
 constexpr int Remaining(float Seconds){
  if(!(Seconds>0.f))return 0;
  if(Seconds>=99.9f)return 999;
  const int Whole=int(Seconds*10.f);
  return Whole+int(float(Whole)*.1f<Seconds);
 }
 struct FOffer
 {
  int Press=0,Left=0,Wait=0;
  bool Finisher=false,Charged=false;
  constexpr bool Pending()const{return Press==2||Press==3;}
  constexpr bool Ready()const{return Pending()&&Wait==0;}
  constexpr bool ReplyOnly()const{return Press==2&&!Finisher;}
 };
 struct FWindow
 {
  int Done=0;
  float Next=.18f;
  bool Charged=false;
  constexpr bool Open(int Icon,float Elapsed,float TimeLimit)const{
   return Path(Icon)&&Done<2&&Elapsed>=Next&&Elapsed<TimeLimit;
  }
  constexpr int Spend(int Icon,float Elapsed,float TimeLimit){
   if(!Open(Icon,Elapsed,TimeLimit))return -1;
   Next=Elapsed+Recovery;
   return Done++;
  }
  constexpr FOffer Offer(int Icon,float Elapsed,float Limit)const{
   if(!Path(Icon)||Done<0||Done>=2||!(Elapsed>=0.f&&Elapsed<Limit&&Next<Limit))return {};
   const float FirstLegal=Next>Elapsed?Next:Elapsed;
   return {2+Done,Remaining(Limit-Elapsed),Remaining(Next-Elapsed),
    Done==1||FirstLegal+Recovery<Limit,Done==1&&Charged};
  }
  constexpr void Contact(int Step,int Hits){if(Step==0&&Done==1)Charged=Hits>0;}
  constexpr float Force(int Step)const{return Step==1?(Charged?.50f:.36f):.28f;}
 };
 static_assert(PreviewStep(288,38,84)==0&&PreviewStep(288,39,84)==1&&PreviewStep(359,59,84)==2);
 static_assert(FWindow{}.Offer(288,.18f,1.f).Ready()&&FWindow{}.Offer(288,.79f,1.f).ReplyOnly());
}
