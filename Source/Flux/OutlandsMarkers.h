#pragma once
// Outlands HUD units at 1280 x 720. Keep player sight and objective cues
// clear, even if the same ray covers a caller, a drone and several hits.
namespace Outland::Markers
{
struct FRect
{
    float L,T,R,B;
    constexpr bool Blocks(FRect Q)const
    {
        return L<Q.R+2.f&&R+2.f>Q.L&&T<Q.B+2.f&&B+2.f>Q.T;
    }
};
struct FSeat
{
    float X=0,Y=0;
    bool Shown=false;
};
class FBoard
{
    static constexpr int Capacity=48;
    FRect Drawn[Capacity];
    int Count=0;
    const float Width,Height;

    bool Try(float X,float Y,float Half,float Top,float Bottom)
    {
        FRect Q{X-Half,Y-Top,X+Half,Y+Bottom};
        if(Count>=Capacity||Q.L<7.f||Q.R>Width-7.f||Q.T<14.f||Q.B>Height-136.f)return false;
        for(int I=0;I<Count;++I)if(Drawn[I].Blocks(Q))return false;
        Drawn[Count++]=Q;
        return true;
    }
public:
    FBoard(float W,float H,float AimX,float AimY,bool Notice,bool Race,bool SaveFail)
        :Width(W),Height(H)
    {
        // Cover the true projected aim point, not the centre of the screen.
        Mark({AimX-35.f,AimY-33.f,AimX+35.f,AimY+33.f});
        Mark({25.f,20.f,369.f,SaveFail?221.f:Race?184.f:154.f});
        Mark({W-201.f,20.f,W-27.f,218.f});
        Mark({W*.5f-263.f,22.f,W*.5f+263.f,Notice?142.f:103.f});
        Mark({26.f,H-160.f,348.f,H-120.f});
    }
    void Mark(FRect Q){if(Count<Capacity)Drawn[Count++]=Q;}
    int Size()const{return Count;}
    const FRect& At(int I)const{return Drawn[I];}
    // The preferred anchor is a few pixels above the model. Move health
    // bars upward first. For scarce space allow a small lateral move, then
    // give the important cue a second chance underneath an instrument panel.
    FSeat Label(float X,float Y,float Half,float Top,float Bottom,bool Key)
    {
        if(Count>=Capacity)return {};
        if(Try(X,Y,Half,Top,Bottom))return {X,Y,true};
        for(int I=1;I<=9;++I)
        {
            const float Step=12.f*I;
            if(Try(X,Y-Step,Half,Top,Bottom))return {X,Y-Step,true};
            if(I<=4)
            {
                for(int J=0;J<2;++J)
                {
                    const float Side=Step*(J==0?-1.f:1.f);
                    if(Try(X+Side,Y,Half,Top,Bottom))return {X+Side,Y,true};
                    if(Try(X+Side,Y-Step,Half,Top,Bottom))return {X+Side,Y-Step,true};
                }
            }
        }
        if(Key)
        {
            for(int I=1;I<=13;++I)
            {
                const float Drop=12.f*I;
                if(Try(X,Y+Drop,Half,Top,Bottom))return {X,Y+Drop,true};
                if(Try(X-32.f,Y+Drop,Half,Top,Bottom))return {X-32.f,Y+Drop,true};
                if(Try(X+32.f,Y+Drop,Half,Top,Bottom))return {X+32.f,Y+Drop,true};
            }
        }
        if(Key)
        {
            // A stack of two special contacts can land behind the radar.
            // Seat the second caption beside the first below the map.
            if(Y<=218.f&&X>Width-258.f)
            {
                const float Side=X>Width-132.f?X-101.f:X+101.f;
                if(Try(Side,221.f+Top,Half,Top,Bottom))return {Side,221.f+Top,true};
                if(Try(X,264.f+Top,Half,Top,Bottom))return {X,264.f+Top,true};
            }
            // Near a corner panel, try one more column on either side.
            for(int I=1;I<=11;++I)for(int J=0;J<2;++J)
            {
                const float Slot=X+float(J==0?-59:59);
                const float Lift=16.f*I;
                if(Try(Slot,Y-Lift,Half,Top,Bottom))return {Slot,Y-Lift,true};
                if(Try(Slot,Y+Lift,Half,Top,Bottom))return {Slot,Y+Lift,true};
            }
        }
        return {};
    }
    FSeat Hit(float X,float Y,float Half)
    {
        if(Count>=Capacity)return {};
        for(int I=0;I<7;++I)
        {
            float Rise=Y-15.f*I;
            if(Try(X,Rise,Half,0,22))return {X,Rise,true};
            if(I==0)continue;
            if(Try(X-Half-35.f,Rise,Half,0,22))return {X-Half-35.f,Rise,true};
            if(Try(X+Half+35.f,Rise,Half,0,22))return {X+Half+35.f,Rise,true};
            if(I<=3&&Try(X,Y+15.f*I,Half,0,22))return {X,Y+15.f*I,true};
            if(I>=3)
            {
                const float Wide=Half*1.5f+77.f;
                if(Try(X-Wide,Rise,Half,0,22))return {X-Wide,Rise,true};
                if(Try(X+Wide,Rise,Half,0,22))return {X+Wide,Rise,true};
            }
        }
        return {};
    }
};
}
