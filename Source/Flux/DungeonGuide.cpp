#include "DungeonTrail.h"
#include "Field.h"
#include "VaultPlan.h"
#include "Campaign.h"
#include "Type.h"
#include "Engine/Canvas.h"

FString FDungeonTrail::Title()const
{
 return FString::Printf(TEXT("%s    /    %d of 3    /    %s"),*VaultPlan::Name(Visit.Zone),Visit.Room+1,
  Visit.Risk?TEXT("Veteran"):TEXT("Standard"));
}

FString FDungeonTrail::Aim(const AField& F)const
{
 const auto* R=Checkpoint(*F.P,Visit.Zone);
 if(!R)return {};
 if(AuroraRoute::Ready(*R))return Final()?TEXT("Cross the gate to claim your weapon."):TEXT("Find the open gate and cross it.");
 if(Final())return FString::Printf(TEXT("Defeat %s. The circuit is optional."),FluxRun::Name(33+Visit.Zone));
 if(R->Keys>=AuroraRoute::Gates(Visit.Room))return TEXT("Defeat both marked guards.");
 return FString::Printf(TEXT("At station %d, hold LT or right mouse."),Visit.Need(*R)+1);
}

FString FDungeonTrail::Brief(const AField& F)const
{
 const auto* R=Checkpoint(*F.P,Visit.Zone);
 if(!R)return TEXT("Dungeon clear");
 if(AuroraRoute::Ready(*R))return Final()?TEXT("Claim at exit"):TEXT("Gate open");
 if(Final())return FString::Printf(TEXT("Defeat %s"),FluxRun::Name(33+Visit.Zone));
 const int Need=Visit.Need(*R);
 return Need<0?FString::Printf(TEXT("Guards   %d / 2"),AuroraRoute::CountBits(R->Foes)):
   FString::Printf(TEXT("Find station   %d"),Need+1);
}

FString FDungeonTrail::Hint(const AField& F)const
{
 const auto* R=Checkpoint(*F.P,Visit.Zone);
 if(!R)return {};
 return FString::Printf(TEXT("Room %d / 3    Caches %d / 3"),Visit.Room+1,AuroraRoute::CountBits(R->Cabinets));
}

float FDungeonTrail::Progress(const AField& F)const
{
 const auto* R=Checkpoint(*F.P,Visit.Zone);
 if(!R||AuroraRoute::Ready(*R))return 1.f;
 if(Final()){
  for(const auto& B:F.Bots)if(B.VaultGuard==0&&B.Max>0)return FMath::Clamp(1.f-B.HP/B.Max,0.f,1.f);
  return 0.f;
 }
 const float Added=Hold.At>=0&&Hold.At==Visit.Need(*R)?Hold.Fill():0.f;
 return (float(AuroraRoute::CountBits(R->Foes)+R->Keys)+Added)/(2.f+AuroraRoute::Gates(Visit.Room));
}

void FDungeonTrail::Map(AFluxHUD& Hud,const AField& F,UCanvas& C,float A,float M,float K,float U)const
{
 const auto* R=Checkpoint(*F.P,Visit.Zone);
 const auto* Room=VaultPlan::Get(F.GetWorld());
 if(!R||!Room)return;
 const FLinearColor Gold(1,.58f,.17f),Ice(.16f,1,.82f),Grey(.56f,.69f,.82f);
 auto Point=[&](FVector Spot,FString Text,FLinearColor Tone){
  const float X=A+float(Spot.Y)*K,Y=M-float(Spot.X)*K;
  Hud.DrawRect(Tone,(X-12)*U,(Y-12)*U,24*U,24*U);
  Hud.DrawRect(FLinearColor(.004f,.011f,.027f),(X-10)*U,(Y-10)*U,20*U,20*U);
  FluxText(&C,Text,X*U,(Y-9)*U,16*U,Tone,true);
 };
 for(int I=0;I<3;++I){
  const bool On=(Visit.Linked(*R)&(1<<I))!=0;
  Point(Room->Goal[I],On?FString(TEXT("+")):FString::FromInt(I+1),On?Ice:Visit.Need(*R)==I?Gold:Grey);
 }
 Point(Room->Exit,TEXT("E"),AuroraRoute::Ready(*R)?Ice:Grey);
 if(R->Cabinets&(1<<Visit.Room))Point(Room->Chest,TEXT("+"),Ice);
 for(const auto& B:F.Bots)if(B.VaultGuard>=0)Point(B.Pos,B.Boss()?TEXT("B"):TEXT("G"),Gold);
}

