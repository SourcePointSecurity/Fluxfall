"""Check the shipped Field partners page. Use --native for C++ header parity."""
import argparse
import base64
import importlib.util
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / 'Art'
SOURCE = ROOT / 'Source/Flux'
PAGE = ROOT / 'Previews/Partners.html'

# The browser and this test execute the same model script. Production needs no Node.
CHECK = r"""
const assert=require('node:assert/strict'),fs=require('node:fs');
const text=fs.readFileSync(process.argv[1],'utf8');
const body=k=>text.split('id="'+k+'">')[1].split('</script>')[0];
new Function(body('app'));
const {schools,pets,check,threshold,gate,rank,spent,canon,upgrade,refund,plan,route,tier,prepare,simulate,charged}=
 Function(body('model')+';return {schools,pets,check,threshold,gate,rank,spent,canon,upgrade,refund,plan,route,tier,prepare,simulate,charged}')();
assert.deepEqual(pets.map(p=>p.name),['Faro','Gasket','Nori','Cirrus','Tock','Rime','Brim','Fin','Mica','Lux','Nacre','Ora','Skip','Rasp','Chit','Flit','Pogo','Coil','Burr','Silt']);
assert.deepEqual(schools,['Chain Lightning','Fireball','Ice Storm','Spirit Wolf','Undertide','Moon Gate','Thornwake','Sun Lens']);
assert.equal(pets.filter(p=>p.affinity).length,15);
assert.equal(new Set(pets.flatMap(p=>p.perks.map(g=>g[0]))).size,60);
assert.equal(new Set(pets.flatMap(p=>p.skills.map(s=>s[0]))).size,300);
assert.equal(new Set(pets.flatMap(p=>p.techniques.map(t=>t[2]))).size,60);
for(const p of pets){
 assert.equal(p.techniques.length,3);
 for(const [order,effect,cue] of p.techniques){
  assert.ok(order.includes(' > ')&&effect.length>8&&cue.length>=4&&cue.length<=7);
 }
}
const stats='Power Stun Echo Guard Screen Mend Chain Evade Mark Rounds Tempo Cure Mana Nova Duration Chill Cinders Soak Breach Daze Drain'.split(' ');
const reasons='Ready Invalid Full OtherFork NeedRoot NeedThree NeedFive NoPoint'.split(' ');
const profiles=[
 {Winding:false,Dodged:false,Hurt:false,Crowd:false,Aimed:false,Loaded:false,Spell:false,Warden:false,HP:.5,Enemy:.41,Magazine:.36,Mana:.51,Distance:8},
 {Winding:true,Dodged:true,Hurt:true,Crowd:true,Aimed:true,Loaded:true,Spell:true,Warden:true,Plated:true,HP:.49,Enemy:.4,Magazine:.35,Mana:.5,Distance:7},
 {Winding:true,Dodged:false,Hurt:false,Crowd:true,Aimed:true,Loaded:false,Spell:true,Warden:false,HP:.8,Enemy:.8,Magazine:1,Mana:1,Distance:14}
];
const expect=(a,b)=>assert.ok(Number.isFinite(a)&&Number.isFinite(b)&&Math.abs(a-b)<=2e-6*Math.max(Math.abs(a),1),a+' vs '+b);
assert.deepEqual(Array.from({length:12},(_,i)=>threshold(i+1)),[0,48,112,192,288,400,528,672,832,1008,1200,1408]);
for(let m=-1;m<=101;m++)assert.equal(tier(m),[1,8,20,48,100].filter(t=>m>=t).length);
assert(!check('Low',profiles[0]));assert(check('Low',profiles[1]));assert(check('Healthy',profiles[2]));
for(const k of ['Wounded','Dry','Spent','Close','Boss']){assert(!check(k,profiles[0]));assert(check(k,profiles[1]))}
assert(check('Far',profiles[2]));
let presets=0,checks=0;
for(let id=1;id<=20;id++){
 const p=pets[id-1];assert.equal(p.skills.length,15);assert.equal(p.perks.length,3);
 for(let lane=0;lane<3;lane++){
  const full=plan(id,lane,12),root=lane*5;
  assert.equal(route(full),lane);
  for(let j=0;j<3;j++)assert.equal(spent(full,j),j===(lane+2)%3?0:6);
  for(let bond=1;bond<=12;bond++){
   const code=plan(id,lane,bond);presets++;
   assert.equal(spent(code),bond);assert.equal(canon(code,bond),code);
   assert.equal(route(code),bond===12?lane:-1);
   for(let i=0;i<15;i++){
    assert.equal(upgrade(code,bond,i),code);
    assert.equal(canon(refund(code,bond,i),bond),refund(code,bond,i));
    assert.equal(spent(refund(code,bond,i,true),Math.floor(i/5)),0);
   }
   for(const m of [0,1,7,8,19,20,47,48,99,100])for(const signal of profiles){
    const a=prepare(id,code,m,signal),zero=prepare(id,code,0,signal);
    const [,stat,step]=p.perks[lane],active=bond===12&&m>0;
    assert.equal(a.pair,active?lane:-1);
    for(const k of stats)expect(a.values[k]||0,(zero.values[k]||0)+(active&&stat===k?step*tier(m):0));
    checks++;
   }
  }
  let b=0;
  for(const [n,why] of [[1,'NeedRoot'],[2,'NeedRoot'],[3,'NeedThree'],[4,'NeedFive']])assert.equal(gate(b,12,root+n),why);
  for(const n of [0,1,1,3,0,4])b=upgrade(b,12,root+n);
  assert.equal(spent(b),6);assert.equal(gate(b,12,root+2),'OtherFork');
  assert.equal(spent(refund(b,12,root)),4);assert.equal(spent(refund(b,12,root+1,true)),0);
 }
}
const q={wind:true,dodge:false,hurt:false,foes:4,aim:true,reload:false,spell:false,boss:false,hp:90,
 enemy:100,mag:50,mana:93,distance:6,dps:500,full:1000,life:200,pool:100,shield:15,bolts:2};
const nor=simulate(3,plan(3,0,12),100,q);
assert.equal(nor.screen,2);expect(nor.heal,20);expect(nor.guard,4);expect(nor.mana,7);
expect(simulate(1,0,0,q).guard,0);
expect(simulate(1,0,0,{...q,dps:1e6}).first,550);
expect(simulate(1,0,0,{...q,dps:1e6,boss:true}).first,19);
const tock=simulate(5,0,0,q);expect(tock.first,.265*500*(1+2*.65));assert.equal(tock.targets,3);
const distant=simulate(1,0,0,{...q,distance:18.1});
assert.equal(distant.targets,0);assert.equal(distant.first,0);
assert(simulate(1,0,0,{...q,distance:18}).visible);
for(let id=1;id<=20;id++){
 assert.equal(pets[id-1].art.length,5);
 assert.equal(Object.keys(pets[id-1].effects).length,2);
 assert(!charged(id,0,1,q).ready);
 assert(!charged(id,0,2,{...q,distance:50}).inRange);
 assert.equal(charged(id,0,7,q).recovery,17);
 assert.equal(charged(id,0,8,q).recovery,15);
 for(let lane=0;lane<3;lane++){
  const code=plan(id,lane,12),move=charged(id,code,12,q);
  for(let i=0;i<3;i++)assert.equal(move.perks[i],i!==(lane+2)%3);
  const base=simulate(id,code,12,q),link=simulate(id,code,12,{...q,link:true});
  for(const [key,n] of Object.entries(pets[id-1].effects))expect(link.values[key],(base.values[key]||0)+n);
 }
}
let affinityCases=0,matchedSchools=0;
for(let id=1;id<=20;id++){
 const p=pets[id-1],base=simulate(id,0,0,{...q,link:true});
 for(let school=-1;school<=schools.length;school++){
  const match=simulate(id,0,0,{...q,link:true,school});
  const bonus=!!p.affinity&&p.affinity.choices.includes(school);
  assert.equal(match.matched,bonus);
  assert.equal(simulate(id,0,0,{...q,link:false,school}).matched,false);
  for(const key of stats)expect(match.values[key]||0,(base.values[key]||0)+(bonus&&key===p.affinity.stat?p.affinity.value:0));
  affinityCases++;matchedSchools+=Number(bonus);
 }
}
assert.equal(matchedSchools,30);
console.log('PASS',affinityCases,'spell choices including invalid IDs and',matchedSchools,'bonus pairings.');
expect(simulate(3,0,0,{...q,link:true,mana:0}).mana,23);
assert.equal(simulate(5,0,0,{...q,link:true}).targets,4);
expect(charged(1,0,2,{...q,shield:0}).guard,18);
expect(charged(2,0,2,q).damage,135);
expect(charged(2,0,2,{...q,boss:true}).damage,7.5);
expect(charged(3,0,2,q).heal,15);
expect(charged(4,0,2,q).damage,180);
expect(charged(5,0,2,q).damage,285);
expect(charged(6,0,2,q).damage,160);
expect(charged(7,0,2,{...q,laneHold:true}).damage,168);
expect(charged(8,0,2,{...q,wet:true}).damage,279);
expect(charged(9,0,2,{...q,armor:true}).damage,165.2);
expect(charged(10,0,2,q).damage,112.5);
expect(simulate(7,0,0,{...q,laneHold:true}).heat,48);
expect(simulate(9,0,0,{...q,armor:true}).markPower,20);
console.log('PASS 20 spell links, 60 branch enhancements and art forecasts.');
console.log('PASS 20 portraits, 300 skills, '+presets+' preset budgets, '+checks+' medal and condition cases, gates, refunds and assist caps.');
if(process.argv[2]){
 const counts={};
 for(const line of fs.readFileSync(process.argv[2],'utf8').trim().split(/\r?\n/)){
  const k=line[0],a=line.slice(2).split(' ').map(Number);
  counts[k]=(counts[k]||0)+1;
  if(k==='B'){
   const [code,n,r]=a;
   assert.equal(spent(code),n);assert.equal(route(code),r);
   for(let j=0;j<=12;j++)assert.equal(canon(code,j),a[3+j]);
   for(let i=0;i<15;i++){
    const pos=16+4*i;
    assert.equal(gate(code,12,i),reasons[a[pos]]);
    assert.equal(upgrade(code,12,i),a[pos+1]);assert.equal(refund(code,12,i),a[pos+2]);
    assert.equal(refund(code,12,i,true),a[pos+3]);
   }
  }else if(k==='A'){
   const [id,code,awards,index,pair,enabled,hits,period,strength]=a;
   const t=prepare(id,code,awards,profiles[index]);
   assert.equal(t.pair,pair);assert.equal(t.enabled,enabled);assert.equal(t.hits,hits);
   expect(t.period,period);expect(t.strength,strength);
   stats.forEach((name,i)=>expect(t.values[name]||0,a[i+9]));
  }else if(k==='L'){
   const [id,code,awards,index,school,matched]=a;
   const t=prepare(id,code,awards,profiles[index],true,school);
   assert.equal(t.matched,!!matched);
   stats.forEach((name,i)=>expect(t.values[name]||0,a[i+6]));
  }else if(k==='P'){
   const [id,lane,bond,result,xp]=a;
   assert.equal(plan(id,lane,bond),result);assert.equal(threshold(bond),xp);
  }else assert.fail(line);
 }
 assert.equal(counts.L,17280);assert.equal(counts.P,720);assert(counts.B>4000&&counts.A>=20*counts.B);
 console.log('PASS native C++ parity',counts);
}
"""

