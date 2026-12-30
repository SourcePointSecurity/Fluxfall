#include "EdgeArtsProof.h"
#include "RuneRules.h"
#include "ArmatureTravel.h"
#include "VocationMastery.h"
#include <cmath>
#include <cstdio>

namespace
{
using namespace EdgeArts;
// Export world-space paths at the same sample boundaries as FReply.
// An unobstructed 980 cm/s^2 world is the reference room. The local
// preview recalculates the short falling strike if a ceiling is selected.
void FlightStudy(int Mode)
{
    if(!Armature::Echo(Mode))return;
    const int Kind=Mode/2;
    const auto Flight=Armature::Flight(Kind);
    const int Frames=int(std::ceil(72.f*Flight.Duration));
    std::printf("flight\t%d\t%d\t%.3f\t%.3f\t%.1f\t%.3f\t%.5f\t%d\t%d\t%d\n",
        Mode,int(Flight.Travel),Flight.Delay,Flight.Duration,Flight.Radius,Flight.Power,
        Flight.Power*.91f,Flight.Targets,Flight.Lanes,Frames);
    for(int Lane=0;Lane<Flight.Lanes;++Lane)
    {
        std::printf("motion\t%d\t%d",Mode,Lane);
        for(int Step=0;Step<=Frames;++Step)
        {
            const auto V=Armature::Lane(Kind,Lane,double(Step)/Frames);
            std::printf("\t%.3f\t%.3f\t%.3f",V.X,V.Y,V.Z);
        }
        std::puts("");
    }
}
// Compact, locale-independent rows for the portable handbook. Every fit,
// cue, contact range and unlock label is exported from the game rules.
void Export()
{
    std::printf("limits\t%.1f\t%.1f\t%.2f\n",RuneArms::Stand,RuneArms::Pull,RuneArms::BossLimit*100.f);
    for(int Row=0;Row<Rows;++Row)
        std::printf("tier\t%d\t%s\t%d\t%d\t%s\n",Row,Tier[Row],Opens[Row],Root(Row),Guidance(Row));
    for(int Kind=0;Kind<EdgeLaw::Families;++Kind)
    {
        const bool Layer=EdgeLaw::Mechanical(Kind);
        std::printf("audio\t%d\t%d\t%d\n",Kind,EdgeLaw::Sound(Kind,!Layer),Layer?4:2);
        std::printf("classes\t%d",Kind);
        for(int Id=0;Id<FluxClasses::Count;++Id)
            if(FluxMastery::Edge(Id,Kind))std::printf("\t%s",FluxClasses::Roster[Id].Name);
        std::puts("");
        for(int Row=0;Row<Rows;++Row)for(int Side:{0,1})
        {
            const auto N=Node(Kind,Row,Side);
            std::printf("node\t%d\t%d\t%d\t%s\t%s\t%s\n",Kind,Row,Side,N.Name,N.First,N.Second);
        }
        for(int Row=0;Row<Rows;++Row)
        {
            const int XP=Root(Row);
            for(int Route=0;Route<=Available(XP);++Route)
            {
                const int Item=Kind*EdgeLaw::Variants;
                const FStroke S{EUse::Technique,Item,Route,XP,true};
                const auto Shape=FShape::Make(S,EdgeLaw::Sheet(Item,1,0,1,XP,0));
                const float Angle=Shape.Pattern==EPattern::Line?0.f:float(S.Move().Degrees+(S.Option(Apex,0)?9:0));
                FClock Example;
                Example.Start(Item,Route,XP,true);
                const float Window=Example.GuardTime;
                const float Block=100.f-Example.Intercept(Item,100.f,false);
                const float Riposte=Example.CounterTime;
                const float Answer=FStroke{EUse::Counter,Item,Route,XP,true}.Lockout();
                std::printf("fit\t%d\t%d\t%d\t%d\t%d\t%d\t%.1f\t%.1f\t%.1f\t%.5f\t%.2f\t%.1f\t%.2f\t%.2f\t%.3f\t%.3f\n",
                    Kind,Row,Route,S.AddReach(),S.Cap(),int(Shape.Pattern),Angle,Shape.Radius,S.Lockout(),
                    S.Length(),Window,Block,Riposte,Answer,S.Force(0,20,100,205.,false,false),S.Force(0,14,100,205.,true,true));
            }
        }
    }
    for(int Id=0;Id<EdgeLaw::Count;++Id)
    {
        const auto T=EdgeLaw::Sheet(Id,1,0,1,0,0);
        std::printf("weapon\t%d\t%d\t%d\t%d\t%.1f\t%.6f\t%.1f\t%d",
            Id,EdgeLaw::Lock(Id),EdgeLaw::Grade(Id),EdgeLaw::Perk(Id),T.Reach,T.Seconds,T.Degrees,T.Targets);
        // The diagram's first mark depends on the variant, technique,
        // reach signature and mastery width. Keep the native sample for
        // each of those eight combinations, including the Keel arc shift.
        for(int Bits=0;Bits<8;++Bits)
        {
            const int Route=(Bits&1)|((Bits&2)?0:1<<Signature)|((Bits&4)?0:1<<Apex);
            const FStroke S{EUse::Technique,Id,Route,Root(Apex),true};
            std::printf("\t%.3f",FSketch::Make(S,T).First);
        }
        std::puts("");
    }
    for(int Mode=0;Mode<Forms;++Mode)
    {
        if(RuneArms::Valid(Mode))for(int Branch=0;Branch<3;++Branch)
        {
            // 0 = no signature yet, 1 = left signature, 2 = right.
            const int Route=(Mode&1)|(Branch==2?1<<Signature:0);
            FStroke S{EUse::Technique,(Mode/2)*EdgeLaw::Variants,Route,Branch?Root(Signature):0,true};
            const auto R=RuneArms::Rule(S);
            S.Use=EUse::Counter;
            std::printf("rune\t%d\t%d\t%.2f\t%.1f\t%.3f\t%.5f\t%.1f\t%.1f\t%d\n",
                Mode,Branch,R.Seconds,R.Radius,R.Power,RuneArms::Rule(S).Power,
                100.f-RuneArms::After(100.f,R.Block,false),100.f-RuneArms::After(100.f,R.Block,true),R.Limit);
        }
        FlightStudy(Mode);
        std::printf("trace\t%d",Mode);
        for(int Step=0;Step<=40;++Step)
        {
            const auto Point=Mark(Mode,double(Step)/40.);
            std::printf("\t%.3f\t%.3f\t%.3f",Point.Side,Point.Up,Point.Depth);
        }
        std::puts("");
    }
}
}

int main(int Count,char** Args)
{
    EdgeArts::Audit::FTally T;
    const auto* Issue=EdgeArts::Audit::Exercise(T);
    std::printf("%s weapons=%d choices=%d routes=%d profiles=%d guards=%d angles=%d poses=%d locks=%d\n",
        Issue?Issue:"PASS",T.Weapons,T.Choices,T.Active,T.Codes,T.Guarded,T.Angles,T.PosesChecked,T.Locks);
    if(Issue)return 1;
    if(Count==2&&std::strcmp(Args[1],"--training")==0)Export();
    return 0;
}
