#include "SignatureCuts.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

int main()
{
    namespace Scene=FluxSignatureCuts;
    namespace C=FluxClasses;
    bool Have[C::Count]={};
    for(int I:Scene::Selection){assert(C::Valid(I)&&!Have[I]);Have[I]=true;}
    assert(Scene::Count==20&&!Have[C::Engineer]&&!Have[C::Beastmaster]&&!Have[C::Pyromancer]);
    int Samples=0,Strikes=0,Triggers=0,Schools=0;
    // The original 23 cinematics ship as recorded strips. New previews are rendered live.
    for(int I=0;I<C::Original;++I){
        const auto Plan=Scene::Block(I);
        const float Dist=std::hypot(600.f-Plan.Front,Plan.Side);
        if(Plan.Edge>=0)assert(Dist>=130.f&&Dist<=185.f);
        else assert(Dist>=320&&Dist<=745);
        assert(Plan.Next<0||Plan.Spell>=0);
        Schools+=int(Plan.Spell>=0)+int(Plan.Next>=0);
        for(int Hz:{30,36,60,90,120})for(float Extra:{1.f,1.04f,1.11f,1.20f,1.24f}){
            const float Life=C::Roster[I].Duration*Extra;
            int Frames=0;
            float Prev=-1.f;
            int Guns=0,Edges=0;
            for(int J=0;J<Hz*13;++J){
                ++Samples;
                const float T=J/float(Hz)-.08f;
                const auto Q=Scene::Cue(I,T,Life);
                assert(Q.Target>=0&&Q.Target<3&&Q.Height>=50.f&&Q.Height<=155.f);
                assert(std::abs(Q.Side)<.5f&&Q.Lower>=0&&Q.Lower<=1);
                assert(!(Q.Thrust&&Q.Trigger));
                assert(Q.Thrust==false||Plan.Edge>=0);
                const float Stamp=Scene::Stamp(I,T,Life);
                assert(Stamp>=Prev-.0001f&&Stamp-Prev<=1.f);
                Prev=Stamp;
                if(Scene::Hold(I,T,Life))assert(!Q.Trigger&&!Q.Thrust&&std::abs(Q.Side)<=.001f);
                if(Frames<84&&Stamp*18.f>=Frames)++Frames;
                Edges+=int(Q.Thrust);Guns+=int(Q.Trigger);
                if(T>=12.8f)assert(!Q.Trigger&&!Q.Thrust);
            }
            assert(Frames==84);
            if(!Scene::Partner(I))assert(Guns>=8);
            if(Plan.Edge>=0)assert(Edges>=12);
            Strikes+=Edges;Triggers+=Guns;
        }
    }
    std::printf("Signature cuts %d samples, %d trigger and %d melee frames, %d spell slots, all strips 84 frames.\n",Samples,Triggers,Strikes,Schools);
}

