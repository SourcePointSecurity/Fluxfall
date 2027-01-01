// Standalone C++17 rehearsal. No game installation, save or network required.
#include "ArsenalArc.h"
#include "ArsenalMotion.h"
#include "VaultRules.h"
#include "Gunplay.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <set>
#include <tuple>
#include <cmath>
#include <cstdlib>
#include <limits>

namespace Study
{
using namespace Arsenal;
using AfterstormFrame::FPose;
struct FItem {
    const char* Name;
    int Model;
    float Power,Period,Spread,Reload;
    int Capacity,Pellets,Gate;
};
#define TEXT(X) X
constexpr FItem Items[]={
#include "ArsenalCatalog.inl"
};
#undef TEXT
static_assert(sizeof(Items)/sizeof(*Items)==End-First);
int Current=-1,Rate=0;
unsigned long long Count=0;
void require(bool Good,const char* Message)
{
    ++Count;
    if(!Good){
        std::cerr << "Check " << Count << " failed on #" << Current << " at " << Rate << "Hz: " << Message << '\n';
        std::exit(2);
    }
}
struct FVec
{
    double X=0,Y=0,Z=0;
    FVec operator*(double K)const{return {X*K,Y*K,Z*K};}
    FVec operator-(const FVec& B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    double operator|(const FVec& B)const{return X*B.X+Y*B.Y+Z*B.Z;}
};
void curves(int Id)
{
    const auto& D=Rule(Id);
    const auto& Item=Items[Id-First];
    require(Item.Model==ModelFor(Id)&&Item.Pellets==D.Rays,"catalog registration");
    require(Gunplay::Detachable(Item.Model)&&ReceiverMotion::Valid(Item.Model),"hand and actuator registration");
    require(Item.Gate>=1&&Item.Gate<=1200&&Item.Power>0&&Item.Reload>0,"power and gate");
    require(Item.Spread>.01f&&Item.Period>=.05f&&Item.Capacity>=4,"handling");
    require(!Reflect(D.Flight,true,1.,-.5),"embedded origin cannot bounce");
    require(!Reflect(D.Flight,false,1.,-.03),"glancing tangent cannot bounce");
    require(Reflect(D.Flight,false,1.,-.25)==(D.Flight==EFlight::Bank||D.Flight==EFlight::Skip),"floor bounce policy");
    require(Reflect(D.Flight,false,0.,-.25)==(D.Flight==EFlight::Bank),"wall bounce policy");
    if(Flying(D.Flight)){
        for(double Z:{-1400.,-980.,-480.,0.}){
            const double G=Gravity(D,Z);
            for(int S:{0,1}){
                const double T=Zero(D,float(S))/Velocity(D);
                const auto V=FVec{Velocity(D),0,Rise(D,Z,float(S))};
                const auto Whole=Travel(V,G,T);
                require(std::abs(Whole.Z)<.00001,"ballistic sight zero");
                double Height=0,Side=0;
                FVec H=V;
                for(int N=0;N<89;++N){
                    const auto Span=Travel(H,G,T/89.);
                    Height+=Span.Z;Side+=Span.X;H.Z+=G*T/89.;
                }
                require(std::abs(Height)<.00001&&std::abs(Side-Whole.X)<.00001,"flight is independent of subdivision");
            }
        }
    }
    const FVec W={140.,0,-96.},N={0,0,1};
    auto B=Rebound(W,N,.85,.78);
    require(B.Z>0&&B.X>0&&(B|B)<(W|W),"impact dissipates energy");
    for(int Mode=0;Mode<=2;++Mode)for(int Phase=0;Phase<24;++Phase){
        FCycle C;
        C.Primed=Mode==2;C.Phase=Phase;
        const auto Plan=C.Plan(Id,float(Mode)*.5f);
        require(Plan.Id==Id&&Plan.Rays==Item.Pellets&&Plan.Delay>0&&Plan.Impulse>.1f,"round parameters");
        for(int J=0;J<Plan.Rays;++J){
            const auto Shift=Pattern(Plan,J);
            require(std::isfinite(Shift.Up)&&std::isfinite(Shift.Right)&&Shift.Noise>=0,"finite spread");
            if(!J)require(Shift.Up==0&&Shift.Right==0,"center ray retained");
            double Last=-1;
            for(int K=0;K<=Samples(D.Flight);++K){
                const auto P=Knot(Plan,J,K);
                require(P.Run>Last&&std::abs(P.Side)<39&&std::abs(P.Up)<37,"ordered conservative trace chords");
                if(K==Samples(D.Flight))require(P.Run==D.Reach&&P.Side==0&&P.Up==0,"final chord reaches line of aim");
                Last=P.Run;
            }
        }
    }
}
void input(int Id,int Hz)
{
    const auto& D=Rule(Id);
    const auto& Item=Items[Id-First];
    const EPump K=D.Pump;
    FCycle C;
    FInput S;
    S.Dt=1.f/Hz;S.Capacity=S.Ammo=Item.Capacity;
    const auto Wait=[&](float Time,bool Held=false){
        S.Held=Held;
        const int Steps=std::max(1,int(.5f+Time*Hz));
        for(int J=0;J<Steps;++J){
            C.Step(Id,S);
            require(C.Focus>=0&&C.Focus<=1&&C.Meter>=0&&C.Meter<=1,"bounded readiness");
        }
    };
    const auto Launch=[&](bool Special){
        const auto V=C.Plan(Id,S.Aim);
        const bool Same=K==EPump::Repeat;
        require(S.Ammo>0,"technique achievable before reload");
        require(Technique(V,Same)==Special,"expected technique timing");
        if(Special&&Mark(K))require(!Technique(V,!Same),"marked target cannot switch condition");
        const auto H=Contact(V,0,Special,true,true);
        require(H>=(Special?1.2f:1.f)&&H<2.5f,"contact reward budget");
        require(Contact(V,1,Special,true,true)<H,"secondary decay");
        C.Spend(V);--S.Ammo;
        C.Confirm(V,D.Rays,true,Special);
    };
    switch(K){
    case EPump::Beat:Launch(false);Wait(Time(Id));break;
    case EPump::Rest:case EPump::Brace:Wait(Time(Id)+.15f);break;
    case EPump::Focus:S.Aim=1;Wait(Time(Id)+.15f);break;
    case EPump::Repeat:case EPump::Change:case EPump::Crit:case EPump::Volley:Launch(false);Wait(Item.Period);break;
    case EPump::Hit:for(int J=0;J<D.Cost;++J){Launch(false);Wait(Item.Period,true);}break;
    case EPump::Rise:case EPump::Fade:
        S.Aim=float(K==EPump::Fade);Launch(false);S.Aim=1-S.Aim;Wait(Item.Period+.125f);break;
    case EPump::Burst:for(int J=1;J<D.Cost;++J){Launch(false);Wait(Item.Period*.78f,true);}break;
    case EPump::Vent:for(int J=0;J<D.Cost;++J){Launch(false);Wait(Item.Period,true);}Wait(.21f);break;
    case EPump::Low:while(S.Ammo>D.Cost){Launch(false);Wait(Item.Period,true);}break;
    case EPump::Opening:Wait(.02f);break;
    case EPump::Land:S.Air=true;Wait(.22f);S.Air=false;Wait(.12f);break;
    case EPump::Run:S.Side=460;Wait(.62f);break;
    case EPump::Forward:case EPump::Back:S.Forward=K==EPump::Forward?490.f:-490.f;Wait(.55f);break;
    case EPump::Reverse:S.Side=260;Wait(.16f);S.Side=-260;Wait(.13f);break;
    case EPump::Hitch:
        S.Forward=540;Wait(.6f);require(!C.Primed,"hitch needs a stop");
        S.Forward=0;Wait(.15f);break;
    case EPump::Tack:
        S.Forward=310;Wait(.5f);require(!C.Primed,"tack needs two axes");
        S.Side=-310;Wait(Time(Id)+.16f);break;
    case EPump::Haul:
        S.Forward=-425;Wait(.4f);require(!C.Primed,"haul needs a return");
        S.Forward=240;Wait(.13f);break;
    case EPump::Reef:
        S.Side=-210;Wait(.8f);require(!C.Primed,"reef needs aim");
        S.Aim=1;Wait(Time(Id)+.13f);break;
    case EPump::Glide:
        S.Side=285;Wait(.6f);require(!C.Primed,"glide needs air");
        S.Air=true;Wait(Time(Id)+.14f);break;
    case EPump::Thaw:
        S.Aim=1;Wait(Time(Id)+.13f);require(!C.Primed,"thaw needs release");
        S.Aim=0;Wait(.15f);break;
    case EPump::Scull:
        S.Side=305;Wait(.14f);S.Side=-260;Wait(.19f);
        require(!C.Primed,"scull needs both switches");
        S.Side=284;Wait(.14f);break;
    case EPump::Crack:
        Wait(Time(Id)+.13f);require(!C.Primed,"crack needs movement");
        S.Forward=-310;Wait(.17f);break;
    }
    Launch(true);
    if(D.House>=5){
        require(!C.Primed&&!C.Stance&&!C.Life&&!C.Meter,"tide charge spent once");
        S.Side=S.Forward=0;S.Air=S.Held=false;S.Aim=0;
        Wait(3.7f);require(!C.Primed,"no free follow-up while stationary");
    }
    if(K==EPump::Opening){Wait(Item.Period);require(!C.Primed,"first-shot condition consumed");}
    if(K==EPump::Vent)require(C.Steam==3,"vent releases exactly four shots");
    C.Reset();
    require(!C.Primed&&!C.Steam&&!C.Count&&C.Phase==0&&!C.Airborne&&!C.Lifted&&!C.Reclaimed,"reset clears every preparation");
    S.Capacity=0;C.Primed=true;C.Step(Id,S);require(!C.Primed,"invalid magazine cancels pending technique");
}
void vault()
{
    std::set<int> Seen;
    int Focus=0;
    for(int Page=0;Page<VaultTrail::Pages;++Page){
        for(int Y=0;Y<VaultTrail::Rows(Page);++Y)for(int X=0;X<6;++X){
            int I=VaultTrail::Move(Focus,X,Y);
            require(Seen.insert(I).second,"no duplicate filter position");
            require(VaultTrail::Local(I)==Y*6+X&&VaultTrail::Page(I)==Page,"grid pointer matches keyboard");
            require(VaultTrail::Move(I,-X,-Y)==Focus,"reversible navigation");
            require(VaultTrail::Page(VaultTrail::Turn(I,1))==(Page+1)%VaultTrail::Pages,"page turn");
        }
        Focus=VaultTrail::Turn(Focus,1);
    }
    require(Focus==0&&Seen.size()==VaultTrail::Cells&&Seen.count(VaultTrail::Recent),"all filters reachable");
}
constexpr int Hz=60,Frames=241,Channels=8;
void book(std::ofstream& Write)
{
    const int Header[]={0x41524D53,Models,Frames,Hz,Channels,9};
    Write.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    const auto Put=[&](FPose Value){
        const float Row[]={Value.X,Value.Y,Value.Z,Value.Pitch,Value.Yaw,Value.Roll,Value.PX,Value.PY,Value.PZ};
        for(const float Member:Row)require(std::isfinite(Member)&&std::abs(Member)<720,"finite joint transform");
        Write.write(reinterpret_cast<const char*>(Row),sizeof(Row));
    };
    for(int I=0;I<Models;++I){
        const int M=I+FirstModel,Id=FirstIn(I);
        Current=Id;Rate=Hz;
        const auto& Item=Items[Id-First];
        const auto Path=ReloadPose(M);
        FDrive Drive;
        AfterstormFrame::FFireState Input;
        float Last=-1,Pulse=0;
        for(int Frame=0;Frame<Frames;++Frame){
            const float T=float(Frame)/Hz;
            if(Frame==11||Frame==69||(Frame==36&&Item.Period<.399f)){
                Drive.Fire(M,Item.Period,Frame==69);
                Last=T;Pulse=Impulse(Id);
            }
            const float Reload=Unit((T-1.73f)/Item.Reload);
            const float Dip=Ramp(0,.2f,Reload)*(1-Ramp(.7f,1.f,Reload));
            const float Drop=Ramp(.16f,.4f,Reload)*(1-Ramp(.46f,.7f,Reload));
            const float Rack=std::sin(3.14159265f*Unit((Reload-.7f)*5.f));
            const float Kick=Pulse*(1-Ramp(0,.27f,T-Last));
            Input.Energy=Ramp(.69f,1.11f,T)*(1-Ramp(1.17f,1.58f,T));
            Input.Charged=Input.Energy>.99f;
            Drive.Advance(1.f/Hz);
            const auto Parts=Drive.Solve(M,Input,Reload);
            const double Contact=Gunplay::Ramp(0,.12,T-Last)*(1-Gunplay::Ramp(.1,.175,T-Last));
            const auto Feed=Gunplay::Feed(M,Drop,Reload<.43f,true);
            Put({-5*Kick-2*Rack+11*Drop+7*Dip,0,Path.Lift*Dip,5*Kick+Path.Pitch*Dip,Path.Yaw*Dip,Path.Roll*Dip+Rack*5});
            Put({float(Feed.X),float(Feed.Y),float(Feed.Z),float(Feed.Pitch),float(Feed.Yaw),float(Feed.Roll),float(Feed.SocketX),0,float(Feed.SocketZ)});
            Put(Parts.Slide);
            for(int J=0;J<5;++J)Put(J==3?AfterstormFrame::Trigger(float(Contact)):Parts.Body[J]);
        }
    }
    require(bool(Write),"pose stream written");
}
}
int main(int argc,char** argv)
{
    using namespace Study;
    require(argc==2,"one output path is required");
    vault();
    std::set<std::tuple<int,int,int>> Unique;
    std::set<int> Reports;
    int Starts=0;
    for(int I=0;I<Models;++I){
        const auto& Row=Designs[I];
        for(int J=0;J<4;++J){
            const int Clip=Audio(FirstModel+I,J);
            require(Clip==(I<67?2096+4*I:2600+4*(I-67))+J,"no existing audio reassigned");
            require(Reports.insert(Clip).second,"unique report, reload, technique, contact");
        }
        if(I<67)require(FirstIn(I)==560+8*I+std::min(24,I),"legacy ID preserved");
        require(Unique.emplace(int(Row.Pump),int(Row.Flight),int(Row.Gift)).second,"distinct handling");
        for(int J=0;J<Variants(I);++J){
            Current=FirstIn(I)+J;
            curves(Current);
            for(int HzTest:{18,30,60,120,240}){
                Rate=HzTest;input(Current,HzTest);++Starts;
            }
        }
    }
    std::ofstream Write(argv[1],std::ios::binary);
    book(Write);
    std::cout << "PASS " << Count << " checks across " << Starts << " firing trials at 18/30/60/120/240 Hz. "
              << Models*Frames*Channels << " native transforms for Blender.\n";
}
