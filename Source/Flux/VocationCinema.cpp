#include "VocationCinema.h"
#include "VocationAspects.h"
#include "VocationEchoes.h"
#include "VocationShapes.h"
#include "VocationSeas.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace CallingCinema
{
 namespace Studio
 {
  using Action=FluxArts::EAction;
  using Site=FluxArts::ESite;
  using Event=FluxArts::FEvent;
  using Form=FluxArts::EForm;
  using Tone=FluxArts::ETone;
  using Shape=FluxAspects::EPattern;
  using Input=FluxTalents::EWhen;
#include "VocationPainter.inl"
#include "VocationBanner.inl"

  constexpr Ink Tints[]={0xd2e6eb,0xff6e27,0x92e6ff,0x909aff,0xffdf8d,0xe77cff,0x7cf799,0x63ffd3,0x48c9ff};
  static_assert(sizeof(Tints)/sizeof(*Tints)==int(Tone::Count));
  struct FScene: FStage
  {
   FTake Take;
   float Time,Launch,Release,Return;
   const FluxAspects::FRule& Sequence;
   Form Method=Form::Volley;
   Tone Element=Tone::Steel;
   Event First,Second;
   Ink Armor,SparkColor;
   V Feet,Shoulder,Weapon,Partner,Mark,Secondary;
   float Drift;
   bool Signature()const{return Take.Track==ETrack::Power;}
   bool Fighter()const{return Signature()?((Take.Id>=C::Swordmaster&&Take.Id<=C::Warden&&Take.Id!=C::Tactician)||Take.Id==C::Harpooner):Method==Form::Blade;}
   bool Support()const{return Signature()?(Take.Id>=C::Apothecary&&Take.Id<=C::Dreamcaller):First.Action>=Action::Heal;}
   bool HasPet()const{
    return (Take.Id>=C::Falconer&&Take.Id<=C::Beastbinder)||First.Site==Site::Pet||Second.Site==Site::Pet||
      First.Action==Action::Pet||First.Action==Action::Duet||First.Action==Action::Bond||
      Second.Action==Action::Pet||Second.Action==Action::Duet||Second.Action==Action::Bond;
   }
   explicit FScene(FTake Plan,int Frame,void* Surface,bool Large):FStage(Surface,float(Frame)/float(Frames-1),Large),
    Take(Plan),Time(float(Frame)/float(Frames-1)),Launch(Unit((Time-.16f)/.34f)),
    Release(Unit((Time-.44f)/.41f)),Return(Unit((Time-.62f)/.29f)),
    Sequence(FluxAspects::Rule(Plan.Id)),Armor(C::Roster[Plan.Id].Color)
   {
    if(Signature())Element=Sequence.Tone;
    else{
     const auto& Path=FluxEvolution::Read(Plan.Id,Plan.Col,Plan.Track==ETrack::Form?Plan.Variant:0);
     Method=Path.Form;Element=Path.Tone;First=Path.After;
     const auto Loan=C::Plan(Plan.Col,C::Budget);
     const int Anchor=C::Root(Plan.Col,Plan.Track==ETrack::Form?Plan.Variant:0);
     if(Plan.Track==ETrack::Path||Plan.Track==ETrack::Form)Second=FluxArts::Focus(Plan.Id,Anchor,C::Rank(Loan,Anchor));
     if(Plan.Track==ETrack::Skill){
      const int Node=Plan.Variant*C::Cols+Plan.Col;
      First=FluxArts::Focus(Plan.Id,Node,C::Rank(Loan,Node));
     }
     if(Plan.Track==ETrack::Echo){
      const auto& Pair=FluxEncore::Skill(Plan.Id,Plan.Col,Plan.Variant);
      First=Pair.First;Second=Pair.Second;
     }
    }
    SparkColor=Tints[int(Element)];
    Drift=Circle*Time;
    const float Sway=std::sin(Drift);
    const float Dip=Bell(Launch);
    const float Dash=Fighter()?2.32f:Method==Form::Evade?1.55f:Method==Form::Recall?1.02f:.35f;
    const float Lunge=Ease(.22f,.45f,Time)-Ease(.63f,.88f,Time);
    Feet={-2.36f+Dash*Lunge-.14f*Dip,-.34f-.18f*Dip,.02f};
    Shoulder=Feet+V{.035f+Lunge*.106f,0,1.64f+.026f*Sway-.13f*Dip};
    Partner=Feet+V{-.42f+.19f*std::sin(Drift),.71f,2.43f+.14f*std::cos(2*Drift)};
    Mark={2.08f+.32f*Bell(Release),-.38f,1.17f+.024f*Sway};
    Secondary={4.62f,1.22f,1.13f+.07f*std::cos(Drift)};
   }
#include "VocationProps.inl"
#include "VocationDiorama.inl"
#include "VocationPreviewFX.inl"
#include "VocationSeasPreview.inl"
   void Paint(){
    Harbor();
    Target(Secondary,.84f,true);
    Target(Mark,1.f,false);
    Operator();
    if(HasPet())Buddy(Partner,.77f,Armor);
    if(Signature())Transform();
    else Branch();
    if(!Signature()){
     if(Take.Track==ETrack::Echo)Encore();
     Effect(First,Release,1);
     if(Second.Any())Effect(Second,Return,-1);
     SeaMoves();
    }
   }
  };
 }

 bool Render(FTake Take,int Frame,void* BGRA,std::size_t Count){
  if(!Take.Valid()||Frame<0||Frame>=Frames||!BGRA||(Count!=Bytes&&Count!=TileBytes))return false;
  Studio::FScene Model(Take,Frame,BGRA,Count==Bytes);
  Model.Paint();
  return true;
 }
}
