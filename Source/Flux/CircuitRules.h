#pragma once

namespace SkyRuns
{
    constexpr int Districts=24,OldCoats=12,Traders=4,Coats=OldCoats+Traders,Routes=2;
    constexpr int Mask=(1<<Districts)-1;
    constexpr bool Valid(int Layout){return Layout>=0&&Layout<Districts;}
    constexpr bool Deck(int Port){return Port==0||Port==1;}
    constexpr int Bit(int Layout){return Valid(Layout)?1<<Layout:0;}
    constexpr int Region(int Layout){return Valid(Layout)?Layout/6:-1;}
    constexpr int Clip(int Map){return Map<0||Map>Mask?0:Map;}
    constexpr int Wins(int Map,int R){
        if(R<0||R>=Traders)return 0;
        int Count=0;
        for(int I=6*R;I<6*R+6;++I)Count+=bool(Clip(Map)&Bit(I));
        return Count;
    }
    constexpr bool Owned(int Map,int Id){return Id>=OldCoats&&Id<Coats&&Wins(Map,Id-OldCoats)>=Routes;}

    // Preserve the earlier studio's linear left/right rollover. Vertical
    // moves stay in the same column. Mixed navigation cancels confirmation.
    constexpr int Browse(int Pick,int DX,int DY,int Scroll)
    {
        if(Pick<0||Pick>=Coats)Pick=0;
        const int Step=DY?4*(DY>0?1:-1):DX?(DX>0?1:-1):(Scroll>0)-(Scroll<0);
        return (Pick+Coats+Step)%Coats;
    }
    struct Receipt
    {
        int Map=0,Wave=0,Token=0;
        static constexpr int Stamp(int Layout,int Bits){return ((Layout+1)<<2)|Bits;}
        constexpr int Layout()const{return Token>0?(Token>>2)-1:-1;}
        constexpr bool Intact()const{return Valid(Layout())&&(Token&3);}
        constexpr int Flags(int Sector,int Plan)const{
            return Sector>0&&Wave==Sector&&Plan==Layout()&&Intact()?Token&3:0;
        }
        constexpr bool Paid(int Sector,int Plan,int Target)const{
            return Deck(Target)&&(Flags(Sector,Plan)&(1<<Target));
        }
        constexpr void Repair(int Sector)
        {
            Map=Clip(Map);
            if(Wave<=0){Wave=Token=0;return;}
            // An invalid active receipt cannot restore a missing reward.
            if(Wave>Sector){Wave=Sector;Token=-1;}
            if(!Intact())Token=-1;
        }
        // 0 invalid or already spent, 1 first pad, 2 repeat circuit,
        // 3 new route, 4 new permanent finish. Never update more than once.
        constexpr int Visit(int Sector,int Plan,int Target,bool Eligible)
        {
            if(!Eligible||Sector<1||Sector<Wave||!Valid(Plan)||!Deck(Target))return 0;
            if(Wave==Sector&&(!Intact()||Layout()!=Plan||Paid(Sector,Plan,Target)))return 0;
            const int Bits=Flags(Sector,Plan)|(1<<Target);
            Wave=Sector;Token=Stamp(Plan,Bits);
            if(Bits!=3)return 1;
            if(Map&Bit(Plan))return 2;
            Map|=Bit(Plan);
            return Wins(Map,Region(Plan))==Routes?4:3;
        }
    };
    constexpr float Give(float Now,float Limit,float Amount)
    {
        if(!(Now>=0.f&&Limit>Now&&Amount>0.f))return 0;
        return Limit-Now>Amount?Amount:Limit-Now;
    }
    inline float Benefit(int R,float& Dash,float& Shield,float HP,float& Mana,float MaxMana,float* Timers,int Schools=4)
    {
        float Delta=0;
        switch(R){
        case 0:
            Delta=Give(0,Dash,1.2f);Dash-=Delta;break;
        case 1:
            Delta=Give(Shield,.15f*HP,.06f*HP);Shield+=Delta;break;
        case 2:
            Delta=Give(Mana,MaxMana,10.f);Mana+=Delta;break;
        case 3:
            if(Timers&&Schools>0){
                int Index=0;
                for(int I=1;I<Schools;++I)if(Timers[I]>Timers[Index])Index=I;
                Delta=Give(0,Timers[Index],1.5f);Timers[Index]-=Delta;
            }
            break;
        }
        return Delta;
    }
}
