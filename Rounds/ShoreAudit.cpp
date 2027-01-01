#define WITH_DEV_AUTOMATION_TESTS 0
#define FLUX_PARTNER_PROBE
#include "PartnerTests.cpp"
#include <cstdio>
int main(){
 PartnerAudit::FReport checks;
 const int detail=PetTraining::Checks::Verify();
 if(!PartnerAudit::Run(checks)){
  std::fprintf(stderr,"Failed at %d of %d (%s) practice %d\n",checks.Line,checks.Checks,checks.Why,detail);
  return 1;
 }
 std::printf("ShoreAudit PASS %d pets, %d skills, %d plans, %d links, %d stamps, %d checks\n",FieldPet::Count,checks.Skills,checks.Paths,checks.Links,checks.Frames,checks.Checks);
 return detail!=0;
}
