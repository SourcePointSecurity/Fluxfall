#define WITH_DEV_AUTOMATION_TESTS 0
#define FLUX_ASPECT_PROBE 1
#include "VocationAspectTests.cpp"
#include <cstdio>

int main()
{
 FluxAspects::Audit::FResult R;
 const bool Success=FluxAspects::Audit::Test(R);
 std::printf("Transformations %s roles=%d pairs=%d clocks=%d pulses=%d points=%d seals=%d checks=%d line=%d %s\n",
  Success?"PASS":"FAIL",R.Roles,R.Pairs,R.Timelines,R.Pulses,R.Points,R.Seals,R.Checks,R.Line,R.Message);
 return Success?0:1;
}
