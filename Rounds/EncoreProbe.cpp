// Build with a C++17 or newer compiler, no engine or player save required.
#include "VocationEchoes.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <tuple>
#include <vector>

int main()
{
    namespace E=FluxEncore;
    namespace V=FluxArts;
    namespace C=FluxClasses;
    using A=V::EAction;
    using S=V::ESite;
    using Effect=std::tuple<A,S,int>;
    std::set<std::string> names,guides,arts;
    std::set<std::pair<Effect,Effect>> pairs;
    std::set<std::pair<int,int>> motion;
    std::set<int> serials;
    std::set<std::vector<int>> strokes;
    std::set<A> used;
    std::set<S> sites;
    static_assert(E::Total==C::Count*C::Steps*C::Cols);
    static_assert(!E::Skill(-1,0,0).Valid()&&!E::Skill(C::Count,0,0).Valid());
    static_assert(!E::Skill(0,-1,0).Valid()&&!E::Skill(0,C::Cols,0).Valid());
    static_assert(!E::Skill(0,0,-1).Valid()&&!E::Skill(0,0,C::Steps).Valid());
    static_assert(E::Skill(0,0,0).First.Action==A::Fork);
    static_assert(E::Skill(C::Original-1,C::Cols-1,C::Steps-1).Second.Action==A::Burst);
    static_assert(E::Skill(C::Count-1,C::Cols-1,C::Steps-1).Second.Any());
    for(int Id=0;Id<C::Count;++Id)for(int Col=0;Col<C::Cols;++Col)
        arts.insert(V::Art(Id,Col).Name);
    auto effect=[&](V::FEvent Event)
    {
        assert(Event.Any()&&Event.At==V::EBeat::Impact);
        assert(Event.Site>=S::Caster&&Event.Site<S::Count);
        const A Kind=Event.Action;
        const float X=Event.Amount;
        assert(std::isfinite(X)&&X>0);
        if(V::Library::Damage(Kind))assert(X>=.15f&&X<=.38f);
        else if(Kind==A::Stun)assert(X>=.3f&&X<=.6f);
        else if(Kind<A::Heal)assert(X>=.8f&&X<=2.2f);
        else{
            assert(Event.Site==S::Caster);
            if(V::Library::Resource(Kind)){
                assert(std::floor(X)==X&&X<=20);
                if(Kind==A::Heal)assert(X<=9);
            }else assert(X>=.6f&&X<=2.5f);
        }
        assert(!V::EventText(Event).empty());
        used.insert(Kind);
        sites.insert(Event.Site);
        return Effect{Kind,Event.Site,V::Library::Round(100*X)};
    };
    for(int Id=-1;Id<=C::Count;++Id)for(int Col=-1;Col<=C::Cols;++Col)
    {
        std::set<std::pair<A,A>> local;
        for(int Step=-1;Step<=C::Steps;++Step)
        {
            const auto& Skill=E::Skill(Id,Col,Step);
            if(!FluxTalents::BranchOK(Id,Col)||Step<0||Step>=C::Steps)
            {
                assert(!Skill.Valid()&&!*Skill.Name&&!*Skill.Guide);
                assert(!Skill.First.Any()&&!Skill.Second.Any());
                continue;
            }
            assert(Skill.Valid()&&Skill.Step==Step&&int(Skill.Stroke)==V::Icon(Id,Col));
            assert(std::strlen(Skill.Name)>=4&&std::strlen(Skill.Name)<=22);
            assert(std::strlen(Skill.Guide)>=16&&std::strlen(Skill.Guide)<=58);
            assert(!arts.count(Skill.Name)&&names.insert(Skill.Name).second);
            assert(guides.insert(Skill.Guide).second);
            assert(Skill.First.Action!=Skill.Second.Action);
            assert(local.emplace(Skill.First.Action,Skill.Second.Action).second);
            assert(pairs.emplace(effect(Skill.First),effect(Skill.Second)).second);
            assert(motion.emplace(int(Skill.Stroke),Skill.Step).second);
            std::vector<int> animation;
            auto record=[&](E::Ink::FVertex Point){
                for(const auto X:{Point.X,Point.Y,Point.Z}){
                    assert(std::isfinite(X)&&std::abs(X)<=1.15);
                    animation.push_back(int(std::round(100*X)));
                }
            };
            for(int Side:{-1,1})for(int Index=0;Index<E::Ink::Segments;++Index)
            {
                const auto Part=E::Ink::Segment(Skill,Side,Index);
                assert(Part.Life>=.15f&&Part.Life<=.35f);
                assert(Part.Width>.04f&&Part.Width<.10f);
                assert(std::abs(Part.Spin)<60.f);
                assert(Part.Begin.X!=Part.End.X||Part.Begin.Y!=Part.End.Y);
                for(float Frame:{0.f,.5f,1.f})
                {
                    const auto& P=Part.Begin;
                    const auto& Q=Part.Travel;
                    const double Flight=P.Z+Q.Z*Frame;
                    assert(170.+Flight*12.2>143.);
                    assert(302.*.88+(Flight-.78)*17.6>143.);
                }
                record(Part.Begin);
                record(Part.End);
                record(Part.Travel);
            }
            assert(strokes.insert(animation).second);
            assert(!E::Ink::Segment(Skill,0,0).Life);
            assert(!E::Ink::Segment(Skill,1,E::Ink::Segments).Life);
            const int Key=Id*15+Step*3+Col;
            assert(Key>=0&&Key<E::Total&&serials.insert(Key).second);
        }
    }
    assert(motion.size()==E::Total&&serials.size()==E::Total);
    assert(used.size()==int(A::Count)-1&&sites.size()==int(S::Count));
    std::printf("Encore PASS %zu motions / %zu names / %zu outcomes / %zu ordered event pairs / %zu actions / %zu sites\n",
        motion.size(),names.size(),guides.size(),pairs.size(),used.size(),sites.size());
}