NATIVE = r"""
#include "PetLaurel.h"
#include "PetBond.h"
#include <cstdio>
#include <vector>
using namespace FieldPet;
static const FSignal Samples[]={
 {false,false,false,false,false,false,false,false,.5f,.41f,.36f,.51f,8},
 {true,true,true,true,true,true,true,true,.49f,.4f,.35f,.5f,7,true},
 {true,false,false,true,true,false,true,false,.8f,.8f,1,1,14}
};
static void action(int id,int code,int marks,int index){
 auto result=Prepare(id,code,Samples[index]);
 const int pair=PetLaurel::Apply(result,id,code,marks);
 std::printf("A %d %d %d %d %d %d %d %.9g %.9g",id,code,marks,index,pair,result.Enabled,result.Hits(),result.Period(id),result.Strength(id));
 for(float v:result.Values)std::printf(" %.9g",v);
 std::puts("");
}
int main(){
 for(int id=1;id<=Count;id++)for(int lane=0;lane<Trees;lane++)for(int bond=1;bond<=MaxBond;bond++){
  const int code=PetLaurel::Plan(id,lane,bond);
  std::printf("P %d %d %d %d %d\n",id,lane,bond,code,Threshold(bond));
  for(int school=0;school<8;school++)for(int sample=0;sample<3;sample++){
   const int marks=sample==0?0:sample==1?20:100;
   auto result=Prepare(id,code,Samples[sample]);
   PetLaurel::Apply(result,id,code,marks);
   FSpellLink link;
   float rest=9.f;
   if(!link.Arm(id,rest,school)||!link.Answer(id,result)||link.Answer(id,result))return 1;
   std::printf("L %d %d %d %d %d %d",id,code,marks,sample,school,int(Suits(id,school)));
   for(float value:result.Values)std::printf(" %.9g",value);
   std::puts("");
  }
  for(int marks:{0,1,7,8,19,20,47,48,99,100})for(int s=0;s<3;s++)action(id,code,marks,s);
 }
 std::vector<int> column;
 for(int i=0;i<1024;i++)if(Canon(i,12)==i)column.push_back(i);
 for(int a:column)for(int b:column)for(int c:column){
  const int code=a|(b<<10)|(c<<20);
  if(Canon(code,12)!=code)continue;
  std::printf("B %d %d %d",code,Spent(code),PetLaurel::Route(code));
  for(int n=0;n<=12;n++)std::printf(" %d",Canon(code,n));
  for(int i=0;i<Nodes;i++)std::printf(" %d %d %d %d",int(Gate(code,12,i)),Upgrade(code,12,i),Refund(code,12,i),Refund(code,12,i,true));
  std::puts("");
  for(int id=1;id<=Count;id++)action(id,code,100,(code+id)%3);
 }
}
"""


