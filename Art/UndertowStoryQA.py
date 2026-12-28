"""Portable bounds, topology and finishes. Blender additionally checks attachment at triangle level."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from UndertowStories import *
from UndertowPlanes import check as planes
from UndertowQA import read
def inspect(strict):
    build_stories()
    errors=0
    for key,parts in models.items():
        if 'bpy' in sys.modules:
            import UndertowContact as contacts
            islands=sorted(contacts.groups(parts),key=len,reverse=True)
            if len(islands)>1:
                print(key,'floating',len(islands)-1)
                for g in islands[1:]:
                    tag,m,vs,_=g[0]
                    print('  ',tag,m,tuple(round(sum(q)/len(q)) for q in zip(*vs)),len(g))
                errors+=1
        overlaps=planes(parts)
        if overlaps:
            errors+=1
            print(key,'coincident',[(k,round(v)) for k,v in overlaps.most_common(6)])
        for tag,m,verts,faces in parts:
            bad=[v for v in verts if not (0<=v[0]<=95 and abs(v[1])<=308 and 0<=v[2]<=365)]
            if bad:
                print('bound',key,tag,m,tuple(round(q,2) for q in bad[0]));errors+=1
        if strict:
            rows=read(key)
            assert len(rows)<=2200 and len({c for c,*_ in rows})<=6
            assert {c for c,*_ in rows if c[0]==255}=={(255,250,255)}
            assert min(v[0] for _,*tri in rows for v in tri)==0
    if strict:
        assert errors==0,errors
        print('PASS | story series')
if __name__=='__main__':
    if 'bpy' not in sys.modules:
        try:import bpy
        except ImportError:pass
    inspect('--strict' in sys.argv)
