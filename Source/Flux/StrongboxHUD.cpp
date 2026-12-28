#include "Strongbox.h"
#include "Field.h"
#include "Arena.h"
#include "Engine/Canvas.h"
#include "Type.h"

namespace GalleryLabels
{
 static const FLinearColor Panel(.008f,.017f,.027f,.96f),Bright(.98f,.98f,.95f),
   Gold(1,.69f,.18f),Blue(.25f,.86f,1),Grey(.68f,.79f,.85f),Mark(.12f,.20f,.28f);
 struct FScreen {
  AFluxHUD* HUD;UCanvas* Canvas;float U,C,M;
  FScreen(AFluxHUD* H,UCanvas* S):HUD(H),Canvas(S){
   U=FMath::Min(S->SizeX/1280.f,S->SizeY/720.f);C=S->SizeX*.5f/U;M=S->SizeY*.5f/U;
  }
  void Box(float X,float Y,float W,float H,FLinearColor Ink)const{HUD->DrawRect(Ink,X*U,Y*U,W*U,H*U);}
  void Text(const FString& Message,float X,float Y,float Size,FLinearColor Ink)const{
   FluxText(Canvas,Message,X*U,Y*U,Size*U,Ink,true);
  }
  void Diamond(float X,float Y)const{
   for(int I:{-1,1}){
    HUD->DrawLine(X*U,(Y-I*9)*U,(X-9)*U,Y*U,Gold,3*U);
    HUD->DrawLine(X*U,(Y-I*9)*U,(X+9)*U,Y*U,Blue,3*U);
   }
   Box(X-3,Y-3,6,6,Panel);
  }
 };
 static FString Num(float Value){
  if(Value>=1.e6f)return FString::Printf(TEXT("%.2fM"),Value*.000001f);
  if(Value>=1.e4f)return FString::Printf(TEXT("%.1fk"),Value*.001f);
  return FString::Printf(TEXT("%.0f"),Value);
 }
 static FString Delta(int Stat,int Before,int After){
  const auto Old=UFluxSave::FormatAffix(Stat,Before);
  return Old.Left(Old.Find(TEXT("%"))+1)+TEXT(" > ")+UFluxSave::FormatAffix(Stat,After);
 }
}

void FGalleryCase::Inspect(AField& F,const GalleryCase::FQuote& Q)
{
 using namespace GalleryLabels;
 auto& P=*F.P;
 const int Id=Q.Id;
 const float Was=P.DPSFor(Q.Owned?Id:Q.Held);
 const auto& V=Q.After;
 const auto& Old=Q.Before;
 // Evaluate with the exact Armory formulas. Guards only cover synchronous
 // pure calculations here. No event, equipment, RNG or save operation occurs.
 FFluxRoll R=P.Roll(Id);
 R.Quality=V.Grade;R.ItemLevel=V.Item;R.Primary=V.Primary;R.Secondary=V.Secondary;
 R.FirstValue=V.A;R.SecondValue=V.B;
 TGuardValue<FFluxRoll> RollRead(P.Rolls[Id],R);
 TGuardValue<int32> XPRead(P.GunXP[Id],V.XP);
 Name=FString::Printf(TEXT("%s   /   %s   /   MK %d"),P.Gun(Id).Name,P.RarityName(Id),P.GunLevel(Id));
 const float After=P.DPSFor(Id);
 if(!Q.Owned){
  Line=P.AffixText(Id,false)+TEXT("   /   ")+P.AffixText(Id,true);
  Stats=FString::Printf(TEXT("Base DPS   %s   /   held %s   /   %d rounds"),*Num(After),*Num(Was),P.MagazineFor(Id));
  Change=Line;
 }else{
  const int XP=V.XP-Old.XP,Metal=V.Alloy-Old.Alloy;
  const bool A=V.A!=Old.A,B=V.B!=Old.B;
  Line=A?Delta(V.Primary,Old.A,V.A):B?Delta(Q.Effective,Old.B,V.B):FString(TEXT("Traits capped"));
  if(A&&B)Line+=TEXT("   /   ")+Delta(Q.Effective,Old.B,V.B);
  Change=FString::Printf(TEXT("+%d mastery XP"),XP);
  if(Metal)Change+=FString::Printf(TEXT("    +%d alloy"),Metal);
  Stats=Change+FString::Printf(TEXT("    /    Base DPS %s > %s"),*Num(Was),*Num(After));
  if(!Q.Valid())Change=Line=TEXT("At maximum. Choose another gun.");
 }
}
void FGalleryCase::Chart(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
 if(!Stand.IsValid()||F.Practice||F.Proof.Active||!F.P||F.P->Wave!=Wave||F.Soundings.Panel)return;
 using namespace GalleryLabels;
 const FScreen D(HUD,Canvas);
 const float K=548.f/(FluxWorldHalf*2);
 D.Diamond(D.C+220+Place.Y*K,D.M-Place.X*K);
 D.Diamond(D.C+68,D.M+291);
 D.Text(TEXT("Indoor strongbox     /     One optional pick"),D.C+253,D.M+282,15,Bright);
}
void FGalleryCase::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
 if(!Near||F.Menu||F.Practice||F.Proof.Active||!Stand.IsValid()||F.HP<=0||
    F.Dead||F.Clear||F.Firing||F.Hurt>0||F.Slide>0||F.SinceHit<.45f)return;
 using namespace GalleryLabels;
 const FScreen D(HUD,Canvas);
 const bool Choice=Selection>=0;
 const float Y=D.M-161,C=D.C;
 const auto Accent=Selection==1?Blue:Gold;
 D.Box(C-262,Y,524,Choice?131:61,Panel);
 D.Box(C-262,Y,262,3,Selection==1?Mark:Gold);
 D.Box(C,Y,262,3,Selection==0?Mark:Blue);
 D.Text(Card.Owned&&Selection==0?TEXT("LEFT    /    UPGRADE"):TEXT("LEFT    /    FIND"),C-132,Y+8,15,Selection==1?Grey:Gold);
 D.Text(TEXT("RIGHT    /    TUNE HELD"),C+132,Y+8,15,Selection==0?Grey:Blue);
 if(!Choice){
  D.Text(TEXT("One reward    /    Look at a gun to compare"),C,Y+33,17,Bright);return;
 }
 D.Text(Name,C,Y+31,21,Bright);
 D.Text(Line,C,Y+57,Line.Len()>53?14:16,Accent);
 D.Text(Stats,C,Y+79,16,Grey);
 D.Text(!Card.Valid()?TEXT("Unavailable   /   No claim spent"):!Guard?TEXT("Stand still and stop firing"):
   Hold.Pressing?TEXT("Taking this one    /    Release to cancel"):Hold.Armed?
   TEXT("Hold LT or RMB    /    Pick one per sector"):TEXT("Release aim to prepare"),C,Y+103,17,Bright);
 D.Box(C-262,Y+128,524,3,Mark);
 if(Hold.Pressing)D.Box(C-262,Y+128,524*Hold.Time/GalleryCase::FHold::Need,3,Accent);
}
