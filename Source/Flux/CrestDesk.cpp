#include "CrestDesk.h"
#include "WardenCrest.h"
#include "Field.h"
#include "AudioFX.h"
#include "Campaign.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

namespace CarillonRack { UTexture2D* Image(int Id); }

void FCrestDesk::Begin(const AField& F,int Route)
{
 *this={};
 Id=FluxRelic::Core(F.Trek.Boss(Route));
 Open=FluxRelic::Valid(Id);
}
bool FCrestDesk::Input(AField& F,APlayerController& Player)
{
 auto Tap=[&](const FKey& Pad,const FKey& Key){
  return Player.WasInputKeyJustPressed(Pad)||Player.WasInputKeyJustPressed(Key);
 };
 const float X=Player.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 const float Y=Player.GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
 if(FMath::Abs(X)<.35f&&FMath::Abs(Y)<.35f)Centered=true;
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
 if(Back){FluxSound(F.GetWorld(),13);return true;}
 if(!Ready){
  Ready=true;
  for(const auto& Key:{EKeys::Gamepad_RightThumbstick,EKeys::T,EKeys::Gamepad_FaceButton_Bottom,
                       EKeys::Enter,EKeys::SpaceBar,EKeys::Gamepad_Special_Right,EKeys::M})
   if(Player.IsInputKeyDown(Key)){Ready=false;break;}
  return false;
 }
 if(Tap(EKeys::Gamepad_RightThumbstick,EKeys::T)||Tap(EKeys::Gamepad_Special_Right,EKeys::M)){
  FluxSound(F.GetWorld(),13);return true;
 }
 int DX=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||Player.WasInputKeyJustPressed(EKeys::D))-
        int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||Player.WasInputKeyJustPressed(EKeys::A));
 int DY=int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||Player.WasInputKeyJustPressed(EKeys::S))-
        int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||Player.WasInputKeyJustPressed(EKeys::W));
 if(Centered&&!DX&&!DY&&FMath::Max(FMath::Abs(X),FMath::Abs(Y))>.70f){
  if(FMath::Abs(X)>FMath::Abs(Y))DX=X>0?1:-1;
  else DY=Y>0?-1:1;
 }
 const int Before=Id;
 if(DX||DY){
  const int Col=(Id-1)%3,Row=(Id-1)/3;
  if(!DX||!DY)Id=1+3*((Row+DY+5)%5)+(Col+3+DX)%3;
  Centered=false;
 }else if(Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::Enter)||Player.WasInputKeyJustPressed(EKeys::SpaceBar)){
  const int First=FluxRelic::Core(F.Trek.Boss(Driftbound::Collection));
  Id=Id==First?FluxRelic::Core(F.Trek.Boss(Driftbound::Temper)):First;
  Centered=false;
 }
 if(Id!=Before)FluxSound(F.GetWorld(),13);
 return false;
}

