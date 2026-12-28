#pragma once
// Pure progression rules. Engine serialization lives in the staged adapter.
namespace Tempest
{
    constexpr int TierCount=5, TraitCount=8, UnlockCost=12, DuplicateLimit=6, SparkLimit=999999;
    constexpr int Bound(int V,int Low,int High) {return V<Low?Low:V>High?High:V;}

    struct FRule
    {
        float DistrictHP,WardenHP,MobHP,Incoming;
        int Bounty,Level;
    };
    inline constexpr FRule Ladder[]={
        { 1.00f,1.00f,1.00f,1.00f, 0,  1},
        { 2.00f,1.18f,1.05f,1.06f, 3, 30},
        { 3.50f,1.50f,1.12f,1.12f, 5, 60},
        { 5.25f,2.00f,1.21f,1.19f, 7,100},
        { 7.25f,2.65f,1.33f,1.27f, 9,180},
        {10.00f,3.50f,1.48f,1.35f,11,300}
    };
    constexpr bool ValidTier(int T) {return T>=0 && T<=TierCount;}
    constexpr FRule Rules(int T) {return Ladder[ValidTier(T)?T:0];}
    constexpr int Highest(int Level)
    {
        int T=0;
        while(T<TierCount && Level>=Rules(T+1).Level) ++T;
        return T;
    }

    // Persist every field. A reload of the same wave cannot raise the active
    // tier, refresh its duplicate allowance or recover a forfeited bounty.
    struct FDraft
    {
        int SelectedTier=0, Tier=0, ActiveWave=0, PaidWave=0;
        int Sparks=0, DuplicateSparks=0, LastRoll=0;
        bool Suspended=false;
    };
    struct FAlternate {int Learned=0, Active=-1;};
    struct FGear
    {
        bool Owned=false;
        int Quality=0, Primary=0, Secondary=0, Value=0;
    };
    struct FContext {int Level=1, Wave=1; bool Practice=false;};

