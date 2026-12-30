#include "PetDesk.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace PetPairsUI
{
 using Color=FLinearColor;
 struct FPage
 {
  AFluxHUD& Hud;
  UCanvas& Canvas;
  const float U,X0,Y0;
  const Color Ink{.003f,.009f,.018f},Base{.008f,.021f,.04f},Panel{.018f,.043f,.076f},
   Line{.045f,.098f,.15f},White{.94f,.98f,1},Pale{.58f,.74f,.83f},Dim{.37f,.53f,.64f},
   Gold{1,.67f,.22f},Mint{.18f,.96f,.82f},Peach{1,.48f,.30f},Tone;
  FPage(AFluxHUD& H,UCanvas& C,int Pet):Hud(H),Canvas(C),U(FMath::Min(C.SizeX/1280.f,C.SizeY/720.f)),
   X0((C.SizeX-1280*U)*.5f),Y0((C.SizeY-720*U)*.5f),Tone(FPetTeam::Ink(Pet)){}
  void Box(float X,float Y,float W,float H,Color C){
   Hud.DrawRect(C,X0+X*U,Y0+Y*U,W*U,H*U);
  }
  void Bar(float X,float Y,float X2,float Y2,Color C,float W=1.4f){
   Hud.DrawLine(X0+X*U,Y0+Y*U,X0+X2*U,Y0+Y2*U,C,FMath::Max(1.f,W*U));
  }
  void Text(const FString& S,float X,float Y,float W,float Size,Color C,bool Mid=false){
   const float H=FMath::Clamp(W/(.51f*FMath::Max(1,S.Len())),15.f,Size);
   FluxText(&Canvas,S,X0+X*U,Y0+(Y+(Size-H)*.5f)*U,H*U,C,Mid);
  }
  void Jewel(float X,float Y,float R,Color C,float W=2.f){
   Bar(X-R,Y,X,Y-R,C,W);Bar(X,Y-R,X+R,Y,C,W);
   Bar(X+R,Y,X,Y+R,C,W);Bar(X,Y+R,X-R,Y,C,W);
  }
  void Badge(float X,float Y,bool Won,bool Next){
   const Color C=Won?Gold:Next?Tone:Dim;
   Box(X-20,Y-7,40,14,Panel);
   if(Won){
    Bar(X-4,Y+8,X-7,Y+17,Gold,4.f);Bar(X+4,Y+8,X+7,Y+17,Gold,4.f);
   }
   Jewel(X,Y,13,C,Won||Next?2.6f:1.5f);
   if(Won){
    Bar(X-5,Y,X-1,Y+4,C,2.f);Bar(X-1,Y+4,X+5,Y-4,C,2.f);
   }else if(Next)Jewel(X,Y,6,C,1.5f);
  }
  void Medals(int Pet,int Marks){
   const int Tier=PetLaurel::Tier(Marks);
   Box(46,242,300,310,Panel);Box(46,242,300,3,Tone);
   for(int J=0;J<48;++J){
    const float A=2*PI*J/48,B=2*PI*(J+1)/48;
    const float X=120,Y=316;
    Bar(X+60*FMath::Cos(A),Y+60*FMath::Sin(A),X+60*FMath::Cos(B),Y+60*FMath::Sin(B),Line);
    if(!(J%3))Bar(X+62*FMath::Cos(A),Y+62*FMath::Sin(A),X+65*FMath::Cos(A),Y+65*FMath::Sin(A),Dim);
   }
   if(auto* Art=FPetDesk::Picture(Pet))Hud.DrawTexture(Art,X0+50*U,Y0+246*U,140*U,140*U,0,0,1,1);
   else Text(ANSI_TO_TCHAR(FieldPet::Card(Pet).Name),120,300,102,24,Tone,true);
   Text(FString::Printf(TEXT("%d %s"),Marks,Marks==1?TEXT("medal"):TEXT("medals")),197,265,143,25,White);
   Text(FString::Printf(TEXT("Tier %d of 5"),Tier),197,301,139,20,Tier?Gold:Pale);
   Text(Tier==5?FString(TEXT("Top tier")):
    FString::Printf(TEXT("%d to next tier"),PetLaurel::Goals[Tier]-Marks),197,334,140,17,Pale);
   Box(81,400,230,2,Line);
   if(Tier>1)Box(81,400,57.5f*(Tier-1),2,Gold);
   for(int I=0;I<5;++I){
    const float X=81+I*57.5f;
    Badge(X,401,I<Tier,I==Tier);
    Text(FString::FromInt(PetLaurel::Goals[I]),X,424,47,18,I<Tier?Gold:I==Tier?Tone:Pale,true);
   }
   Box(63,456,266,1,Line);
   Text(TEXT("Earn medals at any bond."),62,465,268,19,Tone);
   Text(TEXT("Have this pet hit an enemy before"),62,493,271,17,White);
   Text(TEXT("a district's first boss payout."),62,516,271,17,White);
  }
  void Branch(int Pet,int Tree,int Before,int After,int Selected){
   const bool Linked=Selected==Tree||(Selected+1)%3==Tree;
   const float X=358+296.f*Tree;
   const int Old=FieldPet::Spent(Before,Tree),New=FieldPet::Spent(After,Tree);
   const auto Title=Linked?Tone:Pale;
   Box(X,242,284,310,Panel);Box(X,242,284,3,Linked?Tone:Line);
   Text(ANSI_TO_TCHAR(FieldPet::Card(Pet).Branch[Tree]),X+13,256,181,23,Title);
   Text(FString::Printf(TEXT("%d / 6"),New),X+244,258,66,20,Title,true);
   Text(TEXT("TALENT"),X+14,292,140,16,Pale);
   Text(TEXT("NOW"),X+198,292,59,16,Pale,true);
   Text(TEXT("PLAN"),X+251,292,60,16,White,true);
   for(int J=0;J<5;++J){
    const float Y=313+35.f*J;
    const int Id=Tree*FieldPet::Rows+J;
    const int A=FieldPet::Rank(Before,Id),B=FieldPet::Rank(After,Id),Cap=FieldPet::Cap(Id);
    const bool End=J==4;
    const auto Hue=A>B?Peach:B>A?Mint:B?White:Dim;
    if(End)Box(X+7,Y,270,34,Ink);else Box(X+13,Y,258,1,Line);
    if(A!=B)Box(X+8,Y+6,3,23,Hue);
    if(End)Jewel(X+24,Y+17,6,Linked?Gold:Dim);
    Text(ANSI_TO_TCHAR(FieldPet::Talent(Pet,Id).Label),X+(End?38:17),Y+7,End?131:149,
     18,End&&Linked?Gold:A||B?White:Pale);
    Text(FString::Printf(TEXT("%d/%d"),A,Cap),X+198,Y+7,47,18,A?White:Dim,true);
    Text(FString::Printf(TEXT("%d/%d"),B,Cap),X+251,Y+7,47,18,Hue,true);
   }
   const auto& R=PetTraining::Rule(Pet,Tree);
   Text(ANSI_TO_TCHAR(R.Pattern),X+142,493,264,17,New==6?Gold:Linked?Tone:Pale,true);
   Text(ANSI_TO_TCHAR(R.Result),X+142,518,266,15,New==6?White:Pale,true);
   if(Old>New)Box(X+5,546,274,2,Peach);
  }
 };
}

