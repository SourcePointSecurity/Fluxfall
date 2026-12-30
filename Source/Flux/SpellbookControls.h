#pragma once

// All spell screens share the centered 1280 by 720 canvas. Keep hit areas
// with the actions, including modal buttons over the tree.
namespace SpellDesk
{
struct FRect
{
    float X,Y,W,H;
    template<class TPointer> bool Hot(const TPointer& P)const{return P.Over(X,Y,W,H);}
    template<class TPointer> bool Hit(const TPointer& P)const{return P.Hit(X,Y,W,H);}
};
constexpr FRect Cycle{265,35,253,46},Skills{520,35,184,46},Forms{726,35,184,46};
constexpr FRect School(int I){return {55+147.f*I,91,141,79};}
constexpr FRect Perk(int I){return {55+232.f*(I%3),219.f+69.f*(I/3),223,57};}
constexpr FRect Catalyst{776,360,428,83},Foci{934,541,291,29};
constexpr FRect Bind(int Slot){return {447+392.f*Slot,573,384,83};}
constexpr FRect Learn{298,659,190,32},Refund{506,659,181,32},Reset{696,659,284,32},Armory{1017,659,211,32};
constexpr FRect Confirm{327,377,295,53},Cancel{656,377,295,53};
constexpr FRect Focus(int I){return {56,148+53.f*I,500,48};}
constexpr FRect Sigils{922,88,301,42},Wear{338,640,246,46},Unequip{634,640,246,46};
constexpr FRect Form(int I){return {52,157+127.f*I,326,118};}
constexpr FRect Gift(int I){return {758,157+127.f*I,469,118};}
constexpr FRect Sigil(int I){return {52,131+108.f*I,342,100};}
constexpr FRect Rune(int I){return {934+37.f*I,47,35,44};}
constexpr FRect Select{469,644,221,45},Remove{719,644,240,45},Back{995,644,231,45};

// The only mutations happen in UFluxSave. Predict the number of points
// returned by its top-down validation before asking for confirmation.
constexpr int Count=9;
template<class TProfile> int Snapshot(const TProfile& P,int SchoolId)
{
    int Code=0;
    for(int I=0;I<Count;++I)Code|=(P.SpellRank(SchoolId,I)&3)<<(2*I);
    return Code;
}
constexpr int Rank(int Code,int I){return (Code>>(I*2))&3;}
constexpr int Returned(int Code,int Index,bool All)
{
    if(Index<0||Index>=Count||Code<0)return 0;
    if(!All&&Rank(Code,Index)==0)return 0;
    int Before=0,Kept=0,Budget=0,Next=0;
    for(int I=0;I<Count;++I){
        if(I%3==0)Budget=Kept;
        const int Was=Rank(Code,I);
        Before+=Was;
        if(All)continue;
        if(I>=3&&(!Rank(Next,I-3)||Budget<(I<6?3:7)))continue;
        const int Keep=Was-(I==Index?1:0);
        Kept+=Keep;
        Next|=Keep<<(I*2);
    }
    return Before-Kept;
}

struct FReview
{
    int SchoolId=-1,Node=-1,Code=0,Amount=0;
    bool All=false,Neutral=false;
    constexpr bool Active()const{return SchoolId>=0;}
    constexpr bool Same(int Id,int Selected,int Ranks)const{
        return Active()&&SchoolId==Id&&Node==Selected&&Code==Ranks;
    }
    constexpr bool Ask(int Id,int Index,int Ranks,bool Clear){
        const int Number=Returned(Ranks,Index,Clear);
        if(Id<0||Number<1||(!Clear&&Number==1))return false;
        *this={Id,Index,Ranks,Number,Clear,false};
        return true;
    }
};

struct FFlick
{
    bool Centered=false;
    constexpr int Read(double X,double Y){
        if(X>-.34&&X<.34&&Y>-.34&&Y<.34)Centered=true;
        const double Vertical=Y<0?-Y:Y;
        const double Side=X<0?-X:X;
        if(!Centered||Side<.76||Side<=Vertical)return 0;
        Centered=false;
        return X<0?-1:1;
    }
};
}
