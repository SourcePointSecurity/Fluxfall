#pragma once
#include "TandemLedger.h"
#include "SummitDuel.h"

namespace TandemRun
{
    constexpr float Unit(float V){return V<0?0:V>1?1:V;}
    constexpr float Ease(float X){return X*X*(3-2*X);}
    constexpr float Flight=2.85f;
    constexpr float AimDot=.935f;
    constexpr float Duration(int Z,int Risk)
    {
        return (Z==0?24.f:Z==1?32.f:28.f)-2.f*Risk;
    }
    constexpr int Count(int M){return (M&1)+((M>>1)&1)+((M>>2)&1);}
    enum class ETask { Transit, Stand, Chime, Take, Deliver, Watch, Follow, Strike, Done };
    enum class EEvent { Quiet, Ready, Pickup, Answer, Joined, Gold, Move };

    struct FAct
    {
        int On=-1,Focus=-1;
        bool Aiming=false;
    };

    struct FRelay
    {
        int Z=-1,Risk=0,Links=0,Gold=0,Phase=-1,Offset=0,Stride=1,First=0;
        bool Charged=false,Blocked=false;
        static constexpr float ChimePeriod=2.4f;
        float Age=0,Hold=0,Clock=0,Bonus=0,ChimeTime=0;
        void Begin(int Venue,int Threat,int Seed,int Number)
        {
            *this=FRelay{};
            if(!Valid(Venue)||!Valid(Threat)||Number<0)return;
            const unsigned R=Driftbound::Mix(unsigned(Seed)^(unsigned(Venue+1)*0xade71e55u)^unsigned(Number)*0x4851082du);
            Z=Venue;Risk=Threat;Offset=int(R%3u);Stride=1+int((R>>3)&1u);First=int((R>>5)&1u);
        }
        bool Active()const{return Valid(Z);}
        bool Won()const{return Links==3;}
        int Site(int Step)const{return Valid(Step)?(Step*Stride+Offset)%3:-1;}
        int Partner(int Role,int Step)const{return Valid(Step)&&Role>=0&&Role<2?Site((Step+1+Role)%3):-1;}
        int Assigned()const{return Phase<0?0:Phase;}
        int Lead()const{return First^(Assigned()&1)^int(Charged);}
        int Goal()const{return Site(Assigned());}
        int Target()const{return Z==1&&!Charged?Partner(1,Assigned()):Goal();}
        int Mask()const{
            int Bits=0;
            for(int I=0;I<Links&&I<3;++I)Bits|=1<<Site(I);
            return Bits;
        }
        float Remaining()const{return Duration(Z,Risk)-Clock;}
        float FlightRatio()const{return Phase<0?0.f:Ease(Unit(Age/Flight));}
        float Pulse()const{
            const float OffsetSec=ChimeTime+float(Assigned())*.4f;
            return (OffsetSec>=ChimePeriod?OffsetSec-ChimePeriod:OffsetSec)/ChimePeriod;
        }
        bool Ring()const{return Pulse()>=.62f&&Pulse()<=.96f;}
        ETask Task()const{
            if(Won())return ETask::Done;
            if(Phase<0||Age<Flight)return ETask::Transit;
            if(Links>Phase)return ETask::Strike;
            if(Z==1)return Charged?ETask::Deliver:ETask::Take;
            if(Z==0)return Hold>=.64f?ETask::Chime:ETask::Stand;
            return Charged?ETask::Follow:ETask::Watch;
        }
        // Combat already stops large hits at phase boundaries. Never heal
        // a low target. A shield holds just above the next boundary until
        // the players link up, with or without the optional timer.
        float Allow(float HP,float Max,float Amount)
        {
            if(!Active()||Won()||Amount<=0||Max<=0||HP<=0)return Amount;
            const float Gate=(Links==0?.685f:Links==1?.335f:.005f)*Max;
            const float Available=HP>Gate?HP-Gate:0.f;
            if(Amount>=Available){Blocked=true;return Available;}
            return Amount;
        }
        EEvent Step(int Band,const FAct& A,float Dt)
        {
            if(!Active()||!Valid(Band)||!(Dt>0&&Dt<=.25f))return EEvent::Quiet;
            Bonus=Bonus<=Dt?0.f:Bonus-Dt;
            if(Won())return EEvent::Quiet;
            // No trigger can unlock an out-of-order link. Each new phrase
            // has to be reached by taking an actual boss past its threshold.
            if(Band>Phase&&Band==Links){
                Phase=Band;Age=Hold=Clock=ChimeTime=0;Charged=false;
                return EEvent::Move;
            }
            if(Phase<0||Band!=Phase||Links>Phase)return EEvent::Quiet;
            const float Was=Age;
            if(Age<Flight){
                Age+=Dt;
                if(Age<Flight)return EEvent::Quiet;
                // Keep the arrival tick as explicit feedback. No invisible
                // progress while a companion is still travelling.
                if(Was<Flight)return EEvent::Ready;
            }
            // The elapsed display may saturate. The station must still ring.
            if(Clock<3600.f)Clock+=Dt;
            ChimeTime+=Dt;
            if(ChimeTime>=ChimePeriod)ChimeTime-=ChimePeriod;
            const bool Aligned=A.On==Target()&&(Z!=2||A.Focus==Lead());
            if(Aligned)Hold=Hold>1.2f?Hold:Hold+Dt;
            else Hold=Hold>Dt*3.f?Hold-Dt*3.f:0.f;
            if(!Aligned)return EEvent::Quiet;
            if(Z==0&&!(Hold>=.64f&&A.Aiming&&Ring()))return EEvent::Quiet;
            if(Z==1&&Hold<(Charged?.32f:.48f))return EEvent::Quiet;
            if(Z==2&&Hold<.41f)return EEvent::Quiet;
            if(Z&& !Charged){
                Charged=true;Hold=0;
                return Z==1?EEvent::Pickup:EEvent::Answer;
            }
            ++Links;Blocked=false;Bonus=5.f;
            if(Remaining()>=0){++Gold;return EEvent::Gold;}
            return EEvent::Joined;
        }
        float Fraction()const{
            if(Won())return 1.f;
            float V=Phase<0||Age<Flight||Links>Phase?0.f:
                Z==0?.9f*Unit(Hold/.64f):(.5f*int(Charged)+.5f*Unit(Hold/(Z==2?.41f:Charged?.32f:.48f)));
            return (Links+V)/3.f;
        }
    };
}
