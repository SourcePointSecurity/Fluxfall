"""Turn original in-game takes into seekable, offline previews. No game or network required."""
import argparse, base64, concurrent.futures, hashlib, json, math, re, shutil, struct, subprocess, zlib
from pathlib import Path
import StageReels
root=Path(__file__).resolve().parents[1]
media=root/'Previews'/'ClassesMedia'
kinds=('path','form','skill','echo','power')
def rehearsal_check(page,project):
    """Cross-check live library entries and the embedded, local-only renderer."""
    body=page.read_text(encoding='utf8')
    prefix='<script>const data='
    if body.count(prefix)!=1:raise ValueError('Missing class catalog')
    data,end=json.JSONDecoder().raw_decode(body,body.index(prefix)+len(prefix))
    if not body.startswith(';</script>',end):raise ValueError('Unexpected class catalog suffix')
    studio=data['studio']
    if (studio['original'],studio['frames'],studio['hz'],studio['cue'])!=(StageReels.LAYOUT['power'],84,18,45):
        raise ValueError('Incorrect rehearsal timing')
    raw=(project/'Source/Flux/SignatureMoments.h').read_text(encoding='utf-8-sig')
    stamp='#include "VocationSeasMoments.inl"'
    if raw.count(stamp)!=1:raise ValueError('Missing High Seas signature index')
    raw=raw.replace(stamp,(project/'Source/Flux/VocationSeasMoments.inl').read_text(encoding='utf-8-sig'))
    entries=re.findall(r'[{]FluxClasses::(\w+),(\d+),("[^"]+")\}',raw)
    roles=data['roles']
    if len(entries)!=120 or len(set(r[0] for r in entries))!=120 or len(roles)!=len(entries):raise ValueError('Incomplete signature library')
    keys=0
    for i,(role,(name,frame,label)) in enumerate(zip(roles,entries)):
        if name!=role['name'] or role['highlight']!=dict(frame=int(frame),caption=json.loads(label)):
            raise ValueError('Incorrect signature highlight '+name)
        if i<studio['original']:continue
        if int(frame)!=studio['cue'] or role['chain']['prompt']!=json.loads(label):
            raise ValueError('Incorrect transformation '+name)
        if len(role['nodes'])!=18 or len(role['lanes'])!=3:raise ValueError('Incomplete skill tree '+name)
        keys+=1+len(role['nodes'])
        for j,lane in enumerate(role['lanes']):
            if lane['cast']['id']!=3*i+j or len(lane['forms'])!=2 or len(lane['echoes'])!=5:
                raise ValueError('Incomplete branch '+name)
            follow=lane.get('sequence',[])
            if len(follow)!=(2 if i>=96 else 0) or any(not move['name'] or not move['effect'] for move in follow):
                raise ValueError('Missing follow-up or finisher '+name)
            keys+=1+len(lane['forms'])+len(lane['echoes'])
    if keys!=4171:raise ValueError('Incomplete class rehearsals')
    payload=re.findall(r"const payload='([A-Za-z0-9+/=]+)';",body)
    if len(payload)!=1:raise ValueError('Missing WebAssembly class viewer')
    wasm=base64.b64decode(payload[0],validate=True)
    known=(project/'Art/ClassesCinema.z').read_bytes()
    if (known[:8]!=b'FLC96W1\0' or not wasm.startswith(b'\0asm\x01\0\0\0')
            or hashlib.sha256(wasm).digest()!=known[40:72] or wasm!=zlib.decompress(known[72:])):
        raise ValueError('Mismatched class viewer')
    return [int(frame) for _,frame,_ in entries]

def delivery_files(folder, project=None):
    """Check all offline buttons before bundling, independent of modification times."""
    keys={k for group in kinds for k in StageReels.expected(group)}
    manifest=folder/'cues.js'
    raw=manifest.read_text(encoding='utf8')
    if not raw.startswith('window.FluxCues=') or not raw.strip().endswith(';'):
        raise ValueError('Invalid class replay index')
    cues=json.loads(raw.split('=',1)[1].strip()[:-1])
    if set(cues)!=keys:raise ValueError('Class replay index differs from catalog')
    found={p.name for p in folder.iterdir()}
    if found!={k+'.mp4' for k in keys}|{'cues.js'}:
        raise ValueError('Class replay files do not match planner')
    files=[manifest]
    if project:
        page=folder.parent/'Classes.html'
        # A media-only parity run can target an isolated directory of films.
        moments=rehearsal_check(page if page.is_file() else project/'Previews/Classes.html',project)
    for key in sorted(keys):
        file=folder/(key+'.mp4')
        with file.open('rb') as f: valid=b'ftyp' in f.read(36)
        if not valid or file.stat().st_size<=2400 or not math.isfinite(cues[key]) or not 0<cues[key]<24:
            raise ValueError('Invalid class replay '+key)
        if project:
            # A playable clip with an outdated index can still seek to a
            # different action. Match the actual frame used by the game.
            with (project/'Content/Reels'/(key+'.ffr')).open('rb') as f:
                tag,w,h,hz,n=struct.unpack('<5I',f.read(20))
                f.seek(-4,2)
                marker=struct.unpack('<I',f.read(4))[0]
            if tag!=0x324c5246 or not 6<=hz<=30 or not marker<n-1:
                raise ValueError('Missing or invalid action marker '+key)
            if key.startswith('power') and moments[int(key[5:])]!=marker+1:
                raise ValueError('Incorrect signature highlight '+key)
            if cues[key]!=round((marker+1.1)/hz,5):
                raise ValueError('Browser and game highlight disagree for '+key)
        files.append(file)
    return files

