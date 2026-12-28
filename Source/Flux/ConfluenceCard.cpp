#include "ConfluenceCard.h"
#include "Field.h"
#include "AudioFX.h"
#include "FestivalMedal.h"
#include "Engine/Canvas.h"
#include "Type.h"

namespace ConfluenceDesk
{
 constexpr int Art[]={0,6,1,3,2,4,5};
 constexpr const TCHAR* Trips[]={TEXT("Solo dungeon"),TEXT("Estuary chest"),TEXT("Solo Summit"),TEXT("Last Signal"),
   TEXT("Redoubt boss"),TEXT("Passage chest"),TEXT("Theatre chest")};
 constexpr const TCHAR* Paths[]={TEXT("Solo dungeons row"),TEXT("Atlas   X / R"),TEXT("Summits row"),TEXT("Atlas   LB / Q"),
   TEXT("LT / L then L3 / T"),TEXT("LT / L then X / R"),TEXT("LT / L   Theatre")};
 static_assert(sizeof(Art)/sizeof(*Art)==Confluence::Routes);
 struct FPage
 {
  AFluxHUD& HUD;
  UCanvas& Canvas;
  const float U,L,T;
  const FLinearColor Night{.006f,.016f,.027f},Panel{.013f,.034f,.056f},Line{.056f,.13f,.18f},
    Snow{.96f,.99f,1},Mint{.17f,.94f,.79f},Gold{1,.68f,.18f},Mist{.61f,.77f,.85f};
  FPage(AFluxHUD& H,UCanvas& C):HUD(H),Canvas(C),U(FMath::Min(C.SizeX/1280.f,C.SizeY/720.f)),
    L((C.SizeX-1280*U)*.5f),T((C.SizeY-720*U)*.5f){}
  void Box(float X,float Y,float W,float H,FLinearColor Tone){
   HUD.DrawRect(Tone,L+X*U,T+Y*U,W*U,H*U);
  }
  void Word(const FString& S,float X,float Y,float Width,float Size,FLinearColor Tone,bool Middle=false){
   const float Height=FMath::Clamp(Width/(.524f*FMath::Max(1,S.Len())),15.f,Size);
   FluxText(&Canvas,S,L+X*U,T+(Y+.5f*(Size-Height))*U,U*Height,Tone,Middle);
  }
  void Seal(int K,float X,float Y,float Diameter,int Stamps,float Seconds,bool Reduced){
   if(FestivalMedal::Draw(&Canvas,FVector2D(L+X*U,T+Y*U),Diameter*U,Art[K],Stamps,Seconds,Reduced))return;
   const auto Ink=Stamps==2?Gold:Stamps?Mint:Mist;
   const float Radius=Diameter*.34f;
   for(int I=0;I<4;++I){
    constexpr int Corners[]={0,1,0,-1,0,1};
    HUD.DrawLine(L+(X+Corners[I]*Radius)*U,T+(Y+Corners[I+1]*Radius)*U,
     L+(X+Corners[I+1]*Radius)*U,T+(Y+Corners[I+2]*Radius)*U,Ink,2.f*U);
   }
   Word(Stamps==2?TEXT("2"):Stamps?TEXT("1"):TEXT("+"),X,Y-10,30,20,Ink,true);
  }
 };
 static FString Gain(const Confluence::FBonus& R){
  FString Line;
  if(R.XP>0)Line=FString::Printf(TEXT("+%d XP"),R.XP);
  if(R.A||R.B)Line+=R.A&&R.B?TEXT("   +1 both traits"):TEXT("   +1 trait");
  if(R.Metal>0)Line+=FString::Printf(TEXT("   +%d Alloy"),R.Metal);
  return Line.IsEmpty()?FString(TEXT("At capacity")):Line;
 }
}

void FConfluenceCard::Deposit(AField& F,const Confluence::FProof& Ticket)
{
 if(!F.Trek.Mode(F)||F.Proof.Leaving)return;
 const auto Result=Ticket.Finish(*F.P);
 if(Result==Confluence::EChange::None)return;
 Kind=Ticket.Route;Issued=F.Clock;Bonus=Result==Confluence::EChange::Prize;
 if(Bonus)F.P->ConfluenceDial=true;
 FluxSoundAtGain(F.GetWorld(),Bonus?727:726,Bonus?.32f:.22f);
}

