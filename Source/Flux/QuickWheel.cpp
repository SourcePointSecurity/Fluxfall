#include "Quickdraw.h"
#include "Field.h"
#include "Engine/Canvas.h"
#include "LootUI.h"
#include "AuroraRender.h"
#include "Type.h"

void FQuickdraw::Draw(AFluxHUD* HUD,const AField& F,UCanvas* Canvas)const
{
 if(!Active||!HUD||!Canvas||!F.P)return;
 const auto& P=*F.P;
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float X0=(Canvas->SizeX-1280*U)*.5f,Y0=(Canvas->SizeY-720*U)*.5f;
 const FLinearColor Ink(.009f,.015f,.028f),Card(.024f,.047f,.078f),Edge(.088f,.156f,.21f),
   Dim(.48f,.63f,.72f),White(.91f,.97f,1),Teal(.13f,.92f,.8f),Gold(1,.65f,.22f),Amber(1,.42f,.2f);
 auto Rect=[&](float X,float Y,float W,float H,FLinearColor C){HUD->DrawRect(C,X0+X*U,Y0+Y*U,W*U,H*U);};
 auto Line=[&](float X,float Y,float A,float B,FLinearColor C,float Width=1){HUD->DrawLine(X0+X*U,Y0+Y*U,X0+A*U,Y0+B*U,C,Width*U);};
 auto Text=[&](const FString& S,float X,float Y,float Size,FLinearColor C,bool Center=false){
  FluxText(Canvas,S,X0+X*U,Y0+Y*U,Size*U,C,Center);
 };
 auto Rounds=[&](int Id){
  if(P.Equipped==Id)return F.Ammo;
  auto* N=F.Mags.Find(Id);
  return N?FMath::Min(*N,P.MagazineFor(Id)):P.MagazineFor(Id);
 };
 auto Mag=[&](int Id){return FString::Printf(TEXT("%d / %d"),Rounds(Id),P.MagazineFor(Id));};
 const int Slot=P.QuickId(At),Focus=Setup?Candidate:Slot,Compare=Setup?Slot:P.Equipped;
 const bool Empty=Focus<0;
 const auto Accent=Confirm?Gold:Teal;
 const bool Enabled=P.QuickEnabled;
 HUD->DrawRect(FLinearColor(.003f,.007f,.013f,.84f),0,0,float(Canvas->SizeX),float(Canvas->SizeY));
 Rect(32,24,1216,46,Ink);Rect(32,24,5,46,Accent);
 Text(Setup?TEXT("QUICKDRAW    /    SETUP"):TEXT("QUICKDRAW"),52,33,26,White);
 Text(F.Practice?TEXT("GAUNTLET   /   SESSION ONLY"):TEXT("COMBAT PAUSED"),500,39,16,Dim,true);
 const TCHAR* Off=P.Edges.Layout==1?TEXT("OFF     D-pad left strikes"):P.Edges.Layout==2?TEXT("OFF     R3 casts Nova"):TEXT("OFF     R3 strikes");
 const TCHAR* CrewKey=P.Edges.Layout==1?(Enabled?TEXT("LT+R3 / H   Crew"):TEXT("R3 / H   Crew")):TEXT("LEFT / H   Crew");
 Text(Enabled?TEXT("ON     R3 / V / MIDDLE    Wheel"):Off,700,36,18,Enabled?Teal:Gold);
 Text(CrewKey,1060,36,18,White);

 constexpr float CX=342,CY=326;
 constexpr float DX[]={0,1,1,0,-1,-1},DY[]={-1,-.5f,.5f,1,.5f,-.5f};
 for(int I=0;I<6;++I){
  int J=(I+1)%6;
  Line(CX+DX[I]*196,CY+DY[I]*188,CX+DX[J]*196,CY+DY[J]*188,Edge,2);
  Line(CX,CY,CX+DX[I]*198,CY+DY[I]*188,I==At?Accent:Edge,I==At?4.f:1.f);
 }
 for(int I=0;I<72;++I){
  const double R=I*5./QuickRules::Degrees;
  const float X=float(FMath::Sin(R)),Y=float(-FMath::Cos(R));
  const bool Lit=(I+6)/12%6==At;
  Line(CX+X*78,CY+Y*78,CX+X*(Lit?90:83),CY+Y*(Lit?90:83),Lit?Accent:Edge,3);
  Line(CX,CY,CX+X*72,CY+Y*72,Ink,7);
 }
 if(Pointer.Mouse||Pointer.Analog){
  const float X=CX+float(Pointer.X)*96,Y=CY-float(Pointer.Y)*96;
  Rect(X-6,Y-6,12,12,Ink);Rect(X-4,Y-4,8,8,White);
 }
 Text(Confirm?TEXT("CONFIRM"):Setup?TEXT("SLOT"):TEXT("DRAW"),CX,CY-37,16,Accent,true);
 Text(FString::Printf(TEXT("0%d"),At+1),CX,CY-16,39,White,true);
 Text(Setup?(Enabled?TEXT("ON"):TEXT("OFF")):TEXT("PAUSED"),CX,CY+26,15,Dim,true);
 for(int I=0;I<6;++I){
  const float X=CX+DX[I]*208-101,Y=CY+DY[I]*194-46;
  const int Id=P.QuickId(I);const bool Hot=At==I;
  const auto Tint=Id>=0?P.LootColor(Id):Dim;
  Rect(X-2,Y-2,206,96,Hot?Accent:Edge);
  Rect(X,Y,202,92,Hot?FLinearColor(.036f+.25f*Pulse,.107f,.139f):Card);
  Rect(X,Y,4,92,Hot?Accent:Tint);
  Text(FString::Printf(TEXT("0%d"),I+1),X+13,Y+8,16,Hot?Accent:Dim);
  Text(Id<0?TEXT("OPEN"):Id==P.Equipped?TEXT("IN HAND"):P.Roll(Id).Favorite?TEXT("PINNED"):P.RarityName(Id),X+52,Y+8,16,Id==P.Equipped?Gold:Tint);
  if(Id<0){
   Text(TEXT("Empty slot"),X+13,Y+32,20,Dim);
   Text(Setup?TEXT("Assign or fill"):TEXT("Assign in Forge"),X+13,Y+62,16,Dim);
  }else{
   FString Name=P.Gun(Id).Name;
   Text(Name,X+13,Y+32,FMath::Min(21.f,310.f/FMath::Max(Name.Len(),1)),White);
   Text(Mag(Id),X+13,Y+62,17,Rounds(Id)?White:Amber);
   Text(FString::Printf(TEXT("MK %d"),P.GunLevel(Id)),X+124,Y+62,16,Dim);
  }
 }
 Rect(670,85,578,493,Ink);
 if(!Empty){
  const auto Tint=P.LootColor(Focus);
  Rect(670,85,578,4,Tint);
  Text(FString::Printf(TEXT("%s    /    %s    /    MK %d"),Setup?TEXT("FROM FORGE"):TEXT("SELECTED"),P.RarityName(Focus),P.GunLevel(Focus)),691,102,17,Tint);
  Text(P.Gun(Focus).Name,691,125,29,White);
  Text(FString::Printf(TEXT("PRISM   %s + %s"),Prism::Name(P.PrismPart(Focus,0)),Prism::Name(P.PrismPart(Focus,1))),691,163,17,Dim);
  FluxArmory::Preview(Canvas,AuroraBook::Preview(Focus,P.Gun(Focus).Model),FAuroraRig::InstrumentPreview(P,Focus),FVector2D(X0+U*962,Y0+U*237),U*.83f);
  const FString Behavior=P.WeaponBehavior(Focus);
  Text(Behavior.IsEmpty()?FString::Printf(TEXT("Signature    /    %s"),P.SignatureName(Focus)):Behavior,959,293,19,Teal,true);
  Rect(684,326,550,35,Card);
  const FString Other=Compare<0?FString(TEXT("Empty")):FString(P.Gun(Compare).Name);
  Text(Setup?TEXT("IN SLOT"):TEXT("IN HAND"),695,334,16,Dim);
  Text(Other,797,334,17,White);
  Text(Setup?TEXT("PROPOSED"):TEXT("SELECTED"),1150,334,16,Tint,true);
  auto Row=[&](int N,FString Key,auto Format,auto Value,bool Smaller=false){
   const float Y=370+N*32.f;
   const double Diff=Compare<0?0.:(Value(Focus)-Value(Compare))*(Smaller?-1.:1.);
   Text(Key,695,Y,17,Dim);
   Text(Compare>=0?Format(Compare):FString(TEXT("-")),994,Y,17,White,true);
   Text(Format(Focus),1150,Y,18,Diff>.005?Teal:Diff<-.005?Gold:White,true);
  };
  auto Damage=[&](int Id){return P.DamageFor(Id)*P.Gun(Id).Pellets;};
  auto Dps=[&](int Id){return P.DPSFor(Id);};
  auto Load=[&](int Id){return P.ReloadFor(Id);};
  auto Cone=[&](int Id){return QuickRules::Diameter(P.SpreadFor(Id),Distance);};
  Row(0,TEXT("Rounds loaded"),Mag,Rounds);
  Row(1,TEXT("Base hit  /  all pellets"),[&](int Id){return FString::Printf(TEXT("%.0f"),Damage(Id));},Damage);
  Row(2,TEXT("Base cycle DPS"),[&](int Id){return FString::Printf(TEXT("%.0f"),Dps(Id));},Dps);
  Row(3,TEXT("Reload"),[&](int Id){return FString::Printf(TEXT("%.2f s"),Load(Id));},Load,true);
  Row(4,FString::Printf(TEXT("Hip cone at %.1f m"),Distance),[&](int Id){return FString::Printf(TEXT("%.2f m"),Cone(Id));},Cone,true);
  Text(Visible?TEXT("Nearest visible foe ahead. Base spread, before aiming or mods."):TEXT("15 m reference. Base spread, before aiming or mods."),695,539,16,Dim);
 }else{
  Text(TEXT("OPEN SLOT"),959,253,26,Teal,true);
  Text(TEXT("Highlight any owned weapon in the Armory."),959,300,19,White,true);
  Text(TEXT("L3 / T   Forge     then     VIEW / BKSP   Quickdraw"),959,337,18,Dim,true);
 }
 Text(TEXT("Right stick   /   mouse    Aim      D-pad   /   scroll    Step      1-6    Slot"),342,572,16,Dim,true);
 Rect(32,598,1216,90,Ink);Rect(32,598,1216,2,Edge);
 FString Hint=Notice;
 if(Hint.IsEmpty()){
  if(Setup)Hint=Enabled?TEXT("Assign the highlighted Forge gun. A second press confirms any exchange."):TEXT("Enable to open the wheel on foot with R3, V or middle click. Empty wheels fill automatically.");
  else if(!Empty&&!Rounds(Focus))Hint=TEXT("This magazine is empty. Switch and reload, or choose a loaded weapon.");
  else if(F.Reload>0)Hint=TEXT("Drawing a different gun cancels this reload. Your current magazine is retained.");
  else Hint=TEXT("Pin two guns to limit cycling to favorites. Tap Y or press Q to cycle. Wheel slots stay independent.");
 }
 Text(Hint,54,609,18,Confirm?Gold:White);
 Text(Setup?TEXT("A / ENTER / CLICK   Assign"):TEXT("A / ENTER / CLICK   Draw"),54,650,17,Accent);
 if(Setup){
  Text(Enabled?TEXT("Y / C   Disable"):TEXT("Y / C   Enable"),346,650,17,Teal);
  Text(TEXT("LB / V   Fill gaps"),535,650,17,White);
  Text(TEXT("X / R   Clear"),739,650,17,White);
 }else Text(Remember>=0?FString::Printf(TEXT("X / R   Last weapon     %s"),P.Gun(Remember).Name):FString(TEXT("X / R   Last weapon unavailable")),383,650,17,Remember>=0?White:Dim);
 Text(Confirm?TEXT("B / ESC   Cancel edit"):Setup?TEXT("B / ESC   Forge"):TEXT("B / ESC   Resume"),1001,650,17,White);
}