void FCrestDesk::Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const
{
 if(!F.P||!Open||!FluxRelic::Valid(Id))return;
 const auto& P=*F.P;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float L=(Canvas.SizeX-U*1280.f)*.5f,T=(Canvas.SizeY-U*720.f)*.5f;
 using Ink=FLinearColor;
 const Ink BG(.004f,.011f,.023f),Board(.016f,.039f,.066f),InkBlue(.008f,.023f,.042f),
  Divider(.061f,.118f,.156f),Ivory(.93f,.98f,1.f),Muted(.51f,.68f,.77f),
  Copper(1.f,.58f,.16f),Glass(.17f,.94f,.85f),Sky(.35f,.75f,1.f);
 auto Box=[&](float X,float Y,float W,float H,Ink K){HUD.DrawRect(K,L+U*X,T+U*Y,W*U,H*U);};
 auto Text=[&](const FString& S,float X,float Y,float Size,Ink K,bool Middle=false){
  FluxText(&Canvas,S,L+X*U,T+Y*U,Size*U,K,Middle);
 };
 auto Icon=[&](int Model,float X,float Y,float Size){
  if(auto* Shape=CarillonRack::Image(Model))HUD.DrawTexture(Shape,L+U*X,T+U*Y,U*Size,U*Size,0,0,1,1);
 };
 HUD.DrawRect(BG,0,0,Canvas.SizeX,Canvas.SizeY);
 const int Left=FluxRelic::Core(F.Trek.Boss(Driftbound::Collection));
 const int Right=FluxRelic::Core(F.Trek.Boss(Driftbound::Temper));
 const int Found=WardenCrest::Learned(P);
 Text(TEXT("ROUTE ATLAS    /    EXPEDITION"),43,16,16,Glass);
 Text(TEXT("Warden crests"),41,40,40,Ivory);
 Text(FString::Printf(TEXT("%d  /  %d marks"),Found,WardenCrest::Total),423,36,24,Copper);
 Box(424,73,210,5,Divider);
 if(Found)Box(424,73,210.f*Found/WardenCrest::Total,5,Copper);
 const bool Scored=F.Vigil.SelectedTier()>0;
 Text(Scored?TEXT("Scored Keep selected. Return to Standard for marks."):
  TEXT("Finish standard Keeps to earn marks. Scored runs are separate."),688,22,18,Scored?Copper:Muted);
 Text(TEXT("Earn them over several visits. No time limit."),688,55,20,Ivory);
 for(int I=1;I<=WardenCrest::Rows;++I){
  const float X=43+205.f*((I-1)%3),Y=106+103.f*((I-1)/3);
  const bool Chosen=Id==I,Offer=I==Left||I==Right;
  const int Bits=WardenCrest::Read(P,I);
  const auto Accent=I==Left?Glass:I==Right?Copper:Sky;
  Box(X,Y,194,93,Chosen?Accent:Offer?Divider:Board);
  if(Chosen)Box(X+3,Y+3,188,87,Board);
  if(Offer)Box(X+6,Y+8,3,46,Accent);
  Icon(I,X+10,Y+3,46.f);
  Text(I==Left?TEXT("DISCOVERY"):I==Right?TEXT("MASTERY"):
   Bits==WardenCrest::Mask?TEXT("COMPLETE"):FString::Printf(TEXT("%d of 6"),WardenCrest::Count(Bits)),X+58,Y+14,16,
    Offer?Accent:(Bits==WardenCrest::Mask?Copper:Muted));
  Text(FluxRun::Name(FluxRelic::Source(I)),X+14,Y+45,18,Chosen?Accent:Ivory);
  for(int N=0;N<6;++N)Box(X+14+28*N,Y+75,23,6,(Bits&(1<<N))?(Bits==WardenCrest::Mask?Copper:Glass):Divider);
 }
 const int Got=WardenCrest::Read(P,Id);
 Box(664,106,574,505,Board);
 Box(664,106,574,4,Id==Right?Copper:Glass);
 Icon(Id,677,118,76.f);
 Text(FluxRun::Name(FluxRelic::Source(Id)),767,120,28,Ivory);
 Text(Id==Left?TEXT("Discovery   /   Offered this Keep"):Id==Right?TEXT("Mastery   /   Offered this Keep"):
   TEXT("Watch for this Warden on a future contract"),767,161,17,Id==Left?Glass:Id==Right?Copper:Muted);
 const TCHAR* Names[]={TEXT("Discovery"),TEXT("Mastery"),TEXT("Full set"),TEXT("Encore"),TEXT("Clean break"),TEXT("Counterpoint")};
 const TCHAR* Rules[]={TEXT("Win on the Discovery route."),TEXT("Win on the Mastery route."),TEXT("Bring all three seals to victory."),
  TEXT("Land the bonus hit on an open guard."),TEXT("Avoid both fire and lightning calls."),TEXT("Dodge one call and cut the other short.")};
 for(int N=0;N<6;++N){
  const float Y=203+43.f*N;
  const bool Won=(Got&(1<<N))!=0;
  Box(679,Y,544,39,InkBlue);
  Box(689,Y+9,22,22,Won?Glass:Divider);
  Text(Won?TEXT("+"):FString::FromInt(N+1),700,Y+9,16,Won?BG:Muted,true);
  Text(Names[N],724,Y+8,17,Won?Glass:Ivory);
  Text(Rules[N],855,Y+9,16,Won?Ivory:Muted);
 }
 const bool Done=Got==WardenCrest::Mask;
 Text(Done?TEXT("REPRISE    /    REPEATABLE"):TEXT("BONUS FOR THE CONTRACT GUN"),682,476,16,Copper);
 Text(Done?TEXT("Earn Full set and Clean break in the same Keep."):
   TEXT("Each new mark gives 70 weapon XP and 15 Alloy."),682,506,18,Ivory);
 Text(Done?TEXT("+250 weapon XP    /    +20 Alloy    /    +1 spark"):
   TEXT("Sixth mark adds 600 weapon XP and 4 sparks."),682,539,18,Glass);
 Text(Done?TEXT("Reprise works on either route."):TEXT("Counterpoint needs both calls to miss."),682,574,16,Muted);
 Box(43,631,1195,1,Divider);
 Text(TEXT("D-pad or arrows    Inspect"),44,659,19,Muted);
 Box(391,645,491,48,Glass);
 Text(TEXT("A / Enter    Compare current offers"),636,657,20,BG,true);
 Text(TEXT("B / Esc    Route atlas"),1100,658,19,Ivory,true);
}