void FPetDesk::PairView(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const
{
 using namespace PetPairsUI;
 if(!F.P||!PetLaurel::Choice(Pair))return;
 FPage D(HUD,Canvas,Pet);
 const auto& P=*F.P;
 const auto& Spec=FieldPet::Card(Pet);
 const int Current=FieldPet::Code(P,Pet),Bond=FieldPet::Level(FieldPet::XP(P,Pet));
 const int Spent=FieldPet::Spent(Current),Free=Bond-Spent;
 const int Marks=PetLaurel::Medals(P,Pet),Tier=PetLaurel::Tier(Marks);
 const int Learned=PetLaurel::Route(Current);
 const bool Called=Pet==P.PetSlot,Live=Called&&Learned>=0&&Tier>0;
 const bool Protected=P.ReadOnly(),Same=Current==PairCode;
 HUD.DrawRect(D.Ink,0,0,Canvas.SizeX,Canvas.SizeY);D.Box(0,0,1280,720,D.Base);
 D.Box(46,22,4,58,D.Tone);
 D.Text(Called?TEXT("FIELD PARTNERS    /    ACTIVE"):TEXT("FIELD PARTNERS    /    RESTING"),62,18,347,16,D.Tone);
 D.Text(FString::Printf(TEXT("%s    /    Pairs"),ANSI_TO_TCHAR(Spec.Name)),61,38,349,36,D.White);
 D.Text(Live?TEXT("ACTIVE PERK"):Learned>=0?TEXT("LEARNED PAIR"):TEXT("CURRENT PAIR"),448,20,340,16,D.Pale);
 D.Text(Learned>=0?FString(ANSI_TO_TCHAR(PetLaurel::Gift(Pet,Learned).Name)):FString(TEXT("No pair learned")),
  447,45,342,24,Live?D.Mint:D.White);
 D.Text(FString::Printf(TEXT("BOND    %d / 12"),Bond),846,20,341,17,D.Tone);
 D.Text(FString::Printf(TEXT("%d %s used    /    %d free"),Spent,Spent==1?TEXT("point"):TEXT("points"),Free),845,45,378,23,D.White);

 for(int I=0;I<3;++I){
  const auto R=Card(I);
  const bool Focus=I==Pair,Over=R.Over(F.Pointer),Worn=I==Learned;
  const auto Text=Focus?D.Ink:D.White,Detail=Focus?D.Ink:D.Pale,Trim=Focus?D.Ink:D.Tone;
  D.Box(R.X,R.Y,R.W,R.H,Focus?D.Tone:Over?D.Line:D.Panel);
  D.Jewel(R.X+27,R.Y+29,11,Trim,2.f);
  D.Jewel(R.X+40,R.Y+29,11,Trim,2.f);
  D.Text(ANSI_TO_TCHAR(PetLaurel::Gift(Pet,I).Name),R.X+65,R.Y+13,210,26,Text);
  if(Worn||Focus){
   D.Box(R.X+283,R.Y+14,94,27,D.Ink);
   D.Text(Worn?(Live?TEXT("ACTIVE"):TEXT("LEARNED")):TEXT("PREVIEW"),
    R.X+330,R.Y+19,88,15,Worn?D.Gold:D.Tone,true);
  }
  D.Text(FString::Printf(TEXT("%s   +   %s"),ANSI_TO_TCHAR(Spec.Branch[I]),ANSI_TO_TCHAR(Spec.Branch[(I+1)%3])),
   R.X+18,R.Y+53,353,20,Detail);
  D.Box(R.X+18,R.Y+83,352,1,Focus?D.Ink:D.Line);
  D.Text(PetLaurel::Description(Pet,I,FMath::Max(1,Tier)),R.X+18,R.Y+93,353,23,Trim);
 }
 D.Medals(Pet,Marks);
 for(int I=0;I<3;++I)D.Branch(Pet,I,Current,PairCode,Pair);

 D.Box(46,563,1188,69,D.Panel);D.Box(46,563,4,69,D.Tone);
 const int First=Pair*5+4,Second=((Pair+1)%3)*5+4;
 const auto Rule=FString::Printf(TEXT("Bond 12    /    Finishers    %s + %s    /    %s"),
   ANSI_TO_TCHAR(FieldPet::Talent(Pet,First).Label),ANSI_TO_TCHAR(FieldPet::Talent(Pet,Second).Label),
   Tier?TEXT("Perk applies when this pet assists"):TEXT("Tier 1 preview. Earn 1 medal to activate."));
 D.Text(Rule,64,570,1152,20,D.White);
 const FString Plan=FString::Printf(TEXT("Apply replaces this pet's talents using %d of %d %s. %s"),
  FieldPet::Spent(PairCode),Bond,Bond==1?TEXT("point"):TEXT("points"),
  Bond<12?TEXT("Reapply as bond grows."):Called?TEXT("Refunds are free."):TEXT("Call this pet separately."));
 D.Text(Until>F.Clock?Message:Protected?FString(TEXT("Protected profile. You can preview every build.")):
  Same?FString(TEXT("These talents are already fitted.")):Plan,64,601,1152,18,Until>F.Clock?D.Gold:D.Pale);
 D.Text(TEXT("Left / Right    or    A / D    Preview a pair"),46,660,565,20,D.Pale);
 const bool Editable=!Protected&&!Same;
 D.Box(Apply.X,Apply.Y,Apply.W,Apply.H,Editable?(Apply.Over(F.Pointer)?D.White:D.Tone):D.Line);
 D.Text(Protected?TEXT("Preview only"):Same?TEXT("Already fitted"):TEXT("A / Enter    Apply build"),
   Apply.X+Apply.W*.5f,659,299,22,Editable?D.Ink:D.Pale,true);
 const bool Hot=Cancel.Over(F.Pointer);
 D.Box(Cancel.X,Cancel.Y,Cancel.W,Cancel.H,Hot?D.White:D.Panel);
 D.Text(TEXT("B / Esc    Cancel"),Cancel.X+Cancel.W*.5f,661,220,20,Hot?D.Ink:D.White,true);
}
