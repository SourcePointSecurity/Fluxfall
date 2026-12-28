#pragma once
// Shared inventory, cast and contact rules. No engine state or random rolls.
namespace VanguardInk
{
 constexpr int Loom=1,Kiln=2,Haven=3,Zenith=4,Mask=15;
 constexpr bool Valid(int Kind){return Kind>=Loom&&Kind<=Zenith;}
 constexpr int Bit(int Kind){return Valid(Kind)?1<<(Kind-1):0;}
 constexpr int Catalyst(int Kind){return Valid(Kind)?Kind+4:0;}
 constexpr int KindOf(int Id){return Id>=5&&Id<=8?Id-4:0;}
 constexpr int Masked(int Bits){return Bits<0||Bits>Mask?0:Bits;}
 constexpr int Window(bool Etched){return Etched?6:4;}
 constexpr int Rounds(int Magazine){return Magazine>3?Magazine/4:1;}
 struct Shelf {
  int Known=0,Etched=0,Paid=0;
  constexpr void Repair(int Wave){
   Known=Masked(Known);Etched=Masked(Etched)&Known;
   if(Paid<0)Paid=0;
   if(Paid>Wave)Paid=Wave>0?Wave:0;
  }
  constexpr bool Has(int Kind)const{return (Known&Bit(Kind))!=0;}
  constexpr bool Fine(int Kind)const{return Has(Kind)&&(Etched&Bit(Kind));}
  // One receipt at most for the entire appointment, even after changing targets.
  constexpr int Grant(int Kind,bool Broken,int Wave,bool Eligible){
   if(!Eligible||!Valid(Kind)||Wave<6||Wave<=Paid)return 0;
   Paid=Wave;
   if(Fine(Kind))return 0;
   if(Broken||Has(Kind))Etched|=Bit(Kind);
   Known|=Bit(Kind);
   return Fine(Kind)?2:1;
  }
 };
 struct Mark {unsigned Epoch=0;bool Air=false;};
 struct Cast {unsigned Serial=0;int Kind=0,School=0;bool Etched=false;};
 struct Shot {
  Mark Fired;
  float Time=0,Range=0;
  bool Crit=false,Hit=false,InHands=false,Same=false,Boss=false;
  bool CanStun=false,CanLoad=false,CanHeal=false,CanFlow=false;
 };
 struct Primer {
  int Kind=0,School=0;
  unsigned Ticket=0,Epoch=0;
  float Until=0,Span=4;
  bool Tagged=false;
  static constexpr void Next(unsigned& N){if(!++N)++N;}
  constexpr void End(){Kind=School=0;Tagged=false;Until=0;Next(Epoch);}
  constexpr void Reset(){End();Next(Ticket);}
  constexpr bool Live(float T)const{return Valid(Kind)&&T<Until;}
  constexpr Mark Release(float T,bool Air)const{return {Live(T)?Epoch:0,Air};}
  constexpr Cast CastPaid(int Id,int SchoolId,bool Fine){
   const int K=KindOf(Id);
   if(!K||SchoolId<0||SchoolId>=8)return {};
   Next(Ticket);return {Ticket,K,SchoolId,Fine};
  }
  constexpr bool Arm(Cast& Spell,float T){
   if(!Spell.Serial||Spell.Serial!=Ticket||!Valid(Spell.Kind))return false;
   End();Kind=Spell.Kind;School=Spell.School;
   Span=float(Window(Spell.Etched));Until=T+Span;Spell.Serial=0;Next(Ticket);
   return true;
  }
  // 0 miss retains the whole opportunity. 1 records the first Mercy contact.
  // 2 spends it. The caller shares Used across every impact of one pull.
  constexpr int Resolve(const Shot& S,bool& Used){
   if(Used||!S.InHands||!S.Hit||!Live(S.Time)||!S.Fired.Epoch||S.Fired.Epoch!=Epoch)return 0;
   switch(Kind){
    case Loom:if(!S.Crit||!S.CanStun)return 0;break;
    case Kiln:if(!(S.Range>=0&&S.Range<=1000.f)||!S.CanLoad)return 0;break;
    case Haven:
     if(!Tagged){Tagged=Used=true;return 1;}
     if((S.Same&&!S.Boss)||!S.CanHeal)return 0;
     break;
    case Zenith:if((!S.Fired.Air&&!(S.Range>=1600.f))||!S.CanFlow)return 0;break;
    default:return 0;
   }
   Used=true;End();return 2;
  }
 };
 struct Recovery {float Health=0,Guard=0;};
 constexpr Recovery Mercy(float Health,float Shield,float Maximum){
  if(!(Health>0&&Maximum>0))return {};
  const float Missing=Health<Maximum?Maximum-Health:0.f;
  const float Room=Shield<Maximum*.15f?Maximum*.15f-Shield:0.f;
  const float Pool=Maximum*.06f,Heal=Missing<Pool?Missing:Pool;
  return {Heal,Room<Pool-Heal?Room:Pool-Heal};
 }
 constexpr bool Fit(int School,int Kind,int Id,int Left,int Right){
  return Valid(Kind)&&School>=0&&School<8&&(School==Left||School==Right)&&KindOf(Id)==Kind;
 }
}
