"""Build and verify the companion planner's silent films from real Unreal replays.

python -B Rounds/PartnerFilms.py --build --encoder <path to ffmpeg>
python -B Rounds/PartnerFilms.py --decode --encoder <path to ffmpeg>
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import argparse
import hashlib
import json
import os
import shutil
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
MEDIA = ROOT/'Previews'/'PartnerMedia'
CATALOGUE = 'Matches.json'
RATE, FRAMES = 18, 84
KEYS = tuple(f'{group}{i:02d}' for group,n in (('pet',20),('spell',8)) for i in range(n))


def require(good, reason):
    if not good:
        raise ValueError(reason)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def source(root,key):
    source = root/'Content'/'Reels'/(key+'.ffr')
    raw = source.read_bytes()
    tag, w, h, rate, count = struct.unpack_from('<5I',raw)
    require(tag in (0x314c5246,0x324c5246) and (w,h,rate,count)==(1280,720,RATE,FRAMES),key+' source')
    sizes = struct.unpack_from('<84I',raw,20)
    pos = 20+4*count
    start = pos
    for size in sizes:
        require(128<size<=524288 and raw[pos:pos+2]==b'\xff\xd8' and raw[pos+size-2:pos+size]==b'\xff\xd9',key+' packet')
        pos+=size
    require(pos+(4 if tag==0x324c5246 else 0)==len(raw),key+' length')
    return raw[start:pos],sha(raw)


def partner_files(folder,project=None):
    meta = folder/CATALOGUE
    files = [meta]+[folder/(key+'.mp4') for key in KEYS]
    require(set(folder.iterdir())==set(files) and all(p.is_file() and not p.is_symlink() for p in files),'Partner footage set')
    catalogue = json.loads(meta.read_text('utf8'))
    require(list(catalogue)==list(KEYS),'Clip order or keys')
    fingerprints = set()
    for key,p in zip(KEYS,files[1:]):
        entry = catalogue[key]
        if project is not None:
            require(entry['source']==source(project,key)[1],key+' stale source')
        data=p.read_bytes()
        require(data[4:8]==b'ftyp' and 20000<len(data)<=12*1024**2 and b'soun' not in data[:2048],key+' muted video')
        digest=sha(data)
        require(digest not in fingerprints and entry['sha256']==digest,key+' repeated or corrupt')
        require(entry['frames']==FRAMES and entry['fps']==RATE,key+' timing')
        fingerprints.add(digest)
    return files


def validate(ffmpeg,p):
    decoded=subprocess.run(ffmpeg+['-i',str(p),'-map','0:v:0','-vf','scale=64:36','-pix_fmt','gray','-threads','1',
                                 '-f','rawvideo','pipe:1'],stdout=subprocess.PIPE,check=True,timeout=90).stdout
    require(len(decoded)==2304*FRAMES,p.name+' duration')
    frames=[decoded[i:i+2304] for i in range(0,len(decoded),2304)]
    require(len(set(frames))>=FRAMES*3//4 and min(max(a)-min(a) for a in frames)>32,p.name+' blank or frozen')


def build(ffmpeg):
    MEDIA.mkdir(exist_ok=True)
    require(not MEDIA.is_symlink() and MEDIA.resolve()==MEDIA,'Output directory must be local')
    with tempfile.TemporaryDirectory(dir=ROOT/'Saved',prefix='PartnerMedia-') as workspace:
        target=Path(workspace)

        def encode(key):
            data,signature=source(ROOT,key)
            path=target/(key+'.mp4')
            subprocess.run(ffmpeg+['-f','mjpeg','-framerate',str(RATE),'-i','pipe:0','-an','-vf','setsar=1',
                           '-c:v','libx264','-threads','1','-pix_fmt','yuv420p','-crf','22','-preset','fast',
                           '-g',str(RATE),'-movflags','+faststart',str(path)],input=data,check=True,timeout=150)
            validate(ffmpeg,path)
            return {'frames':FRAMES,'fps':RATE,'source':signature,'sha256':sha(path.read_bytes())}

        with ThreadPoolExecutor(2) as pool:
            index=dict(zip(KEYS,pool.map(encode,KEYS)))
        (target/CATALOGUE).write_text(json.dumps(index,indent=2)+'\n',encoding='utf8')
        files=partner_files(target,ROOT)
        for p in files[1:]+files[:1]:
            os.replace(p,MEDIA/p.name)


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--build',action='store_true')
    cli.add_argument('--decode',action='store_true')
    cli.add_argument('--encoder',default='ffmpeg')
    args=cli.parse_args()
    exe=shutil.which(args.encoder)
    if (args.build or args.decode) and not exe:
        cli.error('Use --encoder to select a local FFmpeg with H.264 support')
    ffmpeg=[exe,'-hide_banner','-loglevel','error','-threads','1','-nostdin']
    if args.build:
        build(ffmpeg)
    files=partner_files(MEDIA,ROOT)
    if args.decode and not args.build:
        for clip in files[1:]:
            validate(ffmpeg,clip)
    print('PartnerFilms PASS',len(files)-1,'clips',len(KEYS)*FRAMES,'frames',sum(f.stat().st_size for f in files),'bytes')


if __name__=='__main__':
    main()
