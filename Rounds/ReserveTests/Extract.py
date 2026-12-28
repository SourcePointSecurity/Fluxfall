"""Extract the current source functions and pure headers for a portable economic replay."""
import hashlib

def put(path,text):
    path.write_bytes(text.replace("\r","").encode())

def prepare(src,out):
    sources={}
    def read(f):
        if f not in sources:
            sources[f]=(src/f).read_text('utf-8-sig')
        return sources[f]
    def need(f,*keys):
        for key in keys:assert key in read(f),(f,key)
    def block(f,start,last='\n}'):
        t=read(f)
        a=t.index(start)
        b=t.index(last,a)+len(last)
        return t[a:b]
    def method(f,name):
        t=read(f)
        a=t.index(name)
        b=t.index('\n',a)
        return t[a:b] if t[b-1]=='}' else block(f,name)
    def only(f,needle):
        lines=[line.strip() for line in read(f).splitlines() if needle in line]
        assert len(lines)==1,(needle,lines)
        return lines[0]
    for f in ('StrongholdRules.h','VigilRules.h','TempestRules.h','SoundingRules.h','WakeRules.h','KilnGrowth.h',
              'AuroraBook.h','AfterstormBook.h','AfterstormCatalog.inl','CaravanLaw.h','VaultRules.h',
              'BossPactRules.h','KeepTempo.h','Encore.h','RelicRules.h','WardenCrest.h','PrizewindRules.h'):
        put(out/f,read(f))
    put(out/'ReserveRules.h',read('ReserveRules.h'))
    put(out/'TalentRules.h',read('TalentRules.h'))
    need('Progress.cpp','Owned = {0, 1};','GunXP.SetNumZeroed(GunCount());','XP += 20;','Alloy+=FMath::Min','if (Row==26) return 240;', 'if (Row==26) GunXP[Id]+=1200;','if (Row==26 && GunLevel(Id)<12)')
    need('Progress.h','int32 Equipped = 0;','int32 Wave = 1;','MaxTier=16' if 'MaxTier=16' in read('Progress.h') else 'MaxTier = 16')
    need('StrongholdRewards.cpp','ReserveStudy::Repair(*this);','ReserveStudy::Grant(*this,ReserveId,Seals)')
    need('Field.cpp','Left=8+2*FMath::Min(26,P->Wave)','if(HasBoss) Left=6+FMath::Min(P->Wave,10);',
        'Left=FMath::Min(Left,Need);','if(P->BossKills<=6)','GiveMastery(120)','Drop=P->Kill();',
        'if(FirstBoss){\n   const int32 OwnedBefore=P->Owned.Num();\n   const int32 Bonus=P->RollLoot(true,VaultTrail::ESource::Warden,PactGrade);','if(Vigil.Active&&!HasBoss)Vigil.Lead(*this);','Opening.Begin(*this);')
    need('OpeningRanks.cpp','F.Left=Regulars(F.P->Wave)-1;')
    need('Encounter.cpp','Left=1;AddBot(BossType)','P->Wave%(Trek.Mode(*this)?12:10)==0',
        'P->GrantAlloy(90);P->AwardMastery(300);','Trek.Finish(*this);','int32 Reward=P->Advance();','Reward=P->RollLoot(true,VaultTrail::ESource::Chapter);')
    need('Stronghold.cpp','return Find>=0?Find:P.Equipped;','F.Vigil.Finish(F,Id);')
    need('SpellProgress.cpp','S.Damage*=1.f+.06f*FMath::Sqrt(float(SpellMK(School)-1));')
    need('TempestAdapter.cpp','Tempest::Duplicate(D,{Level,TempestWave,false},LootSerial,Unchanged);')
    need('Vigil.cpp','F.AddBot(ZenithRun::Type(Role));')
    core=block('Progress.h','struct FFluxGun','\n};')+'\n'
    core+=block('Progress.h','struct FFluxRoll','\n};')+'\n'
    core+=block('VigilRecord.h','struct FVigilRecord','\n};')+'\n'
    core+='namespace FluxProgress {\n'+block('Progress.cpp','constexpr FFluxGun Catalog[]','\n    };')+'\n'
    core+=only('Progress.cpp','constexpr int32 ArtLevels[]')+'\n}\n'
    core+=block('OpeningRanks.h','static constexpr int32 Regulars','\n }')+'\n'
    core+='namespace FluxRun { '+only('Campaign.h','constexpr int32 BossOrder[]=')+' }\n'
    put(out/'Core.inl',core)
    methods=[]
    for sig in ('int32 UFluxSave::GunCount()', 'const FFluxGun& UFluxSave::Gun(int32 Id)', 'int32 UFluxSave::NextXP()',
                'int32 UFluxSave::GunLevel(', 'int32 UFluxSave::ArtBudget(', 'int32 UFluxSave::TierLevel(',
                'int32 UFluxSave::SignatureTier(', 'void UFluxSave::GrantAlloy(', 'void UFluxSave::AwardMastery(',
                'int32 UFluxSave::RollLoot(', 'int32 UFluxSave::Kill()', 'int32 UFluxSave::Advance()'):
        methods.append(method('Progress.cpp',sig))
    for f,sig in [('AuroraRewards.cpp','bool UFluxSave::CanFind('),('StrongholdRewards.cpp','int32 UFluxSave::TrekPay('),
                  ('Vigil.cpp','int FVigil::Award('),('SpellProgress.cpp','int32 UFluxSave::SpellMK('),
                  ('SpellProgress.cpp','void UFluxSave::AwardSpellXP('),
                  ('Dossier.cpp','int32 UFluxSave::GrantStudySparks(')]:
        methods.append(method(f,sig))
    put(out/'Methods.inl','\n'.join(methods)+'\n')
    entry=['bool FStronghold::Mode(', 'int32 FStronghold::Objective(', 'int32 FStronghold::Boss(',
           'bool FStronghold::RegularWarden(', 'void FStronghold::Finish(']
    close=[method('Stronghold.cpp',sig) for sig in entry]
    close+=['namespace Prizewind {\n'+method('Prizewind.cpp','void FMachine::Arm(')+'\n}',
            method('BossPact.cpp','bool FBossPact::Eligible('),method('BossPact.cpp','int32 FBossPact::Reward(')]
    put(out/'Close.inl','\n'.join(close)+'\n')
    put(out/'Inputs.txt',''.join(hashlib.sha256(body.encode()).hexdigest()+'  '+f+'\n' for f,body in sorted(sources.items())))
