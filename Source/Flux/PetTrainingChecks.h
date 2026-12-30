#pragma once
#include "PetLaurel.h"
#include "PetTraining.h"

namespace PetTraining::Checks
{
constexpr FEvent Action(EStep E)
{
 if(E==EStep::Aim||E==EStep::Crit)return {EStep::Shot,-1,E==EStep::Crit,E==EStep::Aim};
 if(E==EStep::Other)return {EStep::Cast,7};
 if(E==EStep::Cast)return {EStep::Cast,1};
 return {E};
}
inline int Verify()
{
 using E=EStep;
 const int Rates[]={20,30,60,90,120,144,240};
 for(int Pet=1;Pet<=FieldPet::Count;++Pet){
  for(int Tree=0;Tree<FieldPet::Trees;++Tree){
   const int Bit=1<<Tree;
   const int Code=PetLaurel::Plan(Pet,Tree,12);
   const int Both=Bit|(1<<((Tree+1)%3));
   const auto& R=Rule(Pet,Tree);
   if(!R.Result[0]||!R.Pattern[0]||!R.Cue[0])return __LINE__;
   for(int Bond=0;Bond<=12;++Bond){
    FPractice M;
    M.Select(Pet,PetLaurel::Plan(Pet,Tree,Bond),Bond);
    if(M.Mask!=(Bond<6?0:Bond<12?Bit:Both))return __LINE__;
    M.Select(Pet,Code,5);
    if(M.Mask)return __LINE__;
    M.Select(Pet,FieldPet::Write(0,Tree*5+4,1),12);
    if(M.Mask)return __LINE__;
   }
   for(const int Hz:Rates){
    FPractice M;
    M.Select(Pet,Code,12);
    const auto& T=M.Tracks[Tree];
    if(M.Offer(Action(R.End))||T.Pending)return __LINE__;
    M.Cancel();
    M.Offer(Action(R.Start));
    if(T.Left!=Window)return __LINE__;
    if(R.End==E::Other){
     if(M.Offer(Action(E::Cast))||M.Offer({E::Cast,-1})||M.Offer({E::Cast,8}))return __LINE__;
    }
    if((R.End==E::Aim||R.End==E::Crit)&&(M.Offer({E::Shot})&Bit))return __LINE__;
    M.Advance(0);
    if(T.Left!=Window)return __LINE__;
    for(int I=0;I<4*Hz;++I)M.Advance(1.f/Hz);
    if(T.Left<.99f||T.Left>1.01f||!(M.Offer(Action(R.End))&Bit))return __LINE__;
    if(!T.Pending||T.Left||T.Rest!=Recovery||M.Boost().Any())return __LINE__;
    if(!M.Take(Tree)||M.Take(Tree)||T.Pending||M.Boost().Any()!=R.Gain.Next.Any())return __LINE__;
    M.Spent();
    M.Offer(Action(R.Start));M.Offer(Action(R.End));
    if(T.Left||T.Pending||M.Boost().Any())return __LINE__;
    M.Select(Pet,FieldPet::Refund(Code,12,Tree*5+4),12);
    if(M.Knows(Tree))return __LINE__;
    M.Select(Pet,Code,12);
    if(T.Rest!=Recovery)return __LINE__;
    M.Select(0,0,0);M.Select(FieldPet::Pick(Pet,1),Code,12);
    for(const auto& Slot:M.Tracks)if(Slot.Rest!=Recovery||Slot.Left||Slot.Loaded||Slot.Pending)return __LINE__;
    M.Select(Pet,Code,12);
    for(int I=0;I<=12*Hz;++I)M.Advance(1.f/Hz);
    if(!T.Ready())return __LINE__;
    M.Offer(Action(R.Start));M.Advance(Window);
    if(M.Offer(Action(R.End))&Bit)return __LINE__;
   }
   // All pairs under a deliberately unrealistic event flood. Techniques
   // must remain independent and cooldown-limited even at 240 Hz.
   const auto& Other=Rule(Pet,(Tree+1)%3);
   if(R.Gain.Next.Any()&&Other.Gain.Next.Any())return __LINE__;
   FPractice M;M.Select(Pet,Code,12);
   int Used[3]={};
   for(int Frame=0;Frame<60*240;++Frame){
    M.Advance(1.f/240);
    const E Steps[]={E::Melee,E::Crit,E::Aim,E::Assist,E::Cast,E::Other};
    for(E Step:Steps){
     if(Step==E::Assist)M.Spent();
     M.Offer(Action(Step));
     for(int I=0;I<3;++I)if(M.Take(I))++Used[I];
    }
   }
   for(int I=0;I<3;++I)if(Used[I]!=(M.Knows(I)?5:0))return __LINE__;
  }
 }
 return 0;
}
}