    // All eight original affixes can roll together in distinct pairs. Crit,
    // boss and execute can all be true simultaneously. Each replacement must
    // be compatible with the primary and different from the natural secondary.
    constexpr bool ValidTrait(int Id){return Id>=0 && Id<TraitCount;}
    constexpr int Bit(int Id){return ValidTrait(Id)?1<<Id:0;}
    constexpr bool Compatible(int Primary,int Candidate)
    {
        return ValidTrait(Primary) && ValidTrait(Candidate) && Primary!=Candidate;
    }
    constexpr int Options(FGear G)
    {
        if (!G.Owned || G.Quality<2 || G.Quality>11 || G.Value<1 || G.Value>(G.Quality>9?8+2*G.Quality:26) ||
            !Compatible(G.Primary,G.Secondary))return 0;
        int Mask=0;
        for(int I=0;I<TraitCount;++I)
            if(I!=G.Secondary && Compatible(G.Primary,I))Mask|=Bit(I);
        return Mask;
    }
    constexpr int Effective(FGear G,FAlternate A)
    {
        return (A.Learned & Bit(A.Active) & Options(G))?A.Active:G.Secondary;
    }
    inline void Repair(FGear G,FAlternate& A)
    {
        A.Learned=A.Learned<0?0:A.Learned&Options(G);
        if(!(A.Learned&Bit(A.Active)))A.Active=-1;
    }
    inline void Repair(FDraft& D,FContext C,int LootSerial)
    {
        if(C.Practice)return;
        const int W=C.Wave<1?1:C.Wave;
        D.Sparks=Bound(D.Sparks,0,SparkLimit);
        // No historical roll may be claimed on a migration or reload.
        D.LastRoll=LootSerial<0?0:LootSerial;
        D.DuplicateSparks=Bound(D.DuplicateSparks,0,DuplicateLimit);
        D.PaidWave=Bound(D.PaidWave,0,W);
        if(D.ActiveWave<0 || D.ActiveWave>W){D.ActiveWave=W;D.Tier=0;D.Suspended=true;}
        if(!D.ActiveWave){D.Tier=0;D.DuplicateSparks=0;D.Suspended=false;}
        if(!ValidTier(D.Tier) || D.Tier>Highest(C.Level)){D.Tier=0;D.Suspended=true;}
        if(!ValidTier(D.SelectedTier) || D.SelectedTier>Highest(C.Level))D.SelectedTier=0;
    }
    inline int Begin(FDraft& D,FContext C,int LootSerial=0)
    {
        if(C.Practice || C.Wave<1 || C.Wave<D.ActiveWave || C.Wave<=D.PaidWave)return 0;
        if(LootSerial>D.LastRoll)D.LastRoll=LootSerial;
        if(C.Wave>D.ActiveWave)
        {
            D.ActiveWave=C.Wave;
            D.Tier=Bound(D.SelectedTier,0,Highest(C.Level));
            D.DuplicateSparks=0;
            D.Suspended=false;
        }
        return D.Tier;
    }
    inline int Grant(FDraft& D,int Amount)
    {
        const int Before=Bound(D.Sparks,0,SparkLimit);
        D.Sparks=Before+Bound(Amount,0,SparkLimit-Before);
        return D.Sparks-Before;
    }
    // Project the exact credit using a copy. Inventory and pending rewards remain untouched.
    inline int PreviewGrant(FDraft D,int Amount) {return Grant(D,Amount);}
    inline int Duplicate(FDraft& D,FContext C,int RollSerial,bool Unchanged)
    {
        if(C.Practice || C.Wave<1 || C.Wave!=D.ActiveWave || C.Wave<=D.PaidWave ||
           RollSerial<=D.LastRoll || RollSerial<1)return 0;
        D.LastRoll=RollSerial;
        if(!Unchanged || C.Level<Rules(1).Level || D.DuplicateSparks>=DuplicateLimit)return 0;
        const int Added=Grant(D,1);
        D.DuplicateSparks+=Added;
        return Added;
    }
    inline int Clear(FDraft& D,FContext C)
    {
        if(C.Practice || C.Wave<1 || C.Wave!=D.ActiveWave || C.Wave<=D.PaidWave)return 0;
        D.PaidWave=C.Wave;
        return D.Suspended || D.Tier>Highest(C.Level)?0:Grant(D,Rules(D.Tier).Bounty);
    }

