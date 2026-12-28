#include "AtlasChecks.h"
#include <cstdio>
#include <chrono>
int main()
{
    const auto Begin=std::chrono::steady_clock::now();
    int N=0;
    const int Fail=AtlasMotion::CheckAtlas(N);
    const double Elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-Begin).count();
    std::printf("%s %d solver checks in %.3f s (line %d)\n",Fail?"FAIL":"PASS",N,Elapsed,Fail);
    return Fail?1:0;
}
