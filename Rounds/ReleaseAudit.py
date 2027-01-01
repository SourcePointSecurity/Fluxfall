"""Verify the source or Windows ZIP and optionally unpack an exact copy.

Run in the project root. No game executable is started. For example,
python -B Rounds/ReleaseAudit.py source --extract Saved/CleanRoom
python -B Rounds/ReleaseAudit.py windows --extract Saved/InstallCheck
An extraction destination must be new and inside Saved.
"""
from pathlib import Path, PurePosixPath
import argparse
import hashlib
import re
import stat
import zipfile

from Editions import EDITION, VERSION
from BundleSource import enumerate_files, check_files, portable_bytes, project_file
from BundleWindows import collect, digest, check_target, require, MANIFEST
from CheckDelivery import artwork, verify

ROOT = Path(__file__).resolve().parents[1]
BLOCK = 1024 * 1024


def check_name(key):
    p = PurePosixPath(key)
    require(key and key == p.as_posix() and not p.is_absolute() and '..' not in p.parts, key)
    require(not any(c in key for c in '\r\n\\:') and not any(s.endswith((' ', '.')) for s in p.parts), key)
    require(not any(s.casefold() in {'.git','savegames','saved','__pycache__','intermediate'} for s in p.parts), key)
    require(p.suffix.lower() not in {'.pdb','.sav','.log','.tmp','.dmp','.dat','.bak','.obj'}, key)
    return p


def game_version():
    from FarShoreNotes import require_release
    require_release()
    ini = (ROOT/'Config/DefaultGame.ini').read_text(encoding='utf-8-sig')
    rows = re.findall(r'^ProjectVersion=([0-9.]+)$',ini,re.M)
    require(re.fullmatch(r'\d+\.\d+(?:\.\d+)?', VERSION), 'Unexpected version')
    expected = VERSION + '.0' * (3 - VERSION.count('.'))
    require(rows == [expected] and 'ProjectName=Fluxfall' in ini, 'Incorrect project identity')
    readme=project_file(ROOT, 'README.md').read_text(encoding='utf-8-sig').splitlines()
    title = '# Fluxfall ' + VERSION + ' · Far Shore'
    release = (ROOT / ('Fluxfall-' + VERSION + '-Release-Notes.md')).read_text(encoding='utf-8-sig').splitlines()
    require(readme[:1] == [title] and release[:1] == [title], 'README or release notes are from another build')
    require("'Releases/"+EDITION+"'" in (ROOT/'PackageWindows.ps1').read_text(encoding='utf-8-sig'), 'Packaging directory')
    require("Releases\\"+EDITION+"\\Windows" in (ROOT/'VerifyPackage.ps1').read_text(encoding='utf-8-sig'), 'Verifier directory')
    return expected


def snapshot(mode, archive, unpack=None, installed=None):
    expected=game_version()
    stamp=archive.with_suffix('.zip.sha256').read_text(encoding='utf-8-sig').strip()
    require(stamp == digest(archive)+'  '+archive.name, 'ZIP checksum or name differs')
    prefix=''
    if mode=='source':
        files=enumerate_files()
        check_files(files)
    else:
        folder=installed or ROOT/'Releases'/EDITION/'Windows'
        check_target(folder)
        verify(folder)
        files=collect(folder)
        prefix='Fluxfall-'+VERSION+'/'
        require(MANIFEST in files,'Missing installation manifest')
    total=0
    with zipfile.ZipFile(archive) as z:
        rows=z.infolist()
        actual=[item.filename for item in rows]
        require(len({x.casefold() for x in actual})==len(actual), 'Duplicate names')
        require({prefix+name for name in files}==set(actual), 'Snapshot file list differs')
        for item in rows:
            check_name(item.filename)
            require(not item.is_dir() and not stat.S_ISLNK(item.external_attr >> 16),'Expected a regular file')
        if unpack is not None:
            require(unpack.is_relative_to((ROOT/'Saved').resolve()),'Use a fresh folder in Saved')
            unpack.mkdir(exist_ok=False,parents=True)
        for item in rows:
            rel=item.filename[len(prefix):]
            src=files[rel]
            portable = portable_bytes(rel, src) if mode=='source' else None
            if portable is not None:
                wanted=hashlib.sha256(portable).hexdigest()
                size=len(portable)
            else:
                wanted=digest(src)
                size=src.stat().st_size
            require(size==item.file_size,'Size differs for '+rel)
            got=hashlib.sha256()
            target=None
            if unpack is not None:
                target=(unpack/item.filename).resolve()
                require(target.is_relative_to(unpack),item.filename)
                target.parent.mkdir(parents=True,exist_ok=True)
            with z.open(item) as inp:
                out=target.open('xb') if target else None
                try:
                    for chunk in iter(lambda: inp.read(BLOCK),b''):
                        got.update(chunk)
                        if out:out.write(chunk)
                finally:
                    if out:out.close()
            require(got.hexdigest()==wanted,'Changed bytes in '+rel)
            if target is not None:
                require(target.stat().st_size == size and digest(target) == wanted, 'Restored bytes differ for '+rel)
            total+=size
    if unpack is not None:
        base=(unpack/prefix).resolve()
        if mode=='windows':
            check_target(base)
            verify(base)
            artwork(base)
        else:
            for key in ['Source/Flux/Flux.Build.cs','Source/Flux.Target.cs','Config/DefaultGame.ini','Flux.uproject']:
                require((base/key).is_file(),key)
            require(not any((base/k).exists() for k in ['Saved','Binaries','Intermediate']),'Unclean source')
    print('PASS',mode,'version',expected,'edition',EDITION,'files',len(files),'unpacked bytes',total)
    print(stamp)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('kind', choices=('source','windows'))
    parser.add_argument('--archive',type=Path)
    parser.add_argument('--extract',type=Path)
    parser.add_argument('--installed',type=Path)
    args=parser.parse_args()
    suffix='-Windows-x64.zip' if args.kind=='windows' else '-Source.zip'
    src=args.archive or ROOT/('Fluxfall-'+VERSION+suffix)
    snapshot(args.kind,src.resolve(),args.extract.resolve() if args.extract else None,
             args.installed.resolve() if args.installed else None)

