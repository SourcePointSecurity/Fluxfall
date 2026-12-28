#pragma once
namespace Lodestar
{
inline constexpr int Sundog=39,Chasm=40,Bellvine=41,Krait=42;
inline constexpr bool Handles(int Model){return Model>=Sundog&&Model<=Krait;}
inline constexpr bool Auto(int Model){return Model==Sundog||Model==Bellvine||Model==Krait;}
inline constexpr float Zoom(int Model){return Model==Sundog?22.f:Model==Chasm?17.f:Model==Bellvine?20.f:24.f;}
inline constexpr float Pair=.28f,Open=.50f,Close=.68f,Window=.45f,Lead=.15f,Fuse=.58f;
inline constexpr double Range=12000.,Speed=5210.,BloomRadius=325.,HealReach=1860.;
inline constexpr int MaxVisuals=16;
inline constexpr float Epsilon=.00001f;
inline constexpr bool Timing(float Seconds){return Seconds>=Open-Epsilon&&Seconds<=Close+Epsilon;}
inline constexpr int Shells(float Seconds,int Available){return Available<=0?0:Available>=2&&Seconds+Epsilon>=Pair?2:1;}
inline constexpr float Cryo(int Count,bool Perfect){return Count==2?(Perfect?2.4f:2.16f):1.f;}
inline constexpr float Healing(bool Hit,bool Visible,double Distance)
{
    return !Hit||!Visible||Distance>HealReach?0.f:Distance<=695.?.068f:.034f;
}
inline constexpr bool Stasis(bool Boss,bool Test,bool Fresh){return !Boss&&!Test&&Fresh;}
inline constexpr float Fade(float X,float Dt){return X>Dt?X-Dt:0.f;}

// Input and scoring use simulation time. Held analog pressure crossing the
// engagement threshold is a single edge until a lower threshold is released.
struct FAction
{
    int Chain=0,Heat=0,Side=0;
    float Wind=0,Beat=0,Pulse=0,Cooled=0,Hold=0,Link=0,Expiry=0;
    bool Armed=false,Charging=false,Pressed=false,Locked=false,Edge=false;
    bool Lifted=false,Bonus=false,Pending=false,Committed=false;
    bool Down()const{return Pressed&&!Locked;}
    bool Perfect()const{return Charging&&Timing(Hold);}
    bool WindowOpen()const{return Armed&&Lifted&&Expiry>0&&Expiry<=Window-Lead+Epsilon;}
    void Stop(bool Guard=true)
    {
        if(Guard&&Pressed)Locked=true;
        Edge=Pending=Charging=Committed=Bonus=Lifted=Armed=false;
        Hold=Link=Expiry=Wind=Beat=0;
        Heat=Chain=0;
    }
    void Sample(float Value,bool Blocked)
    {
        const bool New=Value>(Pressed?.132f:.22f);
        Edge=New&&!Pressed;
        Pressed=New;
        if(!New){Locked=false;if(Armed)Lifted=true;}
        if(Blocked)Stop();
    }
    void Advance(float Dt)
    {
        Pulse=Fade(Pulse,Dt*7.f);
        Cooled=Fade(Cooled,Dt*3.3f);
        Expiry=Fade(Expiry,Dt);
        Link=Fade(Link,Dt);
        if(Expiry<=0)Armed=Lifted=false;
        if(Link<=0)Heat=Chain=0;
        Beat=Expiry/Window;
    }
    bool RequestShot(int Model,int Ammo,float Recovery,float Dt)
    {
        Advance(Dt);
        if(!Handles(Model)||Ammo<=0||Locked){Stop();return false;}
        if(Auto(Model))
        {
            if(Edge&&Model==Krait&&Armed)
            {
                Bonus=WindowOpen();
                Expiry=Beat=0;Armed=Lifted=false;
            }
            if(!Pressed)Bonus=false;
            return Pressed&&Recovery<=0;
        }
        if(Edge&&Recovery<=.125f)Pending=true;
        if(Recovery>0)return false;
        if(Charging)Hold=Hold+Dt>2.f?2.f:Hold+Dt;
        else if(Pending||Pressed)Charging=true;
        Pending=false;
        Wind=Hold>=Close?1.f:Hold/Close;
        Committed=Charging&&!Pressed;
        return Committed;
    }
    bool Consume(int Model,int Count)
    {
        const bool Arc=Bonus;
        Bonus=Charging=Pending=Committed=false;
        Wind=Hold=0;Pulse=1;
        if(Model==Chasm)Side=Count==2?0:Side<0?1:-1;
        if(Model==Krait)
        {
            Heat=Heat%6+1;
            Expiry=Beat=0;Armed=Lifted=false;
        }
        return Arc;
    }
    bool Contact(int Model,bool Hit,bool Same)
    {
        if(!Hit){Chain=0;return false;}
        if(Model==Sundog)
        {
            Chain=Chain%4+1;
            Link=.94f;
            return Chain==4;
        }
        if(Model==Krait)
        {
            Chain=Same?Chain%6+1:1;
            Link=.76f;
            if(Chain==6)
            {
                Armed=true;Lifted=false;Expiry=Window;Beat=1;
                return true;
            }
        }
        return false;
    }
};
}
