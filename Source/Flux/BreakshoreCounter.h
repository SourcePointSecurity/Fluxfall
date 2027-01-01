#pragma once

#include "HighcourtRules.h"

// Counter demonstrations use the same attack clock, mirroring and final
// geometry as the playable encounter. Coordinates are in the original
// attack frame, with negative X toward the boss.
namespace Breakshore
{
struct FMove
{
    double X=0.,Y=0.;
    bool Shoot=false;
};
inline FMove Demonstrate(int Id,int Pass,int Turn,double Progress,const Highcourt::FStencil& Map)
{
    if(!Highcourt::Rival(Id)||!(Progress>=0.&&Progress<=1.))return {};
    const double U=Progress<.08?0.:Progress>.62?1.:(Progress-.08)/.54;
    const double T=U*U*(3.-2.*U);
    const int Side=(Turn+Id)%2?1:-1;
    switch(Highcourt::School(Id)){
        case 0:return {0.,Side*386.*T};
        case 1:return {-362.*T,0.};
        case 2:return {0.,0.,(Progress>=.22&&Progress<.33)||(Progress>=.64&&Progress<.75)};
        case 3:return {425.*T,0.};
        case 4:{
            // Pick a safe facing even when the second phase swaps the form's
            // opening pattern. Leave room for a near miss on either side.
            const auto Final=Highcourt::Sweep(Id,Pass,Turn,1.).Move(Map);
            for(int D:{271,337,421,512,602})for(int N=0;N<24;++N){
                const double A=Side*(N*2.399963229728653+.47);
                const double X=D*std::cos(A),Y=D*std::sin(A);
                if(!Final.In(X,Y)&&!Final.In(X+42,Y)&&!Final.In(X-42,Y)&&
                   !Final.In(X,Y-42)&&!Final.In(X,Y+42))return {X*T,Y*T};
            }
            return {670.*T,0.};
        }
        default:{
            const double Whip=Progress<.08||Progress>.86?0.:(Progress-.08)/.78;
            return {0.,Side*321.*std::sin(Whip*3.141592653589793)};
        }
    }
}
}
