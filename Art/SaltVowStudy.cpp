// C++20. Pass an optional output pathname to bake the Blender joint stream.
#include "SaltVowProof.h"
#include <fstream>
#include <iostream>
#include <iomanip>

int main(int Count,char** Args)
{
    auto R=SaltVow::Study();
    std::cout<<"Salt Vow proof "<<(R?"PASS":"FAIL")<<" line="<<R.Failed<<" checks="<<R.Checks
             <<" rooms="<<R.Rooms<<" profiles="<<R.Passes<<" calls="<<R.Calls
             <<" contours="<<R.Contours<<" poses="<<R.Poses<<'\n';
    if(!R||Count>2)return 1;
    if(Count==2)
    {
        std::ofstream Out(Args[1],std::ios::out|std::ios::binary);
        Out<<std::setprecision(10);
        for(int Id=SaltVow::Lancer;Id<=SaltVow::Mason;++Id)
        for(int Frame=0;Frame<=120;++Frame)
        {
            const auto Pose=SaltVow::Pose(SaltVow::Rehearsal(Id,Frame));
            for(int I=0;I<SaltVow::PartCount;++I)
            {
                const auto& J=Pose.Bone[I];
                Out<<SaltVow::Style(Id).Piece<<'\t'<<Frame<<'\t'<<I<<'\t'<<SaltVow::Mesh[I]<<'\t'
                   <<J.X<<'\t'<<J.Y<<'\t'<<J.Z<<'\t'<<J.Pitch<<'\t'<<J.Yaw<<'\t'<<J.Roll<<'\n';
            }
        }
        Out.flush();
        if(!Out.good())return 2;
    }
    return 0;
}
