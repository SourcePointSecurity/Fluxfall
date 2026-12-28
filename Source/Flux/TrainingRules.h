#pragma once

namespace ForgeOrder
{
    constexpr bool Training(int Row){ return Row==17 || Row==26; }
    constexpr int Pack(int Row){ return Row==17?200:Row==26?1200:0; }
    constexpr int Cap=2147483647, OrderLimit=1000;
    struct FQuote
    {
        int Gun=-1,Row=-1,Sector=0,Before=0,Wallet=0,Rate=0,Next=0,Limit=0;
        int PacksToMark() const
        {
            if(!Pack(Row) || Next<=Before || Next==Cap)return 0;
            return 1+(Next-Before-1)/Pack(Row);
        }
        int Select(int N) const {return N>Limit?Limit:N<1?1:N;}
        bool Matches(const FQuote& Other) const
        {
            return Gun==Other.Gun && Row==Other.Row && Sector==Other.Sector &&
                   Before==Other.Before && Wallet==Other.Wallet && Rate==Other.Rate &&
                   Next==Other.Next && Limit==Other.Limit;
        }
    };
    template<class Profile>
    FQuote Quote(const Profile& P,int Id,int Row)
    {
        FQuote Q;
        if(!Training(Row)||!P.Owned.Contains(Id)||!P.GunXP.IsValidIndex(Id)||!P.Rolls.IsValidIndex(Id))return Q;
        Q.Gun=Id;Q.Row=Row;Q.Sector=P.Wave;
        Q.Before=P.GunXP[Id];Q.Wallet=P.Alloy;Q.Rate=P.ForgeCost(Id,Row);
        if(Q.Before<0||Q.Wallet<0||Q.Rate<=0)return Q;
        Q.Next=P.GunNextXP(Id);
        if(!P.ForgeLock(Id,Row).IsEmpty())return Q;
        Q.Limit=Q.Wallet/Q.Rate;
        if(Q.Limit>OrderLimit)Q.Limit=OrderLimit;
        const int Room=(Cap-Q.Before)/Pack(Row);
        if(Q.Limit>Room)Q.Limit=Room;
        return Q;
    }

    enum class EAction { Stay, Close, Purchase };
    struct FInput
    {
        bool Cancel=false,Accept=false,Held=false,Next=false,Max=false;
        bool Left=false,Right=false,Up=false,Down=false;
    };
    struct FOrder
    {
        FQuote Price;
        bool Active=false,Review=false,Released=false,Stale=false;
        int Quantity=0;
        void Open(FQuote NewPrice)
        {
            Price=NewPrice;Active=true;Review=Released=Stale=false;
            Quantity=Price.Limit>0 ? 1 : 0;
        }
        EAction Step(const FInput& Input)
        {
            if(!Active)return EAction::Stay;
            if(Input.Cancel){Active=Review=false;return EAction::Close;}
            if(Stale||!Price.Limit)return EAction::Stay;
            const int Keys=int(Input.Next)+int(Input.Max)+int(Input.Left)+int(Input.Right)+int(Input.Up)+int(Input.Down);
            if(Keys)
            {
                Released=false;
                if(Review||Keys!=1||Input.Accept)return EAction::Stay;
                if(Input.Next){
                    const int ToMark=Price.PacksToMark();
                    if(ToMark>0&&ToMark<=Price.Limit)Quantity=ToMark;
                }
                else if(Input.Max)Quantity=Price.Limit;
                else Quantity=Price.Select(Quantity+int(Input.Right)-int(Input.Left)+10*(int(Input.Up)-int(Input.Down)));
                return EAction::Stay;
            }
            if(!Input.Accept)
            {
                if(!Input.Held)Released=true;
                return EAction::Stay;
            }
            if(!Released)return EAction::Stay;
            Released=false;
            if(!Review){Review=true;return EAction::Stay;}
            Active=false;
            return EAction::Purchase;
        }
        template<class Profile>
        bool Buy(Profile& P,int CurrentGun,int CurrentRow)
        {
            if(Active || !Review || Stale)return false;
            Review=false;
            if(Quantity<1 || Quantity>Price.Limit ||
               !Price.Matches(Quote(P,CurrentGun,CurrentRow)))return false;
            // These two Forge rows only debit Alloy and add mastery. Reuse
            // their gates and effects, then checkpoint once outside the loop.
            int Done=0;
            while(Done<Quantity && P.Forge(CurrentGun,CurrentRow))++Done;
            if(Done==Quantity && P.GunXP[CurrentGun]==Price.Before+Pack(Price.Row)*Quantity &&
               P.Alloy==Price.Wallet-Price.Rate*Quantity)return true;
            P.GunXP[CurrentGun]=Price.Before;
            P.Alloy=Price.Wallet;
            return false;
        }
    };
}
