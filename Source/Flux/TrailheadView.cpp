#include "Trailhead.h"
#include "Field.h"
#include "Type.h"
#include "FestivalMedal.h"
#include "Engine/Canvas.h"

void FTrailhead::Draw(AFluxHUD& Hud,const AField& F,UCanvas& C)const
{
 using namespace Trailhead;
 if(!Details.IsValidIndex(Cursor.Row)||Cursor.Row>=List.Count)return;
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
 const float L=(C.SizeX-U*1280)*.5f,T=(C.SizeY-U*720)*.5f;
 using Color=FLinearColor;
 const Color Ink(.004f,.009f,.017f),Tile(.012f,.032f,.053f),Panel(.019f,.059f,.081f),
  Rule(.039f,.108f,.147f),Pale(.54f,.74f,.8f),White(.94f,.99f,1),
  Mint(.18f,.94f,.78f),Gold(1,.68f,.19f),Cyan(.27f,.74f,1);
 auto Box=[&](float X,float Y,float W,float H,Color Tint){Hud.DrawRect(Tint,L+X*U,T+Y*U,W*U,H*U);};
 auto Fit=[&](const FString& S,float X,float Y,float W,float Size,Color Tint,bool Center=false){
  const float Height=FMath::Clamp(W/(.53f*FMath::Max(1,S.Len())),15.f,Size);
  FluxText(&C,S,L+X*U,T+(Y+(Size-Height)*.5f)*U,Height*U,Tint,Center);
 };
 auto Line=[&](float X,float Y,float X2,float Y2,Color Tint,float Width){
  Hud.DrawLine(L+X*U,T+Y*U,L+X2*U,T+Y2*U,Tint,FMath::Max(Width*U,1.f));
 };
 auto Gem=[&](float X,float Y,float Size,Color Tint,float Width){
  Line(X-Size,Y,X,Y-Size,Tint,Width);Line(X,Y-Size,X+Size,Y,Tint,Width);
  Line(X+Size,Y,X,Y+Size,Tint,Width);Line(X,Y+Size,X-Size,Y,Tint,Width);
 };
 const auto& D=Details[Cursor.Row];
 const auto& R=List.Row[Cursor.Row];
 const bool Start=R.Stamp==EStamp::Start,Finish=R.Stamp==EStamp::Finish;
 const Color Light=R.Claim||Finish?Gold:R.Resume?Cyan:Mint;
 Hud.DrawRect(Ink,0,0,float(C.SizeX),float(C.SizeY));
 Box(42,25,5,57,Mint);
 Fit(TEXT("ROUTE ATLAS"),62,22,260,17,Mint);
 Fit(TEXT("Trip finder"),60,40,280,37,White);
 Fit(FString::Printf(TEXT("Sector %d    /    %d open"),Sector,List.Count),521,23,510,19,Pale);
 Fit(F.SaveFail?TEXT("Save failed. Retry saving before leaving."):TEXT("See the reward here. Confirm at the desk."),
     521,49,672,21,F.SaveFail?Gold:White);
 Fit(FString::Printf(TEXT("%d / %d"),Cursor.Row+1,List.Count),1178,37,108,22,Light,true);
 const int Top=Cursor.Top(List.Count),Count=FMath::Min(Window,List.Count);
 for(int I=0;I<Count;++I){
  const int N=I+Top;
  const auto& V=List.Row[N];
  const auto& A=Details[N];
  const bool On=N==Cursor.Row;
  const float Y=106+I*74.f;
  Box(42,Y,439,68,On?Mint:Tile);
  Fit(A.Name,61,Y+7,271,23,On?Ink:White);
  Fit(A.Prize,61,Y+37,398,18,On?Ink:Pale);
  const bool Stamp=V.Stamp==EStamp::Start||V.Stamp==EStamp::Finish;
  const TCHAR* Flag=V.Claim?TEXT("READY"):V.Resume?TEXT("RESUME"):V.Stamp==EStamp::Finish?TEXT("FINISH"):
   V.Close?TEXT("1 WIN"):Stamp?TEXT("STAMP"):V.Stamp==EStamp::Used?TEXT("STAMPED"):TEXT("");
  if(*Flag){
   const Color Hue=V.Claim||V.Close||V.Stamp==EStamp::Finish?Gold:V.Resume?Cyan:Stamp?Mint:Pale;
   Box(354,Y+10,111,24,On?Ink:Panel);
   Fit(Flag,409,Y+13,103,16,Hue,true);
  }
 }
 if(List.Count>Window){
  Box(490,106,5,512,Tile);
  Box(490,106+Top*512.f/List.Count,5,Window*512.f/List.Count,Mint);
 }else if(List.Count<=5&&Sector<5){
  Box(42,506,439,112,Tile);
  Fit(TEXT("SECTOR 5"),61,520,377,17,Gold);
  Fit(TEXT("One keep adds four new activities"),61,548,404,20,White);
  Fit(TEXT("and the Confluence bonus."),61,574,404,20,White);
 }

 Box(514,106,724,512,Tile);
 Box(514,106,724,4,Light);
 Box(514,110,724,113,Panel);
 Fit(D.Activity,542,132,537,20,Light);
 Fit(D.Name,540,163,542,35,White);
 static constexpr int Art[]={0,6,1,3,2,4,5};
 static_assert(UE_ARRAY_COUNT(Art)==Confluence::Routes);
 if(!Confluence::Valid(R.Route)||!FestivalMedal::Draw(&C,FVector2D(L+1159*U,T+167*U),
    99*U,Art[R.Route],R.Stamp==EStamp::Used?1:Finish||R.Claim?2:0,-1,true)){
  Gem(1159,167,40,Light,3);Gem(1159,167,32,Light,1);
  Fit(R.Route==Parcel?TEXT("R"):R.Route==Score?TEXT("V"):TEXT("+"),1159,152,42,27,Light,true);
 }
 Line(553,263,553,354,Rule,2);
 Gem(553,254,9,Light,2);Gem(553,363,9,Light,2);
 Fit(TEXT("NEXT ACTION"),582,244,571,18,Light);
 Fit(D.Task,582,277,630,24,White);
 Fit(TEXT("REWARD PREVIEW"),582,353,571,18,Light);
 Fit(D.Prize,582,381,630,28,White);
 Fit(D.Detail,582,420,630,21,Pale);

 Box(538,477,676,118,Panel);
 Box(538,477,4,118,Start||Finish?Gold:Rule);
 if(Start||Finish){
  Fit(Finish?TEXT("CONFLUENCE    1/2    /    Finish for a bonus"):TEXT("CONFLUENCE    0/2    /    Earn a first stamp"),
   562,490,620,19,Gold);
  Fit((Finish?FString(TEXT("Finish this trip for ")):FString(TEXT("Two different activities train ")))+Target,
   562,522,621,22,White);
  Fit(FString(TEXT("Current bonus    "))+Quote,562,559,626,19,Pale);
 }else if(!Options.IsEmpty()){
  Fit(R.Stamp==EStamp::Used?TEXT("ALREADY STAMPED"):TEXT("NO STAMP ON THIS TRIP"),562,490,604,18,Pale);
  Fit(TEXT("Earn a Confluence stamp on"),562,521,623,21,White);
  Fit(Options,562,557,623,21,Mint);
 }else{
  Fit(TEXT("ROUTE TIP"),562,490,620,18,Mint);
  Fit(TEXT("Only keep contracts advance your sector."),562,521,623,21,White);
  Fit(TEXT("Side trips preserve your place at this junction."),562,557,623,20,Pale);
 }
 Fit(TEXT("Up / Down    Browse"),43,651,400,20,White);
 Box(514,637,436,48,Mint);
 Fit(TEXT("A / Enter    Open desk"),732,649,404,22,Ink,true);
 Fit(TEXT("B / Esc    Atlas"),1126,651,200,20,White,true);
}
