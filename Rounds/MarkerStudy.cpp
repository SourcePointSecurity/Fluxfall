#include "OutlandsMarkers.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cmath>
#include <random>

using namespace Outland::Markers;
int main()
{
    // Cluster photographed alongside the rail in Compass Dock.
    FBoard P(1280,720,646,359,false,false,false);
    auto A=P.Label(728,332,47.5f,27,7,true);
    auto B=P.Label(792,318,28,2,7,false);
    assert(A.Shown&&B.Shown);
    std::printf("Camera sample signal %.1f %.1f drone %.1f %.1f\n",A.X,A.Y,B.X,B.Y);
    assert(!(A.X==728&&A.Y==332&&B.X==792&&B.Y==318));
    assert(!P.At(5).Blocks(P.At(0))&&!P.At(6).Blocks(P.At(0)));
    assert(!P.At(5).Blocks(P.At(6)));
    // Work in logical HUD units at 4:3, 16:10, 16:9, 21:9 and 32:9.
    struct View{float w,h;};
    std::minstd_rand R(274);
    int Frames=0,Contacts=0,Visible=0,Key=0,KeyOn=0,Direct=0,Hits=0,Overflow=0;
    for(auto V:{View{1280,960},View{1280,800},View{1280,720},View{1680,720},View{2560,720}})
    for(int I=0;I<4000;++I)
    {
        const auto U=[&](){return float(R()%10001)/10000.f;};
        float X=V.w/2,Y=V.h/2;
        FBoard Board(V.w,V.h,X+64*U()-32,Y-20+40*U(),I%3==0,I%7==1,I%23==1);
        bool Track=I%5==0;
        if(Track)Board.Mark({X-86,Y-147,X+86,Y-92});
        int Edge=Board.Size();
        // Alternate crowded rings near aim with edge and panel-adjacent tags.
        float VX=I%2?X-120+240*U():90+U()*(V.w-180);
        float VY=I%2?Y-95+175*U():139+U()*(V.h-355);
        for(int J=0;J<12;++J)
        {
            float QX=std::clamp(VX+190*U()-95,55.f,V.w-55);
            float QY=std::clamp(VY+100*U()-50,100.f,V.h-137);
            auto Tag=Board.Label(QX,QY,J<2?47.5f:28.f,J==0?27.f:J==1?22.f:2.f,J%3==1?12.f:7.f,J<2);
            Contacts++;
            Key+=J<2;
            if(!Tag.Shown)
            {
                if(J<2)std::printf("Lost %.0fx%.0f %d probe=%d pos %.1f %.1f\n",V.w,V.h,I,J,QX,QY);
                continue;
            }
            KeyOn+=J<2;
            Direct+=QX==Tag.X&&QY==Tag.Y;
            ++Visible;
        }
        for(int J=0;J<12;++J)Hits+=Board.Hit(VX-110+220*U(),VY+U()*140-60,14+24*U()).Shown;
        for(int J=Edge;J<Board.Size();++J)
        {
            FRect Placed=Board.At(J);
            assert(Placed.L>=7&&Placed.T>=14&&Placed.R<=V.w-7&&Placed.B<=V.h-136);
            for(int K=0;K<J;++K)assert(!Placed.Blocks(Board.At(K)));
        }
        for(int J=0;J<100;++J)Board.Mark({0,0,1,1});
        assert(Board.Size()==48);
        assert(!Board.Label(667,234,27,2,7,false).Shown&&!Board.Hit(880,320,10).Shown);
        ++Overflow;
        ++Frames;
    }
    std::printf("MarkerStudy frames=%d shown=%d/%d priority=%d/%d direct=%d hits=%d atCapacity=%d no overlaps\n",Frames,Visible,Contacts,KeyOn,Key,Direct,Hits,Overflow);
    return KeyOn==Key&&Visible>Contacts*.87&&Hits>Frames*3&&Direct>Frames*2?0:1;
}
