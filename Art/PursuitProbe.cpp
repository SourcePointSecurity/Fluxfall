// Run through PursuitProbe.cmd in an artist copy with the current motion headers.
#include "PursuitMotion.h"
#include "SlipstreamMotion.h"
#include "RailSoles.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <fstream>
#include <algorithm>
#include <cmath>
#define CHECK(V) do{ if(!(V)){std::fprintf(stderr,"FAIL %s line %d\n",#V,__LINE__);std::exit(1);} }while(false)
namespace {
using namespace SightlineMotion;
using namespace PursuitMotion;
int Tests=0;
float Drift=0,Aperture=0,Lens=0;
std::vector<FJoint> Marks,Tread;
float Dip=100,Lift=-100;
int Grades=0;
void Load(int Type,int Tier)
{
    Marks.clear();
    const char* Lod=Tier==0?"near":Tier==1?"mid":"far";
    char Path[256];
    std::snprintf(Path,sizeof(Path),"../Content/Models/pursuit_%s_%s_%s.tri",Type?"razor":"ram",Lod,Tier?"torso":"head");
    std::ifstream Mesh(Path);
    int R,G,B;
    while(Mesh>>R>>G>>B)
    {
        for(int K=0;K<3;++K)
        {
            FJoint J{};
            CHECK(Mesh>>J.X>>J.Y>>J.Z);
            if(R==255)Marks.push_back(J);
        }
    }
    CHECK(!Marks.empty());
    Tread.clear();
    std::snprintf(Path,sizeof(Path),"../Content/Models/pursuit_%s_%s_%s.tri",Type?"razor":"ram",Lod,Tier?"thigh":"shoe");
    std::ifstream Sole(Path);
    while(Sole>>R>>G>>B)
    {
        for(int K=0;K<3;++K)
        {
            FJoint J{};
            CHECK(Sole>>J.X>>J.Y>>J.Z);
            if(J.Z<=(Tier?-79.f:-4.f))
                Tread.push_back(J);
        }
    }
    CHECK(!Tread.empty());
}
float Distance(FJoint A,FJoint B)
{
    const float X=A.X-B.X,Y=A.Y-B.Y,Z=A.Z-B.Z;
    return std::sqrt(X*X+Y*Y+Z*Z);
}
void Pose(const FInput& I,float Dash,float Trail,const StudioMotion::FStride* Feet,float Reaction,int Frame=0)
{
    FJoint J[12]{},Base[12]{},Stock[12]{};
    float Lamp=PursuitMotion::Evaluate(I,Trail,J,Feet,Reaction);
    float Previous=I.Type?SlipstreamMotion::Evaluate(I,Dash,Stock):SightlineMotion::Evaluate(I,Stock,Feet,Reaction);
    SightlineMotion::Evaluate(I,Base,Feet,Reaction);
    int Parts=I.Tier?5:12;
    ++Tests;
    for(int L=0;L<Parts;++L)
    {
        const auto& X=J[L];
        CHECK(std::isfinite(X.X+X.Y+X.Z+X.Pitch+X.Yaw+X.Roll+X.Stretch));
        CHECK(X.Stretch>.6f&&X.Stretch<1.4f);
        if((I.Tier||Brace(I,Trail)==0)&&(L<2||(L>=6&&L<10)))
            CHECK(Distance(Base[L],J[L])==0&&Base[L].Pitch==J[L].Pitch&&Base[L].Roll==J[L].Roll);
        if(L>=2&&L<4)
        {
            auto S=At(J[4],0,(L==2?-1.f:1.f)*(I.Type==4?39.f:36.f),53);
            CHECK(Distance(X,S)<.001f);
            if(!I.Tier)CHECK(Distance(At(X,0,0,-29),J[L+8])<.001f);
        }
    }
    if(!I.Tier&&Brace(I,Trail)>0)
    {
        for(int a=0;a<2;++a)
        {
            CHECK(Distance(At(J[a],0,0,-40*J[a].Stretch),J[6+a])<.003f);
            CHECK(Distance(At(J[6+a],0,0,-42*J[6+a].Stretch),J[8+a])<.003f);
            CHECK(J[8+a].Z>=-75.001f);
        }
    }
    if(Frame==1||Frame==75||Frame==79||Frame==133||Frame==181)
    {
        for(int H=0;H<16;++H)for(float Slope:{.25f,.3f})for(int Edge=-4;Edge<=4;++Edge)
        {
            const float T=H*.3926990817f;
            RailSoles::FGrade Grade{std::cos(T),std::sin(T),Slope,Edge<0?Edge*8.f:-1024.f,Edge>0?Edge*8.f:1024.f};
            FJoint Ramp[12];
            std::copy(J,J+12,Ramp);
            RailSoles::Set(Grade,I.Type,I.Tier,Ramp);
            for(int side=0;side<2;++side)
            {
                const auto& Ankle=Ramp[(I.Tier?0:8)+side];
                float D=500;
                for(const auto& P:Tread)
                {
                    const auto W=At(Ankle,P.X,P.Y,P.Z*Ankle.Stretch);
                    D=std::min(D,85+W.Z-Grade.Height(Grade.Project(W.X,W.Y)));
                }
                // The crest may touch the tread between the two corners.
                for(int edge=0;edge<8;++edge)
                {
                    auto Corner=[&](int ix)
                    {
                        const float Xs[]={-8,19,23,23,19,-8,-12,-12};
                        const float Ys[]={-10.5f,-10.5f,-6.5f,6.5f,10.5f,10.5f,6.5f,-6.5f};
                        return At(Ankle,Xs[ix],Ys[ix],(I.Tier?-85.f:-10.f)*Ankle.Stretch);
                    };
                    const auto V=Corner(edge),W=Corner((edge+1)%8);
                    const float A=Grade.Project(V.X,V.Y),C=Grade.Project(W.X,W.Y);
                    if(Grade.High>std::min(A,C)&&Grade.High<std::max(A,C))
                    {
                        const float Delta=(Grade.High-A)/(C-A);
                        D=std::min(D,85+V.Z+Delta*(W.Z-V.Z)-Grade.Height(Grade.High));
                    }
                }
                if(D>Lift&&D>1.99f)std::fprintf(stderr,"Edge %.4f type %d tier %d frame %d H %d edge %d\n",D,I.Type,I.Tier,Frame,H,Edge);
                Dip=std::min(Dip,D);
                Lift=std::max(Lift,D);
                ++Grades;
            }
        }
    }
    CHECK(Lamp>0&&Lamp<10);
    const auto Eye=I.Tier?At(J[4],17,0,79):At(J[5],17,0,13);
    Drift=std::max(Drift,Distance(Eye,{0,0,79}));
    CHECK(Drift<27.99f);
    for(auto& M:Marks)
    {
        const auto W=At(J[I.Tier?4:5],M.X,M.Y,M.Z);
        Lens=std::max(Lens,Distance(W,{0,0,79}));
    }
    if(Lens>=28.f){std::fprintf(stderr,"Lens %.3f at %d tier %d\n",Lens,I.Type,I.Tier);std::exit(3);}
    const float Angle=I.Tier?J[4].Pitch:J[5].Pitch;
    Aperture=std::max(Aperture,std::abs(Angle));
    if(!I.Tier)
    {
        const int N=I.Alternation<0?10:11;
        const auto& F=J[N];
        auto Tip=At(F,I.Type?5.f:1.f,0,(I.Type?-75.f:-60.f)*F.Stretch);
        if(Frame==79||Frame==133)
            std::fprintf(stderr,"Type %d key %d contact X %.1f Y %.1f Z %.1f\n",I.Type,Frame,Tip.X,Tip.Y,85+Tip.Z);
        if(I.Strike==.34f&&I.Stun<=0&&I.Flash<=0)CHECK(Tip.X>85);
    }
    for(int T=0;T<2&&Frame;++T)
    {
        for(int K=0;K<Parts;++K)
        {
            const auto& X=T?Stock[K]:J[K];
            std::printf("%d %d %d %d %d %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",
                I.Type?1:0,I.Tier,Frame,T,K,X.X,X.Y,X.Z,X.Pitch,X.Yaw,X.Roll,X.Stretch,T?Previous:Lamp);
        }
    }
}
void Gallery(int Type,int Tier)
{
    StudioMotion::FStride Feet;
    float Phase=0,Trail=0;
    for(int F=1;F<=210;++F)
    {
        const float Clock=F/30.f;
        float Speed=F>=12&&F<=56?(Type?420.f:334.f):0;
        float Lateral=(F>=34&&F<=56)?.53f:0.f;
        const float Tell=Type?.55f:.32f;
        const int Release=F<100?79:133;
        float Warning=Clamp(1-(Release-F)/(30*Tell),0,1);
        if(F>=Release)Warning=0;
        float Strike=F>=Release?std::fmax(.34f-(F-Release)/30.f,0.f):0.f;
        const float Dash=F>=133&&F<=139&&Type?.33f-(F-133)/30.f:0.f;
        Trail=Follow(Trail,Dash,1/30.f);
        if(Dash>0)Speed=1950;
        const float Flash=F>=157&&F<=160?.13f-(F-157)/30.f:0;
        const float Stun=F>=178?std::fmax(0.f,.68f-(F-178)/30.f):0;
        Feet.Step(Speed*.85f/30.f,Lateral*Speed/30.f,1/30.f,Warning==0&&!Strike);
        Phase+=Speed*.038f/30.f;
        const float Stride=Clamp(Speed/334,0,1);
        FInput I{Type,Tier,Phase,Stride,Lateral,Clock,Warning,Strike,Flash,Stun,0,F<100?-1.f:1.f};
        Pose(I,Dash,Trail,Feet.Blend>.001f?&Feet:nullptr,-1,F);
    }
}
}
int main()
{
    for(int Type:{0,4})for(int Tier=0;Tier<3;++Tier)
    {
        Load(Type,Tier);Gallery(Type,Tier);
        if(Type==0)
        {
            std::FILE* fp=nullptr;
            CHECK(fopen_s(&fp,"PursuitDown.txt",Tier?"a":"w")==0);
            for(bool C:{false,true})for(float sign:{-1.f,1.f})
            {
                ImpactMotion::FStart Src;Src.Type=Type;Src.Tier=Tier;Src.Side=sign;Src.Compact=C;Src.Pursuit=true;
                FInput In{Type,Tier,1,0,0,0,0,.34f,0,0,0,sign};
                PursuitMotion::Evaluate(In,0,Src.J,nullptr,-1);
                for(int f=0;f<=40;++f)
                {
                    FJoint Down[12]{};
                    ImpactMotion::Pose(Src,f/40.f,Down);
                    for(int i=0;i<(Tier?5:12);++i)
                    {
                        const auto& Q=Down[i];
                        std::fprintf(fp,"%d %d %.0f %d %d %.6f %.6f %.6f %.6f %.6f %.6f %.6f 0\n",
                            Tier,int(C),sign,f,i,Q.X,Q.Y,Q.Z,Q.Pitch,Q.Yaw,Q.Roll,Q.Stretch);
                    }
                }
            }
            std::fclose(fp);
        }
        for(int Rate:{24,30,60,100,144})for(float A:{-1.f,1.f})for(float View:{-13.f,0.f,13.f})
        for(float Shift:{-1.f,0.f,1.f})for(float Delay:{0.f,.20f})
        {
            StudioMotion::FStride Stride;
            float Dt=1.f/Rate,Trail=0;
            const float Duration=Delay?(Type?.75f:.56f):(Type?.55f:.32f);
            for(int K=0;K<=3*Rate;++K)
            {
                float Clock=K*Dt,U=Clock-1-Duration;
                const float W=U<0?Clamp((Clock-1)/Duration,0,1):0;
                const float Contact=U>=0?std::fmax(.34f-U,0.f):0;
                const float Hit=std::fmax(0.f,.13f-std::abs(Clock-.3f));
                const float Stun=Clock>2.5?3-Clock:0;
                const float V=Clock<1?1.f:0.f;
                float Dash=Type==4&&U>=0?std::fmax(0.f,.33f-U):0;
                Trail=Follow(Trail,Dash,Dt);
                Stride.Step(V*210*Dt,V*Shift*209*Dt,Dt,V>0);
                FInput I{Type,Tier,Clock*12,V,V*Shift,Clock,W,Contact,Hit,Stun,View,A};
                Pose(I,Dash,Trail,&Stride,-1);
                I.Stride=.93f;I.Strafe=Shift;
                Pose(I,Dash,Trail,nullptr,Ease(Hit/.13f));
            }
        }
    }
    std::fprintf(stderr,"Measured %d ramp/crest contacts, worst gap [%.4f,%.4f] cm\n",Grades,Dip,Lift);
    CHECK(Dip>=-.25f&&Lift<=2.f);
    std::fprintf(stderr,"PASS %d motions max reference eye %.3f cm versus radius 28, peak aim %.2f, max actual lens %.3f\n",Tests,Drift,Aperture,Lens);
}