void FDungeonTrail::Guide(AFluxHUD& Hud,const AField& F,UCanvas& C)const
{
 if(F.Dead||F.Clear||!Valid(F))return;
 const auto* Room=VaultPlan::Get(F.GetWorld());
 if(!Room)return;
 const auto& R=F.P->DungeonStops[Visit.Zone];
 const int Need=Visit.Need(R);
 const bool Gate=AuroraRoute::Ready(R),Cache=(R.Cabinets&(1<<Visit.Room))!=0;
 const FLinearColor Dark(.004f,.012f,.023f,.91f),Mint(.16f,1,.82f),Gold(1,.62f,.21f),White(.92f,.98f,1),Grey(.6f,.72f,.79f);
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f),W=C.SizeX/U,H=C.SizeY/U,X=W*.5f,M=H*.5f;
 const float Y=F.OutputCab.Applied.Compact?98.f:125.f;
 auto Rect=[&](float L,float T,float Width,float Height,FLinearColor Tint){Hud.DrawRect(Tint,L*U,T*U,Width*U,Height*U);};
 auto Label=[&](const FString& Text,float L,float T,float Size,FLinearColor Tint,bool Center=false){
  FluxText(&C,Text,L*U,T*U,Size*U,Tint,Center);
 };
 Rect(30,Y,266,54,Dark);
 const bool Charge=Need>=0&&(!Gate||Final());
 if(Warning>0&&Need>=0){
  Label(TEXT("Wrong station"),48,Y+5,16,Gold);
  Label(FString::Printf(TEXT("Next   %d     /     Links kept"),Need+1),48,Y+28,15,White);
 }else if(Charge){
  FString RowText;
  for(int I=0;I<AuroraRoute::Slots(Visit.Room);++I){
   if(I)RowText+=TEXT("   ");
   if(I==R.Keys)RowText+=TEXT("[");
   RowText+=FString::FromInt(1+AuroraRoute::Station(Visit.Campaign,Visit.Zone,Visit.Run,Visit.Room,I));
   if(I==R.Keys)RowText+=TEXT("]");
  }
  Label(FString(Final()?TEXT("Bonus   "):TEXT("Order   "))+RowText,48,Y+5,16,Glow>0?Mint:White);
  Label(TEXT("Hold LT / RMB on the pad"),48,Y+28,15,Gold);
 }else{
  Label(Gate?TEXT("Walk through the open gate"):Final()?TEXT("Circuit online"):TEXT("Clear both marked guards"),48,Y+5,16,Gate?Mint:White);
  Label(Cache?TEXT("Cache collected"):TEXT("A hidden cache remains"),48,Y+28,15,Grey);
 }
 const bool Pulse=Visit.Risk&&Surge>0&&Surge<2.f&&!Gate;
 if(Pulse){
  Rect(30,Y+57,266,31,Dark);
  Label(FString::Printf(TEXT("Pulse in  %.1fs    /    Move"),Surge),48,Y+63,16,Gold);
 }
 // Keep pad interaction clear of the weapon charge meter and reticle.
 const float Action=Y+(Pulse?92.f:58.f);
 if(Exit.Time>0){
  Rect(30,Action,266,35,Dark);
  Label(TEXT("Crossing gate"),48,Action+5,17,Mint);
  Rect(34,Action+30,float(258*Exit.Time/.36),4,Mint);
 }else if(NextMark>=0&&Charge){
  Rect(30,Action,266,35,Dark);
  Label(NextMark==Need?TEXT("Hold LT / RMB    Link"):FString::Printf(TEXT("Next station    %d"),Need+1),48,Action+5,17,NextMark==Need?Mint:Gold);
  if(NextMark==Need)Rect(34,Action+30,258*Hold.Fill(),4,Mint);
 }
 if(F.Aim>.65f)return;
 const auto Here=F.GetActorLocation();
 auto Pin=[&](FVector At,const FString& Text,FLinearColor Tint,bool Edge){
  const int Meters=FMath::RoundToInt(FVector::Dist2D(Here,At)*.01);
  if(Meters<2)return;
  const auto Pixel=Hud.Project(At+FVector(0,0,230));
  const float PX=float(Pixel.X/U),PY=float(Pixel.Y/U);
  const bool Inside=Pixel.Z>0&&PX>=82&&PX<=W-82&&PY>=(PX<368?Action+50:200.f)&&PY<=H-200;
  if(!Inside&&!Edge)return;
  const bool Right=FVector::DotProduct(At-Here,FRotator(0,F.GetControlRotation().Yaw+90.,0).Vector())>0.;
  const float CX=Inside?PX:Right?W-92.f:92.f;
  const float CY=Inside?((FMath::Abs(PX-X)<105&&FMath::Abs(PY-M)<61)?M-76:PY):M-34;
  const FString Caption=FString::Printf(TEXT("%s%s  %d m%s"),!Inside&&!Right?TEXT("<  "):TEXT(""),*Text,Meters,!Inside&&Right?TEXT("  >"):TEXT(""));
  Rect(CX-68,CY-12,136,25,Dark);Rect(CX-12,CY+12,24,2,Tint);
  Label(Caption,CX,CY-10,16,Tint,true);
 };
 if(Gate)Pin(Room->Exit,TEXT("Exit"),Mint,true);
 else if(Need>=0)Pin(Room->Goal[Need],FString::Printf(TEXT("Pad %d"),Need+1),Gold,!Final());
 if(!Gate)for(const auto& B:F.Bots)if(B.VaultGuard>=0&&!B.Boss()){
  if(Need<0)Pin(B.Pos,TEXT("Guard"),Gold,true);
  else Pin(B.Pos,TEXT("Guard"),Gold,false);
 }
}
