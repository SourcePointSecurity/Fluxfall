#include "BossBrands.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

UTexture2D* FBossBrands::Picture(int Kind)
{
 if(!HuntBrand::Valid(Kind))return nullptr;
 static TStrongObjectPtr<UTexture2D> Cache[2];
 static bool Attempted[2]={};
 if(!Attempted[Kind-1]){
  Attempted[Kind-1]=true;
  const FString File=FPaths::ProjectContentDir()/TEXT("Portraits")/
   (Kind==1?TEXT("Furnaceback.png"):TEXT("Rayvolt.png"));
  if(FPaths::FileExists(File))Cache[Kind-1].Reset(FImageUtils::ImportFileAsTexture2D(File));
 }
 return Cache[Kind-1].Get();
}
void FBossBrands::Draw(AFluxHUD& H,const AField& F,UCanvas& C)const
{
 if(!Active||!CanView(F)||F.P->Owned[F.Cursor]!=Viewing)return;
 const auto& P=*F.P;
 const int Current=Worn(P,Viewing);
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
 const float X0=(C.SizeX-1280*U)*.5f,Y0=(C.SizeY-720*U)*.5f;
 const FLinearColor Night(.003f,.009f,.019f),BG(.009f,.021f,.039f),Panel(.019f,.042f,.071f),
  Line(.060f,.117f,.169f),White(.92f,.97f,1),Grey(.53f,.695f,.79f),Quiet(.29f,.43f,.52f),
  Mint(.15f,.94f,.78f),Gold(1,.72f,.29f);
 auto Box=[&](float X,float Y,float W,float A,FLinearColor Tint){H.DrawRect(Tint,X0+X*U,Y0+Y*U,W*U,A*U);};
 auto Rule=[&](float X,float Y,float A,float B,float W,FLinearColor Tint){
  H.DrawLine(X0+X*U,Y0+Y*U,X0+A*U,Y0+B*U,Tint,W*U);
 };
 auto Text=[&](const FString& S,float X,float Y,float Height,FLinearColor Tint,bool Align=false){
  FluxText(&C,S,X0+X*U,Y0+Y*U,Height*U,Tint,Align);
 };
 H.DrawRect(Night,0,0,C.SizeX,C.SizeY);
 Box(0,0,1280,720,BG);
 Text(TEXT("ARMORY     /     FORGE"),44,22,16,Mint);
 Text(TEXT("Boss brands"),42,46,44,White);
 Text(P.Gun(Viewing).Name,395,35,29,P.LootColor(Viewing));
 Text(Current?FString::Printf(TEXT("Fitted    /    %s   %d"),Name(Current),Tier(P,Current)):FString(TEXT("Free socket")),395,77,18,Grey);
 Text(TEXT("One brand per weapon"),914,39,19,White);
 Text(TEXT("A fit costs nothing. Swap at any time."),914,72,16,Grey);
 for(int K=1;K<=2;++K){
  const float X=K==1?44:650;
  const auto Color=Ink(K);
  const bool Hot=Selected==K,Hover=F.Pointer.Over(X,134,586,425);
  int R=Tier(P,K);
  const int Preview=FMath::Max(1,R);
  Box(X,134,586,425,Hot||Hover?Line:Panel);
  Box(X,134,586,Hot?5:2,Hot?Color:Quiet);
  Box(X+1,139,584,226,K==1?FLinearColor(.066f,.034f,.039f):FLinearColor(.012f,.043f,.081f));
  // Fixed concentric instrument lines under a transparent Cycles portrait.
  for(int Arc=0;Arc<3;++Arc){
   float Radius=65.f+17*Arc;
   for(int N=0;N<72;++N){
    if((N+6*Arc)%24<3)continue;
    const double A=N*UE_PI/36.,B=A+UE_PI/36.;
    FLinearColor Stroke=Color;Stroke.A=.26f-Arc*.05f;
    Rule(X+126+Radius*FMath::Cos(A),251+Radius*FMath::Sin(A),X+126+Radius*FMath::Cos(B),251+Radius*FMath::Sin(B),Arc==0?2:1,Stroke);
   }
  }
  if(auto* Pic=Picture(K))H.DrawTexture(Pic,X0+(X+7)*U,Y0+133*U,236*U,236*U,0,0,1,1);
  else Text(K==1?TEXT("FIRE"):TEXT("LIGHTNING"),X+126,235,23,Color,true);
  const float L=X+245;
  Text(K==1?TEXT("FURNACEBACK    /    FIRE"):TEXT("RAYVOLT    /    LIGHTNING"),L,165,16,Color);
  Text(Name(K),L-2,198,40,White);
  Text(R?FString::Printf(TEXT("Rank %d of 3"),R):FString(TEXT("Unclaimed")),L,256,20,R?White:Grey);
  for(int I=0;I<3;++I)Box(L+88*I,291,81,7,I<R?Color:Line);
  Text(Current==K?TEXT("FITTED"):R==3?TEXT("MASTERED"):R?TEXT("AVAILABLE"):TEXT("DEFEAT THIS BOSS"),L,317,16,Current==K?Mint:Color);
  Text(K==1?TEXT("Focus fire"):TEXT("Chain lightning"),X+23,381,25,White);
  Text(K==1?TEXT("Land four hits on one enemy. Crits count twice."):
                 TEXT("Land four hits. Crits or target changes count twice."),X+23,423,18,Grey);
  if(K==1){
   Text(FString::Printf(TEXT("+%d%% direct weapon damage for %.1fs"),HuntBrand::Bonus(Preview),HuntBrand::Duration),X+23,455,21,Color);
   Text(TEXT("2.9s between bursts. Swapping clears the heat."),X+23,489,17,Grey);
  }else{
   Text(FString::Printf(TEXT("%d%% of DPS to %d %s within %.1f m"),HuntBrand::Percent(Preview),Preview,Preview==1?TEXT("foe"):TEXT("foes"),HuntBrand::Reach(Preview)*.01),X+23,455,21,Color);
   Text(FString::Printf(TEXT("Alone? Recover %d mana instead. 1.35s recharge."),HuntBrand::Refund(Preview)),X+23,489,17,Grey);
  }
  const int Next=FMath::Min(3,R+1);
  const auto Footer=R==3?FString(TEXT("Further wins give more alloy and weapon XP.")):
    K==1?FString::Printf(TEXT("Next win    /    Rank %d     +%d%% damage"),Next,HuntBrand::Bonus(Next)):
    FString::Printf(TEXT("Next win    /    Rank %d     %d%% DPS to %d"),Next,HuntBrand::Percent(Next),Next);
  Text(Footer,X+23,524,16,Hot?Gold:Grey);
 }
 const auto Toner=Ink(Selected);
 const bool JustChanged=!Toast.IsEmpty()&&F.Clock<ToastUntil;
 if(JustChanged)Text(Toast,44,584,19,Mint);
 else{
  Text(TEXT("Hunts begin in sector 2. Hit a glowing vent or coil during the warning for a higher loot tier."),44,568,18,White);
  Text(P.JourneyId==1?TEXT("Stormfront hunts start in sector 10 or 11 on signed routes. Their first clear adds another loot tier and up to 64 bond XP."):
   TEXT("Stormfront hunts can appear from sector 17. Their first clear adds another loot tier and up to 64 bond XP."),44,598,16,Grey);
 }
 auto Button=[&](float X,float W,FString S,FLinearColor Color,bool Bright){
  const bool On=Bright||F.Pointer.Over(X,636,W,55);
  Box(X,636,W,55,On?Color:Panel);
  Text(S,X+W*.5f,651,19,On?Night:Color,true);
 };
 Button(44,254,!Tier(P,Selected)?TEXT("A / Enter    Locked"):Selected==Current?TEXT("A / Enter    Fitted"):TEXT("A / Enter    Fit"),Toner,Tier(P,Selected)&&Selected!=Current);
 Button(311,215,TEXT("X / R    Remove"),Current?White:Quiet,false);
 Text(TEXT("D-pad, stick or arrows    /    Browse"),766,652,17,Grey,true);
 Button(1008,228,TEXT("B / Esc    Forge"),White,false);
}
void FBossBrands::Combat(AFluxHUD& H,const AField& F,UCanvas& C)const
{
 if(!F.P||F.Menu||F.Dead||F.Clear||!F.Ready||F.Wait>0||F.Proof.Active)return;
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
 if(U<=0)return;
 const float W=C.SizeX/U,A=C.SizeY/U;
 if(Live(F)){
  auto Color=Ink(Meter.Kind);
  const bool ActiveNow=Meter.Active(F.Age)||Flash>0;
  const bool Cooling=F.Age<Meter.Lock&&!ActiveNow;
  // The left rail of the ammo panel stays clear even with a pattern fitted.
  for(int I=0;I<HuntBrand::Slots;++I){
   const float Travel=F.Age-Meter.Lock+(Meter.Kind==1?HuntBrand::Recovery:HuntBrand::ArcRest);
   const float Fill=Cooling?FMath::Clamp(Travel/(Meter.Kind==1?HuntBrand::Recovery:HuntBrand::ArcRest),0.f,1.f):0;
   auto Shade=Color;
   Shade.A=ActiveNow||Meter.Charge>I?1.f:Cooling&&Fill*HuntBrand::Slots>I?.55f:.21f;
   H.DrawRect(Shade,(W-340)*U,(A-49-I*21)*U,7*U,18*U);
  }
  if(ActiveNow&&F.Relay<=0&&!F.SaveFail&&F.Bind<=0){
   const auto Label=Meter.Kind==1?FString::Printf(TEXT("Kilnheart     +%d%%     %.1fs"),HuntBrand::Bonus(Meter.Tier),FMath::Max(0.f,Meter.Until-F.Age)):
     FString(TEXT("Stormwake"));
   H.DrawRect(FLinearColor(.003f,.011f,.026f,.9f),(W-287)*U,(A-181)*U,257*U,27*U);
   FluxText(&C,Label,(W-158)*U,(A-178)*U,16*U,Color,true);
  }
 }
 if(F.Age>=NoticeUntil||Notice.IsEmpty()||F.SaveFail||F.BossReportTime>0||F.BossPact.Main)return;
 const float Top=F.ToastTime>0?171.f:104.f;
 const float X=W*.5f;
 H.DrawRect(FLinearColor(.002f,.009f,.021f,.93f),(X-276)*U,Top*U,552*U,55*U);
 FluxText(&C,Notice,X*U,(Top+4)*U,18*U,FLinearColor(.22f,1,.82f),true);
 FluxText(&C,Detail,X*U,(Top+30)*U,15*U,FLinearColor(.90f,.94f,1),true);
}
