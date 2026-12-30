#define WITH_DEV_AUTOMATION_TESTS 0
#define FLUX_DUET_PROBE 1
#include "WildDuetTests.cpp"
#include <cstdio>

int main()
{
 WildDuet::Audit::FTrial T;
 const bool Pass=WildDuet::Audit::Test(T);
 std::printf("Class x partner %s bindings=%d clocks=%d frames=%d controls=%d checks=%d line=%d %s\n",
  Pass?"PASS":"FAIL",T.Cases,T.Steps,T.Clips,T.Input,T.Checks,T.Line,T.Why);
 return Pass?0:1;
}