    enum class EAction { Schedule, LowerNow, Research, Equip, Restore };
    enum class EReason { Ready, Practice, Inactive, Invalid, Level, AlreadyQueued, LowerOnly,
                         Missing, Rare, Unrolled, Primary, Original, Known, Funds, Unknown, Equipped };
    inline const char* Reason(EReason R)
    {
        switch(R)
        {
            case EReason::Ready:return "Ready";
            case EReason::Practice:return "Campaign only";
            case EReason::Inactive:return "Start a sector first";
            case EReason::Level:return "Raise operator level";
            case EReason::AlreadyQueued:return "Already scheduled";
            case EReason::LowerOnly:return "Only lower tiers apply now";
            case EReason::Missing:return "Find this gun first";
            case EReason::Rare:return "Promote this gun to Rare";
            case EReason::Unrolled:return "Needs two rolled traits";
            case EReason::Primary:return "Conflicts with primary";
            case EReason::Original:return "Use Restore for original";
            case EReason::Known:return "Already learned";
            case EReason::Funds:return "Collect more Sparks";
            case EReason::Unknown:return "Research this trait first";
            case EReason::Equipped:return "Already equipped";
            default:return "Invalid selection";
        }
    }
    inline const char* Trait(int Id)
    {
        static constexpr const char* Names[]={"Damage","Reload time","Fire rate","Capacity",
            "Spread","Headshot damage","vs bosses","vs targets under 40% HP"};
        return ValidTrait(Id)?Names[Id]:"Unknown";
    }
    // Tenths of a percentage point, signed. Matches UFluxSave::AffixText.
    inline int Amount(int TraitId,int Value)
    {
        static constexpr int Scales[]={10,-10,10,17,-20,15,20,20};
        return ValidTrait(TraitId)?Scales[TraitId]*Bound(Value,0,30):0;
    }
    struct FStatus
    {
        EReason Why=EReason::Ready;
        int Cost=0, Shortfall=0, RequiredLevel=0, NextLevel=0, Current=-1, Proposed=-1;
        int CurrentAmount=0, ProposedAmount=0, RequiredQuality=0;
        bool Forfeits=false;
        bool Allowed() const {return Why==EReason::Ready;}
        const char* Message() const {return Reason(Why);}
    };
    inline FStatus Check(const FDraft& D,FContext C,EAction Action,int Choice,FGear G={},FAlternate A={})
    {
        FStatus S;
        if(Action==EAction::Schedule || Action==EAction::LowerNow)
        {
            S.Current=Action==EAction::Schedule?D.SelectedTier:D.Tier;
            S.Proposed=Choice;
            S.RequiredLevel=ValidTier(Choice)?Rules(Choice).Level:0;
            S.NextLevel=ValidTier(Choice) && Choice<TierCount?Rules(Choice+1).Level:0;
            S.Forfeits=Action==EAction::LowerNow && !D.Suspended && Choice<D.Tier && D.Tier>0;
            if(C.Practice)S.Why=EReason::Practice;
            else if(!ValidTier(Choice))S.Why=EReason::Invalid;
            else if(C.Level<S.RequiredLevel)S.Why=EReason::Level;
            else if(Action==EAction::Schedule && Choice==D.SelectedTier)S.Why=EReason::AlreadyQueued;
            else if(Action==EAction::LowerNow)
            {
                if(C.Wave<1 || C.Wave!=D.ActiveWave || C.Wave<=D.PaidWave)S.Why=EReason::Inactive;
                else if(Choice>=D.Tier)S.Why=EReason::LowerOnly;
            }
            return S;
        }
        const bool Buy=Action==EAction::Research, Restore=Action==EAction::Restore;
        S.RequiredQuality=2;
        S.Current=Effective(G,A);
        S.Proposed=Restore?G.Secondary:Choice;
        S.CurrentAmount=Amount(S.Current,G.Value);
        S.ProposedAmount=Amount(S.Proposed,G.Value);
        S.Cost=Buy?UnlockCost:0;
        S.Shortfall=Bound(S.Cost-Bound(D.Sparks,0,SparkLimit),0,S.Cost);
        if(C.Practice)S.Why=EReason::Practice;
        else if(!Buy && !Restore && Action!=EAction::Equip)S.Why=EReason::Invalid;
        else if(!G.Owned)S.Why=EReason::Missing;
        else if(G.Quality<2)S.Why=EReason::Rare;
        else if(!Options(G))S.Why=EReason::Unrolled;
        else if(!ValidTrait(S.Proposed))S.Why=EReason::Invalid;
        else if(Restore)S.Why=S.Current==G.Secondary?EReason::Equipped:EReason::Ready;
        else if(!Compatible(G.Primary,Choice))S.Why=EReason::Primary;
        else if(Choice==G.Secondary)S.Why=EReason::Original;
        else if(Buy && (A.Learned&Bit(Choice)))S.Why=EReason::Known;
        else if(Buy && S.Shortfall)S.Why=EReason::Funds;
        else if(!Buy && !(A.Learned&Bit(Choice)))S.Why=EReason::Unknown;
        else if(!Buy && S.Current==Choice)S.Why=EReason::Equipped;
        return S;
    }
    // A successful Research equips immediately. Switching between learned options
    // or restoring the original costs nothing and never erases an unlocked choice.
    inline FStatus Act(FDraft& D,FContext C,EAction Action,int Choice,FGear G,FAlternate& A)
    {
        const FStatus S=Check(D,C,Action,Choice,G,A);
        if(!S.Allowed())return S;
        switch(Action)
        {
            case EAction::Schedule:D.SelectedTier=Choice;break;
            case EAction::LowerNow:D.Tier=D.SelectedTier=Choice;D.Suspended=true;break;
            case EAction::Research:D.Sparks-=S.Cost;A.Learned|=Bit(Choice);A.Active=Choice;break;
            case EAction::Equip:A.Active=Choice;break;
            case EAction::Restore:A.Active=-1;break;
        }
        return S;
    }
}
