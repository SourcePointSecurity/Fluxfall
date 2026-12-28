#include "Circuit.h"
#include "Field.h"
#include "Skyvault.h"
#include "Finish.h"
#include "AudioFX.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "Type.h"

namespace SkyReceipt
{
 static SkyRuns::Receipt Read(const UFluxSave& P){return {P.SkyMap,P.SkyPaid,P.SkyTicket};}
 static void Save(UFluxSave& P,SkyRuns::Receipt R)
 {
  P.SkyMap=R.Map;P.SkyPaid=R.Wave;P.SkyTicket=R.Token;
 }
}
void FCircuit::Repair(UFluxSave& P)
{
 auto R=SkyReceipt::Read(P);
 R.Repair(P.Wave);SkyReceipt::Save(P,R);
 // Keep old studio choices even when another system temporarily locks them.
 for(int32& I:P.Skins)if(I<0||(I>=SkyRuns::OldCoats&&!Enamel::Owned(&P,I)))I=0;
}
void FCircuit::Reset(){Header.Reset();Detail.Reset();Region=-1;}
bool FCircuit::Done(const AField& F,int Layout,int Target)const
{
 return F.P&&!F.Practice&&!F.Proof.Active&&SkyReceipt::Read(*F.P).Paid(F.P->Wave,Layout,Target);
}
const TCHAR* FCircuit::Trade(int R)
{
 static const TCHAR* Labels[]={TEXT("Vermilion Fair"),TEXT("Limestone Baths"),TEXT("Cloud Orchard"),TEXT("Ink Observatory")};
 return R>=0&&R<SkyRuns::Traders?Labels[R]:TEXT("Sky Circuit");
}

void FCircuit::Land(AField& F,int Layout,int Target)
{
 if(!F.P||!F.Ready||F.Menu||F.Chart||F.Practice||F.Proof.Active||F.Proof.Leaving||F.Dead||F.Clear||
    F.HP<=0||F.Wait>0||F.Automation||!SkyRuns::Valid(Layout)||!SkyRuns::Deck(Target))return;
 auto* Zone=FluxSkyvault(F.GetWorld());
 if(!Zone||Zone->Plan.Id!=Layout)return;
 auto& P=*F.P;
 if(!P.Owned.Contains(P.Equipped)||!P.GunXP.IsValidIndex(P.Equipped))return;
 auto State=SkyReceipt::Read(P);
 const int Event=State.Visit(P.Wave,Layout,Target,true);
 if(!Event)return;
 SkyReceipt::Save(P,State);
 const int Before=P.GunXP[P.Equipped];
 P.AwardMastery(30);
 const int Paid=P.GunXP[P.Equipped]-Before;
 Region=SkyRuns::Region(Layout);
 const float Delta=SkyRuns::Benefit(Region,F.DashCD,F.Shield,P.MaxHP(),F.Magic.Mana,F.Magic.MaxMana,F.Magic.Cooldown,UFluxSave::SchoolCount);
 F.SavePending=true;
 if(Event==4)Header=FString::Printf(TEXT("NEW FINISH    /    %s"),Enamel::Coats[12+Region].Name);
 else if(Event==3)Header=FString::Printf(TEXT("%s    /    %d of 6 routes"),Trade(Region),SkyRuns::Wins(P.SkyMap,Region));
 else Header=Event==1?(Target==0?TEXT("SKY CIRCUIT    1 / 2    Launch to deck B"):TEXT("SKY CIRCUIT    1 / 2    Launch to deck A")):
     TEXT("SKY CIRCUIT    2 / 2    Route repeated");
 const FString Benefit=Delta<=0?FString(TEXT("No recovery needed")):
  Region==0?FString::Printf(TEXT("-%.1fs evade"),Delta):
  Region==1?FString::Printf(TEXT("+%.1f shield"),Delta):
  Region==2?FString::Printf(TEXT("+%.1f mana"),Delta):
            FString::Printf(TEXT("-%.1fs longest spell"),Delta);
 Detail=FString::Printf(TEXT("+%d weapon XP    /    %s    /    %s"),Paid,*Benefit,Event==4?TEXT("Armory > Skins"):Trade(Region));
 FluxSound(F.GetWorld(),346+Region);
 Step(F);
}
void FCircuit::Step(AField& F)
{
 if(Region<0||F.ToastTime>0||F.BossReportTime>0||F.SaveFail||!F.Ready||F.Practice||F.Proof.Active||
    F.Menu||F.Chart||F.Dead||F.Clear||F.Wait>0)return;
 F.Toast=Header;F.ToastTime=2.9f;F.Cabinet.DropLine=Detail;
 F.NoticeColor=Enamel::RGB(Enamel::Coats[12+Region].Detail);
 Reset();
}

