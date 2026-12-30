#include "RecastRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

namespace SpellRecast
{
static bool InputTests()
{
    FOffer Offer;
    for(int Id=-1;Id<=Schools;++Id)for(int MK:{0,1,2,3,4,5,10,50})
    {
        Offer.Arm(Id,MK,3,81.f);
        if(Offer.Open()!=(Valid(Id)&&MK>=Unlock))return false;
        if(!Offer.Open())continue;
        if(Offer.Ready()||Offer.Move.Master!=(MK>=Mastery))return false;
        float Mana=60.f;
        if(Offer.Spend(Id,3,Mana).Live()||Mana!=60.f)return false;
        Offer.Advance(Gap,Id,3,3.f);
        if(!Offer.Ready()||Offer.Spend(Id,2,Mana).Live()||Offer.Spend((Id+1)%Schools,3,Mana).Live())return false;
        const auto Price=Offer.Move.Mana();
        if(Price<8||Price>14)return false;
        Mana=float(Price)-.01f;
        if(Offer.Spend(Id,3,Mana).Live()||!Offer.Open())return false;
        Mana=float(Price);
        const auto Action=Offer.Spend(Id,3,Mana);
        if(!Action.Live()||Action.School!=Id||Mana!=0.f||Offer.Open())return false;
        Mana=90.f;
        if(Offer.Spend(Id,3,Mana).Live()||Mana!=90.f)return false;
    }
    return true;
}

static bool ExpiryTests()
{
    for(int Id=0;Id<Schools;++Id)
    {
        FOffer R;
        R.Arm(Id,4,8,0);
        if(R.Open())return false;
        R.Arm(Id,4,8,152);
        R.Advance(.1,(Id+1)%Schools,8,3.f);
        if(R.Open())return false;
        R.Arm(Id,4,8,152);
        R.Advance(.1,Id,7,3.f);
        if(R.Open())return false;
        R.Arm(Id,4,8,152);
        R.Advance(.1,Id,8,0.f);
        if(R.Open())return false;
        R.Arm(Id,4,8,152);
        R.Advance(Gap+Window,Id,8,3.f);
        if(R.Open())return false;
    }
    return true;
}

static bool TimingTests()
{
    for(int Rate:{15,20,24,30,48,60,75,90,120,144,180,240})for(int Id=0;Id<Schools;++Id)for(int Rank:{2,5})
    {
        FOffer R;
        R.Arm(Id,Rank,8,137.f);
        const double Dt=1.f/Rate;
        int N=0;
        while(R.Open()&&N<=4*Rate)
        {
            if(R.Ready()!=(N*Dt+Tolerance>=Gap))return false;
            R.Advance(Dt,Id,8,4.f);
            ++N;
        }
        if(R.Open()||N*Dt+Tolerance<Gap+Window||(N-1)*Dt>=Gap+Window)return false;
        FMove Action{Id,Rank>=Mastery,137.f};
        if(Action.Life()<=0.||Action.Life()>=3.5||Action.Amount(true)>=Action.Amount(false))return false;
        double Age=0.;
        int Beat=0;
        while(Age<Action.Life())
        {
            Age+=Dt;
            while(Beat<Action.Count()&&Age+Tolerance>=Action.At(Beat))++Beat;
        }
        if(Beat!=Action.Count())return false;
    }
    return true;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxArcRecastRules,"Flux.Arcanum.Recasts",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxArcRecastRules::RunTest(const FString&)
{
    TestTrue(TEXT("mastery gates and duplicate payments"),SpellRecast::InputTests());
    TestTrue(TEXT("invalid inputs, expiry, operator change, rebinding"),SpellRecast::ExpiryTests());
    TestTrue(TEXT("all base and evolved timings from 15 to 240 fps"),SpellRecast::TimingTests());
    return true;
}
#endif
