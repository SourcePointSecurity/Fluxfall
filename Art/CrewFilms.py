"""Verify or rebuild the small muted pilot videos used by crew_planner.py."""
import argparse,base64,hashlib,json,os,shutil,struct,subprocess
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
ROOT=Path(__file__).resolve().parents[1]
CACHE=ROOT/'Saved'/'CrewFilms'
PAGE=ROOT/'Previews'/'Crew.html'
SCHEMA=2
def film(i):
    return ROOT/'Content'/'Reels'/f'pilot{i:02}.ffr'
def unpack(i):
    src=film(i);blob=src.read_bytes()
    tag,w,h,hz,n=struct.unpack_from('<5I',blob)
    if tag not in (0x314c5246,0x324c5246) or w*9!=h*16 or hz!=18 or n!=84:
        raise ValueError(f'Unrecognized {src} {w}x{h}, {n} frames at {hz}')
    offset=20+4*n
    sizes=struct.unpack_from(f'<{n}I',blob,20)
    if offset+sum(sizes)+(4 if tag==0x324c5246 else 0)!=len(blob):raise ValueError(src)
    return blob[offset:offset+sum(sizes)],hashlib.sha256(blob).hexdigest(),n,hz
def read_page(path=PAGE):
    if not path.exists():return []
    raw=path.read_text(encoding='utf8')
    marker='id="pilotFilms">'
    return json.loads(raw.split(marker,1)[1].split('</script>',1)[0]) if marker in raw else []
def table(count=48,path=PAGE,install=False):
    old=read_page(path)
    result=[]
    for i in range(count):
        source=hashlib.sha256(film(i).read_bytes()).hexdigest()
        meta=CACHE/f'pilot{i:02}.json'
        entry=json.loads(meta.read_text('ascii')) if meta.exists() else None
        if not entry or entry[0]!=SCHEMA or entry[1]!=source:
            entry=old[i] if i<len(old) else None
        if not entry or entry[0]!=SCHEMA or entry[1]!=source:
            raise RuntimeError('Missing or stale pilot %02d. Run Art/CrewFilms.py --build --encoder PATH_TO_FFMPEG.'%i)
        clip=path.parent/'CrewMedia'/f'pilot{i:02}.mp4'
        name='CrewMedia/'+clip.name
        if entry[3].startswith('CrewMedia/'):
            assert entry[3]==name
            data=clip.read_bytes()
        else:
            data=base64.b64decode(entry[3],validate=True)
        if data[4:8]!=b'ftyp' or len(data)<20000 or hashlib.sha256(data).hexdigest()!=entry[2]:
            raise ValueError(f'Invalid offline footage {i}')
        if install:
            clip.parent.mkdir(exist_ok=True)
            if not clip.exists() or clip.read_bytes()!=data:clip.write_bytes(data)
        elif hashlib.sha256(clip.read_bytes()).hexdigest()!=entry[2]:
            raise ValueError(f'Outdated playback of pilot {i}')
        result.append(entry[:3]+[name])
    if len(set(x[2] for x in result))!=count:raise ValueError('Repeated operator preview')
    return result
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--build',action='store_true')
    ap.add_argument('--decode',action='store_true')
    ap.add_argument('--encoder',default='ffmpeg')
    ap.add_argument('--page',type=Path,default=PAGE)
    args=ap.parse_args()
    exe=shutil.which(args.encoder)
    if (args.build or args.decode) and not exe:ap.error('Choose a local FFmpeg installation with --encoder.')
    cfg=[exe,'-hide_banner','-loglevel','error','-nostdin','-threads','1']
    def check(payload,n):
        p=subprocess.run(cfg+['-i','pipe:0','-map','0:v:0','-pix_fmt','gray','-vf','scale=64:36','-threads','1','-f','rawvideo','pipe:1'],
                         check=True,input=payload,capture_output=True,timeout=65)
        if len(p.stdout)!=n*2304:raise ValueError('Incorrect duration')
        frames=[p.stdout[j:j+2304] for j in range(0,len(p.stdout),2304)]
        if len(set(frames))<n//2 or min(max(f)-min(f) for f in frames)<30:raise ValueError('Frozen or dark preview')
    def encode(i):
        frames,key,n,hz=unpack(i)
        dest=CACHE/f'pilot{i:02}.json'
        if dest.exists() and json.loads(dest.read_text('ascii'))[:2]==[SCHEMA,key]:return
        output=CACHE/f'pilot{i:02}.tmp.mp4'
        subprocess.run(cfg+['-y','-f','mjpeg','-framerate',str(hz),'-i','pipe:0','-an','-vf','scale=960:540:flags=lanczos,setsar=1',
                         '-c:v','libx264','-threads','1','-pix_fmt','yuv420p','-crf','22','-preset','fast','-g','18','-movflags','+faststart',str(output)],
                         check=True,input=frames,timeout=150)
        payload=output.read_bytes()
        check(payload,n)
        entry=[SCHEMA,key,hashlib.sha256(payload).hexdigest(),base64.b64encode(payload).decode('ascii')]
        tmp=dest.with_suffix('.tmp')
        tmp.write_text(json.dumps(entry,separators=(',',':')),encoding='ascii')
        os.replace(tmp,dest)
        output.unlink()
    if args.build:
        CACHE.mkdir(parents=True,exist_ok=True)
        with ThreadPoolExecutor(2) as pool:list(pool.map(encode,range(48)))
    result=table(48,args.page,args.build)
    if not args.build and read_page(args.page)!=result:raise ValueError('Stale embedded pilot footage')
    if args.decode and not args.build:
        for item in result:check((args.page.parent/item[3]).read_bytes(),84)
    print('CrewFilms verified',len(result),'different operator films,',84*len(result),'frames,',sum((args.page.parent/a[3]).stat().st_size for a in result),'encoded bytes')
if __name__=='__main__':main()
