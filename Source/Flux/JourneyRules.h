#pragma once

// The original A/B pairs remain the first profile of each mode.
namespace FluxJourney
{
constexpr int Campaign=0,Expedition=1,Swarm=2,Lifeline=3,Outlands=4,Count=5;
constexpr bool Valid(int N){return N>=0&&N<Count;}
constexpr int ProfilesPerMode=10;
constexpr bool ValidProfile(int Slot){return Slot>=0&&Slot<ProfilesPerMode;}
constexpr int Move(int N,int Direction)
{
    return (N+(Direction>0?1:Direction<0?-1:0)+Count)%Count;
}
constexpr bool CanChange(bool Same,bool ActiveFailed,bool SourceLocked,bool TargetLocked)
{
    // Allow a read-only source to be set aside. A pending write on a
    // writable profile gets a chance to finish before we change the world.
    return Same||(!TargetLocked&&(!ActiveFailed||SourceLocked));
}
struct FPicker
{
    bool Open=false;
    int Selected=0;
    float Age=0,Notice=0;
    void Begin(int Id){Open=true;Selected=Valid(Id)?Id:0;Age=Notice=0;}
    void Step(float Dt){Age+=Dt;Notice=Notice>Dt?Notice-Dt:0;}
    bool Shift(bool Earlier,bool Later)
    {
        if(!Open||Earlier==Later)return false;
        Selected=Move(Selected,Later?1:-1);
        Notice=0;
        return true;
    }
};
}