def verify():
    sys.dont_write_bytecode = True
    spec = importlib.util.spec_from_file_location('partners', ART / 'partner_planner.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    actual = PAGE.read_bytes()
    assert actual == module.render(), 'Regenerate the page after changing assets or source tables.'
    page = actual.decode()
    assert not re.search(r'\b(fetch|localStorage|sessionStorage|XMLHttpRequest)\b|https?://', page)
    assert len(re.findall(r' id="([^"]+)"', page)) == len(set(re.findall(r' id="([^"]+)"', page)))
    art = json.loads(page.split('id="portraits">')[1].split('</script>')[0])
    assert len(art) == len(set(art)) == 20
    for i, img in enumerate(art):
        raw = base64.b64decode(img.split(',', 1)[1], validate=True)
        assert raw == (ROOT / 'Content/Portraits' / f'Pet{i+1}.png').read_bytes()


def native(out):
    src = out / 'Check.cpp'
    src.write_bytes(NATIVE.encode())
    exe = out / 'Check.exe'
    env = {k: v for k, v in os.environ.items() if k.upper() not in ('CL', '_CL_', 'LINK', '_LINK_')}
    env.update(TEMP=str(out), TMP=str(out), VSLANG='1033')
    if sys.platform == 'win32':
        if not shutil.which('cl'):
            base = Path(os.environ['ProgramFiles(x86)']) / 'Microsoft Visual Studio/2022/BuildTools'
            vc = base / 'VC/Auxiliary/Build/vcvars64.bat'
            setup = subprocess.run('call "' + str(vc) + '" >nul && set', shell=True, env=env,
                                   cwd=out, stdout=subprocess.PIPE, check=True)
            for line in setup.stdout.decode('mbcs', errors='replace').splitlines():
                key, sep, value = line.partition('=')
                if sep and key:
                    env[key.upper()] = value
        cl = shutil.which('cl', path=env.get('PATH') or env.get('Path'))
        cmd = [cl, '/nologo', '/std:c++20', '/EHsc', '/W4', '/WX', '/O2', '/utf-8',
               '/I' + str(SOURCE), str(src), '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO']
    else:
        cmd = ['c++', '-std=c++20', '-O2', '-Wall', '-Wextra', '-Werror', '-I' + str(SOURCE), str(src), '-o', str(exe)]
    subprocess.run(cmd, cwd=out, env=env, check=True)
    result = out / 'Native.txt'
    with result.open('wb') as stream:
        subprocess.run([str(exe)], cwd=out, env=env, stdout=stream, check=True)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--native', action='store_true', help='Compile portable C++20 reference rules in a temporary directory')
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit('Run without -O to check assertions.')
    verify()
    cmd = ['node', '-e', CHECK, str(PAGE)]
    if args.native:
        parent = ROOT / 'Saved/Afterstorm/Partners'
        parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=parent, prefix='Native-') as tmp:
            subprocess.run(cmd + [str(native(Path(tmp)))], cwd=tmp, check=True)
    else:
        subprocess.run(cmd, cwd=ROOT, check=True)


if __name__ == '__main__':
    main()