def describe(path):
    data=path.read_bytes()
    tag,w,h,hz,n=struct.unpack_from('<5I',data)
    if tag not in (0x314c5246,0x324c5246) or w*9!=h*16 or hz<6 or hz>30 or not 2<=n<=140:
        raise ValueError(str(path))
    if tag==0x324c5246:
        cue=struct.unpack_from('<I',data,len(data)-4)[0]
        if cue>=n: raise ValueError('out of bounds cue')
        data=data[:-4]
    else:raise ValueError('missing marker '+path.name)
    sizes=struct.unpack_from('<'+str(n)+'I',data,20)
    start=20+4*n
    if start+sum(sizes)!=len(data):raise ValueError('truncated frames '+path.name)
    # Seek to the first settled image at the cue, matching Unreal's
    # min(Cue+1,Count-1) convention. Stay inside that frame's interval.
    return data[start:],n,hz,round((min(cue+1,n-1)+.1)/hz,5)
def run(args):
    src=root/'Content'/'Reels'
    media.mkdir(exist_ok=True)
    ff=shutil.which(args.encoder)
    if not ff and not args.check:raise RuntimeError('Point --encoder to the local ffmpeg executable.')
    def encode(key):
        reel=src/(key+'.ffr')
        film=media/(key+'.mp4')
        if not reel.exists():
            if args.partial:return
            raise FileNotFoundError(reel)
        data,n,hz,cue=describe(reel)
        current=film.exists() and film.stat().st_mtime_ns>=reel.stat().st_mtime_ns and film.stat().st_size>2400
        if args.check and not current:raise ValueError('missing or outdated '+key)
        tmp=film.with_suffix('.stage.mp4')
        if not current:
            cmd=[ff,'-hide_banner','-loglevel','error','-nostdin','-threads','1','-y','-f','mjpeg','-framerate',str(hz),'-i','pipe:0','-an','-map_metadata','-1','-vf','scale=in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p','-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709','-movflags','+faststart','-c:v','libx264','-preset','fast','-g',str(hz),'-crf','19','-threads','2',str(tmp)]
            subprocess.run(cmd,check=True,input=data,timeout=90)
        if not current or args.decode:
            if not ff:raise ValueError('Decode checks need FFmpeg.')
            result=subprocess.run([ff,'-loglevel','error','-xerror','-threads','1','-i',str(film if current else tmp),'-an','-f','framemd5','-'],check=True,capture_output=True,timeout=90)
            decoded=[line for line in result.stdout.splitlines() if line and not line.startswith(b'#')]
            if len(decoded)!=n or len({line.split(b',')[-1] for line in decoded})<n//2:raise ValueError(key+' decode or motion')
        if not current:tmp.replace(film)
        with film.open('rb') as stream:
            if b'ftyp' not in stream.read(36):raise ValueError(key+' mp4')
        return key,n,cue,film.stat().st_size
    keys=[key for group in args.only for key in StageReels.expected(group)]
    # Prioritize the three buttons on the Paladin page, then the other actions.
    keys.sort(key=lambda k: 0 if k in ('path09','path10','path11') else 1)
    cues={};frames=total=0
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for line in pool.map(encode,keys):
            if not line:continue
            key,n,cue,size=line;cues[key]=cue;total+=size;frames+=n
            if len(cues)%50==0:print('verified',len(cues),key,flush=True)
    filename=media/'cues.js'
    if args.check:
        if filename.is_file():
            installed=json.loads(filename.read_text('utf8').split('=',1)[1].strip().rstrip(';'))
            assert all(installed.get(k)==v for k,v in cues.items())
        else:raise FileNotFoundError(filename)
    else:
        if filename.exists() and args.only!=list(kinds):
            prior=json.loads(filename.read_text('utf8').split('=',1)[1].strip().rstrip(';'))
            prior.update(cues);cues=prior
        stage=filename.with_suffix('.stage.js')
        stage.write_text('window.FluxCues='+json.dumps(cues,sort_keys=True,separators=(',',':'))+';\n',encoding='utf8')
        stage.replace(filename)
    if not args.partial and set(args.only)==set(kinds):
        delivery_files(media,root if args.check else None)
        if args.check:print('Classes rehearsals PASS 4171 embedded actions')
    print('Classes media PASS',len(cues),'clips',frames,'frames',round(total/1048576,2),'MiB')
if __name__=='__main__':
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('--encoder',default='ffmpeg')
    a.add_argument('--jobs',type=int,choices=range(1,5),default=2)
    a.add_argument('--only',nargs='+',choices=kinds,default=list(kinds))
    a.add_argument('--check',action='store_true')
    a.add_argument('--decode',action='store_true')
    a.add_argument('--partial',action='store_true')
    run(a.parse_args())