bool FCircuit::Badge(AFluxHUD* HUD,int R,float X,float Y,float Size,float U)
{
 if(!HUD||R<0||R>=4)return false;
 static TStrongObjectPtr<UTexture2D> Icons[4];
 static bool Read[4]={};
 if(!Read[R]){
  Read[R]=true;
  const FString Path=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("Skyvault%d.png"),R);
  if(FPaths::FileExists(Path))Icons[R].Reset(FImageUtils::ImportFileAsTexture2D(Path));
 }
 if(!Icons[R].IsValid())return false;
 HUD->DrawTexture(Icons[R].Get(),X*U,Y*U,Size*U,Size*U,0,0,1,1);
 return true;
}

void FCircuit::Chart(AFluxHUD* HUD,UCanvas* Layer,AField& F,float C,float M,float U)
{
 if(!HUD||!Layer||!F.P||F.Foundry.Panel||F.TrailHunt.Details||F.Soundings.Panel)return;
 auto* Zone=FluxSkyvault(F.GetWorld());
 if(!Zone||!Zone->Plan.Present())return;
 const int Id=Zone->Plan.Id,R=Zone->Plan.Region(),Progress=SkyRuns::Wins(F.P->SkyMap,R);
 const bool Collected=(F.P->SkyMap&SkyRuns::Bit(Id))!=0;
 const bool A=F.Circuit.Done(F,Id,0),B=F.Circuit.Done(F,Id,1);
 const float X=C-308,Y=M-25;
 const FLinearColor Light(.83f,.92f,1),Accent=Enamel::RGB(Enamel::Coats[12+R].Detail);
 HUD->DrawRect(FLinearColor(.022f,.046f,.071f),X*U,Y*U,239*U,143*U);
 HUD->DrawRect(Accent,X*U,Y*U,3*U,143*U);
 Badge(HUD,R,X+8,Y+6,46,U);
 auto Row=[&](const FString& Text,float DX,float DY,float Size,FLinearColor Tint){
  FluxText(Layer,Text,(X+DX)*U,(Y+DY)*U,Size*U,Tint);
 };
 Row(TEXT("SKY CIRCUIT    /    OPTIONAL"),58,8,14,Accent);
 Row(FString::Printf(TEXT("%s    %d / 6"),Trade(R),Progress),58,28,15,Light);
 const TCHAR* Bonus[]={TEXT("-1.2s evade"),TEXT("+6% shield to 15%"),TEXT("+10 mana"),TEXT("-1.5s longest spell")};
 Row(F.Practice||F.Proof.Active?TEXT("Practice    /    no rewards"):
     A&&B?TEXT("2/2    Both decks paid"):A?TEXT("1/2    Launch to deck B"):B?TEXT("1/2    Launch to deck A"):
     TEXT("0/2    Launch to both decks"),12,56,16,Light);
 Row(FString::Printf(TEXT("30 MK XP    /    %s"),Bonus[R]),12,77,14,Accent);
 Row(Progress>=2?FString::Printf(TEXT("Unlocked    %s"),Enamel::Coats[12+R].Name):
     FString::Printf(TEXT("Finish    %d/2 distinct routes"),Progress),12,98,15,Light);
 Row(Collected?TEXT("Route recorded    /    Skins in Armory"):TEXT("Face target on pad. Press A / Space."),12,119,14,Light);
}
