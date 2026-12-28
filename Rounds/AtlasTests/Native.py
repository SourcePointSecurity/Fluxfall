"""Portable Atlas studio sampler and geometry checks."""
from pathlib import Path
import os, re, subprocess, sys
here=Path(__file__).resolve().parent
out=here/'Checks'
src=here/'Runtime/Source/Flux'
shared=here.parents[2]/'Source/Flux'
env={k:v for k,v in os.environ.items() if k.upper() not in ('CL','_CL_','LINK','_LINK_')}
env.update(TEMP=str(out),TMP=str(out),VSLANG='1033')
if sys.platform=='win32':
    vc=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
    setup=subprocess.run('call "'+str(vc)+'" >nul && set',shell=True,env=env,cwd=out,stdout=subprocess.PIPE,check=True)
    for s in setup.stdout.decode('mbcs',errors='replace').splitlines():
        k,sep,v=s.partition('=')
        if sep and k:env[k.upper()]=v
    cl=Path(env['VCTOOLSINSTALLDIR'])/'bin/Hostx64/x64/cl.exe'
    cmd=[str(cl),'/nologo','/std:c++20','/EHsc','/W4','/WX','/O2','/utf-8','/D_CRT_SECURE_NO_WARNINGS',
         '/I'+str(src),('/I' if sys.platform=='win32' else '-I')+str(shared),str(here/'Art/Atlas/Sample.cpp'),'/Fe:Sample.exe','/link','/INCREMENTAL:NO']
else:
    cmd=['c++','-std=c++20','-O2','-Wall','-Wextra','-Werror','-I'+str(src),('/I' if sys.platform=='win32' else '-I')+str(shared),str(here/'Art/Atlas/Sample.cpp'),'-o','Sample.exe']

import zlib
subprocess.run(cmd,cwd=out,env=env,check=True)
poses=subprocess.check_output([str(out/'Sample.exe')],cwd=out).replace(b'\r',b'')
(out/'Motion.csv').write_bytes(poses)
stroke=here/'Art/Atlas/Motion.z'
if '--publish' in sys.argv:stroke.write_bytes(zlib.compress(poses,9))
assert zlib.decompress(stroke.read_bytes())==poses
print('PASS',len(poses.splitlines())-1,'native pose records')

def native(name,args=[]):
    command=[s.replace(str(here/'Art/Atlas/Sample.cpp'),str(out/(name+'.cpp'))).replace('Sample.exe',name+'.exe') for s in cmd]
    subprocess.run(command,cwd=out,env=env,check=True)
    report=subprocess.run([str(out/(name+'.exe')),*args],cwd=out,env=env,stdout=subprocess.PIPE)
    (out/(name+'.txt')).write_bytes(report.stdout.replace(b'\r',b''))
    print(report.stdout.decode().strip())
    report.check_returncode()
native('Probe')

if '--bounds' in sys.argv:
    subprocess.run([sys.executable,'-B','Geometry.py'],cwd=out,check=True)
    native('Envelope')

if '--views' in sys.argv:
    text=zlib.decompress((out/'AllAngles.z').read_bytes()).decode('ascii')
    stamps=[]
    for sector in text.split('W ')[1:]:
        w,s,c,d,m=sector.split('\n',1)[0].strip().split()
        stamps.append(' '.join([w,c,d,m]))
    (out/'Sectors.txt').write_bytes(('\n'.join(stamps)+'\n').encode('ascii'))
    native('Views')

if '--surface' in sys.argv:
    import json
    catalog=(src/'AtlasCatalog.h').read_text('utf8')
    def table(label):
        section=catalog.split(label+'[]={\n')[1].split('\n};')[0]
        return json.loads('['+section.replace('{','[').replace('}',']').rstrip(',')+']')
    guides=table('Edges')
    spring=[]
    for first,count,width,kind,phase,*_ in table('HearthriftAir'):
        if kind!=2:continue
        firstrow=[component for point in guides[first] for component in point]
        spring.append(' '.join(map(str,[phase,width,count,*firstrow])))
    assert len(spring)==3
    jobs=json.loads((here/'Art/Atlas/Catalog.json').read_text('utf8'))
    for zone,region in jobs.items():
        for slot,item in enumerate(region['parts']):
            spring.append(' '.join(map(str,[zone,slot,item['name'],item['faces']])))
    (out/'Headwaters.txt').write_bytes(('\n'.join(spring)+'\n').encode('ascii'))
    native('Surface')

if '--ridge' in sys.argv:
    native('Ridge')
