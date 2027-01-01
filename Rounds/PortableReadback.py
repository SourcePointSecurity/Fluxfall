"""Reopen the same Blender assets that will be written to the source archive.

Only --run starts Blender. Other operations are read-only. A new staging area
is populated under Saved and checked before its disposable files are released.
The source scene and the portable scene may differ in local file history.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from zipfile import ZipFile

import BundleSource as source

ROOT=source.ROOT
SAVED=ROOT/'Saved'
SUFFIXES={'.blend','.tga','.jpg','.jpeg','.png','.exr','.tif','.tiff','.hdr','.bmp','.webp'}
AUDIT=ROOT/'Art/CheckScenes.py'
INDEX=Path(__file__).with_suffix('.json')


def check(value,error):
    if not value:raise ValueError(error)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def named(files):
    return {n:f for n,f in files.items() if n.startswith('Art/') and f.suffix.lower() in SUFFIXES}


def encode(value):
    return (json.dumps(value,sort_keys=True,indent=2,ensure_ascii=True,allow_nan=False)+'\n').encode('ascii')


def matrix(items, stage=None):
    results={}
    for n,f in sorted(items.items()):
        payload=source.portable_bytes(n,f)
        if payload is None:payload=f.read_bytes()
        if stage:
            output=stage/n
            check(not output.exists() and output.resolve().is_relative_to(stage),'unexpected input path')
            output.parent.mkdir(exist_ok=True,parents=True)
            with output.open('xb') as target:target.write(payload)
        results[n]=digest(payload)
    return results


def inspect(blender):
    check(blender.name.lower() in ('blender','blender.exe') and blender.is_file(),'choose installed Blender')
    check(SAVED.resolve()==SAVED and SAVED.is_dir(),'expected project Saved directory')
    items=named(source.enumerate_files())
    count=sum(f.suffix.lower()=='.blend' for f in items.values())
    check(count>=214 and shutil.disk_usage(SAVED).free>sum(x.stat().st_size for x in items.values())+(5<<30),
          'incomplete source or insufficient scratch space')
    print('Staging',count,'scenes and',len(items)-count,'art resources',flush=True)
    # A clean tree prevents Blender from finding dependencies via the working copy.
    with tempfile.TemporaryDirectory(dir=SAVED,prefix='ArtReadback-') as name:
        stage=Path(name)
        check(stage.resolve()==stage and stage.parent==SAVED and stage.name.startswith('ArtReadback-')
              and not list(stage.iterdir()),'unsafe staging path')
        table=matrix(items, stage)
        checker=stage/'Art'/AUDIT.name
        with checker.open('xb') as file:file.write(AUDIT.read_bytes())
        log=stage/'Result.txt'
        print('Opening scene copies in Blender background mode',flush=True)
        with log.open('xb') as f:
            result=subprocess.run([str(blender),'--background','--factory-startup','--disable-autoexec',
                    '--threads','1','--python-exit-code','1','--python',str(checker),'--','--thorough'],
                    cwd=stage,stdin=subprocess.DEVNULL,stdout=f,stderr=subprocess.STDOUT,timeout=5400,
                    creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
        lines=log.read_text('utf8',errors='replace').splitlines()
        for line in lines:
            if line.startswith(('Opened ','Scene issue','Scene inventory','PASS All saved','Blender 5.')):
                print(line[:255],flush=True)
        if result.returncode:
            print('\n'.join(lines[-18:]))
            raise RuntimeError('Could not reopen the complete scene library')
        hits=[json.loads(v[12:]) for v in lines if v.startswith('FLUX_SCENES ')]
        check(len(hits)==1 and hits[0]['files']==count,'missing inventory')
        check(all((stage/n).is_file() and digest((stage/n).read_bytes())==value for n,value in table.items()),
              'portable scene or image changed in Blender')
        check(digest(checker.read_bytes())==digest(AUDIT.read_bytes()),'checker changed')
        check(stage.resolve()==stage and stage.parent==SAVED and not any(f.is_symlink() or
              getattr(f.stat(),'st_file_attributes',0)&0x400 for f in stage.rglob('*')),'unexpected staging link')
        versions=[s for s in lines if re.match(r'^Blender 5\.3\.\d+',s)]
        check(versions,'no Blender version')
        version=versions[-1].split()[1]
    check(not stage.exists() and matrix(items)==table,'source selection changed')
    return dict(blender=version,checkerSha256=digest(AUDIT.read_bytes()),counts=hits[0],files=table)


def assess(record,items=None,archive=None):
    if items is None:items=named(source.enumerate_files())
    check(digest(AUDIT.read_bytes())==record['checkerSha256'],'stale scene checker')
    t=record['counts']
    check(set(items)==set(record['files']) and t['files']==sum(f.suffix.lower()=='.blend' for f in items.values()),
          'unexpected Blender manifest')
    check(t['files']>=214 and t['keys']>0 and t['curve_samples']==3*t['fcurves'] and t['uv_corners']>0 and
          t['matched_textures']>0 and all(v>0 for v in t.values()),'incomplete art evidence')
    if archive:
        with ZipFile(archive) as z:
            for n,h in record['files'].items():
                check(digest(z.read(n))==h,'source ZIP differs from reopened art '+n)
            check(z.read(INDEX.relative_to(ROOT).as_posix())==encode(record) and z.read('Art/CheckScenes.py')==AUDIT.read_bytes(),
                  'different archive checker or manifest')
    else:
        check(matrix(items)==record['files'],'art changed since Blender inspection')
    print('PASS',t['files'],'portable scenes,',t['uv_corners'],'mapped corners,',t['keys'],'keys,',
          t['curve_samples'],'curve evaluations',flush=True)


def review(items=None,archive=None):
    raw=INDEX.read_bytes()
    record=json.loads(raw)
    check(raw==encode(record),'modified inventory')
    assess(record,items,archive)
    return record


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    action=cli.add_mutually_exclusive_group()
    action.add_argument('--run',metavar='BLENDER',type=Path)
    action.add_argument('--archive',type=Path,help='Verify the portable art directly from an existing source archive')
    cfg=cli.parse_args()
    if cfg.run:
        data=inspect(cfg.run.resolve(strict=True))
        assess(data)
        pending=INDEX.with_suffix('.json.new')
        with pending.open('xb') as out:out.write(encode(data))
        pending.replace(INDEX)
    else:review(archive=cfg.archive)