bool FConfluenceCard::Summary(AFluxHUD& Hud,const AField& F,UCanvas& C)const
{
 const auto S=Confluence::Preview(*F.P);
 if(S.Last.ID<0)return false;
 ConfluenceDesk::FPage D(Hud,C);
 D.Word(FString::Printf(TEXT("Last   %s    %s"),F.P->Gun(S.Last.ID).Name,*ConfluenceDesk::Gain(S.Last)),43,13,392,16,D.Mint);
 return true;
}

void FConfluenceCard::Strip(AFluxHUD& Hud,const AField& F,UCanvas& C)const
{
 using namespace ConfluenceDesk;
 const auto& P=*F.P;
 FPage D(Hud,C);
 const auto S=Confluence::Preview(P);
 D.Box(42,540,1196,80,D.Panel);
 D.Box(42,540,4,80,D.Gold);
 if(!Confluence::Open(P)){
  D.Word(TEXT("CONFLUENCE"),64,557,170,21,D.Gold);
  D.Word(TEXT("Clear your first keep to open bonus trips in sector 5."),261,554,913,21,D.Snow);
  D.Word(TEXT("Win two of the three listed trips to improve your gun. No time limit."),261,585,913,18,D.Mist);
  return;
 }
 const bool Half=S.Marked>=0;
 D.Word(Half?TEXT("CONFLUENCE   1/2"):TEXT("CONFLUENCE   0/2"),61,548,175,18,D.Gold);
 if(S.Live)D.Word(Half?TEXT("Win 1 unstamped trip"):TEXT("Win 2 of these 3"),248,548,215,18,D.Snow);
 if(!S.Live){
  D.Word(P.ReadOnly()?TEXT("Read only. Rewards paused."):S.Round>=Confluence::End?
    TEXT("All sets complete."):TEXT("Equip an owned gun to earn stamps."),61,579,399,18,D.Mist);
 }else{
  D.Word(Half?FString::Printf(TEXT("Target    /    %s"),P.Gun(S.Target).Name):
    FString(TEXT("First win targets your equipped gun.")),61,572,396,18,Half?D.Mint:D.Snow);
  D.Word(TEXT("400 gun XP   +1 per trait or 45 Alloy each"),61,596,397,17,D.Mist);
 }
 for(int I=0;I<3;++I){
  const int K=S.Offer.Card[I];
  const bool Checked=S.Marked==K;
  const float X=469+256.f*I;
  D.Box(X,546,1,68,D.Line);
  if(Checked)D.Box(X+6,546,244,68,FLinearColor(.015f,.135f,.138f));
  D.Seal(K,X+38,580,54,int(Checked),-1,true);
  D.Word(Trips[K],X+74,555,172,20,Checked?D.Mint:D.Snow);
  D.Word(Checked?TEXT("STAMPED"):Paths[K],X+74,585,172,17,Checked?D.Mint:D.Mist);
 }
}

void FConfluenceCard::Draw(AFluxHUD& Hud,const AField& F,UCanvas& C)const
{
 using namespace ConfluenceDesk;
 if(!Confluence::Valid(Kind)||F.Dead||F.SaveFail||!F.Trek.Mode(F)||F.Wait<=0||!F.Clear)return;
 const float Elapsed=F.Clock-Issued;
 if(Elapsed<0||Elapsed>5.75f)return;
 const auto S=Confluence::Preview(*F.P);
 const int ID=Bonus?S.Last.ID:S.Target;
 if(!Confluence::Gun(*F.P,ID)||(!Bonus&&S.Marked!=Kind))return;
 FPage D(Hud,C);
 const auto Accent=Bonus?D.Gold:D.Mint;
 D.Box(348,70,584,84,D.Night);D.Box(348,70,4,84,Accent);
 D.Seal(Kind,401,112,82,Bonus?2:1,Elapsed,F.OutputCab.Applied.Flash<100);
 D.Word(FString::Printf(TEXT("Confluence    %s    /    %s"),Bonus?TEXT("2/2"):TEXT("1/2"),F.P->Gun(ID).Name),
   454,83,457,22,Accent);
 D.Word(Bonus?Gain(S.Last):FString(TEXT("Gun chosen. Win a different featured trip.")),454,117,457,18,D.Snow);
}
