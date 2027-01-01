"""Measure third-person hand contact from all 168 actual first-person grip records.

python -B Rounds/PilotBraceStudy.py
"""
from pathlib import Path
import os,shutil,subprocess,tempfile,re
from VerifyMotion import environment,ROOT

def table():
    src=(ROOT/'Source/Flux/HandRig.cpp').read_text('utf-8-sig')
    data={}
    for row in src.split('FHandAnchor HandAnchors[] = {',1)[1].split('};',1)[0].splitlines():
        if not row.strip():continue
        pose=re.search(r'Rig::(\w+),FVector\(([-.\d, ]+)\).*?//\s*(\d+)',row)
        if not pose:raise ValueError(row)
        kind,rest,i=pose.groups()
        if int(i) in data or kind not in ('Pair','Cradle','Vertical'):raise ValueError(row)
        data[int(i)]=(kind,rest)
    service=re.findall(r'Rig::(Vertical|Cradle),FVector\(([-.\d, ]+)\)',src.split('FHandAnchor ServiceHands[] = {',1)[1].split('};',1)[0])
    if sorted(data)!=list(range(168)) or len(service)!=3:raise ValueError('Missing grip anchors')
    data.update({j+2:row for j,row in enumerate(service)})
    return ',\n'.join('{{'+data[i][1]+'},'+str(int(data[i][0]=='Pair'))+','+str(int(data[i][0]=='Vertical'))+'}' for i in range(168))

def main():
    env=environment()
    with tempfile.TemporaryDirectory(prefix='flux-shoulder-') as name:
        folder=Path(name)
        src=ROOT/'Source/Flux'
        check=ROOT/'Rounds/PilotBraceStudy.cpp'
        (folder/'BraceWrist.inl').write_text(table(),encoding='ascii')
        out=folder/'brace.exe'
        if os.name=='nt':
            cl=shutil.which('cl',path=env.get('PATH',env.get('Path')))
            if not cl:raise RuntimeError('Open a Visual Studio x64 developer shell.')
            cmd=[cl,'/nologo','/std:c++20','/EHsc','/O2','/utf-8','/UNDEBUG','/I'+str(src),'/I'+name,'/Fe:'+str(out),str(check)]
        else:cmd=['c++','-std=c++20','-O2','-UNDEBUG','-I'+str(src),'-I'+name,str(check),'-o',str(out)]
        subprocess.run(cmd,check=True,cwd=folder,env=dict(env,TMP=name,TEMP=name))
        subprocess.run([str(out)],cwd=folder,timeout=300,check=True)

if __name__=='__main__':main()
