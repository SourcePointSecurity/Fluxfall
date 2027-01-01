// Offline movement tutor. Export the native telegraph strokes, including
// handedness, and checksum sampled contact tests against the *game* rules.
#include "HighcourtRules.h"
#include "BreakshoreCounter.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
namespace H=Highcourt;
int main(int argc,char** argv){
    if(argc!=2||!H::Check())return 1;
    std::ofstream O(argv[1],std::ios::binary);
    if(!O)return 2;
    O<<std::setprecision(14);
    int Lanes=0;
    O<<"{\n\"forms\":[";
    for(int Id=0;Id<H::Count;Id++){
        const auto& Card=H::Cards[Id];
        if(Id)O<<',';
        O<<"\n{\"id\":"<<Id<<",\"host\":"<<Card.Host<<",\"name\":\""<<Card.Name<<"\",\"kind\":"<<int(Card.Kind)
          <<",\"answer\":"<<int(Card.Answer)<<",\"clear\":"<<H::Allowance(Id)<<",\"medal\":"<<H::Trophy(Id,true)-H::Allowance(Id)
          <<",\"moves\":["<<int(Card.Song[0])<<','<<int(Card.Song[1])<<','<<int(Card.Song[2])<<"],\"phase\":[";
        for(int P=0;P<3;P++){
            if(P)O<<',';
            O<<"{\"tell\":"<<H::Tell(Id,P)<<",\"opening\":"<<H::Vulnerable(Id,P)<<",\"damage\":"<<H::Wound(Id,P)
              <<",\"delay\":"<<H::Delay(Id,P)<<",\"cost\":"<<H::Cost(Id,P)<<",\"turns\":[";
            H::FClock F;
            F.Start(Id);
            for(int I=0;I<6;++I){
                F.Left=0;
                const auto Prime=F.Advance(.016f,P,true,false,false,false,false,0.);
                if(Prime!=H::ESignal::Prime||!F.Live()||F.Call!=Card.Song[H::Index(Id,P,I)])return 3;
                const int Hand=(Id+F.Turns)%2?-1:1;
                const int Index=int(F.Call)*6+P*2+int(Hand>0);
                if(I)O<<',';
                O<<Index;
                F.Left=0;
                const auto Step=F.Advance(.016f,P,true,false,false,false,false,0.);
                if(Step!=H::ESignal::Evade||F.Slips!=I+1||F.Medal()!=(I>=1))return 4;
                F.Left=0;
                if(F.Advance(.016f,P,false,false,false,false,false,0.)!=H::ESignal::Reset)return 5;
            }
            O<<']';
            if(H::Rival(Id)){
                O<<",\"motion\":[";
                for(int I=0;I<6;++I){
                    const int Hand=(Id+I+1)%2?-1:1;
                    const auto Call=Card.Song[H::Index(Id,P,I)];
                    const auto Mark=H::Draw(Call,P,Hand);
                    const auto Goal=Breakshore::Demonstrate(Id,P,I+1,Card.Answer==H::EBreak::Return?.47:.62,Mark);
                    if(I)O<<',';
                    O<<"{\"target\":["<<Goal.X<<','<<Goal.Y<<"],\"keys\":[";
                    for(double T:{0.,.125,.25,.5,.6,1.}){
                        const auto Transform=H::Sweep(Id,P,I+1,T);
                        if(T>0.)O<<',';
                        O<<'['<<Transform.Yaw<<','<<Transform.Scale<<']';
                    }
                    const auto Final=H::Sweep(Id,P,I+1,1.).Move(Mark);
                    int Covered=0;
                    for(int X=-1152;X<=1152;X+=48)for(int Y=-1152;Y<=1152;Y+=48)
                        if(Final.In(X,Y))++Covered;
                    O<<"],\"covered\":"<<Covered<<"}";
                    ++Lanes;
                }
                O<<']';
            }
            O<<'}';
        }
        O<<"]}";
    }
    O<<"\n],\"shapes\":[";
    int Samples=0,Hits=0,Shapes=0;
    for(int J=0;J<H::StrikeCount;++J)for(int P=0;P<3;++P)for(int Hand:{-1,1}){
        const auto Form=H::Draw(H::EStrike(J),P,Hand);
        if(Shapes++)O<<',';
        O<<"\n{\"strokes\":[";
        for(int K=0;K<Form.Size;K++){
            const auto& Q=Form.Stroke[K];
            if(K)O<<',';
            O<<'['<<Q.A<<','<<Q.B<<','<<Q.C<<','<<Q.D<<','<<Q.R<<']';
        }
        int Landed=0;
        for(int X=-1152;X<=1152;X+=24)for(int Y=-1152;Y<=1152;Y+=24){
            const bool B=Form.In(X,Y);++Samples;
            if(B){++Hits;++Landed;}
        }
        if(!Landed||!Form.In(0.,0.))return 6;
        O<<"],\"landed\":"<<Landed<<"}";
    }
    // Preserve the existing forms and shapes. Export the HUD thresholds
    // separately so the coach, hints and browser hit tests use the same units.
    O<<"\n],\"reply\":{\"away\":"<<H::Reply::Away<<",\"side\":"<<H::Reply::Side
     <<",\"forward\":"<<H::Reply::Forward<<",\"back\":"<<H::Reply::Back
     <<",\"beyond\":"<<H::Reply::Beyond<<",\"turn\":"<<H::Reply::Turn<<",\"home\":"<<H::Reply::Home
     <<std::setprecision(7)<<",\"late\":"<<H::Reply::Late<<",\"hold\":"<<H::Reply::Hold<<"}}\n";
    O.close();
    if(!O||Shapes!=114||Samples!=1072626||Lanes!=324)return 7;
    std::cout<<"PASS 54 warden expressions, 162 stages, 972 casts, "<<Shapes<<" shapes, "<<Samples
        <<" contacts tested, "<<Hits<<" hazardous, "<<Lanes<<" moving paths\n";
    return 0;
}
