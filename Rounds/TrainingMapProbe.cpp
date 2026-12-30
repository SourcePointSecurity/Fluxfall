// The current and previous armories plus a deliberately ragged future page.
#define FLUX_TRAINING_MAP_PROBE 1
#define WITH_DEV_AUTOMATION_TESTS 0
#pragma warning(push)
#pragma warning(disable:4244)
#include "ArmorRules.h"
#pragma warning(pop)
#include "ArsenalBook.h"
#include "TrainingMapTests.cpp"
#include <cstdio>

int main()
{
 FluxTraining::Audit::FReport T;
 const bool OK=FluxTraining::Audit::Test(T,Archipelago::End)&&
  FluxTraining::Audit::Test(T,Arsenal::End)&&FluxTraining::Audit::Test(T,Arsenal::End+17);
 std::printf("TrainingMap %s classes=%d guns=%d boards=%d subjects=%d steps=%d lists=%d checks=%d line=%d %s\n",
  OK?"PASS":"FAIL",int(FluxClasses::Count),Arsenal::End,T.Boards,T.Subjects,T.Steps,T.Lists,T.Checks,T.Line,T.Why);
 return OK?0:1;
}
