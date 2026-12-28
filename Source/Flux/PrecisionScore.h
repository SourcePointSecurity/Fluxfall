#pragma once

namespace FluxPrecision
{
 // One award per discharge. A later pellet or pierced target can improve
 // the best individual result, never add together several weak contacts.
 constexpr int Score(bool Critical,float Range){
  return int(Critical)+int(Range>1600)+int(Range>2500);
 }
 constexpr int Improve(int& Paid,bool Critical,float Range){
  const int Candidate=Score(Critical,Range);
  if(Candidate<=Paid)return 0;
  const int Gain=Candidate-Paid;
  Paid=Candidate;
  return Gain;
 }
}
