"""Exercise the real 1.2.1 save writer against the 1.3.0 Editor.

Use a verified Fluxfall-1.2.1-Source.zip in the project root. Run
python -B Rounds/HighwaterUpgrade.py --build --run --out Saved/HWCheck01
after an editor compile. This script builds the archived code in a *new*
folder. Only its test fixture changes. No player checkpoint paths are used.
Use --check with the same --out to audit the reports and synthetic banks.
After compiling a new reader, keep the archived samples for comparison with
--run --out Saved/HWCheck02 --writer Saved/HWCheck01. The old results stay put.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import subprocess
import uuid
import zipfile

ROOT=Path(__file__).resolve().parents[1]
OLD=ROOT/'Fluxfall-1.2.1-Source.zip'
ARCHIVE='677bb2c538c78498e6e44ea2298f5c168e25bfb54cb6be4ad568f9cf25a20768'
ENGINE=Path.home()/'Epic Games/UE_5.9/Engine'
EDITOR=ENGINE/'Binaries/Win64/UnrealEditor-Cmd.exe'
DLL=Path('Binaries/Win64/UnrealEditor-Flux.dll')
CASE='Flux.Release.LoadoutPreservation'
PROBE='Source/Flux/ReleaseProfileTest.cpp'
MODES=3
SLOTS=10
FILES={f'Copy-{m}-{p}-{i}.bin' for m in range(MODES) for p in range(SLOTS) for i in range(2)}

def require(ok,why):
    if not ok:raise ValueError(why)

def sha(path):
    h=hashlib.sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda:stream.read(4<<20),b''):h.update(chunk)
    return h.hexdigest()

def encode(data):
    return (json.dumps(data,sort_keys=True,indent=2)+'\n').encode('ascii')

def create(path,data):
    with path.open('xb') as f:f.write(data)

def stage_fixture(text):
    # The old writer and reader are deliberately left untouched. This adds a
    # richer set of *inputs* to the existing release test and exports its bytes.
    pairs=[
       ('P->Hero=I%Crew::Count;', 'P->Hero=Crew::Count-1-I;'),
       ('P->Equipped=P->Owned[I%2];','''P->Equipped=UFluxSave::GunCount()-1-I;
            P->Owned.AddUnique(P->Equipped);
            if(Profile==9){
                for(int Id=0;Id<UFluxSave::GunCount();++Id)P->Owned.AddUnique(Id);
            }
            P->Edges.Stock.Init(1,EdgeLaw::Count);
            P->Edges.Equipped=EdgeLaw::Count-1-I;
            P->Attire.Range();
            P->AwardSpellXP(I%8,1200+I);
            '''),
       ('const int32 Role=I%FluxClasses::Count;', 'const int32 Role=FluxClasses::Count-1-I;'),
       ('            FieldPet::Enroll(*P);','            P->PetSlot=1+I%FieldPet::Count;'),
       ('            Files+=2;','''            if(FParse::Param(FCommandLine::Get(),TEXT("FluxSyntheticWrite"))){
                if(!TestTrue(TEXT("Archived catalog"),UFluxSave::GunCount()==1120&&
                   FieldPet::Count==10&&Crew::Count==48&&FluxClasses::Count==96&&
                   EdgeLaw::Count==288&&P->Attire.Stock.Num()==256&&P->PetSlot==1+I%10&&
                   P->Hero==47-I&&P->Equipped==1119-I&&P->Calling()==95-I&&
                   P->Edges.Equipped==287-I&&P->Rolls[P->Equipped].Favorite))return false;
                for(int K=0;K<2;++K){
                    const auto Out=FPaths::ProjectDir()/TEXT("Saved/Highwater")/
                        FString::Printf(TEXT("Copy-%d-%d-%d.bin"),Mode,Profile,K);
                    if(!TestTrue(TEXT("New synthetic profile only"),!FPaths::FileExists(Out)&&
                        FFileHelper::SaveArrayToFile(Bank.Slots[K],*Out)))return false;
                }
            }
            Files+=2;''')]
    for before,after in pairs:
        require(text.count(before)==1,'changed archived test hook '+before)
        text=text.replace(before,after)
    return text.encode('utf8')

def checked_dir(folder):
    # Require one named child. Avoid junctions and shared evidence folders.
    require(folder.parent==ROOT/'Saved' and folder.resolve()==folder and
            re.fullmatch(r'HW[A-Za-z0-9_-]{1,18}',folder.name), 'Use a new Saved/HW... folder')
    return folder

def checked_file(folder,path):
    require(path.is_file() and path.resolve()==path and folder in path.parents,
            'expected a regular file under '+str(folder))
    return path

def stage(folder):
    checked_dir(folder)
    require(not folder.exists(),'choose a new evidence folder')
    require(OLD.is_file() and sha(OLD)==ARCHIVE,'expected original Highwater source archive')
    require(shutil.disk_usage(ROOT).free>9*1024**3,'allow 9 GiB for the temporary project')
    prior=folder/'Old'
    prior.mkdir(parents=True)
    included=Counter()
    with zipfile.ZipFile(OLD) as z:
        for member in z.infolist():
            key=member.filename
            if (member.is_dir() or key.startswith('Content/Reels/') or
                not (key in ('Flux.uproject','Build/Windows/Application.ico') or
                     key.startswith(('Source/','Config/','Content/')))):continue
            dest=prior/key
            require(dest.resolve()==dest and prior in dest.parents and
                    all(':' not in x for x in PurePosixPath(key).parts),'invalid archived path')
            dest.parent.mkdir(parents=True,exist_ok=True)
            if key==PROBE:create(dest,stage_fixture(z.read(key).decode('utf-8-sig')))
            else:
                with z.open(member) as src,dest.open('xb') as dst:
                    shutil.copyfileobj(src,dst,4<<20)
            included[key.partition('/')[0]]+=1
    require('ProjectVersion=1.2.1' in (prior/'Config/DefaultGame.ini').read_text('utf-8-sig'),'wrong old build')
    (prior/'Saved/Highwater').mkdir(parents=True)
    create(folder/'origin.json',encode(dict(old=ARCHIVE,test=sha(prior/PROBE),includes=included)))
    print('Verified Highwater source. Isolated old project',dict(included),flush=True)

def execute(args,cwd,out,timeout):
    with out.open('xb') as f:
        code=subprocess.run(args,cwd=cwd,stdin=subprocess.DEVNULL,stdout=f,stderr=subprocess.STDOUT,
             creationflags=subprocess.CREATE_NO_WINDOW,timeout=timeout).returncode
    require(code==0,'command failed, see '+out.name)

def compile_old(folder):
    build=ENGINE/'Build/BatchFiles/Build.bat'
    old=folder/'Old'
    execute([build,'FluxEditor','Win64','Development','-Project='+str(old/'Flux.uproject'),
           '-WaitMutex','-NoHotReloadFromIDE','-NoUBA','-MaxParallelActions=1','-ForceUnity',
           '-DisableAdaptiveUnity'],old,folder/'Build.log',3600)
    require((old/DLL).is_file(),'missing old Editor DLL')
    print('Compiled Highwater writer',sha(old/DLL),flush=True)

def oldbytes(folder):
    group=folder/'Old/Saved/Highwater'
    require({p.name for p in group.iterdir()}==FILES,'missing or extra old profiles')
    stamps={}
    for k in sorted(FILES):
        p=checked_file(group,group/k)
        with p.open('rb') as f:require(f.read(4)==b'GVAS' and 1024<p.stat().st_size<8<<20,'invalid synthetic bank')
        stamps[k]=sha(p)
    require(len(set(stamps.values()))==len(FILES),'repeated old revision')
    return stamps

def isolated(folder,tag,project,flags,assign=None):
    local=folder/tag
    local.mkdir()
    if assign:assign(local)
    command=[EDITOR,project/'Flux.uproject','-game','-Multiprocess','-NoGamepad','-DisablePlugins=XInputDevice',
             '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False',
             '-NullRHI','-NoSound','-NoLiveCoding','-NoP4','-unattended','-NoSplash',
             '-UserDir='+local.as_posix()+'/', '-abslog='+str(folder/(tag+'.log')),*flags]
    execute(command,project,folder/(tag+'.txt'),300)

def run_case(folder,tag,project,*flags):
    isolated(folder,tag,project,['-FluxAutomation','-ForceLogFlush',
         '-ExecCmds=Automation RunTests '+CASE,'-TestExit=Automation Test Queue Empty',*flags])

def logtext(folder,tag):
    out=checked_file(folder,folder/(tag+'.log')).read_text('utf-8-sig',errors='replace')
    # Automation exits through GScopedTestExit, unlike a normal game shutdown.
    clean=('Log file closed' in out if tag=='Recovery' else (
           'TestExit: Automation Test Queue Empty' in out and
           'RequestExitWithStatus(1, 0, FEngineLoop::Tick.GScopedTestExit)' in out and
           'Engine exit requested (reason: Win RequestExit)' in out))
    require(clean and not re.search(r'Fatal error:|Ensure condition failed|Result=\{Fail|LogTemp: Error:|complete FAIL',out),
            'failed '+tag+' log')
    args=re.findall(r'^LogInit: Command Line: ([^\r\n]+)',out,re.M)
    require(len(args)==1,'missing or duplicate command line '+tag)
    line=args[0].replace('"','').replace('\\','/')
    require(all(k in line.split() for k in ('-game','-NoGamepad','-NullRHI','-DisablePlugins=XInputDevice',
              '-UserDir='+(folder/tag).as_posix()+'/')),'unexpected isolation options '+tag)
    return out

def results(folder,tag,samples):
    out=logtext(folder,tag)
    success=re.findall(r'Result=\{Success\}[^\n]+Path=\{(Flux\.[^}]+)\}',out)
    require(success==[CASE],'automation result missing or extra in '+tag)
    rows=re.findall(r'LoadoutPreservation PASS sample=(\d+) profiles=(\d+) checkpoints=(\d+) properties=(\d+)',out)
    require(len(rows)==1,'missing preservation receipt '+tag)
    sample,profiles,checkpoints,properties=map(int,rows[0])
    require((sample,profiles,checkpoints)==(int(tag!='Writer'),30,samples) and properties>100*profiles,'incomplete '+tag)
    record=dict(profiles=profiles,checkpoints=checkpoints,properties=properties,log=sha(folder/(tag+'.log')))
    if tag!='Writer':
        count=re.findall(r'HighwaterCarry PASS profiles=30 completeArmories=3 schools=8 pets=10 recoveries=(\d+)\b',out)
        require(count==['30' if tag=='Latest' else '0'],'incorrect migration state in '+tag)
        record.update(recovered=int(count[0]),wholeArmories=3,spellSchools=8,partners=10)
    return record

def prior(folder):
    ref=folder/'Writer.json'
    source=folder
    if ref.exists():
        meta=json.loads(checked_file(folder,ref).read_text('ascii'))
        source=checked_dir(ROOT/'Saved'/meta['source'])
        require(source!=folder and not (source/'Writer.json').exists(),'expected original writer directory')
        require(meta['banks']==oldbytes(source) and meta['log']==sha(checked_file(source,source/'Writer.log')),
                'source samples changed')
    return source

def reference(folder,source):
    require(not folder.exists() and source!=folder and prior(source)==source,'use a new reader folder')
    data=encode(dict(source=source.name,banks=oldbytes(source),log=results(source,'Writer',60)['log']))
    folder.mkdir()
    create(folder/'Writer.json',data)

def trial(folder):
    # Reopen every profile from the archive in the installed Editor module.
    # The existing test checks the pair, swaps slots and interrupts a save in
    # memory. Two additional runs omit one side to cover both single revisions.
    parent=prior(folder)
    writer=parent/'Old'
    origin=json.loads(checked_file(parent,parent/'origin.json').read_text('ascii'))
    require(origin['old']==ARCHIVE and sha(writer/PROBE)==origin['test'],'old fixture changed')
    build=sha(ROOT/DLL)
    if not (parent/'Writer.log').exists():
        require(parent==folder,'missing archived writer')
        run_case(folder,'Writer',writer,'-FluxSyntheticWrite')
    print('Writer',results(parent,'Writer',60),flush=True)
    banks=oldbytes(parent)
    for tag,i in (('Paired',None),('First',1),('Latest',0)):
        wanted={k:d for k,d in banks.items() if i is None or k.endswith(f'-{i}.bin')}
        ident=uuid.uuid4().hex.upper()
        path=ROOT/'Saved/ProfileChecks'/ident
        require(path.resolve()==path and not path.exists(),'unexpected fixture folder')
        path.mkdir(parents=True)
        for k,expected in wanted.items():
            create(path/k,(writer/'Saved/Highwater'/k).read_bytes())
            require(sha(path/k)==expected,'copy mismatch '+k)
        run_case(folder,tag,ROOT,'-FluxProfileSample='+ident,'-FluxHighwaterCheck')
        require({k.name for k in path.iterdir()}==set(wanted) and
                all(sha(checked_file(path,path/k))==d for k,d in wanted.items()),'reader changed a fixture')
        require(path.parent==ROOT/'Saved/ProfileChecks' and path.resolve()==path,'unexpected copy cleanup path')
        for k in wanted:checked_file(path,path/k).unlink()
        path.rmdir()
        print(tag,results(folder,tag,len(wanted)),flush=True)
    def assign(local):
        stage=local/'Saved/Compatibility'
        stage.mkdir(parents=True)
        for mode in range(MODES):
            for index in range(2):
                p=writer/'Saved/Highwater'/f'Copy-{mode}-0-{index}.bin'
                create(stage/f'mode{mode}_{index}.dat',p.read_bytes())
    isolated(folder,'Recovery',ROOT,['-FluxTrial','-FluxUpgrade','-FluxCopies'],assign)
    require(sha(ROOT/DLL)==build and banks==oldbytes(parent),'build or fixtures changed')
    create(folder/'Upgrade.json',encode(report(folder)))

def report(folder):
    parent=prior(folder)
    origin=json.loads(checked_file(parent,parent/'origin.json').read_text('ascii'))
    require(origin['old']==ARCHIVE and sha(parent/'Old'/PROBE)==origin['test'],'wrong writer')
    banks=oldbytes(parent)
    cases={tag:results(parent if tag=='Writer' else folder,tag,n) for tag,n in [('Writer',60),('Paired',60),('First',30),('Latest',30)]}
    out=logtext(folder,'Recovery')
    receipt=re.findall(r'FluxUpgrade complete PASS copies=1 modes=3 slots=6 propertyComparisons=(\d+) recoveries=3\b',out)
    require(len(receipt)==1 and int(receipt[0])>1000,'incomplete cross-version fallback checks')
    for i in range(2):
        for m in range(MODES):
            p=checked_file(folder,folder/f'Recovery/Saved/Compatibility/mode{m}_{i}.dat')
            require(sha(p)==banks[f'Copy-{m}-0-{i}.bin'],'changed recovery sample')
    require(min((folder/f'{tag}.log').stat().st_mtime_ns for tag in [*cases,'Recovery'] if tag!='Writer')
              >= (ROOT/DLL).stat().st_mtime_ns,'newer Editor present')
    return dict(previous=ARCHIVE,writer=origin['test'],editorSha256=sha(ROOT/DLL),
                cases=cases,files=banks,comparisons=int(receipt[0]),recoveries=3,log=sha(folder/'Recovery.log'))

def review(folder):
    checked_dir(folder)
    record=report(folder)
    require(checked_file(folder,folder/'Upgrade.json').read_bytes()==encode(record),'report mismatch')
    print('PASS 30 synthetic Highwater profiles, both revisions, 90 reader tests and 3 torn-write checks.')
    return record

def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--build',action='store_true')
    cli.add_argument('--run',action='store_true')
    cli.add_argument('--check',action='store_true')
    cli.add_argument('--out',type=Path,required=True)
    cli.add_argument('--writer',type=Path,help='previously successful archived writer directory')
    a=cli.parse_args()
    if not (a.build or a.run or a.check) or a.check and (a.run or a.build):cli.error('Use --build, --run, both or --check alone.')
    work=checked_dir(ROOT/a.out)
    if a.writer:
        if not a.run or a.build:cli.error('Use --writer with --run only.')
        reference(work,checked_dir(ROOT/a.writer))
    if a.build:
        stage(work)
        compile_old(work)
    if a.run:trial(work)
    if a.run or a.check:review(work)

if __name__=='__main__':main()
