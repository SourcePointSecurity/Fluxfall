#include "VocationAction.h"
#include "SignatureLens.h"
#include "Field.h"
#include "Type.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"

void FCallingCombat::Show(AField& F,float Dt)
{
 namespace C=FluxClasses;
 using Cue=AetherFX::ECue;
 const auto Up=FVector::UpVector;
 const auto Here=F.GetActorLocation();
 const auto Aim=F.Eye->GetForwardVector();
 const auto Right=F.Eye->GetRightVector();
 const float Clock=Elapsed;
 const bool Sparse=F.OutputCab.Applied.Compact!=0;
 if(Drive()==C::Necromancer||Drive()==C::Engineer||Drive()==C::Beastmaster){
  for(int I=0;I<Count;++I){
   const auto& Ally=Allies[I];
   const int Variant=Drive()==C::Necromancer?I:Drive()==C::Engineer?3:4;
   const auto Rotation=Ally.Aim.Rotation();
   const float Presence=FMath::Clamp(FMath::Min(Elapsed*4.2f,Time*3.6f),.01f,1.f);
   Rigs[I].Pose(F,Variant,Ally.Point-Up*10.,Rotation.Yaw,Rotation.Pitch,Clock,Ally.Pace,FMath::Min(1.f,Ally.Pulse*5.27f),Presence);
  }
 }
 if(Glimmer>0)return;
 Glimmer=Sparse?.26f:.145f;
 const float ArcTime=Glimmer+.018f;
 auto Beam=[&](FVector A,FVector B,int Hue,float Width){
  if(SignatureLens::Fit(F,A,B,Width,ArcTime))F.TraceLight(A,B,Hue,Width,ArcTime);
 };
 // An inexpensive silhouette around the playable area. Use real ground
 // heights at each sample and skip decorations that would cross a wall.
 auto Halo=[&](FVector Origin,float Radius,int Sides,int Hue){
  const double Turn=360./Sides;
  const auto Home=Origin+Up*47.;
  for(int I=0;I<Sides;I++){
   const auto A=Forward.RotateAngleAxis(Turn*I+Clock*28,Up);
   const auto B=A.RotateAngleAxis(Turn*.66,Up);
   const FVector L=F.Nav.OnFloor(Origin+A*Radius)+Up*15.;
   const FVector R=F.Nav.OnFloor(Origin+B*Radius)+Up*15.;
   if(FMath::Abs(L.Z-Origin.Z)>90.||FMath::Abs(R.Z-Origin.Z)>90.||!Visible(F,Home,L+Up*20.))continue;
   Beam(L,R,Hue,2.75f);
   if(!Sparse&&I%3==0)F.Flare(L,Ink*1.6f,65,ArcTime,2,1.04f,true);
  }
 };
 auto Puff=[&](FVector At,Cue Name){
  if(Sparse)return;
  F.Motes.Emit(F,Name,At);
 };
 auto Around=[&](int N,float Width){
  if(Sparse)return;
  const auto Base=F.Eye->GetComponentLocation()+Aim*118.-Right*62.-Up*46.;
  for(int I=0;I<N;++I){
   const auto D=Right.RotateAngleAxis(Clock*154.+I*360./N,Aim);
   Light(F,Base+D*Width,7,ArcTime,2);
  }
 };
 switch(Drive()){
 case C::Gunner:if(Charge>5)Around(2+Charge/10,11);break;
 case C::Medic:
  Halo(Center,619,14,2);
  if(Beat>.43f)Puff(Center+Up*47.,Cue::Bloom);
  break;
 case C::Arcanist:Around(2+FMath::Min(Charge,3),14);break;
 case C::Paladin:
  if(!Sparse){
   FVector Base=Here+Aim*132.-Up*9.;
   for(int I=-1;I<=1;I+=2){
    auto A=Base+Right*(73.*I);
    Beam(A-Up*37.,A+Up*62.,2,2.f);
    Beam(A+Up*62.,Base+Right*(48.*I)+Up*81.,2,2.f);
    Light(F,A,12,ArcTime);
   }
  }
  break;
 case C::Sorcerer:Around(3+Element,14);break;
 case C::Fighter:case C::Monk:if(Charge>0)Around(Charge,10);break;
 case C::Berserker:if(Charge>0)Around(Charge,14);break;
 case C::Necromancer:case C::Engineer:case C::Beastmaster:
  for(int I=0;I<Count;++I){
   const auto Loc=Allies[I].Point;
   const auto Top=Loc+Up*(Drive()==C::Beastmaster?56.:85.+4.*FMath::Sin(Clock*4+I));
   F.Flare(Loc,Ink*1.6f,104,ArcTime,2,1.08f,true);
   if(!Rigs[I].Visible()){Light(F,Top,46,ArcTime);Link(F,Top,Top+Allies[I].Aim*45.);}
   if(!Sparse&&Beat>.5f)Puff(Loc+Up*18.,Drive()==C::Engineer?Cue::Spark:Cue::Mote);
  }
  break;
 case C::Druid:{
  const double Radius=680.*FMath::Min(1.f,.33f+Clock/4);
  Halo(Center,Radius,12,2);
  for(int I=0;I<(Sparse?2:5);++I){
   auto D=Forward.RotateAngleAxis(I*72.+9.,Up);
   const auto P0=F.Nav.OnFloor(Center+D*.86*Radius)+Up*9.;
   if(!Visible(F,Center+Up*69.,P0+Up*27.))continue;
   const auto P1=P0+Up*(74.+18.*FMath::Sin(Clock*4.+I))+D*30.;
   Beam(P0,P1,2,5);Beam(P1,P1-D*20.+Up*33.,2,2);
   Light(F,P1,15,ArcTime);
   if(I==0&&Beat>.5f)Puff(P1,Cue::Thorn);
  }
  break;
 }
 case C::Bard:if(Beat>.58f)Halo(F.Nav.OnFloor(Here),218,8,3);break;
 case C::Chronomancer:{
  Halo(Center,790,12,1);
  const auto Hand=Forward.RotateAngleAxis(-Clock*119.,Up);
  const auto Pad=Center+Up*28.;
  Beam(Pad,Pad+Hand*243.,1,3);
  Beam(Pad,Pad+Hand.RotateAngleAxis(80,Up)*145.,2,5);
  break;
 }
 case C::Pyromancer:
  for(int I=0;I<3;++I){
   F.Flare(Nodes[I],FLinearColor(3.1f,.47f,.06f),244,ArcTime,1,1.18f,true);
   if(Beat>.32f)F.Pyro.Fire(F,Nodes[I]+Up*27.,61,Up,false);
  }
  break;
 case C::Cryomancer:{
  Halo(Center,707,12,1);
  const auto D=Forward.RotateAngleAxis(Clock*131.,Up);
  Puff(Center+D*280.+Up*111.,Cue::Ice);
  break;
 }
 case C::Demolitionist:
  for(int I=0;I<3;++I)if(!(Stage&(1<<I))){
   const auto Spot=Nodes[I];
   const float Cycle=FMath::Fmod(Elapsed*1.7f+I*.11f,1.f);
   F.Flare(Spot,Ink*1.8f,127+Cycle*194,ArcTime,2,1.02f,true);
   Light(F,Spot+Up*14.,21+Cycle*19,ArcTime);
   if(!Sparse)for(int J=0;J<3;++J){
    const auto D=Forward.RotateAngleAxis(J*120.,Up);
    Beam(Spot+D*35.,Spot+Up*29.,2,4);
   }
  }
  break;
 default:break;
 }
 FVector Prev=FVector::ZeroVector;
 for(int I=0;I<Marks.Num();++I){
  const int J=Find(Marks[I].Target,F);
  if(J<0)continue;
  const auto& B=F.Bots[J];
  const auto T=Wildhunt::Aim(B);
  if(!Visible(F,F.Eye->GetComponentLocation(),T,B.Actor))continue;
  const auto Flag=T+Up*(51.+4.*FMath::Sin(Clock*4.+I));
  Light(F,Flag,Drive()==C::Gunslinger?36:25,ArcTime,2);
  if(Drive()==C::Warlock||Drive()==C::Stormcaller){
   if(!Prev.IsNearlyZero()&&Visible(F,Prev,Flag,B.Actor))
    Beam(Prev,Flag,Drive()==C::Warlock?3:1,1.6f);
   Prev=Flag;
  }
 }
}
void FCallingCombat::Draw(AFluxHUD& H,const AField& F,UCanvas& Canvas)const
{
 namespace C=FluxClasses;
 if(!Valid(F)||!C::Valid(Id())||F.P->Calling()!=Id())return;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float Height=Canvas.SizeY/U;
 const bool Compact=F.OutputCab.Applied.Compact!=0;
 const bool Hero=F.PowerTime>0||F.Mobility.Launch||F.Firefly.Active()||F.PilotRites.Active();
 const bool Detail=Active()&&(!Compact||C::Extended(Id()));
 const auto& R=C::Roster[Id()];
 const float Top=Height-230-(Hero?31:0)-(Detail?22:0);
 const float Wide=310,Left=30;
 const FLinearColor Base(.004f,.012f,.025f,.93f),White(.91f,.96f,1),Faint(.59f,.72f,.83f),Gold(1,.67f,.25f);
 auto Box=[&](float X,float Y,float W,float D,FLinearColor Tint){H.DrawRect(Tint,X*U,Y*U,W*U,D*U);};
 auto Label=[&](const FString& Text,float X,float Y,float Size,FLinearColor Tint,bool Center=false){
  FluxText(&Canvas,Text,X*U,Y*U,Size*U,Tint,Center);
 };
 Box(Left,Top,Wide,Detail?57:35,Base);
 const float Gauge=Active()?Ratio():FMath::Clamp(1-CD/FMath::Max(1.f,Period),0.f,1.f);
 Box(Left,Top+(Detail?54:32),Wide*Gauge,3,LastWarn>0?Gold:Ink);
 FString Status=Active()?FString::Printf(TEXT("%.1fs"),Time):CD>0?FString::Printf(TEXT("%.1fs"),CD):FString(TEXT("LT + Y / 3"));
 const FString Name=ANSI_TO_TCHAR(R.Power);
 Label(Name,44,Top+6,17,Active()||CD<=0?Ink:Faint);
 Label(Status,287,Top+7,16,LastWarn>0?Gold:White,true);
 if(Detail){
  FString Tip;
  if(C::Extended(Id())){
   const auto& Recipe=FluxAspects::Rule(Id());
   const auto& Arc=FluxAspects::Pattern(Recipe.Shape);
   if(FluxAspects::NeedsPet(Id())&&!FieldPet::Valid(F.P->PetSlot))Tip=TEXT("Equip a companion for assists");
   else if(!Sequence.Stage)Tip=FString::Printf(TEXT("1/2    %s"),ANSI_TO_TCHAR(Recipe.Prompt));
   else if(!Sequence.Released()){
    const FString Actions=ANSI_TO_TCHAR(Recipe.Prompt);
    Tip=FString::Printf(TEXT("2/2    %s   >   %s"),*Actions.RightChop(Actions.Find(TEXT(" > "))+3),ANSI_TO_TCHAR(Arc.Name));
   }else Tip=FString::Printf(TEXT("%s   /   %d hit%s"),ANSI_TO_TCHAR(Arc.Name),AspectHits,AspectHits==1?TEXT(""):TEXT("s"));
  }else switch(Id()){
  case C::Gunner:Tip=FString::Printf(TEXT("Heat %d / 28    Reload to vent"),Charge);break;
  case C::Medic:Tip=FString::Printf(TEXT("Hold the field    /    Shield %d"),Charge);break;
  case C::Arcanist:Tip=FString::Printf(TEXT("Weave both spells    /    %d casts"),Charge);break;
  case C::Paladin:Tip=FString::Printf(TEXT("Guard %d    Aim your final smite"),Charge);break;
  case C::Sorcerer:Tip=FString::Printf(TEXT("%s    Cast to change ammo"),Element==0?TEXT("Fire"):Element==1?TEXT("Frost"):TEXT("Arc"));break;
  case C::Fighter:Tip=FString::Printf(TEXT("Shot + melee    /    %d chains"),Charge);break;
  case C::Rogue:Tip=Ambush?TEXT("Unseen    /    Attack the mark"):TEXT("Revealed");break;
  case C::Berserker:Tip=FString::Printf(TEXT("Finish up close    /    %d extensions"),Charge);break;
  case C::Warlock:Tip=FString::Printf(TEXT("Fire into the bond    /    %d linked"),Marks.Num());break;
  case C::Necromancer:Tip=FString::Printf(TEXT("Defeats raise spirits    /    %d of 3"),Count);break;
  case C::Ranger:Tip=FString::Printf(TEXT("Long shots    /    %d quarry down"),Charge);break;
  case C::Engineer:Tip=Charge?TEXT("Salvo in progress"):TEXT("Reload to direct a salvo");break;
  case C::Gunslinger:Tip=FString::Printf(TEXT("%d marked    /    %s"),Marks.Num(),Time>1.32f?TEXT("Sweep sights"):TEXT("Volley"));break;
  case C::Druid:Tip=FString::Printf(TEXT("%d rooted    Stand inside to heal"),Charge);break;
  case C::Monk:Tip=FString::Printf(TEXT("Evade + strike    /    Palm %d"),Charge);break;
  case C::Bard:{
   const float BeatPhase=FMath::Fmod(Elapsed,.75f)/.75f;
   Tip=FString::Printf(TEXT("Beat   x%d"),Charge);
   Box(135,Top+36,178,4,Faint);
   Box(208,Top+33,32,10,Gold);
   Box(135+174*FMath::Fmod(BeatPhase+.5f,1.f),Top+31,5,14,White);
   break;
  }
  case C::Chronomancer:Tip=FString::Printf(TEXT("Bank damage    /    %d caught"),Marks.Num());break;
  case C::Beastmaster:Tip=Grace>0?TEXT("Marked    Fire on your pet's target"):TEXT("Hunt with your companion");break;
  case C::Duelist:Tip=Parry?TEXT("Parry ready    Face your rival"):Grace>0?TEXT("Counter now"):TEXT("Challenge in progress");break;
  case C::Stormcaller:Tip=FString::Printf(TEXT("Shoot a link    /    %d jumps"),Charge);break;
  case C::Pyromancer:Tip=FString::Printf(TEXT("Ignite along the line    /    %d bursts"),Charge);break;
  case C::Cryomancer:Tip=FString::Printf(TEXT("Break frozen targets    /    %d shattered"),Charge);break;
  case C::Demolitionist:Tip=FString::Printf(TEXT("%d mines armed    Draw them close"),3-Charge);break;
  default:break;
  }
  Label(Tip,44,Top+29,FMath::Min(15.f,15.f*280.f/FMath::Max(1.f,FluxTextWidth(Tip,15.f))),White);
 }
 if(!Compact&&Until>0&&Recent){
  int N=0;while(N<C::Nodes&&!(Recent&(1u<<N)))++N;
  if(N<C::Nodes){
   Box(Left,Top-27,Wide,24,Base);
   Label(FString::Printf(TEXT("LINK    /    %s"),ANSI_TO_TCHAR(FluxTalents::Node(Id(),N).Name)),44,Top-25,15,Ink);
  }
 }
}
