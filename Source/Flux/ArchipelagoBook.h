#pragma once

// A permanent ID is independent of its service socket. Only the interface for
// grips, sights, magazines and moving parts is shared with earlier receivers.
namespace Archipelago
{
constexpr int First=512,Models=6,Variants=8,End=First+Models*Variants;
constexpr int Fulmar=61,Catspaw=62,Polestar=63,Cutwater=64,Helmsman=65,Shearwater=66;
constexpr int ModelCount=Shearwater+1;
constexpr bool Gun(int Id){return Id>=First&&Id<End;}
constexpr int Family(int Id){return Gun(Id)?(Id-First)/Variants:-1;}
constexpr int Variant(int Id){return Gun(Id)?(Id-First)%Variants:-1;}
constexpr int Tune(int Id){return Gun(Id)?Variant(Id)%4:-1;}
constexpr bool Deep(int Id){return Variant(Id)>=4;}
constexpr int ModelFor(int Id){return Gun(Id)?Fulmar+Family(Id):-1;}
constexpr bool Handles(int M){return M>=Fulmar&&M<ModelCount;}
constexpr int Socket(int M)
{
    return M==Fulmar||M==Helmsman?53:M==Catspaw?54:M==Polestar||M==Shearwater?55:M==Cutwater?56:M;
}
constexpr int Audio(int M,int Part){return Handles(M)&&Part>=0&&Part<4?1472+4*(M-Fulmar)+Part:-1;}
constexpr float Zoom(int M){return M==Fulmar?26.f:M==Catspaw?32.f:M==Polestar?49.f:M==Cutwater?21.f:M==Helmsman?24.f:37.f;}
constexpr bool Reserve(int Serial){return Serial>0&&Serial%15==8;}
static_assert(End==560&&ModelCount==67&&Models==ModelCount-Fulmar);
#if defined(TEXT)
inline const TCHAR* Effect(int Id)
{
    static const TCHAR* const Text[]={
        TEXT("Hold for triples. Piercing third shot."),
        TEXT("Hold for triples. Short burst recovery."),
        TEXT("Hold for triples. Heavy third shot."),
        TEXT("Hold for triples. Third shot rewards crits."),
        TEXT("Third shot pierces three and jolts foes."),
        TEXT("Fast triples. Third shot jolts foes."),
        TEXT("Heavy third shot jolts foes."),
        TEXT("Third shot jolts foes. Stronger crits."),
        TEXT("Hit a different foe in 3 s for a surge."),
        TEXT("Switch targets within 5 s for a surge."),
        TEXT("Switch foes in 3 s. Stronger surge."),
        TEXT("Switch in 3 s. Surge crits hit harder."),
        TEXT("Switch in 3 s. Surge staggers longer."),
        TEXT("Switch in 5 s. Surge staggers foes."),
        TEXT("Switch in 3 s. Heavy surge staggers."),
        TEXT("Switch in 3 s. Stagger, stronger crits."),
        TEXT("Rest trigger 0.75 s. Pierce three."),
        TEXT("Rest trigger 0.55 s for a rail shot."),
        TEXT("Rest trigger 0.75 s. Stronger rail."),
        TEXT("Rest 0.75 s. Rail crits hit harder."),
        TEXT("Rest 0.75 s. Freeze through three."),
        TEXT("Rest 0.55 s. Rail freezes foes."),
        TEXT("Rest 0.75 s. Heavy rail freezes foes."),
        TEXT("Rest 0.75 s. Freeze and boost crits."),
        TEXT("Alternate hip fan and aimed slug in 3 s."),
        TEXT("Link hip fan and aimed slug within 5 s."),
        TEXT("Alternate fan and slug. Stronger link."),
        TEXT("Alternate fan and slug. Link crit bonus."),
        TEXT("Alternate fan and slug. Link stuns longer."),
        TEXT("Swap fan and slug in 5 s. Links stun."),
        TEXT("Alternate for a heavy stunning link."),
        TEXT("Alternate to stun. Stronger link crits."),
        TEXT("Fire 7. Lift trigger to vent 5 hot shots."),
        TEXT("Fire 5. Lift trigger to vent 4 hot shots."),
        TEXT("Fire 7. Lift for 4 stronger hot shots."),
        TEXT("Fire 7. Lift for 4 hot shots. Crit bonus."),
        TEXT("Fire 7. Lift for 5 searing, piercing shots."),
        TEXT("Fire 5. Lift for 4 searing, piercing shots."),
        TEXT("Fire 7. Lift for 4 heavy piercing shots."),
        TEXT("Fire 7. Lift for 4 piercing shots. Crit bonus."),
        TEXT("Hip trident. Aim to skewer three foes."),
        TEXT("Tight hip trident. Aim to skewer a pair."),
        TEXT("Heavy side tines. Aim for piercing crits."),
        TEXT("Hip trident. Aim for stronger crits."),
        TEXT("Side tines and skewers chill. Pierce three."),
        TEXT("Tight trident. Side tines and skewers chill."),
        TEXT("Heavy side tines and skewers chill."),
        TEXT("Chilling skewers. Stronger aimed crits.")
    };
    static_assert(sizeof(Text)/sizeof(*Text)==End-First);
    return Gun(Id)?Text[Id-First]:TEXT("");
}
#endif
}
