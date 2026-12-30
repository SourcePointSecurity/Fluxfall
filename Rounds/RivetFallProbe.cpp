// Bake support samples for pursuit-razor landing measurements.
#include "../Source/Flux/RivetArmsMotion.h"
#include "../Source/Flux/PursuitMotion.h"
#include <fstream>
#include <iomanip>
int main()
{
    std::ofstream File("Saved/Release13/RivetFall.csv");File<<std::fixed<<std::setprecision(5);
    for(int Tier=0;Tier<3;++Tier)for(int Compact:{0,1})for(int Side:{-1,1})
    {
        const SightlineMotion::FInput I={4,Tier,.67f,.7f,.2f,0,0,0,0,0,0,float(Side)};
        ImpactMotion::FStart F;
        F.Compact=Compact!=0;F.Side=float(Side);F.Pursuit=true;F.Razor=true;F.Tier=Tier;
        PursuitMotion::Evaluate(I,0,F.J,nullptr,-1);
        RivetArms::FBody Body;Body.Air=84.f;
        Body.Pose(I,{},false,false,F.J);
        for(int N=0;N<=40;++N)
        {
            SightlineMotion::FJoint J[12]{};
            const float Age=N*ImpactMotion::Duration(0)/40;
            ImpactMotion::Pose(F,Age,J);
            for(int K=0;K<(Tier?5:12);++K)
            {
                const auto& P=J[K];
                File<<Tier<<' '<<Compact<<' '<<Side<<' '<<N<<' '<<K<<' '<<P.X<<' '<<P.Y<<' '<<P.Z+RivetArms::Descent(84,0,Age)
                    <<' '<<P.Pitch<<' '<<P.Yaw<<' '<<P.Roll<<' '<<P.Stretch<<" 0\n";
            }
        }
    }
    return File.good()?0:1;
}
