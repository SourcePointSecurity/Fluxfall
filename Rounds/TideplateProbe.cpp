// Engine-free deterministic proof for the Tideplate entitlement ledger,
// page transitions and complete installed relief geometry.
#include "TideplateBook.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <vector>

namespace Probe
{
using namespace Tideplate;
struct Seat {double X,Y,Z,Radius,Sink;};
struct Record {const char* Name;Seat Sides[2];};
#define TEXT(S) S
constexpr Record Sockets[]={
#include "TideplateFit.inl"
};
#undef TEXT
constexpr int Faces[]={1046,1452,798,1372};
constexpr const char* Names[]={"hart","crab","drake","chart"};
struct Point{double X,Y,Z;};
using Face=std::array<Point,3>;
static unsigned long long Checks=0;
void Require(bool Good,const char* Why)
{
    ++Checks;
    if(!Good){std::cerr<<"FAIL "<<Why<<" at "<<Checks<<'\n';std::exit(1);}
}
void Ledger()
{
    for(int Mode=0;Mode<3;++Mode)for(int Paid=0;Paid<2;++Paid)for(int Mask=0;Mask<4096;++Mask){
        int G=0;
        if(Paid&&Mode==1){
            if(Mask&15)G|=1;
            if(Mask&240)G|=2;
            if(Mask&3840)G|=4;
        }
        for(const int Wins:{0,1,4,5,9,10,15,16}){
            const auto H=VictoryMantles::History(Wins,Mode,Paid,12,Mask);
            Require(H.Guardians==G,"paid mask");
            for(int ID=20;ID<=23;++ID){
                constexpr int Totals[]={1,5,10,16};
                constexpr int Tags[]={1,2,4,7};
                const int N=ID-20;
                const bool Open=Wins>=Totals[N]||(G&Tags[N])==Tags[N];
                Require(Earned(H,ID)==Open,"availability");
                Require(Earned({0,0,true},ID),"loan");
                for(int Step:{-1,1}){
                    int Chosen=OwnedStep(H,ID,Step);
                    Require(Printed(Chosen)&&(Chosen==ID||Earned(H,Chosen)),"only earned");
                    bool Found=false;
                    for(int K=1;K<=4;++K){
                        const int V=20+(N+4+Step*K)%4;
                        if(!Earned(H,V))continue;
                        Found=true;
                        Require(Chosen==V,"nearest award");
                        break;
                    }
                    if(!Found)Require(Chosen==ID,"no awards");
                }
            }
        }
    }
    for(int Pick=0;Pick<24;++Pick)for(int Installed=0;Installed<24;++Installed){
        const int Next=Switch(Pick,Installed);
        Require(Printed(Next)!=Printed(Pick),"toggle page");
        if(Printed(Pick)!=Printed(Installed))Require(Next==Installed,"cursor return");
    }
    for(int X=-48;X<=72;++X){
        const bool Valid=X>=20&&X<24;
        Require(Printed(X)==Valid,"stable range");
        if(!Valid)Require(!Earned({123,7,true},X),"invalid loan");
    }
    for(int N=20;N<24;++N){
        int I=N;
        for(int K=0;K<4;++K)I=Browse(I,-1);
        Require(I==N,"reverse wrap");
        for(int K=0;K<4;++K)I=Browse(I,1);
        Require(I==N,"forward wrap");
    }
    for(int Flash=-1;Flash<102;++Flash){
        Require(Light(false,Flash)==0,"motion off");
        Require(Light(true,Flash)==(Flash<=25?0:std::min(100,Flash)),"flash strength");
    }
}
void Fit(const std::string& Folder)
{
    static_assert(std::size(Sockets)==72);
    std::set<std::string> Receivers;
    for(const auto& Mount:Sockets)Receivers.insert(Mount.Name);
    Require(Receivers.size()==72,"distinct sockets");
    for(int I=0;I<4;++I){
        std::ifstream Stream(Folder+"/tideplate_"+Names[I]+".tri");
        Require(bool(Stream),"seal geometry");
        int R,G,B;
        std::set<int> Channels;
        std::vector<Face> Tri;
        while(Stream>>R>>G>>B){
            Channels.insert(65536*R+256*G+B);
            Face Read{};
            for(auto& V:Read)Require(bool(Stream>>V.X>>V.Y>>V.Z),"triangle");
            Tri.push_back(Read);
        }
        Require(Stream.eof()&&int(Tri.size())==Faces[I]&&Channels.size()==6,"published geometry");
        for(const auto& Mount:Sockets){
            for(const auto& Side:Mount.Sides){
                const double Sign=Side.Y>0?1.:-1.;
                const auto Place=[&](const Point& V){
                    const auto D=V.Y*(V.Y<0?Side.Sink:Side.Radius);
                    return Point{Side.X+Side.Radius*V.X,Side.Y+Sign*D,Side.Z+Side.Radius*V.Z};
                };
                for(const auto& Triangle:Tri){
                    Point A=Place(Triangle[0]),U=Place(Triangle[1]),V=Place(Triangle[2]);
                    for(const auto& P:{A,U,V})Require(P.Z<4.1&&P.Z>-2.75&&std::abs(P.Y)<8.3,"sight envelope");
                    U.X-=A.X;U.Y-=A.Y;U.Z-=A.Z;
                    V.X-=A.X;V.Y-=A.Y;V.Z-=A.Z;
                    const double X=V.Y*U.Z-V.Z*U.Y,Y=V.Z*U.X-V.X*U.Z,Z=V.X*U.Y-V.Y*U.X;
                    Require(X*X+Y*Y+Z*Z>1.e-16,"nondegenerate relief");
                }
            }
        }
    }
}
}
int main(int argc,char** argv)
{
    if(argc!=2)return 2;
    Probe::Ledger();
    Probe::Fit(argv[1]);
    std::cout<<"Tideplate proof PASS "<<Probe::Checks<<" checks, 4096 ledgers, 144 placements x 4 finishes\n";
}
