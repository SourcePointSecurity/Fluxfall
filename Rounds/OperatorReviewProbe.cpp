// cl /std:c++17 /EHsc /W4 /WX /I Source\Flux Rounds\OperatorReviewProbe.cpp
#include "OperatorCardRules.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

namespace OC=OperatorCards;

static int Geometry(const std::vector<OC::FZone>& Boxes)
{
 int checks=0;
 for(const auto& A:Boxes){
  assert(A.X>=0&&A.Y>=0&&A.X+A.W<=1280&&A.Y+A.H<=720&&A.W>=28&&A.H>=28);
  for(const auto& B:Boxes){
   if(&A==&B)continue;
   assert(A.X>=B.X+B.W||B.X>=A.X+A.W||A.Y>=B.Y+B.H||B.Y>=A.Y+A.H);++checks;
  }
  for(const float Width:{800.f,1024.f,1280.f,1920.f,2560.f,3440.f,3840.f})
  for(const float Height:{600.f,720.f,768.f,1024.f,1080.f,1440.f,2160.f}){
   const float U=std::min(Width/1280.f,Height/720.f);
   const float X=std::round(Width*.5f+U*(A.Center()-640.f));
   const float Y=std::round(Height*.5f+U*(A.Middle()-360.f));
   assert(A.Has((X-Width*.5f)/U+640.f,(Y-Height*.5f)/U+360.f));++checks;
  }
 }
 return checks;
}
int main()
{
 std::set<std::string> Tips,Roles;
 std::vector<OC::FZone> Title={OC::DeckClip,OC::Model,OC::Pet,OC::ClassButton,OC::PrevSkill,OC::NextSkill,
  {581,270,57,76},{1191,270,57,76},{52,659,208,48},{272,659,264,48},{548,659,184,48},{1050,659,196,48}};
 std::vector<OC::FZone> CrewPage={OC::Before,OC::After,OC::CrewClip,OC::Armor,OC::Loadouts,
  OC::Paths,OC::Talents,OC::Advanced,OC::TurnPage,OC::Apply,OC::Undo,OC::Close};
 for(int N=0;N<Crew::Nodes;++N)CrewPage.push_back(OC::Node(N));
 int selections=0,steps=0;
 for(int H=0;H<Crew::Count;++H){
  const auto& Card=OC::Note(H);
  Tips.insert(Card.Tip);Roles.insert(Card.Role);
  assert(Crew::NodeValid(Card.Talent)&&std::string(Card.Tip).size()<=83);
  Title.push_back(OC::Index(H));
  OC::FStudy S;
  S.SetPilot(H);
  for(int D:{-1,1}){
   std::set<int> choices;
   for(int N=0;N<Crew::Nodes;++N){
    S.StepBy(D);
    assert(Crew::NodeValid(S.Node));choices.insert(S.Node);++selections;
   }
   assert(S.Node==Card.Talent&&choices.size()==Crew::Nodes);
  }
  assert(S.Drag(865,true,true)==0&&std::abs(S.Drag(965,true,false)-52.f)<1.e-4f);
  assert(S.Drag(967,false,false)==0&&S.Drag(988,true,false)==0);
  S.Frame(0,0,4);assert(std::abs(S.Zoom-.8f)<1.e-4f);
  S.SetPilot(H);assert(S.Zoom>.7f);
  S.SetPilot((H+1)%Crew::Count);assert(S.Zoom==0&&!S.Dragging);
  for(int fps:{20,24,30,48,60,90,120,144,180,240}){
   const float dt=1.f/fps;
   OC::FStudy View;
   View.SetPilot(H);
   OC::FSentinel Gate;
   OC::FSelector DPad;
   assert(!Gate.Fire(.9f,true,false));
   assert(!DPad.Move(1.,0,false));
   assert(!Gate.Fire(0,false,false)&&!DPad.Move(.2f,.1f,false));
   int hot=0,moves=0;
   for(int j=0;j<fps*2;++j){
    const float t=j*dt;
    View.Frame(j<fps?1.f:-1.f,dt,0);
    if(j==fps-1)assert(View.Zoom==1);
    hot+=Gate.Fire(.78f,false,false);
    moves+=DPad.Move(-.9f,t,false);++steps;
   }
   assert(!View.Zoom&&hot==1&&moves>=7&&moves<=9);
   assert(!Gate.Fire(0,false,true)&&!Gate.Fire(1,true,false));
   assert(!Gate.Fire(.01f,false,false)&&Gate.Fire(.65f,false,false)&&!Gate.Fire(1,true,false));
   assert(!DPad.Move(.78f,3,true)&&!DPad.Move(-1,4,false));
   assert(!DPad.Move(0,5,false)&&DPad.Move(.9f,5.1f,false)==-1);
  }
 }
 assert(Tips.size()==Crew::Count&&Roles.size()==Crew::Count);
 std::printf("PASS operator review. %d operators, %d skill steps, %d input frames, %d hit-zone checks.\n",
  Crew::Count,selections,steps,Geometry(Title)+Geometry(CrewPage));
}
