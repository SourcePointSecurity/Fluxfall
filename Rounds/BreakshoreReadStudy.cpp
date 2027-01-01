#include "BreakshoreReadArt.h"
// Legacy tuning tables return small integer literals as float values.
#pragma warning(push)
#pragma warning(disable:4244)
#include "HuntProfiles.h"
#pragma warning(pop)
#include "BreakshoreFaunaRules.h"
#include "HighcourtRules.h"
#include "HighcourtArt.inl"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace BreakshoreReads;
static long long Checks=0;
#define Require(expr) do {++Checks;assert(expr);}while(0)
struct FPage
{
    FFace Row[MarkQuads];
    int Num=0;
    static double Side(FPip A,FPip B,FPip P)
    {
        return (B.X-A.X)*(P.Z-A.Z)-(B.Z-A.Z)*(P.X-A.X);
    }
    void Add(const FFace& Shape)
    {
        Require(Num<MarkQuads);
        for(int I=0;I<4;++I){
            const auto P=Shape.Point[I];
            Require(Abs(P.X)<.75&&Abs(P.Z)<.55&&std::isfinite(P.X)&&std::isfinite(P.Z));
        }
        Require(Side(Shape.Point[0],Shape.Point[1],Shape.Point[2])>.0001);
        Require(Side(Shape.Point[0],Shape.Point[2],Shape.Point[3])>.0001);
        Require(Shape.Color.Emission>=0&&Shape.Color.Emission<=255);
        Row[Num++]=Shape;
    }
    bool Ink(FPip Point)const
    {
        for(int I=0;I<Num;++I){
            const auto& S=Row[I];
            if(!S.Color.Emission)continue;
            bool Inside=true;
            for(int J=0;J<4;++J)if(Side(S.Point[J],S.Point[(J+1)%4],Point)<0)Inside=false;
            if(Inside)return true;
        }
        return false;
    }
};
static void WriteSignals()
{
    // Export the accessible, motion-off version straight from gameplay.
    // Coordinates are fractions of icon width in thousandths, y down.
    FILE* Data=nullptr;
    Require(fopen_s(&Data,"BreakshoreSignals.json","wb")==0&&Data);
    std::fprintf(Data,"{\"percent\":[");
    FRow R;
    int Last=0;
    for(int P=0;P<100;++P){
        R.Progress=P*.01;
        if(Last==R.Segments())continue;
        std::fprintf(Data,"%s%d",Last?",":"",P);
        Last=R.Segments();
    }
    Require(Last==3);
    std::fprintf(Data,"],\"models\":[\n");
    for(int K=0;K<Shapes;++K){
        R.Sign=ESign(K);
        std::fprintf(Data,"%s[",K?",\n":"");
        for(int Phase=0;Phase<3;++Phase){
            FPage P;
            R.Progress=.1+.378*Phase;
            TDrawing<FPage>{P}.Insignia(R,true,134);
            std::fprintf(Data,"%s[",Phase?",\n":"");
            for(int I=0;I<P.Num;++I){
                const auto& Plane=P.Row[I];
                std::fprintf(Data,"%s[\"#%06x\",%d",I?",":"",Plane.Color.RGB,Plane.Depth);
                for(auto Q:Plane.Point)
                    std::fprintf(Data,",%d,%d",int(std::round(Q.X*1000)),int(std::round(-Q.Z*1000)));
                std::fprintf(Data,"]");
            }
            std::fprintf(Data,"]");
        }
        std::fprintf(Data,"]");
    }
    std::fprintf(Data,"]}\n");
    Require(std::fclose(Data)==0);
}
int main()
{
    constexpr int Rates[]={12,17,20,24,30,40,48,60,72,90,120,144,165,200,240};
    for(int Kind=11;Kind<=14;++Kind)for(int Beat=0;Beat<2;++Beat){
        const auto V=BreakshoreFauna::Pattern(Kind,Beat);
        for(int Mask=0;Mask<(1<<V.Num);++Mask){
            ESign Want=ESign::None;
            if(Mask){
                Want=ESign::Dart;
                if(Kind==11&&Beat&&Mask==4)Want=ESign::Blast;
                if(Kind==12)Want=ESign::Blast;
                if(Kind==13)Want=Beat?ESign::Blast:ESign::Rush;
                if(Kind==14&&!Beat&&(Mask&3))Want=ESign::Blast;
            }
            Require(FirstOpen(V,Mask)==Want);
        }
    }
    int MinDelta=9999;
    for(int Size:{19,26,37,43,64}){
        bool Binary[Shapes][4096]{};
        for(int K=0;K<Shapes;++K){
            int Pixels=0;
            for(int Phase=0;Phase<3;++Phase)for(bool Still:{false,true}){
                FPage P;
                FRow H;
                H.Sign=ESign(K);
                H.Progress=.1+.378*Phase;
                Require(H.Segments()==Phase+1);
                TDrawing<FPage>{P}.Insignia(H,Still,Still?57:134);
                Require(P.Num<=MarkQuads&&P.Num>=10);
                for(int Y=0;Y<Size;++Y)for(int X=0;X<Size;++X){
                    const FPip Q{(X+.5)/Size-.5,(Y+.5)/Size-.5};
                    if(Abs(Q.X)>.295||Q.Z<-.203||Q.Z>.345)continue;
                    const bool On=P.Ink(Q);
                    if(!Phase&&!Still){Binary[K][Y*Size+X]=On;Pixels+=int(On);}
                    else Require(On==Binary[K][Y*Size+X]);
                }
            }
            Require(Pixels>Size*Size/14);
            for(int Other=0;Other<K;++Other){
                int Delta=0;
                for(int J=0;J<Size*Size;++J)Delta+=int(Binary[K][J]!=Binary[Other][J]);
                Require(Delta>Size*Size/26);
                if(Delta<MinDelta)MinDelta=Delta;
            }
        }
    }
    for(int I=0;I<=100;++I)for(bool Still:{false,true})for(bool Crit:{false,true}){
        FPage P;
        for(double Side:{-1.,1.})TDrawing<FPage>{P}.Splinter(Side,I*.01,Crit,Still,86);
        Require(P.Num<=HitQuads&&P.Num==(Crit?12:8));
        for(int J=0;J<P.Num;J+=2){
            const auto& Edge=P.Row[J];
            const auto& Core=P.Row[J+1];
            Require(Edge.Depth<Core.Depth&&!Edge.Color.Emission&&Core.Color.Emission);
            const auto Width=[](const FFace& Face){
                const auto A=Face.Point[0],B=Face.Point[3];
                return std::hypot(A.X-B.X,A.Z-B.Z);
            };
            Require(Width(Edge)>2.32*Width(Core));
            for(int C=0;C<4;++C)for(int K=0;K<4;++K){
                Require(FPage::Side(Edge.Point[C],Edge.Point[(C+1)%4],Core.Point[K])>=-.000001);
            }
        }
    }
    long long Dense=0;
    int Worst=0;
    for(int Rate:Rates)for(int K=0;K<3;++K)for(double Aspect:{1.25,1.6,16./9.,2.4,3.55}){
        const int Limit=Budget(K==2,K==1);
        for(int Step=0;Step<Rate*2;++Step){
            FSort R;
            const double T=double(Step)/Rate;
            for(int I=0;I<52;++I){
                const double X=.43*std::sin(T+I*3.73),Y=.4*std::sin(2.1*T+I*1.54)/Aspect;
                const double Progress=std::fmod(T+.03*I,1.);
                const double Depth=320.+I*74.;
                R.Push({I,ESign(I%Shapes),X,Y,.017+(I%4)*.011,.0289,Depth,Progress,
                    Priority(1.-Progress,Progress,X,Y,Depth,I==44)});
            }
            Require(R.Seen==52&&R.Used==Shortlist);
            FPlacement Mark[Slots];
            int Count=0;
            for(int I=0;I<R.Used;++I){
                if(I)Require(R.Candidate[I-1].Score>=R.Candidate[I].Score);
                if(Count==Limit)continue;
                for(int Side:{-1,1}){
                    FPlacement P;
                    const bool Weapon=Step%2==0;
                    if(!Place(R,I,Side,Aspect,Mark,Count,P,Weapon))continue;
                    Require(!Weapon||!NearOptic(P.X,P.Y,.5*P.Span));
                    Require(P.Y>=R.Candidate[I].Y&&P.Y-R.Candidate[I].Y<=.076001);
                    Require(std::hypot(P.X,P.Y)>.026+.72*P.Span);
                    Require(Abs(P.X)+.5*P.Span<.47&&Abs(P.Y)+.5*P.Span<.41/Aspect);
                    for(int J=0;J<Count;++J)Require(Maximum(Abs(Mark[J].X-P.X),Abs(Mark[J].Y-P.Y))>P.Span);
                    Mark[Count++]=P;
                    break;
                }
            }
            Require(Count<=Limit);
            if(Count>Worst)Worst=Count;
            ++Dense;
        }
    }
    Require(Worst==Slots);
    {
        // Sailmaker Strand. Four winding actors and the starting rifle.
        FSort R;
        R.Push({2,ESign::Rush,.100,-.026,.041,.0289,680.,.56,1.});
        FPlacement P;
        Require(Place(R,0,1,16./9.,nullptr,0,P)&&P.Y<0);
        Require(Place(R,0,1,16./9.,nullptr,0,P,true)&&P.Y>.037);
        R.Candidate[0].Y=-.116;
        Require(!Place(R,0,1,16./9.,nullptr,0,P,true));
        Require(Place(R,0,-1,16./9.,nullptr,0,P,true));
    }
    long long Hits=0,Joints=0;
    for(int Rate:Rates)for(bool Critical:{false,true}){
        FImpact Kick;
        Kick.Catch(0,0,100,Critical);
        Require(Kick.Amount(.067)==0.);
        Kick.Catch(0,3,100,Critical);
        Require(Kick.Amount(.068)>.74&&Kick.Amount(.294)==0.);
        for(int Step=1;Step<Rate*4;++Step){
            const float Time=float(Step)/Rate;
            if(Step%5!=1)Kick.Catch(Time,1.f+(Step%17),160,Critical);
            const double Feedback=Kick.Amount(Time);
            Require(Feedback>=0.&&Feedback<=1.);
            ++Hits;
        }
        Require(Kick.Amount(4.31)==0.);
    }
    namespace Motion=HighcourtArt::Motion;
    for(int I=0;I<Highcourt::Count;++I){
        const auto& Card=Motion::Cards[Highcourt::Base(I)];
        Require(Card.Chassis==Highcourt::Cards[I].Host);
        int Moves=0;
        for(int K=0;K<Card.Count;++K){
            const auto& Link=Card.Link[K];
            for(int J=0;J<=24;++J)for(int L=0;L<5;++L){
                float Cover[4]={};
                if(L<4)Cover[L]=1.f;
                const float Signal[]={.37f,.83f,.63f,.14f,.07f};
                auto Key=Motion::Sample(Link,3.,12.,Signal,Cover);
                const auto Before=Key;
                Compress(Link,Key,Cover,J/24.,Signal[0],Signal[2]);
                const double D=std::hypot(Key.X-Before.X,Key.Y-Before.Y,Key.Z-Before.Z);
                Require(D<=6.1&&Abs(Key.Pitch-Before.Pitch)<6.41&&Abs(Key.Roll-Before.Roll)<4.61);
                Require(Key.Yaw==Before.Yaw);
                if(!J||Link.Parent>=0||(L<4&&(Link.Mask&(1<<L))))Require(D==0.);
                if(D>.15)++Moves;
                ++Joints;
            }
        }
        Require(Moves>0);
    }
    WriteSignals();
    std::printf("ReadStudy PASS signs=%d minimumMonoDelta=%d densityFrames=%lld simultaneous=52 shown=%d "
        "rates=15 contacts=%lld forms=%d samples=%lld triangles=%d checks=%lld\n",
        Shapes,MinDelta,Dense,Worst,Hits,Highcourt::Count,Joints,Capacity*2,Checks);
}
