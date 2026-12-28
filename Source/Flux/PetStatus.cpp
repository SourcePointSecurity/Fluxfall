#include "PetTeam.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"

void FPetTeam::Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 if(!F.P||F.Menu||F.Practice||F.Proof.Active||F.Dead||F.Clear||!F.Ready||F.Wait>0)return;
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f),Y=C.SizeY/U-151;
 const FLinearColor Night(.004f,.012f,.023f,.94f),Paper(.92f,.97f,1),Gold(1,.68f,.2f);
 if(!FieldPet::Valid(Id)){
  if(F.Shield<=0&&!F.OutputCab.Applied.Compact&&F.Age>5&&F.Age<16&&F.P->Wave<=2&&F.P->Kills<48&&
     !F.P->PetXP.ContainsByPredicate([](int Score){return Score>0;})){
   HUD.DrawRect(Night,30*U,Y*U,310*U,31*U);
   FluxText(&C,TEXT("Up / K    Skills     then RT / P    Pets"),44*U,(Y+6)*U,16*U,Gold);
  }
  return;
 }
 const float X=F.Shield>0?176.f:30.f,W=340-X;
 const bool Narrow=F.Shield>0;
 const auto Color=Ink(Id);
 const auto& Card=FieldPet::Card(Id);
 const bool Mark=MarkTime>0&&Marked.IsValid();
 const int Bond=FieldPet::Level(FieldPet::XP(*F.P,Id));
 const FString Tag=FString(ANSI_TO_TCHAR(Card.Name)).ToUpper();
 FString State;
 if(Toast>0)State=FString::Printf(TEXT("BOND %d  +1"),LastLevel);
 else if(Charge>0)State=TEXT("READY");
 else if(Follow>0)State=TEXT("ECHO");
 else if(Mark)State=FString::Printf(TEXT("+%.0f%%  %.1fs"),MarkScale*100,MarkTime);
 else if(Cooldown<=.15f)State=TEXT("WATCH");
 else State=FString::Printf(TEXT("%.1fs"),Cooldown);
 HUD.DrawRect(Night,X*U,Y*U,W*U,31*U);
 const float Bar=Period>.01f?1.f-FMath::Clamp(Cooldown/Period,0.f,1.f):1.f;
 HUD.DrawRect(Color,X*U,(Y+28)*U,W*Bar*U,3*U);
 const bool Detail=!Narrow&&!F.OutputCab.Applied.Compact;
 const FString Name=Detail?FString::Printf(TEXT("%s  %d"),*Tag,Bond):Tag;
 FluxText(&C,Name,(X+10)*U,(Y+6)*U,(Narrow?14:16)*U,Color);
 if(Detail){
  const FString Center=Toast>0?FString(TEXT("Up / K   Skills")):Focus>0?Result:FString(ANSI_TO_TCHAR(Card.Signature));
  FluxText(&C,Center,(X+157)*U,(Y+7)*U,(Center.Len()>17?13:15)*U,Paper,true);
 }
 FluxText(&C,State,(340-(Narrow?49:44))*U,(Y+6)*U,(Narrow?14.f:16.f)*U,Toast>0?Gold:Mark?Color:Paper,true);
}
