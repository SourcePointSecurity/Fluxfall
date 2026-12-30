#include "VocationAction.h"
#include "Field.h"
#include "Wildhunt.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"

void FCallingCombat::Start(AField& F)
{
 namespace C=FluxClasses;
 const auto Eye=F.Eye->GetComponentLocation();
 const auto Right=FVector::CrossProduct(FVector::UpVector,Forward);
 auto Choose=[&](){int I=Look(F,4500,.2f);return I>=0?I:Look(F,2300,-1);};
 auto BrandLead=[&](){
  const int I=Choose();
  if(I<0)return;
  Mark(F.Bots[I]);Partner=F.Bots[I].Actor;
  const auto At=Wildhunt::Body(F.Bots[I]);
  Link(F,Eye+Forward*95-Right*36,At);Light(F,At,72,.22f);
 };
 auto Ground=[&](float Reach){
  const int I=Look(F,Reach,.54f);
  Center=Place(F,I<0?Center+Forward*(Reach*.48f):F.Bots[I].Pos);
 };
 switch(Drive()){
 case C::Gunner:
  F.Reload=FMath::Max(0.f,F.Reload*.62f);break;
 case C::Medic:
  Recover(F,.12f*Strength,.09f*Strength);break;
 case C::Arcanist:
  Mana(F,26*Strength);
  for(auto& Wait:F.Magic.Cooldown)Wait=FMath::Max(0.f,Wait-2.1f);
  break;
 case C::Paladin:
  Recover(F,0,.21f*Strength);break;
 case C::Sorcerer:
  Mana(F,18.f*Strength);break;
 case C::Fighter:
  Recover(F,0,.08f*Strength);break;
 case C::Rogue:
  Ambush=true;BrandLead();break;
 case C::Berserker:
  Recover(F,.085f*Strength);break;
 case C::Warlock:
  Pack(F,Eye,2360,5);
  for(const auto& M:Marks){
   const int I=Find(M.Target,F);
   if(I>=0)Light(F,Wildhunt::Body(F.Bots[I]),57,.3f);
  }
  break;
 case C::Necromancer:
  Count=1;Allies[0].Point=Place(F,Center+Forward*132-Right*193);break;
 case C::Ranger:
  BrandLead();break;
 case C::Engineer:
  Count=1;Allies[0].Point=Place(F,Center+Forward*378+Right*150);break;
 case C::Gunslinger:
  BrandLead();break;
 case C::Druid:
  Center=Place(F,Center+Forward*240);break;
 case C::Monk:
  F.DashCD=FMath::Max(0.f,F.DashCD-2.f);break;
 case C::Bard:
  BeatIndex=-1;break;
 case C::Chronomancer:
  Ground(2140);break;
 case C::Beastmaster:
  Count=1;Allies[0].Point=Place(F,Center+Forward*141+Right*168);
  F.Pets.Cooldown=FMath::Min(F.Pets.Cooldown,.21f);break;
 case C::Duelist:
  Parry=true;BrandLead();break;
 case C::Stormcaller:
  Pack(F,Eye,2210,6);break;
 case C::Pyromancer:
  for(int I=0;I<3;++I)Nodes[I]=Place(F,Center+Forward*(365+I*486));
  break;
 case C::Cryomancer:
  Ground(2020);break;
 case C::Demolitionist:
  for(int I=0;I<3;++I){
   const auto Dir=Forward.RotateAngleAxis((I-1)*29.,FVector::UpVector);
   Nodes[I]=Place(F,Center+Dir*(I==1?931:686));
   Link(F,Eye+Dir*98,Nodes[I]+FVector(0,0,15),1.2f);
  }
  break;
 default:break;
 }
}
void FCallingCombat::End(AField& F)
{
 namespace C=FluxClasses;
 const auto Here=F.GetActorLocation();
 const auto Eye=F.Eye->GetComponentLocation();
 FGrant G;
 switch(Drive()){
 case C::Gunner:
  if(Charge>0){F.Fire=FMath::Max(0.f,F.Fire-.08f);Sweep(F,Here,435,.18f+.011f*Charge);}
  break;
 case C::Medic:
  if(FVector::DistSquared(Here,Center)<=630.*630.&&Visible(F,Here,Center+FVector(0,0,80)))
   Recover(F,.08f*Strength,(.08f+.02f*Charge)*Strength);
  break;
 case C::Arcanist:
  Mana(F,(12.f+3.f*Charge)*Strength);break;
 case C::Paladin:
  G.Stun=.64f;G.Impulse=1.35f;
  Sweep(F,Eye,1730,1.62f+Charge*.37f,G,.55f);
  Link(F,Eye+FVector(0,0,-39)+Forward*90,Place(F,Here+F.GetControlRotation().Vector()*1450)+FVector(0,0,71),4.2f);
  break;
 case C::Fighter:
  if(Charge>=2){G.Stun=.7f;Sweep(F,Here,540,1.23f,G);}
  break;
 case C::Rogue:
  if(Ambush)Recover(F,0,.13f*Strength);
  break;
 case C::Warlock:
 case C::Chronomancer:
 case C::Gunslinger:
  for(auto& M:Marks){
   const int I=Find(M.Target,F);
   if(I<0)continue;
   const auto& B=F.Bots[I];
   const auto From=Drive()==C::Chronomancer?Center+FVector(0,0,92):Eye;
   if(Drive()==C::Gunslinger&&M.Ticks)continue;
   const float Hit=Drive()==C::Gunslinger?1.77f:Drive()==C::Warlock?.64f+FMath::Min(1.f,M.Payload/Power()*.15f):
    .56f+FMath::Min(3.2f,M.Payload/Power()*.6f);
   if(!Visible(F,From,Wildhunt::Body(B),B.Actor))continue;
   Enqueue(B,From,Hit);Link(F,From,Wildhunt::Body(B),3.2f);
  }
  break;
 case C::Necromancer:
  for(int I=0;I<Count;++I){
   const auto Spot=Allies[I].Point+FVector(0,0,70);
   Light(F,Spot,144,.33f,2);Sweep(F,Spot,505,.82f);
  }
  break;
 case C::Druid:
  G.Stun=.34f;Sweep(F,Center+FVector(0,0,65),675,.7f,G);break;
 case C::Monk:
  G.Stun=.48f+Charge*.07f;G.Impulse=1.6f+Charge*.22f;
  Sweep(F,Here,1100+Charge*100,1.21f+Charge*.41f,G,.49f);
  Light(F,Place(F,Here+F.GetControlRotation().Vector()*651),241,.3f,2);
  break;
 case C::Bard:
  Recover(F,.012f*Charge*Strength);
  Sweep(F,Here,980+Charge*69,.6f+Charge*.28f);
  Light(F,Here,223,.44f,2);break;
 case C::Duelist:
  if(Parry)F.DashCD=FMath::Max(0.f,F.DashCD-2.5f);
  break;
 case C::Demolitionist:
  for(int N=0;N<3;++N)if(!(Stage&(1<<N)))Mine(F,N);
  break;
 default:break;
 }
}
void FCallingCombat::BeatHit(AField& F)
{
 const int I=FMath::RoundToInt(Elapsed/.75f);
 if(I==BeatIndex||FMath::Abs(Elapsed-I*.75f)>.155f)return;
 BeatIndex=I;Charge=FMath::Min(10,Charge+1);
 Mana(F,2.f*Strength);
 Light(F,F.Nav.OnFloor(F.GetActorLocation())+FVector(0,0,10),120,.22f,2);
 FluxSoundAtGain(F.GetWorld(),1215,.21f);
}
void FCallingCombat::Act(AField& F,EWhen Event,int School)
{
 namespace C=FluxClasses;
 if(Event==EWhen::Start||Event==EWhen::Finish)return;
 if(Drive()==C::Bard&&Event!=EWhen::Hurt&&Event!=EWhen::Kill&&Event!=EWhen::Assist)BeatHit(F);
 if(Drive()==C::Rogue&&Event==EWhen::Cast)Ambush=false;
 if(Drive()==C::Monk&&(Event==EWhen::Dash||Event==EWhen::Melee)){
  Charge=FMath::Min(6,Charge+(Previous==int(Event)?1:2));
  if(Previous!=int(Event))F.DashCD=FMath::Max(0.f,F.DashCD-1.15f);
  Previous=int(Event);
 }
 if(Event==EWhen::Cast&&School>=0&&School<8){
  if(Drive()==C::Arcanist){
   const bool Weave=Previous>=0&&School!=Previous;
   if(Weave){Mana(F,18*Strength);F.Magic.Cooldown[School]*=.65f;}
   Charge=FMath::Min(5,Charge+1);Previous=School;
   Stage=Weave?2:1;Reprise=.32f;
   const int I=Look(F,3050,.48f);
   LastTarget=I>=0?F.Bots[I].Actor:nullptr;
   Center=I>=0?F.Bots[I].Pos:F.GetActorLocation()+F.GetControlRotation().Vector()*440;
  }else if(Drive()==C::Sorcerer){
   Element=(Element+1)%3;Charge=6;
   F.Magic.Cooldown[School]=FMath::Max(0.f,F.Magic.Cooldown[School]-.83f);
  }
 }
 if(Event==EWhen::Reload){
  if(Drive()==C::Gunner&&Charge){
   FGrant G;G.Impulse=1.34f;G.Stun=.52f;
   Sweep(F,F.GetActorLocation(),730,.55f+Charge*.048f,G);
   Light(F,F.GetActorLocation(),173,.28f,2);
   ++Stage;Charge=0;
  }
  if(Drive()==C::Engineer){Charge=3;Beat=0;}
 }
}
void FCallingCombat::Down(AField& F,const FHostile& B)
{
 if(!Valid(F)||Resolving)return;
 Signal(F,EWhen::Kill);++Eliminations;
 if(!Active())return;
 namespace C=FluxClasses;
 const auto Here=F.GetActorLocation();
 switch(Drive()){
 case C::Medic:
  if(FVector::DistSquared(Here,Center)<630.*630.&&Visible(F,Here,Center+FVector(0,0,75))){
   Charge=FMath::Min(6,Charge+1);Recover(F,0,(.1f+.032f*Charge)*Strength);
  }
  break;
 case C::Ranger:
  if(B.Actor==Partner.Get()){Partner.Reset();Marks.Reset();Beat=0;Charge=FMath::Min(5,Charge+1);}
  break;
 case C::Berserker:
  if(FVector::DistSquared(Here,B.Pos)<590.*590.){
   if(Charge<6){Span+=.72f;++Charge;}
   Recover(F,.041f*Strength);
  }
  break;
 case C::Necromancer:
  if(Count<3){
   const auto Right=FVector::CrossProduct(FVector::UpVector,Forward);
   auto& Ally=Allies[Count];
   Ally.Point=Place(F,Here+Forward*122+Right*(Count==1?183.:-222.));
   Light(F,Ally.Point+FVector(0,0,61),96,.28f);
   ++Count;
  }
  break;
 case C::Pyromancer:
  if(B.Burn>0&&Lock<=0){
   FGrant G;G.Burn=2.25f;G.Impulse=.5f;
   const auto At=Wildhunt::Body(B);
   Sweep(F,At,522,.81f,G,-1,6);Lock=.19f;
   F.Pyro.Fire(F,At,75.f,FVector::UpVector,false);
   ++Charge;
  }
  break;
 default:break;
 }
}
void FCallingCombat::Record(AField& F,const FHostile& B,float Amount)
{
 if(!Active()||Resolving||!(Amount>0)||!FMath::IsFinite(Amount))return;
 namespace C=FluxClasses;
 if(Drive()!=C::Warlock&&Drive()!=C::Chronomancer)return;
 const int N=Brand(B);
 if(N<0)return;
 auto& M=Marks[N];
 M.Payload=FMath::Min(Power()*8.f,M.Payload+Amount);
 if(Drive()==C::Warlock&&Lock<=0){
  const auto Body=Wildhunt::Body(B);
  for(const auto& Tag:Marks){
   if(Tag.Target.Get()==B.Actor)continue;
   const int I=Find(Tag.Target,F);
   if(I<0)continue;
   const auto& Other=F.Bots[I];
   if(!Visible(F,Body,Wildhunt::Body(Other),Other.Actor))continue;
   Enqueue(Other,Body,FMath::Clamp(Amount*.25f/Power(),.028f,.48f));
   Link(F,Body,Wildhunt::Body(Other));
  }
  Lock=.18f;Charge=FMath::Min(99,Charge+1);
 }
}
float FCallingCombat::Gun(AField& F,FHostile& B,bool Crit,float Range,bool First)
{
 if(Resolving||!Valid(F)||B.HP<=0)return 1;
 if(First){++Contacts;Signal(F,Crit?EWhen::Crit:EWhen::Shot);}
 if(!Active())return 1;
 namespace C=FluxClasses;
 float Amount=0;
 switch(Drive()){
 case C::Gunner:
  if(First)Charge=FMath::Min(28,Charge+1);
  Amount=.07f+Charge*.008f;break;
 case C::Sorcerer:
  if(First){
   FGrant G;
   if(Element==0)G.Burn=1.75f;
   if(Element==1){G.Chill=2.f;G.Stun=.26f;}
   if(Element==2)G.Arc=2;
   Enqueue(B,F.Eye->GetComponentLocation(),0,G);
   if(Element==2&&Lock<=0){Sweep(F,Wildhunt::Body(B),485,.23f,G,-1,3);Lock=.28f;}
  }
  Amount=Charge>0?.32f:.12f;
  if(First&&Charge>0)--Charge;
  break;
 case C::Ranger:
  if(Partner.Get()==B.Actor){
   Amount=.16f+FMath::Min(.56f,Range*.00019f)+Charge*.032f;
   if(Crit)Amount+=.18f;
  }break;
 case C::Gunslinger:
  if(Time>1.32f&&Marks.Num()<6)Mark(B);break;
 case C::Bard:
  if(FMath::Abs(Elapsed-.75f*BeatIndex)<=.19f)Amount=.23f;
  break;
 case C::Beastmaster:
  if(Partner.Get()==B.Actor&&Grace>0)Amount=.52f;
  else if(F.Pets.Marked.Get()==B.Actor)Amount=.24f;
  break;
 case C::Stormcaller:
  if(Brand(B)>=0){
   Amount=.12f;
   if(First&&Lock<=0){Strike(F,2,B);Lock=.35f;}
  }break;
 case C::Pyromancer:
  if(B.Burn>0)Amount=.28f;
  break;
 default:break;
 }
 const float Shared=Melee(F,B,false);
 if(First&&Drive()==C::Fighter&&Range<=710)Strike(F,0,B);
 return Shared*(1+Strength*Amount);
}
float FCallingCombat::Melee(AField& F,FHostile& B,bool First)
{
 if(!Active()||Resolving||!Valid(F)||B.HP<=0)return 1;
 namespace C=FluxClasses;
 const double Gap=FVector::DistSquared2D(B.Pos,F.GetActorLocation());
 float Amount=0;
 switch(Drive()){
 case C::Fighter:
  if(Gap<710.*710.){
   if(First)Strike(F,1,B);
   Amount=.12f+.063f*Charge;
  }break;
 case C::Rogue:
  if(Ambush){
   Ambush=false;Grace=.14f;
   LastTarget=B.Actor;
   Charge=B.Actor==Partner.Get()?1:0;
   Light(F,Wildhunt::Body(B),68,.31f);
  }
  if(LastTarget.Get()==B.Actor&&Grace>0)Amount=Charge?1.8f:1.16f;
  break;
 case C::Berserker:
  if(Gap<590.*590.)Amount=.24f+.04f*Charge;
  break;
 case C::Monk:
  if(First)Amount=.15f+.064f*Charge;
  break;
 case C::Duelist:
  if(Partner.Get()==B.Actor)Amount=Grace>0?.81f:.21f;
  break;
 case C::Cryomancer:
  if(B.ChilledUntil>F.Age&&Lock<=0){
   FGrant G;G.Chill=.6f;G.Stun=.43f;G.Impulse=1;
   Sweep(F,Wildhunt::Body(B),470,.71f,G,-1,6);
   B.ChilledUntil=0;Lock=.32f;Amount=.43f;
   ++Charge;Light(F,Wildhunt::Body(B),117,.33f,2);
  }
  break;
 default:break;
 }
 return 1+Strength*Amount;
}
void FCallingCombat::Strike(AField& F,int Weapon,FHostile& B)
{
 if(Weapon==2){
  auto Last=Wildhunt::Body(B);
  int Jumps=0;
  for(const auto& M:Marks){
   if(M.Target.Get()==B.Actor||Jumps>=4)continue;
   const int I=Find(M.Target,F);
   if(I<0)continue;
   auto& Next=F.Bots[I];
   const auto EndAt=Wildhunt::Body(Next);
   if(FVector::DistSquared(Last,EndAt)>1500.*1500.||!Visible(F,Last,EndAt,Next.Actor))continue;
   FGrant G;G.Arc=1.6f;
   Enqueue(Next,Last,.39f-.055f*Jumps,G);Link(F,Last,EndAt,2.6f);
   Last=EndAt;++Jumps;
  }
  Charge=FMath::Min(99,Charge+Jumps);
 }else{
  if(Previous>=0&&Previous!=Weapon){
   Charge=FMath::Min(6,Charge+1);
   FGrant G;G.Stun=.55f;G.Impulse=.75f;
   Sweep(F,Wildhunt::Body(B),360,.48f,G,-1,4);Grace=1.08f;
  }
  Previous=Weapon;
 }
}
void FCallingCombat::Assist(AField& F,FHostile& B)
{
 Signal(F,EWhen::Assist);
 if(!Active()||Drive()!=FluxClasses::Beastmaster)return;
 Partner=B.Actor;Grace=3.f;Beat=0;
 Recover(F,0,.096f*Strength);
}
float FCallingCombat::Guard(AField& F,float Incoming)
{
 if(!Valid(F)||Incoming<=0||Resolving)return Incoming;
 if(Hidden())return 0;
 namespace C=FluxClasses;
 float Scale=1;
 if(Active()){
  if(Drive()==C::Paladin){
   Charge=FMath::Min(6,Charge+1);Scale=FMath::Max(.24f,1-.54f*Strength);
   Light(F,F.GetActorLocation()+F.GetControlRotation().Vector()*98,78,.21f,2);
  }else if(Drive()==C::Fighter&&Grace>0){
   Scale=.29f;Grace=0;Sweep(F,F.GetActorLocation(),564,.61f);
  }else if(Drive()==C::Duelist&&Parry){
   const int I=Find(Partner,F);
   if(I>=0){
    const auto From=F.Eye->GetComponentLocation();
    auto& Target=F.Bots[I];
    if(Visible(F,From,Wildhunt::Body(Target),Target.Actor)){
     Parry=false;Grace=2.35f;Charge=1;
     Enqueue(Target,From,2.34f);Scale=0;
     // Catch a hit beside the shield hand and show the counter travelling
     // back to the rival. Do not run a luminous bar through the sight.
     const auto Right=F.Eye->GetRightVector(),Up=F.Eye->GetUpVector();
     const auto Deflect=From+F.Eye->GetForwardVector()*137.-Right*43.-Up*22.;
     const auto ReturnPoint=Wildhunt::Body(Target);
     Light(F,Deflect,25,.17f,2);
     Link(F,Deflect,ReturnPoint,2.6f);
     Light(F,ReturnPoint,73,.23f,2);
     if(!F.OutputCab.Applied.Compact&&F.OutputCab.Applied.Flash>25){
      Link(F,Deflect-Right*16.-Up*12.,Deflect+Right*12.+Up*18.,1.7f);
      Link(F,Deflect-Right*10.+Up*10.,Deflect+Right*14.-Up*11.,1.4f);
     }
    }
   }
  }else if(Drive()==C::Berserker&&F.HP<.4f*F.P->MaxHP())Scale=.78f;
 }
 Signal(F,EWhen::Hurt);
 return F.Arts.Guard(F,Incoming*Scale);
}
bool FCallingCombat::Hidden()const{return Active()&&Drive()==FluxClasses::Rogue&&Ambush;}
float FCallingCombat::Pace(const FHostile& B)const
{
 if(!Active()||Drive()!=FluxClasses::Chronomancer||B.Boss()||B.Pursuit.Kind||B.Patrol.Kind||B.Caravan.Kind)return 1;
 return Brand(B)>=0&&FVector::DistSquared(B.Pos,Center)<810.*810.?.44f:1.f;
}
