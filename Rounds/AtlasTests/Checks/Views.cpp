#include "AtlasMotion.h"
#include <cstdio>
#include <fstream>
#include <initializer_list>

int main()
{
    using namespace AtlasMotion;
    std::ifstream S("Sectors.txt");
    std::ofstream O("Views.csv");
    O.precision(13);
    int W,C,D,M,N=0;
    while(S>>W>>C>>D>>M)
    {
        if(!Eligible(C,D,M))continue;
        for(double T:{0.,6.,15.,29.,44.,57.,73.,91.,105.})
        {
            const auto F=Pose(C,D,M,true,T);
            O<<W<<" "<<C<<" "<<D<<" "<<M<<" "<<T<<" "<<Bearing(C,D,M,true);
            for(int I=0;I<Pieces(C);++I)
            {
                auto Add=[&](V Q){O<<" "<<Q.X<<" "<<Q.Y<<" "<<Q.Z;};
                const auto Q=F.At(I);
                Add(Q);
                Add(F.At(I,{1.,0.,0.})-Q);
                Add(F.At(I,{0.,1.,0.})-Q);
                Add(F.At(I,{0.,0.,1.})-Q);
            }
            O<<"\n";++N;
        }
    }
    if(!O||N<1300)return 1;
    std::printf("PASS %d transforms for district visibility\n",N);
}
