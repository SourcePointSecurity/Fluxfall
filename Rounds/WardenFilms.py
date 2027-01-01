"""Create portable warden demos from the game's 72 actual rehearsals.

All clips are silent and local. No runtime media encoder is required.
The package gate compares the originals, encoded clips and source art names.
"""
import csv,hashlib,json,re,shutil,struct,subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
MEDIA=ROOT/'Previews'/'WardenMedia'
WORK=ROOT/'Saved'/'Release14'/'WardenChecks'
PROOFS=ROOT/'Saved'/'Release14'/'HighcourtArtProof'/'HighcourtPortraits'
MANIFEST=ROOT/'Art'/'HighcourtPortraits.tsv'
EARLIER=54
CLIPS=72
PAINTINGS=36
PORTRAITS=54
TOTAL=CLIPS+PORTRAITS
def hashfile(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()
def capture(project,n):
    p=project/'Content'/'Reels'/f'warden{n:02}.ffr'
    blob=p.read_bytes()
    header=struct.unpack_from('<5I',blob)
    if header!=(0x324c5246,1280,720,16,48):
        raise ValueError((p,header))
    lens=struct.unpack_from('<48I',blob,20)
    cue=struct.unpack_from('<I',blob,len(blob)-4)[0]
    if 20+192+sum(lens)+4!=len(blob) or not 0<cue<47:raise ValueError((p,cue))
    return blob[212:-4],hashlib.sha256(blob).hexdigest(),cue
def keyframe(project,n):
    data=(project/'Content'/'Reels'/f'warden{n:02}.ffr').read_bytes()
    sizes=struct.unpack_from('<48I',data,20)
    cue=struct.unpack_from('<I',data,len(data)-4)[0]
    frame=min(47,cue+(7 if n>=EARLIER else 1))
    start=212+sum(sizes[:frame])
    jpg=data[start:start+sizes[frame]]
    if jpg[:2]!=b'\xff\xd8' or jpg[-2:]!=b'\xff\xd9':raise ValueError((n,'invalid key frame'))
    return jpg
def encode(n,exe,build=False,previous=None):
    path=MEDIA/f'warden{n:02}.mp4'
    frames,source,cue=capture(ROOT,n)
    key=WORK/(path.stem+'.hash')
    std=[exe,'-nostdin','-v','error','-threads','1']
    warm=path.is_file() and previous and previous==[path.name,hashfile(path),source,cue]
    if build and not warm and (not path.is_file() or not key.exists() or key.read_text()!=source+' '+hashfile(path)):
        cache=key.parent/(path.stem+'.tmp.mp4')
        cache.parent.mkdir(exist_ok=True,parents=True)
        subprocess.run(std+['-y','-f','mjpeg','-framerate','16','-i','pipe:0','-an','-vf','setsar=1',
          '-c:v','libx264','-threads','1','-pix_fmt','yuv420p','-crf','21','-preset','fast','-g','16',
          '-movflags','+faststart',str(cache)],input=frames,timeout=100,check=True)
        path.parent.mkdir(exist_ok=True,parents=True)
        cache.replace(path);key.write_text(source+' '+hashfile(path),encoding='ascii')
    def samples(data,kind):
        raw=subprocess.run(std+kind+['-i','pipe:0','-an','-map','0:v:0','-pix_fmt','gray','-threads','1',
             '-vf','scale=64:36','-f','rawvideo','pipe:1'],input=data,timeout=55,check=True,capture_output=True).stdout
        if len(raw)!=48*2304:raise ValueError((path,'frame count',len(raw)))
        v=[raw[i:i+2304] for i in range(0,len(raw),2304)]
        if len(set(v))<34 or min(max(f)-min(f) for f in v)<31:raise ValueError((path,'no movement or underexposed'))
        return v
    master=samples(frames,['-f','mjpeg','-framerate','16'])
    cut=samples(path.read_bytes(),[])
    worst=max(sum(abs(a-b) for a,b in zip(x,y))/2304 for x,y in zip(master,cut))
    if worst>9:raise ValueError((path,'wrong frame',worst))
    return worst
def illustrated():
    rows=list(csv.DictReader(MANIFEST.read_text(encoding='utf-8-sig').splitlines(),delimiter='\t'))
    doc=json.loads((ROOT/'Rounds'/'WardenStudy.json').read_text(encoding='ascii'))
    assert len(rows)==PAINTINGS and len(doc['forms'])==PORTRAITS
    for form in doc['forms'][PAINTINGS:]:
        i=form['id']
        rows.append(dict(id=str(i),name=form['name'],element=['Cinder','Arc','Brine','Sun','Void','Rime'][form['kind']],
                         file=f'Breakshore{i:02}_still.jpg'))
    return rows
def artfile(d):
    name=d['file']
    if not re.fullmatch(r'Highcourt\d\d_\d\d\d_portrait\.png|Breakshore\d\d_still\.jpg',name):raise ValueError(name)
    return name
def copy_art():
    MEDIA.mkdir(parents=True,exist_ok=True)
    for row in illustrated():
        name=artfile(row)
        src=PROOFS/name;dest=MEDIA/name
        if int(row['id'])>=PAINTINGS:
            raw=keyframe(ROOT,EARLIER+int(row['id'])-PAINTINGS)
            if not dest.is_file() or dest.read_bytes()!=raw:dest.write_bytes(raw)
            continue
        if not src.is_file():continue
        if not dest.exists() or hashfile(src)!=hashfile(dest):shutil.copyfile(src,dest)
def info(path):
    box=path.read_bytes()
    if path.suffix=='.png':
        if box[:8]!=b'\x89PNG\r\n\x1a\n' or struct.unpack_from('>II',box,16)!=(1920,1920):
            raise ValueError(('portrait dimensions',path))
    elif path.suffix=='.jpg':
        if box[:2]!=b'\xff\xd8' or box[-2:]!=b'\xff\xd9' or len(box)<12000:raise ValueError(('invalid still',path))
    elif box[4:8]!=b'ftyp' or len(box)<30000:raise ValueError(('invalid clip',path))
    return hashlib.sha256(box).hexdigest()
def index():
    result=[]
    for n in range(CLIPS):
        file=f'warden{n:02}.mp4'
        _,source,cue=capture(ROOT,n)
        result.append([file,info(MEDIA/file),source,cue])
    for row in illustrated():
        file=artfile(row)
        result.append([file,info(MEDIA/file),int(row['id']),row['name']])
    return result
def warden_files(folder,project=None):
    text=(folder.parent/'Wardens.html').read_text(encoding='utf-8-sig')
    table=json.loads(text.split('id="wardenFilms">',1)[1].split('</script>',1)[0])
    if len(table)!=TOTAL or len(set(row[1] for row in table))!=TOTAL:raise ValueError('Wrong warden catalog or duplicate footage')
    files=[]
    portraits=illustrated() if project else []
    for n,(name,digest,source,cue) in enumerate(table):
        if n<CLIPS:
            if name!=f'warden{n:02}.mp4' or not 0<cue<47:raise ValueError(('bad source',name))
            if project and capture(project,n)[1:]!=(source,cue):raise ValueError(('wrong take',name))
        else:
            art=n-CLIPS
            shape=f'Highcourt{art:02}'+r'_\d\d\d_portrait\.png' if art<PAINTINGS else f'Breakshore{art:02}'+r'_still\.jpg'
            if source!=art or not re.fullmatch(shape,name):
                raise ValueError(('wrong portrait',name))
            if project:
                row=portraits[art]
                if row['file']!=name or row['name']!=cue:raise ValueError(('stale reference',name))
                if art>=PAINTINGS and (folder/name).read_bytes()!=keyframe(project,EARLIER+art-PAINTINGS):
                    raise ValueError(('wrong source for still',name))
        if info(folder/name)!=digest:raise ValueError(('damaged media',name))
        files.append(folder/name)
    if set(files)!=set(folder.iterdir()):raise ValueError('Unexpected warden media files')
    return files
if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--encoder')
    parser.add_argument('--build',action='store_true')
    parser.add_argument('--partial',action='store_true',help='Process available takes during a capture session')
    opts=parser.parse_args()
    if opts.encoder:
        exe=shutil.which(opts.encoder)
        if not exe:parser.error('Provide the path to your local FFmpeg executable')
        ids=[n for n in range(CLIPS) if not opts.partial or (ROOT/'Content'/'Reels'/f'warden{n:02}.ffr').is_file()]
        book=MEDIA.parent/'Wardens.html'
        old=json.loads(book.read_text('utf-8-sig').split('id="wardenFilms">',1)[1].split('</script>',1)[0]) if book.is_file() else []
        with ThreadPoolExecutor(2) as pool:results=list(pool.map(lambda n:encode(n,exe,opts.build,old[n] if n<len(old) else None),ids))
        print(f'PASS {len(ids)} films, {len(ids)*48} matching frames, highest mean error {max(results):.3f} out of 255')
    if opts.build:copy_art()
    if not opts.partial:
        if opts.build:
            rows=index()
            if len(rows)!=TOTAL:raise ValueError('54 portraits and 72 clips required')
        else:
            items=warden_files(MEDIA,ROOT)
            print('PASS',len(items),'warden files',sum(p.stat().st_size for p in items),'bytes')
