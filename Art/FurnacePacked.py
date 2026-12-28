"""Audit the packed records and verify the generated pose header against the Blender inputs."""
import re,sys
from pathlib import Path
sys.dont_write_bytecode=True
from FurnaceMotion import *
build()
src=HERE.parent/'Source/Flux'
text=(src/'FurnaceMotion.inl').read_text()
legacy=(src/'AfterimageMotion.inl')
if not legacy.exists():legacy=HERE.parents[2]/'Launch/Runtime/Source/Flux/AfterimageMotion.inl'
if legacy.exists():
    parentdata=re.search(r'Parents\[\] = \{(.+?)\}',legacy.read_text())[1]
    assert tuple(map(int,parentdata.split(',')))==parents
for i in range(2):
    for j in range(18):
        assert 'TEXT("'+key(i,j)+'")' in text
    for m in range(3):
        label='FoundryRig%d%d'%(i,m)
        block=text.split(' '+label+'[] = {')[1].split('};')[0]
        raw=list(map(int,re.findall('-?[0-9]+',block)))
        assert raw==[v for poses in keys(i,m)for p in poses for v in p]
        assert len(raw)==steps[m]*18*7
        assert '{'+label+','+str(steps[m])+','+str(durations[m])+'f}' in text
        for a,b in zip(raw[3::7],raw[4::7]):
            assert abs(a)<=32767 and abs(b)<=32767
        a=world(sample(i,m,0));b=world(sample(i,m,.295/durations[m]))
        assert dot(sub(a[10][0],b[10][0]),sub(a[10][0],b[10][0]))>1
count=0
for name,prims in models.items():
    palette=colors(themeof(name))
    props=name.startswith('furnace_')
    with (OUT/(name+'.tri')).open('rt')as f:
        for line,(mat,a,b,c) in zip(f,tris(prims),strict=True):
            row=line.split()
            assert bytes(map(int,row[:3])).hex()==palette[mat]
            assert max(abs(p-float(v))for p,v in zip(a+b+c,row[3:],strict=True))<(.00051 if props else .000051)
            if props:assert (row[0]=='255')==(mat=='pulse')
            else:assert (palette[mat] in ('ffd470','96ffe0'))==(mat=='lamp')
            count+=1
print(len(models),'meshes,',count,'triangles,',sum(steps)*2*18,'joint keys checked')

